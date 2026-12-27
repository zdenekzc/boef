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

/* The class of a type (docs/sem-types-plan.md step 5): asked of the SemType of the type - until
   2026-12-26 three walks of the nodes (const QString was no class for them). */
static SemType * kind_sem (CmmType * type);

static SemType * sem_no_cv (SemType * t)
{
   return t != nullptr && t->unqual != nullptr ? t->unqual : t;
}

static CmmClass * sem_to_class (SemType * t)
{
   t = sem_no_cv (t);
   if (t == nullptr || t->kind != SEM_CLASS || t->decl == nullptr) return nullptr;
   return complete_class (t->decl->toClass ());
}

/* the class of an object (through a reference, const and a name of a typedef): asked of the
   SemType of the type (docs/sem-types-plan.md step 5) */
CmmClass * class_of_type (CmmType * type)
{
   return sem_to_class (kind_sem (type));
}

/* the class a pointer points to (a reference to a class is taken as a pointer) */
CmmClass * class_of_ptr (CmmType * type)
{
   CmmClass * n = nullptr;
   SemType * t = sem_no_cv (sem_of (type));
   if (t != nullptr && t->kind == SEM_REFERENCE)
   {
      t = sem_no_cv (t->of);
      n = sem_to_class (t);
   }
   if (n == nullptr && t != nullptr && t->kind == SEM_POINTER) n = sem_to_class (t->of);
   return n;
}

/* an array of objects: T a [n] */
CmmClass * class_of_array (CmmType * type, CmmExpr * & lim)
{
   CmmClass * n = nullptr;
   SemType * t = kind_sem (type);
   if (t != nullptr && t->kind == SEM_ARRAY)
   {
      CmmType * node = strip_type (type);
      if (CmmArrayDeclarator * arr = node != nullptr ? node->toArrayDeclarator () : nullptr)
      {
         lim = arr->lim;
         n = sem_to_class (t->of);
      }
   }
   return n;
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
      // (a class of a library header without a declared constructor whose implicit one has
      //  something to do - a table of virtual methods to set, a member to construct:
      //  cpp_needs_default_ctor; a global object of such a class was not constructed)
      bool r = list.size () > 0 || has_vptr (cls) || (cmm_lib_main != "" && cpp_root_class_common (cls) != nullptr) ||
               (cmm_lib_main != "" && is_lib_class (cls) && cpp_needs_default_ctor (cls)) || needs_ctor (base_class (cls)) || member_needs (cls, true);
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

/* A managed object (docs/options-and-classes-plan.md B4): an object of a class of the source
   with a copy constructor (its own, or of a base or a member) or with a destructor - its copy
   and its end are code made for the class by every generator. One rule for all of them (it
   was desc_class of pasm and LLVM and class_has_desc of C, named after the description
   cm_Type of the run-time library that is gone). */
bool class_is_managed (CmmClass * cls)
{
   return cls != nullptr && cls->members != nullptr && ! is_cpp_class (cls) &&
          (class_needs_copy (cls) || needs_dtor (cls));   // (a destructor: the elements of a container and the copies are destroyed)
}

/* a variable, a parameter, a member by value */
bool decl_is_managed (CmmSimpleDecl * decl)
{
   if (decl == nullptr || is_ref_decl (decl) || decl_has_pointer (decl)) return false;
   return class_is_managed (class_of_type (decl->item_type));
}

/* a value of the type */
bool value_is_managed (CmmType * type)
{
   if (type != nullptr && type->toReferenceDeclarator () != nullptr) return false;
   return class_is_managed (class_of_type (type));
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

/* The assignment a = b of objects of a class of the source is that of C++ (decided
   2026-12-26, docs/options-and-classes-plan.md B4): a class with its own operator = (const T &)
   is assigned by it; another class base by base and member by member - a part whose class
   needs it (class_needs_assign) by the assignment of that class, the other parts as bytes.
   No constructor and no destructor runs for the target; a temporary object on the right
   side is destroyed as any other temporary. */
CmmSimpleDecl * user_copy_assign (CmmClass * cls)
{
   if (cls == nullptr || cls->members == nullptr || is_cpp_class (cls)) return nullptr;
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * m = item->toSimpleDecl ())
         if (m->is_function && m->item_name == "operator_assign")
         {
            int req;
            if (param_count (m, req) != 1 || params_of (m) == nullptr || params_of (m)->first == nullptr) continue;
            CmmSimpleDecl * p = params_of (m)->first->toSimpleDecl ();
            if (p == nullptr || p->item_type == nullptr) continue;
            CmmType * t = p->item_type;
            if (CmmReferenceDeclarator * r = t->toReferenceDeclarator ()) t = r->type_from;
            if (t != nullptr && ! is_pointer_type (t) && complete_class (class_of_type (t)) == complete_class (cls)) return m;
         }
   return nullptr;
}

static bool class_needs_assign_depth (CmmClass * cls, int depth)
{
   if (cls == nullptr || cls->members == nullptr || is_cpp_class (cls) || depth > 40) return false;
   if (user_copy_assign (cls) != nullptr) return true;
   if (class_needs_assign_depth (base_class (cls), depth + 1)) return true;
   Sequence <CmmSimpleDecl *> fields;
   assign_fields (cls, fields);
   return fields.size () > 0;
}

bool class_needs_assign (CmmClass * cls)
{
   return class_needs_assign_depth (cls, 0);
}

/* the members of the class itself (not of its bases) that are assigned by the assignment of
   their class: an object, or an array of objects of a known size */
void assign_fields (CmmClass * cls, Sequence <CmmSimpleDecl *> & fields)
{
   if (cls == nullptr || cls->members == nullptr) return;
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * f = item->toSimpleDecl ())
         if (is_field (f) && ! is_ref_decl (f) && f->item_type != nullptr && ! is_pointer_type (f->item_type))
         {
            CmmExpr * lim = nullptr;
            CmmClass * fc = nullptr;
            if (is_array_type (f->item_type)) fc = class_of_array (f->item_type, lim);
            else if (! decl_has_pointer (f)) fc = class_of_type (f->item_type);
            if (fc != nullptr && fc != cls && class_needs_assign_depth (fc, 1)) fields.add (f);
         }
}

