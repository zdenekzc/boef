/* basic-ffi.cc - Basic: libffi types and callbacks of interpreted functions (split from basic.cc, docs/refactoring.md R7) */

#include "basic.h"
#include "cmm-classes.h" // params_of, is_void_param
#include "cpp-common.h"  // tridy C++ (Qt): plan volani
#include "str.h"
#include "conv.h"
#include "inf.h"    // error
#include "textio.h" // recallFileName
#include <ffi.h>
// FFI_FN (f) of <ffi.h> is ((void (*)(void)) f): cmm --lib-headers does not read a cast to a type
// of a pointer to a function written without a name - the same with a typedef
#undef FFI_FN
typedef void (* FfiFunction) (void);
#define FFI_FN(f) ((FfiFunction) (f))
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

   Typy pro libffi: druh hodnoty (FK_...) podle typu C-- / C++

   ====================================================================== */

enum BasicFfiKind { FK_VOID, FK_INT64, FK_PTR, FK_INT32, FK_UINT32, FK_INT16, FK_UINT16,
                    FK_INT8, FK_UINT8, FK_DOUBLE, FK_FLOAT, FK_STRUCT };

/* druh podle typu C-- (reference, ukazatel, typedef, vycet, trida C++ hodnotou) */
static int ffi_kind (CmmType * type)
{
   if (type == nullptr) return FK_INT32;   // nedeklarovana funkce: int
   if (type->toReferenceDeclarator () != nullptr) return FK_PTR;
   type = strip_type (type);
   if (type == nullptr) return FK_INT64;
   if (type->toPointerDeclarator () != nullptr || type->toArrayDeclarator () != nullptr ||
       type->toFunctionDeclarator () != nullptr) return FK_PTR;
   if (type->toEnum () != nullptr) return FK_INT32;
   if (CmmSimpleType * st = type->toSimpleType ())
   {
      if (st->a_void) return FK_VOID;
      if (st->a_bool) return FK_UINT8;
      if (st->a_char && ! st->a_int) return st->a_unsigned ? FK_UINT8 : FK_INT8;
      if (st->a_float) return FK_FLOAT;
      if (st->a_double || st->a_long_double) return FK_DOUBLE;
      if (st->a_short) return st->a_unsigned ? FK_UINT16 : FK_INT16;
      if (st->a_long || st->a_long_long) return FK_INT64;
      return st->a_unsigned ? FK_UINT32 : FK_INT32;
   }
   if (CmmClass * cls = type->toClass ())
   {
      if (is_cpp_class (cls)) return cpp_nontrivial (cls) ? FK_PTR : FK_STRUCT;   // netrivialni: skryta reference
      return FK_PTR;
   }
   return FK_INT64;   // size_t, typedef ... (8 bajtu)
}

/* druh podle typu C++ (parametr, vysledek; ctype - typ C-- pro jmena typu: vycet, typedef) */
static int cpp_kind (CppType & t, CmmType * ctype)
{
   if (t.ptr > 0 || t.ref) return FK_PTR;
   switch (t.kind)
   {
      case T_VOID: return FK_VOID;
      case T_BOOL: return FK_UINT8;
      case T_REAL: return t.base == "float" ? FK_FLOAT : FK_DOUBLE;
      case T_CHAR: return t.base == "unsigned char" ? FK_UINT8 : FK_INT8;
      case T_CLASS: return is_cpp_class (t.cls) && ! cpp_nontrivial (t.cls) ? FK_STRUCT : FK_PTR;
      case T_INT:
      {
         bool u = t.base.length () >= 8 && t.base.substr (0, 8) == "unsigned";
         if (t.base.find ("long") != string::npos) return FK_INT64;
         if (t.base.find ("short") != string::npos) return u ? FK_UINT16 : FK_INT16;
         return u ? FK_UINT32 : FK_INT32;
      }
      default: break;
   }
   return ctype != nullptr ? ffi_kind (ctype) : FK_INT64;
}

/* trivialni objekt tridy C++ hodnotou: struktura po osmibajtech (double, ma-li trida jen
   polozky double - ABI System V), vetsi nez 16 bajtu v pameti */
static Dictionary <CmmClass *, ffi_type *> ffi_struct_types;

