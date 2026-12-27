/* basic-expr.cc - Basic: expressions (split from basic.cc, docs/refactoring.md R7) */

#include "basic.h"
#include "cmm-classes.h" // params_of, is_void_param
#include "cpp-common.h"  // tridy C++ (Qt): plan volani
#include "str.h"
#include "conv.h"
#include "inf.h"    // error
#include "textio.h" // recallFileName
#include <ffi.h>
#include <dlfcn.h>   // dlsym
#include <cstring>   // memcpy, memset
#include <cstdlib>   // calloc, strtoll
#include <cctype>    // isxdigit
#include <cstdio>    // fflush
#include <cstdint>
using namespace std;

void * asm_extern_symbol (string name);                 // instr-asm.cc: cminirt, libc, knihovny --load (Qt)

OPEN_NAMESPACE

#include "basic-impl.h"

/* ======================================================================

   Vyrazy

   ====================================================================== */

/* funkce vraci referenci: hodnota volani je adresa */
static bool call_returns_ref (CmmCallExpr * call)
{
   CmmSimpleDecl * d = called_decl (call);
   CmmType * rt = d == nullptr ? nullptr : decl_result_type (d);
   return rt != nullptr && rt->toReferenceDeclarator () != nullptr;
}

bool Basic::enum_value (CmmEnumItem * item, value_t & v)
{
   long long r = 0;
   if (! enum_item_value (item, r, this)) return false;   // cmm-classes.cc (sizeof - size_of)
   v = r;
   return true;
}

/* sizeof v konstante (polozka vyctu): velikosti interpretu */
bool Basic::size_of (CmmSizeofExpr * e, long long & v)
{
   return c_sizeof (e, v);
}

/* adresa l-hodnoty */
char * Basic::addr_of (CmmExpr * e)
{
   CmmKind kind = e->kind;
   if (cpp_classes.size () > 0)
      if (CppNode * plan = cpp_plan_of (e))
         return (char *) cpp_exec (plan, nullptr, true);   // objekt, reference (T & f ()): adresa
   if (kind == subexprExpr) return addr_of (e->toSubexprExpr ()->param);
   if (kind == globalName && e->toGlobalName ()->inner_name != nullptr) return addr_of (e->toGlobalName ()->inner_name);   // ::x
   if (kind == simpleName && e->item_decl != nullptr && is_field (e->item_decl))
      return field_addr (e->item_decl->toSimpleDecl (), this_obj);   // polozka v metode (this)
   if (kind == simpleName || kind == compoundName)
   {
      BasicVar * v = var_of (e->item_decl);
      if (v == nullptr) fail ("Unknown variable " + get_simple_name (e));
      char * a = var_addr (v);
      if (v->is_ref) a = * (char * *) a;
      return a;
   }
   if (kind == derefExpr)
      return (char *) eval (e->toDerefExpr ()->param);
   if (kind == indexExpr)
   {
      CmmIndexExpr * ix = e->toIndexExpr ();
      CmmExpr * index = ix->param_list->first == nullptr ? nullptr : ix->param_list->first->toExpr ();
      if (index == nullptr) fail ("Missing index");
      // pole: adresa prvniho prvku, ukazatel (i parametr int a []): hodnota
      char * base = (char *) eval (ix->left);
      return base + eval (index) * type_size (e->item_type);
   }
   if (kind == fieldExpr || kind == ptrFieldExpr)
   {
      CmmAccessExpr * access = e->toAccessExpr ();
      CmmSimpleDecl * field = access_field (access);
      if (is_static_field (field)) return field_addr (field, nullptr);
      char * obj = kind == ptrFieldExpr ? (char *) eval (access->left) : addr_of (access->left);
      // & ((S *) 0)->m - a pointer to a data member (lower_member_pointer in comp.cc): the offset
      if (obj == nullptr && kind == ptrFieldExpr && ! is_ref_decl (field)) return (char *) (long) field_offset (field);
      return field_addr (field, obj);
   }
   if (kind == thisExpr) return this_obj;
   if (kind == callExpr && call_returns_ref (e->toCallExpr ()))
      return (char *) eval_call (e->toCallExpr ());   // T & f (): adresa
   if (kind == callExpr || kind == modernCastExpr || kind == newExpr)
      return (char *) eval (e);   // objekt (vysledek funkce, dynamic_cast <T &>): adresa
   if (kind == assignExpr) { eval (e); return addr_of (e->toBinaryExpr ()->left); }
   fail ("Not an lvalue: " + kind_to_str (kind));
   return nullptr;
}

