/* cmm-classes.cc - pomocne funkce prvni faze prekladu C-- (spolecne pro vsechny
   generatory: c2c, nasm, pasm, asm64, asmjit, basic, llvm): tridy, typy, deklarace,
   std::string, sablony, kody typu pro pretizeni (ov_...); prohledavaci pruchody
   (pozdni jmena, pretizene funkce) jsou v comp.cc */

#include "cmm-classes.h"
#include "sem-types.h"
#include "cpp-common.h"   // tridy C++: atributy size, align
#include "cpp-lib.h"      // cpp_lib_known_size (QFlags <E>)
#include "str.h"
#include "conv.h"
#include "inf.h"      // error
#include "textio.h"   // recallFileName

#include <cstdlib>   // strtoull, strtol
#include <cctype>    // isxdigit, isdigit, tolower

OPEN_NAMESPACE

/* ======================================================================

   Pomocne funkce - tridy, typy, deklarace

   ====================================================================== */

CmmClass * base_class (CmmClass * cls)
{
   if (cls != nullptr && cls->base_list != nullptr && cls->base_list->first != nullptr)
      return complete_class (convClass (cls->base_list->first->from_cls->item_decl));
   return nullptr;
}

bool has_vptr (CmmClass * cls)
{
   return cls != nullptr && cls->virtual_count > 0;
}

/* trida, ktera zavedla ukazatel vptr (prvni predek s virtualnimi metodami) */
CmmClass * vptr_root (CmmClass * cls)
{
   CmmClass * result = cls;
   CmmClass * b = base_class (cls);
   while (b != nullptr && has_vptr (b))
   {
      result = b;
      b = base_class (b);
   }
   return result;
}

/* trida, ktera zavedla virtualni metodu s indexem inx */
CmmClass * intro_class (CmmClass * cls, int inx)
{
   CmmClass * result = cls;
   CmmClass * b = base_class (cls);
   while (b != nullptr && b->virtual_count > inx)
   {
      result = b;
      b = base_class (b);
   }
   return result;
}

CmmType * strip_ref (CmmType * type)
{
   while (type != nullptr)
   {
      if (CmmReferenceDeclarator * ref = type->toReferenceDeclarator ())
         type = ref->type_from;
      else if (CmmTypedef * td = type->toTypedef ())
         type = td->item_type;
      else if (CmmConstSpecifier * c = type->toConstSpecifier ())
         type = c->type_spec;   // const T & / cil const T * (comp.cc declared_type)
      else
         break;
   }
   return type;
}

CmmType * strip_cv (CmmType * type)
{
   type = strip_ref (type);
   while (type != nullptr)
   {
      if (CmmConstSpecifier * c = type->toConstSpecifier ())
         type = strip_ref (c->type_spec);
      else if (CmmDeclSpec * d = type->toDeclSpec ())
         type = strip_ref (d->type_spec);
      else
         break;
   }
   return type;
}

bool decl_has_pointer (CmmSimpleDecl * decl)
{
   for (CmmDeclarator * d = decl->declarator; d != nullptr; d = d->inner_declarator)
      if (d->toPointerDeclarator () != nullptr || d->toArrayDeclarator () != nullptr)
         return true;
   return false;
}

/* trida primo (objekt) */
CmmClass * class_of_type (CmmType * type)
{
   type = strip_ref (type);
   // (const T: static_cast <const T *> (p)->x)
   for (int guard = 0; type != nullptr && guard < 10; guard ++)
   {
      if (CmmConstSpecifier * c = type->toConstSpecifier ()) type = strip_ref (c->type_spec);
      else break;
   }
   return type == nullptr ? nullptr : complete_class (type->toClass ());
}

/* ukazatel na tridu (nebo reference na tridu - prevedena na ukazatel) */
CmmClass * class_of_ptr (CmmType * type)
{
   if (type == nullptr) return nullptr;
   if (CmmReferenceDeclarator * ref = type->toReferenceDeclarator ())
   {
      CmmType * inner = strip_ref (ref->type_from);
      if (inner != nullptr && inner->toClass () != nullptr)
         return complete_class (inner->toClass ());
   }
   type = strip_ref (type);
   if (type != nullptr)
      if (CmmPointerDeclarator * ptr = type->toPointerDeclarator ())
         return class_of_type (ptr->type_from);
   return nullptr;
}

/* pole objektu: T a [n] */
CmmClass * class_of_array (CmmType * type, CmmExpr * & lim)
{
   type = strip_ref (type);
   if (type != nullptr)
      if (CmmArrayDeclarator * arr = type->toArrayDeclarator ())
      {
         lim = arr->lim;
         return class_of_type (arr->type_from);
      }
   return nullptr;
}

static ConstSizes * c_sizes ();

/* value of a constant expression with the sizes of the types (sizeof (qint64)) - for the layouts
   of library classes (cpp-lib.cc) */
bool c_const_int (CmmExpr * e, long long & v)
{
   return const_int_value (e, v, c_sizes ());
}

/* T a [n] [m] ... of a class of C++ (library header): the class and the number of all elements;
   nullptr = another type */
CmmClass * cpp_array_class (CmmType * type, long long & count)
{
   count = 1;
   type = strip_ref (type);
   bool array = false;
   while (type != nullptr && type->toArrayDeclarator () != nullptr)
   {
      CmmArrayDeclarator * arr = type->toArrayDeclarator ();
      long long n = 0;
      if (arr->lim == nullptr || ! const_int_value (arr->lim, n, c_sizes ())) return nullptr;
      count = count * n;
      array = true;
      type = strip_ref (arr->type_from);
   }
   if (! array || type == nullptr) return nullptr;
   CmmClass * cls = class_of_type (type);
   return cls != nullptr && is_cpp_class (cls) ? cls : nullptr;
}

/* definice staticke metody mimo tridu (int A::twice (int x) { ... } - static jen v deklaraci ve
   tride); zapisuje comp.cc pri spojeni definice s tridou (2026-12-10) */
Dictionary <CmmSimpleDecl *, bool> cm_static_impls;

bool is_static_decl (CmmSimpleDecl * decl)
{
   if (decl != nullptr && decl->type_spec != nullptr)
      if (CmmDeclSpec * spec = decl->type_spec->toDeclSpec ())
         if (spec->a_static) return true;
   return decl != nullptr && decl->method_implementation && cm_static_impls.contains (decl);
}

/* konstruktor (i T () bez parametru - comp.cc ho povazuje za promennou
   s prazdnym seznamem argumentu, is_function == false) */
/* konverzni operator operator T () - cte se jako konstruktor (bez typu), comp.cc is_postfix_expression */
bool is_conversion_decl (CmmSimpleDecl * decl)
{
   if (decl == nullptr || decl->kind != constructorDecl) return false;
   if (decl->item_name.substr (0, 8) == "operator") return true;
   CmmExpr * t = decl->type_spec;
   return t != nullptr && t->kind == specialName;
}

bool is_ctor_decl (CmmSimpleDecl * decl)
{
   // T::~T () {...} mimo tridu je take constructorDecl (is_destructor)
   return decl != nullptr && (decl->is_constructor || decl->kind == constructorDecl) && ! decl->is_destructor &&
          ! is_conversion_decl (decl);
}

/* destruktor (deklarace ~T (); ve tride nema vzdy is_destructor) */
bool is_dtor_decl (CmmSimpleDecl * decl)
{
   // ~T (); ve tride: parser cte jako deklaraci s typem ~T (bitNotExpr)
   return decl != nullptr && (decl->is_destructor || (decl->item_name != "" && decl->item_name [0] == '~') ||
                              (decl->type_spec != nullptr && decl->type_spec->kind == bitNotExpr));
}

bool is_func_decl (CmmSimpleDecl * decl)
{
   return decl != nullptr && (decl->is_function || is_ctor_decl (decl) || is_dtor_decl (decl));
}

CmmClass * member_class (CmmDecl * decl)
{
   if (decl == nullptr || decl->item_context == nullptr) return nullptr;
   return decl->item_context->toClass ();
}

/* deklarace je opravdu clenem tridy (lokalni promenne v konstruktoru T ()
   bez parametru maji v comp.cc za kontext tridu) */
bool in_members (CmmDecl * decl)
{
   CmmClass * cls = member_class (decl);
   if (cls == nullptr || cls->members == nullptr) return false;
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (item == decl)
         return true;
   for (int i = 0; i < cls->implementation_list.size (); i++)
      if (cls->implementation_list.get (i) == decl)
         return true;
   return false;
}

/* polozka tridy (ne metoda, ne staticka) */
/* members of a local anonymous union (union { A * a; B * b; }; in a function, comp.cc
   on_close_class): local variables, not members of an object */
Dictionary <CmmDecl *, bool> cm_local_union_members;

bool is_field (CmmDecl * decl)
{
   if (decl != nullptr && cm_local_union_members.contains (decl)) return false;
   CmmSimpleDecl * simple = convSimpleDecl (decl);
   return simple != nullptr && ! is_func_decl (simple) && in_members (decl) && ! is_static_decl (simple) &&
          ! simple->method_implementation;   // int T::x = 1; - staticka polozka
}

bool is_static_field (CmmDecl * decl)
{
   CmmSimpleDecl * simple = convSimpleDecl (decl);
   if (simple == nullptr || is_func_decl (simple) || ! in_members (decl)) return false;
   // int T::x = 1; - definice mimo tridu (bez static); jmena v metodach a T::x odkazuji na ni
   return is_static_decl (simple) || simple->method_implementation;
}

bool is_method (CmmDecl * decl)
{
   CmmSimpleDecl * simple = convSimpleDecl (decl);
   return simple != nullptr && simple->is_function && member_class (decl) != nullptr;
}

bool is_pure (CmmSimpleDecl * decl)
{
   return decl->is_function && decl->init != nullptr;
}

/* parametry funkce (konstruktor: CmmConstructorDeclarator) */
CmmItemSect * params_of (CmmSimpleDecl * decl)
{
   if (decl == nullptr) return nullptr;
   if (decl->func_spec != nullptr) return decl->func_spec->parameters;
   for (CmmDeclarator * d = decl->declarator; d != nullptr; d = d->inner_declarator)
   {
      if (CmmConstructorDeclarator * c = d->toConstructorDeclarator ())
         return c->parameters;
      if (CmmFunctionDeclarator * f = d->toFunctionDeclarator ())
         return f->parameters;
   }
   return nullptr;
}

bool is_void_param (CmmSimpleDecl * s)
{
   // cecko: jen (void) - ne nepojmenovany void (*) () nebo void * (Qt 2 QMetaObjectInit)
   if (s->declarator != nullptr && s->declarator->kind != emptyDeclarator) return false;
   if (s->item_name == "" && s->type_spec != nullptr)
      if (CmmSimpleType * t = s->type_spec->toSimpleType ())
         return t->a_void;
   return false;
}

int param_count (CmmSimpleDecl * decl, int & required)
{
   int cnt = 0;
   required = 0;
   if (params_of (decl) != nullptr)
      for (CmmItem * p = params_of (decl)->first; p != nullptr; p = p->next)
         if (CmmSimpleDecl * s = p->toSimpleDecl ())
         {
            if (is_void_param (s)) continue; // f (void)
            cnt ++;
            if (s->init == nullptr) required = cnt;
         }
   return cnt;
}

/* konstruktory tridy (v poradi deklarace) */
void constructors (CmmClass * cls, Sequence <CmmSimpleDecl *> & result)
{
   if (cls->members != nullptr)
      for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * decl = item->toSimpleDecl ())
            if (is_ctor_decl (decl))
               result.add (decl);
}

CmmSimpleDecl * user_destructor (CmmClass * cls)
{
   if (cls->members != nullptr)
      for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * decl = item->toSimpleDecl ())
            if (is_dtor_decl (decl))
               return decl;
   return nullptr;
}

/* definice deklarace ve tride: telo ve tride nebo T::f mimo tridu - stejne jmeno
   a typy parametru (pretizeni: T (int) a T (const char *) maji stejny pocet) */
CmmSimpleDecl * definition (CmmClass * cls, CmmSimpleDecl * decl)
{
   if (decl->body != nullptr) return decl;
   int req1;
   int cnt = param_count (decl, req1);
   string sig = ov_signature (decl);
   CmmSimpleDecl * by_count = nullptr;
   for (int i = 0; i < cls->implementation_list.size (); i++)
   {
      CmmSimpleDecl * impl = cls->implementation_list.get (i);
      int req2;
      if (impl->body != nullptr && is_dtor_decl (impl) && is_dtor_decl (decl))
         return impl; // jmeno deklarace ~T (); muze byt prazdne (viz is_dtor_decl)
      if (impl->body != nullptr && impl->item_name == decl->item_name &&
          is_ctor_decl (impl) == is_ctor_decl (decl) && param_count (impl, req2) == cnt)
      {
         if (ov_signature (impl) == sig) return impl;
         if (by_count == nullptr) by_count = impl;
      }
   }
   // typy se nemusi shodovat zapisem (typedef ve tride a mimo ni) - jedina podle poctu
   int same_count = 0;
   Sequence <CmmSimpleDecl *> list;
   if (is_ctor_decl (decl)) constructors (cls, list);
   for (int i = 0; i < list.size (); i++)
   {
      int req3;
      if (param_count (list.get (i), req3) == cnt) same_count ++;
   }
   if (same_count > 1) return nullptr;
   return by_count;
}

/* vyraz, jehoz adresu lze vzit (argument pro referenci; c2c, comp.cc CtorSites) */
bool is_lvalue_expr (CmmExpr * expr)
{
   if (expr == nullptr) return false;
   CmmKind k = expr->kind;
   if (k == subexprExpr) return is_lvalue_expr (expr->toSubexprExpr ()->param);
   return k == simpleName || k == compoundName || k == fieldExpr || k == ptrFieldExpr ||
          k == indexExpr || k == derefExpr || k == thisExpr;
}

bool member_needs (CmmClass * cls, bool ctor)
{
   if (cls->members != nullptr)
      for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * decl = item->toSimpleDecl ())
            if (is_field (decl) && ! is_ref_decl (decl))   // QString & s - reference objekt nevlastni (Qt 2 QCharRef)
            {
               if (ctor && decl->init != nullptr) return true; // int x = 0; (inicializace ve tride)
               CmmExpr * lim = nullptr;
               CmmClass * c = class_of_type (decl->item_type);
               if (c == nullptr) c = class_of_array (decl->item_type, lim);
               long long count = 0;
               if (c == nullptr) c = cpp_array_class (decl->item_type, count);   // QBrush br [3] [20]
               if (c != nullptr && (ctor ? needs_ctor (c) : needs_dtor (c)))
                  return true;
            }
   return false;
}

/* uzivatelsky kopirovaci konstruktor T (const T &) / T (T &) tridy C-- (ne C++) - kopie
   z l-hodnoty ho vola (popis cm_ty_T druhu CM_T_UOBJ: cminirt cm_copy) */
CmmSimpleDecl * user_copy_ctor (CmmClass * cls)
{
   if (cls == nullptr || cls->members == nullptr || is_cpp_class (cls))
      return nullptr;
   Sequence <CmmSimpleDecl *> list;
   constructors (cls, list);
   for (int i = 0; i < list.size (); i++)
   {
      int req;
      CmmSimpleDecl * c = list.get (i);
      if (param_count (c, req) < 1 || req > 1 || params_of (c) == nullptr) continue;
      CmmSimpleDecl * p = params_of (c)->first != nullptr ? params_of (c)->first->toSimpleDecl () : nullptr;
      if (p == nullptr || p->item_type == nullptr) continue;
      if (CmmReferenceDeclarator * r = p->item_type->toReferenceDeclarator ())
         if (class_of_type (r->type_from) == cls) return c;
   }
   return nullptr;
}

static bool class_needs_copy_compute (CmmClass * cls)
{
   if (user_copy_ctor (cls) != nullptr) return true;   // vlastni kopie (CM_T_UOBJ)
   if (class_needs_copy (base_class (cls))) return true;
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * field = item->toSimpleDecl ())
         if (is_field (field))
         {
            if (! decl_has_pointer (field) && class_needs_copy (class_of_type (field->item_type)))
               return true;
         }
   return false;
}

/* trida potrebuje konstruktor (vlastni, vptr, baze, polozky) - spocita se jednou
   (needs_ctor_flag; rekurzivni dotaz na tutez tridu behem vypoctu dava ne) */
bool needs_ctor (CmmClass * cls)
{
   if (cls == nullptr) return false;
   if (cls->needs_ctor_flag == 0)
   {
      cls->needs_ctor_flag = 1;
      Sequence <CmmSimpleDecl *> list;
      constructors (cls, list);
      bool r = list.size () > 0 || has_vptr (cls) || (cmm_lib_main != "" && cpp_root_class_common (cls) != nullptr) || needs_ctor (base_class (cls)) || member_needs (cls, true);
      cls->needs_ctor_flag = r ? 2 : 1;
   }
   return cls->needs_ctor_flag == 2;
}

/* trida potrebuje destruktor (vlastni, baze, polozky) - needs_dtor_flag */
bool needs_dtor (CmmClass * cls)
{
   if (cls == nullptr) return false;
   if (cls->needs_dtor_flag == 0)
   {
      cls->needs_dtor_flag = 1;
      bool r = user_destructor (cls) != nullptr || needs_dtor (base_class (cls)) || member_needs (cls, false);
      cls->needs_dtor_flag = r ? 2 : 1;
   }
   return cls->needs_dtor_flag == 2;
}

/* kopie objektu potrebuje vlastni kopii polozek (retezce, objekty s kopii, i v bazi
   a vnorenych objektech) - needs_copy_flag */
bool class_needs_copy (CmmClass * cls)
{
   if (cls == nullptr || cls->members == nullptr) return false;
   if (cls->needs_copy_flag == 0)
   {
      cls->needs_copy_flag = 1;
      bool r = class_needs_copy_compute (cls);
      cls->needs_copy_flag = r ? 2 : 1;
   }
   return cls->needs_copy_flag == 2;
}

/* trida ma uzivatelsky destruktor (i v bazi a vnorenych objektech, trida C++) */
static bool user_dtor_deep (CmmClass * cls, int depth)
{
   if (cls == nullptr || depth > 50 || ! needs_dtor (cls)) return false;
   if (is_cpp_class (cls) || user_destructor (cls) != nullptr) return true;
   if (user_dtor_deep (base_class (cls), depth + 1)) return true;
   if (cls->members != nullptr)
      for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * f = item->toSimpleDecl ())
            if (is_field (f))
            {
               CmmExpr * lim = nullptr;
               CmmClass * c = class_of_type (f->item_type);
               if (c == nullptr) c = class_of_array (f->item_type, lim);
               if (c != cls && user_dtor_deep (c, depth + 1)) return true;
            }
   return false;
}

/* globalni a staticky objekt (pole objektu) potrebuje destruktor na konci programu: jen
   uzivatelsky - retezce a kontejnery v polozkach se na konci programu neuvolnuji (retezcove
   konstanty v inicializaci globalnich dat nemaji hlavicku cminirt) */
bool global_needs_dtor (CmmType * type)
{
   CmmExpr * lim = nullptr;
   CmmClass * cls = class_of_type (type);
   if (cls == nullptr) cls = class_of_array (type, lim);
   return user_dtor_deep (cls, 0);
}

/* hodnota znama pri prekladu (data programu): cisla, znaky, retezcove literaly, konstanty
   vyctu, true / false / nullptr, adresa globalni promenne nebo funkce, sizeof */
static bool static_const_expr (CmmExpr * e)
{
   if (e == nullptr) return false;
   switch (e->kind)
   {
      case intValue: case realValue: case charValue: case stringValue: case sizeofExpr:
         return true;
      default:
         break;
   }
   if (CmmSubexprExpr * sub = e->toSubexprExpr ())
      return static_const_expr (sub->param);
   if (CmmSimpleName * name = e->toSimpleName ())
   {
      if (name->id == "true" || name->id == "false" || name->id == "nullptr" || name->id == "NULL") return true;
      if (name->item_decl == nullptr) return false;
      if (name->item_decl->toEnumItem () != nullptr) return true;
      if (CmmSimpleDecl * d = name->item_decl->toSimpleDecl ())
      {
         if (d->is_function || is_func_decl (d)) return true;   // adresa funkce
         if (is_const_spec (d->type_spec) && class_of_type (d->item_type) == nullptr)
            return static_const_expr (simple_init (d));        // const int N = 8;
      }
      return false;
   }
   if (e->kind == addrExpr)
   {
      CmmExpr * p = e->toUnaryExpr ()->param;
      if (p != nullptr && p->item_decl != nullptr)
         if (CmmSimpleDecl * d = p->item_decl->toSimpleDecl ())
            return d->is_function || is_func_decl (d);   // jinak az za behu (lazy_static)
      return false;
   }
   if (CmmUnaryExpr * u = e->toUnaryExpr ())
      return (e->kind == plusExpr || e->kind == minusExpr || e->kind == bitNotExpr || e->kind == logNotExpr) &&
             static_const_expr (u->param);
   if (CmmBinaryExpr * b = e->toBinaryExpr ())
      return (e->kind < assignExpr || e->kind > CmmAssignmentExpr_max_tag) && e->kind != castExpr &&
             e->kind != commaExpr && static_const_expr (b->left) && static_const_expr (b->right);
   return false;
}

/* staticka lokalni promenna, ktera se inicializuje az pri prvnim pruchodu deklaraci
   (docs/refactoring.md R8): objekt nebo pole objektu tridy C-- s konstruktorem nebo
   destruktorem, retezec s hodnotou, promenna s hodnotou neznamou pri prekladu
   (static int n = f ();). Misto je vynulovane v datech programu, backend v miste
   deklarace zkontroluje priznak, promennou inicializuje jako lokalni a objekt
   s destruktorem zaradi k rusenym na konci programu. */
bool lazy_static (CmmSimpleDecl * d)
{
   if (d == nullptr || d->is_function || is_func_decl (d) || ! is_static_decl (d) || is_ref_decl (d)) return false;
   CmmExpr * lim = nullptr;
   CmmClass * cls = class_of_type (d->item_type);
   if (cls == nullptr) cls = class_of_array (d->item_type, lim);
   if (cls != nullptr && is_cpp_class (cls)) return false;   // tridy C++: vlastni cesta backendu
   if (cls != nullptr) return needs_ctor (cls) || needs_dtor (cls);
   CmmExpr * lim2 = nullptr;
   bool array = class_of_array (d->item_type, lim2) != nullptr || strip_ref (d->item_type) != nullptr &&
                strip_ref (d->item_type)->toArrayDeclarator () != nullptr;
   if (array) return false;
   if (d->init == nullptr || d->init->value == nullptr || d->init->value->toInitSimple () == nullptr) return false;
   if (d->construction_list.size () > 0) return false;
   return ! static_const_expr (simple_init (d));
}

/* polozka objektu tridy C-- s hodnotou ve tride (string name = "shape";) bez inicializatoru
   konstruktoru: argumenty konstruktoru (resolve_conversions presune prevodni hodnotu do
   construction_list, jinak hodnota, ktera neni objektem); false = zadne */
bool field_default_args (CmmSimpleDecl * field, Sequence <CmmExpr *> & args)
{
   if (field == nullptr || is_ref_decl (field)) return false;
   CmmClass * cls = class_of_type (field->item_type);
   if (cls == nullptr || is_cpp_class (cls) || ! needs_ctor (cls)) return false;
   if (field->construction_list.size () > 0)
   {
      for (int i = 0; i < field->construction_list.size (); i++)
         args.add (field->construction_list.get (i));
      return true;
   }
   CmmExpr * value = simple_init (field);
   if (value == nullptr || class_of_type (value->item_type) != nullptr) return false;
   args.add (value);
   return true;
}

/* index virtualniho destruktoru (-1 = neni) */
int virtual_dtor_index (CmmClass * cls)
{
   for (int i = 0; i < cls->virtual_methods.size (); i++)
      if (is_dtor_decl (cls->virtual_methods.get (i)))
         return i;
   return -1;
}

bool has_dtor_function (CmmClass * cls)
{
   return needs_dtor (cls) || virtual_dtor_index (cls) >= 0;
}

/* konstruktor podle poctu argumentu, s values i podle typu (T (int), T (const char *));
   -1 = neni. Volba se ulozi (prvni faze - comp.cc resolve_ctors, generatory ji jen ctou):
   bez argumentu u tridy (default_ctor_...), jinak u prvniho argumentu (ctor_class, ...) -
   argument patri jedinemu mistu konstrukce */
int find_ctor (CmmClass * cls, int args, Sequence <CmmExpr *> * values)
{
   CmmExpr * first = values != nullptr && values->size () > 0 ? values->get (0) : nullptr;
   if (values != nullptr)
   {
      if (args == 0 && values->size () == 0 && cls->default_ctor_state == 2) return cls->default_ctor_index;
      if (first != nullptr && first->ctor_class == cls && first->ctor_count == args) return first->ctor_index;
   }
   Sequence <CmmSimpleDecl *> list;
   constructors (cls, list);
   // (class X; in a header, the class itself in the source: new X (...) names the declaration)
   if (list.size () == 0 && complete_class (cls) != nullptr && complete_class (cls) != cls)
   {
      cls = complete_class (cls);
      constructors (cls, list);
   }
   int best = -1;
   int best_score = -1;
   for (int i = 0; i < list.size (); i++)
   {
      int req;
      int cnt = param_count (list.get (i), req);
      if (req <= args && args <= cnt)
      {
         if (values == nullptr) return i;
         int sc = ov_score (list.get (i), * values);
         if (sc > best_score) { best_score = sc; best = i; }
      }
   }
   // --lib-headers: parameters of classes of the library take what the constructors of those
   // classes convert - KeyName (int, const QString &) for (Qt::CTRL, QLatin1String ("ctrl+")),
   // PenPrivate (const QBrush &, ...) for (Qt::black, ...): the choice of cpp_select
   if (best < 0 && values != nullptr && cmm_lib_main != "" && values->size () == args && args > 0)
   {
      Sequence <CmmSimpleDecl *> fit;
      for (int i = 0; i < list.size (); i++)
      {
         int req;
         int cnt = param_count (list.get (i), req);
         if (req <= args && args <= cnt) fit.add (list.get (i));
      }
      if (fit.size () > 0)
         if (CmmSimpleDecl * sel = cpp_select (fit, * values))
            for (int i = 0; i < list.size (); i++)
               if (list.get (i) == sel) best = i;
   }
   if (best >= 0 && values != nullptr)
   {
      if (args == 0 && values->size () == 0)
      {
         cls->default_ctor_state = 2;
         cls->default_ctor_index = best;
      }
      else if (first != nullptr && values->size () == args)
      {
         first->ctor_class = cls;
         first->ctor_count = args;
         first->ctor_index = best;
      }
   }
   return best;
}

/* totez s chybou, kdyz konstruktor neni; where - misto volani (pro chybove hlaseni),
   derived - odvozena trida pri volani konstruktoru baze */
int select_ctor (CmmClass * cls, int args, CmmBasic * where, CmmClass * derived, Sequence <CmmExpr *> * values)
{
   int best = find_ctor (cls, args, values);
   if (best >= 0) return best;

   string msg;
   if (derived != nullptr)
      msg = "Base class " + cls->item_name + " has no constructor with " + IntToStr (args) +
            " arguments (in constructor of " + derived->item_name + ")";
   else
      msg = "Class " + cls->item_name + " has no constructor with " + IntToStr (args) + " arguments";
   if (args == 0 && derived != nullptr)
      msg += ", use initializer " + derived->item_name + " (...) : " + cls->item_name + " (...)";
   if (where != nullptr)
      error (msg, recallFileName (where->src_file), where->src_line, where->src_col);
   else
      error (msg);
   return 0;
}

/* polozka tridy c v inicializacnim seznamu konstruktoru: a (x), kde x je objekt tridy c
   (nebo odvozene) a c nema vlastni kopirovaci konstruktor => kopie (jako T y = x;),
   ne volani konstruktoru (B (A x) : a (x) - drive "no constructor with 1 arguments") */
CmmExpr * copy_init (CmmClass * c, CmmItemSect * params)
{
   if (c == nullptr || params == nullptr || params->first == nullptr || params->first->next != nullptr)
      return nullptr;
   CmmExpr * e = params->first->toExpr ();
   if (e == nullptr) return nullptr;
   CmmClass * ec = class_of_type (e->item_type);
   if (ec == nullptr || (ec != c && ! ov_derived (c, ec))) return nullptr;
   Sequence <CmmSimpleDecl *> list;
   constructors (c, list);
   for (int i = 0; i < list.size (); i++)
   {
      CmmItemSect * ps = params_of (list.get (i));
      CmmSimpleDecl * p = ps != nullptr && ps->first != nullptr ? ps->first->toSimpleDecl () : nullptr;
      if (p != nullptr && class_of_type (p->item_type) == c) return nullptr;   // vlastni T (const T &)
   }
   return e;
}

int item_count (CmmItemSect * list)
{
   int n = 0;
   if (list != nullptr)
      for (CmmItem * p = list->first; p != nullptr; p = p->next)
         n ++;
   return n;
}

/* ======================================================================

   Pretizene funkce: kody typu, shoda argumentu (resolve_overloads v comp.cc,
   select_ctor, definition)

   ====================================================================== */

/* typ bez reference, const, typedef a jmen typu */
CmmType * ov_strip (CmmType * t)
{
   for (int guard = 0; t != nullptr && guard < 100; guard ++)
   {
      if (CmmReferenceDeclarator * r = t->toReferenceDeclarator ()) t = r->type_from;
      else if (CmmConstSpecifier * c = t->toConstSpecifier ()) t = c->type_spec;
      else if (CmmDeclSpec * d = t->toDeclSpec ()) t = d->type_spec;
      else if (CmmTypedef * td = t->toTypedef ()) t = td->item_type;
      else if (t->kind == simpleName || t->kind == compoundName)
      {
         CmmDecl * decl = t->toExpr ()->item_decl;
         if (decl == nullptr) return t;
         if (decl->toClass () != nullptr || decl->toEnum () != nullptr) return decl;
         if (CmmTypedef * td = decl->toTypedef ()) t = td->item_type;
         else return t;
      }
      else return t;
   }
   return t;
}

/* kod typu pro jmeno funkce a porovnani: i int, l long, x long long, s short, c char,
   b bool, f float, d double, v void, u... unsigned, P ukazatel (i pole), R reference,
   S std::string, jinak jmeno tridy / vyctu */
string ov_code (CmmType * t, bool with_ref)
{
   string prefix = "";
   for (int guard = 0; t != nullptr && guard < 100; guard ++)
   {
      if (CmmReferenceDeclarator * r = t->toReferenceDeclarator ())
      {
         if (with_ref) prefix += "R";
         t = r->type_from;
      }
      else if (CmmPointerDeclarator * p = t->toPointerDeclarator ()) { prefix += "P"; t = p->type_from; }
      else if (CmmArrayDeclarator * a = t->toArrayDeclarator ()) { prefix += "P"; t = a->type_from; }
      else if (t->toConstSpecifier () != nullptr || t->toDeclSpec () != nullptr || t->toTypedef () != nullptr ||
               t->kind == simpleName || t->kind == compoundName)
      {
         CmmType * n = ov_strip (t);
         if (n == t)
         {
            if (t->kind == simpleName || t->kind == compoundName)
            {
               string name = get_simple_name (t->toExpr ());
               return prefix + (name == "string" ? string ("S") : name);
            }
            break;
         }
         t = n;
      }
      else break;
   }
   if (t == nullptr) return prefix + "v";
   if (CmmSimpleType * st = t->toSimpleType ())
   {
      string c = st->a_unsigned ? "u" : "";
      if (st->a_void) return prefix + "v";
      if (st->a_bool) return prefix + "b";
      if (st->a_char && ! st->a_int) return prefix + c + "c";
      if (st->a_short) return prefix + c + "s";
      if (st->a_long_long) return prefix + c + "x";
      if (st->a_long) return prefix + c + "l";
      if (st->a_float) return prefix + "f";
      if (st->a_double || st->a_long_double) return prefix + "d";
      return prefix + c + "i";
   }
   if (CmmClass * cls = t->toClass ())
      return prefix + cls->item_name;
   if (CmmEnum * en = t->toEnum ())
      return prefix + "E" + en->item_name;
   if (CmmTemplateName * tn = t->toTemplateName ())
      return prefix + get_simple_name (tn->left);
   return prefix + "v";
}