/* The copy of an object of the class cls that has no copy constructor of its own, in the order
   of C++: whole - its nearest base with its own copy constructor, copied as a whole by that
   constructor (nullptr: none); chain - the classes from the one after it down to cls, whose
   members are copied one by one. */
void copy_chain (CmmClass * cls, Sequence <CmmClass *> & chain, CmmClass * & whole)
{
   whole = nullptr;
   Sequence <CmmClass *> up;
   for (CmmClass * c = cls; c != nullptr; c = base_class (c))
   {
      if (c != cls && c->members != nullptr && ! is_cpp_class (c) && user_copy_ctor (c) != nullptr) { whole = c; break; }
      up.add (c);
   }
   for (int i = up.size () - 1; i >= 0; i--) chain.add (up.get (i));
}

/* The parts of an object of the class cls, in the order of their copy. A base with its own
   copy constructor is one part, the base as a whole (as C++; its members and those of its
   bases are its own matter), before the members. sizes: for sizeof in the size of an array. */
void class_parts (CmmClass * cls, Sequence <ObjPart *> & parts, ConstSizes * sizes)
{
   Sequence <CmmClass *> chain;
   CmmClass * whole = nullptr;
   copy_chain (cls, chain, whole);
   if (whole != nullptr)
   {
      ObjPart * p = new ObjPart;
      p->cls = whole;
      p->owner = whole;
      p->field = nullptr;
      p->index = -1;
      p->outer = nullptr;
      parts.add (p);
   }
   for (int ci = 0; ci < chain.size (); ci ++)
   {
      CmmClass * c = chain.get (ci);
      if (c->members == nullptr) continue;
      for (CmmItem * item = c->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * f = item->toSimpleDecl ())
            if (is_field (f))
            {
               CmmClass * pc = nullptr;
               long long n = -1;   // (-1: the member itself)
               if (decl_is_managed (f))
                  pc = class_of_type (f->item_type);
               else
               {
                  // an array of objects: every element is a part
                  CmmExpr * lim = nullptr;
                  CmmClass * ec = class_of_array (f->item_type, lim);
                  long long cnt = 0;
                  if (class_is_managed (ec) && lim != nullptr && const_int_value (lim, cnt, sizes))
                  {
                     pc = ec;
                     n = cnt;
                  }
               }
               if (pc == nullptr) continue;
               for (long long i = (n < 0 ? -1 : 0); i < n || i == -1; i++)
               {
                  ObjPart * p = new ObjPart;
                  p->cls = pc;
                  p->owner = c;
                  p->field = f;
                  p->index = i;
                  p->outer = nullptr;
                  parts.add (p);
                  if (i == -1) break;
               }
            }
   }
}

/* The destructors that end an object (old: its old value at an assignment), in the order of
   the parts - they are called from the last one. A class with a destructor: that one;
   otherwise those of its parts. at: the part the object of cls is (nullptr: the object asked
   for - a part without a member is made for it). */
static void class_dtor_parts_at (CmmClass * cls, ObjPart * at, bool old, Sequence <ObjPart *> & parts, ConstSizes * sizes, int depth)
{
   if (cls == nullptr || ! class_is_managed (cls) || depth > 40) return;
   bool own_copy = user_copy_ctor (cls) != nullptr;
   if (own_copy || ! old)
      if (has_dtor_function (cls))
      {
         if (at == nullptr)
         {
            at = new ObjPart;
            at->cls = cls;
            at->owner = cls;
            at->field = nullptr;
            at->index = -1;
            at->outer = nullptr;
         }
         parts.add (at);
         return;
      }
   if (own_copy) return;
   Sequence <ObjPart *> inner;
   class_parts (cls, inner, sizes);
   for (int i = 0; i < inner.size (); i++)
   {
      ObjPart * p = inner.get (i);
      p->outer = at;
      class_dtor_parts_at (p->cls, p, old, parts, sizes, depth + 1);
   }
}