/* velikost prvku, je-li vyraz ukazatel nebo pole (aritmetika ukazatelu), jinak 0 */
long Basic::ptr_size (CmmExpr * e)
{
   if (e == nullptr) return 0;
   if (e->kind == subexprExpr) return ptr_size (e->toSubexprExpr ()->param);
   if (is_pointer_type (e->item_type) || is_array_type (e->item_type))
   {
      CmmType * elem = elem_type (e->item_type);
      return is_void_type (elem) ? 1 : type_size (elem);
   }
   if (e->kind == addExpr || e->kind == subExpr)
   {
      CmmBinaryExpr * b = e->toBinaryExpr ();
      long ls = ptr_size (b->left);
      if (ls > 0 && ptr_size (b->right) == 0) return ls;
      if (e->kind == addExpr && ls == 0) return ptr_size (b->right);
   }
   if (e->kind == addrExpr)
      return type_size (e->toAddrExpr ()->param->item_type);
   return 0;
}

/* podminka: 0 / 1 (double podle hodnoty, -0.0 je nepravda) */
value_t Basic::eval_cond (CmmExpr * e)
{
   value_t v = eval (e);
   if (is_real_type (type_of (e))) return v2d (v) != 0;
   return v != 0;
}

/* dynamic_cast <T *> (p), dynamic_cast <T &> (x): trida dynamickeho typu (vptr) odvozena
   od T; static_cast <double> (i): prevod; ostatni beze zmeny (reference: adresa) */
value_t Basic::eval_modern_cast (CmmModernCastExpr * m)
{
   CmmType * target = spec_type (m->type->type_spec);
   CmmClass * cls = class_of_type (target);
   bool ref = m->type->declarator != nullptr && m->type->declarator->toReferenceDeclarator () != nullptr;
   CmmExpr * param = m->param;
   if (m->cast_kind == dynamicCast && cls != nullptr)
   {
      char * p = ref ? addr_of (param) : (char *) eval (param);
      if (p == nullptr) return 0;
      CmmClass * from = class_of_ptr (param->item_type);
      if (from == nullptr) from = class_of_type (param->item_type);
      for (CmmClass * c = dynamic_class (p, from != nullptr ? from : cls); c != nullptr; c = base_class (c))
         if (c == cls) return (value_t) p;
      if (ref)
      {
         fflush (stdout);
         fail ("dynamic_cast (bad_cast)");
      }
      return 0;
   }
   if (ref) return (value_t) addr_of (param);
   value_t v = eval (param);
   if (m->type->declarator == nullptr || m->type->declarator->kind == emptyDeclarator)
      v = convert (v, type_of (param), target);   // static_cast <double> (i) - deklarator je prazdny
   return v;
}

/* sizeof (T), sizeof (T *), sizeof x - jako v C (cmm-classes.cc - c_sizeof) */
value_t Basic::eval_sizeof (CmmSizeofExpr * e)
{
   long long v = 0;
   if (! c_sizeof (e, v)) fail ("Unsupported sizeof");   // jako v C (cmm-classes.cc)
   return v;
}

value_t Basic::eval_item (CmmItem * item)
{
   if (item == nullptr) return 0;
   int temps = cpp_full_begin ();
   value_t v = eval_item_value (item);
   cpp_full_end (temps);   // docasne objekty C++ podminky
   return v;
}

value_t Basic::eval_item_value (CmmItem * item)
{
   // a declaration in the condition of if / while / switch was moved into a block
   // by lower-lifetime.cc (docs/refactoring.md R3)
   if (CmmSimpleStat * s = item->toSimpleStat ()) return eval_cond (s->inner_expr);
   if (CmmExpr * e = item->toExpr ()) return eval_cond (e);
   fail ("Expression expected");
   return 0;
}