/* --weak-instances (CMM_WEAK=1, bod 7.16 planu): metody instanci trid sablon a instance funkcnich
   sablon jako slabe globalni symboly (C __attribute__ ((weak)), pasm STB_WEAK, LLVM linkonce_odr) -
   po linkovani jedna kopie (jinak static inline / lokalni v kazdem souboru) */
bool cmm_weak_instances = false;
Dictionary <CmmDecl *, bool> cm_instance_decls;   // instance trid (Box_int) a funkci (sq_int)

void cm_mark_instance (CmmDecl * d)
{
   if (d != nullptr) cm_instance_decls.store (d, true);
}

/* explicitni instance (bod 7.19, template class Box <int>;): trida nebo funkce instance - metody
   a funkce jako slabe globalni symboly i bez --weak-instances (jine jednotky s extern template
   maji jen deklarace); LLVM weak_odr (linkonce_odr by nepouzite zahodil) */
Dictionary <CmmDecl *, bool> cm_explicit_decls;

void cm_mark_explicit (CmmDecl * d)
{
   if (d != nullptr) cm_explicit_decls.store (d, true);
}

bool cm_explicit_decl (CmmSimpleDecl * d)
{
   if (d == nullptr) return false;
   if (cm_explicit_decls.contains (d)) return true;
   if (is_ctor_decl (d) || is_dtor_decl (d)) return false;
   CmmClass * c = member_class (d);
   return c != nullptr && cm_explicit_decls.contains (c);
}

/* bez --weak-instances: instance funkcni sablony (sq_int) jen v souboru (static) - jako metody
   instanci trid (static inline); drive globalni => v odd. prekladu "multiple definition" */
bool cm_local_instance (CmmSimpleDecl * d)
{
   return ! cmm_weak_instances && d != nullptr && member_class (d) == nullptr && cm_instance_decls.contains (d) &&
          ! cm_explicit_decl (d) && d->body != nullptr;   // explicitni instance, extern template: globalni
}

/* bez --weak-instances: metoda instance tridy sablony definovana mimo tridu (template <class T>
   int Box <T>::id (), i specializace metody) jen v souboru - drive globalni => v odd. prekladu
   "multiple definition" (jako metody s telem ve tride, static inline) */
bool cm_local_member (CmmClass * cls, CmmSimpleDecl * decl, CmmSimpleDecl * defn)
{
   if (cmm_weak_instances || cls == nullptr || decl == nullptr || defn == nullptr) return false;
   if (defn == decl && ! cm_instance_decls.contains (decl)) return false;   // telo ve tride - jinde rozhodnuto
   // i instance sablony metody definovane mimo tridu (template <class U> U Pl::plus (U x), bod 7.31)
   if (! cm_instance_decls.contains (cls) && ! cm_instance_decls.contains (decl) && ! cm_instance_decls.contains (defn)) return false;
   if (cm_explicit_decl (decl) || cm_explicit_decl (defn) || cm_ti_global (decl)) return false;
   return defn->body != nullptr;
}

bool cm_weak_decl (CmmSimpleDecl * d)
{
   if (cm_explicit_decl (d)) return true;   // explicitni instance (bod 7.19)
   if (! cmm_weak_instances || d == nullptr) return false;
   if (cm_instance_decls.contains (d)) return true;
   if (is_ctor_decl (d) || is_dtor_decl (d)) return false;
   CmmClass * c = member_class (d);
   return c != nullptr && cm_instance_decls.contains (c);
}

/* soubor instanci .ti (bod 7.17 planu): --ti SOUBOR - jednotka zapise instance trid sablon z hlavicek
   a jejich pouzite metody, tela metod vynecha (jen deklarace); --instances SOUBOR - zaverecny krok
   prelozi kazdou instanci jednou (metody jako globalni symboly, cm_ti_global) */
string cmm_ti_file = "";
bool cmm_ti_emit = false;
Dictionary <string, string> cm_ti_hash;   // --instances: kontrola ODR (bod 7.18)
Sequence <string> cm_ti_functions;   // --instances: radky F (bod 7.20)
Sequence <string> cm_ti_requests;   // --instances: alias \t metoda \t signatura (radky M)

bool cm_ti_global (CmmSimpleDecl * d)
{
   if (! cmm_ti_emit || d == nullptr) return false;
   if (is_ctor_decl (d) || is_dtor_decl (d) || cm_instance_decls.contains (d)) return false;   // i sablona metody
   CmmClass * c = member_class (d);
   return c != nullptr && cm_instance_decls.contains (c);
}

/* zdrojove jmeno funkce pro hlaseni (--mangle=itanium prejmenuje volne funkce na _Z1fi) */
Dictionary <CmmSimpleDecl *, string> cm_source_names;

string cm_source_name (CmmSimpleDecl * d)
{
   if (d != nullptr && cm_source_names.contains (d)) return cm_source_names.get (d);
   return d != nullptr ? d->item_name : string ("");
}

/* jmeno symbolu metody (vsechny backendy - c2c method_name, pasm method_labels, LLVM func_name):
   Trida_metoda, destruktor Trida_dtor (bod 7 planu, --mangle) */
/* --mangle=itanium (bod 7.24): konstruktor _ZN3BoxC1Ei (uplny, C1), destruktor _ZN3BoxD1Ev; jinak
   dosavadni jmeno backendu (C Box_ctor_1, pasm Box_ctor1, Box_dtor) - inx = poradi v constructors () */
string cm_ctor_symbol (CmmClass * cls, int inx, string plain)
{
   if (! cmm_mangle_itanium || cls == nullptr) return plain;
   Sequence <CmmSimpleDecl *> list;
   constructors (cls, list);
   if (cmm_lib_main != "" && inx < list.size ())
   {
      string lib = cpp_lib_symbol (list.get (inx));
      if (lib != "") return lib;
   }
   string params = inx < list.size () ? sem_itanium_params (list.get (inx)) : string ("v");
   return "_ZN" + IntToStr ((int) cls->item_name.length ()) + cls->item_name + "C1E" + params;
}

string cm_dtor_symbol (CmmClass * cls)
{
   if (! cmm_mangle_itanium) return cls->item_name + "_dtor";
   return "_ZN" + IntToStr ((int) cls->item_name.length ()) + cls->item_name + "D1Ev";
}

string cm_method_symbol (CmmClass * cls, CmmSimpleDecl * d)
{
   // method of a class of a library header defined in the main file: the symbol of C++
   if (cls != nullptr && cmm_lib_dirs.size () > 0 && cmm_lib_file (cls->src_file))
   {
      string lib = cpp_lib_symbol (d);
      if (lib != "") return lib;
   }
   if (is_dtor_decl (d)) return cm_dtor_symbol (cls);
   if (cmm_mangle_itanium && ! is_ctor_decl (d))
   {
      // _ZN3Box3getEv, _ZNK3Box4sizeEv (const metoda) - jmeno bez pripony pretizeni (f__i => f)
      string name = d->item_name;
      string sig = "_" + ov_signature (d);
      bool k = false;
      for (CmmDeclarator * dc = d->declarator; dc != nullptr; dc = dc->inner_declarator)
         if (CmmFunctionDeclarator * f = dc->toFunctionDeclarator ()) { k = f->a_const; break; }
      if (k && name.length () > sig.length () + 2 && name.substr (name.length () - sig.length () - 2) == sig + "_K")
         name = name.substr (0, name.length () - sig.length () - 2);
      else if (sig != "_" && name.length () > sig.length () && name.substr (name.length () - sig.length ()) == sig)
         name = name.substr (0, name.length () - sig.length ());
      // --lib-headers: a class of the compiled source uses types of the library - the symbol of
      // C++ with all its rules (QMetaObject::Call, substitutions, operators)
      if (cmm_lib_main != "")
      {
         string saved = d->item_name;
         d->item_name = name;
         string lib = cpp_lib_symbol (d);
         d->item_name = saved;
         if (lib != "") return lib;
      }
      return "_ZN" + string (k ? "K" : "") + IntToStr ((int) cls->item_name.length ()) + cls->item_name +
             IntToStr ((int) name.length ()) + name + "E" + sem_itanium_params (d);
   }
   return cls->item_name + "_" + d->item_name;
}

bool ov_integral (string c)
{
   if (c.length () > 0 && c [0] == 'u') c = c.substr (1);
   return c == "i" || c == "l" || c == "x" || c == "s" || c == "c" || c == "b" ||
          (c.length () > 1 && c [0] == 'E');
}

bool ov_real (string c) { return c == "f" || c == "d"; }

bool ov_derived (CmmClass * base, CmmClass * cls)
{
   for (CmmClass * c = cls; c != nullptr; c = base_class (c))
      if (c == base) return true;
   return false;
}

/* ukazatel nebo pole (bez reference, const, typedef) */
static bool ov_is_ptr (CmmType * t)
{
   t = ov_strip (t);
   return t != nullptr && (t->toPointerDeclarator () != nullptr || t->toArrayDeclarator () != nullptr);
}

/* shoda argumentu s parametrem: vetsi = lepsi, zaporne = nelze */
int ov_arg_score (CmmType * param, CmmExpr * arg)
{
   if (arg == nullptr) return 0;
   // (c ? "a" : "b") - podle vetvi (literaly typ nemaji), horsi z obou
   while (arg->kind == subexprExpr && arg->toSubexprExpr ()->param != nullptr &&
          (arg->item_type == nullptr || arg->toSubexprExpr ()->param->kind == condExpr ||
           arg->toSubexprExpr ()->param->kind == subexprExpr))
      arg = arg->toSubexprExpr ()->param;
   if (arg->kind == condExpr && arg->toAssignmentExpr () != nullptr &&
       arg->toAssignmentExpr ()->middle != nullptr && arg->toAssignmentExpr ()->right != nullptr)
   {
      int m = ov_arg_score (param, arg->toAssignmentExpr ()->middle);
      int r = ov_arg_score (param, arg->toAssignmentExpr ()->right);
      return m < r ? m : r;
   }
   string pc = ov_code (param, false);
   string ac = "";
   if (arg->kind == stringValue) ac = "Pc";                 // "abc" - const char *
   else if (arg->kind == intValue) ac = "i";
   else if (arg->kind == realValue) ac = "d";
   else if (arg->kind == charValue) ac = "c";
   else if (arg->kind == simpleName && (get_simple_name (arg) == "nullptr" || get_simple_name (arg) == "NULL"))
      ac = "null";
   else if (arg->kind == simpleName && (get_simple_name (arg) == "true" || get_simple_name (arg) == "false"))
      ac = "b";
   else if (arg->item_type != nullptr) ac = ov_code (arg->item_type, false);
   else if (CmmCallExpr * call = arg->toCallExpr ())   // T (x) - typ zatim neurceny
      if (call->left != nullptr && call->left->item_decl != nullptr && call->left->item_decl->toClass () != nullptr)
         ac = ov_code (call->left->item_decl->toClass (), false);
   if (ac == "" || ac == "v") return 1;                    // typ nevime
   if (pc == ac) return 10;
   if (ov_integral (pc) && ov_integral (ac)) return 6;
   if ((ov_integral (pc) || ov_real (pc)) && (ov_integral (ac) || ov_real (ac))) return 4;
   if (pc == "S" && (ac == "Pc" || ac == "PKc")) return 5;  // string z char *
   // ukazatel podle typu - kod "P..." ma i trida (Price, Point)
   bool pptr = ov_is_ptr (param);
   bool aptr = arg->kind == stringValue || (arg->item_type != nullptr && ov_is_ptr (arg->item_type));
   if (pptr && ac == "null") return 5;
   // --lib-headers: the literal 0 for a pointer (qt_format_text (fnt, r, tf, 0, str, ...) with
   // const QTextOption * in one of two functions of the source - qpainter.cpp)
   if (pptr && cmm_lib_main != "" && arg->kind == intValue && arg->toIntValue () != nullptr && arg->toIntValue ()->value == "0") return 3;
   if (pc == "b" && aptr) return 2;
   // ukazatel / objekt odvozene tridy na bazi
   CmmClass * pcls = pptr ? class_of_ptr (ov_strip (param)) : class_of_type (param);
   CmmClass * acls = aptr ? class_of_ptr (ov_strip (arg->item_type)) : class_of_type (arg->item_type);
   if (pcls != nullptr && acls != nullptr && pptr == aptr && ov_derived (pcls, acls))
      return 7;
   // char * => const char * (pridani const v cili ukazatele)
   string pk = "";
   string ak = "";
   for (int i = 0; i < (int) pc.length (); i++) if (pc [i] != 'K') pk += pc [i];
   for (int i = 0; i < (int) ac.length (); i++) if (ac [i] != 'K') ak += ac [i];
   if (pk == ak && pptr) return 9;
   if (pptr && aptr && pk == "Pv") return 4;   // T * => void * / const void *
   // prevodni konstruktor T (x): hodnota, ktera neni objektem, pro parametr tridy (string ("abc"))
   if (! pptr && pcls != nullptr && acls == nullptr && converting_ctor_for (pcls, arg) != nullptr) return 3;
   // --lib-headers: a parameter of a class of the library (const QString &) in a function of the
   // compiled source takes what that class converts (QLatin1String, a text): the rules of the
   // functions of the library
   if (cmm_lib_main != "" && ! pptr && pcls != nullptr && is_cpp_class (pcls))
   {
      CppType pt;
      cpp_from_type (param, pt);
      CppArg ca = cpp_arg (arg);
      int cs = cpp_score (pt, ca, true);
      if (cs > 0) return cs < 3 ? cs : 3;
   }
   return -100;
}

/* konstruktor s jednim (povinnym) parametrem, ktery neni kopirovaci - prevod T (x) */
CmmSimpleDecl * converting_ctor (CmmClass * cls)
{
   if (cls == nullptr || is_cpp_class (cls)) return nullptr;
   Sequence <CmmSimpleDecl *> ctors;
   constructors (cls, ctors);
   for (int i = 0; i < ctors.size (); i++)
   {
      int req;
      CmmSimpleDecl * c = ctors.get (i);
      if (param_count (c, req) >= 1 && req <= 1 && c != user_copy_ctor (cls)) return c;
   }
   return nullptr;
}

/* prevodni konstruktor, jehoz parametr prijme hodnotu x (string (const char *) ano pro "ab",
   ne pro 2 - g++: f (1, 2) pro f (int, string) je chyba); x == nullptr => converting_ctor */
CmmSimpleDecl * converting_ctor_for (CmmClass * cls, CmmExpr * x)
{
   static int depth = 0;   // T (U u), U (T t) - prevody se nezacykli
   if (x == nullptr || depth > 2) return converting_ctor (cls);
   if (cls == nullptr || is_cpp_class (cls)) return nullptr;
   Sequence <CmmSimpleDecl *> ctors;
   constructors (cls, ctors);
   CmmSimpleDecl * found = nullptr;
   depth ++;
   for (int i = 0; i < ctors.size () && found == nullptr; i++)
   {
      int req;
      CmmSimpleDecl * c = ctors.get (i);
      if (param_count (c, req) >= 1 && req <= 1 && c != user_copy_ctor (cls))
      {
         CmmItemSect * ps = params_of (c);
         CmmSimpleDecl * p0 = ps != nullptr && ps->first != nullptr ? ps->first->toSimpleDecl () : nullptr;
         if (p0 == nullptr || ov_arg_score (p0->item_type, x) >= 0) found = c;
      }
   }
   depth --;
   return found;
}

bool ov_has_dots (CmmSimpleDecl * decl)
{
   if (params_of (decl) != nullptr)
      for (CmmItem * p = params_of (decl)->first; p != nullptr; p = p->next)
         if (p->toDotsParam () != nullptr) return true;
   return false;
}

/* shoda funkce s argumenty: zaporne = nelze volat */
int ov_score (CmmSimpleDecl * decl, Sequence <CmmExpr *> & args)
{
   int req;
   int cnt = param_count (decl, req);
   int n = args.size ();
   if (n < req) return -1000;
   if (n > cnt && ! ov_has_dots (decl)) return -1000;
   int score = 0;
   int k = 0;
   if (params_of (decl) != nullptr)
      for (CmmItem * p = params_of (decl)->first; p != nullptr && k < n; p = p->next)
         if (CmmSimpleDecl * s = p->toSimpleDecl ())
         {
            if (is_void_param (s)) continue;
            int a = ov_arg_score (s->item_type, args.get (k));
            if (a < 0) return -1000;
            score += a;
            k ++;
         }
   return score;
}

/* kod typu (ov_code) jako text pro hlaseni: int, char *, string, jmeno tridy */
string ov_code_text (string code)
{
   int ptr = 0;
   while (ptr < (int) code.length () && code [ptr] == 'P') ptr ++;
   string c = code.substr (ptr);
   string u = "";
   if (c.length () > 1 && c [0] == 'u' && c != "unsigned") { u = "unsigned "; c = c.substr (1); }
   string name = c;
   if (c == "i") name = "int";
   else if (c == "l") name = "long";
   else if (c == "x") name = "long long";
   else if (c == "s") name = "short";
   else if (c == "c") name = "char";
   else if (c == "b") name = "bool";
   else if (c == "f") name = "float";
   else if (c == "d") name = "double";
   else if (c == "v") name = "void";
   else if (c == "S") name = "string";
   else if (c.length () > 1 && c [0] == 'E') name = c.substr (1);
   name = u + name;
   for (int i = 0; i < ptr; i++) name += " *";
   return name;
}

/* signatura - typy parametru (i ..., const metoda) */
string ov_signature (CmmSimpleDecl * decl)
{
   return ov_params_signature (params_of (decl));
}

/* signatura seznamu parametru (i typu ukazatele na funkci: void (* p) (int)) */
string ov_params_signature (CmmItemSect * params)
{
   string sig = "";
   if (params != nullptr)
      for (CmmItem * p = params->first; p != nullptr; p = p->next)
      {
         if (CmmSimpleDecl * s = p->toSimpleDecl ())
         {
            if (is_void_param (s)) continue;
            sig += "_" + ov_code (s->item_type, true);
         }
         else if (p->toDotsParam () != nullptr) sig += "_z";
      }
   if (sig == "") sig = "_v";
   return sig;
}


/* ======================================================================

   Typy a deklarace (drive kopie v instr-asm.cc, basic.cc, llvm-ir.cc, c2c.cc)

   ====================================================================== */

/* typ bez reference, typedef, const a specifikace (static ...) */
CmmType * strip_type (CmmType * type)
{
   while (type != nullptr)
   {
      if (CmmReferenceDeclarator * ref = type->toReferenceDeclarator ())
         type = ref->type_from;
      else if (CmmTypedef * td = type->toTypedef ())
         type = td->item_type;
      else if (CmmConstSpecifier * c = type->toConstSpecifier ())
         type = c->type_spec;
      else if (CmmDeclSpec * d = type->toDeclSpec ())
         type = d->type_spec;
      else
         break;
   }
   return type;
}

CmmSimpleType * simple_type (CmmType * type)
{
   type = strip_type (type);
   return type == nullptr ? nullptr : type->toSimpleType ();
}

bool is_char_type (CmmType * type)
{
   CmmSimpleType * t = simple_type (type);
   return t != nullptr && t->a_char && ! t->a_int;
}

bool is_real_type (CmmType * type)
{
   CmmSimpleType * t = simple_type (type);
   return t != nullptr && (t->a_float || t->a_double || t->a_long_double);
}

bool is_float_type (CmmType * type)
{
   CmmSimpleType * t = simple_type (type);
   return t != nullptr && t->a_float;
}

bool is_unsigned_type (CmmType * type)
{
   CmmSimpleType * t = simple_type (type);
   return t != nullptr && t->a_unsigned;
}

bool is_void_type (CmmType * type)
{
   CmmSimpleType * t = simple_type (type);
   return t != nullptr && t->a_void;
}

bool is_array_type (CmmType * type)
{
   type = strip_type (type);
   return type != nullptr && type->toArrayDeclarator () != nullptr;
}

bool is_pointer_type (CmmType * type)
{
   type = strip_type (type);
   return type != nullptr && type->toPointerDeclarator () != nullptr;
}

/* prvek pole nebo cil ukazatele */
CmmType * elem_type (CmmType * type)
{
   type = strip_type (type);
   if (type != nullptr)
      if (CmmDeclarator * d = type->toDeclarator ())
         if (d->kind == arrayDeclarator || d->kind == pointerDeclarator)
            return d->type_from;
   return nullptr;
}

/* deklarace s referenci (T & x; i funkce T & f ()) */
bool is_ref_decl (CmmSimpleDecl * decl)
{
   for (CmmDeclarator * d = decl->declarator; d != nullptr; d = d->inner_declarator)
      if (d->kind == referenceDeclarator)
         return true;
   return false;
}

/* hodnota inicializace T x = value; (ne seznam) */
CmmExpr * simple_init (CmmSimpleDecl * decl)
{
   if (decl->init != nullptr && decl->init->value != nullptr)
      if (CmmInitSimple * s = decl->init->value->toInitSimple ())
         return s->inner_expr;
   return nullptr;
}

/* typ vysledku funkce (T & f () - reference) */
CmmType * decl_result_type (CmmSimpleDecl * d)
{
   if (d != nullptr && d->item_type != nullptr)
      if (CmmFunctionDeclarator * f = d->item_type->toFunctionDeclarator ())
         return f->type_from;
   return nullptr;
}

/* funkce vraci referenci (T & f ()) */
bool returns_ref (CmmDecl * decl)
{
   CmmSimpleDecl * simple = decl == nullptr ? nullptr : decl->toSimpleDecl ();
   if (simple == nullptr || ! simple->is_function || simple->item_type == nullptr) return false;
   CmmFunctionDeclarator * f = simple->item_type->toFunctionDeclarator ();
   return f != nullptr && f->type_from != nullptr && f->type_from->toReferenceDeclarator () != nullptr;
}

/* parametry (bez f (void)), vararg: ... - i nepojmenovane (M (void (*) ()) - zabiraji argument) */
void param_list (CmmSimpleDecl * d, Sequence <CmmSimpleDecl *> & result, bool & vararg)
{
   vararg = false;
   CmmItemSect * params = d == nullptr ? nullptr : params_of (d);
   if (params != nullptr)
      for (CmmItem * p = params->first; p != nullptr; p = p->next)
      {
         if (p->toDotsParam () != nullptr) { vararg = true; continue; }
         if (CmmSimpleDecl * s = p->toSimpleDecl ())
            if (! is_void_param (s))
               result.add (s);
      }
}

/* typ ze specifikace (new T, (T) x, sizeof (T)): jmeno tridy => trida, typedef => typ */
CmmType * spec_type (CmmType * spec)
{
   // typename QVector <T>::const_iterator it (outside of a template pattern: the named type)
   if (spec != nullptr)
      if (CmmTypename * tn = spec->toTypename ())
         if (tn->qual_name != nullptr) return spec_type (tn->qual_name);
   if (spec != nullptr)
      if (CmmName * n = spec->toName ())
      {
         if (CmmClass * cls = convClass (n->item_decl)) return cls;
         if (n->item_decl != nullptr)
            if (CmmTypedef * td = n->item_decl->toTypedef ()) return td->item_type;
      }
   return spec;
}

/* volana deklarace (o.f (), p->f (), T::f (), f ()) */
CmmSimpleDecl * called_decl (CmmCallExpr * call)
{
   CmmExpr * left = call->left;
   // (*p) (x), (*T::p) (x): the variable with the pointer to the function (its type gives the
   // parameters and the result - an object result needs a place in the caller)
   for (int guard = 0; left != nullptr && guard < 10 && (left->kind == subexprExpr || left->kind == derefExpr); guard ++)
   {
      CmmExpr * inner = left->kind == subexprExpr ? left->toSubexprExpr ()->param : left->toDerefExpr ()->param;
      if (inner == nullptr) break;
      left = inner;
   }
   CmmDecl * decl = left->item_decl;
   if (CmmAccessExpr * access = left->toAccessExpr ())
   {
      decl = access->field_name->item_decl;
      if (decl == nullptr) decl = access->item_decl;
   }
   else if (CmmCompoundName * cn = left->toCompoundName ())
   {
      if (decl == nullptr) decl = cn->right->item_decl;
   }
   return convSimpleDecl (decl);
}

/* The value is stored elsewhere (an l-value or a reference result), so object
   values must be copied rather than moved. Shared by the pasm backend; the
   other generators keep their own entry points. */
bool aliases_storage (CmmExpr * expr)
{
   if (expr == nullptr) return false;
   if (is_lvalue_expr (expr)) return true;
   if (CmmSubexprExpr * sub = expr->toSubexprExpr ()) return aliases_storage (sub->param);
   if (expr->kind == condExpr)
   {
      CmmBinaryExpr * c = expr->toBinaryExpr ();
      CmmAssignmentExpr * ce = expr->toAssignmentExpr ();
      if (ce != nullptr && ce->middle != nullptr)
         return aliases_storage (ce->middle) || aliases_storage (c->right);
   }
   if (CmmCallExpr * call = expr->toCallExpr ())
   {
      CmmSimpleDecl * d = called_decl (call);
      if (d != nullptr && returns_ref (d)) return true;
   }
   return false;
}

/* ======================================================================

   Celociselne konstanty (prvni faze, drive const_value v instr-asm.cc
   a llvm-ir.cc, enum_value i v basic.cc): literaly, polozky vyctu
   (hodnota nebo predchozi + 1), const int N, T::x, p->x (static const),
   (T) x, unarni a binarni operatory; sizeof pocita generator (ConstSizes -
   velikosti typu se mezi generatory lisi), jinak sizeof neni konstanta

   ====================================================================== */

/* 10, 0x1f, 017, 10L, 10u, 0xF000000000000000UL (strtoll by dal LLONG_MAX) */
long long int_literal (string text)
{
   while (text.length () > 0)
   {
      char c = text [text.length () - 1];
      if (c == 'l' || c == 'L' || c == 'u' || c == 'U') text = text.substr (0, text.length () - 1);
      else break;
   }
   return (long long) strtoull (text.c_str (), nullptr, 0);
}

/* znakovy literal jako v C: typ int, hodnota znaku char - na x86 se znamenkem
   ('\xff' == -1, 'a' == 97); escape: \n \t \r \a \b \f \v, \ooo (nejvys 3 oktalove
   cislice), \xhh, jinak znak za \ ('\'', '\\', '\"', '\?') */
long long char_literal (string text)
{
   if (text.length () >= 2 && text [0] == '\'') text = text.substr (1, text.length () - 2);
   if (text.length () == 0) return 0;
   int v = (unsigned char) text [0];
   if (text [0] == '\\' && text.length () >= 2)
   {
      char c = text [1];
      size_t i = 2;
      switch (c)
      {
         case 'n': v = '\n'; break;
         case 't': v = '\t'; break;
         case 'r': v = '\r'; break;
         case 'a': v = '\a'; break;
         case 'b': v = '\b'; break;
         case 'f': v = '\f'; break;
         case 'v': v = '\v'; break;
         case 'x':
            v = 0;
            while (i < text.length () && isxdigit ((unsigned char) text [i]))
            {
               char h = text [i ++];
               v = v * 16 + (isdigit ((unsigned char) h) ? h - '0' : (tolower (h) - 'a' + 10));
            }
            break;
         default:
            if (c >= '0' && c <= '7')
            {
               v = c - '0';
               for (int k = 0; k < 2 && i < text.length () && text [i] >= '0' && text [i] <= '7'; k++)
                  v = v * 8 + (text [i ++] - '0');
            }
            else
               v = (unsigned char) c;
            break;
      }
   }
   return (signed char) v;
}

/* const T (i static const T) */
bool is_const_spec (CmmExpr * type)
{
   if (type == nullptr) return false;
   // (static static const T x: the text of an instance of a template writes the specifier twice)
   for (int guard = 0; guard < 5 && type != nullptr && type->toDeclSpec () != nullptr; guard ++)
   {
      CmmDeclSpec * d = type->toDeclSpec ();
      type = d->type_spec == nullptr ? nullptr : d->type_spec->toExpr ();
   }
   return type != nullptr && type->toConstSpecifier () != nullptr;
}

/* --wide-int: mezivysledky 64bitove (generator, ktery to podporuje) */
static bool const_wide (ConstSizes * sizes)
{
   return sizes != nullptr && sizes->wide ();
}

/* hodnota konstanty deklarovane const T x = ... (ne pole, ne ukazatel) */
static bool const_decl_value (CmmDecl * decl, long long & v, ConstSizes * sizes)
{
   if (decl == nullptr) return false;
   if (CmmEnumItem * e = decl->toEnumItem ())
      return enum_item_value (e, v, sizes);
   if (CmmSimpleDecl * s = decl->toSimpleDecl ())
      if (! s->is_function && s->type_spec != nullptr && is_const_spec (s->type_spec) &&
          ! is_array_type (s->item_type) && ! is_pointer_type (s->item_type))   // const T * p - promenna
         return const_int_value (simple_init (s), v, sizes);
   return false;
}

bool enum_item_value (CmmEnumItem * item, long long & v, ConstSizes * sizes)
{
   // hodnota = init_value nebo predchozi + 1
   if (item->init_value != nullptr)
      return const_int_value (item->init_value, v, sizes);
   if (item->prev == nullptr) { v = 0; return true; }
   long long p;
   if (! enum_item_value (item->prev, p, sizes)) return false;
   v = p + 1;
   return true;
}

int cpp_lib_typeinfo (CmmExpr * e, long long & value);   // cpp-common.cc