static ffi_type * ffi_struct_type (CmmClass * cls)
{
   cls = complete_class (cls);
   if (ffi_struct_types.contains (cls)) return ffi_struct_types.get (cls);
   long size = cpp_class_bytes (cls);
   bool any = false;
   bool all_real = true;
   if (cls->members != nullptr)
      for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * f = item->toSimpleDecl ())
            if (is_field (f))
            {
               any = true;
               if (! is_real_type (f->item_type)) all_real = false;
            }
   long n = size / 8;
   if (n < 1) n = 1;
   ffi_type * * elems = (ffi_type * *) calloc (n + 1, sizeof (ffi_type *));
   for (long i = 0; i < n; i++) elems [i] = (any && all_real) ? &ffi_type_double : &ffi_type_sint64;
   // ffi_type: size a alignment spocita ffi_prep_cif
   ffi_type * t = (ffi_type *) calloc (1, sizeof (ffi_type));
   t->type = FFI_TYPE_STRUCT;
   t->elements = elems;
   ffi_struct_types.store (cls, t);
   return t;
}

static ffi_type * ffi_of_kind (int k, CmmClass * cls)
{
   switch (k)
   {
      case FK_VOID: return &ffi_type_void;
      case FK_PTR: return &ffi_type_pointer;
      case FK_INT32: return &ffi_type_sint32;
      case FK_UINT32: return &ffi_type_uint32;
      case FK_INT16: return &ffi_type_sint16;
      case FK_UINT16: return &ffi_type_uint16;
      case FK_INT8: return &ffi_type_sint8;
      case FK_UINT8: return &ffi_type_uint8;
      case FK_DOUBLE: return &ffi_type_double;
      case FK_FLOAT: return &ffi_type_float;
      case FK_STRUCT: return ffi_struct_type (cls);
      default: break;
   }
   return &ffi_type_sint64;
}

/* hodnota z pameti libffi (argument uzaveru, vysledek volani) podle druhu */
static value_t ffi_load (int k, void * p)
{
   value_t v = 0;
   switch (k)
   {
      case FK_VOID: return 0;
      case FK_STRUCT: return (value_t) p;   // objekt: adresa
      case FK_DOUBLE: memcpy (&v, p, 8); return v;
      case FK_FLOAT: { float f = 0; memcpy (&f, p, 4); return d2v (f); }
      case FK_INT32: memcpy (&v, p, 4); return (int32_t) v;
      case FK_UINT32: memcpy (&v, p, 4); return (uint32_t) v;
      case FK_INT16: memcpy (&v, p, 2); return (int16_t) v;
      case FK_UINT16: memcpy (&v, p, 2); return (uint16_t) v;
      case FK_INT8: memcpy (&v, p, 1); return (int8_t) v;
      case FK_UINT8: memcpy (&v, p, 1); return (uint8_t) v;
      default: break;
   }
   memcpy (&v, p, 8);
   return v;
}

/* hodnota do pameti argumentu libffi (8 bajtu; float jako float) */
static void ffi_store_arg (int k, value_t v, value_t * slot)
{
   * slot = v;
   if (k == FK_FLOAT)
   {
      float f = (float) v2d (v);
      * slot = 0;
      memcpy (slot, &f, 4);
   }
}

/* ======================================================================

   Zpetne volani interpretovane funkce z nativniho kodu: uzaver libffi
   (qsort, signaly Qt - cmm_connect; prepsane metody a destruktory tridy C--
   odvozene od tridy Qt - basic-cpp.inc)

   ====================================================================== */

enum BasicClosureKind { BC_FUNC, BC_METHOD, BC_D1, BC_D0 };

struct BasicClosure
{
   Basic * basic;
   int kind;                 // BC_...
   BasicFunc * func;         // BC_FUNC
   CmmSimpleDecl * method;   // BC_METHOD: metoda C--
   CmmClass * cls;           // BC_METHOD, BC_D1, BC_D0: trida C--
   Sequence <int> kinds;     // druhy argumentu (BC_METHOD: bez this)
   Sequence <CmmClass *> classes;
   int rkind;                // druh vysledku
   CmmClass * rcls;
   int adjust;               // BC_METHOD: posun podobjektu sekundarni baze (this - adjust)
   bool sret;                // BC_METHOD: vysledek objekt netrivialni tridy C++ - skryty ukazatel
                             // pred this (QVariant inputMethodQuery), rcls jeho trida
   void * code;              // adresa nativni funkce
};

static void basic_closure_fun (ffi_cif * cif, void * ret, void * * args, void * user_data)
{
   BasicClosure * c = (BasicClosure *) user_data;
   c->basic->callback (c, ret, args);
}