value_t Basic::eval (CmmExpr * e)
{
   CmmKind kind = e->kind;
   if (cpp_classes.size () > 0)
      if (CppNode * plan = cpp_plan_of (e))
         return cpp_exec (plan, nullptr);   // trida C++ (basic-cpp.inc)
   switch (kind)
   {
      case intValue:
         return int_literal (e->toIntValue ()->value);

      case charValue:
         return char_literal (e->toCharValue ()->value);   // cmm-classes.cc (jako v C)

      case realValue:
      {
         double d = real_value (e->toRealValue ()->value);
         if (is_float_type (e->item_type)) d = (float) d;
         return d2v (d);
      }

      case stringValue:
      {
         if (strings.contains (e)) return (value_t) strings.get (e);
         string text = string_bytes (e->toStringValue ());
         char * p = (char *) calloc (1, text.length () + 1);
         memcpy (p, text.c_str (), text.length ());
         strings.store (e, p);
         return (value_t) p;
      }

      case compoundName:
      case simpleName:
      {
         CmmDecl * decl = e->item_decl;
         if (decl != nullptr && is_field (decl))
            return load_lv (addr_of (e), decl->toSimpleDecl ()->item_type, e);   // polozka v metode
         if (decl != nullptr)
            if (CmmEnumItem * en = decl->toEnumItem ())
            {
               value_t v;
               if (enum_value (en, v)) return v;
            }
         BasicVar * v = var_of (decl);
         if (v == nullptr)
         {
            string id = get_simple_name (e);
            if (id == "true") return 1;
            if (id == "false" || id == "nullptr" || id == "NULL") return 0;
            // funkce podle jmena (polozky vyctu navazal comp.cc - resolve_types)
            if (functions.contains (id)) return (value_t) functions.get (id);
            // funkce jako hodnota (ukazatel na funkci)
            CmmSimpleDecl * f = convSimpleDecl (decl);
            if (f != nullptr && f->is_function)
            {
               if (functions.contains (f->item_name)) return (value_t) functions.get (f->item_name);
               void * p = dlsym (RTLD_DEFAULT, f->item_name.c_str ());
               if (p != nullptr) return (value_t) p;
            }
            fail ("Unknown variable " + id);
         }
         char * a = var_addr (v);
         if (v->is_ref) a = * (char * *) a;
         if (v->is_array) return (value_t) a;
         if (is_array_type (e->item_type)) return * (value_t *) a; // parametr int a []
         return load (a, e->item_type);
      }

      case subexprExpr:
         return eval (e->toSubexprExpr ()->param);

      case globalName:   // ::x - the inner name is bound to the global x (on_base_name)
         if (e->toGlobalName ()->inner_name != nullptr) return eval (e->toGlobalName ()->inner_name);
         break;

      case templateName:   // f <T> as a value - the address of an instance of a function template (as instr-asm.cc)
         if (e->toTemplateName ()->left != nullptr && e->item_decl != nullptr && e->item_decl->template_decl == nullptr &&
             e->toTemplateName ()->left->item_decl == e->item_decl && e->item_decl->toSimpleDecl () != nullptr)
            return eval (e->toTemplateName ()->left);
         break;

      case castExpr:
      {
         CmmCastExpr * c = e->toCastExpr ();
         value_t v = convert (eval (c->right), type_of (c->right), type_of (e));
         // (char) x
         if (CmmSubexprExpr * s = c->left->toSubexprExpr ())
            if (s->param != nullptr && is_char_type (s->param) && (s->ptr == nullptr || s->ptr->first == nullptr))
               v = (signed char) v;
         return v;
      }

      case indexExpr:
         return load (addr_of (e), e->item_type);

      case derefExpr:
      {
         char * a = addr_of (e);
         return load (a, e->item_type);
      }

      case addrExpr:
      {
         CmmExpr * p = e->toAddrExpr ()->param;
         CmmSimpleDecl * f = convSimpleDecl (p->item_decl);
         if (f != nullptr && f->is_function && member_class (f) != nullptr)
         {
            // &T::f - pointer to member function: the declaration itself (call_method, virtual
            // call as in g++); &T::s of a static method too (called without an object)
            method_values.store (f, true);
            return (value_t) f;
         }
         if (p->kind == simpleName && ((f != nullptr && f->is_function) || functions.contains (get_simple_name (p))))
            return eval (p);   // &f - ukazatel na funkci
         return (value_t) addr_of (p);
      }

      case callExpr:
      {
         value_t v = eval_call (e->toCallExpr ());
         if (call_returns_ref (e->toCallExpr ())) return load ((char *) v, e->item_type);   // T & f ()
         return v;
      }

      case plusExpr:
         return eval (e->toUnaryExpr ()->param);

      case minusExpr:
      {
         CmmExpr * p = e->toUnaryExpr ()->param;
         if (is_real_type (type_of (p))) return d2v (- v2d (eval (p)));
         return c_int_unary (minusExpr, eval (p), e->item_type, wide_int);
      }

      case bitNotExpr:
         return c_int_unary (bitNotExpr, eval (e->toUnaryExpr ()->param), e->item_type, wide_int);

      case logNotExpr:
      {
         CmmExpr * p = e->toUnaryExpr ()->param;
         if (is_real_type (type_of (p))) return v2d (eval (p)) == 0;
         return ! eval (p);
      }

      case incExpr:
      case decExpr:
      case postIncExpr:
      case postDecExpr:
         return eval_inc_dec (e);

      case logAndExpr:
      {
         CmmBinaryExpr * b = e->toBinaryExpr ();
         return eval_cond (b->left) && eval_cond (b->right);
      }

      case logOrExpr:
      {
         CmmBinaryExpr * b = e->toBinaryExpr ();
         return eval_cond (b->left) || eval_cond (b->right);
      }

      case condExpr:
      {
         CmmAssignmentExpr * c = e->toAssignmentExpr ();
         CmmExpr * x = eval_cond (c->left) ? c->middle : c->right;
         return convert (eval (x), type_of (x), type_of (e));
      }

      case commaExpr:
      {
         CmmBinaryExpr * b = e->toBinaryExpr ();
         eval (b->left);
         return eval (b->right);
      }

      case thisExpr:
         return (value_t) this_obj;

      case fieldExpr:
      case ptrFieldExpr:
      {
         CmmSimpleDecl * field = access_field (e->toAccessExpr ());
         return load_lv (addr_of (e), field->item_type, e);
      }

      case newExpr:
         return eval_new (e->toNewExpr ());

      case deleteExpr:
         return eval_delete (e->toDeleteExpr ());

      case modernCastExpr:
         return eval_modern_cast (e->toModernCastExpr ());

      case sizeofExpr:
         return eval_sizeof (e->toSizeofExpr ());

      default:
         break;
   }

   if (kind >= assignExpr && kind <= orAssignExpr)
      return eval_assign (e->toBinaryExpr ());

   if (CmmBinaryExpr * b = e->toBinaryExpr ())
      return eval_binary (b);

   fail ("Unsupported expression: " + kind_to_str (kind));
   return 0;
}