bool const_int_value (CmmExpr * expr, long long & v, ConstSizes * sizes)
{
   if (expr == nullptr) return false;
   if (is_real_type (expr->item_type)) return false;   // plovouci carka - za behu
   CmmKind kind = expr->kind;
   // --lib-headers: QTypeInfo <T>::isLarge ... of Qt by its rules (cpp-common.cc), not by the
   // enum of an instance that can be made from the wrong pattern
   if (kind == compoundName && cmm_lib_main != "")
   {
      int tk = cpp_lib_typeinfo (expr, v);
      if (tk == 1) return true;
      if (tk == 2) return false;
   }
   if (kind == intValue) { v = int_literal (expr->toIntValue ()->value); return true; }
   // & ((S *) 0)->m - a pointer to a data member (lower_member_pointer in comp.cc): the offset of m
   if (kind == addrExpr)
   {
      CmmExpr * p = expr->toAddrExpr ()->param;
      while (p != nullptr && p->kind == subexprExpr) p = p->toSubexprExpr ()->param;
      CmmAccessExpr * a = p != nullptr && p->kind == ptrFieldExpr ? p->toAccessExpr () : nullptr;
      CmmExpr * obj = a != nullptr ? a->left : nullptr;
      while (obj != nullptr && obj->kind == subexprExpr) obj = obj->toSubexprExpr ()->param;
      long long zero = 1;
      if (obj != nullptr && obj->kind == castExpr && const_int_value (obj->toCastExpr ()->right, zero, sizes) && zero == 0)
      {
         CmmDecl * d = a->field_name != nullptr && a->field_name->item_decl != nullptr ? a->field_name->item_decl : a->item_decl;
         CmmSimpleDecl * f = d != nullptr ? d->toSimpleDecl () : nullptr;
         if (f != nullptr && ! f->is_function && is_field (f) && ! is_static_field (f)) { v = c_field_offset (f); return true; }
      }
   }
   if (kind == charValue) { v = char_literal (expr->toCharValue ()->value); return true; }
   if (kind == sizeofExpr)
      return sizes != nullptr && sizes->size_of (expr->toSizeofExpr (), v);
   if (kind == simpleName)
   {
      string id = expr->toSimpleName ()->id;
      if (id == "true") { v = 1; return true; }
      if (id == "false" || id == "nullptr" || id == "NULL") { v = 0; return true; }
      return const_decl_value (expr->item_decl, v, sizes);
   }
   if (kind == compoundName || kind == fieldExpr || kind == ptrFieldExpr)
   {
      // T::x, A::X, N::P (vycet ve tride), string::npos, p->max (static const)
      CmmExpr * right = kind == compoundName ? (CmmExpr *) expr->toCompoundName ()->right
                                             : (CmmExpr *) expr->toAccessExpr ()->field_name;
      CmmDecl * decl = right != nullptr && right->item_decl != nullptr ? right->item_decl : expr->item_decl;
      if (kind != compoundName && decl != nullptr && decl->toEnumItem () == nullptr && ! is_static_field (decl))
         return false;   // o.x - polozka objektu
      return const_decl_value (decl, v, sizes);
   }
   // static_cast <char> (NotName) - the value of a constant (static const char NotN = ...; in
   // the tables of the sources of Qt 4)
   if (kind == modernCastExpr && cmm_lib_main != "")
      if (CmmModernCastExpr * mc = expr->toModernCastExpr ())
         if (mc->param != nullptr && ! is_real_type (mc->param->item_type) && ! is_pointer_type (mc->param->item_type) &&
             ! is_pointer_type (expr->item_type))
            return const_int_value (mc->param, v, sizes);
   // E (n) with an enum (#define PPK_CupsOptions QPrintEngine::PrintEnginePropertyKey (0xfe00) of
   // qpdf_p.h, used after case): the value of n
   if (kind == callExpr && cmm_lib_main != "")
      if (CmmCallExpr * ec = expr->toCallExpr ())
         if (ec->left != nullptr && ec->param_list != nullptr && ec->param_list->first != nullptr && ec->param_list->first->next == nullptr)
         {
            CmmDecl * ed = ec->left->item_decl;
            if (ed == nullptr && ec->left->toCompoundName () != nullptr && ec->left->toCompoundName ()->right != nullptr)
               ed = ec->left->toCompoundName ()->right->item_decl;
            CmmExpr * ea = ec->param_list->first->toExpr ();
            if (ed != nullptr && ed->toEnum () != nullptr && ea != nullptr) return const_int_value (ea, v, sizes);
         }
   if (kind == subexprExpr) return const_int_value (expr->toSubexprExpr ()->param, v, sizes);
   if (kind == plusExpr || kind == minusExpr || kind == bitNotExpr || kind == logNotExpr)
   {
      long long a;
      if (! const_int_value (expr->toUnaryExpr ()->param, a, sizes)) return false;
      v = c_int_unary (kind, a, expr->item_type, const_wide (sizes));
      return true;
   }
   if (kind == castExpr)
   {
      CmmCastExpr * c = expr->toCastExpr ();
      if (is_real_type (c->right->item_type)) return false;
      if (! const_int_value (c->right, v, sizes)) return false;
      // (char) 300, (uint32_t) -5, (int) 4294967297L - sirka ciloveho typu
      if (CmmSubexprExpr * s = c->left->toSubexprExpr ())
         if (s->param != nullptr && (s->ptr == nullptr || s->ptr->first == nullptr))
            if (CmmSimpleType * st = simple_type (spec_type (s->param)))
               if (st->a_bool) v = v != 0;   // (bool) 0x100 => 1
               else if (! st->a_void && ! st->a_long && ! st->a_long_long &&
                   ! st->a_float && ! st->a_double && ! st->a_long_double)
               {
                  int bits = (st->a_char && ! st->a_int) ? 8 : st->a_short ? 16 : 32;
                  unsigned long long mask = bits == 8 ? 0xFFUL : bits == 16 ? 0xFFFFUL : 0xFFFFFFFFUL;
                  unsigned long long u = (unsigned long long) v & mask;
                  if (! st->a_unsigned && (u >> (bits - 1)) != 0) u = u | ~ mask;   // znamenko
                  v = (long long) u;
               }
      return true;
   }
   // static_cast <size_type> (- 1) (std::string::npos of libstdc++): the value, for a type of 8 bytes
   if (kind == modernCastExpr && cmm_lib_main != "")
      if (CmmModernCastExpr * mc = expr->toModernCastExpr ())
         if (mc->param != nullptr && ! is_real_type (mc->param->item_type) &&
             (expr->item_type == nullptr || (! is_real_type (expr->item_type) && c_type_size (expr->item_type) == 8)))
            return const_int_value (mc->param, v, sizes);
   // --lib-headers (the static data of moc): offsetof (T, member), that is __builtin_offsetof,
   // and a conversion written as a call of an integer type, qptrdiff (n)
   if (kind == callExpr && cmm_lib_main != "")
      if (CmmCallExpr * call = expr->toCallExpr ())
         if (call->left != nullptr && call->param_list != nullptr && call->param_list->first != nullptr)
         {
            CmmItem * p1 = call->param_list->first;
            CmmItem * p2 = p1->next;
            CmmName * ln = call->left->toName ();
            if (ln != nullptr && ln->toSimpleName () != nullptr && ln->toSimpleName ()->id == "__builtin_offsetof")
            {
               if (p2 == nullptr || p2->next != nullptr || p1->toExpr () == nullptr || p2->toExpr () == nullptr) return false;
               CmmExpr * te = p1->toExpr ();
               CmmClass * cls = complete_class (convClass (te->item_decl));
               if (cls == nullptr) cls = complete_class (class_of_type (te->item_type));
               CmmSimpleName * mn = p2->toExpr ()->toSimpleName ();
               if (cls == nullptr || mn == nullptr) return false;
               CmmSimpleDecl * f = field_by_name (cls, mn->id);
               if (f == nullptr || ! is_field (f)) return false;
               v = c_field_offset (f);
               return v >= 0;
            }
            if (ln != nullptr && p2 == nullptr && p1->toExpr () != nullptr && ln->item_decl != nullptr)
               if (CmmTypedef * td = ln->item_decl->toTypedef ())
                  if (td->item_type != nullptr && ! is_real_type (td->item_type) && ! is_pointer_type (td->item_type) &&
                      class_of_type (td->item_type) == nullptr && c_type_size (td->item_type) == 8)
                     return const_int_value (p1->toExpr (), v, sizes);
         }
   // c ? a : b with a constant condition: the value of the branch selected
   // (Q_DECLARE_TYPEINFO (QColor, QT_VERSION >= ... ? Q_MOVABLE_TYPE : Q_RELOCATABLE_TYPE))
   if (kind == condExpr)
      if (CmmAssignmentExpr * c = expr->toAssignmentExpr ())
      {
         long long cond;
         if (c->left == nullptr || c->middle == nullptr || c->right == nullptr || ! const_int_value (c->left, cond, sizes)) return false;
         CmmExpr * branch = cond != 0 ? c->middle : c->right;
         if (is_real_type (branch->item_type)) return false;
         return const_int_value (branch, v, sizes);
      }
   if (CmmBinaryExpr * b = expr->toBinaryExpr ())
   {
      if (kind >= assignExpr && kind <= orAssignExpr) return false;
      if (is_real_type (b->left->item_type) || is_real_type (b->right->item_type)) return false;
      if (kind == condExpr || kind == commaExpr) return false;
      long long a, c;
      if (! const_int_value (b->left, a, sizes) || ! const_int_value (b->right, c, sizes)) return false;
      return c_int_op (kind, a, c, b->left->item_type, b->right->item_type, expr->item_type, const_wide (sizes), v);
   }
   return false;
}

/* --wide-int (cmm_main.cc): mezivysledky int 64bitove (generatory x86-64, basic) */
bool cmm_wide_int = false;
// string je vzdy trida C-- (R9): lib/cmm-string-rc.h nebo (--plain-string) lib/cmm-string.h
bool cmm_mangle_itanium = false;   // --mangle=itanium, CMM_MANGLE=itanium: jmena funkci podle Itanium ABI
bool cmm_import_classes = false;   // --import-classes, CMM_IMPORT_CLASSES=1 (jinak jen jasny C--)
bool cmm_rc_string = true;       // trida nad cm_string (lib/cmm-string-rc.h); --plain-string: false

/* ======================================================================

   Rozlozeni dat jako v C na x86-64 (spolecne pro nasm, pasm, asm64, asmjit a basic;
   c2c a LLVM ho dostanou od prekladace C / LLVM): char a bool 1 bajt, short 2,
   int, unsigned, vycet a float 4, long, long long, ukazatel a double 8; polozky
   tridy s prirozenym zarovnanim,
   velikost tridy zaokrouhlena na jeji zarovnani; [baze] [vptr, zavadi-li ho trida]
   [polozky]; std::string 8 (char *), trida C++ (Qt) podle atributu size a align z pluginu gcc

   ====================================================================== */

/* "text" s pokracovanim "ab" "cd" a escape sekvencemi => bajty (bez koncove nuly) */
string string_literal_bytes (CmmStringValue * sv)
{
   string text = sv->value;
   if (sv->cont != nullptr)
      for (CmmStringItem * it = sv->cont->first; it != nullptr; it = it->next)
      {
         string more = it->value;
         text = text.substr (0, text.length () - 1) + more.substr (1);
      }
   if (text.length () >= 2 && text [0] == '"') text = text.substr (1, text.length () - 2);
   string result = "";
   int n = text.length ();
   for (int i = 0; i < n; i++)
   {
      char c = text [i];
      if (c != '\\' || i + 1 >= n) { result += c; continue; }
      int start = i;
      i ++;
      // jeden znak escape sekvence: \n, \x41, \101 ... (char_literal)
      int end = i + 1;
      if (text [i] == 'x')
         while (end < n && isxdigit ((unsigned char) text [end])) end ++;
      else if (text [i] >= '0' && text [i] <= '7')
         while (end < n && end < i + 3 && text [end] >= '0' && text [end] <= '7') end ++;
      result += (char) char_literal (text.substr (start, end - start));
      i = end - 1;
   }
   return result;
}

/* sizeof v konstantach podle tohoto rozlozeni (meze poli) */
class CSizes : public ConstSizes
{
public:
   bool size_of (CmmSizeofExpr * e, long long & v) override { return c_sizeof (e, v); }
};

/* objekt az pri prvnim pouziti: globalni objekt s vptr v souboru bez main samopreklad
   nekonstruuje */
static CSizes * c_sizes_obj = nullptr;

static ConstSizes * c_sizes ()
{
   if (c_sizes_obj == nullptr) c_sizes_obj = new CSizes;
   return c_sizes_obj;
}

static long attr_long (CmmClass * cls, string name, long dflt)
{
   string v = attr_value (complete_class (cls)->attr, name);
   if (name == "size") v = cpp_size (cls);        // (class of a library header: computed layout)
   else if (name == "align") v = cpp_align (cls);
   long n = 0;
   bool ok = false;
   if (v != "") StrToLong (v, n, ok);
   return ok ? n : dflt;
}

static long round_up (long n, long a)
{
   return a <= 1 ? n : (n + a - 1) / a * a;
}

/* skalarni typ, trida nebo pole: velikost (align = false) nebo zarovnani (true) */
static long c_type_info (CmmType * type, bool align)
{
   type = strip_type (type);
   if (type != nullptr && type->toName () != nullptr)
   {
      CmmType * t = spec_type (type);   // jmeno tridy, typedef
      if (t != type) return c_type_info (t, align);
   }
   if (type == nullptr) return 8;
   if (CmmArrayDeclarator * a = type->toArrayDeclarator ())
   {
      if (a->lim == nullptr) return 8;   // int a [] (parametr) - ukazatel
      if (align) return c_type_info (a->type_from, true);
      long long n = 0;
      if (! const_int_value (a->lim, n, c_sizes ())) error ("Array size must be constant");
      return n * c_type_info (a->type_from, false);
   }
   if (type->toPointerDeclarator () != nullptr || type->toFunctionDeclarator () != nullptr) return 8;
   if (type->toEnum () != nullptr) return 4;
   if (CmmClass * cls = type->toClass ())
   {
      cls = complete_class (cls);
      cpp_lib_require_layout (cls);   // class of a library header: its layout must be known
      if (cpp_lib_known_size (cls) > 0) return cpp_lib_known_size (cls);   // QFlags <E>
      if (is_cpp_class (cls)) return align ? attr_long (cls, "align", 8) : attr_long (cls, "size", 8);
      c_class_layout (cls);
      return align ? cls->layout_align : cls->layout_size;
   }
   if (CmmSimpleType * st = type->toSimpleType ())
   {
      if (st->a_bool || st->a_void) return 1;
      if (st->a_char && ! st->a_int) return 1;
      if (st->a_short) return 2;
      if (st->a_float && ! st->a_double) return 4;
      if (st->a_double || st->a_long_double || st->a_long || st->a_long_long) return 8;
      return 4;   // int, unsigned, signed, wchar_t
   }
   return 8;
}

long c_type_size (CmmType * type) { return c_type_info (type, false); }
long c_type_align (CmmType * type) { return c_type_info (type, true); }

/* velikost promenne: reference 8, pole bez meze podle inicializace (char t [] = "abc") */
long c_decl_size (CmmSimpleDecl * decl)
{
   if (is_ref_decl (decl)) return 8;
   CmmType * type = strip_type (decl->item_type);
   if (type != nullptr)
      if (CmmArrayDeclarator * a = type->toArrayDeclarator ())
         if (a->lim == nullptr)
         {
            long esize = c_type_size (a->type_from);
            CmmInitItem * init = decl->init != nullptr ? decl->init->value : nullptr;
            if (init != nullptr)
            {
               if (CmmInitList * list = init->toInitList ())
               {
                  long n = 0;
                  for (CmmInitItem * it = list->first; it != nullptr; it = it->next) n ++;
                  return n * esize;
               }
               if (CmmExpr * e = simple_init (decl))
                  if (e->kind == stringValue)
                     return (string_literal_bytes (e->toStringValue ()).length () + 1) * esize;
            }
            return 8;   // int a [] (parametr) - ukazatel
         }
   return c_type_size (decl->item_type);
}

long c_decl_align (CmmSimpleDecl * decl)
{
   if (is_ref_decl (decl)) return 8;
   return c_type_align (decl->item_type);
}

/* --lib-headers: an anonymous union or struct in a class of the source (struct Operator { ...;
   union { LinearGradientValues linear; RadialGradientValues radial; }; }; of qdrawhelper.cpp):
   it has its place in the object as a member without a name - its members are members of the
   class at that place. (It had no place: the struct was smaller and op.linear was at the start
   of the object.) A class with a declarator - struct { ... } x; struct { ... } * p; - is the
   type of that member. */
static Dictionary <CmmClass *, long> c_anon_offset;   // anonymous member class => its offset in the class around it

static bool c_anon_member (CmmClass * cls, CmmClass * inner)
{
   if (cmm_lib_main == "" || inner == nullptr || inner->item_name != "" || inner->members == nullptr) return false;
   if (cmm_lib_named_member.contains (inner)) return false;
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * decl = item->toSimpleDecl ())
      {
         CmmType * t = decl->item_type;
         for (int guard = 0; t != nullptr && guard < 20; guard ++)
         {
            t = strip_type (t);
            if (t == nullptr) break;
            if (CmmArrayDeclarator * a = t->toArrayDeclarator ()) t = a->type_from;
            else if (CmmPointerDeclarator * p = t->toPointerDeclarator ()) t = p->type_from;
            else if (CmmReferenceDeclarator * r = t->toReferenceDeclarator ()) t = r->type_from;
            else break;
         }
         if (t != nullptr && t->toClass () == inner) return false;   // the type of a member
      }
   return true;
}

/* [baze] [vptr] [polozky s prirozenym zarovnanim]; velikost na zarovnani tridy */
void c_class_layout (CmmClass * cls)
{
   cls = complete_class (cls);
   if (cls == nullptr || cls->layout_state != 0) return;
   cls->layout_state = 1;   // rekurze (ukazatel na sebe nevadi)
   cls->layout_size = 8;
   cls->layout_align = 8;
   cls->layout_vptr = -1;
   cpp_lib_require_layout (cls);   // class of a library header: its layout must be known
   // --lib-headers: a class of the compiled source with more bases (QObject and QCache <K, T>):
   // only the first base would be in the object
   if (cmm_lib_main != "" && ! cmm_lib_file (cls->src_file) && cls->base_list != nullptr &&
       cls->base_list->first != nullptr && cls->base_list->first->next != nullptr)
      error ("Class " + cls->item_name + " of the compiled source has more base classes (not supported)");
   if (is_cpp_class (cls))
   {
      cls->layout_size = attr_long (cls, "size", 8);
      cls->layout_align = attr_long (cls, "align", 8);
      cls->layout_state = 2;
      return;
   }
   CmmClass * base = base_class (cls);
   long off = 0;
   long align = 1;
   if (base != nullptr)
   {
      off = c_type_size (base);
      align = c_type_align (base);
   }
   if (has_vptr (cls) && ! has_vptr (base))
   {
      off = round_up (off, 8);
      cls->layout_vptr = off;
      off += 8;
      align = 8;
   }
   // union: every member at the start, the size of the largest one (the members were laid
   // one after another as in a struct: u.d = 1.0 did not change u.bits)
   bool is_union = cls->style == unionStyle;
   bool packed = cmm_class_packed.contains (cls);   // __attribute__ ((packed)): no padding
   long union_start = off;
   long union_end = off;
   if (cls->members != nullptr)
      for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      {
         if (CmmSimpleDecl * decl = item->toSimpleDecl ())
            if (is_field (decl))
            {
               long a = packed ? 1 : c_decl_align (decl);
               // (a bit field of a class of the source is a whole member of its type - the layout
               //  is not the one of gcc, packed or not: such a struct must not leave its unit)
               // T data []; at the end of a structure of C (struct packet of packetfs.c of
               // ToaruOS): no place in the object, the alignment of T - not a pointer of 8 bytes
               // (sizeof (struct packet) was 24 instead of 16)
               CmmArrayDeclarator * flex = ! is_ref_decl (decl) && decl->item_type != nullptr ? decl->item_type->toArrayDeclarator () : nullptr;
               if (flex != nullptr && flex->lim != nullptr) flex = nullptr;
               if (flex != nullptr && ! packed) a = c_type_align (flex->type_from);
               if (is_union) off = union_start;
               off = round_up (off, a);
               decl->layout_offset = off;
               off += flex != nullptr ? 0 : c_decl_size (decl);
               if (off > union_end) union_end = off;
               if (a > align) align = a;
            }
         if (CmmClass * inner = item->toClass ())
            if (c_anon_member (cls, inner))
            {
               c_class_layout (inner);
               long a = packed ? 1 : inner->layout_align;
               if (is_union) off = union_start;
               off = round_up (off, a);
               c_anon_offset.store (inner, off);
               off += inner->layout_size;
               if (off > union_end) union_end = off;
               if (a > align) align = a;
            }
      }
   if (is_union) off = union_end;
   if (cmm_class_aligned.contains (cls) && cmm_class_aligned.get (cls) > align) align = cmm_class_aligned.get (cls);
   cls->layout_align = align;
   cls->layout_size = off > 0 ? round_up (off, align) : 1;
   cls->layout_state = 2;
}

long c_class_size (CmmClass * cls)
{
   return c_type_size (cls);
}

/* posun polozky (i v bazi - posun v objektu baze, baze je na zacatku) */
long c_field_offset (CmmSimpleDecl * field)
{
   c_class_layout (member_class (field));
   // class of a library header: offset from the computed layout of C++ (cpp-lib.cc)
   if (CmmClass * fc = member_class (field))
      if (cmm_lib_dirs.size () > 0 && cmm_lib_file (fc->src_file))
      {
         long off = cpp_lib_field_offset (field);
         long unit_off = 0, unit_size = 0, shift = 0, width = 0;
         if (off < 0 && cpp_lib_bit_field (field, unit_off, unit_size, shift, width))
            return unit_off;   // bit field: the unit it is read and written through (generator)
         if (off < 0)
            error ("Member " + field->item_name + " of the class " + fc->item_name +
                   " of a library header: its place in the object is not known (bit field or class without a layout" +
                   (cpp_lib_layout (fc) != nullptr && cpp_lib_layout (fc)->why != "" ? ": " + cpp_lib_layout (fc)->why : string ("")) + ")");
         return off;
      }
   // (a member of an anonymous union or struct of a class of the source: the place of that one)
   long anon = 0;
   if (cmm_lib_main != "")
      for (CmmClass * fc = member_class (field); fc != nullptr && fc->item_name == ""; )
      {
         CmmClass * oc = fc->item_context != nullptr ? fc->item_context->toClass () : nullptr;
         if (oc == nullptr) break;
         c_class_layout (oc);
         if (! c_anon_offset.contains (fc)) break;
         anon += c_anon_offset.get (fc);
         fc = oc;
      }
   return field->layout_offset + anon;
}

/* posun vptr (trida, ktera ho zavedla - vptr_root) */
long c_vptr_offset (CmmClass * cls)
{
   CmmClass * root = vptr_root (complete_class (cls));
   c_class_layout (root);
   return root->layout_vptr;
}

/* sizeof (T), sizeof (T *), sizeof x */
bool c_sizeof (CmmSizeofExpr * e, long long & v)
{
   CmmExpr * x = e->value;
   CmmType * t = nullptr;
   if (CmmSubexprExpr * sub = x->toSubexprExpr ())
   {
      CmmExpr * p = sub->param;
      bool ptr = sub->ptr != nullptr && sub->ptr->first != nullptr;
      bool is_type = p != nullptr && (p->toSimpleType () != nullptr || p->toDeclSpec () != nullptr ||
                                      p->toConstSpecifier () != nullptr);
      if (p != nullptr && p->toName () != nullptr && p->item_decl != nullptr &&
          (p->item_decl->toClass () != nullptr || p->item_decl->toTypedef () != nullptr))
         is_type = true;
      if (is_type)
      {
         if (ptr) { v = 8; return true; }
         t = spec_type (p);
      }
      else if (p != nullptr)
         x = p;
   }
   if (t == nullptr)
   {
      if (x->kind == simpleName)
         if (CmmSimpleDecl * d = convSimpleDecl (x->item_decl))
            if (! d->is_function)
            {
               v = is_ref_decl (d) ? c_type_size (d->item_type) : c_decl_size (d);
               return true;
            }
      t = x->item_type;
   }
   if (t == nullptr) return false;
   v = c_type_size (t);
   return true;
}

/* ======================================================================

   Sablony (2026-11-15) - jednoducha varianta: sablony trid a funkci v hlavnim
   souboru se rozvinou v textu programu (tpl_expand) a pak se preklada obycejny
   C-- bez sablon (vsechny generatory beze zmeny).  Odvozeni argumentu funkcni
   sablony z typu argumentu volani (maxi (1, 2) => maxi_int) dava prvni pruchod
   (parser + resolve_types na puvodnim textu, tpl_deduce_calls).

   ====================================================================== */

/* --- prvni pruchod: volani funkcnich sablon s odvozenymi argumenty --- */

static string tpl_simple_text (CmmSimpleType * st)
{
   string u = st->a_unsigned ? "unsigned " : "";
   if (st->a_void) return "void";
   if (st->a_bool) return "bool";
   if (st->a_char && ! st->a_int) return u + "char";
   if (st->a_short) return u + "short";
   if (st->a_long_long) return u + "long long";
   if (st->a_long) return u + "long";
   if (st->a_float) return "float";
   if (st->a_long_double) return "long double";
   if (st->a_double) return "double";
   return u + "int";
}

/* typ jako text C-- (top: const na nejvyssi urovni se vynecha - parametr hodnotou) */
static string tpl_type_text (CmmType * t, bool top)
{
   if (t == nullptr) return "";
   if (CmmReferenceDeclarator * r = t->toReferenceDeclarator ())
   {
      // (the real libstdc++: a reference as an argument of a template stays one -
      // _Deque_iterator <T, T &, T *>: its operator * returns the second argument)
      string s = tpl_type_text (r->type_from, top && ! (cmm_lib_main != "" && cmm_imacros != ""));
      if (! top && s != "" && cmm_lib_main != "" && cmm_imacros != "") return s + " &";
      return s;
   }
   if (CmmPointerDeclarator * p = t->toPointerDeclarator ())
   {
      string s = tpl_type_text (p->type_from, false);
      return s == "" ? string ("") : s + " *";
   }
   if (CmmArrayDeclarator * a = t->toArrayDeclarator ())
   {
      string s = tpl_type_text (a->type_from, false);
      return s == "" ? string ("") : s + " *";
   }
   if (CmmConstSpecifier * c = t->toConstSpecifier ())
   {
      string s = tpl_type_text (c->type_spec, false);
      if (top || s == "") return s;
      return "const " + s;
   }
   if (CmmDeclSpec * d = t->toDeclSpec ()) return tpl_type_text (d->type_spec, top);
   if (CmmSimpleType * st = t->toSimpleType ()) return tpl_simple_text (st);
   if (CmmTemplateName * tn = t->toTemplateName ())
   {
      string result = get_name (tn->left) + " <";
      bool any = false;
      for (CmmTemplateArg * a = tn->template_args != nullptr ? tn->template_args->first : nullptr; a != nullptr; a = a->next)
      {
         string s = "";
         if (CmmSimpleDecl * sd = a->value != nullptr ? a->value->toSimpleDecl () : nullptr)
         {
            CmmType * at = sd->item_type != nullptr ? sd->item_type : sd->type_spec;
            // (--lib-headers) an argument that is a template with arguments not known yet
            // (std::allocator <std::pair <const _Key, _Tp> > in a pattern): its type is the
            // template itself - the text as it is written, with the arguments
            if (cmm_lib_main != "" && sd->item_type != nullptr && sd->type_spec != nullptr)
               if (CmmClass * ac = sd->item_type->toClass ())
                  if (ac->template_decl != nullptr) at = sd->type_spec;
            // (--lib-headers) const T as an argument (std::pair <const Key, T>): the type of the
            // argument is T alone - the text as it is written; pair <const int, int> and
            // pair <int, int> are two instances
            if (cmm_lib_main != "" && sd->item_type != nullptr && sd->type_spec != nullptr && sd->type_spec->toConstSpecifier () != nullptr &&
                sd->item_type->toPointerDeclarator () == nullptr && sd->item_type->toReferenceDeclarator () == nullptr &&
                sd->item_type->toArrayDeclarator () == nullptr)
               at = sd->type_spec;
            s = tpl_type_text (at, false);
         }
         if (s == "") return "";
         result = result + (any ? ", " : " ") + s;
         any = true;
      }
      return result + " >";
   }
   // ns::Pair <const K, V>: the template name after the qualifier, with its arguments
   if (t->kind == compoundName && cmm_lib_main != "")
      if (CmmCompoundName * qn = t->toExpr ()->toCompoundName ())
         if (qn->left != nullptr && qn->right != nullptr && qn->right->toTemplateName () != nullptr)
         {
            string rs = tpl_type_text (qn->right, false);
            return rs == "" ? string ("") : get_name (qn->left) + "::" + rs;
         }
   if (t->kind == simpleName || t->kind == compoundName)
      return get_name (t->toExpr ()->toName ());
   // --lib-headers: the text is read again in the global scope - with the namespaces and the
   // classes of the type (Qt::DropAction, QInputMethodEvent::Attribute)
   if (cmm_lib_main != "" && (t->toClass () != nullptr || t->toEnum () != nullptr))
   {
      CmmDecl * d = t->toClass () != nullptr ? (CmmDecl *) t->toClass () : (CmmDecl *) t->toEnum ();
      string text = d->item_name;
      if (CmmClass * c = t->toClass ())
         if (c->name != "" && c->item_context != nullptr && c->item_context->toClass () != nullptr &&
             c->item_name == c->item_context->toClass ()->item_name + "_" + c->name)
            text = c->name;   // nested class renamed to Outer_Inner
      CmmScope * sc = d->item_context;
      for (int guard = 0; sc != nullptr && guard < 20; guard ++)
      {
         if (CmmClass * oc = sc->toClass ())
         {
            if (oc->template_decl != nullptr || oc->item_name == "") break;
            string on = oc->item_name;
            if (oc->name != "" && oc->item_context != nullptr && oc->item_context->toClass () != nullptr &&
                oc->item_name == oc->item_context->toClass ()->item_name + "_" + oc->name)
               on = oc->name;
            text = on + "::" + text;
         }
         else if (CmmNamespace * ns = sc->toNamespace ())
         {
            if (ns->item_name == "") break;
            text = ns->item_name + "::" + text;
         }
         else break;
         sc = sc->item_context;
      }
      return text;
   }
   if (CmmClass * cls = t->toClass ()) return cls->item_name;
   if (CmmEnum * en = t->toEnum ()) return en->item_name;
   return "";
}

static CmmType * exc_expr_type (CmmExpr * e);   // typ vyrazu i bez item_type (oddil Vyjimky)
CmmType * int_literal_type (string text);       // comp-passes.cc

/* --- prvni pruchod: pouzite metody instanci sablon trid (C++ generuje jen pouzite) --- */

class TplUsed : public TreeIfc
{
public:
   Dictionary <string, bool> * inst;              // jmena instanci trid (Box_int)
   Dictionary <string, bool> used;                 // "Box_int::get"
   Sequence <string> queue;
   Sequence <CmmSimpleDecl *> funcs;               // definice funkci a metod (s telem)
   Dictionary <string, bool> seen;
   bool collect;                                   // 1. faze: sber definic
   TplUsed () : inst (nullptr), collect (true) { }
   void add (string name, CmmBasic * value) override { visit (value); }

   string key_of (CmmSimpleDecl * d)
   {
      CmmClass * cls = member_class (d);
      if (cls == nullptr || ! inst->contains (cls->item_name)) return "";
      return cls->item_name + "::" + d->item_name;
   }

   /* metoda, ktera se generuje vzdy (konstruktor, destruktor, virtualni, operator) */
   bool always (CmmSimpleDecl * d)
   {
      if (d->is_constructor || d->is_destructor || is_ctor_decl (d) || is_dtor_decl (d)) return true;
      if (d->virtual_method || d->is_virtual) return true;
      return d->item_name.substr (0, 8) == "operator";
   }

   void mark (string key)
   {
      if (key == "" || used.contains (key)) return;
      used.store (key, true);
      queue.push (key);
   }

   void visit (CmmBasic * b)
   {
      if (b == nullptr) return;
      if (collect)
      {
         if (CmmSimpleDecl * d = b->toSimpleDecl ())
            if (d->body != nullptr)
            {
               funcs.add (d);
               visit_children (b);
               return;   // telo se prochazi az ve 2. fazi
            }
         visit_children (b);
         return;
      }
      b->subitems (this);
      if (CmmExpr * e = b->toExpr ())
         if (e->item_decl != nullptr)
            if (CmmSimpleDecl * d = e->item_decl->toSimpleDecl ())
               if (is_method (d)) mark (key_of (d));
      // for (x : s) - range_lower vola s.size () (operator [] se generuje vzdy)
      if (CmmForStat * f = b->toForStat ())
         if (f->iter_expr != nullptr)
            if (CmmClass * c = class_of_type (exc_expr_type (f->iter_expr)))
               if (inst->contains (c->item_name)) mark (c->item_name + "::size");
   }

   void visit_children (CmmBasic * b)
   {
      b->subitems (this);
      if (CmmClass * cls = b->toClass ())
         if (cls->members != nullptr)
            for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
               visit (item);
   }

   void body (CmmSimpleDecl * d)
   {
      bool save = collect;
      collect = false;
      d->subitems (this);   // inicializacni seznam konstruktoru, implicitni hodnoty
      visit (d->body);
      collect = save;
   }

   void run (CmmItemSect * list)
   {
      for (CmmItem * item = list != nullptr ? list->first : nullptr; item != nullptr; item = item->next)
         visit (item);
      collect = false;
      /* koreny: kod mimo instance a vzdy generovane metody instanci */
      for (int k = 0; k < funcs.size (); k ++)
      {
         CmmSimpleDecl * d = funcs.get (k);
         string key = key_of (d);
         if (key == "" || always (d))
         {
            if (key != "") used.store (key, true);
            body (d);
         }
      }
      while (queue.size () > 0)
      {
         string key = queue.last ();
         queue.pop ();
         for (int k = 0; k < funcs.size (); k ++)
         {
            CmmSimpleDecl * d = funcs.get (k);
            if (key_of (d) == key) body (d);
         }
      }
   }
};

void tpl_used_methods (CmmItemSect * list, Sequence <string> & classes, Sequence <string> & result)
{
   Dictionary <string, bool> inst;
   for (int k = 0; k < classes.size (); k ++) inst.store (classes.get (k), true);
   TplUsed t;
   t.inst = &inst;
   t.run (list);
   for (int k = 0; k < t.funcs.size (); k ++)
   {
      string key = t.key_of (t.funcs.get (k));
      if (key != "" && t.used.contains (key) && ! t.seen.contains (key))
      {
         t.seen.store (key, true);
         result.add (key);
      }
   }
}

/* --- rozvinuti sablon v textu hlavniho souboru --- */

class TplTok
{
public:
   string text;
   int kind;    // 0 jmeno, 1 cislo, 2 retezec nebo znak, 3 oddelovac, 4 direktiva
   int line;    // 0 => token z textu argumentu (bez pozice v souboru)
   int col;
   int pos;     // znaky [pos, end) v textu souboru
   int end;
   bool glue;   // tesne za predchozim tokenem (> > => >>)
};