void Basic::callback (BasicClosure * c, void * ret, void * * args)
{
   char * obj = nullptr;
   char * sret = nullptr;
   int first = 0;
   if (c->sret)
   {
      memcpy (&sret, args [0], sizeof (char *));   // misto pro vysledek
      first = 1;
   }
   if (c->kind != BC_FUNC)
   {
      memcpy (&obj, args [first], sizeof (char *));   // this
      if (c->kind == BC_METHOD) obj -= c->adjust;      // sekundarni baze (QPaintDevice)
      first ++;
   }
   if (c->kind == BC_D1 || c->kind == BC_D0)
   {
      run_dtor (c->cls, obj);
      if (c->kind == BC_D0) free (obj);   // operator delete
      return;
   }
   Sequence <value_t> values;
   for (int i = 0; i < c->kinds.size (); i++)
      values.add (ffi_load (c->kinds [i], args [first + i]));
   value_t r = c->kind == BC_FUNC ? call_function (c->func, values) : call_method (c->method, obj, values, false);
   if (c->sret)
   {
      // docasny objekt vysledku (return) se presune do mista volajiciho, bez destruktoru
      memcpy (sret, (char *) r, cpp_class_bytes (c->rcls));
      free ((char *) r);
      return;
   }
   if (c->rkind == FK_VOID) return;
   if (c->rkind == FK_STRUCT)
   {
      memcpy (ret, (char *) r, cpp_class_bytes (c->rcls));   // trivialni objekt (docasny)
      free ((char *) r);
   }
   else if (c->rkind == FK_DOUBLE) memcpy (ret, &r, 8);
   else if (c->rkind == FK_FLOAT) { float f = (float) v2d (r); memcpy (ret, &f, 4); }
   else
   {
      ffi_arg a = (ffi_arg) r;   // cela cisla: cele ffi_arg (libffi)
      memcpy (ret, &a, sizeof (ffi_arg));
   }
}

/* uzaver: argumenty podle kinds (BC_METHOD - pred nimi this) */
void * Basic::make_closure (BasicClosure * c, Sequence <int> & kinds, Sequence <CmmClass *> & classes, int rkind, CmmClass * rcls)
{
   c->basic = this;
   c->code = nullptr;
   c->rkind = rkind;
   c->rcls = rcls;
   int first = (c->kind == BC_FUNC ? 0 : 1) + (c->sret ? 1 : 0);
   int n = kinds.size () + first;
   ffi_type * * types = (ffi_type * *) calloc (n + 1, sizeof (ffi_type *));
   for (int i = 0; i < first; i++) types [i] = &ffi_type_pointer;   // sret, this
   for (int i = 0; i < kinds.size (); i++)
   {
      c->kinds.add (kinds [i]);
      c->classes.add (classes [i]);
      types [first + i] = ffi_of_kind (kinds [i], classes [i]);
   }
   ffi_cif * cif = (ffi_cif *) calloc (1, 64);
   ffi_type * rtype = c->sret ? &ffi_type_void : ffi_of_kind (rkind, rcls);
   if (ffi_prep_cif (cif, FFI_DEFAULT_ABI, n, rtype, types) != FFI_OK)
      fail ("libffi: cannot prepare callback");
   ffi_closure * cl = (ffi_closure *) ffi_closure_alloc (sizeof (ffi_closure), &c->code);
   if (cl == nullptr || ffi_prep_closure_loc (cl, cif, basic_closure_fun, c, c->code) != FFI_OK)
      fail ("libffi: cannot create callback");
   return c->code;
}

/* nativni ukazatel na interpretovanou funkci (pro libc, signaly Qt): typy parametru C-- */
void * Basic::native_pointer (BasicFunc * f)
{
   if (closures.contains (f)) return closures.get (f)->code;
   BasicClosure * c = new BasicClosure;
   c->sret = false;
   c->adjust = 0;
   c->kind = BC_FUNC;
   c->func = f;
   c->method = nullptr;
   c->cls = nullptr;
   Sequence <int> kinds;
   Sequence <CmmClass *> classes;
   for (int i = 0; i < f->params.size (); i++)
   {
      CmmType * pt = f->params [i]->item_type;
      int k = is_ref_decl (f->params [i]) ? FK_PTR : ffi_kind (pt);
      kinds.add (k);
      classes.add (k == FK_STRUCT ? class_of_type (pt) : nullptr);
   }
   CmmType * rt = decl_result_type (f->decl);
   int rk = rt == nullptr ? FK_VOID : ffi_kind (rt);
   if (rk == FK_STRUCT) fail ("Callback with object result is not supported: " + f->decl->item_name);
   make_closure (c, kinds, classes, rk, nullptr);
   closures.store (f, c);
   return c->code;
}