/* celociselna operace jako v C (cmm-classes.cc - c_int_op): unsigned deleni a porovnani,
   preteceni int; --wide-int - 64bitove mezivysledky */
value_t Basic::arith (CmmKind kind, value_t a, value_t b, CmmType * ltype, CmmType * rtype, CmmType * result)
{
   long long v = 0;
   if (! c_int_op (kind, a, b, ltype, rtype, result, wide_int, v))
   {
      if (b == 0 && (kind == divExpr || kind == modExpr || kind == divAssignExpr || kind == modAssignExpr))
         fail ("Division by zero");
      fail ("Unsupported operator: " + kind_to_str (kind));
   }
   return v;
}

/* operace v plovouci carce: vysledek double (float zaokrouhleny), porovnani 0 / 1 */
value_t Basic::real_arith (CmmKind kind, double a, double b, CmmType * type)
{
   double r = 0;
   switch (kind)
   {
      case addExpr: case addAssignExpr: r = a + b; break;
      case subExpr: case subAssignExpr: r = a - b; break;
      case mulExpr: case mulAssignExpr: r = a * b; break;
      case divExpr: case divAssignExpr: r = a / b; break;
      case ltExpr: return a < b;
      case leExpr: return a <= b;
      case gtExpr: return a > b;
      case geExpr: return a >= b;
      case eqExpr: return a == b;
      case neExpr: return a != b;
      case logAndExpr: return a != 0 && b != 0;
      case logOrExpr: return a != 0 || b != 0;
      default: fail ("Unsupported operator (double): " + kind_to_str (kind));
   }
   if (is_float_type (type)) r = (float) r;
   return d2v (r);
}