static bool tpl_alpha (char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
static bool tpl_digit (char c) { return c >= '0' && c <= '9'; }

/* delka interpunkce od i (znaky primo - drive text hodnotou a substr: kopie celeho zdroje u kazdeho
   tokenu, 2026-12-09) */
static int tpl_punct_len (string * text, int i)
{
   int len = text->length ();
   char c0 = (* text) [i];
   char c1 = i + 1 < len ? (* text) [i + 1] : ' ';
   char c2 = i + 2 < len ? (* text) [i + 2] : ' ';
   if ((c0 == '-' && c1 == '>' && c2 == '*') || (c0 == '<' && c1 == '<' && c2 == '=') || (c0 == '.' && c1 == '.' && c2 == '.'))
      return 3;
   if ((c0 == ':' && c1 == ':') || (c0 == '-' && c1 == '>') || (c0 == '+' && c1 == '+') || (c0 == '-' && c1 == '-') ||
       (c0 == '<' && c1 == '<') || (c0 == '<' && c1 == '=') || (c0 == '>' && c1 == '=') || (c0 == '=' && c1 == '=') ||
       (c0 == '!' && c1 == '=') || (c0 == '&' && c1 == '&') || (c0 == '|' && c1 == '|') || (c0 == '.' && c1 == '*') ||
       ((c0 == '+' || c0 == '-' || c0 == '*' || c0 == '/' || c0 == '%' || c0 == '&' || c0 == '|' || c0 == '^') && c1 == '='))
      return 2;
   return 1;   // > vzdy samostatne (Box <Box <int>>), >> a >>= drzi glue
}

static void tpl_lex (string text, Sequence <TplTok *> & toks, bool with_pos)
{
   int len = text.length ();
   int i = 0;
   int line = 1;
   int col = 0;
   bool line_start = true;
   int prev_end = -1;
   while (i < len)
   {
      char c = text [i];
      if (c == '\n') { i ++; line ++; col = 0; line_start = true; continue; }
      if (c == ' ' || c == '\t' || c == '\r' || c == '\f' || c == '\v') { i ++; col ++; continue; }
      if (c == '/' && i + 1 < len && text [i + 1] == '/')
      {
         while (i < len && text [i] != '\n') { i ++; col ++; }
         continue;
      }
      if (c == '/' && i + 1 < len && text [i + 1] == '*')
      {
         i += 2;
         col += 2;
         while (i < len && ! (text [i] == '*' && i + 1 < len && text [i + 1] == '/'))
         {
            if (text [i] == '\n') { line ++; col = 0; }
            else col ++;
            i ++;
         }
         i += 2;
         col += 2;
         continue;
      }
      TplTok * t = new TplTok;
      t->line = with_pos ? line : 0;
      t->col = col + 1;
      t->pos = i;
      t->glue = i == prev_end;
      int start = i;
      if (c == '#' && line_start)
      {
         while (i < len && text [i] != '\n')
         {
            if (text [i] == '\\' && i + 1 < len && text [i + 1] == '\n') { i += 2; line ++; col = 0; }
            else { i ++; col ++; }
         }
         t->kind = 4;
      }
      else if (tpl_alpha (c))
      {
         while (i < len && (tpl_alpha (text [i]) || tpl_digit (text [i]))) { i ++; col ++; }
         t->kind = 0;
      }
      else if (tpl_digit (c) || (c == '.' && i + 1 < len && tpl_digit (text [i + 1])))
      {
         while (i < len)
         {
            char d = text [i];
            if (tpl_alpha (d) || tpl_digit (d) || d == '.') { i ++; col ++; }
            else if ((d == '+' || d == '-') && (text [i - 1] == 'e' || text [i - 1] == 'E' ||
                     text [i - 1] == 'p' || text [i - 1] == 'P')) { i ++; col ++; }
            else break;
         }
         t->kind = 1;
      }
      else if (c == '"' || c == '\'')
      {
         i ++;
         col ++;
         while (i < len && text [i] != c && text [i] != '\n')
         {
            if (text [i] == '\\' && i + 1 < len) { i ++; col ++; }
            i ++;
            col ++;
         }
         if (i < len && text [i] == c) { i ++; col ++; }
         t->kind = 2;
      }
      else
      {
         int n = tpl_punct_len (& text, i);
         i += n;
         col += n;
         t->kind = 3;
      }
      t->text = text.substr (start, i - start);
      t->end = i;
      prev_end = i;
      line_start = false;
      toks.add (t);
   }
}

static string tpl_mangle (string arg)
{
   string result = "";
   bool sep = false;
   for (int i = 0; i < (int) arg.length (); i ++)
   {
      char c = arg [i];
      string add = "";
      if (tpl_alpha (c) || tpl_digit (c)) add = arg.substr (i, 1);
      else if (c == '*') add = "P";
      else if (c == '&') add = "R";
      else if (c == '-') add = "m";
      if (add == "") sep = true;
      else
      {
         if (sep && result != "") result = result + "_";
         result = result + add;
         sep = false;
      }
   }
   return result;
}

/* sablony v AST: typ argumentu volani funkcni sablony (text, bez const nahore; jako prvni
   pruchod textoveho rozvinuti) a jeho uzel */
string tpl_ast_expr_type (CmmExpr * e, CmmType * & type)
{
   type = nullptr;
   if (e == nullptr) return "";
   if (e->kind == stringValue) return "const char *";
   // true, false (qt_stroke_side (& fwit, this, false, & t) of qstroker.cpp: an argument of
   // an unknown type left the call as an ordinary call - tpl_exact_plain)
   if (e->kind == simpleName && e->toSimpleName () != nullptr &&
       (e->toSimpleName ()->id == "true" || e->toSimpleName ()->id == "false"))
      return "bool";
   type = exc_expr_type (e);
   return tpl_type_text (type, true);
}

/* sablony v AST: tela nepouzitych metod instanci se zahodi (jako v C++ a v textovem
   rozvinuti - telo nemusi jit prelozit pro kazdy argument, Box <Point *>::twice) */
void tpl_ast_drop_unused (CmmItemSect * list, Sequence <string> & classes)
{
   if (classes.size () == 0) return;
   Sequence <string> used_list;
   tpl_used_methods (list, classes, used_list);
   Dictionary <string, bool> used;
   for (int k = 0; k < used_list.size (); k ++) used.store (used_list.get (k), true);
   Dictionary <string, bool> inst;
   for (int k = 0; k < classes.size (); k ++) inst.store (classes.get (k), true);
   for (CmmItem * item = list != nullptr ? list->first : nullptr; item != nullptr; item = item->next)
   {
      CmmClass * cls = item->toClass ();
      if (cls == nullptr || ! inst.contains (cls->item_name) || cls->members == nullptr) continue;
      if (cm_explicit_decls.contains (cls)) continue;   // explicitni instance: vsechny metody
      for (CmmItem * m = cls->members->first; m != nullptr; m = m->next)
         if (CmmSimpleDecl * d = m->toSimpleDecl ())
            if (d->body != nullptr && ! used.contains (cls->item_name + "::" + d->item_name) && ! cm_explicit_decls.contains (d))
            {
               // vzdy: konstruktor, destruktor, virtualni metoda, operator (TplUsed::always)
               if (d->is_constructor || d->is_destructor || is_ctor_decl (d) || is_dtor_decl (d)) continue;
               if (d->virtual_method || d->is_virtual || d->item_name == "") continue;
               if (d->item_name.substr (0, 8) == "operator" || d->toConstructorDecl () != nullptr) continue;
               // a body of a header read on demand: something asked for it (detach () of
               // QList <T> in its operator [] defined outside of the class - not in this list)
               if (cmm_lib_lazy_read.contains (d)) continue;
               d->body = nullptr;
            }
   }
}

/* sablony v AST (CMM_AST_TEMPLATES, comp.cc tpl_instantiate_class): jmeno instance jako
   textove rozvinuti (Box <int> => Box_int) a text argumentu sablony */
string tpl_ast_mangle (string name, Sequence <string> & args)
{
   string mangled = name;
   for (int k = 0; k < args.size (); k ++)
      mangled = mangled + "_" + tpl_mangle (args.get (k));
   return mangled;
}

string tpl_ast_arg_text (CmmType * t)
{
   return tpl_type_text (t, false);
}


/* ======================================================================

   Vyjimky (2026-11-15) - try / catch / throw prepsane v textu programu (za sablonami)
   na setjmp / longjmp z behove knihovny (../cminirt/cminirt.c, oddil VYJIMKY):

      try { A } catch (E & e) { B } catch (...) { C }
      =>  { if (_setjmp (cm_try_push ("|E|...|")) == 0) { A cm_try_pop (); }
            else if (cm_catch ("E")) { int cm_h1 = cm_exc_begin (); { E & e = * (E *) cm_exc_data ();
                 if (_setjmp (cm_try_push ("")) == 0) { { B } cm_try_pop (); } else cm_h1 = 1; }
                 cm_exc_end (cm_h1); }
            else if (cm_catch ("...")) { ... { C } ... }
            else cm_exc_resume (); }
      throw x;  =>  { T cm_exc_v = x; cm_throw ("|T|Baze|", & cm_exc_v, sizeof (T), drop); }
      throw;    =>  cm_rethrow ();
      return, break, continue z bloku try => nejdriv cm_try_pop () (z obsluhy i cm_exc_end)

   Uklid (2026-11-15, README kap. 94): lokalni promenna s destruktorem (trida, retezec)
   primo v bloku { } - zbytek bloku je blok uklidu (cm_try_push (""));
   vyjimka v nem skoci na konec bloku, ten normalne skonci (generator zavola destruktory)
   a vyjimka se siri dal:

      R a; zbytek  =>  { int cm_u1 = 0; { R a; if (_setjmp (cm_try_push ("")) == 0)
                           { zbytek cm_try_pop (); } else cm_u1 = 1; } if (cm_u1) cm_exc_resume (); }

   Neobslouzenou vyjimku pozna cm_throw predem (seznamy typu obsluh v cm_try_push) =>
   terminate bez uklidu jako g++.  Kopii vyhozeneho objektu s destruktorem rusi pomocna
   funkce static void cm_exc_drop_N (void * p) { delete (T *) p; } (pred deklaraci s throw;
   retezec: prirazeni prazdneho retezce, delete).

   Typ vyrazu za throw a promenne k uklidu urci prvni pruchod (parser a resolve_types).

   ====================================================================== */

/* jmeno typu pro porovnani throw / catch: bez const, "unsigned" => "unsigned int" ... */
static string exc_norm (string t)
{
   Sequence <TplTok *> toks;
   tpl_lex (t, toks, false);
   string result = "";
   for (int i = 0; i < toks.size (); i ++)
   {
      string w = toks.get (i)->text;
      if (w == "const" || w == "volatile" || w == "&" || w == "&&" || w == "struct" || w == "class") continue;
      if (w == "std" && i + 1 < toks.size () && toks.get (i + 1)->text == "::") { i ++; continue; }
      if (result != "") result = result + " ";
      result = result + w;
   }
   if (result == "unsigned") return "unsigned int";
   if (result == "signed" || result == "signed int") return "int";
   if (result == "long int" || result == "signed long") return "long";
   if (result == "unsigned long int") return "unsigned long";
   if (result == "short int") return "short";
   if (result == "unsigned short int") return "unsigned short";
   if (result == "long long int") return "long long";
   return result;
}

/* typ vyrazu za throw - i kdyz ho parser neurcil (i + 1, -x, (x)) */
static CmmType * exc_expr_type (CmmExpr * e)
{
   for (int guard = 0; e != nullptr && guard < 100; guard ++)
   {
      if (e->item_type != nullptr) return e->item_type;
      // sizeof (T), alignof (T): unsigned long, not the type T (qMax (sizeof (void *),
      // __alignof__ (Node)) of QMap of Qt 4 was an instance of qMax for the class Node)
      if (e->kind == sizeofExpr) return int_literal_type ("0ul");
      if (CmmCallExpr * ac = e->toCallExpr ())
         if (ac->left != nullptr && ac->left->kind == simpleName && ac->left->item_decl == nullptr &&
             (get_simple_name (ac->left) == "alignof" || get_simple_name (ac->left) == "__alignof__"))
            return int_literal_type ("0ul");
      if (CmmBinaryExpr * b = e->toBinaryExpr ())
      {
         CmmType * lt = exc_expr_type (b->left);
         CmmType * rt = exc_expr_type (b->right);
         if (rt != nullptr && ov_real (ov_code (rt, false))) return rt;
         return lt;
      }
      if (CmmSubexprExpr * se = e->toSubexprExpr ()) e = se->param;
      else if (CmmUnaryExpr * u = e->toUnaryExpr ()) e = u->param;
      else return nullptr;
   }
   return nullptr;
}

/* pruchod deklaracemi a telem funkci (prvni pruchod vyjimek) */
class ExcVisitor : public TreeIfc
{
public:
   string main_file;
   Sequence <string> * keys;
   Sequence <string> * values;
   CmmSimpleDecl * func;   // funkce, v jejimz tele je uzel
   ExcVisitor () : keys (nullptr), values (nullptr), func (nullptr) { }
   void add (string name, CmmBasic * value) override { visit (value); }
   virtual void node (CmmBasic * b) { }
   void visit (CmmBasic * b)
   {
      if (b == nullptr) return;
      b->subitems (this);
      if (CmmSimpleDecl * d = b->toSimpleDecl ())
         if (d->body != nullptr)
         {
            CmmSimpleDecl * outer = func;
            func = d;
            visit (d->body);
            func = outer;
         }
      if (CmmClass * cls = b->toClass ())
         if (cls->members != nullptr)
            for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
               visit (item);
      node (b);
   }
   void run (CmmItemSect * list)
   {
      for (CmmItem * item = list != nullptr ? list->first : nullptr; item != nullptr; item = item->next)
         visit (item);
   }
};

/* throw x: "radek:sloupec" => typ \t |jmena typu a bazi| \t 1 (kopie potrebuje destruktor) */
class ExcThrows : public ExcVisitor
{
public:
   void node (CmmBasic * b) override
   {
      CmmThrowExpr * t = b->toThrowExpr ();
      if (t == nullptr || t->inner_expr == nullptr || recallFileName (t->src_file) != main_file) return;
      CmmExpr * e = t->inner_expr;
      CmmType * et = exc_expr_type (e);
      string type = e->kind == stringValue ? string ("const char *") : tpl_type_text (et, true);
      CmmType * st = ov_strip (et);
      CmmClass * cls = st != nullptr ? st->toClass () : nullptr;
      /* throw T (args) - docasny objekt (typ volani konstruktoru parser neurci) */
      CmmCallExpr * call = e->toCallExpr ();
      if (call != nullptr && call->left != nullptr && call->left->item_decl != nullptr)
         if (CmmClass * c = call->left->item_decl->toClass ())
         {
            cls = c;
            type = c->item_name;
         }
      bool drop = false;
      string names = "|";
      if (cls != nullptr)
      {
         drop = needs_dtor (cls);
         for (int guard = 0; cls != nullptr && guard < 50; guard ++)
         {
            names = names + cls->item_name + "|";
            cls = base_class (cls);
         }
      }
      else
         names = names + exc_norm (type) + "|";
      if (type != "")
      {
         keys->add (IntToStr (t->src_line) + ":" + IntToStr (t->src_col));
         values->add (type + "\t" + names + "\t" + (drop ? "1" : "0"));
      }
   }
};

void exc_throw_types (CmmItemSect * list, string main_file, Sequence <string> & keys, Sequence <string> & values)
{
   ExcThrows t;
   t.main_file = main_file;
   t.keys = &keys;
   t.values = &values;
   t.run (list);
}

/* lokalni promenna, kterou je pri vyjimce treba uklidit (destruktor) */
static bool exc_needs_cleanup (CmmSimpleDecl * d)
{
   if (d == nullptr || d->body != nullptr || is_func_decl (d) || is_static_decl (d)) return false;
   if (is_ref_decl (d) || decl_has_pointer (d)) return false;
   CmmType * t = d->item_type;
   if (t == nullptr) return false;
   CmmExpr * lim = nullptr;
   CmmClass * cls = class_of_type (t);
   if (cls == nullptr) cls = class_of_array (t, lim);
   return cls != nullptr && needs_dtor (cls);
}

/* typ vysledku funkce pro docasnou promennou return (skalar, ukazatel, reference,
   retezec; "" => bez docasne promenne - objekt tridy by se kopiroval navic) */
static string exc_return_type (CmmSimpleDecl * func)
{
   CmmType * t = decl_result_type (func);
   if (t == nullptr) return "";
   bool ref = false;
   CmmType * base = t;
   if (CmmReferenceDeclarator * r = t->toReferenceDeclarator ()) { ref = true; base = r->type_from; }
   if (! ref && class_of_type (base) != nullptr) return "";
   string text = tpl_type_text (base, ! ref);
   if (text == "" || text == "void" || text.find ('(') != string::npos) return "";
   return ref ? text + " &" : text;
}

/* deklarace v bloku { } s promennou k uklidu: "radek:sloupec" (typ) => "";
   return s hodnotou: "R radek:sloupec" => typ vysledku funkce */
class ExcCleanup : public ExcVisitor
{
public:
   void node (CmmBasic * b) override
   {
      if (CmmReturnStat * r = b->toReturnStat ())
      {
         if (r->return_expr != nullptr && func != nullptr && recallFileName (r->src_file) == main_file)
         {
            string type = exc_return_type (func);
            if (type != "")
            {
               keys->add ("R " + IntToStr (r->src_line) + ":" + IntToStr (r->src_col));
               values->add (type);
            }
         }
         return;
      }
      CmmCompoundStat * c = b->toCompoundStat ();
      if (c == nullptr || c->body == nullptr) return;
      for (CmmItem * item = c->body->first; item != nullptr; item = item->next)
      {
         CmmSimpleDecl * d = item->toSimpleDecl ();
         if (d == nullptr || recallFileName (d->src_file) != main_file) continue;
         bool need = false;
         for (CmmSimpleDecl * v = d; v != nullptr; )
         {
            if (exc_needs_cleanup (v)) need = true;
            /* int a, b; - dalsi deklaratory */
            CmmItem * next = nullptr;
            if (v == d && d->continue_block != nullptr) next = d->continue_block->first;
            else if (v != d) next = v->next;
            v = next != nullptr ? next->toSimpleDecl () : nullptr;
         }
         if (! need) continue;
         CmmBasic * at = d->type_spec != nullptr ? (CmmBasic *) d->type_spec : (CmmBasic *) d;
         keys->add (IntToStr (at->src_line) + ":" + IntToStr (at->src_col));
         values->add ("");   // drive jmena retezcu (cm_exc_keep)
      }
   }
};

void exc_cleanup_decls (CmmItemSect * list, string main_file, Sequence <string> & keys, Sequence <string> & values)
{
   ExcCleanup t;
   t.main_file = main_file;
   t.keys = &keys;
   t.values = &values;
   t.run (list);
}

static const int EXC_AFTER = -1000000000;   // poradi vlozeni na stejne pozici: za predchozim tokenem

#include "exc-lower.h"   // class ExcLower

/* ---- methods of ExcLower ---- */

ExcLower::ExcLower ()
: err_line (0), err_col (0), serial (0), cur (0), structure (true), throw_stat (false)
{ }

void ExcLower::fail (TplTok * t, string msg)
{
   if (err != "") return;
   err = msg;
   if (t != nullptr) { err_line = t->line; err_col = t->col; }
}

bool ExcLower::is (int i, string s)
{
   return i >= 0 && i < toks.size () && toks.get (i)->text == s && toks.get (i)->kind != 2;
}

int ExcLower::match (int i, string open, string close)
{
   int depth = 0;
   for (int k = i; k < toks.size (); k ++)
   {
      TplTok * t = toks.get (k);
      if (t->kind != 3) continue;
      if (t->text == open) depth ++;
      else if (t->text == close) { depth --; if (depth == 0) return k; }
   }
   return toks.size () - 1;
}

/* oblast (blok try, cyklus ...) od aktualniho tokenu do tokenu end */
void ExcLower::region (int kind, int end)
{
   r_kind.push (kind);
   r_end.push (end);
   r_start.push (cur);
}

/* goto do navesti mimo vnitrni blok try / obsluhu / uklid */
bool ExcLower::goto_leaves (int i)
{
   for (int k = r_kind.size () - 1; k >= 0; k --)
   {
      int kind = r_kind.get (k);
      if (kind == 4) return false;
      if (kind == 0 || kind == 3)
      {
         for (int m = r_start.get (k); m + 1 <= r_end.get (k); m ++)
            if (toks.get (m)->kind == 0 && toks.get (m)->text == toks.get (i + 1)->text && is (m + 1, ":") &&
                (is (m - 1, ";") || is (m - 1, "{") || is (m - 1, "}")))
               return false;
         return true;
      }
   }
   return false;
}

/* posledni token prikazu zacinajiciho tokenem k */
int ExcLower::stmt_end (int k)
{
   int n = toks.size ();
   if (k >= n) return n - 1;
   if (is (k, "{")) return match (k, "{", "}");
   if (is (k, "if"))
   {
      int e = stmt_end (match (k + 1, "(", ")") + 1);
      if (is (e + 1, "else")) e = stmt_end (e + 2);
      return e;
   }
   if (is (k, "for") || is (k, "while") || is (k, "switch")) return stmt_end (match (k + 1, "(", ")") + 1);
   if (is (k, "do"))
   {
      int e = stmt_end (k + 1);
      if (is (e + 1, "while")) return match (e + 2, "(", ")") + 1;
      return e;
   }
   if (is (k, "try"))
   {
      int e = match (k + 1, "{", "}");
      while (is (e + 1, "catch")) e = match (match (e + 2, "(", ")") + 1, "{", "}");
      return e;
   }
   int depth = 0;
   for (int m = k; m < n; m ++)
   {
      TplTok * t = toks.get (m);
      if (t->kind != 3) continue;
      if (t->text == "(" || t->text == "{" || t->text == "[") depth ++;
      else if (t->text == ")" || t->text == "}" || t->text == "]") depth --;
      else if (t->text == ";" && depth <= 0) return m;
   }
   return n - 1;
}

void ExcLower::edit (int pos, int end, string value, int rank)
{
   e_pos.add (pos);
   e_end.add (end);
   e_rank.add (rank);
   e_text.add (value);
}

void ExcLower::replace (int i, string value)
{
   edit (toks.get (i)->pos, toks.get (i)->end, value);
}

/* kod pred return (value - s hodnotou), break, continue: konec bloku try a obsluh od
   vnitrni oblasti az po cyklus (loops) / switch (switches) / telo funkce */
string ExcLower::leave_code (bool loops, bool switches, bool value)
{
   string result = "";
   for (int k = r_kind.size () - 1; k >= 0; k --)
   {
      int kind = r_kind.get (k);
      if (kind == 0) result = result + "cm_try_pop ( ) ; ";
      else if (kind == 3) result = result + "cm_try_pop ( ) ; cm_exc_end ( " + (value ? "2" : "0") + " ) ; ";
      else if (kind == 1 && loops) return result;
      else if (kind == 2 && switches) return result;
      else if (kind == 4) return result;
   }
   return result;
}

/* return, break, continue z bloku try (obsluhy) */
void ExcLower::leave (int i, string code)
{
   if (code == "") return;
   int end = stmt_end (i);
   TplTok * t = toks.get (i);
   string at = "R " + IntToStr (t->line) + ":" + IntToStr (t->col);
   if (t->text == "return" && rets.contains (at))
   {
      /* hodnota pred uklidem: { T cm_r1 = x; uklid return cm_r1; } (vyjimka z x patri
         jeste do bloku try, obsluha muze cist ze zachycene vyjimky) */
      string r = "cm_r" + IntToStr (++ serial);
      replace (i, "{ " + rets.get (at) + " " + r + " =");
      replace (end, "; " + leave_code (false, false, false) + "return " + r + " ; }");
      return;
   }
   replace (i, "{ " + code + toks.get (i)->text);
   replace (end, "; }");
}

void ExcLower::handler (int c, int & last, string & catches)
{
   int p = match (c + 1, "(", ")");
   int hb = p + 1;
   if (! is (hb, "{")) { fail (toks.get (c), "{ expected after catch (...)"); return; }
   int he = match (hb, "{", "}");
   Sequence <string> dt;
   for (int k = c + 2; k < p; k ++) dt.add (toks.get (k)->text);
   string type = "...";
   string init = "";
   if (! (dt.size () == 1 && dt.get (0) == "..."))
   {
      int cnt = dt.size ();
      string name = "";
      if (cnt >= 2 && toks.get (p - 1)->kind == 0)
      {
         string w = dt.get (cnt - 1);
         bool rest = false;
         for (int k = 0; k < cnt - 1; k ++)
            if (dt.get (k) != "const" && dt.get (k) != "volatile") rest = true;
         if (rest && w != "int" && w != "char" && w != "long" && w != "short" && w != "double" &&
             w != "float" && w != "unsigned" && w != "signed" && w != "bool")
            name = w;
      }
      if (name != "") cnt --;
      string decl = "";
      string cast = "";
      for (int k = 0; k < cnt; k ++)
      {
         string w = dt.get (k);
         decl = decl + (decl != "" ? " " : "") + w;
         if (w != "&" && w != "&&") cast = cast + (cast != "" ? " " : "") + w;
      }
      type = exc_norm (decl);
      if (name != "") init = decl + " " + name + " = * ( " + cast + " * ) cm_exc_data ( ) ; ";
   }
   catches = catches + type + "|";
   string h = "cm_h" + IntToStr (++ serial);
   edit (toks.get (c)->pos, toks.get (hb)->end,
         "else if ( cm_catch ( \"" + type + "\" ) ) { int " + h + " = cm_exc_begin ( ) ; { " + init +
         "if ( _setjmp ( cm_try_push ( \"\" ) ) == 0 ) { {");
   replace (he, "} cm_try_pop ( ) ; } else " + h + " = 1 ; } cm_exc_end ( " + h + " ) ; }");
   skip.store (IntToStr (c), hb);
   hnd_body.store (IntToStr (hb + 1), he);
   last = he;
}

/* deklarace promenne k uklidu (prvni token typu na indexu i) - zbytek bloku do bloku uklidu */
void ExcLower::pad (int i)
{
   int s = i;
   while (s > 0 && ! is (s - 1, ";") && ! is (s - 1, "{") && ! is (s - 1, "}") && ! is (s - 1, ":") &&
          toks.get (s - 1)->kind != 4)
      s --;
   int e = stmt_end (s);
   int depth = 0;
   int b = -1;
   for (int k = e + 1; k < toks.size () && b < 0; k ++)
   {
      TplTok * t = toks.get (k);
      if (t->kind != 3) continue;
      if (t->text == "{") depth ++;
      else if (t->text == "}") { if (depth == 0) b = k; else depth --; }
   }
   if (b <= e + 1) return;   // posledni prikaz bloku
   for (int k = e + 1; k < b; k ++)
      if (is (k, "goto"))
      {
         /* skok z bloku uklidu ven by porusil zasobnik try (navesti uvnitr nevadi) */
         bool inside = false;
         for (int m = e + 1; m + 1 < b && ! inside; m ++)
            if (toks.get (m)->kind == 0 && toks.get (m)->text == toks.get (k + 1)->text && is (m + 1, ":") &&
                (is (m - 1, ";") || is (m - 1, "{") || is (m - 1, "}")))
               inside = true;
         if (! inside) return;
      }
   string u = "cm_u" + IntToStr (++ serial);
   edit (toks.get (s)->pos, toks.get (s)->pos, "{ int " + u + " = 0 ; { ");
   edit (toks.get (e)->end, toks.get (e)->end, " if ( _setjmp ( cm_try_push ( \"\" ) ) == 0 ) {", EXC_AFTER);
   edit (toks.get (b)->pos, toks.get (b)->pos,
         "cm_try_pop ( ) ; } else " + u + " = 1 ; } if ( " + u + " ) cm_exc_resume ( ) ; } ", - serial);
   region (0, b - 1);
}

/* [ zachyceni ] (parametry) { telo } - return v tele nepatri k okolni funkci */
int ExcLower::lambda_body (int i)
{
   if (! is (i, "[")) return -1;
   if (i > 0)
   {
      TplTok * p = toks.get (i - 1);
      if ((p->kind == 0 && p->text != "return") || p->kind == 1 || p->kind == 2 || is (i - 1, ")") || is (i - 1, "]"))
         return -1;   // indexovani
   }
   int k = match (i, "[", "]") + 1;
   if (is (k, "(")) k = match (k, "(", ")") + 1;
   while (k < toks.size () && ! is (k, "{") && ! is (k, ";") && ! is (k, ")") && ! is (k, ",")) k ++;
   if (! is (k, "{")) return -1;
   return match (k, "{", "}");
}

void ExcLower::run ()
{
   int n = toks.size ();
   for (int i = 0; i < n && err == ""; i ++)
   {
      while (r_end.size () > 0 && r_end.last () < i)
      {
         r_end.pop ();
         r_kind.pop ();
         r_start.pop ();
      }
      string key = IntToStr (i);
      if (skip.contains (key)) { i = skip.get (key); continue; }
      cur = i;
      TplTok * t = toks.get (i);
      if (! structure)
      {
         if (t->kind == 0 && t->text == "throw" && throw_stat) lower_throw (i);
         continue;
      }
      if (hnd_body.contains (key))
      {
         region (3, hnd_body.get (key) - 1);
      }
      string at = IntToStr (t->line) + ":" + IntToStr (t->col);
      if (pads.contains (at)) pad (i);
      if (t->kind == 3 && t->text == "[")
      {
         int lb = lambda_body (i);
         if (lb >= 0) { region (4, lb); }
      }
      if (t->kind != 0) continue;
      string w = t->text;
      if (w == "try" && is (i + 1, "{"))
      {
         int body_end = match (i + 1, "{", "}");
         replace (body_end, "cm_try_pop ( ) ; }");
         int last = body_end;
         if (! is (last + 1, "catch")) { fail (t, "catch expected after try block"); return; }
         string catches = "|";
         while (is (last + 1, "catch") && err == "") handler (last + 1, last, catches);
         replace (i, "{ if ( _setjmp ( cm_try_push ( \"" + catches + "\" ) ) == 0 )");
         TplTok * lt = toks.get (last);
         edit (lt->end, lt->end, " else cm_exc_resume ( ) ; }", EXC_AFTER);
         region (0, body_end);
      }
      else if ((w == "for" || w == "while" || w == "switch") && is (i + 1, "(") && ! do_while.contains (key))
      {
         region (w == "switch" ? 2 : 1, stmt_end (match (i + 1, "(", ")") + 1));
      }
      else if (w == "do")
      {
         int e = stmt_end (i + 1);
         if (is (e + 1, "while")) do_while.store (IntToStr (e + 1), true);
         region (1, e);
      }
      else if (w == "return") leave (i, leave_code (false, false, ! is (i + 1, ";")));
      else if (w == "break") leave (i, leave_code (true, true, false));
      else if (w == "continue") leave (i, leave_code (true, false, false));
      else if (w == "goto" && goto_leaves (i)) { fail (t, "goto inside try block or catch handler is not supported"); return; }
   }
}

/* zacatek deklarace (na urovni souboru nebo prostoru jmen), v niz je token i */
int ExcLower::item_start (int i)
{
   Sequence <bool> ns;   // otevrene { : prostor jmen / extern "C"
   int inner = 0;        // otevrene jine { (trida, funkce)
   int start = 0;
   for (int k = 0; k < i; k ++)
   {
      TplTok * t = toks.get (k);
      if (t->kind == 4) { if (inner == 0) start = k + 1; continue; }
      if (t->kind != 3) continue;
      if (t->text == "{")
      {
         bool is_ns = is (k - 1, "namespace") || is (k - 2, "namespace") ||
                      (k >= 2 && toks.get (k - 1)->kind == 2 && is (k - 2, "extern"));
         if (inner > 0) is_ns = false;
         ns.push (is_ns);
         if (! is_ns) inner ++;
         else start = k + 1;
      }
      else if (t->text == "}")
      {
         if (ns.size () > 0) { if (! ns.last ()) inner --; ns.pop (); }
         if (inner == 0) start = k + 1;
      }
      else if (t->text == ";" && inner == 0) start = k + 1;
   }
   return start;
}

/* static void cm_exc_drop_N (void * p) { delete (T *) p; } pred deklaraci s throw */
string ExcLower::drop_func (int i, string type)
{
   if (drops.contains (type)) return drops.get (type);
   int s = item_start (i);
   if (s >= i) return "0";
   /* throw ve tride, ktera je typem vyjimky (metoda ve tride) - bez ruseni kopie */
   for (int k = s; k < i; k ++)
      if ((is (k, "class") || is (k, "struct")) && is (k + 1, type)) return "0";
   string name = "cm_exc_drop_" + IntToStr (++ serial);
   /* retezec: delete (string *) p retezec neuvolni - prirazeni prazdneho (bez alokace) */
   string body = exc_norm (type) == "string" ? "string * q = ( string * ) p ; string e ; * q = e ; delete q ;" :
                 "delete ( " + type + " * ) p ;";
   edit (toks.get (s)->pos, toks.get (s)->pos, "static void " + name + " ( void * p ) { " + body + " } ");
   drops.store (type, name);
   return name;
}

void ExcLower::lower_throw (int i)
{
   TplTok * t = toks.get (i);
   if (is (i + 1, ";")) { replace (i, "cm_rethrow ( )"); return; }
   TplTok * prev = i > 0 ? toks.get (i - 1) : nullptr;
   if (prev != nullptr && ! (is (i - 1, ";") || is (i - 1, "{") || is (i - 1, "}") || is (i - 1, ")") ||
                             is (i - 1, "else") || is (i - 1, ":") || is (i - 1, "do")))
   {
      fail (t, "throw is supported only as a statement (throw x;)");
      return;
   }
   string k = IntToStr (t->line) + ":" + IntToStr (t->col);
   // --lib-headers: a throw in a part left out by the preprocessor (#ifndef QT_NO_QFUTURE of
   // qtconcurrentexception.cpp - this pass reads the text before the preprocessor): the parsed
   // program has no throw there, the text stays as it is
   if (! throws.contains (k) && cmm_lib_main != "") return;
   if (! throws.contains (k)) { fail (t, "cannot determine type of thrown expression"); return; }
   string rec = throws.get (k);
   int tab = rec.find ('\t');
   string type = rec.substr (0, tab);
   string names = rec.substr (tab + 1);
   string drop = "0";
   int tab2 = names.find ('\t');
   if (tab2 >= 0)
   {
      if (names.substr (tab2 + 1) == "1") drop = drop_func (i, type);
      names = names.substr (0, tab2);
   }
   int end = stmt_end (i);
   replace (i, "{ " + type + " cm_exc_v =");
   replace (end, "; cm_throw ( \"" + names + "\" , & cm_exc_v , sizeof ( " + type + " ) , " + drop + " ) ; }");
}

string ExcLower::result ()
{
   int cnt = e_pos.size ();
   Sequence <int> order;
   for (int k = 0; k < cnt; k ++)
   {
      order.add (k);
      int m = order.size () - 1;
      while (m > 0)
      {
         int a = order.get (m - 1);
         int b = order.get (m);
         if (e_pos.get (a) < e_pos.get (b) || (e_pos.get (a) == e_pos.get (b) && e_rank.get (a) <= e_rank.get (b))) break;
         order.change (m - 1, b);
         order.change (m, a);
         m --;
      }
   }
   string out = "";
   int cur = 0;
   for (int k = 0; k < cnt; k ++)
   {
      int e = order.get (k);
      int pos = e_pos.get (e);
      if (pos > cur) out = out + text.substr (cur, pos - cur);
      out = out + e_text.get (e);
      if (e_end.get (e) > cur) cur = e_end.get (e);
   }
   if (cur < (int) text.length ()) out = out + text.substr (cur);
   return out;
}


/* ======================================================================

   Range-for nad tridou se size () a operator [] (2026-11-15, README kap. 99 - napr.
   Sequence <T> z lib/cmm-containers.h pri --plain-containers):

      for (DECL : EXPR) BODY
      =>  { T & cm_r1 = EXPR; for (int cm_i1 = 0; cm_i1 < cm_r1 . size (); cm_i1 ++)
            { DECL = cm_r1 [cm_i1]; BODY } }

   Typ EXPR urci prvni pruchod (range_fors - parser a resolve_types).

   ====================================================================== */

bool range_class_ok (CmmClass * cls)
{
   if (cls == nullptr || cls->members == nullptr || is_cpp_class (cls)) return false;
   bool size = false;
   bool index = false;
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * d = item->toSimpleDecl ())
      {
         if (d->item_name == "size") size = true;
         if (d->item_name == "operator_index") index = true;   // prejmenovany uz v parseru (bod 7.3)
         for (CmmDeclarator * dd = d->declarator; dd != nullptr; dd = dd->inner_declarator)   // operator [] (jmeno je prazdne)
            if (CmmBasicDeclarator * bd = dd->toBasicDeclarator ())
               if (bd->qual_name != nullptr)
                  if (CmmSpecialFuction * sf = bd->qual_name->toSpecialFuction ())
                     if (sf->spec_index) index = true;
      }
   return size && index;
}