void class_dtor_parts (CmmClass * cls, bool old, Sequence <ObjPart *> & parts, ConstSizes * sizes)
{
   class_dtor_parts_at (cls, nullptr, old, parts, sizes, 0);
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

/* kod typu pro jmeno funkce a porovnani (i int, Pc char *, RBox ...): the code is written from
   the SemType of the type by sem_code (sem-types.cc; docs/sem-types-plan.md step 4) - until
   2026-12-25 it was made here by a walk of the nodes of the type */
string ov_code (CmmType * t, bool with_ref)
{
   return sem_code (sem_of (t), with_ref);
}

/* The methods of the instances of class templates and the instances of function templates are
   weak global symbols (C __attribute__ ((weak)), pasm STB_WEAK, LLVM linkonce_odr): one copy
   after linking, as g++ does. (Until 2026-12-24 only with --weak-instances; otherwise they were
   static / local in every file.) */
Dictionary <CmmDecl *, bool> cm_instance_decls;   // instance trid (Box_int) a funkci (sq_int)

void cm_mark_instance (CmmDecl * d)
{
   if (d != nullptr) cm_instance_decls.store (d, true);
}

/* explicitni instance (bod 7.19, template class Box <int>;): trida nebo funkce instance - metody
   a funkce jako slabe globalni symboly (jine jednotky s extern template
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

bool cm_weak_decl (CmmSimpleDecl * d)
{
   if (cm_explicit_decl (d)) return true;   // explicitni instance (bod 7.19)
   if (d == nullptr) return false;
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

/* the functions of a scope by their name, in the order of item_list (before: item_list was looked
   through for every question - the global scope of the headers of Qt has thousands of items).
   Made as item_list grows, made again when a function was renamed since (cm_decl_renames: the
   places that change item_name of a function count it). mode: 0 item_name, 1 the name in the
   source (cm_source_name), 2 any of them or the name in a symbol _Z<n><name>... (as
   cpp_same_function_name) - the caller checks its own condition on each one. */
class ScopeNames
{
public:
   int done;
   int renames;   // cm_decl_renames when it was made: a function renamed since => made again
   Dictionary <string, Sequence <CmmSimpleDecl *> *> by_name;
   ScopeNames () : done (0), renames (0) { }
};

int cm_decl_renames = 0;

static Dictionary <CmmScope *, ScopeNames *> scope_names_index;
static Sequence <CmmSimpleDecl *> scope_names_none;

static void scope_names_add (ScopeNames * sn, string key, CmmSimpleDecl * d)
{
   Sequence <CmmSimpleDecl *> * list = nullptr;
   if (sn->by_name.contains (key)) list = sn->by_name.get (key);
   else
   {
      list = new Sequence <CmmSimpleDecl *>;
      sn->by_name.store (key, list);
   }
   list->add (d);
}

/* the name in a symbol of a free function: _Z5qHashRK11QModelIndex => qHash ("" = none) */
static string symbol_plain_name (string s)
{
   if (s.length () < 3 || s [0] != '_' || s [1] != 'Z') return "";
   int i = 2;
   int n = 0;
   while (i < (int) s.length () && s [i] >= '0' && s [i] <= '9') { n = n * 10 + (s [i] - '0'); i ++; }
   if (i == 2 || n <= 0 || i + n > (int) s.length ()) return "";
   return s.substr (i, n);
}

Sequence <CmmSimpleDecl *> * scope_decls_named (CmmScope * sc, string name, int mode)
{
   if (sc == nullptr) return & scope_names_none;
   ScopeNames * sn = nullptr;
   if (scope_names_index.contains (sc)) sn = scope_names_index.get (sc);
   if (sn == nullptr || sn->renames != cm_decl_renames)
   {
      sn = new ScopeNames;
      sn->renames = cm_decl_renames;
      scope_names_index.store (sc, sn);
   }
   while (sn->done < sc->item_list.size ())
   {
      CmmSimpleDecl * d = convSimpleDecl (sc->item_list.get (sn->done));
      sn->done ++;
      if (d == nullptr) continue;
      string iname = d->item_name;
      string sname = cm_source_name (d);
      string zname = symbol_plain_name (iname);
      scope_names_add (sn, "i " + iname, d);
      scope_names_add (sn, "s " + sname, d);
      scope_names_add (sn, "p " + iname, d);
      if (sname != iname) scope_names_add (sn, "p " + sname, d);
      if (zname != "" && zname != iname && zname != sname) scope_names_add (sn, "p " + zname, d);
   }
   string key = (mode == 0 ? "i " : mode == 1 ? "s " : "p ") + name;
   if (sn->by_name.contains (key)) return sn->by_name.get (key);
   return & scope_names_none;
}

/* jmeno symbolu metody (vsechny backendy - c2c method_name, pasm method_labels, LLVM func_name):
   Trida_metoda, destruktor Trida_dtor (bod 7 planu, --mangle) */
/* The symbols of the functions are those of the Itanium C++ ABI, written by cpp_lib_symbol
   (cpp-lib.cc: nested names, substitutions, operators) for every class and function - of a
   library header and of the compiled source alike (docs/options-and-classes-plan.md B1).

   A function whose symbol cannot be written (a parameter of a type the mangler does not know)
   still needs a name that no other function has: its parameters are then one type of a vendor
   (u <name>) that holds the signature of the overload - _ZN3Box3putEu3PMi. */
string cm_unwritten_params (CmmSimpleDecl * d)
{
   string sig = d != nullptr ? ov_signature (d) : string ("");
   if (sig == "") return "v";
   return "u" + IntToStr ((int) sig.length ()) + sig;
}

/* the constructor of cls with the index inx in constructors (), _ZN3BoxC1Ei (C1: the whole
   object); an index behind the list: the constructor without parameters the compiler makes */
string cm_ctor_symbol (CmmClass * cls, int inx, string plain)
{
   if (cls == nullptr) return plain;
   Sequence <CmmSimpleDecl *> list;
   constructors (cls, list);
   CmmSimpleDecl * d = inx < list.size () ? list.get (inx) : nullptr;
   string lib = d != nullptr ? cpp_lib_symbol (d) : cpp_special_symbol (cls, "C1Ev");
   if (lib != "") return lib;
   return "_ZN" + IntToStr ((int) cls->item_name.length ()) + cls->item_name + "C1E" + cm_unwritten_params (d);
}

string cm_dtor_symbol (CmmClass * cls)
{
   string lib = cpp_special_symbol (cls, "D1Ev");
   if (lib != "") return lib;
   return "_ZN" + IntToStr ((int) cls->item_name.length ()) + cls->item_name + "D1E" + cm_unwritten_params (nullptr);
}

string cm_method_symbol (CmmClass * cls, CmmSimpleDecl * d)
{
   if (is_dtor_decl (d)) return cm_dtor_symbol (cls);
   if (is_ctor_decl (d))
   {
      string lib = cpp_lib_symbol (d);
      return lib != "" ? lib : cls->item_name + "_" + d->item_name;
   }
   // the name without the suffix of the overload the compiler uses inside (f__i => f)
   string name = d->item_name;
   string sig = "_" + ov_signature (d);
   bool k = false;
   for (CmmDeclarator * dc = d->declarator; dc != nullptr; dc = dc->inner_declarator)
      if (CmmFunctionDeclarator * f = dc->toFunctionDeclarator ()) { k = f->a_const; break; }
   if (k && name.length () > sig.length () + 2 && name.substr (name.length () - sig.length () - 2) == sig + "_K")
      name = name.substr (0, name.length () - sig.length () - 2);
   else if (sig != "_" && name.length () > sig.length () && name.substr (name.length () - sig.length ()) == sig)
      name = name.substr (0, name.length () - sig.length ());
   string saved = d->item_name;
   d->item_name = name;
   string lib = cpp_lib_symbol (d);
   d->item_name = saved;
   if (lib != "") return lib;
   return "_ZN" + string (k ? "K" : "") + IntToStr ((int) cls->item_name.length ()) + cls->item_name +
          IntToStr ((int) name.length ()) + name + "E" + cm_unwritten_params (d);
}

/* a real type (float, double, long double; through a reference and a typedef) */
bool ov_real_type (CmmType * t)
{
   return t != nullptr && sem_real (sem_plain (t));
}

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

/* The type of a parameter or of an argument for the choice of an overload (docs/sem-types-plan.md
   step 3; it was the text code of ov_code): the plain type of sem_plain, and - as the codes
   did - a function and a type the bridge does not know are void (a pointer to a function is
   taken as void *). */
SemType * ov_sem (CmmType * type)
{
   if (type == nullptr) return sem_basic (SEM_VOID, false);
   SemType * t = sem_plain (type);
   int stars = 0;
   SemType * base = t;
   while (base != nullptr && base->kind == SEM_POINTER && stars < 50) { base = base->of; stars ++; }
   if (base == nullptr || base->kind == SEM_FUNCTION || base->kind == SEM_UNKNOWN)
   {
      t = sem_basic (SEM_VOID, false);
      for (int i = 0; i < stars; i++) t = sem_pointer_to (t);
   }
   return t;
}

static bool ov_number (SemType * t) { return sem_integral (t) || sem_real (t); }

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
   SemType * ps = ov_sem (param);
   SemType * as = nullptr;
   bool null_arg = false;
   if (arg->kind == stringValue) as = sem_pointer_to (sem_basic (SEM_CHAR, false));   // "abc" - const char *
   else if (arg->kind == intValue) as = sem_basic (SEM_INT, false);
   else if (arg->kind == realValue) as = sem_basic (SEM_DOUBLE, false);
   else if (arg->kind == charValue) as = sem_basic (SEM_CHAR, false);
   else if (arg->kind == simpleName && (get_simple_name (arg) == "nullptr" || get_simple_name (arg) == "NULL"))
      null_arg = true;
   else if (arg->kind == simpleName && (get_simple_name (arg) == "true" || get_simple_name (arg) == "false"))
      as = sem_basic (SEM_BOOL, false);
   else if (arg->item_type != nullptr) as = ov_sem (arg->item_type);
   else if (CmmCallExpr * call = arg->toCallExpr ())   // T (x) - typ zatim neurceny
      if (call->left != nullptr && call->left->item_decl != nullptr && call->left->item_decl->toClass () != nullptr)
         as = ov_sem (call->left->item_decl->toClass ());
   if (! null_arg && (as == nullptr || as->kind == SEM_VOID)) return 1;   // typ nevime
   if (! null_arg && sem_same (ps, as)) return 10;
   if (sem_integral (ps) && sem_integral (as)) return 6;
   if (ov_number (ps) && ov_number (as)) return 4;
   // string (a name with no declaration: the text of the compiler) from char *
   if (ps != nullptr && ps->kind == SEM_NAMED && ps->name == "string" && as != nullptr && as->kind == SEM_POINTER &&
       as->of != nullptr && as->of->kind == SEM_CHAR && ! as->of->is_unsigned) return 5;
   bool pptr = ps != nullptr && ps->kind == SEM_POINTER;
   bool aptr = arg->kind == stringValue || (arg->item_type != nullptr && as != nullptr && as->kind == SEM_POINTER);
   if (pptr && null_arg) return 5;
   // --lib-headers: the literal 0 for a pointer (qt_format_text (fnt, r, tf, 0, str, ...) with
   // const QTextOption * in one of two functions of the source - qpainter.cpp)
   if (pptr && cmm_lib_main != "" && arg->kind == intValue && arg->toIntValue () != nullptr && arg->toIntValue ()->value == "0") return 3;
   if (ps != nullptr && ps->kind == SEM_BOOL && aptr) return 2;
   // ukazatel / objekt odvozene tridy na bazi
   CmmClass * pcls = pptr ? class_of_ptr (ov_strip (param)) : class_of_type (param);
   CmmClass * acls = aptr ? class_of_ptr (ov_strip (arg->item_type)) : class_of_type (arg->item_type);
   if (pcls != nullptr && acls != nullptr && pptr == aptr && ov_derived (pcls, acls))
      return 7;
   if (pptr && aptr && ps->of != nullptr && ps->of->kind == SEM_VOID) return 4;   // T * => void * / const void *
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

/* the type in a message ("no matching function"): int, char *, string, the name of a class -
   written from the SemType the choice of the overload compares (ov_sem; until 2026-12-26 from
   the text code of the type, ov_code_text - long double was "e") */
string ov_type_text (CmmType * type)
{
   return sem_plain_text (ov_sem (type));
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

/* the pointer called by (* f) (x), (** f) (x), ((f)) (x): f - a * of a function or of a pointer
   to a function is no step; (* p) (x) with p a pointer to a pointer to a function is a read of
   the pointer (for (T (** w) (void) = list; * w; w ++) (* w) (); of the panel of ToaruOS) */
CmmExpr * called_pointer (CmmExpr * fp)
{
   while (fp->kind == subexprExpr || fp->kind == derefExpr)
   {
      CmmExpr * inner = fp->kind == subexprExpr ? fp->toSubexprExpr ()->param : fp->toDerefExpr ()->param;
      if (fp->kind == derefExpr && inner != nullptr)
      {
         CmmType * t = strip_type (inner->item_type);
         if (CmmPointerDeclarator * p = t != nullptr ? t->toPointerDeclarator () : nullptr)
         {
            CmmType * to = strip_type (p->type_from);
            if (to != nullptr && to->toPointerDeclarator () != nullptr) break;
         }
      }
      fp = inner;
   }
   return fp;
}

CmmType * ov_strip (CmmType * t);

/* the node of a simple type (int, unsigned char, ...); also through a name of a typedef
   (uchar c; - as the kinds below, which ask the SemType) */
CmmSimpleType * simple_type (CmmType * type)
{
   type = strip_type (type);
   if (type != nullptr && type->toSimpleType () == nullptr) type = ov_strip (type);
   return type == nullptr ? nullptr : type->toSimpleType ();
}

/* What kind of type it is (docs/sem-types-plan.md step 5): the answer of the SemType of the type,
   without a reference and const / volatile - until 2026-12-25 a walk of the nodes that did not
   go through a name of a typedef (uchar c; was not a char). */
static SemType * kind_sem (CmmType * type)
{
   SemType * t = sem_of (type);
   for (int guard = 0; t != nullptr && guard < 50; guard ++)
   {
      if (t->kind == SEM_REFERENCE) t = t->of;
      else if (t->unqual != nullptr && t->unqual != t) t = t->unqual;
      else break;
   }
   return t;
}

static bool kind_is (CmmType * type, SemKind kind)
{
   SemType * t = kind_sem (type);
   return t != nullptr && t->kind == kind;
}

bool is_char_type (CmmType * type) { return kind_is (type, SEM_CHAR); }

bool is_real_type (CmmType * type)
{
   SemType * t = kind_sem (type);
   return t != nullptr && (t->kind == SEM_FLOAT || t->kind == SEM_DOUBLE || t->kind == SEM_LDOUBLE);
}

bool is_float_type (CmmType * type) { return kind_is (type, SEM_FLOAT); }

bool is_unsigned_type (CmmType * type)
{
   SemType * t = kind_sem (type);
   return t != nullptr && t->is_unsigned;
}

bool is_void_type (CmmType * type) { return kind_is (type, SEM_VOID); }

bool is_array_type (CmmType * type) { return kind_is (type, SEM_ARRAY); }

bool is_pointer_type (CmmType * type) { return kind_is (type, SEM_POINTER); }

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

/* Global variables named by ::x at a place where x alone is another variable (on_base_name):
   C has no ::x - the generator of C writes a pointer to such a variable after its declaration
   and reads the variable through the pointer. */
Dictionary <CmmDecl *, bool> hidden_globals;

/* The class an expression new names - new T, new T (args), new T [n] (the class of an item),
   also by a name of a typedef; nullptr for new T * and for a type that is not a class. One
   place for all generators and passes (until 2026-12-26 each asked in its own way - the
   generator of C looked only at a name of a class, new Thing with typedef Item Thing ran
   no constructor). */
CmmClass * new_class (CmmNewExpr * n)
{
   if (n == nullptr || n->type1 == nullptr || n->type1->type_spec == nullptr) return nullptr;
   if (n->type1->ptr != nullptr && n->type1->ptr->first != nullptr) return nullptr;
   return class_of_type (spec_type (n->type1->type_spec));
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

/* return s; with a local variable of the class of the result (lower-lifetime.cc return_named):
   this use of the name is moved into the result, as the hidden variable of return T (a); */
static Dictionary <CmmExpr *, bool> moved_returns;

void mark_moved_return (CmmExpr * expr)
{
   while (expr != nullptr && expr->kind == subexprExpr) expr = expr->toSubexprExpr ()->param;
   if (expr != nullptr) moved_returns.store (expr, true);
}

CmmSimpleDecl * moved_result_decl (CmmExpr * expr)
{
   while (expr != nullptr && expr->kind == subexprExpr) expr = expr->toSubexprExpr ()->param;
   if (expr == nullptr || expr->kind != simpleName || expr->item_decl == nullptr) return nullptr;
   CmmSimpleDecl * d = expr->item_decl->toSimpleDecl ();
   return d != nullptr && (d->moved_result || moved_returns.contains (expr)) ? d : nullptr;
}

/* The value is stored elsewhere (an l-value or a reference result), so object
   values must be copied rather than moved. Shared by the pasm backend; the
   other generators keep their own entry points. */
bool aliases_storage (CmmExpr * expr)
{
   if (expr == nullptr) return false;
   if (moved_result_decl (expr) != nullptr) return false;   // return T (a);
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


/* The offset of the member f in an object of the class obj, as a constant (offsetof (T, m) and
   & ((T *) 0)->m). A member of an anonymous union or struct has the offset of that one added,
   as lib_member_shift of pasm does for p->m: the class without a name does not know the class
   around it, so c_field_offset gives the offset in the anonymous class alone (offsetof (A, i)
   of struct A { int k; union { int i; float f; }; }; was 0, 4 in g++). */
static long const_member_offset (CmmClass * obj, CmmSimpleDecl * f)
{
   long off = c_field_offset (f);
   CmmClass * mc = member_class (f);
   long anon = 0;
   if (off >= 0 && obj != nullptr && mc != nullptr && mc->item_name == "" && mc->item_context == nullptr &&
       ! cmm_lib_named_member.contains (mc) && cpp_lib_anon_offset (complete_class (obj), mc, anon))
      off = off + anon;
   return off;
}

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
         if (f != nullptr && ! f->is_function && is_field (f) && ! is_static_field (f))
         {
            v = const_member_offset (class_of_ptr (obj->item_type), f);
            return true;
         }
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
               v = const_member_offset (cls, f);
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
// string is always a class of C-- (R9): lib/cmm-string-rc.h, over cm_string of the runtime
bool cmm_import_classes = false;   // --import-classes (jinak jen jasny C--)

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
/* --debug=layout (step B2 of docs/options-and-classes-plan.md): the layout of a class of the
   source made here against the one of the Itanium C++ ABI (cpp_lib_layout) - a line for a
   class where they differ, with the first difference */
static void c_layout_compare (CmmClass * cls)
{
   if (cls->item_name == "") return;
   LibLayout * l = cpp_lib_layout (cls);
   string name = cls->item_name;
   if (l == nullptr || l->state != LL_OK)
   {
      fprintf (stderr, "layout %s: no layout of the ABI (%s)\n", name.c_str (), l == nullptr ? "no definition" : l->why.c_str ());
      return;
   }
   string diff = "";
   if (l->size != cls->layout_size) diff = "size " + LongToStr (cls->layout_size) + ", ABI " + LongToStr (l->size);
   else if (l->align != cls->layout_align) diff = "align " + LongToStr (cls->layout_align) + ", ABI " + LongToStr (l->align);
   else if (l->polymorphic && cls->layout_vptr > 0) diff = "vptr at " + LongToStr (cls->layout_vptr) + ", ABI 0";
   if (diff == "" && cls->members != nullptr)
      for (CmmItem * item = cls->members->first; item != nullptr && diff == ""; item = item->next)
         if (CmmSimpleDecl * decl = item->toSimpleDecl ())
            if (is_field (decl) && l->field_offsets.contains (decl) && l->field_offsets.get (decl) != decl->layout_offset)
               diff = "member " + decl->item_name + " at " + LongToStr (decl->layout_offset) + ", ABI " + LongToStr (l->field_offsets.get (decl));
   if (diff != "") fprintf (stderr, "layout %s: %s\n", name.c_str (), diff.c_str ());
   else fprintf (stderr, "layout %s: same\n", name.c_str ());
}

/* B2 of docs/options-and-classes-plan.md: a class of the source laid out as g++ does it
   (cpp_lib_layout: the members of a derived class start in the tail padding of a base that
   is not a POD, an empty base takes no place). false: the class keeps the layout of C-- -
   a union, a packed or aligned class, a class of a source of C, more bases or a virtual one,
   a base that would not be at the start of the object (a class with virtual functions whose
   base has none: the ABI puts the vptr first - the generators convert a pointer to the
   first base without a change of the address), bit fields, an anonymous member, and a class
   whose base or member kept the layout of C-- with another size. */
/* the classes of the source that got the layout of the ABI (c_abi_layout) */
static Dictionary <CmmClass *, bool> c_abi_classes;

/* A member that is kept as bits (unsigned a : 3;): the unit it is read and written through (its
   offset in the object and its size in bytes), the first bit in the unit and the number of
   bits. A class of a library header (--lib-headers), and a class of the source with the layout
   of the ABI (cmm_sw.abi_bits). false: not a bit field, or a class of the source with the
   layout of C--, where a bit field is a whole member of its type. One question for the
   generators (it was cpp_lib_bit_field with a test of the file at every place). */
bool c_bit_field (CmmSimpleDecl * field, long & unit_offset, long & unit_size, long & shift, long & width)
{
   if (field == nullptr || field->width == nullptr || ! is_field (field)) return false;
   CmmClass * fc = complete_class (member_class (field));
   if (fc == nullptr) return false;
   if (cpp_header_kind (fc))
      return cpp_lib_bit_field (field, unit_offset, unit_size, shift, width);
   c_class_layout (fc);
   if (! c_abi_classes.contains (fc)) return false;
   return cpp_lib_bit_field (field, unit_offset, unit_size, shift, width);
}

static bool c_abi_agrees (CmmClass * c)
{
   c = complete_class (c);
   if (c == nullptr || c->members == nullptr) return false;
   c_class_layout (c);
   // an imported class (the attribute size, the text of the gcc plugin): its size is not in its
   // declaration - cpp_lib_layout takes it for an empty class (class Counter : public QWidget
   // was 16 bytes with QWidget of 48: the members of Counter lay over the base)
   if (find_attr (c->attr, "size") != nullptr) return false;
   if (is_cpp_class (c)) return true;
   LibLayout * l = cpp_lib_layout (c);
   if (l == nullptr || l->state != LL_OK || l->size != c->layout_size || l->align != c->layout_align) return false;
   // a class that kept the layout of C--: the members of a class derived from it start where
   // the ABI ends its data (dsize) - no member of it may lie behind that place (struct D : B
   // { union { char c; int i; }; char t; }; had t at 20 with the data of the ABI ending at 17,
   // and a class derived from D would have put a member of its own there)
   if (! c_abi_classes.contains (c) && c->item_name != "" && c_class_data_end (c) > l->dsize) return false;
   return true;
}

static bool c_abi_layout (CmmClass * cls)
{
   if (cls->style == unionStyle || cls->item_name == "" || cmm_c_source ()) return false;
   if (cmm_class_packed.contains (cls) || cmm_class_aligned.contains (cls)) return false;
   LibLayout * l = cpp_lib_layout (cls);
   if (l == nullptr || l->state != LL_OK || l->is_union) return false;
   if (l->vbases.size () > 0 || l->bases.size () > 1) return false;
   if (l->bases.size () == 1 && l->base_offsets.get (0) != 0) return false;
   CmmClass * base = base_class (cls);
   if ((base != nullptr) != (l->bases.size () == 1)) return false;
   if (base != nullptr && ! c_abi_agrees (base)) return false;
   bool own_vptr = has_vptr (cls) && ! has_vptr (base);
   if (own_vptr && base != nullptr) return false;
   if (l->polymorphic != (has_vptr (cls) || has_vptr (base))) return false;
   if (cls->members == nullptr) return false;
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
   {
      if (CmmSimpleDecl * decl = item->toSimpleDecl ())
         if (is_field (decl))
         {
            if (! l->field_offsets.contains (decl)) return false;
            // (a bit field has no offset of its own: only for a generator that knows bits)
            if (l->field_offsets.get (decl) < 0 && (! cmm_sw.abi_bits || ! l->bit_starts.contains (decl))) return false;
            // a member that is an object (or an array of objects) of a class
            CmmType * t = is_ref_decl (decl) ? nullptr : decl->item_type;
            while (t != nullptr && t->toArrayDeclarator () != nullptr) t = t->toArrayDeclarator ()->type_from;
            t = t == nullptr ? nullptr : strip_type (t);
            if (t != nullptr && t->toClass () != nullptr && ! c_abi_agrees (t->toClass ())) return false;
         }
      // an anonymous union or struct: at its place of the ABI, itself with the layout of C--
      // (the one of the ABI for a class without bases and virtual functions - c_abi_agrees)
      if (CmmClass * inner = item->toClass ())
         if (c_anon_member (cls, inner))
            if (! l->anon_offsets.contains (inner) || ! c_abi_agrees (inner)) return false;
   }
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmClass * inner = item->toClass ())
         if (c_anon_member (cls, inner)) c_anon_offset.store (inner, l->anon_offsets.get (inner));
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * decl = item->toSimpleDecl ())
         if (is_field (decl))
         {
            decl->layout_offset = l->field_offsets.get (decl);
            if (decl->layout_offset < 0)
            {
               // a bit field: the offset of the unit it is read and written through
               long unit_size = l->bit_units.get (decl);
               decl->layout_offset = l->bit_starts.get (decl) / (unit_size * 8) * unit_size;
            }
         }
   c_abi_classes.store (cls, true);
   cls->layout_vptr = own_vptr ? 0 : -1;
   cls->layout_size = l->size;
   cls->layout_align = l->align;
   return true;
}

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
   // (not when the class is a class of C++ as one of a header, B5: its bases are at their offsets)
   if (cmm_lib_main != "" && ! cmm_sw.one_class && ! cmm_lib_file (cls->src_file) && cls->base_list != nullptr &&
       cls->base_list->first != nullptr && cls->base_list->first->next != nullptr)
      error ("Class " + cls->item_name + " of the compiled source has more base classes (not supported)");
   if (is_cpp_class (cls))
   {
      cls->layout_size = attr_long (cls, "size", 8);
      cls->layout_align = attr_long (cls, "align", 8);
      cls->layout_state = 2;
      return;
   }
   if (cmm_sw.abi_layout && c_abi_layout (cls))
   {
      cls->layout_state = 2;
      if (cmm_sw.dbg_layout) fprintf (stderr, "layout %s: ABI\n", cls->item_name.c_str ());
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
   if (cmm_sw.dbg_layout) c_layout_compare (cls);
}

long c_class_size (CmmClass * cls)
{
   return c_type_size (cls);
}

/* posun polozky (i v bazi - posun v objektu baze, baze je na zacatku) */
/* the end of the data of an object of the class: behind its last member (or the pointer to the
   table of virtual methods, or the data of the base). The bytes after it are padding, and a
   derived class may keep its members there (struct Base { virtual ...; int a; }; struct Derived :
   Base { int b; }; - b is at 12, sizeof (Base) is 16): an assignment through Base & must not
   copy them. */
long c_class_data_end (CmmClass * cls)
{
   cls = complete_class (cls);
   if (cls == nullptr) return 0;
   long size = c_class_size (cls);
   if (is_cpp_class (cls) || cls->style == unionStyle || cls->members == nullptr) return size;
   long end = 0;
   CmmClass * base = base_class (cls);
   if (base != nullptr) end = c_class_data_end (base);
   if (cls->layout_vptr >= 0 && cls->layout_vptr + 8 > end) end = cls->layout_vptr + 8;
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
   {
      if (CmmSimpleDecl * decl = item->toSimpleDecl ())
         if (is_field (decl))
         {
            long e = decl->layout_offset + c_decl_size (decl);
            // (a bit field: the byte of its last bit, not the end of its unit)
            long unit_off = 0, unit_size = 0, shift = 0, width = 0;
            if (c_bit_field (decl, unit_off, unit_size, shift, width)) e = unit_off + (shift + width + 7) / 8;
            if (e > end) end = e;
         }
      if (CmmClass * inner = item->toClass ())
         if (c_anon_member (cls, inner)) return size;
   }
   if (end <= 0 || end > size) end = size;
   return end;
}

long c_field_offset (CmmSimpleDecl * field)
{
   c_class_layout (member_class (field));
   // class of a library header: offset from the computed layout of C++ (cpp-lib.cc)
   if (CmmClass * fc = member_class (field))
      if (cpp_header_kind (fc))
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
   // sizeof ("text"), sizeof ("__" "or" "__") - the characters and the zero (the table of the names
   // of the methods of vm.c of Kuroko)
   if (t == nullptr && x->kind == stringValue)
   {
      v = (long long) string_literal_bytes (x->toStringValue ()).length () + 1;
      return true;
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

CLOSE_NAMESPACE

/* kate: indent-width 1; show-tabs true; replace-tabs true; remove-trailing-spaces all */