value_t Basic::eval_binary (CmmBinaryExpr * b)
{
   CmmKind kind = b->kind;
   if (is_real_type (type_of (b->left)) || is_real_type (type_of (b->right)))
   {
      double l = to_double (eval (b->left), type_of (b->left));
      double r = to_double (eval (b->right), type_of (b->right));
      return real_arith (kind, l, r, b->item_type);
   }
   value_t l = eval (b->left);
   value_t r = eval (b->right);

   /* aritmetika ukazatelu: p + n, n + p, p - n, p - q */
   if (kind == addExpr || kind == subExpr)
   {
      long ls = ptr_size (b->left);
      long rs = ptr_size (b->right);
      if (ls > 0 && rs == 0) return kind == addExpr ? l + r * ls : l - r * ls;
      if (kind == addExpr && rs > 0 && ls == 0) return l * rs + r;
      if (kind == subExpr && ls > 0 && rs > 0) return (l - r) / ls;
   }
   return arith (kind, l, r, type_of (b->left), type_of (b->right), b->item_type);
}

value_t Basic::eval_assign (CmmBinaryExpr * b)
{
   CmmKind kind = b->kind;
   CmmType * type = b->left->item_type;
   if (type != nullptr && type->toReferenceDeclarator () != nullptr && is_object_type (type))
      type = type->toReferenceDeclarator ()->type_from;   // f () = x pro T & f () (operator []): objekt, ne reference
   char * a = addr_of (b->left);
   value_t v = eval (b->right);
   CmmClass * acls = type != nullptr && is_object_type (type) && ! is_pointer_type (type) ? class_of_type (type) : nullptr;
   // (also a plain object with padding at its end: a derived class may have members there)
   if (kind == assignExpr && (owns_value (type) || (acls != nullptr && ! is_cpp_class (acls) &&
       (class_needs_assign (acls) || has_vptr (acls) || c_class_data_end (acls) < c_class_size (acls)))))
   {
      // a = b with objects as C++ (assign_object): an operator = of the class or of a part
      assign_value (a, (char *) v, type);
      return load (a, type);
   }
   if (kind != assignExpr && (is_real_type (type) || is_real_type (type_of (b->right))))
   {
      // x += 1.5; i *= 2.5 (vypocet v double, vysledek podle typu x)
      value_t r = real_arith (kind, to_double (load_lv (a, type, b->left), type), to_double (v, type_of (b->right)), type);
      if (is_real_type (type)) store_lv (a, type, r, b->left);
      else store_lv (a, type, (value_t) v2d (r), b->left);
      return load_lv (a, type, b->left);
   }
   if (kind == assignExpr) v = convert (v, type_of (b->right), type);
   if (kind != assignExpr)
   {
      // p += n, p -= n: krok podle velikosti prvku
      if ((kind == addAssignExpr || kind == subAssignExpr) && ptr_size (b->left) > 0)
         v *= ptr_size (b->left);
      v = arith (kind, load_lv (a, type, b->left), v, type, type_of (b->right), type);
   }
   store_lv (a, type, v, b->left);
   return load_lv (a, type, b->left);
}

value_t Basic::eval_inc_dec (CmmExpr * e)
{
   CmmKind kind = e->kind;
   CmmExpr * p = (kind == incExpr || kind == decExpr) ? e->toUnaryExpr ()->param : e->toPostfixExpr ()->left;
   bool inc = kind == incExpr || kind == postIncExpr;
   bool post = kind == postIncExpr || kind == postDecExpr;
   char * a = addr_of (p);
   if (is_real_type (p->item_type))
   {
      value_t old = load_lv (a, p->item_type, p);
      store_lv (a, p->item_type, d2v (v2d (old) + (inc ? 1 : -1)), p);
      return post ? old : load_lv (a, p->item_type, p);
   }
   value_t step = is_pointer_type (p->item_type) ? ptr_size (p) : 1;
   value_t old = load_lv (a, p->item_type, p);
   store_lv (a, p->item_type, inc ? old + step : old - step, p);
   return post ? old : load_lv (a, p->item_type, p);
}

/* ---------------------------------------------------------------------- */