class RangeFors : public ExcVisitor
{
public:
   void node (CmmBasic * b) override
   {
      CmmForStat * f = b->toForStat ();
      if (f == nullptr || f->iter_expr == nullptr || recallFileName (f->src_file) != main_file) return;
      CmmClass * cls = class_of_type (exc_expr_type (f->iter_expr));
      if (! range_class_ok (cls)) return;
      keys->add (IntToStr (f->src_line) + ":" + IntToStr (f->src_col));
      values->add (cls->item_name);
   }
};

void range_for_list (CmmItemSect * list, string main_file, Sequence <string> & keys, Sequence <string> & values)
{
   RangeFors t;
   t.main_file = main_file;
   t.keys = &keys;
   t.values = &values;
   t.run (list);
}

/* true => text obsahuje for (... : ...) */
bool range_check (string text)
{
   if (text.find ("for") == string::npos && text.find ("Q_FOREACH") == string::npos && text.find ("extern") == string::npos &&
       text.find ("struct") == string::npos && text.find ("union") == string::npos && text.find ("enum") == string::npos &&
       text.find ("namespace") == string::npos) return false;
   Sequence <TplTok *> toks;
   tpl_lex (text, toks, true);
   // --lib-headers: foreach (T x, container) of Qt, for (int a = 0, b = 0; ...), namespace { },
   // extern declarations in functions (range_lower)
   if (cmm_lib_main != "")
      for (int i = 0; i + 1 < toks.size (); i ++)
         if (toks.get (i)->kind == 0 && (toks.get (i)->text == "foreach" || toks.get (i)->text == "Q_FOREACH" ||
                                         toks.get (i)->text == "for" || toks.get (i)->text == "extern" ||
                                         toks.get (i)->text == "struct" || toks.get (i)->text == "union" || toks.get (i)->text == "enum" ||
                                         toks.get (i)->text == "namespace"))
            return true;
   for (int i = 0; i + 1 < toks.size (); i ++)
      if (toks.get (i)->kind == 0 && toks.get (i)->text == "for" && toks.get (i + 1)->text == "(")
      {
         int depth = 0;
         for (int k = i + 1; k < toks.size (); k ++)
         {
            TplTok * t = toks.get (k);
            if (t->kind != 3) continue;
            if (t->text == "(") depth ++;
            else if (t->text == ")") { depth --; if (depth == 0) break; }
            else if (t->text == ":" && depth == 1) return true;
         }
      }
   return false;
}

string range_lower (string text, TplParser * parser, string & err, int & err_line, int & err_col)
{
   // trida kolekce: parser podle typu inicializace (__cm_auto, comp.cc on_simple_item) - bez
   // pomocneho parsovani celeho programu (drive parser->range_fors)
   ExcLower x;   // tokeny, stmt_end, upravy textu
   x.text = text;
   tpl_lex (text, x.toks, true);
   int serial = 0;
   int line_base = 0;   // #line N (cmm_main.cc preprocess_unit): radky jako v parseru prvniho pruchodu
   int line_raw = 0;
   for (int i = 0; i < x.toks.size (); i ++)
   {
      TplTok * t = x.toks.get (i);
      if (t->kind == 4 && t->text.substr (0, 6) == "#line ")
      {
         line_base = atoi (t->text.substr (6).c_str ());
         line_raw = t->line;
         continue;
      }
      int line = line_raw > 0 ? line_base + (t->line - line_raw - 1) : t->line;
      if (cmm_lib_main != "" && t->kind == 0 && (t->text == "foreach" || t->text == "Q_FOREACH") && x.is (i + 1, "("))
      {
         // foreach (T x, container) body  =>  a loop over a copy of the container (as the macro
         // of Qt: the container is evaluated once), elements by at (i):
         //    { const __cm_auto cm_rN = container ; for (__cm_auto cm_iN = cm_rN.begin (); cm_iN != cm_rN.end (); ++ cm_iN) { T x = * cm_iN; body } }
         int fclose = x.match (i + 1, "(", ")");
         int comma = -1;
         int fdepth = 0;
         for (int k = i + 1; k < fclose; k ++)
         {
            TplTok * u = x.toks.get (k);
            if (u->kind != 3) continue;
            if (u->text == "(" || u->text == "[" || u->text == "{") fdepth ++;
            else if (u->text == ")" || u->text == "]" || u->text == "}") fdepth --;
            else if (u->text == "," && fdepth == 1) comma = k;   // the last one: QMap <K, V> x, container
         }
         if (comma < 0) continue;
         // (foreach (item, list) of kernel/list.h of ToaruOS: one name, no type - a macro of the
         // source, left to the preprocessor)
         // (only in a source of C: foreach (indexPair, list) of Qt with a variable declared
         //  before - qstandarditemmodel.cpp - is the loop of Qt)
         if (comma == i + 3 && x.toks.get (i + 2)->kind == 0 &&
             cmm_lib_main.length () > 2 && cmm_lib_main.substr (cmm_lib_main.length () - 2) == ".c") continue;
         int fbody_end = x.stmt_end (fclose + 1);
         serial ++;
         string fr = "cm_r" + IntToStr (serial);
         string fn = "cm_i" + IntToStr (serial);
         string fdecl = text.substr (x.toks.get (i + 2)->pos, x.toks.get (comma - 1)->end - x.toks.get (i + 2)->pos);
         string fexpr = text.substr (x.toks.get (comma + 1)->pos, x.toks.get (fclose - 1)->end - x.toks.get (comma + 1)->pos);
         // (with the const iterators of the copy, as the macro of Qt: the functions it calls are in
         // the object that g++ makes of the same source; any container with begin () and end ())
         x.edit (t->pos, x.toks.get (fclose)->end,
                 "{ const __cm_auto " + fr + " = " + fexpr + " ; for ( __cm_auto " + fn + " = " + fr + " . begin ( ) ; " +
                 fn + " != " + fr + " . end ( ) ; ++ " + fn + " ) { " + fdecl + " = * " + fn + " ;");
         TplTok * fbe = x.toks.get (fbody_end);
         x.edit (fbe->end, fbe->end, " } }");
         continue;
      }
      if (cmm_lib_main != "" && t->kind == 0 && t->text == "struct" && i > 0 &&
          (x.toks.get (i - 1)->text == "static" || x.toks.get (i - 1)->text == "const"))
      {
         // static const struct [X] { ... } table [] = { ... };
         //    =>  struct X { ... } ; static const X table [] = { ... };
         // (a class and its variable in one declaration: the parser reads the variable as a statement)
         int open = x.is (i + 1, "{") ? i + 1 : (i + 2 < x.toks.size () && x.toks.get (i + 1)->kind == 0 && x.is (i + 2, "{")) ? i + 2 : -1;
         int first = i;
         while (first > 0 && x.toks.get (first - 1)->kind == 0 &&
                (x.toks.get (first - 1)->text == "static" || x.toks.get (first - 1)->text == "const")) first --;
         int sclose = open >= 0 ? x.match (open, "{", "}") : -1;
         bool has_var = sclose > 0 && sclose + 1 < x.toks.size () &&
                        (x.toks.get (sclose + 1)->kind == 0 || x.is (sclose + 1, "*"));
         if (has_var && ! (first > 0 && x.toks.get (first - 1)->text == "typedef"))
         {
            string sname = open == i + 2 ? x.toks.get (i + 1)->text : string ("");
            string prefix = text.substr (x.toks.get (first)->pos, t->pos - x.toks.get (first)->pos);
            x.edit (x.toks.get (first)->pos, t->pos, "");
            if (sname == "")
            {
               serial ++;
               sname = "__cm_table_" + IntToStr (serial);
               x.edit (t->end, t->end, " " + sname);
            }
            x.edit (x.toks.get (sclose)->end, x.toks.get (sclose)->end, " ; " + prefix + " " + sname + " ");
         }
         continue;
      }
      if (cmm_lib_main != "" && t->kind == 0 && t->text == "namespace" && x.is (i + 1, "{"))
      {
         // namespace { ... } of a source: its declarations (they are not made local to the file)
         int nclose = x.match (i + 1, "{", "}");
         x.edit (t->pos, x.toks.get (i + 1)->end, "");
         x.edit (x.toks.get (nclose)->pos, x.toks.get (nclose)->end, "");
         continue;
      }
      if (t->kind != 0 || t->text != "for" || ! x.is (i + 1, "(")) continue;
      int close = x.match (i + 1, "(", ")");
      if (cmm_lib_main != "")
      {
         // for (int i = 0, n = f (); c; s) body  =>  { int i = 0, n = f () ; for ( ; c; s) body }
         int semi = -1, assign = -1, sep = -1;
         int hdepth = 0;
         for (int k = i + 1; k < close && semi < 0; k ++)
         {
            TplTok * u = x.toks.get (k);
            if (u->kind != 3) continue;
            if (u->text == "(" || u->text == "[" || u->text == "{") hdepth ++;
            else if (u->text == ")" || u->text == "]" || u->text == "}") hdepth --;
            else if (hdepth != 1) continue;
            else if (u->text == ";") semi = k;
            else if (u->text == "=" && assign < 0) assign = k;
            else if (u->text == "," && assign >= 0) sep = k;
         }
         if (semi > i + 2 && sep >= 0)
         {
            int hbody_end = x.stmt_end (close + 1);
            string init = text.substr (x.toks.get (i + 2)->pos, x.toks.get (semi - 1)->end - x.toks.get (i + 2)->pos);
            x.edit (t->pos, x.toks.get (semi)->end, "{ " + init + " ; for ( ;");
            TplTok * hbe = x.toks.get (hbody_end);
            x.edit (hbe->end, hbe->end, " }");
            continue;
         }
      }
      int colon = -1;
      int depth = 0;
      for (int k = i + 1; k < close && colon < 0; k ++)
      {
         TplTok * u = x.toks.get (k);
         if (u->kind != 3) continue;
         if (u->text == "(" || u->text == "[" || u->text == "{") depth ++;
         else if (u->text == ")" || u->text == "]" || u->text == "}") depth --;
         else if (u->text == ":" && depth == 1) colon = k;
      }
      // for (p = c ? a : b; ...) - dvojtecka z ?: (range-for nema v zavorkach strednik)
      for (int k = i + 1; k < close && colon >= 0; k ++)
         if (x.toks.get (k)->kind == 3 && x.toks.get (k)->text == ";") colon = -1;
      if (colon < 0) continue;
      int body_end = x.stmt_end (close + 1);
      serial ++;
      string r = "cm_r" + IntToStr (serial);
      string n = "cm_i" + IntToStr (serial);
      string decl = text.substr (x.toks.get (i + 2)->pos, x.toks.get (colon - 1)->end - x.toks.get (i + 2)->pos);
      string expr = text.substr (x.toks.get (colon + 1)->pos, x.toks.get (close - 1)->end - x.toks.get (colon + 1)->pos);
      x.edit (t->pos, x.toks.get (close)->end,
              "{ __cm_auto & " + r + " = " + expr + " ; for ( int " + n + " = 0 ; " + n + " < " + r +
              " . size ( ) ; " + n + " ++ ) { " + decl + " = " + r + " [ " + n + " ] ;");
      TplTok * be = x.toks.get (body_end);
      x.edit (be->end, be->end, " } }");
   }
   if (cmm_lib_main != "")
   {
      // extern T f (...); extern T v; in a function: the declaration is moved before the function
      // (a declaration of the file)
      Sequence <bool> braces;      // true: the brace opens a function body or a statement
      int in_code = 0;
      int top_pos = x.toks.size () > 0 ? x.toks.get (0)->pos : 0;
      for (int i = 0; i < x.toks.size (); i ++)
      {
         TplTok * t = x.toks.get (i);
         if (t->kind == 3 && t->text == "{")
         {
            bool code = in_code > 0;
            if (i > 0)
            {
               TplTok * prev = x.toks.get (i - 1);
               if (prev->text == ")" || prev->text == "const" || prev->text == "else" || prev->text == "do" || prev->text == "try") code = true;
            }
            braces.add (code);
            if (code) in_code ++;
         }
         else if (t->kind == 3 && t->text == "}")
         {
            if (braces.size () > 0)
            {
               if (braces.get (braces.size () - 1)) in_code --;
               braces.pop ();
            }
            if (braces.size () == 0 && i + 1 < x.toks.size ()) top_pos = x.toks.get (i + 1)->pos;
         }
         else if (t->kind == 3 && t->text == ";" && braces.size () == 0)
         {
            if (i + 1 < x.toks.size ()) top_pos = x.toks.get (i + 1)->pos;
         }
         else if (t->kind == 0 && (t->text == "struct" || t->text == "union" || t->text == "enum") && in_code > 0 && i > 0 &&
                  (x.toks.get (i - 1)->text == ";" || x.toks.get (i - 1)->text == "{" || x.toks.get (i - 1)->text == "}"))
         {
            // union { ... } u;  enum { A, B } mode = A;  struct X { ... } x; in a function:
            //    =>  union N { ... } ; N u;   (the type, then its variable)
            int open = x.is (i + 1, "{") ? i + 1 : (i + 2 < x.toks.size () && x.toks.get (i + 1)->kind == 0 && x.is (i + 2, "{")) ? i + 2 : -1;
            int sclose = open >= 0 ? x.match (open, "{", "}") : -1;
            bool has_var = sclose > 0 && sclose + 1 < x.toks.size () &&
                           (x.toks.get (sclose + 1)->kind == 0 || x.is (sclose + 1, "*"));
            if (has_var)
            {
               string sname = open == i + 2 ? x.toks.get (i + 1)->text : string ("");
               if (sname == "")
               {
                  serial ++;
                  sname = "__cm_local_" + IntToStr (serial);
                  x.edit (t->end, t->end, " " + sname);
               }
               x.edit (x.toks.get (sclose)->end, x.toks.get (sclose)->end, " ; " + sname + " ");
            }
            // union { ... } ; u ; - the same in the text of an instance (printed from the tree of
            // the parser, where the variable is a statement after the type)
            else if (open == i + 1 && sclose > 0 && sclose + 3 < x.toks.size () && x.is (sclose + 1, ";") &&
                     x.toks.get (sclose + 2)->kind == 0 && x.is (sclose + 3, ";"))
            {
               serial ++;
               string sname = "__cm_local_" + IntToStr (serial);
               x.edit (t->end, t->end, " " + sname);
               x.edit (x.toks.get (sclose + 2)->pos, x.toks.get (sclose + 2)->pos, sname + " ");
            }
         }
         // (extern T f (); in a function: read by the parser in the global scope - comp.cc
         // parse_stat. It was moved in the text before the function, also into a part of the
         // source left out by #if ... #endif: the function was then called by its plain name.)
      }
   }
   err = "";
   err_line = 0;
   err_col = 0;
   return x.result ();
}

/* true => text obsahuje try nebo throw */
bool exc_check (string text)
{
   if (text.find ("try") == string::npos && text.find ("throw") == string::npos) return false;
   Sequence <TplTok *> toks;
   tpl_lex (text, toks, true);
   for (int i = 0; i < toks.size (); i ++)
      if (toks.get (i)->kind == 0 && (toks.get (i)->text == "try" || toks.get (i)->text == "throw")) return true;
   return false;
}

/* --lib-headers (a source of a library compiled together with objects of g++): exceptions of
   C++ cannot pass through the code of cmm, and its own exceptions (setjmp / longjmp of
   cminirt) are not the exceptions of the library. The source is compiled as with
   g++ -fno-exceptions would be: try { A } catch (...) { B } is the block { A }, the handlers
   are left out (blanked - the lines keep their numbers). A throw outside of a handler stays
   and is lowered as before. */
string exc_strip (string text)
{
   Sequence <TplTok *> toks;
   tpl_lex (text, toks, true);
   string out = text;
   bool changed = false;
   int n = toks.size ();
   for (int i = 0; i + 1 < n; i ++)
   {
      TplTok * t = toks.get (i);
      if (t->kind != 0) continue;
      int from = -1;
      int to = -1;
      // (directives between try and its block: try / #endif / { - the try that stayed sent the
      // whole source with its headers through two more parsers of exc_lower, 2026-12-14)
      int after_try = i + 1;
      while (after_try + 1 < n && toks.get (after_try)->kind == 4) after_try ++;
      if (t->text == "try" && toks.get (after_try)->text == "{")
      {
         from = t->pos;
         to = t->end;
      }
      else if (t->text == "catch" && toks.get (i + 1)->text == "(")
      {
         int k = i + 1;
         int depth = 0;
         for ( ; k < n; k ++)   // ( ... )
         {
            if (toks.get (k)->text == "(") depth ++;
            else if (toks.get (k)->text == ")") { depth --; if (depth == 0) break; }
         }
         if (k + 1 >= n || toks.get (k + 1)->text != "{") continue;
         k ++;
         depth = 0;
         for ( ; k < n; k ++)   // { ... }
         {
            if (toks.get (k)->kind != 3) continue;
            if (toks.get (k)->text == "{") depth ++;
            else if (toks.get (k)->text == "}") { depth --; if (depth == 0) break; }
         }
         if (k >= n) continue;
         from = t->pos;
         to = toks.get (k)->end;
         i = k;
      }
      if (from < 0) continue;
      string blank = "";
      for (int p = from; p < to; p ++)
         blank = blank + (text [p] == '\n' ? "\n" : " ");
      out = out.substr (0, from) + blank + out.substr (to);
      changed = true;
   }
   return changed ? out : text;
}

string exc_lower (string text, TplParser * parser, string & err, int & err_line, int & err_col)
{
   /* 1. try / catch, bloky uklidu (obsluhy jsou pak obycejne deklarace - prvni pruchod
      zna catch (int i)) */
   ExcLower x;
   x.text = text;
   tpl_lex (text, x.toks, true);
   {
      Sequence <string> keys;
      Sequence <string> values;
      parser->cleanup_decls (text, keys, values);
      for (int k = 0; k < keys.size (); k ++)
         if (keys.get (k).substr (0, 2) == "R ") x.rets.store (keys.get (k), values.get (k));
         else x.pads.store (keys.get (k), values.get (k));
   }
   x.run ();
   string out = text;
   if (x.err == "")
   {
      out = x.result ();
      /* 2. throw x; podle typu z prvniho pruchodu */
      ExcLower y;
      y.structure = false;
      y.throw_stat = true;
      y.serial = x.serial;
      y.text = out;
      tpl_lex (out, y.toks, true);
      Sequence <string> keys;
      Sequence <string> values;
      // (the types of the thrown values: the program is parsed once more - only when it has a throw)
      bool any_throw = false;
      for (int k = 0; k < y.toks.size () && ! any_throw; k ++)
         any_throw = y.toks.get (k)->kind == 0 && y.toks.get (k)->text == "throw";
      if (any_throw) parser->throw_types (out, keys, values);
      for (int k = 0; k < keys.size (); k ++)
         y.throws.store (keys.get (k), values.get (k));
      y.run ();
      if (y.err != "") x.err = y.err;
      if (y.err != "") { x.err_line = y.err_line; x.err_col = y.err_col; }
      else out = y.result ();
   }
   err = x.err;
   err_line = x.err_line;
   err_col = x.err_col;
   if (err != "") return text;
   return out;
}

/* ======================================================================

   Tridy jako struktury a obycejne funkce (2026-11-16, README kap. 100) - prepinac
   --plain-classes (CMM_PLAIN_CLASSES=1).  Pruchod textu hlavniho souboru za sablonami
   a vyjimkami (typy a vazby jmen z prvniho pruchodu - TplParser::tree); generatory
   pak dostanou jen struktury a funkce:

      class D : public B { int y; D () : B (5), y (2) { } int f (int a) override; ... };
      =>  struct D_vtab;
          struct D { D_vtab * cm_vptr; <polozky B> int y; };          baze na zacatku
          struct D_vtab { int (* f) (B * cm_this, int cm_a1); ... };  tabulka virt. metod
          D * D_ctor (D * cm_this);  int D_f (B * cm_this0, int a);   prototypy
          D_vtab D_vtab_inst = { D_f, ... };
          D * D_ctor (D * cm_this) { B_ctor ((B *) cm_this, 5); cm_this->cm_vptr = & D_vtab_inst;
                                     cm_this->y = 2; { } return cm_this; }

   - metoda T::f => T_f (T * cm_this, ...), polozka x v tele => cm_this -> x, this => cm_this;
     o.f (a) => T_f (& (o), a), p->f (a) => T_f ((p), a); staticka metoda T::s => T_s
   - virtualni metoda: slot ve struktuře T_vtab (self je trida, ktera metodu zavedla),
     volani pres T_f_virt (p, a) (jedno vyhodnoceni p); B::f (a) - prime volani B_f
   - konstruktor T_ctor (vraci cm_this): baze, vptr, polozky (seznam inicializace nebo
     T_ctor polozky), telo; destruktor T_dtor: vptr, telo, polozky pozpatku, baze
   - lokalni objekt: T x (a); => T x; T_ctor (& x, a); destruktor na konci bloku a pred
     return / break / continue (return x: { R cm_rvN = x; ...; return cm_rvN; })
   - new T (a) => T_ctor (new T, a); delete p => T_delete (p) (virtualni destruktor: slot
     cm_delete, ten zavola destruktor skutecne tridy a uvolni pamet)
   - globalni objekty: konstrukce v cm_globals_ctor () na zacatku main, staticke lokalni
     pri prvnim pruchodu; destruktory pres registr cm_dtor_reg / cm_dtor_run (konec main)
   - prevod ukazatele / reference na odvozenou tridu do baze: (B *) (d), * (B *) & (d)

   Trida, kterou pruchod neumi (operatory, kopirovaci konstruktor, staticke polozky,
   vice bazi, vnorene typy, docasne objekty T (a) ve vyrazu, objekty s destruktorem
   predavane hodnotou, dynamic_cast ...), zustane tridou pro generator - i s celou
   hierarchii a tridami, ktere ji obsahuji jako polozku.  CMM_PLAIN_CLASSES_REPORT=1
   vypise na stderr, ktere tridy se prevedly a proc ne.

   ====================================================================== */

bool cmm_plain_classes = false;

class ClsInfo
{
public:
   CmmClass * cls;
   string name;
   bool ok;
   string why;
   ClsInfo * base;
   int first;        // token class / struct
   int lbrace;
   int rbrace;
   int last;         // ';' za '}'
   bool vptr;
   int dtor_slot;    // slot virtualniho destruktoru (-1 = neni)
   bool needc;       // potrebuje konstruktor (vlastni, vptr, baze, polozky)
   bool needd;       // potrebuje destruktor (vlastni, baze, polozky)
   bool has_ctor;    // uzivatelsky konstruktor
   bool has_finit;   // inicializace polozky ve tride (int x = 5;)
   bool need_make;   // docasny objekt T (a) => T_cm_make (a)
   bool need_dyn;    // dynamic_cast <T *> => T_cm_dyncast
   bool need_dyn_ref;   // dynamic_cast <T &> => T_cm_dyncast_ref
   Sequence <CmmSimpleDecl *> statics;      // staticke polozky => globalni T_n
   Sequence <CmmSimpleDecl *> static_defs;  // jejich definice mimo tridu (int T::n = 0;) nebo nullptr
   int kind;         // druh v registru destruktoru
   Sequence <CmmSimpleDecl *> fields;   // deklarace polozek (prvni deklarator - text)
   Sequence <CmmSimpleDecl *> vars;     // vsechny polozky (int a, b; => a, b)
   Sequence <CmmSimpleDecl *> methods;  // metody, konstruktory, destruktor ve tride
   ClsInfo () : cls (nullptr), ok (true), base (nullptr), first (-1), lbrace (-1), rbrace (-1), last (-1),
                vptr (false), dtor_slot (-1), needc (false), needd (false), has_ctor (false), has_finit (false), need_make (false), need_dyn (false), need_dyn_ref (false), kind (0) { }
};

class ClsLower;

/* deti uzlu (TreeIfc) */
class ClsKids : public TreeIfc
{
public:
   Sequence <string> names;
   Sequence <CmmBasic *> items;
   void add (string name, CmmBasic * value) override
   {
      if (value != nullptr) { names.add (name); items.add (value); }
   }
};

/* nejmensi pozice v podstromu (prvni token vyrazu nebo deklarace) */
class ClsMinPos : public TreeIfc
{
public:
   int file;
   int line;
   int col;
   ClsMinPos () : file (-1), line (0), col (0) { }
   void take (CmmBasic * b)
   {
      if (b == nullptr) return;
      if (b->src_file == file && b->src_line > 0)
         if (line == 0 || b->src_line < line || (b->src_line == line && b->src_col < col))
         {
            line = b->src_line;
            col = b->src_col;
         }
      b->subitems (this);
   }
   void add (string name, CmmBasic * value) override { take (value); }
};

#include "cls-lower.h"   // class ClsLower

/* ---- methods of ClsLower ---- */

ClsLower::ClsLower ()
: tree (nullptr), emit (false), serial (0), err_line (0), err_col (0), e_dirty (true),
              cur_cls (nullptr), cur_func (nullptr), cur_mdecl (nullptr), cur_body (nullptr), cur_main (false),
              lambda_depth (0), callee (nullptr), skip_call (nullptr), reg_count (0), reg_size ("0"), has_main (false)
{ main_idx = -1; }

bool ClsLower::is (int i, string s)
{
   return i >= 0 && i < toks.size () && toks.get (i)->text == s && toks.get (i)->kind != 2;
}

int ClsLower::match (int i)
{
   string open = toks.get (i)->text;
   string close = open == "(" ? string (")") : open == "[" ? string ("]") : string ("}");
   int depth = 0;
   for (int k = i; k < toks.size (); k ++)
   {
      TplTok * t = toks.get (k);
      if (t->kind != 3) continue;
      if (t->text == open) depth ++;
      else if (t->text == close) { depth --; if (depth == 0) return k; }
   }
   return toks.size () - 1;
}

bool ClsLower::in_main (CmmBasic * b)
{
   return b != nullptr && b->src_line > 0 && recallFileName (b->src_file) == main_file;
}

int ClsLower::tok (CmmBasic * b)
{
   if (! in_main (b)) return -1;
   string key = IntToStr (b->src_line) + ":" + IntToStr (b->src_col);
   if (! tok_at.contains (key)) return -1;
   return tok_at.get (key);
}

int ClsLower::first_tok (CmmBasic * b)
{
   if (b == nullptr || main_idx < 0) return -1;
   ClsMinPos m;
   m.file = main_idx;   // uzel bez pozice (CmmCastExpr) - pozice z podstromu
   m.take (b);
   string key = IntToStr (m.line) + ":" + IntToStr (m.col);
   if (! tok_at.contains (key)) return -1;
   return tok_at.get (key);
}

/* posledni token vyrazu od tokenu k (konci , ; ) ] } na nulte urovni) */
int ClsLower::expr_end (int k)
{
   int depth = 0;
   for (int m = k; m < toks.size (); m ++)
   {
      TplTok * t = toks.get (m);
      if (t->kind != 3) continue;
      if (t->text == "(" || t->text == "[" || t->text == "{") depth ++;
      else if (t->text == ")" || t->text == "]" || t->text == "}")
      {
         if (depth == 0) return m - 1;
         depth --;
      }
      else if ((t->text == "," || t->text == ";") && depth == 0) return m - 1;
   }
   return toks.size () - 1;
}

/* ';' deklarace od tokenu k */
int ClsLower::semi_after (int k)
{
   int depth = 0;
   for (int m = k; m < toks.size (); m ++)
   {
      TplTok * t = toks.get (m);
      if (t->kind != 3) continue;
      if (t->text == "(" || t->text == "[" || t->text == "{") depth ++;
      else if (t->text == ")" || t->text == "]" || t->text == "}") depth --;
      else if (t->text == ";" && depth == 0) return m;
   }
   return toks.size () - 1;
}

string ClsLower::tok_text (int a, int b)   // tokeny [a, b] oddelene mezerou
{
   string result = "";
   for (int k = a; k <= b && k < toks.size (); k ++)
      result = result + (result != "" ? " " : "") + toks.get (k)->text;
   return result;
}

