/* cmm-classes.cc - pomocne funkce prvni faze prekladu C-- (pro generator pasm
   a ostatni vystupy - c2py, dump): tridy, typy, deklarace,
   std::string a kontejnery, kody typu pro pretizeni (ov_...); prohledavaci pruchody
   (pozdni jmena, pretizene funkce) jsou v comp.cc */

#include "cmm-classes.h"
#include "cpp-common.h"   // tridy C++: atributy size, align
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

/* std::string (trida string z include/string nebo nedeklarovany typ string) */
bool is_string_class (CmmClass * cls)
{
   if (cmm_plain_containers) return false;   // --plain-containers: string je bezna trida (lib/cmm-string.h)
   return cls != nullptr && cls->item_name == "string";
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

bool is_string_type (CmmType * type)
{
   type = strip_cv (type);
   if (type == nullptr) return false;
   if (CmmClass * cls = type->toClass ())
      return is_string_class (cls);
   if (CmmSimpleName * name = type->toSimpleName ())
      return name->id == "string" && ! cmm_plain_containers;
   return false;
}

/* ======================================================================

   Sequence <T>, Dictionary <K, V> - typ kontejneru

   ====================================================================== */

bool is_container_name (string name)
{
   return name == "Sequence" || name == "Dictionary";
}

bool is_container_class (CmmClass * cls)
{
   return cls != nullptr && is_container_name (cls->item_name);
}

/* Sequence <T> / Dictionary <K, V> z typu deklarace */
CmmTemplateName * cont_of_typespec (CmmItem * type)
{
   int guard = 0;
   while (type != nullptr && guard++ < 100)
   {
      if (CmmDeclSpec * d = type->toDeclSpec ())
         type = d->type_spec;
      else if (CmmConstSpecifier * c = type->toConstSpecifier ())
         type = c->type_spec;
      else if (type->toSimpleName () != nullptr && type->toSimpleName ()->item_decl != nullptr &&
               type->toSimpleName ()->item_decl->toTypedef () != nullptr)
         type = type->toSimpleName ()->item_decl->toTypedef ()->type_spec;   // typedef Dictionary <string, string> StringDictionary;
      else
         break;
   }
   if (type != nullptr)
      if (CmmTemplateName * tn = type->toTemplateName ())
         if (is_container_name (get_simple_name (tn->left)))
            return tn;
   return nullptr;
}

bool decl_has_pointer (CmmSimpleDecl * decl)
{
   for (CmmDeclarator * d = decl->declarator; d != nullptr; d = d->inner_declarator)
      if (d->toPointerDeclarator () != nullptr || d->toArrayDeclarator () != nullptr)
         return true;
   return false;
}

CmmTemplateName * cont_of_decl (CmmDecl * decl, bool & ptr)
{
   ptr = false;
   CmmSimpleDecl * simple = convSimpleDecl (decl);
   if (simple == nullptr) return nullptr;
   CmmTemplateName * tn = cont_of_typespec (simple->type_spec);
   if (tn != nullptr && ! simple->is_function)
      ptr = decl_has_pointer (simple);
   return tn;
}

bool is_seq (CmmTemplateName * tn)
{
   return get_simple_name (tn->left) == "Sequence";
}

CmmTemplateArg * template_arg (CmmTemplateName * tn, int inx)
{
   if (tn->template_args == nullptr) return nullptr;
   CmmTemplateArg * arg = tn->template_args->first;
   for (int i = 0; i < inx && arg != nullptr; i++)
      arg = arg->next;
   return arg;
}

/* jmeno typu argumentu sablony: string i std::string */
static string targ_name (CmmBasic * b)
{
   if (b != nullptr && b->kind == compoundName)
      return get_short_name (b->toCompoundName ());
   return get_simple_name (b);
}

/* argument sablony je std::string */
bool arg_is_string (CmmTemplateName * tn, int inx)
{
   CmmTemplateArg * arg = template_arg (tn, inx);
   if (arg == nullptr) return false;
   if (CmmSimpleDecl * s = arg->value->toSimpleDecl ())
   {
      if (decl_has_pointer (s)) return false;
      return targ_name (s->type_spec) == "string";
   }
   return targ_name (arg->value) == "string";
}

/* kontejner ve vyrazu: ptr = vyraz je ukazatel na kontejner */
CmmTemplateName * cont_of_expr (CmmExpr * expr, bool & ptr)
{
   ptr = false;
   if (expr == nullptr) return nullptr;
   if (CmmSubexprExpr * sub = expr->toSubexprExpr ())
      return cont_of_expr (sub->param, ptr);
   if (CmmDerefExpr * d = expr->toDerefExpr ())
   {
      CmmTemplateName * tn = cont_of_expr (d->param, ptr);
      ptr = false;
      return tn;
   }
   if (expr->kind == simpleName || expr->kind == compoundName)
      return cont_of_decl (expr->item_decl, ptr);
   if (CmmAccessExpr * access = expr->toAccessExpr ())
   {
      CmmDecl * decl = access->field_name->item_decl;
      if (decl == nullptr) decl = access->item_decl;
      return cont_of_decl (decl, ptr);
   }
   if (CmmCallExpr * call = expr->toCallExpr ())
   {
      bool p;
      CmmSimpleDecl * f = convSimpleDecl (call->left->item_decl);
      if (f != nullptr && f->is_function && ! decl_has_pointer (f))
         return cont_of_decl (f, p);
   }
   return nullptr;
}

/* prvek kontejneru (s [i], s.get (i), d [k], ...) typu std::string */
bool is_string_elem (CmmExpr * expr)
{
   bool ptr;
   if (CmmIndexExpr * index = expr->toIndexExpr ())
   {
      CmmTemplateName * tn = cont_of_expr (index->left, ptr);
      if (tn != nullptr)
         return arg_is_string (tn, is_seq (tn) ? 0 : 1);
   }
   if (CmmCallExpr * call = expr->toCallExpr ())
      if (CmmAccessExpr * access = call->left->toAccessExpr ())
      {
         string name = get_simple_name (access->field_name);
         CmmTemplateName * tn = cont_of_expr (access->left, ptr);
         if (tn != nullptr && (name == "get" || name == "last" || name == "top"))
            return arg_is_string (tn, is_seq (tn) ? 0 : 1);
      }
   return false;
}

/* docasna hodnota string (p, n), string (n, c) */
bool is_string_temp (CmmExpr * expr)
{
   if (CmmCallExpr * call = expr->toCallExpr ())
   {
      CmmDecl * decl = call->left->item_decl;
      if (decl != nullptr && decl->toClass () != nullptr)
         return decl->toClass ()->item_name == "string";
      return decl == nullptr && get_simple_name (call->left) == "string";
   }
   return false;
}

/* vyraz typu std::string (ne retezcovy literal) */
bool is_str_expr (CmmExpr * expr)
{
   if (expr == nullptr || expr->kind == stringValue) return false;
   if (CmmSubexprExpr * sub = expr->toSubexprExpr ())
      return is_str_expr (sub->param);
   if (expr->kind == addExpr)
      if (CmmBinaryExpr * b = expr->toBinaryExpr ())
         if (is_str_expr (b->left) || is_str_expr (b->right))
            return true;   // string (x) + "a" + b - typ souctu comp.cc nezna vzdy
   if (expr->kind == condExpr)
      if (CmmAssignmentExpr * c = expr->toAssignmentExpr ())
         if (is_str_expr (c->middle) || is_str_expr (c->right))
            return true;   // (a ? string (".") : s.substr (0, n)) + "/include"
   return is_string_type (expr->item_type) || is_string_temp (expr) || is_string_elem (expr);
}

/* trida primo (objekt); std::string neni trida (cm_string) */
CmmClass * class_of_type (CmmType * type)
{
   type = strip_ref (type);
   CmmClass * cls = type == nullptr ? nullptr : complete_class (type->toClass ());
   if (is_string_class (cls) || is_container_class (cls)) return nullptr;
   return cls;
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

bool is_static_decl (CmmSimpleDecl * decl)
{
   if (decl != nullptr && decl->type_spec != nullptr)
      if (CmmDeclSpec * spec = decl->type_spec->toDeclSpec ())
         return spec->a_static;
   return false;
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
bool is_field (CmmDecl * decl)
{
   CmmSimpleDecl * simple = convSimpleDecl (decl);
   return simple != nullptr && ! is_func_decl (simple) && in_members (decl) && ! is_static_decl (simple) &&
          ! simple->method_implementation;   // int T::x = 1; - staticka polozka
}

/* std::to_string (x) (include/string) => funkce behove knihovny podle typu argumentu:
   cm_str_double (float, double), cm_str_ulong (unsigned), cm_str_long; jinak "" */
string to_string_runtime (CmmCallExpr * call)
{
   CmmExpr * left = call->left;
   CmmDecl * decl = left->item_decl;
   if (CmmCompoundName * cn = left->toCompoundName ())
      if (decl == nullptr) decl = cn->right->item_decl;
   CmmSimpleDecl * func = convSimpleDecl (decl);
   if (func == nullptr || func->item_name != "to_string" || cmm_plain_containers) return "";
   CmmNamespace * ns = func->item_context == nullptr ? nullptr : func->item_context->toNamespace ();
   if (ns == nullptr || ns->item_name != "std") return "";
   CmmItem * arg = call->param_list->first;
   CmmExpr * x = arg == nullptr ? nullptr : arg->toExpr ();
   if (x == nullptr || arg->next != nullptr) return "";
   CmmType * type = x->item_type;
   while (type != nullptr)
   {
      if (CmmReferenceDeclarator * ref = type->toReferenceDeclarator ()) type = ref->type_from;
      else if (CmmTypedef * td = type->toTypedef ()) type = td->item_type;
      else if (CmmConstSpecifier * c = type->toConstSpecifier ()) type = c->type_spec;
      else if (CmmDeclSpec * d = type->toDeclSpec ()) type = d->type_spec;
      else break;
   }
   CmmSimpleType * st = type == nullptr ? nullptr : type->toSimpleType ();
   if (st != nullptr && (st->a_float || st->a_double || st->a_long_double)) return "cm_str_double";
   if (st != nullptr && st->a_unsigned && ! st->a_char && ! st->a_short) return "cm_str_ulong";
   return "cm_str_long";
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

/* vyraz, jehoz adresu lze vzit (argument pro referenci; comp.cc CtorSites) */
bool is_lvalue_expr (CmmExpr * expr)
{
   if (expr == nullptr) return false;
   CmmKind k = expr->kind;
   if (k == subexprExpr) return is_lvalue_expr (expr->toSubexprExpr ()->param);
   return k == simpleName || k == compoundName || k == fieldExpr || k == ptrFieldExpr ||
          k == indexExpr || k == derefExpr || k == thisExpr;
}

/* hodnota vyrazu je ulozena jinde (l-hodnota, prvek kontejneru z get / last / top,
   vysledek reference) - kopie objektu s retezci a kontejnery ji musi zkopirovat
   (cm_copy); jinak je to docasna hodnota, ktera se presune */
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
      if (CmmAccessExpr * access = call->left->toAccessExpr ())
      {
         bool ptr;
         if (cont_of_expr (access->left, ptr) != nullptr)
         {
            string name = get_simple_name (access->field_name);
            return name == "get" || name == "last" || name == "top";
         }
      }
      CmmSimpleDecl * d = called_decl (call);
      if (d != nullptr && returns_ref (d)) return true;
   }
   return false;
}

/* misto vlastni svou hodnotu (retezec: cm_assign) - polozka (i jen jmenem v metode),
   prvek kontejneru, *p; jmeno lokalni promenne rozhodne generator (vlastni retezce) */
bool owned_place (CmmExpr * e)
{
   while (e != nullptr && e->kind == subexprExpr) e = e->toSubexprExpr ()->param;
   if (e == nullptr) return false;
   if (e->kind == simpleName)
   {
      CmmSimpleDecl * d = convSimpleDecl (e->item_decl);
      return d != nullptr && is_field (d);
   }
   if (e->kind == fieldExpr || e->kind == ptrFieldExpr) return true;
   if (CmmIndexExpr * index = e->toIndexExpr ())
   {
      bool ptr;
      return cont_of_expr (index->left, ptr) != nullptr && ! ptr;   // prvek kontejneru
   }
   if (CmmCallExpr * call = e->toCallExpr ())   // s.get (i) = ... (prvek)
      return aliases_storage (call);
   return e->kind == derefExpr;
}

/* polozka vlastni retezec nebo kontejner hodnotou (uvolni ji destruktor tridy, kopie
   objektu ji zkopiruje - cminirt cm_Type) */
bool field_owns_value (CmmSimpleDecl * field)
{
   if (decl_has_pointer (field) || is_ref_decl (field)) return false;
   bool ptr;
   if (cont_of_decl (field, ptr) != nullptr) return ! ptr;
   return is_string_type (field->item_type);
}

bool member_needs (CmmClass * cls, bool ctor)
{
   if (cls->members != nullptr)
      for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * decl = item->toSimpleDecl ())
            if (is_field (decl) && ! is_ref_decl (decl))   // QString & s - reference objekt nevlastni (Qt 2 QCharRef)
            {
               if (ctor && decl->init != nullptr) return true; // int x = 0; (inicializace ve tride)
               if (! ctor && field_owns_value (decl)) return true;   // retezec, kontejner
               CmmExpr * lim = nullptr;
               CmmClass * c = class_of_type (decl->item_type);
               if (c == nullptr) c = class_of_array (decl->item_type, lim);
               if (c != nullptr && (ctor ? needs_ctor (c) : needs_dtor (c)))
                  return true;
            }
   return false;
}

/* uzivatelsky kopirovaci konstruktor T (const T &) / T (T &) tridy C-- (ne C++) - kopie
   z l-hodnoty ho vola (popis cm_ty_T druhu CM_T_UOBJ: cminirt cm_copy) */
CmmSimpleDecl * user_copy_ctor (CmmClass * cls)
{
   if (cls == nullptr || cls->members == nullptr || is_cpp_class (cls) || is_string_class (cls) || is_container_class (cls))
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
            bool ptr;
            if (cont_of_decl (field, ptr) != nullptr && ! ptr) return true;
            if (field_owns_value (field)) return true;   // retezec (+1 v kopii)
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
      bool r = list.size () > 0 || has_vptr (cls) || needs_ctor (base_class (cls)) || member_needs (cls, true);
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

/* kopie objektu potrebuje vlastni kopii polozek (kontejnery hodnotou, i v bazi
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
      return prefix + (is_string_class (cls) ? string ("S") : cls->item_name);
   if (CmmEnum * en = t->toEnum ())
      return prefix + "E" + en->item_name;
   if (CmmTemplateName * tn = t->toTemplateName ())
      return prefix + get_simple_name (tn->left);
   return prefix + "v";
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
   if ((ac == "" || ac == "v") && is_str_expr (arg)) ac = "S";   // string ("ab"), s + t
   if (ac == "" || ac == "v") return 1;                    // typ nevime
   if (pc == ac) return 10;
   if (ov_integral (pc) && ov_integral (ac)) return 6;
   if ((ov_integral (pc) || ov_real (pc)) && (ov_integral (ac) || ov_real (ac))) return 4;
   if (pc == "S" && (ac == "Pc" || ac == "PKc")) return 5;  // string z char *
   // ukazatel podle typu - kod "P..." ma i trida (Price, Point)
   bool pptr = ov_is_ptr (param);
   bool aptr = arg->kind == stringValue || (arg->item_type != nullptr && ov_is_ptr (arg->item_type));
   if (pptr && ac == "null") return 5;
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
   // prevodni konstruktor T (x): hodnota, ktera neni objektem, pro parametr tridy (string ("abc"))
   if (! pptr && pcls != nullptr && acls == nullptr && converting_ctor (pcls) != nullptr) return 3;
   return -100;
}

/* konstruktor s jednim (povinnym) parametrem, ktery neni kopirovaci - prevod T (x) */
CmmSimpleDecl * converting_ctor (CmmClass * cls)
{
   if (cls == nullptr || is_cpp_class (cls) || is_string_class (cls) || is_container_class (cls)) return nullptr;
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

/* signatura - typy parametru (i ..., const metoda) */
string ov_signature (CmmSimpleDecl * decl)
{
   string sig = "";
   if (params_of (decl) != nullptr)
      for (CmmItem * p = params_of (decl)->first; p != nullptr; p = p->next)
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

   Typy a deklarace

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

/* typ ze specifikace (new T, (T) x, sizeof (T)): jmeno tridy => trida, typedef => typ */
CmmType * spec_type (CmmType * spec)
{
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

/* ======================================================================

   Celociselne konstanty (prvni faze, drive const_value v instr-asm.cc):
   literaly, polozky vyctu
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
   if (CmmDeclSpec * d = type->toDeclSpec ()) type = d->type_spec == nullptr ? nullptr : d->type_spec->toExpr ();
   return type != nullptr && type->toConstSpecifier () != nullptr;
}

/* celociselny typ (ne ukazatel, ne double): sirka v bitech a bez znamenka */
static bool int_type_info (CmmType * type, int & bits, bool & uns)
{
   CmmType * t = strip_type (type);
   if (t == nullptr) return false;
   if (t->toEnum () != nullptr) { bits = 32; uns = false; return true; }
   CmmSimpleType * st = t->toSimpleType ();
   if (st == nullptr || st->a_void || st->a_float || st->a_double || st->a_long_double) return false;
   bits = (int) c_type_size (t) * 8;
   uns = st->a_unsigned || st->a_bool;
   return true;
}

/* hodnota v rozsahu typu (jako registr generatoru): int znamenkove, unsigned nulami */
static long long fit_const (long long v, CmmType * type)
{
   int bits = 64;
   bool uns = false;
   if (! int_type_info (type, bits, uns) || bits >= 64) return v;
   CmmSimpleType * st = simple_type (type);
   if (st != nullptr && st->a_bool) return v != 0;   // bool: nenulove => 1
   unsigned long long mask = (1ULL << bits) - 1;
   unsigned long long u = (unsigned long long) v & mask;
   if (! uns && (u >> (bits - 1)) != 0) u = u | ~ mask;
   return (long long) u;
}

static bool is_compare_kind (CmmKind k)
{
   return k == ltExpr || k == leExpr || k == gtExpr || k == geExpr || k == eqExpr || k == neExpr ||
          k == logAndExpr || k == logOrExpr;
}

/* --wide-int: mezivysledky 64bitove (generator, ktery to podporuje) */
static bool const_wide (ConstSizes * sizes)
{
   return sizes != nullptr && sizes->wide ();
}

/* celociselna operace jako v C (konstanty v prvni fazi): operandy
   v rozsahu svych typu, je-li jeden unsigned - deleni, zbytek a porovnani bez znamenka
   (int => unsigned), posun vpravo podle leveho operandu, pocet bitu u int & 31,
   vysledek v rozsahu typu result; wide (--wide-int) - 64bitove bez orezani;
   false - deleni nulou nebo nepodporovany operator */
bool c_int_op (CmmKind kind, long long a, long long c, CmmType * ltype, CmmType * rtype, CmmType * result,
               bool wide, long long & v)
{
   switch (kind)   // x op= y jako x op y
   {
      case addAssignExpr: kind = addExpr; break;
      case subAssignExpr: kind = subExpr; break;
      case mulAssignExpr: kind = mulExpr; break;
      case divAssignExpr: kind = divExpr; break;
      case modAssignExpr: kind = modExpr; break;
      case shlAssignExpr: kind = shlExpr; break;
      case shrAssignExpr: kind = shrExpr; break;
      case andAssignExpr: kind = bitAndExpr; break;
      case orAssignExpr: kind = bitOrExpr; break;
      case xorAssignExpr: kind = bitXorExpr; break;
      default: break;
   }
   // bez znamenka (jako v C): deleni, porovnani podle obou operandu, posun podle leveho
   int lbits = 64, rbits = 64;
   bool luns = false, runs = false;
   int_type_info (ltype, lbits, luns);
   int_type_info (rtype, rbits, runs);
   bool uns = luns || runs;
   if (uns && ! wide)
   {
      // spolecny typ bez znamenka: sirka vetsiho operandu (int => unsigned)
      int w = lbits > rbits ? lbits : rbits;
      if (w < 32) w = 32;
      if (w < 64)
      {
         a = (long long) ((unsigned long long) a & 0xFFFFFFFFULL);
         c = (long long) ((unsigned long long) c & 0xFFFFFFFFULL);
      }
   }
   unsigned long long ua = (unsigned long long) a, uc = (unsigned long long) c;
   long long count = c & (! wide && lbits <= 32 ? 31 : 63);
   switch (kind)
   {
      case addExpr: v = a + c; break;
      case subExpr: v = a - c; break;
      case mulExpr: v = a * c; break;
      case divExpr: if (c == 0) return false; v = uns ? (long long) (ua / uc) : a / c; break;
      case modExpr: if (c == 0) return false; v = uns ? (long long) (ua % uc) : a % c; break;
      case shlExpr: v = a << count; break;
      case shrExpr: v = luns ? (long long) ((unsigned long long) a >> count) : a >> count; break;
      case ltExpr: v = uns ? ua < uc : a < c; break;
      case leExpr: v = uns ? ua <= uc : a <= c; break;
      case gtExpr: v = uns ? ua > uc : a > c; break;
      case geExpr: v = uns ? ua >= uc : a >= c; break;
      case eqExpr: v = a == c; break;
      case neExpr: v = a != c; break;
      case bitAndExpr: v = a & c; break;
      case bitOrExpr: v = a | c; break;
      case bitXorExpr: v = a ^ c; break;
      case logAndExpr: v = a && c; break;
      case logOrExpr: v = a || c; break;
      default: return false;
   }
   if (! wide && ! is_compare_kind (kind)) v = fit_const (v, result);   // preteceni int
   return true;
}

/* unarni -x, ~x, +x, !x jako v C (vysledek v rozsahu typu) */
long long c_int_unary (CmmKind kind, long long a, CmmType * type, bool wide)
{
   long long v = kind == plusExpr ? a : kind == minusExpr ? -a : kind == bitNotExpr ? ~a : !a;
   if (! wide && kind != logNotExpr) v = fit_const (v, type);   // ~0u, -x
   return v;
}

/* hodnota v rozsahu typu (registr, nacteni z pameti): int znamenkove, unsigned nulami */
long long c_int_fit (long long v, CmmType * type)
{
   return fit_const (v, type);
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

bool const_int_value (CmmExpr * expr, long long & v, ConstSizes * sizes)
{
   if (expr == nullptr) return false;
   if (is_real_type (expr->item_type)) return false;   // plovouci carka - za behu
   CmmKind kind = expr->kind;
   if (kind == intValue) { v = int_literal (expr->toIntValue ()->value); return true; }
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

/* --wide-int (cmm_main.cc): mezivysledky int 64bitove (generator x86-64) */
bool cmm_wide_int = false;
bool cmm_plain_containers = false;

/* ======================================================================

   Rozlozeni dat jako v C na x86-64 (generator pasm): char a bool 1 bajt, short 2,
   int, unsigned, vycet a float 4, long, long long, ukazatel a double 8; polozky
   tridy s prirozenym zarovnanim,
   velikost tridy zaokrouhlena na jeji zarovnani; [baze] [vptr, zavadi-li ho trida]
   [polozky]; std::string 8 (char *), Sequence 24 a Dictionary 40 (struktury cminirt),
   trida C++ (Qt) podle atributu size a align z pluginu gcc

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

/* kontejner podle typu: "Sequence", "Dictionary" nebo "" */
string c_cont_kind (CmmType * t)
{
   if (t == nullptr || t->toReferenceDeclarator () != nullptr) return "";
   if (CmmTemplateName * tn = t->toTemplateName ())
      if (is_container_name (get_simple_name (tn->left)))
         return get_simple_name (tn->left);
   t = strip_type (t);
   if (t == nullptr) return "";
   if (CmmClass * cls = t->toClass ())
      if (is_container_class (cls)) return cls->item_name;
   if (CmmTemplateName * tn = t->toTemplateName ())
      if (is_container_name (get_simple_name (tn->left)))
         return get_simple_name (tn->left);
   return "";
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
   if (c_cont_kind (type) != "") return align ? 8 : (c_cont_kind (type) == "Sequence" ? 24 : 40);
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
      if (is_string_class (cls)) return 8;   // cm_string (char *)
      if (is_container_class (cls)) return align ? 8 : (cls->item_name == "Sequence" ? 24 : 40);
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

/* [baze] [vptr] [polozky s prirozenym zarovnanim]; velikost na zarovnani tridy */
void c_class_layout (CmmClass * cls)
{
   cls = complete_class (cls);
   if (cls == nullptr || cls->layout_state != 0) return;
   cls->layout_state = 1;   // rekurze (ukazatel na sebe nevadi)
   cls->layout_size = 8;
   cls->layout_align = 8;
   cls->layout_vptr = -1;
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
   if (cls->members != nullptr)
      for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * decl = item->toSimpleDecl ())
            if (is_field (decl))
            {
               long a = c_decl_align (decl);
               off = round_up (off, a);
               decl->layout_offset = off;
               off += c_decl_size (decl);
               if (a > align) align = a;
            }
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
   return field->layout_offset;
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

   Retezce s pocitanim referenci (cminirt): prikaz, ktery muze vytvorit docasny
   retezec (vyraz typu std::string, prevod char * na string, deklarace retezce),
   ohranici generator znackou zasobniku (cm_tmp_mark / cm_tmp_end)

   ====================================================================== */

class StrTemps : public TreeIfc
{
public:
   bool found;
   StrTemps () : found (false) { }
   void add (string name, CmmBasic * value) override { visit (value); }
   void visit (CmmBasic * b)
   {
      if (b == nullptr || found) return;
      if (CmmExpr * e = b->toExpr ())
      {
         if (e->kind == sizeofExpr) return;
         if (is_string_type (e->item_type) || is_str_expr (e)) { found = true; return; }
      }
      if (CmmSimpleDecl * d = b->toSimpleDecl ())
      {
         if (d->body != nullptr) return;   // vnorena funkce, lambda - vlastni prikazy
         if (is_string_type (d->item_type)) { found = true; return; }
      }
      if (b->toCompoundStat () != nullptr) return;   // vnorene prikazy maji vlastni znacky
      b->subitems (this);
   }
};

bool str_temps (CmmBasic * node)
{
   StrTemps t;
   t.visit (node);
   return t.found;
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
   if (CmmReferenceDeclarator * r = t->toReferenceDeclarator ()) return tpl_type_text (r->type_from, top);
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
            s = tpl_type_text (sd->item_type != nullptr ? sd->item_type : sd->type_spec, false);
         if (s == "") return "";
         result = result + (any ? ", " : " ") + s;
         any = true;
      }
      return result + " >";
   }
   if (t->kind == simpleName || t->kind == compoundName)
   {
      CmmDecl * decl = t->toExpr ()->item_decl;
      if (decl != nullptr)
         if (CmmClass * cls = decl->toClass ())
            if (is_string_class (cls)) return "string";
      return get_name (t->toExpr ()->toName ());
   }
   if (CmmClass * cls = t->toClass ()) return is_string_class (cls) ? string ("string") : cls->item_name;
   if (CmmEnum * en = t->toEnum ()) return en->item_name;
   return "";
}

static CmmType * exc_expr_type (CmmExpr * e);   // typ vyrazu i bez item_type (oddil Vyjimky)

class TplCalls : public TreeIfc
{
public:
   string main_file;
   Sequence <string> * keys;
   Sequence <string> * values;
   void add (string name, CmmBasic * value) override { visit (value); }
   void visit (CmmBasic * b);
   void call (CmmCallExpr * c);
};

void TplCalls::visit (CmmBasic * b)
{
   if (b == nullptr) return;
   b->subitems (this);
   if (CmmSimpleDecl * d = b->toSimpleDecl ())
      if (d->body != nullptr) visit (d->body);
   if (CmmClass * cls = b->toClass ())
      if (cls->members != nullptr)
         for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
            visit (item);
   if (CmmCallExpr * c = b->toCallExpr ())
      call (c);
}

void TplCalls::call (CmmCallExpr * c)
{
   CmmSimpleName * name = c->left != nullptr ? c->left->toSimpleName () : nullptr;
   if (name == nullptr || name->item_decl == nullptr) return;
   if (name->item_decl->template_decl == nullptr) return;
   if (recallFileName (name->src_file) != main_file) return;

   /* typy argumentu (text); odvozeni proti parametrum sablony dela tpl_expand */
   string value = "";
   bool any = false;
   for (CmmItem * a = c->param_list != nullptr ? c->param_list->first : nullptr; a != nullptr; a = a->next)
   {
      string text = "";
      if (CmmExpr * e = a->toExpr ())
      {
         if (e->kind == stringValue) text = "const char *";
         else text = tpl_type_text (exc_expr_type (e), true);   // i p + 1, (x), -x
      }
      if (any) value = value + "\t";
      value = value + text;
      any = true;
   }
   keys->add (IntToStr (name->src_line) + ":" + IntToStr (name->src_col));
   values->add (value);
}

void tpl_deduce_calls (CmmItemSect * list, string main_file, Sequence <string> & keys, Sequence <string> & values)
{
   TplCalls t;
   t.main_file = main_file;
   t.keys = &keys;
   t.values = &values;
   for (CmmItem * item = list != nullptr ? list->first : nullptr; item != nullptr; item = item->next)
      t.visit (item);
}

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

static int tpl_punct_len (string text, int i)
{
   int len = text.length ();
   if (i + 2 < len)
   {
      string s3 = text.substr (i, 3);
      if (s3 == "->*" || s3 == "<<=" || s3 == "...") return 3;
   }
   if (i + 1 < len)
   {
      string s2 = text.substr (i, 2);
      if (s2 == "::" || s2 == "->" || s2 == "++" || s2 == "--" || s2 == "<<" || s2 == "<=" ||
          s2 == ">=" || s2 == "==" || s2 == "!=" || s2 == "&&" || s2 == "||" || s2 == "+=" ||
          s2 == "-=" || s2 == "*=" || s2 == "/=" || s2 == "%=" || s2 == "&=" || s2 == "|=" ||
          s2 == "^=" || s2 == ".*")
         return 2;
   }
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
         int n = tpl_punct_len (text, i);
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

class TplDef
{
public:
   string name;
   bool is_class;
   string keyword;               // class, struct
   Sequence <string> params;     // jmena parametru sablony
   Sequence <int> dfrom;         // implicitni argument: tokeny [dfrom, dto), dfrom < 0 => zadny
   Sequence <int> dto;
   Sequence <TplTok *> * ts;     // tokeny puvodniho textu
   int first;                    // deklarace za template <...>
   int last;                     // posledni token deklarace (vcetne)
   int body;                     // '{' tela funkce (prototyp instance = first .. body)
   Sequence <TplDef *> members;  // metody definovane mimo tridu: T Box <T>::get () { ... }
   TplDef () : is_class (false), ts (nullptr), first (0), last (0), body (-1) { }
};

class TplCtx
{
public:
   Sequence <string> names;   // parametry sablony
   Sequence <string> args;    // jejich hodnoty (text)
   string self_class;         // jmeno sablony tridy uvnitr jeji deklarace (Box => Box_int)
   string self_func;          // jmeno funkcni sablony uvnitr jeji deklarace
   string self_name;          // jmeno instance
};

/* Rozvinuti probiha v kolech nad celym textem hlavniho souboru:
   - deklarace sablon trid (i metod mimo tridu) se nahradi mezerami (radky zustanou),
     Box <int> => Box_int a pred deklaraci s prvnim pouzitim se vlozi (na stejny radek)
     class Box_int { ... };
   - f <args> (...) => f_args; instance funkce: prototyp pred deklaraci s pouzitim,
     definice na konci souboru
   - f (...) bez argumentu sablony: deklarace funkcnich sablon v textu zustanou, prvni
     pruchod (TplParser - parser a resolve_types) urci typy argumentu volani na danem
     radku a sloupci a dalsi kolo dosadi f_int; opakuje se, dokud se objevuji nova
     volani (i v instancich); v poslednim kole zmizi i deklarace funkcnich sablon */
class TplExpander
{
public:
   string text;                            // text aktualniho kola
   Sequence <TplTok *> * toks;
   Sequence <TplTok *> orig_toks;          // puvodni text (definice sablon)
   Sequence <TplTok *> prelude_toks;       // predehra (sablony z hlavicky, nevypisuji se)
   Sequence <TplTok *> round_toks;         // text dalsiho kola
   Dictionary <string, TplDef *> defs;     // jmeno => sablona tridy nebo funkce
   Sequence <int> rfrom;                   // tokeny deklaraci sablon (vynechaji se)
   Sequence <int> rto;
   Sequence <int> rkeep;                   // 1 => funkcni sablona (zustava do posledniho kola)
   Dictionary <string, string> calls;      // "radek:sloupec" => odvozene argumenty (oddelene \t)
   Dictionary <string, string> done;       // klic instance (Box<int>) => jmeno (Box_int)
   Sequence <string> active;               // rozpracovane instance
   Dictionary <string, bool> need_fwd;     // instance potrebuje deklaraci predem (class X;)
   Dictionary <string, string> inst_tpl;   // jmeno instance (Box_int) => sablona (Box)
   Dictionary <string, string> inst_args;  // jmeno instance => argumenty (oddelene \t)
   Sequence <string> inst_names;           // jmena instanci v poradi vzniku
   Dictionary <string, bool> * used;       // pouzite metody instanci ("Box_int::get"; nullptr => vsechny)
   string pending;                         // instance pro aktualni misto vlozeni
   string tail;                            // definice instanci funkci (konec souboru)
   int pending_refs;                       // volani funkcnich sablon bez odvozenych argumentu
   int applied;                            // pouzita odvozena volani v tomto kole
   TplTok * first_pending;
   string err;
   int err_line;
   int err_col;

   Sequence <int> e_pos;                   // upravy textu: [pos, end) => text
   Sequence <int> e_end;
   Sequence <string> e_text;

   TplExpander () : toks (nullptr), used (nullptr), pending_refs (0), applied (0), first_pending (nullptr), err_line (0), err_col (0) { }

   void fail (TplTok * t, string msg)
   {
      if (err != "") return;
      err = msg;
      if (t != nullptr && t->line > 0) { err_line = t->line; err_col = t->col; }
   }

   bool is (Sequence <TplTok *> * ts, int i, string s)
   {
      return i >= 0 && i < ts->size () && ts->get (i)->text == s && ts->get (i)->kind == 3;
   }

   bool is_word (int i, string s)
   {
      return i >= 0 && i < toks->size () && toks->get (i)->text == s && toks->get (i)->kind == 0;
   }

   /* ts [i] je '<' => index odpovidajiciho '>', -1 nenalezen */
   int match_angle (Sequence <TplTok *> * ts, int i, int limit)
   {
      int angle = 0;
      int paren = 0;
      for (int k = i; k < limit; k ++)
      {
         TplTok * t = ts->get (k);
         if (t->kind != 3) continue;
         string s = t->text;
         if (s == "(" || s == "[") paren ++;
         else if (s == ")" || s == "]") { paren --; if (paren < 0) return -1; }
         else if (paren == 0)
         {
            if (s == "<") angle ++;
            else if (s == ">") { angle --; if (angle == 0) return k; }
            else if (s == ";" || s == "{" || s == "}") return -1;
         }
      }
      return -1;
   }

   /* argumenty mezi '<' (lt) a '>' (gt) oddelene carkou */
   void split_args (Sequence <TplTok *> * ts, int lt, int gt, Sequence <int> & from, Sequence <int> & to)
   {
      int depth = 0;
      int start = lt + 1;
      for (int k = lt + 1; k < gt; k ++)
      {
         TplTok * t = ts->get (k);
         if (t->kind != 3) continue;
         string s = t->text;
         if (s == "<" || s == "(" || s == "[") depth ++;
         else if (s == ">" || s == ")" || s == "]") depth --;
         else if (s == "," && depth == 0)
         {
            from.add (start);
            to.add (k);
            start = k + 1;
         }
      }
      if (start < gt)
      {
         from.add (start);
         to.add (gt);
      }
   }

   string join (Sequence <string> & list, string sep)
   {
      string result = "";
      for (int i = 0; i < list.size (); i ++)
         result = result + (i > 0 ? sep : string ("")) + list.get (i);
      return result;
   }

   /* deklarace sablon na nejvyssi urovni; store_defs => i definice (prvni kolo) */
   void prescan (bool store_defs)
   {
      int depth = 0;
      int n = toks->size ();
      for (int i = 0; i < n && err == ""; i ++)
      {
         TplTok * t = toks->get (i);
         if (t->kind == 3 && t->text == "{") depth ++;
         else if (t->kind == 3 && t->text == "}") depth --;
         else if (t->kind == 0 && t->text == "template")
         {
            if (depth != 0) { fail (t, "template is supported only at file scope"); return; }
            if (! is (toks, i + 1, "<")) { fail (t, "explicit instantiation (template without <...>) is not supported"); return; }
            int gt = match_angle (toks, i + 1, n);
            if (gt < 0) { fail (t, "missing > in template parameter list"); return; }
            TplDef * def = new TplDef;
            def->ts = toks;
            Sequence <int> pf;
            Sequence <int> pt;
            split_args (toks, i + 1, gt, pf, pt);
            for (int k = 0; k < pf.size (); k ++)
            {
               int a = pf.get (k);
               int b = pt.get (k);
               int eq = -1;
               for (int m = a; m < b && eq < 0; m ++)
                  if (is (toks, m, "=")) eq = m;
               int name_end = eq >= 0 ? eq : b;
               string pname = "";
               for (int m = a; m < name_end; m ++)
                  if (toks->get (m)->kind == 0) pname = toks->get (m)->text;
               if (pname == "" || pname == "class" || pname == "typename") { fail (toks->get (a), "unnamed template parameter"); return; }
               def->params.add (pname);
               def->dfrom.add (eq >= 0 ? eq + 1 : -1);
               def->dto.add (b);
            }
            if (def->params.size () == 0) { fail (t, "explicit specialization (template <>) is not supported"); return; }

            /* konec deklarace: ';' nebo blok { ... } */
            int j = gt + 1;
            int end = -1;
            int paren = 0;
            for (int k = j; k < n && end < 0; k ++)
            {
               TplTok * u = toks->get (k);
               if (u->kind != 3) continue;
               if (u->text == "(") paren ++;
               else if (u->text == ")") paren --;
               else if (paren == 0 && u->text == ";") end = k;
               else if (paren == 0 && u->text == "{")
               {
                  def->body = k;
                  int level = 0;
                  for (int m = k; m < n && end < 0; m ++)
                  {
                     TplTok * w = toks->get (m);
                     if (w->kind != 3) continue;
                     if (w->text == "{") level ++;
                     else if (w->text == "}") { level --; if (level == 0) end = m; }
                  }
                  if (end < 0) { fail (u, "missing }"); return; }
                  if (is (toks, end + 1, ";")) end ++;
               }
            }
            if (end < 0) { fail (t, "unterminated template declaration"); return; }
            def->first = j;
            def->last = end;
            bool keep = false;

            if ((is_word (j, "class") || is_word (j, "struct")) && j + 1 < n && toks->get (j + 1)->kind == 0)
            {
               def->is_class = true;
               def->keyword = toks->get (j)->text;
               def->name = toks->get (j + 1)->text;
               if (is (toks, j + 2, "<")) { fail (toks->get (j + 1), "partial specialization is not supported"); return; }
               if (def->body >= 0 && store_defs)
               {
                  if (defs.contains (def->name)) { fail (toks->get (j + 1), "template " + def->name + " redefined"); return; }
                  defs.store (def->name, def);
               }
            }
            else
            {
               /* funkce nebo metoda sablony tridy definovana mimo tridu */
               int q = -1;
               for (int k = j; k < end && q < 0; k ++)
                  if (is (toks, k, "(")) q = k;
               if (q > j && toks->get (q - 1)->kind != 0 && is_word (q - 1, "operator") == false)
               {
                  bool op = false;
                  for (int k = j; k < q; k ++)
                     if (is_word (k, "operator")) op = true;
                  if (op)
                  {
                     // template <class T> QDataStream & operator>> (QDataStream &, QValueList <T> &)
                     // (Qt 2) - sablona operatoru se zatim vynecha (rozvinuti volani operatoru neumime)
                     rfrom.add (i);
                     rto.add (end);
                     rkeep.add (0);
                     i = end;
                     continue;
                  }
               }
               if (q <= j || toks->get (q - 1)->kind != 0) { fail (toks->get (j), "unsupported template declaration"); return; }
               TplDef * owner = nullptr;
               for (int k = j; k < q && owner == nullptr; k ++)
                  if (toks->get (k)->kind == 0 && defs.contains (toks->get (k)->text) && is (toks, k + 1, "<"))
                  {
                     TplDef * c = defs.get (toks->get (k)->text);
                     int g = match_angle (toks, k + 1, q);
                     if (c->is_class && g > 0 && is (toks, g + 1, "::")) owner = c;
                  }
               if (owner != nullptr)
               {
                  if (def->body >= 0 && store_defs) owner->members.add (def);
               }
               else
               {
                  keep = true;
                  def->name = toks->get (q - 1)->text;
                  if (def->body >= 0 && store_defs)
                  {
                     if (defs.contains (def->name)) { fail (toks->get (q - 1), "overloaded function templates (" + def->name + ") are not supported"); return; }
                     defs.store (def->name, def);
                  }
               }
            }
            rfrom.add (i);
            rto.add (end);
            rkeep.add (keep ? 1 : 0);
            i = end;
         }
      }
   }

   int param_index (TplCtx * ctx, string name)
   {
      for (int k = 0; k < ctx->names.size (); k ++)
         if (ctx->names.get (k) == name) return k;
      return -1;
   }

   /* text rozsahu tokenu: dosazeni parametru, instance sablon */
   string proc (Sequence <TplTok *> * ts, int from, int to, TplCtx * ctx)
   {
      string out = "";
      string last = "";
      for (int i = from; i < to && err == ""; i ++)
      {
         TplTok * t = ts->get (i);
         string piece = t->text;
         if (t->kind == 4 && t->text.substr (0, 5) == "#line") continue;   // predzpracovany text (cmm_main.cc preprocess_unit)
         if (t->kind == 4) { fail (t, "preprocessor directive inside template is not supported"); return ""; }
         if (t->kind == 0)
         {
            int k = ctx != nullptr ? param_index (ctx, t->text) : -1;
            if (k >= 0) piece = ctx->args.get (k);
            else if (t->text == "template") { fail (t, "nested template is not supported"); return ""; }
            else if (defs.contains (t->text))
            {
               int next = i;
               piece = reference (ts, i, to, ctx, next);
               i = next;
            }
         }
         if (out != "" && ! (t->glue && t->kind == 3 && piece.length () > 0 && piece [0] == '>' && last == ">"))
            out = out + " ";
         out = out + piece;
         last = piece;
      }
      return out;
   }

   /* ts [i] je jmeno sablony => jmeno instance, next = posledni zpracovany token */
   string reference (Sequence <TplTok *> * ts, int i, int to, TplCtx * ctx, int & next)
   {
      TplTok * t = ts->get (i);
      TplDef * def = defs.get (t->text);
      next = i;
      if (is (ts, i + 1, "<"))
      {
         int gt = match_angle (ts, i + 1, to);
         if (gt > 0)
         {
            Sequence <int> af;
            Sequence <int> at;
            split_args (ts, i + 1, gt, af, at);
            Sequence <string> args;
            for (int k = 0; k < af.size (); k ++)
               args.add (proc (ts, af.get (k), at.get (k), ctx));
            next = gt;
            return instantiate (def, args, t);
         }
      }
      if (ctx != nullptr && def->is_class && ctx->self_class == t->text) return ctx->self_name;
      if (! def->is_class)
      {
         if (ctx != nullptr && ctx->self_func == t->text) return ctx->self_name;   // rekurze
         string key = IntToStr (t->line) + ":" + IntToStr (t->col);
         if (ctx == nullptr && t->line > 0 && calls.contains (key))
         {
            Sequence <string> args;
            deduce (def, calls.get (key), args);
            applied ++;
            return instantiate (def, args, t);
         }
         /* argumenty urci prvni pruchod nad textem dalsiho kola */
         pending_refs ++;
         if (first_pending == nullptr && ctx == nullptr) first_pending = t;
      }
      return t->text;
   }

   /* text => casti oddelene \t */
   void split_tabs (string rec, Sequence <string> & result)
   {
      int start = 0;
      for (int k = 0; k <= (int) rec.length (); k ++)
         if (k == (int) rec.length () || rec [k] == '\t')
         {
            result.add (rec.substr (start, k - start));
            start = k + 1;
         }
   }

   bool ends_with_ptr (string a)
   {
      int n = a.length ();
      return n >= 2 && a.substr (n - 2) == " *";
   }

   bool starts_with_const (string a)
   {
      return a.length () > 6 && a.substr (0, 6) == "const ";
   }

   /* typ parametru (texty tokenu) proti typu argumentu (text z prvniho pruchodu) */
   void unify (TplDef * def, Sequence <string> & p, int from, int to, string arg, Dictionary <string, string> & bind)
   {
      bool pc = false;
      while (from < to && (p.get (from) == "const" || p.get (from) == "volatile")) { pc = true; from ++; }
      while (to > from && (p.get (to - 1) == "&" || p.get (to - 1) == "&&" || p.get (to - 1) == "const")) to --;
      if (from >= to || arg == "") return;
      string head = p.get (from);
      int params = def->params.size ();
      bool is_param = false;
      for (int k = 0; k < params; k ++)
         if (def->params.get (k) == head) is_param = true;

      int g = from;   // posledni token pred hvezdickami
      if (! is_param && defs.contains (head) && from + 1 < to && p.get (from + 1) == "<")
      {
         int depth = 0;
         for (int k = from + 1; k < to; k ++)
         {
            if (p.get (k) == "<") depth ++;
            else if (p.get (k) == ">") { depth --; if (depth == 0) { g = k; break; } }
         }
         if (g == from) return;
      }
      else if (! is_param) return;

      string a = arg;
      for (int k = g + 1; k < to; k ++)
      {
         if (p.get (k) != "*" || ! ends_with_ptr (a)) return;
         a = a.substr (0, a.length () - 2);
      }
      if (pc && starts_with_const (a)) a = a.substr (6);
      else if (g + 1 == to && starts_with_const (a) && ! ends_with_ptr (a)) a = a.substr (6);   // const T hodnotou

      if (is_param)
      {
         if (! bind.contains (head)) bind.store (head, a);
         return;
      }
      /* Box <T> proti instanci Box_int */
      if (! inst_tpl.contains (a) || inst_tpl.get (a) != head) return;
      Sequence <string> iargs;
      split_tabs (inst_args.get (a), iargs);
      int depth = 0;
      int start = from + 2;
      int inx = 0;
      for (int k = from + 2; k <= g; k ++)
      {
         string s = p.get (k);
         if (k == g || (s == "," && depth == 0))
         {
            if (inx < iargs.size ()) unify (def, p, start, k, iargs.get (inx), bind);
            inx ++;
            start = k + 1;
         }
         else if (s == "<" || s == "(") depth ++;
         else if (s == ">" || s == ")") depth --;
      }
   }

   /* argumenty funkcni sablony z typu argumentu volani */
   void deduce (TplDef * def, string rec, Sequence <string> & result)
   {
      Sequence <string> types;
      split_tabs (rec, types);
      Sequence <TplTok *> * ts = def->ts;
      int q = -1;
      for (int k = def->first; k < def->body && q < 0; k ++)
         if (is (ts, k, "(")) q = k;
      Dictionary <string, string> bind;
      if (q >= 0)
      {
         /* parametry funkce: tokeny mezi ( ) oddelene carkou, bez jmena a implicitni hodnoty */
         int depth = 0;
         int start = q + 1;
         int inx = 0;
         for (int k = q + 1; k < def->body; k ++)
         {
            TplTok * t = ts->get (k);
            bool close = t->kind == 3 && t->text == ")" && depth == 0;
            if (close || (t->kind == 3 && t->text == "," && depth == 0))
            {
               Sequence <string> p;
               bool is_name = false;
               for (int m = start; m < k; m ++)
               {
                  if (is (ts, m, "=")) break;
                  p.add (ts->get (m)->text);
               }
               /* jmeno parametru na konci (ne parametr sablony, ne jediny token) */
               if (p.size () >= 2)
               {
                  TplTok * last = ts->get (start + p.size () - 1);
                  is_name = last->kind == 0 && param_name_ok (def, last->text);
               }
               int len = is_name ? p.size () - 1 : p.size ();
               if (inx < types.size ()) unify (def, p, 0, len, types.get (inx), bind);
               inx ++;
               start = k + 1;
               if (close) break;
            }
            else if (t->kind == 3 && (t->text == "(" || t->text == "<" || t->text == "[")) depth ++;
            else if (t->kind == 3 && (t->text == ")" || t->text == ">" || t->text == "]")) depth --;
         }
      }
      for (int k = 0; k < def->params.size (); k ++)
      {
         string pn = def->params.get (k);
         string a = bind.contains (pn) ? bind.get (pn) : string ("");
         if (a != "")
         {
            Sequence <TplTok *> sub;
            tpl_lex (a, sub, false);
            a = proc (&sub, 0, sub.size (), nullptr);
         }
         result.add (a);
      }
   }

   bool param_name_ok (TplDef * def, string name)
   {
      for (int k = 0; k < def->params.size (); k ++)
         if (def->params.get (k) == name) return false;
      if (defs.contains (name)) return false;
      return name != "const" && name != "int" && name != "char" && name != "long" && name != "short" &&
             name != "double" && name != "float" && name != "unsigned" && name != "signed" && name != "bool";
   }

   string instantiate (TplDef * def, Sequence <string> & given, TplTok * where)
   {
      if (given.size () > def->params.size ()) { fail (where, "too many template arguments for " + def->name); return def->name; }
      Sequence <string> args;
      TplCtx dctx;
      for (int k = 0; k < def->params.size (); k ++)
      {
         string a = k < given.size () ? given.get (k) : string ("");
         if (a == "")
         {
            if (def->dfrom.get (k) < 0)
            {
               fail (where, "cannot deduce template argument " + def->params.get (k) + " of " + def->name);
               return def->name;
            }
            a = proc (def->ts, def->dfrom.get (k), def->dto.get (k), &dctx);
         }
         args.add (a);
         dctx.names.add (def->params.get (k));
         dctx.args.add (a);
      }
      string key = def->name + "<" + join (args, ",") + ">";
      if (done.contains (key))
      {
         if (active.contains (key) && active.last () != key) need_fwd.store (key, true);
         return done.get (key);
      }
      if (done.size () > 1000) { fail (where, "too many template instances (recursive template?)"); return def->name; }
      string mangled = def->name;
      for (int k = 0; k < args.size (); k ++)
         mangled = mangled + "_" + tpl_mangle (args.get (k));
      done.store (key, mangled);
      inst_tpl.store (mangled, def->name);
      inst_names.add (mangled);
      inst_args.store (mangled, join (args, "\t"));
      active.push (key);
      int mark = pending.length ();

      TplCtx ctx;
      for (int k = 0; k < args.size (); k ++)
      {
         ctx.names.add (def->params.get (k));
         ctx.args.add (args.get (k));
      }
      if (def->is_class) ctx.self_class = def->name;
      else ctx.self_func = def->name;
      ctx.self_name = mangled;

      if (! def->is_class)
      {
         /* prototyp na misto pouziti, definice na konec souboru */
         string proto = proc (def->ts, def->first, def->body, &ctx);
         pending = pending + proto + " ; ";
         string body = proc (def->ts, def->first, def->last + 1, &ctx);
         tail = tail + body + " ";
         active.pop ();
         return mangled;
      }

      string body = class_text (def, &ctx, mangled);
      for (int m = 0; m < def->members.size (); m ++)
      {
         TplDef * md = def->members.get (m);
         if (! method_used (mangled, member_name (md))) continue;
         TplCtx mctx;
         for (int k = 0; k < md->params.size () && k < args.size (); k ++)
         {
            mctx.names.add (md->params.get (k));
            mctx.args.add (args.get (k));
         }
         mctx.self_class = def->name;
         mctx.self_name = mangled;
         body = body + " " + proc (md->ts, md->first, md->last + 1, &mctx);
      }
      active.pop ();
      if (need_fwd.contains (key))
         pending = pending.substr (0, mark) + def->keyword + " " + mangled + " ; " + pending.substr (mark);
      pending = pending + body + " ";
      return mangled;
   }

   /* metoda instance se generuje (pouzita nebo neni znamo, co je pouzite) */
   bool method_used (string inst, string method)
   {
      if (used == nullptr || method == "") return true;
      return used->contains (inst + "::" + method);
   }

   /* jmeno metody definovane mimo tridu (T Box <T>::get () { ... }) */
   string member_name (TplDef * md)
   {
      Sequence <TplTok *> * ts = md->ts;
      for (int k = md->first; k < md->body && k < md->last; k ++)
         if (is (ts, k, "(") && k > md->first && ts->get (k - 1)->kind == 0)
         {
            if (is (ts, k - 2, "~")) return "";              // destruktor
            if (is (ts, k - 2, "operator") || (k >= 2 && ts->get (k - 2)->text == "operator")) return "";
            return ts->get (k - 1)->text;
         }
      return "";
   }

   /* deklarace tridy instance; nepouzite metody s telem ve tride jen jako prototyp
      (C++ generuje jen pouzite metody - telo nemusi jit prelozit pro kazdy argument) */
   string class_text (TplDef * def, TplCtx * ctx, string mangled)
   {
      Sequence <TplTok *> * ts = def->ts;
      if (used == nullptr) return proc (ts, def->first, def->last + 1, ctx);
      int open = -1;
      for (int k = def->first; k <= def->last && open < 0; k ++)
         if (is (ts, k, "{")) open = k;
      if (open < 0) return proc (ts, def->first, def->last + 1, ctx);
      string out = "";
      int cur = def->first;
      int depth = 0;
      int decl = open + 1;   // zacatek clenske deklarace
      for (int k = open; k <= def->last && err == ""; k ++)
      {
         TplTok * t = ts->get (k);
         if (t->kind != 3) continue;
         string x = t->text;
         if (x == "{" || x == "(" || x == "[")
         {
            if (x == "{" && depth == 1)
            {
               /* telo clenske funkce: jmeno ( ... ) [const ...] { */
               int close = -1;
               string name = "";
               bool keep = false;
               for (int m = decl; m < k; m ++)
               {
                  TplTok * u = ts->get (m);
                  if (u->kind == 0 && (u->text == "virtual" || u->text == "override" || u->text == "operator")) keep = true;
                  if (is (ts, m, "~")) keep = true;
                  if (close < 0 && is (ts, m, "(") && m > decl && ts->get (m - 1)->kind == 0)
                  {
                     name = ts->get (m - 1)->text;
                     int level = 0;
                     for (int q = m; q < k && close < 0; q ++)
                     {
                        if (is (ts, q, "(")) level ++;
                        else if (is (ts, q, ")")) { level --; if (level == 0) close = q; }
                     }
                  }
               }
               if (name == def->name) keep = true;   // konstruktor
               int end = k;
               int level = 0;
               for (int q = k; q <= def->last; q ++)
               {
                  if (is (ts, q, "{")) level ++;
                  else if (is (ts, q, "}")) { level --; if (level == 0) { end = q; break; } }
               }
               if (close > 0 && name != "" && ! keep && ! method_used (mangled, name))
               {
                  /* prototyp: tokeny do ) a kvalifikatory (const), bez tela */
                  int proto_end = k;
                  for (int q = close + 1; q < k; q ++)
                     if (is (ts, q, ":") || is (ts, q, "=")) { proto_end = q; break; }
                  out = out + (out != "" ? " " : "") + proc (ts, cur, proto_end, ctx) + " ;";
                  cur = end + 1;
               }
               k = end;
               decl = end + 1;
               continue;
            }
            depth ++;
         }
         else if (x == "}" || x == ")" || x == "]") depth --;
         else if (x == ";" && depth == 1) decl = k + 1;
         else if (x == ":" && depth == 1 && k > 0 && ts->get (k - 1)->kind == 0 &&
                  (ts->get (k - 1)->text == "public" || ts->get (k - 1)->text == "private" ||
                   ts->get (k - 1)->text == "protected"))
            decl = k + 1;   // public: (ne inicializacni seznam konstruktoru)
      }
      if (cur <= def->last) out = out + (out != "" ? " " : "") + proc (ts, cur, def->last + 1, ctx);
      return out;
   }

   void edit (int pos, int end, string value)
   {
      e_pos.add (pos);
      e_end.add (end);
      e_text.add (value);
   }

   string spaces (int n)
   {
      string result = "";
      while (n >= 16) { result = result + "                "; n -= 16; }
      while (n > 0) { result = result + " "; n --; }
      return result;
   }

   /* deklarace sablony => mezery (radky zustanou) */
   string blank (int pos, int end)
   {
      string result = "";
      int start = pos;
      for (int k = pos; k < end; k ++)
         if (text [k] == '\n')
         {
            if (k > start) result = result + spaces (k - start);
            result = result + "\n";
            start = k + 1;
         }
      if (end > start) result = result + spaces (end - start);
      return result;
   }

   void blank_range (int r)
   {
      int a = toks->get (rfrom.get (r))->pos;
      int b = toks->get (rto.get (r))->end;
      edit (a, b, blank (a, b));
   }

   /* jedno kolo nad textem value */
   void round (string value, Sequence <TplTok *> * value_toks, bool first_round)
   {
      text = value;
      toks = value_toks;
      rfrom.clear ();
      rto.clear ();
      rkeep.clear ();
      e_pos.clear ();
      e_end.clear ();
      e_text.clear ();
      tail = "";
      pending_refs = 0;
      applied = 0;
      first_pending = nullptr;
      prescan (first_round);
      if (err != "") return;

      int n = toks->size ();
      int depth = 0;
      int decl_start = 0;
      int r = 0;
      for (int i = 0; i < n && err == ""; i ++)
      {
         if (r < rfrom.size () && i == rfrom.get (r))
         {
            if (rkeep.get (r) == 0) blank_range (r);
            i = rto.get (r);
            decl_start = i + 1;
            r ++;
            continue;
         }
         TplTok * t = toks->get (i);
         if (t->kind == 4) { if (depth == 0) decl_start = i + 1; continue; }
         if (t->kind == 3)
         {
            if (t->text == "{") depth ++;
            else if (t->text == "}") { depth --; if (depth == 0) decl_start = i + 1; }
            else if (t->text == ";" && depth == 0) decl_start = i + 1;
            continue;
         }
         if (t->kind == 0 && defs.contains (t->text))
         {
            pending = "";
            int next = i;
            TplDef * used_def = defs.get (t->text);
            string name = reference (toks, i, n, nullptr, next);
            if (pending != "")
            {
               if (used_def != nullptr && used_def->is_class && used_def->ts == toks && used_def->last > i &&
                   used_def->last < n)
               {
                  // sablona tridy definovana az za pouzitim (Qt 2: template <class T> class QList;
                  // v qapplication.h, definice v qlist.h pozdeji) - zde jen dopredna deklarace,
                  // instance za definici sablony
                  edit (toks->get (decl_start)->pos, toks->get (decl_start)->pos, "class " + name + " ; ");
                  int after = toks->get (used_def->last)->end;
                  edit (after, after, " " + pending);
               }
               else
                  edit (toks->get (decl_start)->pos, toks->get (decl_start)->pos, pending);
            }
            if (next != i || name != t->text) edit (t->pos, toks->get (next)->end, name);
            i = next;
         }
      }
      /* posledni kolo: pryc i deklarace funkcnich sablon */
      if (pending_refs == 0)
         for (int k = 0; k < rfrom.size (); k ++)
            if (rkeep.get (k) != 0) blank_range (k);
   }

   string result ()
   {
      /* upravy podle pozice (stabilne; vlozeni pred nahrazenim na stejne pozici) */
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
            bool swap = e_pos.get (a) > e_pos.get (b) ||
                        (e_pos.get (a) == e_pos.get (b) && e_end.get (a) > e_pos.get (a) && e_end.get (b) == e_pos.get (b));
            if (! swap) break;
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
      if (tail != "") out = out + " " + tail;
      return out;
   }
};

/* true => hlavni soubor obsahuje deklaraci sablony */
bool tpl_check (string text)
{
   if (text.find ("template") == string::npos) return false;
   Sequence <TplTok *> toks;
   tpl_lex (text, toks, true);
   for (int i = 0; i < toks.size (); i ++)
      if (toks.get (i)->kind == 0 && toks.get (i)->text == "template") return true;
   return false;
}

/* jedno cele rozvinuti (kola az do odvozeni vsech volani); used - pouzite metody;
   prelude - text se sablonami, ktere se zaregistruji, ale nevypisou (--plain-containers:
   lib/cmm-containers.h) */
static string tpl_expand_all (TplExpander & x, string text, TplParser * parser, string prelude)
{
   if (prelude != "")
   {
      tpl_lex (prelude, x.prelude_toks, false);
      x.text = prelude;
      x.toks = &x.prelude_toks;
      x.prescan (true);
      x.rfrom.clear ();
      x.rto.clear ();
      x.rkeep.clear ();
   }
   tpl_lex (text, x.orig_toks, true);
   x.round (text, &x.orig_toks, true);
   string out = text;
   for (int count = 0; x.err == "" && count < 20; count ++)
   {
      out = x.result ();
      if (x.pending_refs == 0) break;
      if (count > 0 && x.applied == 0)
      {
         x.fail (x.first_pending, "cannot deduce template arguments of " +
                 (x.first_pending != nullptr ? x.first_pending->text : string ("function template")));
         break;
      }
      Sequence <string> keys;
      Sequence <string> values;
      parser->deduce (out, keys, values);
      x.calls.clear ();
      for (int k = 0; k < keys.size (); k ++)
         x.calls.store (keys.get (k), values.get (k));
      x.round_toks.clear ();
      tpl_lex (out, x.round_toks, true);
      x.round (out, &x.round_toks, false);
   }
   if (x.err == "" && x.pending_refs != 0) x.fail (x.first_pending, "too many template expansion rounds");
   return out;
}

string tpl_expand (string text, TplParser * parser, string & err, int & err_line, int & err_col, string prelude)
{
   TplExpander x;
   string out = tpl_expand_all (x, text, parser, prelude);
   /* instance trid: prvni pruchod nad vysledkem urci pouzite metody a rozvinuti se
      zopakuje bez tel nepouzitych metod (CMM_ALL_METHODS=1 - vsechny metody) */
   if (x.err == "" && getenv ("CMM_ALL_METHODS") == nullptr)
   {
      Sequence <string> classes;
      for (int k = 0; k < x.inst_names.size (); k ++)
      {
         string name = x.inst_names.get (k);
         if (x.defs.contains (x.inst_tpl.get (name)) && x.defs.get (x.inst_tpl.get (name))->is_class)
            classes.add (name);
      }
      if (classes.size () > 0)
      {
         Sequence <string> list;
         parser->used_methods (out, classes, list);
         Dictionary <string, bool> used;
         for (int k = 0; k < list.size (); k ++) used.store (list.get (k), true);
         TplExpander y;
         y.used = &used;
         string out2 = tpl_expand_all (y, text, parser, prelude);
         if (y.err == "") out = out2;
         else
         {
            x.err = y.err;
            x.err_line = y.err_line;
            x.err_col = y.err_col;
         }
      }
   }
   err = x.err;
   err_line = x.err_line;
   err_col = x.err_col;
   return out;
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

   Uklid (2026-11-15, README kap. 94): lokalni promenna s destruktorem (trida, retezec,
   kontejner hodnotou) primo v bloku { } - zbytek bloku je blok uklidu (cm_try_push (""));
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
      bool drop = e->kind != stringValue && is_string_type (et);
      string names = "|";
      if (cls != nullptr && ! is_string_class (cls))
      {
         drop = needs_dtor (cls);
         for (int guard = 0; cls != nullptr && guard < 50; guard ++)
         {
            names = names + cls->item_name + "|";
            cls = base_class (cls);
         }
      }
      else
      {
         if (cls != nullptr) drop = true;   // std::string
         names = names + exc_norm (type) + "|";
      }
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

/* lokalni promenna, kterou je pri vyjimce treba uklidit (destruktor, retezec, kontejner
   hodnotou); str => retezec (cm_exc_keep: hodnota v pameti i po longjmp) */
static bool exc_needs_cleanup (CmmSimpleDecl * d, bool & str)
{
   str = false;
   if (d == nullptr || d->body != nullptr || is_func_decl (d) || is_static_decl (d)) return false;
   if (is_ref_decl (d) || decl_has_pointer (d)) return false;
   bool ptr;
   if (cont_of_decl (d, ptr) != nullptr) return ! ptr;
   CmmType * t = d->item_type;
   if (t == nullptr) return false;
   if (is_string_type (t))
   {
      if (strip_ref (t)->toArrayDeclarator () != nullptr) return false;   // pole retezcu generatory neuvolnuji
      str = true;
      return true;
   }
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
   bool ptr;
   if (! ref && (class_of_type (base) != nullptr && ! is_string_type (base))) return "";
   if (cont_of_decl (func, ptr) != nullptr && ! ptr && ! ref) return "";
   string text = tpl_type_text (base, ! ref);
   if (text == "" || text == "void" || text.find ('(') != string::npos) return "";
   return ref ? text + " &" : text;
}

/* deklarace v bloku { } s promennou k uklidu: "radek:sloupec" (typ) => jmena retezcu;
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
         string names = "";
         for (CmmSimpleDecl * v = d; v != nullptr; )
         {
            bool str;
            if (exc_needs_cleanup (v, str))
            {
               need = true;
               if (str) names = names + (names != "" ? " " : "") + v->item_name;
            }
            /* int a, b; - dalsi deklaratory */
            CmmItem * next = nullptr;
            if (v == d && d->continue_block != nullptr) next = d->continue_block->first;
            else if (v != d) next = v->next;
            v = next != nullptr ? next->toSimpleDecl () : nullptr;
         }
         if (! need) continue;
         CmmBasic * at = d->type_spec != nullptr ? (CmmBasic *) d->type_spec : (CmmBasic *) d;
         keys->add (IntToStr (at->src_line) + ":" + IntToStr (at->src_col));
         values->add (names);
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

class ExcLower
{
public:
   string text;
   Sequence <TplTok *> toks;
   Dictionary <string, string> throws;   // "radek:sloupec" => typ \t |jmena| \t drop
   Dictionary <string, string> pads;     // "radek:sloupec" => promenne k uklidu (jmena retezcu)
   Dictionary <string, string> rets;     // "R radek:sloupec" => typ vysledku funkce (return x;)
   Dictionary <string, string> drops;    // typ => cm_exc_drop_N
   Sequence <int> e_pos;
   Sequence <int> e_end;
   Sequence <int> e_rank;
   Sequence <string> e_text;
   Sequence <int> r_kind;                // oblasti: 0 telo try / uklid, 1 cyklus, 2 switch,
   Sequence <int> r_end;                 //          3 obsluha catch, 4 telo lambda
   Sequence <int> r_start;
   Dictionary <string, bool> do_while;   // index tokenu while za telem do
   Dictionary <string, int> skip;        // catch (...) => index '{' obsluhy
   Dictionary <string, int> hnd_body;    // index tokenu za '{' obsluhy => index '}'
   string err;
   int err_line;
   int err_col;
   int serial;
   int cur;                              // zpracovavany token (run)
   bool structure;                       // 1. faze: try, catch, uklid, return, break, continue
   bool throw_stat;                      // 2. faze: throw (typy z prvniho pruchodu)

   ExcLower () : err_line (0), err_col (0), serial (0), cur (0), structure (true), throw_stat (false) { }

   void fail (TplTok * t, string msg)
   {
      if (err != "") return;
      err = msg;
      if (t != nullptr) { err_line = t->line; err_col = t->col; }
   }

   bool is (int i, string s)
   {
      return i >= 0 && i < toks.size () && toks.get (i)->text == s && toks.get (i)->kind != 2;
   }

   int match (int i, string open, string close)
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
   void region (int kind, int end)
   {
      r_kind.push (kind);
      r_end.push (end);
      r_start.push (cur);
   }

   /* goto do navesti mimo vnitrni blok try / obsluhu / uklid */
   bool goto_leaves (int i)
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
   int stmt_end (int k)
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

   void edit (int pos, int end, string value, int rank = 0)
   {
      e_pos.add (pos);
      e_end.add (end);
      e_rank.add (rank);
      e_text.add (value);
   }

   void replace (int i, string value)
   {
      edit (toks.get (i)->pos, toks.get (i)->end, value);
   }

   /* kod pred return (value - s hodnotou), break, continue: konec bloku try a obsluh od
      vnitrni oblasti az po cyklus (loops) / switch (switches) / telo funkce */
   string leave_code (bool loops, bool switches, bool value)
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
   void leave (int i, string code)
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

   void handler (int c, int & last, string & catches)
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
   void pad (int i, string strings)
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
      string keep = "";
      Sequence <TplTok *> names;
      tpl_lex (strings, names, false);
      for (int k = 0; k < names.size (); k ++)
         keep = keep + "cm_exc_keep ( & " + names.get (k)->text + " ) ; ";
      edit (toks.get (s)->pos, toks.get (s)->pos, "{ int " + u + " = 0 ; { ");
      edit (toks.get (e)->end, toks.get (e)->end, " " + keep + "if ( _setjmp ( cm_try_push ( \"\" ) ) == 0 ) {", EXC_AFTER);
      edit (toks.get (b)->pos, toks.get (b)->pos,
            "cm_try_pop ( ) ; } else " + u + " = 1 ; } if ( " + u + " ) cm_exc_resume ( ) ; } ", - serial);
      region (0, b - 1);
   }

   /* [ zachyceni ] (parametry) { telo } - return v tele nepatri k okolni funkci */
   int lambda_body (int i)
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

   void run ()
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
         if (pads.contains (at)) pad (i, pads.get (at));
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
   int item_start (int i)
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
   string drop_func (int i, string type)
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

   void lower_throw (int i)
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

   string result ()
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
};

/* ======================================================================

   Range-for nad tridou se size () a operator [] (2026-11-15, README kap. 99 - napr.
   Sequence <T> z lib/cmm-containers.h pri --plain-containers):

      for (DECL : EXPR) BODY
      =>  { T & cm_r1 = EXPR; for (int cm_i1 = 0; cm_i1 < cm_r1 . size (); cm_i1 ++)
            { DECL = cm_r1 [cm_i1]; BODY } }

   Typ EXPR urci prvni pruchod (range_fors - parser a resolve_types).

   ====================================================================== */

static bool range_class_ok (CmmClass * cls)
{
   if (cls == nullptr || cls->members == nullptr || is_cpp_class (cls)) return false;
   bool size = false;
   bool index = false;
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * d = item->toSimpleDecl ())
      {
         if (d->item_name == "size") size = true;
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
   if (text.find ("for") == string::npos) return false;
   Sequence <TplTok *> toks;
   tpl_lex (text, toks, true);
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
   Sequence <string> keys;
   Sequence <string> values;
   parser->range_fors (text, keys, values);
   if (keys.size () == 0) return text;
   ExcLower x;   // tokeny, stmt_end, upravy textu
   x.text = text;
   tpl_lex (text, x.toks, true);
   Dictionary <string, string> fors;
   for (int k = 0; k < keys.size (); k ++) fors.store (keys.get (k), values.get (k));
   int serial = 0;
   for (int i = 0; i < x.toks.size (); i ++)
   {
      TplTok * t = x.toks.get (i);
      string key = IntToStr (t->line) + ":" + IntToStr (t->col);
      if (t->kind != 0 || t->text != "for" || ! fors.contains (key) || ! x.is (i + 1, "(")) continue;
      int close = x.match (i + 1, "(", ")");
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
      if (colon < 0) continue;
      int body_end = x.stmt_end (close + 1);
      serial ++;
      string r = "cm_r" + IntToStr (serial);
      string n = "cm_i" + IntToStr (serial);
      string decl = text.substr (x.toks.get (i + 2)->pos, x.toks.get (colon - 1)->end - x.toks.get (i + 2)->pos);
      string expr = text.substr (x.toks.get (colon + 1)->pos, x.toks.get (close - 1)->end - x.toks.get (colon + 1)->pos);
      x.edit (t->pos, x.toks.get (close)->end,
              "{ " + fors.get (key) + " & " + r + " = " + expr + " ; for ( int " + n + " = 0 ; " + n + " < " + r +
              " . size ( ) ; " + n + " ++ ) { " + decl + " = " + r + " [ " + n + " ] ;");
      TplTok * be = x.toks.get (body_end);
      x.edit (be->end, be->end, " } }");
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
      parser->throw_types (out, keys, values);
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

class ClsLower
{
public:
   string text;
   string main_file;
   Sequence <TplTok *> toks;
   Dictionary <string, int> tok_at;     // "radek:sloupec" => index tokenu
   Sequence <ClsInfo *> infos;
   Sequence <CmmSimpleDecl *> m_decl;   // metoda ve tride
   Sequence <CmmSimpleDecl *> m_def;    // jeji definice (telo ve tride nebo T::f mimo)
   Sequence <ClsInfo *> m_cls;
   CmmItemSect * tree;
   bool emit;                           // false: jen zjisteni, ktere tridy nelze prevest
   int serial;
   string err;
   int err_line;
   int err_col;

   /* upravy textu: nahrazeni [pos, end) */
   Sequence <int> e_pos;
   Sequence <int> e_end;
   Sequence <int> e_rank;
   Sequence <string> e_text;
   Sequence <int> e_order;
   bool e_dirty;

   /* kontext pruchodu */
   ClsInfo * cur_cls;          // metoda prevadene tridy (cm_this)
   CmmSimpleDecl * cur_func;   // definice funkce
   CmmSimpleDecl * cur_mdecl;  // deklarace metody ve tride
   CmmCompoundStat * cur_body;
   bool cur_main;
   int lambda_depth;
   CmmBasic * callee;          // left volani, ktere zpracovava call
   CmmBasic * skip_call;       // T (a) v inicializaci deklarace
   Sequence <int> sc_kind;     // 0 blok, 1 cyklus, 2 switch, 3 funkce
   Sequence <string> sc_code;  // destruktory bloku (nejnovejsi prvni)
   Sequence <string> sc_cls;   // jmena trid s destruktorem v bloku (|A|B|)

   /* globalni a staticke objekty */
   string g_init;              // telo cm_globals_ctor
   int reg_count;              // pocet mist registru destruktoru
   string reg_size;            // velikost registru (text)
   bool has_main;
   int main_idx;                 // cislo hlavniho souboru (src_file) - pred konstruktorem,
                                 // cmm nepozna clena deklarovaneho az za nim
   string param_dtors;           // destruktory parametru hodnotou (telo funkce)
   string param_prologue;        // vptr parametru hodnotou

   ClsLower () : tree (nullptr), emit (false), serial (0), err_line (0), err_col (0), e_dirty (true),
                 cur_cls (nullptr), cur_func (nullptr), cur_mdecl (nullptr), cur_body (nullptr), cur_main (false),
                 lambda_depth (0), callee (nullptr), skip_call (nullptr), reg_count (0), reg_size ("0"), has_main (false) { main_idx = -1; }

   /* --- tokeny --- */

   bool is (int i, string s)
   {
      return i >= 0 && i < toks.size () && toks.get (i)->text == s && toks.get (i)->kind != 2;
   }

   int match (int i)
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

   bool in_main (CmmBasic * b)
   {
      return b != nullptr && b->src_line > 0 && recallFileName (b->src_file) == main_file;
   }

   int tok (CmmBasic * b)
   {
      if (! in_main (b)) return -1;
      string key = IntToStr (b->src_line) + ":" + IntToStr (b->src_col);
      if (! tok_at.contains (key)) return -1;
      return tok_at.get (key);
   }

   int first_tok (CmmBasic * b)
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
   int expr_end (int k)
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
   int semi_after (int k)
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

   string tok_text (int a, int b)   // tokeny [a, b] oddelene mezerou
   {
      string result = "";
      for (int k = a; k <= b && k < toks.size (); k ++)
         result = result + (result != "" ? " " : "") + toks.get (k)->text;
      return result;
   }

   /* --- upravy --- */

   void edit (int pos, int end, string value, int rank)
   {
      e_pos.add (pos);
      e_end.add (end);
      e_rank.add (rank);
      e_text.add (value);
      e_dirty = true;
   }

   void before (int t, string s, int depth) { if (emit) edit (toks.get (t)->pos, toks.get (t)->pos, s, -100000 + depth); }
   void after (int t, string s, int depth) { if (emit) edit (toks.get (t)->end, toks.get (t)->end, s, -1000000 - depth); }
   void repl (int a, int b, string s) { if (emit) edit (toks.get (a)->pos, toks.get (b)->end, s, 0); }

   bool e_less (int a, int b)
   {
      return e_pos.get (a) < e_pos.get (b) || (e_pos.get (a) == e_pos.get (b) && e_rank.get (a) < e_rank.get (b)) ||
             (e_pos.get (a) == e_pos.get (b) && e_rank.get (a) == e_rank.get (b) && a < b);
   }

   void sort_edits ()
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
   string render (int a, int b)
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

   string render_toks (int a, int b)   // tokeny [a, b] vcetne
   {
      if (a > b) return "";
      return render (toks.get (a)->pos, toks.get (b)->end);
   }

   /* --- tridy --- */

   ClsInfo * info_of (CmmClass * cls)
   {
      if (cls == nullptr) return nullptr;
      for (int k = 0; k < infos.size (); k ++)
         if (infos.get (k)->cls == cls) return infos.get (k);
      return nullptr;
   }

   ClsInfo * low (CmmClass * cls)   // prevadena trida
   {
      ClsInfo * i = info_of (cls);
      return i != nullptr && i->ok ? i : nullptr;
   }

   void reject (ClsInfo * i, string why)
   {
      if (i == nullptr || ! i->ok) return;
      i->ok = false;
      i->why = why;
   }

   void reject_cls (CmmClass * cls, string why) { reject (info_of (cls), why); }

   bool derived_from (ClsInfo * d, ClsInfo * b)
   {
      for (ClsInfo * k = d; k != nullptr; k = k->base)
         if (k == b) return true;
      return false;
   }

   CmmSimpleDecl * def_of (CmmSimpleDecl * decl)
   {
      for (int k = 0; k < m_decl.size (); k ++)
         if (m_decl.get (k) == decl) return m_def.get (k);
      return nullptr;
   }

   int def_index (CmmSimpleDecl * def)
   {
      for (int k = 0; k < m_def.size (); k ++)
         if (m_def.get (k) == def) return k;
      return -1;
   }

   bool is_operator_decl (CmmSimpleDecl * d)
   {
      if (d->item_name.length () >= 8 && d->item_name.substr (0, 8) == "operator") return true;
      for (CmmDeclarator * dd = d->declarator; dd != nullptr; dd = dd->inner_declarator)
         if (CmmBasicDeclarator * bd = dd->toBasicDeclarator ())
            if (bd->qual_name != nullptr && bd->qual_name->toSpecialFuction () != nullptr) return true;
      return false;
   }

   CmmBasicDeclarator * basic_decl (CmmSimpleDecl * d)
   {
      for (CmmDeclarator * dd = d->declarator; dd != nullptr; dd = dd->inner_declarator)
         if (CmmBasicDeclarator * bd = dd->toBasicDeclarator ()) return bd;
      return nullptr;
   }

   /* trida, ktera zavedla virtualni metodu (self parametru funkce), jinak trida metody */
   ClsInfo * self_of (CmmSimpleDecl * m, ClsInfo * k)
   {
      if (m != nullptr && m->virtual_method && m->virtual_index >= 0 && ! is_dtor_decl (m) && ! is_ctor_decl (m))
      {
         ClsInfo * r = info_of (intro_class (k->cls, m->virtual_index));
         if (r != nullptr) return r;
      }
      return k;
   }

   string cast_to (ClsInfo * s, ClsInfo * x)
   {
      if (s == nullptr || s == x) return "";
      return "( " + s->name + " * ) ";
   }

   string method_name (CmmSimpleDecl * m, ClsInfo * k)
   {
      if (is_dtor_decl (m)) return k->name + "_cm_dtor";
      if (is_ctor_decl (m)) return k->name + "_cm_ctor";
      return k->name + "_" + m->item_name;
   }

   /* deklarace ve tride: tokeny jmena, '(' a ')' parametru */
   bool decl_parts (CmmSimpleDecl * d, int & start, int & name, int & lp, int & rp)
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
   string params_text (int lp, int rp, bool defaults, bool named, string & args)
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
   string result_text (int start, int name)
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

   /* --- 1. kandidati: tridy hlavniho souboru na nejvyssi urovni --- */

   void collect ()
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

   void check_class (ClsInfo * i)
   {
      CmmClass * cls = i->cls;
      if (is_cpp_class (cls) || is_string_class (cls) || is_container_class (cls)) reject (i, "C++ class");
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

   bool ptr_decl (CmmSimpleDecl * d)   // ukazatel (pole ne)
   {
      for (CmmDeclarator * dd = d->declarator; dd != nullptr; dd = dd->inner_declarator)
         if (dd->toPointerDeclarator () != nullptr) return true;
      return false;
   }

   /* definice staticke polozky mimo tridu: int T::n = 0; */
   CmmSimpleDecl * static_def (CmmClass * cls, CmmSimpleDecl * d)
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

   ClsInfo * static_owner (CmmSimpleDecl * g)   // definice staticke polozky prevadene tridy
   {
      for (int k = 0; k < infos.size (); k ++)
         for (int m = 0; m < infos.get (k)->static_defs.size (); m ++)
            if (infos.get (k)->static_defs.get (m) == g) return infos.get (k)->ok ? infos.get (k) : nullptr;
      return nullptr;
   }

   /* staticka polozka prevadene tridy (jinak nullptr) */
   ClsInfo * static_field (CmmSimpleDecl * sd)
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
   CmmClass * field_class (CmmSimpleDecl * f, CmmExpr * & lim)
   {
      lim = nullptr;
      if (ptr_decl (f) || is_ref_decl (f)) return nullptr;
      CmmClass * c = class_of_type (f->item_type);
      if (c == nullptr) c = class_of_array (f->item_type, lim);
      return c;
   }

   void compute_needs ()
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
   void declarators (CmmSimpleDecl * d, Sequence <CmmSimpleDecl *> & result)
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
   void scan_holders (CmmItemSect * list)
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

   bool simple_lim (CmmExpr * lim) { return lim != nullptr && first_tok (lim) >= 0; }

   /* uzavreni: odmitnuta trida => baze, odvozene tridy */
   bool propagate ()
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
   void scan_template_args ()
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

   /* --- 2. pruchod programem (zjisteni / upravy) --- */

   void kids (CmmBasic * b, ClsKids & k) { b->subitems (&k); }

   void visit_list (CmmItemSect * list)
   {
      if (list == nullptr) return;
      for (CmmItem * item = list->first; item != nullptr; item = item->next)
         visit (item, "item", 0);
   }

   void visit_kids (CmmBasic * b, int depth)
   {
      ClsKids k;
      kids (b, k);
      for (int n = 0; n < k.items.size (); n ++)
         visit (k.items.get (n), k.names.get (n), depth + 1);
   }

   CmmSimpleDecl * main_decl;

   void run ()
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

   void visit_class (CmmClass * cls)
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
   void check_value_type (CmmType * t, string what)
   {
      if (t == nullptr || t->toReferenceDeclarator () != nullptr) return;
      ClsInfo * c = low (class_of_type (t));
      if (c != nullptr && c->needd) reject (c, what + " by value (destructor)");
   }

   void visit_function (CmmSimpleDecl * f)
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

   void visit (CmmBasic * b, string role, int depth)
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
   void assign_stat (CmmSimpleStat * ss, int depth)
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

   void reject_names (string names, string why)   // |A|B|
   {
      for (int k = 0; k < infos.size (); k ++)
         if (names.find ("|" + infos.get (k)->name + "|") != string::npos) reject (infos.get (k), why);
   }

   void simple_name (CmmSimpleName * n, string role)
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

   /* --- volani --- */

   void call (CmmCallExpr * c, int depth)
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
   void dyn_cast (CmmModernCastExpr * mc, int depth)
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
   void temporary (CmmCallExpr * c, ClsInfo * t, int depth)
   {
      if (t->needd || ! t->needc || c->a_brace) { reject (t, "temporary object"); return; }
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

   void method_call (CmmCallExpr * c, CmmSimpleDecl * m, ClsInfo * k, int depth)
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
   void convert_args (CmmSimpleDecl * m, CmmItemSect * args, int depth)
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
   ClsInfo * expr_class (CmmExpr * e, bool & ptr)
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

   void convert (CmmType * target, CmmExpr * e, int depth, bool slice = false)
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

   /* --- new, delete --- */

   void new_expr (CmmNewExpr * n, int depth)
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

   void delete_expr (CmmDeleteExpr * d)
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

   /* --- bloky, deklarace, skoky --- */

   void compound (CmmCompoundStat * cs)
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
   string func_tail ()
   {
      string code = "";
      if (cur_cls != nullptr && cur_func != nullptr && is_dtor_decl (cur_func)) code = code + dtor_tail (cur_cls);
      if (cur_cls != nullptr && cur_func != nullptr && is_ctor_decl (cur_func)) code = code + " return cm_this ;";
      if (cur_main) code = code + " cm_dtor_run ( ) ;";
      return code;
   }

   /* kod pred skokem: destruktory bloku az po cil */
   void jump (CmmBasic * b, int kind, CmmExpr * value)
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
         bool ptr;
         if (! ref && class_of_type (base) != nullptr && rc == nullptr) type = "";
         else if (! ref && cont_of_decl (cur_func, ptr) != nullptr && ! ptr) type = "";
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

   string dtor_call (ClsInfo * c, string place, CmmExpr * lim)   // place: vyraz objektu (bez &)
   {
      if (lim == nullptr) return " " + c->name + "_cm_dtor ( & " + place + " ) ;";
      string k = "cm_k" + IntToStr (++ serial);
      string n = render_toks (first_tok (lim), expr_end (first_tok (lim)));
      return " for ( int " + k + " = ( " + n + " ) - 1 ; " + k + " >= 0 ; " + k + " -- ) " + c->name + "_cm_dtor ( & " +
             place + " [ " + k + " ] ) ;";
   }

   string ctor_call (ClsInfo * c, string place, CmmExpr * lim, string args)
   {
      if (lim == nullptr) return " " + c->name + "_cm_ctor ( & " + place + (args != "" ? " , " + args : string ("")) + " ) ;";
      string k = "cm_k" + IntToStr (++ serial);
      string n = render_toks (first_tok (lim), expr_end (first_tok (lim)));
      return " for ( int " + k + " = 0 ; " + k + " < ( " + n + " ) ; " + k + " ++ ) " + c->name + "_cm_ctor ( & " +
             place + " [ " + k + " ] ) ;";
   }

   string reg_call (ClsInfo * c, string place, CmmExpr * lim)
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
   ClsInfo * object_class (CmmSimpleDecl * v, CmmExpr * & lim)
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

   void other_decl (CmmSimpleDecl * d, string role)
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
   void decl_inits (CmmSimpleDecl * v, int depth)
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
   void visit_declarator (CmmDeclarator * dd, int depth)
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
   bool object_init (CmmSimpleDecl * v, ClsInfo * c, int name_tok, string & args, bool & copy, bool & ctor_args)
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
   void local_decl (CmmSimpleDecl * d)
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

   void global_decl (CmmSimpleDecl * d)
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
   void decl_rewrite (CmmSimpleDecl * d, Sequence <CmmSimpleDecl *> & vs, int mode)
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

   bool has_main_func ()
   {
      for (CmmItem * item = tree->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * d = item->toSimpleDecl ())
            if (d->item_name == "main" && d->body != nullptr && in_main (d)) return true;
      return false;
   }

   /* nahrazeni deklarace (text se sestavi az po vsech vnitrnich upravach - pieces
      pouzivaji render, proto se pruchod opakuje: zde se jen ulozi pozdejsi uprava) */
   Sequence <int> dd_start;
   Sequence <int> dd_end;
   Sequence <string> dd_text;
   void deferred_decl (int start, int semi, string out)
   {
      dd_start.add (start);
      dd_end.add (semi);
      dd_text.add (out);
   }

   /* --- hlavicky metod --- */

   Sequence <int> hd_start;   // tokeny [start, lbrace] => text
   Sequence <int> hd_end;
   Sequence <CmmSimpleDecl *> hd_func;
   Sequence <ClsInfo *> hd_cls;

   void method_header (CmmSimpleDecl * f, ClsInfo * c)
   {
      if (! emit) return;
      hd_func.add (f);
      hd_cls.add (c);
      hd_start.add (0);
      hd_end.add (0);
   }

   void static_header (CmmSimpleDecl * f, ClsInfo * c)
   {
      if (! emit) return;
      hd_func.add (f);
      hd_cls.add (c);
      hd_start.add (1);
      hd_end.add (0);
   }

   /* text hlavicky definice f (vcetne '{' a prologu) */
   string header_text (CmmSimpleDecl * f, ClsInfo * c, int & start, int & lbrace)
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
   bool init_args (CmmMemberInitializer * mi, string & args)
   {
      args = "";
      int t = tok (mi->simp_name);
      if (t < 0 || ! is (t + 1, "(")) return false;
      int rp = match (t + 1);
      args = render_toks (t + 2, rp - 1);
      return true;
   }

   CmmMemberInitializer * init_for (CmmSimpleDecl * f, CmmDecl * target)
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
   string ctor_prologue (CmmSimpleDecl * f, ClsInfo * c)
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
   string dtor_tail (ClsInfo * c)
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

   /* --- 3. struktury, tabulky, prototypy --- */

   CmmSimpleDecl * slot_decl (ClsInfo * c, int i)
   {
      if (i < 0 || i >= c->cls->virtual_methods.size ()) return nullptr;
      return c->cls->virtual_methods.get (i);
   }

   string fields_text (ClsInfo * c, ClsInfo * top)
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
   string slot_type (ClsInfo * c, int i, string name, string & args, string & result)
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

   string slot_fp (ClsInfo * c, int i)   // typ slotu: Intro_jmeno_fp
   {
      ClsInfo * intro = info_of (intro_class (c->cls, i));
      if (intro == nullptr) intro = c;
      return intro->name + "_" + slot_name (c, i) + "_fp";
   }

   string slot_name (ClsInfo * c, int i)
   {
      ClsInfo * intro = info_of (intro_class (c->cls, i));
      CmmSimpleDecl * d = slot_decl (intro != nullptr ? intro : c, i);
      if (d == nullptr) return "cm_slot" + IntToStr (i);
      if (is_dtor_decl (d)) return "cm_delete";
      return d->item_name;
   }

   /* prototyp metody (implicitni hodnoty parametru ze tridy) */
   string prototype (CmmSimpleDecl * m, ClsInfo * c)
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

   string class_text (ClsInfo * c)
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

   /* --- 4. sestaveni --- */

   string finish ()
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
   int item_start_tok (int i)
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

   int ok_count ()
   {
      int n = 0;
      for (int k = 0; k < infos.size (); k ++) if (infos.get (k)->ok) n ++;
      return n;
   }

   void reset ()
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

   void report ()
   {
      if (getenv ("CMM_PLAIN_CLASSES_REPORT") == nullptr) return;
      for (int k = 0; k < infos.size (); k ++)
      {
         ClsInfo * c = infos.get (k);
         string s = c->ok ? string ("plain") : "class (" + c->why + ")";
         err_putln ("plain-classes: " + c->name + ": " + s);
      }
   }
};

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