value_t Basic::eval_call (CmmCallExpr * call)
{
   Sequence <CmmExpr *> exprs;
   for (CmmItem * a = call->param_list->first; a != nullptr; a = a->next)
      if (CmmExpr * x = a->toExpr ())
         exprs.add (x);
   CmmExpr * left = call->left;

   // Typed Qt connect has a template declaration without a body, so it has no
   // ordinary CppNode call plan. Handle its four arguments directly through
   // QMetaMethod before the generic "method without body" path.
   CmmSimpleDecl * connect_decl = called_decl (call);
   if (connect_decl != nullptr && connect_decl->item_name == "connect" && exprs.size () >= 4)
   {
      CppNode node;
      node.kind = CN_CALL;
      node.func = connect_decl;
      node.cls = class_of_type (call->item_type);
      for (int i = 0; i < exprs.size (); i++)
      {
         CppNode * arg = new CppNode;
         arg->kind = CN_VALUE;
         arg->expr = exprs [i];
         node.args.add (arg);
      }
      bool handled = false;
      value_t result = cpp_qt_connect (& node, handled);
      if (handled) return result;
   }

   // E (0) - pretypovani na vycet zapsane jako volani
   if (left->kind == simpleName && left->item_decl != nullptr &&
       left->item_decl->toEnum () != nullptr && exprs.size () == 1)
      return eval (exprs.get (0));

   // T (args): docasny objekt
   if (left->kind == simpleName || left->kind == compoundName)
      if (CmmClass * cls = convClass (left->item_decl))
         if (is_object_type (cls))
         {
            char * p = temp_object (cls);
            own_temp (p, cls);   // destruktor a uvolneni na konci celeho vyrazu (ne po presunu)
            construct (p, cls, exprs);
            return (value_t) p;
         }

   // new (p) T (args) => ((T *) p)->__cm_construct (args), p->~T () => p->__cm_destroy ()
   // (lower_placement in comp.cc): the object at the address
   if (CmmAccessExpr * pa = left->toAccessExpr ())
      if (pa->field_name != nullptr && pa->field_name->item_decl == nullptr && pa->left != nullptr)
      {
         string id = get_simple_name (pa->field_name);
         bool arrow = pa->kind == ptrFieldExpr;
         if (id == "__cm_construct")
         {
            char * p = (char *) eval (pa->left);
            CmmType * et = elem_type (pa->left->item_type);
            CmmClass * cls = complete_class (class_of_type (et));
            if (cls != nullptr && ! needs_ctor (cls) && exprs.size () == 1 &&
                complete_class (class_of_type (exprs.get (0)->item_type)) == cls)
               memcpy (p, addr_of (exprs.get (0)), class_size (cls));   // a copy of an object without a constructor
            else if (cls != nullptr)
               construct (p, cls, exprs);
            else if (exprs.size () == 1)
               store (p, et, convert (eval (exprs.get (0)), type_of (exprs.get (0)), et));
            else
               store (p, et, 0);
            return (value_t) p;
         }
         if (id == "__cm_destroy")
         {
            char * obj = arrow ? (char *) eval (pa->left) : addr_of (pa->left);
            CmmClass * cls = complete_class (arrow ? class_of_ptr (pa->left->item_type) : class_of_type (pa->left->item_type));
            if (cls != nullptr && needs_dtor (cls)) run_dtor (cls, obj);
            return 0;
         }
      }

   /* metody: o.f (), p->f (), f () v metode, T::f () (bez virtualniho volani) */
   CmmExpr * obj = nullptr;
   bool is_ptr = true;
   bool qualified = false;
   if (CmmAccessExpr * access = left->toAccessExpr ())
   {
      obj = access->left;
      is_ptr = access->kind == ptrFieldExpr;
      if (access->field_name->toCompoundName () != nullptr) qualified = true;
   }
   else if (left->toCompoundName () != nullptr)
      qualified = true;
   CmmSimpleDecl * func = called_decl (call);
   if (func != nullptr && is_method (func))
   {
      char * self = nullptr;
      if (! is_static_decl (func))
      {
         if (obj == nullptr) self = this_obj;
         else self = is_ptr ? (char *) eval (obj) : addr_of (obj);
         if (self == nullptr && throwing) return 0;
         if (self == nullptr) fail ("Method call without object: " + func->item_name);
      }
      Sequence <value_t> values;
      eval_args (func, exprs, values);
      return cpp_own_result (func, call_method (func, self, values, ! qualified));
   }

   string name = get_simple_name (left);
   if (left->kind == compoundName && func != nullptr && func->is_function)
      name = func->item_name;   // N::f (x) - funkce z prostoru jmen (i pretizena N_f__i)
   bool by_pointer = ! (func != nullptr && func->is_function) &&
                     ! (left->kind == simpleName && func == nullptr);
   BasicFunc * target = nullptr;
   void * native = nullptr;
   if (by_pointer)
   {
      // (*f) (x) je totez co f (x)
      CmmExpr * fp = left;
      fp = called_pointer (fp);
      value_t p = eval (fp);
      if (method_values.contains ((CmmSimpleDecl *) p))
      {
         // (s.*mf) (x) => mf (&s, x) (comp-lower.cc member_call): first argument is the object
         Sequence <value_t> all;
         eval_args (nullptr, exprs, all);
         if (throwing) return 0;
         CmmSimpleDecl * m = (CmmSimpleDecl *) p;
         if (is_static_decl (m)) return cpp_own_result (m, call_method (m, nullptr, all, false));
         Sequence <value_t> rest;
         for (int k = 1; k < all.size (); k++) rest.add (all [k]);
         return cpp_own_result (m, call_method (m, all.size () > 0 ? (char *) all [0] : nullptr, rest, true));
      }
      for (int k = 0; k < function_list.size (); k++)
         if ((value_t) function_list [k] == p) target = function_list [k];
      if (target == nullptr) native = (void *) p;
      func = nullptr;
   }
   else
   {
      if (functions.contains (name)) target = functions.get (name);
   }

   if (! by_pointer && name == "_setjmp")
   {
      // exc_lower: if (_setjmp (cm_try_push ("|T|")) == 0) - first return 0, after a caught
      // exception 1 (setjmp_replay, exec of the if statement); no real setjmp in the interpreter
      if (setjmp_replay) return 1;
      if (exprs.size () > 0) setjmp_last = (void *) eval (exprs.get (0));
      return 0;
   }
   Sequence <value_t> args;
   eval_args (target != nullptr ? target->decl : func, exprs, args);
   if (throwing) return 0;   // exception in an argument

   if (target != nullptr) return cpp_own_result (target->decl, call_function (target, args));

   if (! by_pointer && name == "assert")
   {
      // assert (podminka) - v C makro, v C-- funkce bez definice
      if (args.size () > 0 && args [0] == 0)
      {
         fflush (stdout);
         fail ("Assertion failed");
      }
      return 0;
   }
   return call_native (func, name, native, args, & exprs);
}