void ClsLower::edit (int pos, int end, string value, int rank)
{
   e_pos.add (pos);
   e_end.add (end);
   e_rank.add (rank);
   e_text.add (value);
   e_dirty = true;
}

void ClsLower::before (int t, string s, int depth)
{ if (emit) edit (toks.get (t)->pos, toks.get (t)->pos, s, -100000 + depth); }

void ClsLower::after (int t, string s, int depth)
{ if (emit) edit (toks.get (t)->end, toks.get (t)->end, s, -1000000 - depth); }

void ClsLower::repl (int a, int b, string s)
{ if (emit) edit (toks.get (a)->pos, toks.get (b)->end, s, 0); }

bool ClsLower::e_less (int a, int b)
{
   return e_pos.get (a) < e_pos.get (b) || (e_pos.get (a) == e_pos.get (b) && e_rank.get (a) < e_rank.get (b)) ||
          (e_pos.get (a) == e_pos.get (b) && e_rank.get (a) == e_rank.get (b) && a < b);
}

void ClsLower::sort_edits ()
{
   if (! e_dirty) return;
   int n = e_pos.size ();
   Sequence <int> a;
   Sequence <int> tmp;
   for (int k = 0; k < n; k ++) { a.add (k); tmp.add (k); }
   for (int width = 1; width < n; width = width * 2)   // razeni slevanim
   {
      for (int lo = 0; lo < n; lo += 2 * width)
      {
         int mid = lo + width < n ? lo + width : n;
         int hi = lo + 2 * width < n ? lo + 2 * width : n;
         int i = lo;
         int j = mid;
         int k = lo;
         while (i < mid && j < hi)
         {
            if (! e_less (a.get (j), a.get (i))) { tmp.change (k, a.get (i)); i ++; }
            else { tmp.change (k, a.get (j)); j ++; }
            k ++;
         }
         while (i < mid) { tmp.change (k, a.get (i)); i ++; k ++; }
         while (j < hi) { tmp.change (k, a.get (j)); j ++; k ++; }
      }
      for (int k = 0; k < n; k ++) a.change (k, tmp.get (k));
   }
   e_order.clear ();
   for (int k = 0; k < n; k ++) e_order.add (a.get (k));
   e_dirty = false;
}

/* text [a, b) (znaky) s upravami uvnitr */
string ClsLower::render (int a, int b)
{
   sort_edits ();
   string out = "";
   int cur = a;
   for (int k = 0; k < e_order.size (); k ++)
   {
      int e = e_order.get (k);
      int pos = e_pos.get (e);
      int end = e_end.get (e);
      if (pos < cur || end > b || pos < a) continue;
      if (pos > cur) out = out + text.substr (cur, pos - cur);
      out = out + e_text.get (e);
      cur = end;
   }
   if (cur < b) out = out + text.substr (cur, b - cur);
   return out;
}

string ClsLower::render_toks (int a, int b)   // tokeny [a, b] vcetne
{
   if (a > b) return "";
   return render (toks.get (a)->pos, toks.get (b)->end);
}

ClsInfo * ClsLower::info_of (CmmClass * cls)
{
   if (cls == nullptr) return nullptr;
   for (int k = 0; k < infos.size (); k ++)
      if (infos.get (k)->cls == cls) return infos.get (k);
   return nullptr;
}

ClsInfo * ClsLower::low (CmmClass * cls)   // prevadena trida
{
   ClsInfo * i = info_of (cls);
   return i != nullptr && i->ok ? i : nullptr;
}

void ClsLower::reject (ClsInfo * i, string why)
{
   if (i == nullptr || ! i->ok) return;
   i->ok = false;
   i->why = why;
}

void ClsLower::reject_cls (CmmClass * cls, string why)
{ reject (info_of (cls), why); }

bool ClsLower::derived_from (ClsInfo * d, ClsInfo * b)
{
   for (ClsInfo * k = d; k != nullptr; k = k->base)
      if (k == b) return true;
   return false;
}

CmmSimpleDecl * ClsLower::def_of (CmmSimpleDecl * decl)
{
   for (int k = 0; k < m_decl.size (); k ++)
      if (m_decl.get (k) == decl) return m_def.get (k);
   return nullptr;
}

int ClsLower::def_index (CmmSimpleDecl * def)
{
   for (int k = 0; k < m_def.size (); k ++)
      if (m_def.get (k) == def) return k;
   return -1;
}

bool ClsLower::is_operator_decl (CmmSimpleDecl * d)
{
   if (d->item_name.length () >= 8 && d->item_name.substr (0, 8) == "operator") return true;
   for (CmmDeclarator * dd = d->declarator; dd != nullptr; dd = dd->inner_declarator)
      if (CmmBasicDeclarator * bd = dd->toBasicDeclarator ())
         if (bd->qual_name != nullptr && bd->qual_name->toSpecialFuction () != nullptr) return true;
   return false;
}

CmmBasicDeclarator * ClsLower::basic_decl (CmmSimpleDecl * d)
{
   for (CmmDeclarator * dd = d->declarator; dd != nullptr; dd = dd->inner_declarator)
      if (CmmBasicDeclarator * bd = dd->toBasicDeclarator ()) return bd;
   return nullptr;
}

/* trida, ktera zavedla virtualni metodu (self parametru funkce), jinak trida metody */
ClsInfo * ClsLower::self_of (CmmSimpleDecl * m, ClsInfo * k)
{
   if (m != nullptr && m->virtual_method && m->virtual_index >= 0 && ! is_dtor_decl (m) && ! is_ctor_decl (m))
   {
      ClsInfo * r = info_of (intro_class (k->cls, m->virtual_index));
      if (r != nullptr) return r;
   }
   return k;
}

string ClsLower::cast_to (ClsInfo * s, ClsInfo * x)
{
   if (s == nullptr || s == x) return "";
   return "( " + s->name + " * ) ";
}

string ClsLower::method_name (CmmSimpleDecl * m, ClsInfo * k)
{
   if (is_dtor_decl (m)) return k->name + "_cm_dtor";
   if (is_ctor_decl (m)) return k->name + "_cm_ctor";
   return k->name + "_" + m->item_name;
}

/* deklarace ve tride: tokeny jmena, '(' a ')' parametru */
bool ClsLower::decl_parts (CmmSimpleDecl * d, int & start, int & name, int & lp, int & rp)
{
   start = first_tok (d);
   name = -1;
   if (start < 0) return false;
   if (is_ctor_decl (d) || is_dtor_decl (d))
   {
      for (int k = start; k < toks.size (); k ++)
         if (is (k, "(")) { lp = k; break; }
      name = lp - 1;
   }
   else
   {
      CmmBasicDeclarator * bd = basic_decl (d);
      if (bd == nullptr || bd->qual_name == nullptr) return false;
      if (CmmCompoundName * cn = bd->qual_name->toCompoundName ())
         name = tok (cn->right);
      else
         name = tok (bd->qual_name);
      if (name < 0) return false;
      lp = name + 1;
      if (CmmCompoundName * cn2 = bd->qual_name->toCompoundName ()) { name = first_tok (cn2); lp = tok (cn2->right) + 1; }
   }
   if (lp < 0 || ! is (lp, "(")) return false;
   rp = match (lp);
   return true;
}

/* parametry jako text: defaults - s implicitnimi hodnotami, named - jmena cm_aN
   (args: seznam cm_a1, cm_a2 ...) */
string ClsLower::params_text (int lp, int rp, bool defaults, bool named, string & args)
{
   args = "";
   if (rp == lp + 1 || (rp == lp + 2 && is (lp + 1, "void"))) return "";
   string result = "";
   int depth = 0;
   int start = lp + 1;
   int cnt = 0;
   for (int k = lp + 1; k <= rp; k ++)
   {
      TplTok * t = toks.get (k);
      bool end = k == rp;
      if (! end && t->kind == 3)
      {
         if (t->text == "(" || t->text == "[" || t->text == "{" || t->text == "<") depth ++;
         else if (t->text == ")" || t->text == "]" || t->text == "}" || t->text == ">") depth --;
      }
      if (end || (is (k, ",") && depth == 0))
      {
         int stop = k - 1;
         int eq = -1;
         int d2 = 0;
         for (int m = start; m <= stop; m ++)
         {
            if (is (m, "(") || is (m, "[") || is (m, "<")) d2 ++;
            else if (is (m, ")") || is (m, "]") || is (m, ">")) d2 --;
            else if (is (m, "=") && d2 == 0 && eq < 0) eq = m;
         }
         int to = (! defaults && eq >= 0) ? eq - 1 : stop;
         cnt ++;
         string p = "";
         if (named)
         {
            /* jmeno parametru: posledni jmeno pred = / [ / ) mimo zavorky typu */
            int nm = -1;
            int lim = eq >= 0 ? eq - 1 : stop;
            int d3 = 0;
            for (int m = start; m <= lim; m ++)
            {
               if (is (m, "(") || is (m, "[")) d3 ++;
               else if (is (m, ")") || is (m, "]")) d3 --;
               if (toks.get (m)->kind == 0 && (d3 == 0 || is (m - 1, "*")) && m > start) nm = m;
            }
            string a = "cm_a" + IntToStr (cnt);
            if (nm >= 0 && ! is (nm, "const") && ! is (nm, "int") && ! is (nm, "char") && ! is (nm, "long") &&
                ! is (nm, "short") && ! is (nm, "unsigned") && ! is (nm, "double") && ! is (nm, "float") &&
                ! is (nm, "bool") && ! is (nm, "signed") && ! is (nm, "void"))
               p = tok_text (start, nm - 1) + " " + a + " " + tok_text (nm + 1, lim);
            else
               p = tok_text (start, lim) + " " + a;
            if (defaults && eq >= 0) p = p + " " + tok_text (eq, stop);
            args = args + (args != "" ? " , " : "") + a;
         }
         else p = tok_text (start, to);
         result = result + (result != "" ? " , " : "") + p;
         start = k + 1;
      }
   }
   return result;
}

/* typ vysledku: tokeny [start, name) bez virtual, static, inline, explicit */
string ClsLower::result_text (int start, int name)
{
   string result = "";
   for (int k = start; k < name; k ++)
   {
      if (is (k, "virtual") || is (k, "static") || is (k, "inline") || is (k, "explicit") || is (k, "constexpr"))
         continue;
      result = result + (result != "" ? " " : "") + toks.get (k)->text;
   }
   return result;
}

void ClsLower::collect ()
{
   main_idx = -1;
   for (CmmItem * item = tree->first; item != nullptr && main_idx < 0; item = item->next)
      if (in_main (item)) main_idx = item->src_file;
   for (CmmItem * item = tree->first; item != nullptr; item = item->next)
   {
      CmmClass * cls = item->toClass ();
      if (cls == nullptr || cls->members == nullptr || ! in_main (cls)) continue;
      ClsInfo * i = new ClsInfo;
      i->cls = cls;
      i->name = cls->item_name;
      infos.add (i);
      i->first = tok (cls);
      if (i->first < 0 || ! (is (i->first, "class") || is (i->first, "struct")))
      {
         reject (i, "class keyword not found");
         continue;
      }
      for (int k = i->first; k < toks.size (); k ++)
         if (is (k, "{")) { i->lbrace = k; break; }
         else if (is (k, ";")) break;
      if (i->lbrace < 0) { reject (i, "no class body"); continue; }
      i->rbrace = match (i->lbrace);
      i->last = i->rbrace + 1;
      if (! is (i->last, ";")) { reject (i, "declarators after class body"); continue; }
   }
   for (int k = 0; k < infos.size (); k ++) check_class (infos.get (k));
}

void ClsLower::check_class (ClsInfo * i)
{
   CmmClass * cls = i->cls;
   if (is_cpp_class (cls)) reject (i, "C++ class");
   if (cls->style == unionStyle) reject (i, "union");
   if (cls->template_params != nullptr) reject (i, "template");
   int bases = 0;
   if (cls->base_list != nullptr)
      for (CmmBaseItem * b = cls->base_list->first; b != nullptr; b = b->next)
      {
         bases ++;
         if (b->a_virtual) reject (i, "virtual base");
      }
   if (bases > 1) reject (i, "multiple bases");
   if (bases == 1)
   {
      i->base = info_of (base_class (cls));
      if (i->base == nullptr) reject (i, "base is not a plain class");
   }
   i->vptr = has_vptr (cls);
   i->dtor_slot = virtual_dtor_index (cls);
   Sequence <string> virt_names;
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
   {
      if (item->toMemberVisibility () != nullptr) continue;
      CmmSimpleDecl * d = item->toSimpleDecl ();
      if (d == nullptr) { reject (i, "member is not a field or method"); continue; }
      if (is_conversion_decl (d) || is_operator_decl (d)) { reject (i, "operator"); continue; }
      if (is_func_decl (d))
      {
         i->methods.add (d);
         if (CmmConstructorDecl * cd = d->toConstructorDecl ())
            if (cd->a_delete || cd->a_default) reject (i, "= default / = delete");
         if (is_ctor_decl (d)) i->has_ctor = true;
         if (ov_has_dots (d)) reject (i, "variadic method");
         CmmSimpleDecl * def = d->body != nullptr ? d : definition (cls, d);
         if (def != nullptr && ! in_main (def)) reject (i, "method defined in another file");
         if (def == nullptr && ! is_pure (d) && (is_ctor_decl (d) || is_dtor_decl (d))) reject (i, "constructor without body");
         if (def != nullptr) { m_decl.add (d); m_def.add (def); m_cls.add (i); }
         if (d->virtual_method && ! is_dtor_decl (d))
         {
            for (int k = 0; k < virt_names.size (); k ++)
               if (virt_names.get (k) == d->item_name) reject (i, "overloaded virtual method");
            virt_names.add (d->item_name);
         }
         continue;
      }
      /* polozka (dalsi deklarator int a, b; je ve tride samostatne - continue_item) */
      if (is_static_decl (d))   // staticka polozka => globalni promenna T_n
      {
         CmmExpr * lim;
         CmmClass * sc = field_class (d, lim);
         if (sc != nullptr && (needs_ctor (sc) || needs_dtor (sc))) reject (i, "static field of class type");
         if (is_ref_decl (d) || d->continue_item || (d->continue_block != nullptr && d->continue_block->first != nullptr))
            reject (i, "static field");
         i->statics.add (d);
         i->static_defs.add (static_def (cls, d));
         continue;
      }
      if (d->init != nullptr)   // int x = 5; - v konstruktoru (jen skalar, ukazatel, retezec)
      {
         CmmExpr * lim;
         CmmInitSimple * isim = d->init->value != nullptr ? d->init->value->toInitSimple () : nullptr;
         if (isim == nullptr || isim->inner_expr == nullptr || field_class (d, lim) != nullptr)
            reject (i, "field initializer");
         else if (lim != nullptr) reject (i, "field initializer");
         else
         {
            int t = basic_decl (d) != nullptr ? tok (basic_decl (d)->qual_name) : -1;
            if (t < 0 || ! is (t + 1, "=")) reject (i, "field initializer");
            i->has_finit = true;
         }
      }
      if (is_ref_decl (d)) reject (i, "reference field");
      i->vars.add (d);
      if (d->continue_item) continue;
      i->fields.add (d);
   }
   if (user_copy_ctor (cls) != nullptr) reject (i, "copy constructor");
   /* polozka se jmenem polozky baze (struktura ma polozky baze primo) */
   for (ClsInfo * b = i->base; b != nullptr; b = b->base)
      for (int k = 0; k < i->vars.size (); k ++)
         for (int m = 0; m < b->vars.size (); m ++)
            if (i->vars.get (k)->item_name == b->vars.get (m)->item_name) reject (i, "field hides field of base");
   /* virtualni metoda se stejnym jmenem jako jina metoda (pretizeni) */
   for (int k = 0; k < i->methods.size (); k ++)
      for (int m = 0; m < i->methods.size (); m ++)
         if (k != m && i->methods.get (k)->item_name == i->methods.get (m)->item_name &&
             (i->methods.get (k)->virtual_method || i->methods.get (m)->virtual_method) &&
             ! is_ctor_decl (i->methods.get (k)) && ! is_dtor_decl (i->methods.get (k)))
            reject (i, "overloaded virtual method");
}

bool ClsLower::ptr_decl (CmmSimpleDecl * d)   // ukazatel (pole ne)
{
   for (CmmDeclarator * dd = d->declarator; dd != nullptr; dd = dd->inner_declarator)
      if (dd->toPointerDeclarator () != nullptr) return true;
   return false;
}

/* definice staticke polozky mimo tridu: int T::n = 0; */
CmmSimpleDecl * ClsLower::static_def (CmmClass * cls, CmmSimpleDecl * d)
{
   for (CmmItem * item = tree->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * g = item->toSimpleDecl ())
         if (g != d && g->body == nullptr && ! is_func_decl (g))
            if (CmmBasicDeclarator * bd = basic_decl (g))
               if (bd->qual_name != nullptr)
                  if (CmmCompoundName * cn = bd->qual_name->toCompoundName ())
                     if (cn->left != nullptr && cn->left->item_decl == cls && cn->right != nullptr &&
                         cn->right->toSimpleName () != nullptr && cn->right->toSimpleName ()->id == d->item_name)
                     {
                        if (! in_main (g)) return nullptr;
                        return g;
                     }
   return nullptr;
}

ClsInfo * ClsLower::static_owner (CmmSimpleDecl * g)   // definice staticke polozky prevadene tridy
{
   for (int k = 0; k < infos.size (); k ++)
      for (int m = 0; m < infos.get (k)->static_defs.size (); m ++)
         if (infos.get (k)->static_defs.get (m) == g) return infos.get (k)->ok ? infos.get (k) : nullptr;
   return nullptr;
}

/* staticka polozka prevadene tridy (jinak nullptr) */
ClsInfo * ClsLower::static_field (CmmSimpleDecl * sd)
{
   if (sd == nullptr || is_func_decl (sd)) return nullptr;
   if (! is_static_decl (sd) && ! sd->method_implementation) return nullptr;
   ClsInfo * k = low (member_class (sd));
   if (k == nullptr) return nullptr;
   for (int m = 0; m < k->statics.size (); m ++)
      if (k->statics.get (m) == sd || k->static_defs.get (m) == sd) return k;
   return nullptr;
}

/* polozky: trida polozky (i pole) */
CmmClass * ClsLower::field_class (CmmSimpleDecl * f, CmmExpr * & lim)
{
   lim = nullptr;
   if (ptr_decl (f) || is_ref_decl (f)) return nullptr;
   CmmClass * c = class_of_type (f->item_type);
   if (c == nullptr) c = class_of_array (f->item_type, lim);
   return c;
}

void ClsLower::compute_needs ()
{
   for (int round = 0; round < 50; round ++)
   {
      bool changed = false;
      for (int k = 0; k < infos.size (); k ++)
      {
         ClsInfo * i = infos.get (k);
         bool c = i->has_ctor || i->has_finit || i->vptr || (i->base != nullptr && i->base->needc);
         bool d = user_destructor (i->cls) != nullptr || (i->base != nullptr && i->base->needd);
         for (int f = 0; f < i->vars.size (); f ++)
         {
            CmmExpr * lim;
            ClsInfo * t = info_of (field_class (i->vars.get (f), lim));
            if (t != nullptr) { if (t->needc) c = true; if (t->needd) d = true; }
         }
         if (c != i->needc || d != i->needd) changed = true;
         i->needc = c;
         i->needd = d;
      }
      if (! changed) break;
   }
}

/* deklaratory deklarace (int a, b;) */
void ClsLower::declarators (CmmSimpleDecl * d, Sequence <CmmSimpleDecl *> & result)
{
   for (CmmSimpleDecl * v = d; v != nullptr; )
   {
      result.add (v);
      CmmItem * next = nullptr;
      if (v == d && d->continue_block != nullptr) next = d->continue_block->first;
      else if (v != d) next = v->next;
      v = next != nullptr ? next->toSimpleDecl () : nullptr;
   }
}

/* trida, ktera neni prevedena (i mimo hlavni soubor): polozky prevedenych trid
   s konstruktorem / destruktorem => ani ty se neprevedou */
void ClsLower::scan_holders (CmmItemSect * list)
{
   for (CmmItem * item = list != nullptr ? list->first : nullptr; item != nullptr; item = item->next)
   {
      CmmClass * cls = item->toClass ();
      if (cls == nullptr || cls->members == nullptr) continue;
      ClsInfo * self = low (cls);
      for (CmmItem * m = cls->members->first; m != nullptr; m = m->next)
      {
         if (m->toClass () != nullptr) continue;
         CmmSimpleDecl * d = m->toSimpleDecl ();
         if (d == nullptr || is_func_decl (d)) continue;
         Sequence <CmmSimpleDecl *> vs;
         declarators (d, vs);
         for (int k = 0; k < vs.size (); k ++)
         {
            CmmExpr * lim;
            CmmClass * fc = field_class (vs.get (k), lim);
            ClsInfo * t = info_of (fc);
            if (self == nullptr)
            {
               if (t != nullptr && t->ok && (t->needc || t->needd)) reject (t, "field of class " + cls->item_name + " that stays a class");
            }
            else
            {
               if (t == nullptr && fc != nullptr && (needs_ctor (fc) || needs_dtor (fc))) reject (self, "field of class type " + fc->item_name);
               if (t != nullptr && ! t->ok && (t->needc || t->needd)) reject (self, "field of class " + t->name + " that stays a class");
               if (lim != nullptr && t != nullptr && ! simple_lim (lim)) reject (self, "array field size");
            }
         }
      }
   }
}

bool ClsLower::simple_lim (CmmExpr * lim)
{ return lim != nullptr && first_tok (lim) >= 0; }

/* uzavreni: odmitnuta trida => baze, odvozene tridy */
bool ClsLower::propagate ()
{
   bool any = false;
   for (int round = 0; round < 100; round ++)
   {
      bool changed = false;
      for (int k = 0; k < infos.size (); k ++)
      {
         ClsInfo * i = infos.get (k);
         if (! i->ok) continue;
         if (i->base != nullptr && ! i->base->ok) { reject (i, "base " + i->base->name + " stays a class"); changed = true; }
         for (int m = 0; m < infos.size () && i->ok; m ++)
         {
            ClsInfo * d = infos.get (m);
            if (! d->ok && d->base == i) { reject (i, "derived class " + d->name + " stays a class"); changed = true; }
         }
      }
      int before_cnt = 0;
      for (int k = 0; k < infos.size (); k ++) if (infos.get (k)->ok) before_cnt ++;
      scan_holders (tree);
      int after_cnt = 0;
      for (int k = 0; k < infos.size (); k ++) if (infos.get (k)->ok) after_cnt ++;
      if (after_cnt != before_cnt) changed = true;
      if (! changed) break;
      any = true;
   }
   return any;
}

/* kontejnery a sablony s prevedenou tridou hodnotou (Sequence <T>): destruktor by
   se nezavolal */
void ClsLower::scan_template_args ()
{
   for (int k = 0; k < infos.size (); k ++)
   {
      ClsInfo * i = infos.get (k);
      if (! i->needd && ! i->needc) continue;
      for (int t = 1; t + 1 < toks.size (); t ++)
         if (toks.get (t)->kind == 0 && toks.get (t)->text == i->name && (is (t - 1, "<") || is (t - 1, ",")) &&
             (is (t + 1, ">") || is (t + 1, ",")))
            reject (i, "used as template argument by value");
   }
   bool rtti = false;
   for (int t = 0; t < toks.size (); t ++)
      if (toks.get (t)->kind == 0 && toks.get (t)->text == "typeid") rtti = true;
   if (rtti)
      for (int k = 0; k < infos.size (); k ++)
         if (infos.get (k)->vptr) reject (infos.get (k), "typeid in the program");
}

void ClsLower::kids (CmmBasic * b, ClsKids & k)
{ b->subitems (&k); }

void ClsLower::visit_list (CmmItemSect * list)
{
   if (list == nullptr) return;
   for (CmmItem * item = list->first; item != nullptr; item = item->next)
      visit (item, "item", 0);
}

void ClsLower::visit_kids (CmmBasic * b, int depth)
{
   ClsKids k;
   kids (b, k);
   for (int n = 0; n < k.items.size (); n ++)
      visit (k.items.get (n), k.names.get (n), depth + 1);
}

void ClsLower::run ()
{
   cur_cls = nullptr;
   main_decl = nullptr;
   for (CmmItem * item = tree->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * d = item->toSimpleDecl ())
         if (d->item_name == "main" && d->body != nullptr && in_main (d)) main_decl = d;
   for (CmmItem * item = tree->first; item != nullptr; item = item->next)
   {
      if (! in_main (item)) continue;
      if (CmmClass * cls = item->toClass ())
      {
         visit_class (cls);
         continue;
      }
      CmmSimpleDecl * d = item->toSimpleDecl ();
      if (d == nullptr) { visit (item, "item", 0); continue; }
      if (d->body != nullptr) { visit_function (d); continue; }
      if (is_func_decl (d)) continue;   // prototyp
      if (ClsInfo * so = static_owner (d))
      {
         /* int T::n = 0; - presune se za strukturu (text tridy), inicializace v kontextu tridy */
         ClsInfo * save = cur_cls;
         cur_cls = nullptr;
         decl_inits (d, 1);
         cur_cls = save;
         int a = first_tok (d);
         int e = a >= 0 ? semi_after (a) : -1;
         if (a < 0 || ! is (e, ";")) reject (so, "cannot locate static field definition");
         else repl (a, e, "");
         continue;
      }
      global_decl (d);
   }
}

void ClsLower::visit_class (CmmClass * cls)
{
   if (cls->members == nullptr) return;
   if (ClsInfo * c = low (cls))
   {
      ClsInfo * save = cur_cls;
      cur_cls = c;
      for (int k = 0; k < c->vars.size (); k ++)
      {
         CmmSimpleDecl * v = c->vars.get (k);
         if (v->init != nullptr && v->init->value != nullptr)
            if (CmmInitSimple * isim = v->init->value->toInitSimple ())
               if (isim->inner_expr != nullptr) visit (isim->inner_expr, "inner_expr", 1);
      }
      cur_cls = save;
   }
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
   {
      if (CmmClass * inner = item->toClass ()) { visit_class (inner); continue; }
      CmmSimpleDecl * d = item->toSimpleDecl ();
      if (d != nullptr && d->body != nullptr) visit_function (d);
   }
}

/* parametr nebo vysledek hodnotou prevedene tridy s destruktorem */
void ClsLower::check_value_type (CmmType * t, string what)
{
   if (t == nullptr || t->toReferenceDeclarator () != nullptr) return;
   ClsInfo * c = low (class_of_type (t));
   if (c != nullptr && c->needd) reject (c, what + " by value (destructor)");
}

void ClsLower::visit_function (CmmSimpleDecl * f)
{
   ClsInfo * save_cls = cur_cls;
   CmmSimpleDecl * save_func = cur_func;
   CmmSimpleDecl * save_mdecl = cur_mdecl;
   CmmCompoundStat * save_body = cur_body;
   bool save_main = cur_main;
   int ix = def_index (f);
   cur_cls = ix >= 0 ? low (m_cls.get (ix)->cls) : nullptr;
   cur_mdecl = ix >= 0 ? m_decl.get (ix) : nullptr;
   if (cur_cls != nullptr && is_static_decl (cur_mdecl)) cur_cls = nullptr;
   cur_func = f;
   cur_body = f->body;
   cur_main = f == main_decl;
   if (cur_main) has_main = true;
   if (ix >= 0 && ! is_ctor_decl (f) && ! is_dtor_decl (f)) check_value_type (decl_result_type (f), "result");
   /* parametr hodnotou: destruktor na konci funkce (rusi volany, jako generatory),
      kopie polymorfniho objektu (i odvozeneho) dostane vptr sve tridy */
   param_dtors = "";
   param_prologue = "";
   CmmItemSect * params = params_of (f);
   if (params != nullptr)
      for (CmmItem * p = params->first; p != nullptr; p = p->next)
         if (CmmSimpleDecl * s = p->toSimpleDecl ())
         {
            if (s->item_type == nullptr || s->item_type->toReferenceDeclarator () != nullptr || ptr_decl (s)) continue;
            ClsInfo * c = low (class_of_type (s->item_type));
            if (c == nullptr || s->item_name == "") continue;
            if (c->needd) param_dtors = " " + c->name + "_cm_dtor ( & " + s->item_name + " ) ;" + param_dtors;
            if (c->vptr) param_prologue = param_prologue + " " + s->item_name + " . cm_vptr = & " + c->name + "_vtab_inst ;";
         }
   if (ix >= 0 && cur_cls == nullptr && low (m_cls.get (ix)->cls) != nullptr && is_static_decl (cur_mdecl))
      static_header (f, low (m_cls.get (ix)->cls));
   else if (cur_cls != nullptr) method_header (f, cur_cls);
   /* seznam inicializace konstruktoru */
   if (CmmConstructorDecl * cd = f->toConstructorDecl ())
      if (cd->ctor_init != nullptr)
         for (CmmMemberInitializer * mi = cd->ctor_init->first; mi != nullptr; mi = mi->next)
            if (mi->params != nullptr)
               for (CmmItem * e = mi->params->first; e != nullptr; e = e->next)
                  visit (e, "item", 1);
   sc_kind.push (3);
   sc_code.push ("");
   sc_cls.push ("");
   visit (f->body, "body", 0);
   sc_kind.pop ();
   sc_code.pop ();
   sc_cls.pop ();
   cur_cls = save_cls;
   cur_func = save_func;
   cur_mdecl = save_mdecl;
   cur_body = save_body;
   cur_main = save_main;
}