/* funkce z libc pres libffi: cela cisla a ukazatele jako 64bitove argumenty */
value_t Basic::call_native (CmmSimpleDecl * decl, string name, void * addr, Sequence <value_t> & args,
                            Sequence <CmmExpr *> * exprs)
{
   if (addr == nullptr) addr = dlsym (RTLD_DEFAULT, name.c_str ());
   if (addr == nullptr) addr = asm_extern_symbol (name);   // (opens the libraries of --load at the first question)
   if (addr == nullptr) fail ("Unknown function " + name);

   Sequence <CmmSimpleDecl *> params;
   bool vararg = false;
   param_list (decl, params, vararg);
   size_t n = args.size ();

   CmmType * rt = decl_result_type (decl);
   ffi_type * rtype = &ffi_type_sint32;   // nedeklarovana funkce: int
   if (rt != nullptr)
   {
      CmmSimpleType * st = simple_type (rt);
      if (is_pointer_type (rt)) rtype = &ffi_type_pointer;
      else if (is_real_type (rt)) rtype = &ffi_type_double;
      else if (st != nullptr && st->a_void) rtype = &ffi_type_void;
      else if (st != nullptr && st->a_bool) rtype = &ffi_type_uint8;
      else if (st != nullptr && st->a_char && ! st->a_int) rtype = st->a_unsigned ? &ffi_type_uint8 : &ffi_type_sint8;
      else if (st != nullptr && (st->a_long || st->a_long_long)) rtype = &ffi_type_sint64;
      else if (st != nullptr && st->a_unsigned) rtype = &ffi_type_uint32;
      else if (st == nullptr) rtype = &ffi_type_sint64;  // size_t, typedef ... (8 bajtu)
   }

   // pole pro libffi (souvisla pamet)
   ffi_type * * types = (ffi_type * *) calloc (n + 1, sizeof (ffi_type *));
   void * * values = (void * *) calloc (n + 1, sizeof (void *));
   value_t * argv = (value_t *) calloc (n + 1, sizeof (value_t));
   for (size_t i = 0; i < n + 1; i++) types [i] = &ffi_type_sint64;
   for (size_t i = 0; i < n; i++)
   {
      argv [i] = args [i];
      // interpretovana funkce jako argument (qsort (..., cmp)): nativni uzaver
      for (int k = 0; k < function_list.size (); k++)
         if ((value_t) function_list [k] == argv [i]) argv [i] = (value_t) native_pointer (function_list [k]);
      values [i] = &argv [i];
      // double (parametr nebo ... v printf): obraz v argv, typ pro libffi
      CmmType * at = nullptr;
      if (i < params.size ()) at = params [i]->item_type;
      else if (exprs != nullptr && i < exprs->size ()) at = type_of (exprs->get (i));
      if (is_real_type (at)) types [i] = &ffi_type_double;
   }

   ffi_cif cif;
   ffi_status status;
   if (vararg)
      status = ffi_prep_cif_var (&cif, FFI_DEFAULT_ABI, params.size (), n, rtype, types);
   else
      status = ffi_prep_cif (&cif, FFI_DEFAULT_ABI, n, rtype, types);
   if (status != FFI_OK) fail ("libffi: cannot call " + name);

   ffi_arg result = 0;
   double dresult = 0;
   if (rtype == &ffi_type_double) ffi_call (&cif, FFI_FN (addr), &dresult, values);
   else ffi_call (&cif, FFI_FN (addr), &result, values);

   free (types);
   free (values);
   free (argv);
   if (rtype == &ffi_type_void) return 0;
   if (rtype == &ffi_type_double) return d2v (dresult);
   if (rtype == &ffi_type_sint32) return (int32_t) result;
   if (rtype == &ffi_type_uint32) return (uint32_t) result;
   if (rtype == &ffi_type_sint8) return (int8_t) result;
   if (rtype == &ffi_type_uint8) return (uint8_t) result;
   return (value_t) result;
}


#include "basic-cpp.inc"   // tridy C++ (Qt5)

CLOSE_NAMESPACE

/* kate: indent-width 1; show-tabs true; replace-tabs true; remove-trailing-spaces all */