value_t Basic::call_function (BasicFunc * f, Sequence <value_t> & args, char * obj)
{
   if (throwing) return 0;   // exception in an argument: the function is not called
   if (args.size () != f->params.size ())
      fail ("Wrong number of arguments: " + f->decl->item_name);
   char * save = frame;
   char * save_this = this_obj;
   CmmType * save_result = cur_result;
   frame = (char *) calloc (1, f->frame_size + 8);
   this_obj = obj;
   cur_result = decl_result_type (f->decl);
   CmmClass * save_class = cpp_current_class;
   cpp_current_class = member_class (f->decl);   // implicitni this (metody baze C++)
   // parametry hodnotou (objekty): CmmDestroyStat na konci tela a pred return (lower-lifetime.cc)
   for (size_t i = 0; i < args.size (); i++)
   {
      BasicVar * v = var_of (f->params [i]);
      CmmType * pt = f->params [i]->item_type;
      * (value_t *) var_addr (v) = args [i];   // reference, pole: adresa
      if (! v->is_ref && ! is_array_type (pt))
      {
         if (is_object_type (pt) && ! is_cpp_object (pt)) move_or_copy (var_addr (v), (char *) args [i], pt);   // objekt hodnotou: kopie (docasny - presun)
         else store (var_addr (v), pt, args [i]);
      }
   }
   return_value = 0;
   BasicFlow flow = exec (f->decl->body);
   if (flow == FLOW_GOTO) fail ("Label not found: " + goto_label);
   value_t result = flow == FLOW_RETURN ? return_value : 0;
   free (frame);
   frame = save;
   this_obj = save_this;
   cur_result = save_result;
   cpp_current_class = save_class;
   return result;
}


CLOSE_NAMESPACE

/* kate: indent-width 1; show-tabs true; replace-tabs true; remove-trailing-spaces all */