void ClsLower::visit (CmmBasic * b, string role, int depth)
{
   if (b == nullptr) return;
   if (CmmCompoundStat * cs = b->toCompoundStat ()) { compound (cs); return; }
   if (CmmSimpleDecl * d = b->toSimpleDecl ())
   {
      if (d->body != nullptr) { visit_function (d); return; }   // lokalni funkce (lambda ne)
      other_decl (d, role);
      return;
   }
   if (b->toClass () != nullptr) { visit_class (b->toClass ()); return; }
   if (CmmLambdaExpr * le = b->toLambdaExpr ())
   {
      if (cur_cls != nullptr) reject (cur_cls, "lambda in method");
      lambda_depth ++;
      ClsInfo * save = cur_cls;
      CmmSimpleDecl * save_func = cur_func;
      cur_cls = nullptr;
      cur_func = nullptr;
      visit_kids (b, depth);
      sc_kind.push (3);
      sc_code.push ("");
      sc_cls.push ("");
      if (le->body != nullptr) visit (le->body, "body", depth + 1);
      sc_kind.pop ();
      sc_code.pop ();
      sc_cls.pop ();
      cur_cls = save;
      cur_func = save_func;
      lambda_depth --;
      return;
   }
   if (b->toForStat () != nullptr || b->toWhileStat () != nullptr || b->toDoStat () != nullptr ||
       b->toSwitchStat () != nullptr)
   {
      sc_kind.push (b->toSwitchStat () != nullptr ? 2 : 1);
      sc_code.push ("");
      sc_cls.push ("");
      visit_kids (b, depth);
      sc_kind.pop ();
      sc_code.pop ();
      sc_cls.pop ();
      return;
   }
   if (CmmReturnStat * r = b->toReturnStat ())
   {
      jump (b, 0, r->return_expr);
      if (r->return_expr != nullptr)
      {
         if (cur_func != nullptr && ! is_ctor_decl (cur_func) && ! is_dtor_decl (cur_func))
            convert (decl_result_type (cur_func), r->return_expr, depth);
         visit (r->return_expr, "return_expr", depth + 1);
      }
      return;
   }
   if (b->toBreakStat () != nullptr) { jump (b, 1, nullptr); return; }
   if (b->toContinueStat () != nullptr) { jump (b, 2, nullptr); return; }
   if (b->toGotoStat () != nullptr)
   {
      for (int k = 0; k < sc_cls.size (); k ++) reject_names (sc_cls.get (k), "goto");
      return;
   }
   if (CmmCallExpr * c = b->toCallExpr ()) { call (c, depth); return; }
   if (CmmModernCastExpr * mc = b->toModernCastExpr ())
      if (mc->cast_kind == dynamicCast) dyn_cast (mc, depth);
   if (CmmNewExpr * n = b->toNewExpr ()) { new_expr (n, depth); visit_kids (b, depth); return; }
   if (CmmDeleteExpr * de = b->toDeleteExpr ()) { delete_expr (de); visit_kids (b, depth); return; }
   if (b->toThisExpr () != nullptr)
   {
      if (cur_cls != nullptr)
      {
         int t = tok (b);
         if (t >= 0) repl (t, t, "cm_this");
      }
      return;
   }
   if (CmmAccessExpr * a = b->toAccessExpr ())
   {
      if (b != callee)
      {
         CmmDecl * fd = a->field_name != nullptr ? a->field_name->item_decl : nullptr;
         if (fd == nullptr) fd = a->item_decl;
         CmmSimpleDecl * sd = convSimpleDecl (fd);
         if (sd != nullptr && is_func_decl (sd)) reject (low (member_class (sd)), "method used as value");
         if (ClsInfo * sk = static_field (sd))
         {
            /* o.n => T_n (objekt se nevyhodnoti) */
            int ot = first_tok (a->left);
            int nt = a->field_name != nullptr ? tok (a->field_name) : -1;
            if (a->field_name != nullptr && a->field_name->toCompoundName () != nullptr) nt = tok (a->field_name->toCompoundName ()->right);
            if (ot < 0 || nt < 0) reject (sk, "cannot locate static field");
            else repl (ot, nt, sk->name + "_" + sd->item_name);
            return;
         }
      }
      visit (a->left, "left", depth + 1);   // field_name se nevypisuje
      return;
   }
   if (CmmCompoundName * cn = b->toCompoundName ())
   {
      CmmSimpleDecl * sd = convSimpleDecl (cn->item_decl != nullptr ? cn->item_decl : cn->right->item_decl);
      if (b != callee && sd != nullptr && is_func_decl (sd)) reject (low (member_class (sd)), "method used as value");
      if (ClsInfo * sk = static_field (sd))
      {
         int a = first_tok (cn);
         int e = tok (cn->right);
         if (a < 0 || e < 0) reject (sk, "cannot locate static field");
         else repl (a, e, sk->name + "_" + sd->item_name);
         return;
      }
      if (b != callee && sd != nullptr && ! is_func_decl (sd) && low (member_class (sd)) != nullptr)
         reject (low (member_class (sd)), "qualified field name");
      return;
   }
   if (CmmSimpleName * sn = b->toSimpleName ())
   {
      simple_name (sn, role);
      return;
   }
   if (CmmSimpleStat * ss = b->toSimpleStat ())
      if (ss->inner_expr != nullptr && ss->inner_expr->kind == assignExpr)
      {
         assign_stat (ss, depth);
         return;
      }
   if (CmmBinaryExpr * be = b->toBinaryExpr ())
      if (be->kind == assignExpr && be->left != nullptr)
      {
         bool ptr;
         ClsInfo * lc = expr_class (be->left, ptr);
         if (lc != nullptr && ! ptr && lc->vptr) reject (lc, "assignment of polymorphic object in expression");
         convert (exc_expr_type (be->left), be->right, depth, lc != nullptr && ! ptr && lc->vptr);
      }
   visit_kids (b, depth);
}

/* x = y; - polymorfni objekt: vptr cile zustava (operator = ho nekopiruje) */
void ClsLower::assign_stat (CmmSimpleStat * ss, int depth)
{
   CmmBinaryExpr * be = ss->inner_expr->toBinaryExpr ();
   bool ptr;
   ClsInfo * lc = be != nullptr ? expr_class (be->left, ptr) : nullptr;
   if (lc == nullptr || ptr || ! lc->vptr)
   {
      visit_kids (ss, depth);   // prevod v BinaryExpr
      return;
   }
   convert (exc_expr_type (be->left), be->right, depth + 1, true);
   visit (be->left, "left", depth + 2);
   visit (be->right, "right", depth + 2);
   CmmExpr * l = be->left;
   bool simple = true;
   for (CmmExpr * e = l; e != nullptr; )
   {
      if (e->toSimpleName () != nullptr || e->toThisExpr () != nullptr) break;
      if (CmmAccessExpr * a = e->toAccessExpr ()) { e = a->left; continue; }
      if (CmmUnaryExpr * u = e->toUnaryExpr ()) { if (e->kind == derefExpr) { e = u->param; continue; } }
      simple = false;
      break;
   }
   int a = first_tok (l);
   int st = first_tok (ss);
   int semi = st >= 0 ? semi_after (st) : -1;
   int eq = -1;
   for (int k = a; k >= 0 && k <= semi; k ++)
      if (is (k, "=")) { eq = k; break; }
   if (! simple || a < 0 || st != a || ! is (semi, ";") || eq < 0)
   {
      reject (lc, "assignment of polymorphic object");
      return;
   }
   string left = render_toks (a, eq - 1);
   string v = "cm_v" + IntToStr (++ serial);
   before (a, "{ " + lc->name + "_vtab * " + v + " = ( " + left + " ) . cm_vptr ; ", 0);
   after (semi, " ( " + left + " ) . cm_vptr = " + v + " ; }", 0);
}

void ClsLower::reject_names (string names, string why)   // |A|B|
{
   for (int k = 0; k < infos.size (); k ++)
      if (names.find ("|" + infos.get (k)->name + "|") != string::npos) reject (infos.get (k), why);
}

void ClsLower::simple_name (CmmSimpleName * n, string role)
{
   if (role == "qual_name" || role == "type_spec" || role == "simp_name" || role == "from_cls") return;
   CmmDecl * d = n->item_decl;
   if (d == nullptr || d->toClass () != nullptr) return;
   CmmSimpleDecl * sd = convSimpleDecl (d);
   if (sd == nullptr) return;
   ClsInfo * k = low (member_class (sd));
   if (k == nullptr || ! in_members (sd)) return;
   if (ClsInfo * sk = static_field (sd))
   {
      int t = tok (n);
      if (t >= 0) repl (t, t, sk->name + "_" + n->id);
      return;
   }
   if (is_func_decl (sd))
   {
      if (n != callee) reject (k, "method used as value");
      return;
   }
   if (! is_field (sd)) return;
   if (cur_cls == nullptr || ! derived_from (cur_cls, k)) { reject (k, "field outside method"); return; }
   int t = tok (n);
   if (t >= 0) repl (t, t, "cm_this -> " + n->id);
}

void ClsLower::call (CmmCallExpr * c, int depth)
{
   CmmExpr * left = c->left;
   CmmBasic * save = callee;
   /* docasny objekt T (a) */
   if (left != nullptr && left->item_decl != nullptr && (left->toSimpleName () != nullptr || left->toCompoundName () != nullptr))
      if (CmmClass * tc = left->item_decl->toClass ())
         if (low (tc) != nullptr && c != skip_call) temporary (c, low (tc), depth);
   CmmSimpleDecl * m = called_decl (c);
   ClsInfo * k = m != nullptr && in_members (m) ? low (member_class (m)) : nullptr;
   if (k != nullptr && is_func_decl (m)) method_call (c, m, k, depth);
   if (m != nullptr && c->param_list != nullptr) convert_args (m, c->param_list, depth);
   callee = left;
   visit (left, "left", depth + 1);
   callee = save;
   if (c->param_list != nullptr)
      for (CmmItem * e = c->param_list->first; e != nullptr; e = e->next)
         visit (e, "item", depth + 1);
}

/* dynamic_cast <T *> (p) => T_cm_dyncast ((R *) (p)), <T &> (x) => * T_cm_dyncast_ref ((R *) & (x))
   (R - trida, ktera zavedla vptr; retez tabulek pres cm_parent) */
void ClsLower::dyn_cast (CmmModernCastExpr * mc, int depth)
{
   bool ptr;
   ClsInfo * src = expr_class (mc->param, ptr);
   int a = first_tok (mc);
   int t = a + 2;
   if (is (t, "const")) t ++;
   bool tptr = is (t + 1, "*");
   bool tref = is (t + 1, "&");
   ClsInfo * target = nullptr;
   for (int k = 0; k < infos.size (); k ++)
      if (infos.get (k)->ok && t < toks.size () && infos.get (k)->name == toks.get (t)->text) target = infos.get (k);
   if (src == nullptr && target == nullptr) return;   // trida pro generator
   bool ok = a >= 0 && is (a, "dynamic_cast") && is (a + 1, "<") && toks.get (t)->kind == 0 && (tptr || tref) &&
             is (t + 2, ">") && is (t + 3, "(");
   if (! ok || src == nullptr || target == nullptr)
   {
      reject (src, "dynamic_cast");
      reject (target, "dynamic_cast");
      return;
   }
   int lp = t + 3;
   int rp = match (lp);
   if (derived_from (src, target))   // k bazi - staticky prevod
   {
      if (tptr) { repl (a, lp, "( ( " + target->name + " * ) ("); after (rp, " )", depth * 2); }
      else { repl (a, lp, "( * ( " + target->name + " * ) & ("); after (rp, " )", depth * 2); }
      return;
   }
   ClsInfo * root = info_of (vptr_root (target->cls));
   if (tptr && src->vptr && ! derived_from (target, src) && (root == nullptr || info_of (vptr_root (src->cls)) != root))
   {
      /* nepribuzna trida (jednoducha dedicnost): vysledek je vzdy nullptr */
      repl (a, rp, "( ( " + target->name + " * ) 0 )");
      return;
   }
   if (! target->vptr || root == nullptr || info_of (vptr_root (src->cls)) != root)
   {
      reject (src, "dynamic_cast");
      reject (target, "dynamic_cast");
      return;
   }
   if (tptr)
   {
      target->need_dyn = true;
      repl (a, lp, target->name + "_cm_dyncast ( ( " + root->name + " * ) (");
      after (rp, " )", depth * 2);
   }
   else
   {
      target->need_dyn = true;
      target->need_dyn_ref = true;
      repl (a, lp, "( * " + target->name + "_cm_dyncast_ref ( ( " + root->name + " * ) & (");
      after (rp, " ) )", depth * 2);
   }
}

/* docasny objekt T (a) => T_cm_make (a) (jen trida s konstruktorem a bez destruktoru) */
void ClsLower::temporary (CmmCallExpr * c, ClsInfo * t, int depth)
{
   if (t->needd || ! t->needc) { reject (t, "temporary object"); return; }
   Sequence <CmmExpr *> values;
   if (c->param_list != nullptr)
      for (CmmItem * e = c->param_list->first; e != nullptr; e = e->next)
         if (e->toExpr () != nullptr) values.add (e->toExpr ());
   if (t->has_ctor)
   {
      int inx = find_ctor (t->cls, values.size (), &values);
      Sequence <CmmSimpleDecl *> list;
      constructors (t->cls, list);
      if (inx < 0 || inx >= list.size ()) { reject (t, "temporary object"); return; }
      if (c->param_list != nullptr) convert_args (list.get (inx), c->param_list, depth);
   }
   else if (values.size () > 0) { reject (t, "temporary object"); return; }
   int nt = c->left->toCompoundName () != nullptr ? tok (c->left->toCompoundName ()->right) : tok (c->left);
   int st = first_tok (c->left);
   if (nt < 0 || st < 0 || ! is (nt + 1, "(")) { reject (t, "cannot locate temporary object"); return; }
   t->need_make = true;
   repl (st, nt, t->name + "_cm_make");
}

void ClsLower::method_call (CmmCallExpr * c, CmmSimpleDecl * m, ClsInfo * k, int depth)
{
   CmmExpr * left = c->left;
   bool stat = is_static_decl (m);
   bool qualified = false;
   int name_first = -1;   // prvni token jmena (T :: f nebo f)
   int name_last = -1;
   CmmAccessExpr * acc = left->toAccessExpr ();
   if (acc != nullptr)
   {
      CmmName * fn = acc->field_name;
      if (fn != nullptr && fn->toCompoundName () != nullptr) qualified = true;
      name_first = first_tok (fn);
      name_last = fn != nullptr && fn->toCompoundName () != nullptr ? tok (fn->toCompoundName ()->right) : tok (fn);
   }
   else if (CmmCompoundName * cn = left->toCompoundName ())
   {
      qualified = true;
      name_first = first_tok (cn);
      name_last = tok (cn->right);
   }
   else
   {
      name_first = tok (left);
      name_last = name_first;
   }
   if (name_first < 0 || name_last < 0 || ! is (name_last + 1, "("))
   {
      reject (k, "cannot locate method call");
      return;
   }
   int lp = name_last + 1;
   int rp = match (lp);
   bool args = rp > lp + 1;
   ClsInfo * s = self_of (m, k);
   string fn = method_name (m, k);
   bool virt = m->virtual_method && ! qualified;
   if (virt) fn = s->name + "_" + m->item_name + "_virt";
   if (acc == nullptr)
   {
      if (stat) { repl (name_first, name_last, fn); return; }
      if (cur_cls == nullptr || ! derived_from (cur_cls, k)) { reject (k, "method call outside method"); return; }
      repl (name_first, lp, fn + " ( " + cast_to (s, cur_cls) + "cm_this" + (args ? " ," : ""));
      return;
   }
   /* o.f (...), p->f (...) */
   CmmExpr * obj = acc->left;
   int ot = first_tok (obj);
   int dot = name_first - 1;
   bool arrow = is (dot, "->");
   if (ot < 0 || ! (is (dot, ".") || arrow)) { reject (k, "cannot locate object of method call"); return; }
   if (stat) { repl (ot, lp, fn + " ("); return; }
   CmmType * otype = exc_expr_type (obj);
   ClsInfo * x = nullptr;
   if (obj->toThisExpr () != nullptr) x = cur_cls;
   else x = low (arrow ? class_of_ptr (otype) : class_of_type (otype));
   if (x == nullptr) { reject (k, "unknown object class in method call"); return; }
   if (! arrow)
   {
      if (CmmCallExpr * oc = obj->toCallExpr ())
         if (! returns_ref (called_decl (oc))) { reject (k, "method call on temporary object"); return; }
   }
   before (ot, fn + " ( " + cast_to (s, x) + (arrow ? "( " : "& ( "), depth * 2);
   repl (dot, lp, ")" + string (args ? " ," : ""));
}

/* argumenty volani: prevod ukazatele / reference na odvozenou tridu */
void ClsLower::convert_args (CmmSimpleDecl * m, CmmItemSect * args, int depth)
{
   CmmItemSect * params = params_of (m);
   if (params == nullptr) return;
   CmmItem * p = params->first;
   for (CmmItem * a = args->first; a != nullptr && p != nullptr; a = a->next)
   {
      CmmSimpleDecl * ps = p->toSimpleDecl ();
      if (ps == nullptr) break;
      if (CmmExpr * e = a->toExpr ()) convert (ps->item_type, e, depth, true);
      p = p->next;
   }
}

/* typ vyrazu: trida (ptr - ukazatel na tridu) */
ClsInfo * ClsLower::expr_class (CmmExpr * e, bool & ptr)
{
   ptr = false;
   if (e == nullptr) return nullptr;
   if (CmmNewExpr * n = e->toNewExpr ())
   {
      ptr = true;
      if (n->type1 != nullptr && n->type1->type_spec != nullptr && n->type1->type_spec->toExpr () != nullptr)
         return low (convClass (n->type1->type_spec->toExpr ()->item_decl));
      return nullptr;
   }
   if (e->toThisExpr () != nullptr && cur_cls != nullptr) { ptr = true; return cur_cls; }
   CmmType * t = exc_expr_type (e);
   if (t == nullptr) return nullptr;
   ClsInfo * c = low (class_of_ptr (t));
   if (c != nullptr && strip_ref (t) != nullptr && strip_ref (t)->toPointerDeclarator () != nullptr) { ptr = true; return c; }
   return low (class_of_type (t));
}

void ClsLower::convert (CmmType * target, CmmExpr * e, int depth, bool slice)
{
   if (target == nullptr || e == nullptr) return;
   bool ptr;
   ClsInfo * from = expr_class (e, ptr);
   if (from == nullptr) return;
   CmmType * t = strip_cv (target);
   bool ref = false;
   if (CmmReferenceDeclarator * r = t->toReferenceDeclarator ()) { ref = true; t = strip_cv (r->type_from); }
   ClsInfo * to = nullptr;
   bool tptr = false;
   if (! ref)
      if (CmmPointerDeclarator * pd = t->toPointerDeclarator ())
      {
         tptr = true;
         to = low (class_of_type (pd->type_from));
      }
   if (to == nullptr && ! tptr) to = low (class_of_type (t));
   if (to == nullptr || to == from || ptr != tptr) return;
   if (! derived_from (from, to)) return;
   int a = first_tok (e);
   if (a < 0) { reject (from, "cannot locate converted expression"); return; }
   int b = expr_end (a);
   if (ptr)
   {
      before (a, "( " + to->name + " * ) ( ", depth * 2 - 1);
      after (b, " )", depth * 2 - 1);
   }
   else
   {
      if (! ref && to->vptr && ! slice) { reject (to, "slicing of polymorphic object"); return; }
      before (a, "( * ( " + to->name + " * ) & ( ", depth * 2 - 1);
      after (b, " ) )", depth * 2 - 1);
   }
}

void ClsLower::new_expr (CmmNewExpr * n, int depth)
{
   if (n->type1 == nullptr || n->type1->type_spec == nullptr || n->type1->type_spec->toExpr () == nullptr) return;
   ClsInfo * c = low (convClass (n->type1->type_spec->toExpr ()->item_decl));
   if (c == nullptr) return;
   if (n->type1->first != nullptr)
   {
      if (c->needc || c->needd || c->vptr) reject (c, "new T [n]");
      return;
   }
   int nt = tok (n);
   int tt = tok (n->type1->type_spec);
   if (nt < 0 || tt < 0 || ! is (nt, "new") || tt != nt + 1)
   {
      if (c->needc) reject (c, "cannot locate new");
      return;
   }
   if (is (tt + 1, "["))
   {
      if (c->needc || c->needd || c->vptr) reject (c, "new T [n]");
      return;
   }
   /* argumenty: vyber konstruktoru podle typu (prevody na bazi) */
   if (n->init_list != nullptr && c->has_ctor)
   {
      Sequence <CmmExpr *> values;
      for (CmmItem * e = n->init_list->first; e != nullptr; e = e->next)
         if (e->toExpr () != nullptr) values.add (e->toExpr ());
      int inx = find_ctor (c->cls, values.size (), &values);
      Sequence <CmmSimpleDecl *> list;
      constructors (c->cls, list);
      if (inx >= 0 && inx < list.size ()) convert_args (list.get (inx), n->init_list, depth);
   }
   if (! c->needc) return;
   string fn = c->name + "_cm_ctor";
   if (is (tt + 1, "("))
   {
      int rp = match (tt + 1);
      if (rp == tt + 2) repl (nt, rp, fn + " ( new " + c->name + " )");
      else repl (nt, tt + 1, fn + " ( new " + c->name + " ,");
   }
   else if (is (tt + 1, "{")) reject (c, "new T { }");
   else repl (nt, tt, fn + " ( new " + c->name + " )");
}

void ClsLower::delete_expr (CmmDeleteExpr * d)
{
   bool ptr;
   ClsInfo * c = expr_class (d->param, ptr);
   if (c == nullptr || ! ptr) return;
   bool vd = c->dtor_slot >= 0;
   if (d->a_array)
   {
      if (c->needd || vd) reject (c, "delete [] of objects with destructor");
      return;
   }
   if (! c->needd && ! vd) return;
   int dt = tok (d);
   int a = first_tok (d->param);
   if (dt < 0 || a < 0 || ! is (dt, "delete")) { reject (c, "cannot locate delete"); return; }
   int b = expr_end (a);
   repl (dt, dt, c->name + "_cm_free (");
   after (b, " )", 0);
}

void ClsLower::compound (CmmCompoundStat * cs)
{
   bool fbody = cs == cur_body;
   cur_body = nullptr;
   sc_kind.push (0);
   sc_code.push (fbody ? param_dtors : string (""));
   sc_cls.push ("");
   int open = tok (cs);
   if (fbody && cur_main && open >= 0 && is (open, "{") && emit)
      after (open, " cm_globals_init ( ) ;", 0);
   if (fbody && param_prologue != "" && open >= 0 && is (open, "{")) after (open, param_prologue, 1);
   if (fbody) { param_dtors = ""; param_prologue = ""; }
   if (cs->body != nullptr)
      for (CmmItem * item = cs->body->first; item != nullptr; item = item->next)
      {
         CmmSimpleDecl * d = item->toSimpleDecl ();
         if (d != nullptr && d->body == nullptr && ! is_func_decl (d)) local_decl (d);
         else visit (item, "item", 1);
      }
   string code = sc_code.last ();
   if (fbody) code = code + func_tail ();
   if (code != "" && open >= 0 && is (open, "{")) before (match (open), code, 0);
   sc_kind.pop ();
   sc_code.pop ();
   sc_cls.pop ();
}

/* konec funkce: destruktor (polozky, baze), main (registr destruktoru) */
string ClsLower::func_tail ()
{
   string code = "";
   if (cur_cls != nullptr && cur_func != nullptr && is_dtor_decl (cur_func)) code = code + dtor_tail (cur_cls);
   if (cur_cls != nullptr && cur_func != nullptr && is_ctor_decl (cur_func)) code = code + " return cm_this ;";
   if (cur_main) code = code + " cm_dtor_run ( ) ;";
   return code;
}

/* kod pred skokem: destruktory bloku az po cil */
void ClsLower::jump (CmmBasic * b, int kind, CmmExpr * value)
{
   string code = "";
   string names = "";
   for (int k = sc_kind.size () - 1; k >= 0; k --)
   {
      int sk = sc_kind.get (k);
      if (kind == 1 && (sk == 1 || sk == 2)) break;
      if (kind == 2 && sk == 1) break;
      if (sk == 3) break;
      code = code + sc_code.get (k);
      names = names + sc_cls.get (k);
   }
   bool ctor = cur_cls != nullptr && cur_func != nullptr && is_ctor_decl (cur_func);
   if (kind == 0)
   {
      if (cur_cls != nullptr && cur_func != nullptr && is_dtor_decl (cur_func)) code = code + dtor_tail (cur_cls);
      if (cur_main) code = code + " cm_dtor_run ( ) ;";
   }
   if (code == "" && ! (kind == 0 && ctor)) return;
   int t = tok (b);
   if (t < 0) { reject_names (names, "cannot locate jump statement"); return; }
   string w = toks.get (t)->text;
   if (kind != 0 || value == nullptr)
   {
      int semi = t + 1;
      if (! is (semi, ";")) { reject_names (names, "cannot locate jump statement"); return; }
      repl (t, semi, "{" + code + " " + w + (ctor ? " cm_this" : "") + " ; }");
      return;
   }
   /* return x; => { R cm_rvN = x; kod return cm_rvN; } */
   int a = first_tok (value);
   if (a < 0) { reject_names (names, "cannot locate return value"); return; }
   int e = expr_end (a);
   if (! is (e + 1, ";")) { reject_names (names, "cannot locate return value"); return; }
   CmmType * rt = cur_func != nullptr ? decl_result_type (cur_func) : nullptr;
   if (rt != nullptr && is_void_type (rt))
   {
      repl (t, t, "{");
      repl (e + 1, e + 1, " ;" + code + " return ; }");
      return;
   }
   string type = "";
   if (rt != nullptr)
   {
      CmmType * base = rt;
      bool ref = false;
      if (CmmReferenceDeclarator * r = rt->toReferenceDeclarator ()) { ref = true; base = r->type_from; }
      ClsInfo * rc = low (class_of_type (base));
      if (! ref && class_of_type (base) != nullptr && rc == nullptr) type = "";
      else
      {
         type = tpl_type_text (base, ! ref);
         if (type.find ('(') != string::npos) type = "";
         if (type != "" && ref) type = type + " &";
      }
   }
   if (type == "") { reject_names (names, "return value type for destructor call"); return; }
   string r = "cm_rv" + IntToStr (++ serial);
   repl (t, t, "{ " + type + " " + r + " =");
   repl (e + 1, e + 1, " ;" + code + " return " + r + " ; }");
}

string ClsLower::dtor_call (ClsInfo * c, string place, CmmExpr * lim)   // place: vyraz objektu (bez &)
{
   if (lim == nullptr) return " " + c->name + "_cm_dtor ( & " + place + " ) ;";
   string k = "cm_k" + IntToStr (++ serial);
   string n = render_toks (first_tok (lim), expr_end (first_tok (lim)));
   return " for ( int " + k + " = ( " + n + " ) - 1 ; " + k + " >= 0 ; " + k + " -- ) " + c->name + "_cm_dtor ( & " +
          place + " [ " + k + " ] ) ;";
}

string ClsLower::ctor_call (ClsInfo * c, string place, CmmExpr * lim, string args)
{
   if (lim == nullptr) return " " + c->name + "_cm_ctor ( & " + place + (args != "" ? " , " + args : string ("")) + " ) ;";
   string k = "cm_k" + IntToStr (++ serial);
   string n = render_toks (first_tok (lim), expr_end (first_tok (lim)));
   return " for ( int " + k + " = 0 ; " + k + " < ( " + n + " ) ; " + k + " ++ ) " + c->name + "_cm_ctor ( & " +
          place + " [ " + k + " ] ) ;";
}

string ClsLower::reg_call (ClsInfo * c, string place, CmmExpr * lim)
{
   if (c->kind == 0) c->kind = ++ reg_count;
   if (lim == nullptr)
   {
      reg_size = reg_size + " + 1";
      return " cm_dtor_reg ( " + IntToStr (c->kind) + " , & " + place + " ) ;";
   }
   string k = "cm_k" + IntToStr (++ serial);
   string n = render_toks (first_tok (lim), expr_end (first_tok (lim)));
   reg_size = reg_size + " + ( " + n + " )";
   return " for ( int " + k + " = 0 ; " + k + " < ( " + n + " ) ; " + k + " ++ ) cm_dtor_reg ( " + IntToStr (c->kind) +
          " , & " + place + " [ " + k + " ] ) ;";
}

/* objekt prevedene tridy v deklaraci: trida, pole (lim) */
ClsInfo * ClsLower::object_class (CmmSimpleDecl * v, CmmExpr * & lim)
{
   lim = nullptr;
   if (is_ref_decl (v) || ptr_decl (v) || is_func_decl (v)) return nullptr;
   CmmClass * c = class_of_type (v->item_type);
   if (c == nullptr && v->item_type != nullptr && v->item_type->toFunctionDeclarator () != nullptr &&
       v->item_type->toFunctionDeclarator ()->all_values)
      c = class_of_type (v->item_type->toFunctionDeclarator ()->type_from);   // T x (a, b)
   if (c == nullptr) c = class_of_array (v->item_type, lim);
   return low (c);
}

void ClsLower::other_decl (CmmSimpleDecl * d, string role)
{
   Sequence <CmmSimpleDecl *> vs;
   declarators (d, vs);
   for (int k = 0; k < vs.size (); k ++)
   {
      CmmExpr * lim;
      ClsInfo * c = object_class (vs.get (k), lim);
      if (c != nullptr && (c->needc || c->needd)) reject (c, "object declared in " + role);
      decl_inits (vs.get (k), 1);
   }
}

/* inicializace deklaratoru: prevody, vyrazy */
void ClsLower::decl_inits (CmmSimpleDecl * v, int depth)
{
   if (v->init != nullptr && v->init->value != nullptr)
      if (CmmInitSimple * isim = v->init->value->toInitSimple ())
         if (isim->inner_expr != nullptr)
         {
            convert (v->item_type, isim->inner_expr, depth, true);
            visit (isim->inner_expr, "inner_expr", depth + 1);
            return;
         }
   if (v->init != nullptr) visit (v->init, "init", depth + 1);
   visit_declarator (v->declarator, depth);
}

/* meze poli, argumenty T x (a, b) (parametry s typem = vyraz) */
void ClsLower::visit_declarator (CmmDeclarator * dd, int depth)
{
   for (; dd != nullptr; dd = dd->inner_declarator)
   {
      if (CmmArrayDeclarator * ad = dd->toArrayDeclarator ())
         if (ad->lim != nullptr) visit (ad->lim, "lim", depth + 1);
      if (CmmFunctionDeclarator * fd = dd->toFunctionDeclarator ())
         if (fd->all_values && fd->parameters != nullptr)
            for (CmmItem * p = fd->parameters->first; p != nullptr; p = p->next)
               if (CmmSimpleDecl * s = p->toSimpleDecl ())
                  if (s->type_spec != nullptr) visit (s->type_spec, "value", depth + 1);
   }
}

/* inicializace objektu: args - argumenty konstruktoru (text), copy - kopie (= x) */
bool ClsLower::object_init (CmmSimpleDecl * v, ClsInfo * c, int name_tok, string & args, bool & copy, bool & ctor_args)
{
   args = "";
   copy = false;
   ctor_args = false;
   int t = name_tok + 1;
   while (is (t, "[")) t = match (t) + 1;
   if (is (t, "("))
   {
      int rp = match (t);
      args = render_toks (t + 1, rp - 1);
      ctor_args = true;
      return true;
   }
   if (is (t, "="))
   {
      CmmExpr * e = nullptr;
      if (v->init != nullptr && v->init->value != nullptr)
         if (CmmInitSimple * isim = v->init->value->toInitSimple ()) e = isim->inner_expr;
      if (e == nullptr) { reject (c, "aggregate initialization of object"); return false; }
      if (CmmCallExpr * ce = e->toCallExpr ())
         if (ce->left != nullptr && ce->left->item_decl != nullptr && ce->left->item_decl->toClass () == c->cls)
         {
            int ct = first_tok (ce);
            if (ct == t + 1 && is (ct + 1, "("))
            {
               int rp = match (ct + 1);
               args = render_toks (ct + 2, rp - 1);
               ctor_args = true;
               skip_call = ce;
               return true;
            }
         }
      bool ptr;
      ClsInfo * ec = expr_class (e, ptr);
      if (ec != nullptr && ! ptr && derived_from (ec, c)) { copy = true; return true; }
      args = render_toks (t + 1, expr_end (t + 1));   // prevodni konstruktor T x = 5;
      ctor_args = true;
      return true;
   }
   return true;
}

/* deklarace v bloku */
void ClsLower::local_decl (CmmSimpleDecl * d)
{
   Sequence <CmmSimpleDecl *> vs;
   declarators (d, vs);
   bool stat = is_static_decl (d);
   bool any = false;
   for (int k = 0; k < vs.size (); k ++)
   {
      CmmExpr * lim;
      ClsInfo * c = object_class (vs.get (k), lim);
      if (c != nullptr && (c->needc || c->needd || stat)) any = true;
      if (c != nullptr && lim != nullptr && ! simple_lim (lim) && (c->needc || c->needd)) reject (c, "array size");
   }
   if (! any)
   {
      for (int k = 0; k < vs.size (); k ++) decl_inits (vs.get (k), 1);
      return;
   }
   decl_rewrite (d, vs, stat ? 1 : 0);
}

void ClsLower::global_decl (CmmSimpleDecl * d)
{
   Sequence <CmmSimpleDecl *> vs;
   declarators (d, vs);
   bool any = false;
   for (int k = 0; k < vs.size (); k ++)
   {
      CmmExpr * lim;
      ClsInfo * c = object_class (vs.get (k), lim);
      if (c != nullptr && (c->needc || c->needd)) any = true;
   }
   if (! any)
   {
      for (int k = 0; k < vs.size (); k ++) decl_inits (vs.get (k), 1);
      return;
   }
   decl_rewrite (d, vs, 2);
}

/* mode: 0 lokalni, 1 staticka lokalni, 2 globalni */
void ClsLower::decl_rewrite (CmmSimpleDecl * d, Sequence <CmmSimpleDecl *> & vs, int mode)
{
   int start = first_tok (d);
   int semi = start >= 0 ? semi_after (start) : -1;
   Sequence <int> from;
   Sequence <int> name;
   bool bad = start < 0 || ! is (semi, ";");
   for (int k = 0; k < vs.size () && ! bad; k ++)
   {
      CmmSimpleDecl * v = vs.get (k);
      int f = v->declarator != nullptr ? first_tok (v->declarator) : -1;
      CmmBasicDeclarator * bd = basic_decl (v);
      int n = bd != nullptr ? tok (bd->qual_name) : -1;
      if (f < 0 || n < 0) bad = true;
      from.add (f);
      name.add (n);
   }
   if (bad)
   {
      for (int k = 0; k < vs.size (); k ++)
      {
         CmmExpr * lim;
         reject (object_class (vs.get (k), lim), "cannot locate declaration");
      }
      return;
   }
   bool needs_reg = mode == 2;
   for (int k = 0; k < vs.size (); k ++)
   {
      CmmExpr * lim;
      ClsInfo * c = object_class (vs.get (k), lim);
      if (c != nullptr && c->needd) needs_reg = true;
   }
   if (needs_reg && ! has_main_func ())
   {
      for (int k = 0; k < vs.size (); k ++)
      {
         CmmExpr * lim;
         reject (object_class (vs.get (k), lim), "global object without main in the file");
      }
      return;
   }
   /* typ: tokeny pred prvnim deklaratorem bez const (objekt se konstruuje T_ctor) */
   string prefix = "";
   for (int k = start; k < from.get (0); k ++)
      if (! is (k, "const")) prefix = prefix + (prefix != "" ? " " : "") + toks.get (k)->text;
   /* inicializace se navstivi pred vytvorenim textu (vnitrni upravy) */
   Sequence <string> pieces;
   for (int k = 0; k < vs.size (); k ++)
   {
      CmmSimpleDecl * v = vs.get (k);
      int to = k + 1 < vs.size () ? from.get (k + 1) - 2 : semi - 1;   // pred ','
      CmmExpr * lim;
      ClsInfo * c = object_class (v, lim);
      skip_call = nullptr;
      if (c == nullptr)
      {
         decl_inits (v, 1);
         pieces.add (prefix + " " + render_toks (from.get (k), to) + " ;");
         continue;
      }
      string args;
      bool copy;
      bool cargs;
      if (! object_init (v, c, name.get (k), args, copy, cargs)) { pieces.add (""); continue; }
      if (lim != nullptr && cargs) { reject (c, "array with constructor arguments"); pieces.add (""); continue; }
      /* argumenty konstruktoru: vyber podle typu, prevody */
      decl_inits (v, 1);
      skip_call = nullptr;
      string nm = toks.get (name.get (k))->text;
      int dim_end = name.get (k);
      while (is (dim_end + 1, "[")) dim_end = match (dim_end + 1);
      string dtext = prefix + " " + render_toks (from.get (k), dim_end);
      if (copy) dtext = prefix + " " + render_toks (from.get (k), to);
      string code = "";
      if (! copy && c->needc) code = ctor_call (c, nm, lim, args);
      else if (! copy && cargs) { reject (c, "constructor arguments for class without constructor"); pieces.add (""); continue; }
      /* kopie polymorfniho objektu (i odvozeneho - orezani) ma vptr sve tridy */
      if (copy && c->vptr)
      {
         if (mode == 2) { reject (c, "global copy of polymorphic object"); pieces.add (""); continue; }
         code = " " + nm + " . cm_vptr = & " + c->name + "_vtab_inst ;";
      }
      if (mode == 0)
      {
         pieces.add (dtext + " ;" + code);
         if (c->needd)
         {
            string dc = dtor_call (c, nm, lim);
            sc_code.change (sc_code.size () - 1, dc + sc_code.last ());
            sc_cls.change (sc_cls.size () - 1, sc_cls.last () + "|" + c->name + "|");
         }
      }
      else if (mode == 1)
      {
         string once = "cm_once" + IntToStr (++ serial);
         string reg = c->needd ? reg_call (c, nm, lim) : string ("");
         pieces.add (dtext + " ; static int " + once + " = 0 ; if ( " + once + " == 0 ) { " + once + " = 1 ;" + code + reg + " }");
      }
      else
      {
         string reg = c->needd ? reg_call (c, nm, lim) : string ("");
         if (emit) g_init = g_init + code + reg;
         pieces.add (dtext + " ;");
      }
   }
   if (! emit) return;
   string out = "";
   for (int k = 0; k < pieces.size (); k ++) out = out + pieces.get (k) + " ";
   deferred_decl (start, semi, out);
}

bool ClsLower::has_main_func ()
{
   for (CmmItem * item = tree->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * d = item->toSimpleDecl ())
         if (d->item_name == "main" && d->body != nullptr && in_main (d)) return true;
   return false;
}

void ClsLower::deferred_decl (int start, int semi, string out)
{
   dd_start.add (start);
   dd_end.add (semi);
   dd_text.add (out);
}

void ClsLower::method_header (CmmSimpleDecl * f, ClsInfo * c)
{
   if (! emit) return;
   hd_func.add (f);
   hd_cls.add (c);
   hd_start.add (0);
   hd_end.add (0);
}

void ClsLower::static_header (CmmSimpleDecl * f, ClsInfo * c)
{
   if (! emit) return;
   hd_func.add (f);
   hd_cls.add (c);
   hd_start.add (1);
   hd_end.add (0);
}

/* text hlavicky definice f (vcetne '{' a prologu) */
string ClsLower::header_text (CmmSimpleDecl * f, ClsInfo * c, int & start, int & lbrace)
{
   int ix = def_index (f);
   CmmSimpleDecl * m = ix >= 0 ? m_decl.get (ix) : f;
   int name, lp, rp;
   start = -1;
   lbrace = tok (f->body);
   if (! decl_parts (f, start, name, lp, rp) || lbrace < 0) return "";
   string args;
   string params = params_text (lp, rp, false, false, args);   // implicitni hodnoty jen v prototypu
   string fn = method_name (m, c);
   if (is_static_decl (m))
      return result_text (start, name) + " " + fn + " ( " + params + " ) {";
   ClsInfo * s = self_of (m, c);
   string self = s != c ? s->name + " * cm_this0" : c->name + " * cm_this";
   string head = "";
   if (is_ctor_decl (m)) head = c->name + " * " + fn;
   else if (is_dtor_decl (m)) head = "void " + fn;
   else head = result_text (start, name) + " " + fn;
   string text = head + " ( " + self + (params != "" ? " , " + params : string ("")) + " ) {";
   if (s != c) text = text + " " + c->name + " * cm_this = ( " + c->name + " * ) cm_this0 ;";
   if (is_ctor_decl (m)) text = text + ctor_prologue (f, c);
   if (is_dtor_decl (m) && c->vptr) text = text + " cm_this -> cm_vptr = & " + c->name + "_vtab_inst ;";
   return text;
}

/* argumenty polozky v seznamu inicializace (tokeny uvnitr zavorek) */
bool ClsLower::init_args (CmmMemberInitializer * mi, string & args)
{
   args = "";
   int t = tok (mi->simp_name);
   if (t < 0 || ! is (t + 1, "(")) return false;
   int rp = match (t + 1);
   args = render_toks (t + 2, rp - 1);
   return true;
}

CmmMemberInitializer * ClsLower::init_for (CmmSimpleDecl * f, CmmDecl * target)
{
   if (CmmConstructorDecl * cd = f->toConstructorDecl ())
      if (cd->ctor_init != nullptr)
         for (CmmMemberInitializer * mi = cd->ctor_init->first; mi != nullptr; mi = mi->next)
            if (mi->simp_name != nullptr)
            {
               if (mi->simp_name->item_decl == target) return mi;
               /* int a, b; - dalsi deklarator je ve tride i samostatne (continue_item) */
               if (target->toClass () == nullptr && mi->simp_name->item_decl != nullptr &&
                   mi->simp_name->item_decl->toClass () == nullptr && mi->simp_name->id == target->item_name)
                  return mi;
            }
   return nullptr;
}

/* baze, vptr, polozky (f == nullptr: implicitni konstruktor) */
string ClsLower::ctor_prologue (CmmSimpleDecl * f, ClsInfo * c)
{
   string code = "";
   /* kazda polozka seznamu inicializace patri bazi nebo polozce (ne T () : T (1) ...) */
   if (f != nullptr)
      if (CmmConstructorDecl * cd = f->toConstructorDecl ())
         if (cd->ctor_init != nullptr)
            for (CmmMemberInitializer * mi = cd->ctor_init->first; mi != nullptr; mi = mi->next)
            {
               bool found = c->base != nullptr && init_for (f, c->base->cls) == mi;
               for (int k = 0; k < c->vars.size () && ! found; k ++)
                  if (init_for (f, c->vars.get (k)) == mi) found = true;
               if (! found) reject (c, "constructor initializer of unknown member");
            }
   if (c->base != nullptr)
   {
      CmmMemberInitializer * mi = f != nullptr ? init_for (f, c->base->cls) : nullptr;
      string args = "";
      if (mi != nullptr && ! init_args (mi, args)) reject (c, "base initializer");
      if (c->base->needc)
         code = code + " " + c->base->name + "_cm_ctor ( ( " + c->base->name + " * ) cm_this" + (args != "" ? " , " + args : string ("")) + " ) ;";
      else if (args != "") reject (c, "base initializer for class without constructor");
   }
   if (c->vptr) code = code + " cm_this -> cm_vptr = & " + c->name + "_vtab_inst ;";
   {
      for (int m = 0; m < c->vars.size (); m ++)
      {
         CmmSimpleDecl * v = c->vars.get (m);
         CmmMemberInitializer * mi = f != nullptr ? init_for (f, v) : nullptr;
         string args = "";
         bool has = mi != nullptr;
         if (has && ! init_args (mi, args)) { reject (c, "field initializer"); continue; }
         CmmExpr * lim;
         CmmClass * fc = field_class (v, lim);
         ClsInfo * t = low (fc);
         string place = "cm_this -> " + v->item_name;
         /* a (x) - kopie objektu (i odvozeneho) */
         ClsInfo * src = nullptr;
         if (t != nullptr && has && mi->params != nullptr && mi->params->first != nullptr &&
             mi->params->first->next == nullptr && mi->params->first->toExpr () != nullptr)
         {
            bool ptr;
            ClsInfo * ec = expr_class (mi->params->first->toExpr (), ptr);
            if (ec != nullptr && ! ptr && derived_from (ec, t)) src = ec;
         }
         if (src != nullptr && lim == nullptr)
         {
            string val = src == t ? args : "* ( " + t->name + " * ) & ( " + args + " )";
            code = code + " " + place + " = " + val + " ;";
            if (t->vptr) code = code + " " + place + " . cm_vptr = & " + t->name + "_vtab_inst ;";
         }
         else if (t != nullptr && t->needc)
         {
            if (lim != nullptr && has) { reject (c, "array field initializer"); continue; }
            code = code + ctor_call (t, place, lim, args);
         }
         else if (has)
         {
            if (lim != nullptr || (fc != nullptr && t == nullptr)) { reject (c, "field initializer"); continue; }
            if (args == "") continue;
            code = code + " " + place + " = " + args + " ;";
         }
         else if (v->init != nullptr)   // int x = 5; ve tride
         {
            int nt = basic_decl (v) != nullptr ? tok (basic_decl (v)->qual_name) : -1;
            if (nt < 0 || ! is (nt + 1, "=")) { reject (c, "field initializer"); continue; }
            code = code + " " + place + " = " + render_toks (nt + 2, expr_end (nt + 2)) + " ;";
         }
      }
   }
   return code;
}

/* konec destruktoru: polozky pozpatku, baze */
string ClsLower::dtor_tail (ClsInfo * c)
{
   string code = "";
   {
      for (int m = c->vars.size () - 1; m >= 0; m --)
      {
         CmmSimpleDecl * v = c->vars.get (m);
         CmmExpr * lim;
         ClsInfo * t = low (field_class (v, lim));
         if (t != nullptr && t->needd) code = code + dtor_call (t, "cm_this -> " + v->item_name, lim);
      }
   }
   if (c->base != nullptr && c->base->needd) code = code + " " + c->base->name + "_cm_dtor ( ( " + c->base->name + " * ) cm_this ) ;";
   return code;
}

CmmSimpleDecl * ClsLower::slot_decl (ClsInfo * c, int i)
{
   if (i < 0 || i >= c->cls->virtual_methods.size ()) return nullptr;
   return c->cls->virtual_methods.get (i);
}

string ClsLower::fields_text (ClsInfo * c, ClsInfo * top)
{
   string result = "";
   if (c->base != nullptr) result = fields_text (c->base, top);
   if (c->vptr && (c->base == nullptr || ! c->base->vptr)) result = result + " " + top->name + "_vtab * cm_vptr ;";
   for (int k = 0; k < c->fields.size (); k ++)
   {
      CmmSimpleDecl * f = c->fields.get (k);
      int a = first_tok (f);
      if (a < 0) { reject (c, "cannot locate field"); continue; }
      int b = semi_after (a);
      string t = "";
      for (int m = a; m <= b; m ++)
      {
         if (is (m, "="))   // int x = 5; - inicializace v konstruktoru
         {
            m = expr_end (m + 1);
            continue;
         }
         if (! is (m, "mutable")) t = t + " " + toks.get (m)->text;
      }
      result = result + t;
   }
   return result;
}

/* slot virtualni metody: typ ukazatele na funkci (name - jmeno promenne) */
string ClsLower::slot_type (ClsInfo * c, int i, string name, string & args, string & result)
{
   ClsInfo * intro = info_of (intro_class (c->cls, i));
   if (intro == nullptr) intro = c;
   CmmSimpleDecl * d = slot_decl (intro, i);
   args = "";
   result = "void";
   if (d == nullptr) return "";
   if (is_dtor_decl (d)) return "void ( * " + name + " ) ( " + intro->name + " * cm_this )";
   int start, nm, lp, rp;
   if (! decl_parts (d, start, nm, lp, rp)) { reject (c, "cannot locate virtual method"); return ""; }
   string params = params_text (lp, rp, false, true, args);
   result = result_text (start, nm);
   return result + " ( * " + name + " ) ( " + intro->name + " * cm_this" + (params != "" ? " , " + params : string ("")) + " )";
}

string ClsLower::slot_fp (ClsInfo * c, int i)   // typ slotu: Intro_jmeno_fp
{
   ClsInfo * intro = info_of (intro_class (c->cls, i));
   if (intro == nullptr) intro = c;
   return intro->name + "_" + slot_name (c, i) + "_fp";
}

string ClsLower::slot_name (ClsInfo * c, int i)
{
   ClsInfo * intro = info_of (intro_class (c->cls, i));
   CmmSimpleDecl * d = slot_decl (intro != nullptr ? intro : c, i);
   if (d == nullptr) return "cm_slot" + IntToStr (i);
   if (is_dtor_decl (d)) return "cm_delete";
   return d->item_name;
}

/* prototyp metody (implicitni hodnoty parametru ze tridy) */
string ClsLower::prototype (CmmSimpleDecl * m, ClsInfo * c)
{
   int start, name, lp, rp;
   if (! decl_parts (m, start, name, lp, rp)) { reject (c, "cannot locate method"); return ""; }
   string args;
   string params = params_text (lp, rp, true, false, args);
   string fn = method_name (m, c);
   if (is_static_decl (m)) return " " + result_text (start, name) + " " + fn + " ( " + params + " ) ;";
   ClsInfo * s = self_of (m, c);
   string self = s->name + " * cm_this";
   string head = "";
   if (is_ctor_decl (m)) head = c->name + " * " + fn;
   else if (is_dtor_decl (m)) head = "void " + fn;
   else head = result_text (start, name) + " " + fn;
   return " " + head + " ( " + self + (params != "" ? " , " + params : string ("")) + " ) ;";
}

string ClsLower::class_text (ClsInfo * c)
{
   string out = "";
   if (c->vptr) out = out + "struct " + c->name + "_vtab ; ";
   out = out + "struct " + c->name + " {";
   string flds = fields_text (c, c);
   if (flds == "" && ! c->vptr) flds = " char cm_empty ;";
   out = out + flds + " } ;\n";
   /* tabulka virtualnich metod */
   if (c->vptr)
   {
      /* typy slotu (typedef - parser nezna ukazatel na funkci vracejici tridu v polozce) */
      for (int i = 0; i < c->cls->virtual_count; i ++)
         if (info_of (intro_class (c->cls, i)) == c)
         {
            string args, result;
            out = out + "typedef " + slot_type (c, i, slot_fp (c, i), args, result) + " ;\n";
         }
      out = out + "struct " + c->name + "_vtab { void * cm_parent ;";   // tabulka baze (dynamic_cast)
      for (int i = 0; i < c->cls->virtual_count; i ++)
         out = out + " " + slot_fp (c, i) + " " + slot_name (c, i) + " ;";
      out = out + " } ;\n";
   }
   /* staticke polozky */
   for (int k = 0; k < c->statics.size (); k ++)
   {
      CmmSimpleDecl * sd = c->statics.get (k);
      CmmSimpleDecl * def = c->static_defs.get (k);
      int a = first_tok (sd);
      CmmBasicDeclarator * bd = basic_decl (sd);
      int nt = bd != nullptr ? tok (bd->qual_name) : -1;
      int e = a >= 0 ? semi_after (a) : -1;
      if (a < 0 || nt < 0 || ! is (e, ";")) { reject (c, "cannot locate static field"); continue; }
      string type = "";
      for (int m = a; m < nt; m ++)
         if (! is (m, "static") && ! is (m, "inline") && ! is (m, "mutable")) type = type + " " + toks.get (m)->text;
      string rest = render_toks (nt + 1, e - 1);
      if (def != nullptr)
      {
         CmmBasicDeclarator * db = basic_decl (def);
         int dn = db != nullptr && db->qual_name->toCompoundName () != nullptr ? tok (db->qual_name->toCompoundName ()->right) : -1;
         int de = first_tok (def) >= 0 ? semi_after (first_tok (def)) : -1;
         if (dn < 0 || ! is (de, ";")) { reject (c, "cannot locate static field definition"); continue; }
         rest = render_toks (dn + 1, de - 1);
      }
      out = out + type + " " + c->name + "_" + sd->item_name + " " + rest + " ;\n";
   }
   /* prototypy */
   bool user_ctor = false;
   bool user_dtor = false;
   for (int k = 0; k < c->methods.size (); k ++)
   {
      CmmSimpleDecl * m = c->methods.get (k);
      if (is_pure (m) && def_of (m) == nullptr) continue;
      if (is_ctor_decl (m)) user_ctor = true;
      if (is_dtor_decl (m)) user_dtor = true;
      out = out + prototype (m, c);
   }
   if (c->needc && ! user_ctor) out = out + " " + c->name + " * " + c->name + "_cm_ctor ( " + c->name + " * cm_this ) ;";
   if (c->needd && ! user_dtor) out = out + " void " + c->name + "_cm_dtor ( " + c->name + " * cm_this ) ;";
   if (c->needd || c->dtor_slot >= 0) out = out + " void " + c->name + "_cm_free ( " + c->name + " * p ) ;";
   ClsInfo * droot = c->dtor_slot >= 0 ? info_of (intro_class (c->cls, c->dtor_slot)) : nullptr;
   if (droot != nullptr) out = out + " void " + c->name + "_cm_delete ( " + droot->name + " * p ) ;";
   out = out + "\n";
   /* docasne objekty T (a) */
   if (c->need_make)
   {
      if (! user_ctor)
         out = out + c->name + " " + c->name + "_cm_make ( ) { " + c->name + " cm_t ; " + c->name + "_cm_ctor ( & cm_t ) ; return cm_t ; }\n";
      for (int k = 0; k < c->methods.size (); k ++)
      {
         CmmSimpleDecl * m = c->methods.get (k);
         if (! is_ctor_decl (m)) continue;
         int start, name, lp, rp;
         if (! decl_parts (m, start, name, lp, rp)) { reject (c, "cannot locate constructor"); continue; }
         string args;
         string params = params_text (lp, rp, true, true, args);
         out = out + c->name + " " + c->name + "_cm_make ( " + params + " ) { " + c->name + " cm_t ; " + c->name +
               "_cm_ctor ( & cm_t" + (args != "" ? " , " + args : string ("")) + " ) ; return cm_t ; }\n";
      }
   }
   /* volani virtualnich metod zavedenych touto tridou */
   if (c->vptr)
      for (int i = 0; i < c->cls->virtual_count; i ++)
      {
         if (info_of (intro_class (c->cls, i)) != c) continue;
         CmmSimpleDecl * d = slot_decl (c, i);
         if (d == nullptr || is_dtor_decl (d)) continue;
         string args, result;
         slot_type (c, i, "cm_f", args, result);
         string ft = slot_fp (c, i) + " cm_f";
         int start, nm, lp, rp;
         decl_parts (d, start, nm, lp, rp);
         string pargs;
         string params = params_text (lp, rp, true, true, pargs);
         out = out + result + " " + c->name + "_" + d->item_name + "_virt ( " + c->name + " * cm_this" +
               (params != "" ? " , " + params : string ("")) + " ) { " + ft + " = cm_this -> cm_vptr -> " +
               d->item_name + " ; " + (result == "void" ? "" : "return ") + "cm_f ( cm_this" +
               (args != "" ? " , " + args : string ("")) + " ) ; }\n";
      }
   /* instance tabulky */
   if (c->vptr)
   {
      out = out + c->name + "_vtab " + c->name + "_vtab_inst = { " +
            (c->base != nullptr && c->base->vptr ? "& " + c->base->name + "_vtab_inst" : string ("0"));
      for (int i = 0; i < c->cls->virtual_count; i ++)
      {
         CmmSimpleDecl * d = slot_decl (c, i);
         string v = "0";
         if (d != nullptr)
         {
            if (is_dtor_decl (d)) v = c->name + "_cm_delete";
            else
            {
               ClsInfo * k = info_of (member_class (d));
               CmmSimpleDecl * impl = d;
               if (k != nullptr && ! (is_pure (impl) && def_of (impl) == nullptr)) v = k->name + "_" + d->item_name;
            }
         }
         out = out + " , " + v;
      }
      out = out + " } ;\n";
   }
   /* dynamic_cast */
   if (c->vptr && c->need_dyn)
   {
      ClsInfo * root = info_of (vptr_root (c->cls));
      string r = root != nullptr ? root->name : c->name;
      out = out + c->name + " * " + c->name + "_cm_dyncast ( " + r + " * p ) { if ( p == 0 ) return 0 ; void * v = ( void * ) p -> cm_vptr ;" +
            " while ( v != 0 ) { if ( v == ( void * ) & " + c->name + "_vtab_inst ) return ( " + c->name + " * ) p ; v = ( ( " + r +
            "_vtab * ) v ) -> cm_parent ; } return 0 ; }\n";
      if (c->need_dyn_ref)
         out = out + c->name + " * " + c->name + "_cm_dyncast_ref ( " + r + " * p ) { " + c->name + " * q = " + c->name +
               "_cm_dyncast ( p ) ; if ( q == 0 ) cm_bad_cast ( ) ; return q ; }\n";
   }
   /* telo ve tride */
   for (int k = 0; k < c->methods.size (); k ++)
   {
      CmmSimpleDecl * m = c->methods.get (k);
      if (m->body == nullptr) continue;
      int a = first_tok (m);
      int b = tok (m->body);
      if (a < 0 || b < 0) { reject (c, "cannot locate method body"); continue; }
      out = out + render_toks (a, match (b)) + "\n";
   }
   /* implicitni konstruktor a destruktor, delete */
   if (c->needc && ! user_ctor) out = out + c->name + " * " + c->name + "_cm_ctor ( " + c->name + " * cm_this ) {" +
                                  ctor_prologue (nullptr, c) + " return cm_this ; }\n";
   if (c->needd && ! user_dtor) out = out + "void " + c->name + "_cm_dtor ( " + c->name + " * cm_this ) {" +
                                  (c->vptr ? " cm_this -> cm_vptr = & " + c->name + "_vtab_inst ;" : string ("")) +
                                  dtor_tail (c) + " }\n";
   if (droot != nullptr)
   {
      out = out + "void " + c->name + "_cm_delete ( " + droot->name + " * p ) {" +
            (c->needd ? " " + c->name + "_cm_dtor ( ( " + c->name + " * ) p ) ;" : string ("")) +
            " delete ( " + c->name + " * ) p ; }\n";
      out = out + "void " + c->name + "_cm_free ( " + c->name + " * p ) { if ( p != 0 ) { " +
            droot->name + "_cm_delete_fp cm_f = p -> cm_vptr -> cm_delete ; cm_f ( ( " + droot->name + " * ) p ) ; } }\n";
   }
   else if (c->needd)
      out = out + "void " + c->name + "_cm_free ( " + c->name + " * p ) { if ( p != 0 ) { " + c->name +
            "_cm_dtor ( p ) ; delete p ; } }\n";
   return out;
}

string ClsLower::finish ()
{
   /* deklarace s konstruktory */
   for (int k = 0; k < dd_start.size (); k ++)
      edit (toks.get (dd_start.get (k))->pos, toks.get (dd_end.get (k))->end, dd_text.get (k), 0);
   /* hlavicky definic metod */
   Sequence <int> hs;
   Sequence <int> he;
   Sequence <string> ht;
   for (int k = 0; k < hd_func.size (); k ++)
   {
      CmmSimpleDecl * f = hd_func.get (k);
      ClsInfo * c = hd_cls.get (k);
      int start, lbrace;
      string h = header_text (f, c, start, lbrace);
      if (h == "" || start < 0) { reject (c, "cannot locate method header"); continue; }
      hs.add (start);
      he.add (lbrace);
      ht.add (h);
   }
   for (int k = 0; k < hs.size (); k ++)
      edit (toks.get (hs.get (k))->pos, toks.get (he.get (k))->end, ht.get (k), 0);
   /* tridy */
   Sequence <int> cs;
   Sequence <int> ce;
   Sequence <string> ct;
   int first_cls = -1;
   for (int k = 0; k < infos.size (); k ++)
   {
      ClsInfo * c = infos.get (k);
      if (! c->ok) continue;
      if (c->methods.size () == 0 && c->base == nullptr && ! c->vptr && c->statics.size () == 0 && ! c->needc && ! c->need_make)
      {
         bool derived = false;
         for (int m = 0; m < infos.size (); m ++) if (infos.get (m)->base == c) derived = true;
         if (! derived) continue;   // obycejna struktura - text beze zmeny
      }
      string t = class_text (c);
      /* puvodni pocet radku (cisla radku dalsich deklaraci) */
      int lines = 0;
      for (int p = toks.get (c->first)->pos; p < toks.get (c->last)->end; p ++)
         if (text [p] == '\n') lines ++;
      int have = 0;
      for (int p = 0; p < (int) t.length (); p ++)
         if (t [p] == '\n') have ++;
      while (have > lines && t.length () > 0 && t [t.length () - 1] == '\n') { t = t.substr (0, t.length () - 1) + " "; have --; }
      while (have < lines) { t = t + "\n"; have ++; }
      cs.add (c->first);
      ce.add (c->last);
      ct.add (t);
      if (first_cls < 0 || c->first < first_cls) first_cls = c->first;
   }
   for (int k = 0; k < cs.size (); k ++)
      edit (toks.get (cs.get (k))->pos, toks.get (ce.get (k))->end, ct.get (k), 0);
   /* registr destruktoru a konstrukce globalnich objektu */
   for (int k = 0; k < infos.size (); k ++)
      if (infos.get (k)->ok && (first_cls < 0 || infos.get (k)->first < first_cls)) first_cls = infos.get (k)->first;
   if (first_cls >= 0 && has_main)
   {
      int at = item_start_tok (first_cls);
      for (CmmItem * item = tree->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * d = item->toSimpleDecl ())
            if (d->item_name == "main" && d->body != nullptr && in_main (d) && first_tok (d) >= 0 && first_tok (d) < first_cls)
               at = item_start_tok (first_tok (d));
      edit (toks.get (at)->pos, toks.get (at)->pos,
            "void cm_globals_init ( ) ; void cm_dtor_reg ( int k , void * p ) ; void cm_dtor_run ( ) ; ", -100);
      string tail = "\n";
      tail = tail + "void * cm_dtor_p [ " + reg_size + " + 1 ] ; int cm_dtor_k [ " + reg_size + " + 1 ] ; int cm_dtor_n = 0 ;\n";
      tail = tail + "void cm_dtor_reg ( int k , void * p ) { cm_dtor_p [ cm_dtor_n ] = p ; cm_dtor_k [ cm_dtor_n ] = k ; cm_dtor_n ++ ; }\n";
      tail = tail + "void cm_dtor_run ( ) { while ( cm_dtor_n > 0 ) { cm_dtor_n -- ; void * p = cm_dtor_p [ cm_dtor_n ] ; int k = cm_dtor_k [ cm_dtor_n ] ;";
      for (int k = 0; k < infos.size (); k ++)
      {
         ClsInfo * c = infos.get (k);
         if (c->ok && c->kind > 0)
            tail = tail + " if ( k == " + IntToStr (c->kind) + " ) " + c->name + "_cm_dtor ( ( " + c->name + " * ) p ) ;";
      }
      tail = tail + " } }\n";
      tail = tail + "void cm_globals_init ( ) {" + g_init + " }\n";
      edit ((int) text.length (), (int) text.length (), tail, 0);
   }
   return render (0, (int) text.length ());
}

/* zacatek deklarace na nejvyssi urovni, ve ktere je token i (pred trida) */
int ClsLower::item_start_tok (int i)
{
   int depth = 0;
   int start = 0;
   for (int k = 0; k < i; k ++)
   {
      TplTok * t = toks.get (k);
      if (t->kind == 4) { if (depth == 0) start = k + 1; continue; }
      if (t->kind != 3) continue;
      if (t->text == "{") depth ++;
      else if (t->text == "}") { depth --; if (depth == 0) start = k + 1; }
      else if (t->text == ";" && depth == 0) start = k + 1;
   }
   return start <= i ? start : i;
}

int ClsLower::ok_count ()
{
   int n = 0;
   for (int k = 0; k < infos.size (); k ++) if (infos.get (k)->ok) n ++;
   return n;
}

void ClsLower::reset ()
{
   e_pos.clear ();
   e_end.clear ();
   e_rank.clear ();
   e_text.clear ();
   e_order.clear ();
   e_dirty = true;
   dd_start.clear ();
   dd_end.clear ();
   dd_text.clear ();
   hd_start.clear ();
   hd_end.clear ();
   hd_func.clear ();
   hd_cls.clear ();
   sc_kind.clear ();
   sc_code.clear ();
   sc_cls.clear ();
   g_init = "";
   reg_size = "0";
   serial = 0;
   has_main = false;
   cur_cls = nullptr;
   cur_func = nullptr;
   cur_mdecl = nullptr;
   cur_body = nullptr;
   cur_main = false;
   lambda_depth = 0;
   callee = nullptr;
   skip_call = nullptr;
}

void ClsLower::report ()
{
   if (getenv ("CMM_PLAIN_CLASSES_REPORT") == nullptr) return;
   for (int k = 0; k < infos.size (); k ++)
   {
      ClsInfo * c = infos.get (k);
      string s = c->ok ? string ("plain") : "class (" + c->why + ")";
      err_putln ("plain-classes: " + c->name + ": " + s);
   }
}


/* true => text obsahuje class / struct */
bool cls_check (string text)
{
   return text.find ("class") != string::npos || text.find ("struct") != string::npos;
}

string cls_lower (string text, TplParser * parser, string & err, int & err_line, int & err_col)
{
   err = "";
   err_line = 0;
   err_col = 0;
   ClsLower x;
   x.text = text;
   tpl_lex (text, x.toks, true);
   for (int k = 0; k < x.toks.size (); k ++)
      x.tok_at.store (IntToStr (x.toks.get (k)->line) + ":" + IntToStr (x.toks.get (k)->col), k);
   x.tree = parser->tree (text, x.main_file);
   if (x.tree == nullptr) return text;
   x.collect ();
   x.compute_needs ();
   x.scan_template_args ();
   /* zjisteni: opakuje se, dokud se odmitaji dalsi tridy */
   for (int round = 0; round < 50; round ++)
   {
      x.propagate ();
      int before_cnt = x.ok_count ();
      x.reset ();
      x.emit = false;
      x.run ();
      x.propagate ();
      if (x.ok_count () == before_cnt) break;
   }
   if (x.ok_count () == 0) { x.report (); return text; }
   /* upravy; tvorba textu trid muze jeste neco odmitnout (pak znovu) */
   for (int round = 0; round < 50; round ++)
   {
      int before_cnt = x.ok_count ();
      x.reset ();
      x.emit = true;
      x.run ();
      string out = x.finish ();
      x.propagate ();
      if (x.ok_count () == before_cnt)
      {
         x.report ();
         return out;
      }
      if (x.ok_count () == 0) { x.report (); return text; }
      for (int again = 0; again < 50; again ++)
      {
         int cnt = x.ok_count ();
         x.reset ();
         x.emit = false;
         x.run ();
         x.propagate ();
         if (x.ok_count () == cnt) break;
      }
   }
   err = "plain classes: no stable result";
   return text;
}

CLOSE_NAMESPACE

/* kate: indent-width 1; show-tabs true; replace-tabs true; remove-trailing-spaces all */
