/* basic.cc - interpret C-- (cmm.bin --basic), popis v basic.h

   puvodni pokus (libffi, Qt QPushButton) prepsan; libffi pro funkce z libc a tridy C++
   (Qt5 - basic-cpp.inc) */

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

#include "basic-impl.h"   // helpers shared by the split files (docs/refactoring.md R7)

/* ---------------------------------------------------------------------- */




/* ---------------------------------------------------------------------- */

/* konstanty */





/* ======================================================================

   Interpret

   ====================================================================== */

Basic::Basic () :
   wide_int (cmm_wide_int),
   frame (nullptr),
   this_obj (nullptr),
   cur_result (nullptr),
   return_value (0)
{
   throwing = false;
   throw_target = nullptr;
   setjmp_replay = false;
   setjmp_last = nullptr;
}

extern "C" void cm_set_unwind_hook (void (* hook) (void * target));   // cminirt.c

/* cminirt cm_unwind (cm_set_unwind_hook): exception caught by the try block target */
static Basic * basic_current = nullptr;

static void basic_unwind (void * target)
{
   basic_current->throwing = true;
   basic_current->throw_target = target;
}

void Basic::fail (string msg)
{
   error (msg + " (basic)");
}

bool Basic::from_system (CmmBasic * item)
{
   string name = recallFileName (item->src_file);
   for (int i = 0; i < system_dirs.size (); i++)
   {
      string dir = system_dirs.get (i);
      if (name.length () > dir.length () && name.substr (0, dir.length ()) == dir)
         return true;
   }
   return false;
}

/* ---------------------------------------------------------------------- */

/* velikost typu jako v C (cmm-classes.cc); pole s mezi, ktera neni konstanta - za behu */
long Basic::type_size (CmmType * type)
{
   CmmType * t = strip_type (type);
   if (t != nullptr)
      if (CmmArrayDeclarator * a = t->toArrayDeclarator ())
         if (a->lim != nullptr)
         {
            long long n = 0;
            if (! const_int_value (a->lim, n, this)) n = eval (a->lim);
            return n * type_size (a->type_from);
         }
   return c_type_size (type);
}

/* velikost promenne: pole bez meze podle inicializace (char t [] = "abc") */
long Basic::decl_size (CmmSimpleDecl * decl)
{
   CmmType * t = strip_type (decl->item_type);
   if (t != nullptr && ! is_ref_decl (decl))
      if (CmmArrayDeclarator * a = t->toArrayDeclarator ())
         if (a->lim != nullptr) return type_size (t);
   return c_decl_size (decl);
}

/* deklarace staticke polozky ve tride (k definici int T::x = 1;) */
static CmmSimpleDecl * member_decl (CmmClass * cls, string name)
{
   if (cls != nullptr && cls->members != nullptr)
      for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * d = item->toSimpleDecl ())
            if (d->item_name == name && is_static_field (d))
               return d;
   return nullptr;
}

BasicVar * Basic::var_of (CmmDecl * decl)
{
   CmmSimpleDecl * simple = decl == nullptr ? nullptr : decl->toSimpleDecl ();
   if (simple == nullptr) return nullptr;
   if (simple->addr == nullptr && ! simple->is_function && (is_static_field (simple) || simple->method_implementation))
   {
      // staticka polozka tridy: globalni promenna (definice int T::x = 1; sdili misto s deklaraci)
      CmmSimpleDecl * m = member_decl (member_class (simple), simple->item_name);
      if (m != nullptr && m != simple)
      {
         BasicVar * v = var_of (m);
         simple->addr = v;
         return v;
      }
      if (m != nullptr)
      {
         global_variable (m);
         BasicVar * v = (BasicVar *) m->addr;
         CmmExpr * init = static_inits.contains (m) ? static_inits.get (m) : simple_init (m);   // static const T x = 1;
         if (init != nullptr) store (v->addr, m->item_type, convert (eval (init), type_of (init), m->item_type));
         v->initialized = true;
         return v;
      }
   }
   if (simple->addr == nullptr && ! simple->is_function && from_system (simple))
   {
      // promenna z libc (stdout, stderr, ...)
      void * p = dlsym (RTLD_DEFAULT, simple->item_name.c_str ());
      if (p == nullptr) return nullptr;
      BasicVar * v = new BasicVar;
      v->global = true;
      v->addr = (char *) p;
      v->initialized = true;
      simple->addr = v;
   }
   return (BasicVar *) simple->addr;
}

char * Basic::var_addr (BasicVar * v)
{
   return v->global ? v->addr : frame + v->offset;
}

void Basic::global_variable (CmmSimpleDecl * decl)
{
   BasicVar * v = new BasicVar;
   v->global = true;
   v->is_ref = is_ref_decl (decl);
   v->is_array = is_array_type (decl->item_type) && ! v->is_ref;
   long size = v->is_ref ? 8 : decl_size (decl);
   v->addr = (char *) calloc (1, (size + 7) / 8 * 8 + 8);
   decl->addr = v;
}

void Basic::alloc_local (CmmSimpleDecl * decl, long & offset)
{
   BasicVar * v = new BasicVar;
   v->is_ref = is_ref_decl (decl);
   v->is_array = is_array_type (decl->item_type) && ! v->is_ref;
   v->offset = offset;
   long size = v->is_ref ? 8 : decl_size (decl);
   offset += (size + 7) / 8 * 8;
   decl->addr = v;
}

void Basic::scan_locals (CmmItem * stat, long & offset, long & max_offset)
{
   if (stat == nullptr) return;
   if (CmmCompoundStat * s = stat->toCompoundStat ())
   {
      long save = offset;
      for (CmmItem * item = s->body->first; item != nullptr; item = item->next)
         scan_locals (item, offset, max_offset);
      offset = save; // promenne bloku - misto se znovu pouzije
   }
   else if (CmmSimpleDecl * d = stat->toSimpleDecl ())
   {
      if (is_static_decl (d)) { global_variable (d); return; }
      alloc_local (d, offset);
      if (d->continue_block != nullptr)
         for (CmmItem * item = d->continue_block->first; item != nullptr; item = item->next)
            if (CmmSimpleDecl * d2 = item->toSimpleDecl ())
               alloc_local (d2, offset);
   }
   else if (CmmIfStat * s = stat->toIfStat ())
   {
      scan_locals (s->cond, offset, max_offset);   // if (T * x = e)
      scan_locals (s->then_stat, offset, max_offset);
      scan_locals (s->else_stat, offset, max_offset);
   }
   else if (CmmWhileStat * s = stat->toWhileStat ())
   {
      scan_locals (s->cond, offset, max_offset);   // while (T * x = e)
      scan_locals (s->body, offset, max_offset);
   }
   else if (CmmDoStat * s = stat->toDoStat ()) scan_locals (s->body, offset, max_offset);
   else if (CmmSwitchStat * s = stat->toSwitchStat ())
   {
      scan_locals (s->cond, offset, max_offset);   // switch (int k = f ())
      scan_locals (s->body, offset, max_offset);
   }
   else if (CmmForStat * s = stat->toForStat ())
   {
      long save = offset;
      scan_locals (s->from_expr, offset, max_offset);
      scan_locals (s->body, offset, max_offset);
      if (offset > max_offset) max_offset = offset;
      offset = save;
   }
   if (offset > max_offset) max_offset = offset;
}

/* inicializace seznamem na adrese addr: pole, struktura (polozky v poradi), hodnota
   (i vnorene - pole struktur { { 1, "a" }, { 2, "b" } }) */
void Basic::init_items (char * addr, CmmType * type, CmmInitItem * init)
{
   if (CmmInitList * list = init->toInitList ())
   {
      if (is_array_type (type))
      {
         CmmType * et = elem_type (type);
         long es = type_size (et);
         long off = 0;
         for (CmmInitItem * it = list->first; it != nullptr; it = it->next)
         {
            init_items (addr + off, et, it);
            off += es;
         }
      }
      else if (CmmClass * cls = class_of_type (type))
      {
         set_vptr (addr, cls);
         CmmInitItem * it = list->first;
         if (cls->members != nullptr)
            for (CmmItem * item = cls->members->first; item != nullptr && it != nullptr; item = item->next)
               if (CmmSimpleDecl * f = item->toSimpleDecl ())
                  if (is_field (f))
                  {
                     long unit_off = 0, unit_size = 0, shift = 0, width = 0;
                     CmmInitSimple * one = it->toInitSimple ();
                     if (one != nullptr && one->inner_expr != nullptr && c_bit_field (f, unit_off, unit_size, shift, width))
                        store_bits (addr + field_offset (f), f, convert (eval (one->inner_expr), type_of (one->inner_expr), f->item_type));
                     else
                        init_items (addr + field_offset (f), f->item_type, it);
                     it = it->next;
                  }
      }
      else if (list->first != nullptr)
         init_items (addr, type, list->first);   // int x = { 5 };
      return;
   }
   CmmInitSimple * s = init->toInitSimple ();
   if (s == nullptr) return;
   CmmExpr * e = s->inner_expr;
   if (is_array_type (type) && e->kind == stringValue)
   {
      // char t [] = "abc";  (i polozka struktury)
      string text = string_bytes (e->toStringValue ());
      memcpy (addr, text.c_str (), text.length () + 1);
      return;
   }
   store (addr, type, convert (eval (e), type_of (e), type));
}

/* ---- bit fields (unsigned a : 3;) of the classes with the layout of the ABI: c_bit_field of
        cmm-classes.cc gives the unit a member is read and written through; addr is the
        address of that unit (the offset of the member) ---- */

CmmSimpleDecl * Basic::bit_field_of (CmmExpr * e)
{
   while (e != nullptr && e->kind == subexprExpr) e = e->toSubexprExpr ()->param;
   if (e == nullptr) return nullptr;
   CmmSimpleDecl * field = nullptr;
   if ((e->kind == simpleName || e->kind == compoundName) && e->item_decl != nullptr && is_field (e->item_decl)) field = e->item_decl->toSimpleDecl ();
   else if (e->kind == fieldExpr || e->kind == ptrFieldExpr) field = access_field (e->toAccessExpr ());
   if (field == nullptr || field->width == nullptr || ! is_field (field)) return nullptr;
   long unit_off = 0, unit_size = 0, shift = 0, width = 0;
   return c_bit_field (field, unit_off, unit_size, shift, width) ? field : nullptr;
}

value_t Basic::load_bits (char * addr, CmmSimpleDecl * field)
{
   if (throwing) return 0;
   long unit_off = 0, unit_size = 0, shift = 0, width = 0;
   c_bit_field (field, unit_off, unit_size, shift, width);
   unsigned long long unit = 0;
   memcpy (& unit, addr, unit_size);
   unsigned long long v = unit >> shift;
   if (width < 64) v = v & ((1ULL << width) - 1);
   CmmType * type = field->item_type;
   CmmType * plain = strip_type (type);
   CmmSimpleType * st = plain != nullptr ? plain->toSimpleType () : nullptr;
   bool sign = ! is_unsigned_type (type) && ! (st != nullptr && st->a_bool) && plain != nullptr && plain->toEnum () == nullptr;
   if (sign && width < 64 && (v & (1ULL << (width - 1))) != 0) v = v | ~ ((1ULL << width) - 1);
   return (value_t) v;
}

void Basic::store_bits (char * addr, CmmSimpleDecl * field, value_t v)
{
   if (throwing) return;
   long unit_off = 0, unit_size = 0, shift = 0, width = 0;
   c_bit_field (field, unit_off, unit_size, shift, width);
   unsigned long long unit = 0;
   memcpy (& unit, addr, unit_size);
   unsigned long long mask = (width < 64 ? (1ULL << width) - 1 : ~ 0ULL) << shift;
   unit = (unit & ~ mask) | (((unsigned long long) v << shift) & mask);
   memcpy (addr, & unit, unit_size);
}

/* the value of the l-value e at addr, and a new value for it */
value_t Basic::load_lv (char * addr, CmmType * type, CmmExpr * e)
{
   if (CmmSimpleDecl * bf = bit_field_of (e)) return load_bits (addr, bf);
   return load (addr, type);
}

void Basic::store_lv (char * addr, CmmType * type, value_t v, CmmExpr * e)
{
   if (CmmSimpleDecl * bf = bit_field_of (e)) store_bits (addr, bf, v);
   else store (addr, type, v);
}

/* inicializace promenne na adrese addr (pamet je vynulovana) */
void Basic::init_variable (CmmSimpleDecl * decl, char * addr)
{
   if (decl->temp_storage)
   {
      // lower_cond_temps: misto je vynulovane, hodnotu da CmmTempInitStat (prvky pole: elem_init)
      if (decl->elem_init != nullptr)
         for (CmmItem * item = decl->elem_init->first; item != nullptr; item = item->next)
            exec (item);
      return;
   }
   CmmType * type = decl->item_type;
   bool ref = is_ref_decl (decl);
   CmmExpr * lim = nullptr;
   CmmClass * arr_cls = ref ? nullptr : class_of_array (type, lim);
   if (! ref && is_cpp_object (type))
   {
      // objekt tridy C++: T x = y; T x (args); T x = f (); (basic-cpp.inc)
      Sequence <CmmExpr *> cons;
      for (int i = 0; i < decl->construction_list.size (); i++)
         cons.add (decl->construction_list.get (i));
      cpp_init_object (addr, class_of_type (type), simple_init (decl), cons);
      return;
   }
   if (! ref && (is_object_type (type) || (arr_cls != nullptr && is_object_type (arr_cls))))
   {
      // objekt: T x = y (kopie), T x = { ... }, T x (args), T x = 5 (konstruktor)
      CmmClass * cls = class_of_type (type);
      CmmExpr * value = simple_init (decl);
      Sequence <CmmExpr *> args;
      for (int i = 0; i < decl->construction_list.size (); i++)
         args.add (decl->construction_list.get (i));
      if (decl->init != nullptr && decl->init->value != nullptr && decl->init->value->toInitList () != nullptr)
      {
         init_items (addr, type, decl->init->value);
         return;
      }
      if (cls != nullptr && value == nullptr && args.size () == 1 && is_object_type (args.get (0)->item_type))
      {
         // T x (y) bez konstruktoru s jednim parametrem: kopie
         Sequence <CmmSimpleDecl *> ctors;
         constructors (cls, ctors);
         bool one = false;
         for (int i = 0; i < ctors.size (); i++)
         {
            int req;
            int cnt = param_count (ctors.get (i), req);
            if (req <= 1 && cnt >= 1) one = true;
         }
         if (! one) value = args.get (0);
      }
      if (cls != nullptr && value != nullptr && is_object_type (value->item_type))
      {
         move_or_copy (addr, (char *) eval (value), type);   // docasny objekt (vysledek funkce) se presune
         return;
      }
      if (value != nullptr) args.add (value);   // T x = 5;
      construct (addr, type, args);
      return;
   }
   if (decl->init == nullptr || decl->init->value == nullptr) return;
   if (decl->init->value->toInitList () != nullptr)
   {
      // int a [3] = { 1, 2, 3 };  Point p [2] = { { 1, 2 }, { 3, 4 } };
      init_items (addr, type, decl->init->value);
      return;
   }
   CmmExpr * value = simple_init (decl);
   if (value == nullptr) return;
   if (ref)
      * (char * *) addr = addr_of (value);
   else
      init_items (addr, type, decl->init->value);
}

/* typ vyrazu (doplnuje comp.cc - resolve_types) */
CmmType * Basic::type_of (CmmExpr * e)
{
   return e == nullptr ? nullptr : e->item_type;
}

/* hodnota typu from na typ to (cela cisla <=> double, float) */
value_t Basic::convert (value_t v, CmmType * from, CmmType * to)
{
   if (from == nullptr || to == nullptr) return v;
   bool rf = is_real_type (from);
   bool rt = is_real_type (to);
   if (rt && ! rf)
   {
      if (is_pointer_type (from) || is_array_type (from) || is_object_type (from)) return v;
      double d = to_double (v, from);
      if (is_float_type (to)) d = (float) d;
      return d2v (d);
   }
   if (! rt && rf)
   {
      if (is_pointer_type (to) || is_array_type (to) || is_object_type (to)) return v;
      value_t i = (value_t) v2d (v);
      if (is_char_type (to)) i = (signed char) i;
      return i;
   }
   if (rt && rf && is_float_type (to) && ! is_float_type (from))
      return d2v ((float) v2d (v));
   if (! rt)
   {
      // cele cislo na typ to jako v C: bool - nenulove, int / short / char - orezani
      CmmSimpleType * st = simple_type (to);
      if (st != nullptr && st->a_bool && ! is_pointer_type (to)) return v != 0;
      v = c_int_fit (v, to);
   }
   return v;
}

/* velikost skalarni hodnoty v pameti: 1, 2, 4 nebo 8 (float 4, double a ukazatel 8) */
int Basic::scalar_size (CmmType * type)
{
   CmmType * t = strip_type (type);
   if (t == nullptr) return 8;
   if (t->toEnum () != nullptr) return 4;
   if (CmmSimpleType * st = t->toSimpleType ())
   {
      if (st->a_float && ! st->a_double) return 4;
      if (st->a_double || st->a_long_double) return 8;
      long n = c_type_size (t);
      return n == 1 || n == 2 || n == 4 ? (int) n : 8;
   }
   if (t->toName () != nullptr && spec_type (t) != t) return scalar_size (spec_type (t));
   return 8;
}

/* hodnota z pameti: char, bool, short, int po svych bajtech, rozsirena podle typu */
value_t Basic::load (char * addr, CmmType * type)
{
   if (throwing) return 0;   // exception: the rest of the expression is not evaluated
   if (is_array_type (type)) return (value_t) addr; // jmeno pole = adresa
   if (is_object_type (type)) return (value_t) addr; // objekt: adresa
   if (is_float_type (type))
   {
      float f = 0;
      memcpy (&f, addr, 4);   // float 4 bajty, hodnota jako double
      return d2v (f);
   }
   int n = scalar_size (type);
   if (n == 8) return * (value_t *) addr;   // long, ukazatel, double
   value_t v = 0;
   memcpy (&v, addr, n);
   return c_int_fit (v, type);
}

void Basic::store (char * addr, CmmType * type, value_t v)
{
   if (throwing) return;
   if (is_object_type (type)) { copy_value (addr, (char *) v, type); return; }
   if (is_float_type (type))
   {
      float f = (float) v2d (v);
      memcpy (addr, &f, 4);   // float 4 bajty
      return;
   }
   int n = scalar_size (type);
   if (n == 8) * (value_t *) addr = v;
   else memcpy (addr, &v, n);   // char, bool, short, int (little endian)
}

/* ======================================================================

   Tridy

   ====================================================================== */

bool Basic::is_object_type (CmmType * type)
{
   if (type == nullptr || type->toPointerDeclarator () != nullptr) return false;
   CmmClass * cls = class_of_type (type);
   return cls != nullptr;
}

/* jako v C: [baze] [vptr] [polozky s prirozenym zarovnanim] (cmm-classes.cc) */
void Basic::class_layout (CmmClass * cls)
{
   c_class_layout (cls);
}

long Basic::class_size (CmmClass * cls)
{
   return c_class_size (cls);
}

long Basic::field_offset (CmmSimpleDecl * field)
{
   if (member_class (field) == nullptr) fail ("Unknown field " + field->item_name);
   return c_field_offset (field);
}

long Basic::vptr_offset (CmmClass * cls)
{
   return c_vptr_offset (cls);
}

/* ve vptr je trida dynamickeho typu */
void Basic::set_vptr (char * obj, CmmClass * cls)
{
   if (cls == nullptr || ! has_vptr (cls)) return;
   * (CmmClass * *) (obj + vptr_offset (cls)) = cls;
}

CmmClass * Basic::dynamic_class (char * obj, CmmClass * cls)
{
   if (obj == nullptr || cls == nullptr || ! has_vptr (cls)) return cls;
   CmmClass * dyn = * (CmmClass * *) (obj + vptr_offset (cls));
   return dyn != nullptr ? dyn : cls;
}

/* kopie objektu: polozky po bajtech, vptr podle ciloveho (statickeho) typu */
/* kopie objektu tridy s vlastnim kopirovacim konstruktorem (jako cminirt CM_T_UOBJ) */
void Basic::user_copy (char * dst, char * src, CmmClass * cls, CmmSimpleDecl * uc)
{
   Sequence <value_t> values;
   values.add ((value_t) src);   // const T & - adresa
   set_vptr (dst, cls);
   run_ctor (cls, uc, dst, values);
}

void Basic::copy_value (char * dst, char * src, CmmType * type)
{
   CmmClass * cls = class_of_type (type);
   if (cls == nullptr || dst == src) return;
   if (is_cpp_class (cls)) { cpp_copy_object (dst, src, cls); return; }   // kopirovaci konstruktor C++
   if (CmmSimpleDecl * uc = user_copy_ctor (cls)) { user_copy (dst, src, cls, uc); return; }
   memmove (dst, src, class_size (cls));
   set_vptr (dst, cls);
   if (owns_value (type)) fix_copy (dst, type);   // vlastni kopie polozek
}

/* ======================================================================

   Objekty v polozkach a prvcich (jako cminirt cm_drop / cm_copy, ale podle
   typu CmmType)

   ====================================================================== */

/* hodnota je objekt s vlastni kopii nebo destruktorem */
bool Basic::owns_value (CmmType * type)
{
   if (type == nullptr || type->toReferenceDeclarator () != nullptr || is_pointer_type (type) || is_array_type (type))
      return false;
   CmmClass * cls = class_of_type (type);
   // a class with a destructor is owned too: its copies (range-for, container elements) are destroyed
   return is_object_type (type) && ! is_cpp_class (cls) && (class_needs_copy (cls) || needs_dtor (cls));
}

/* bitova kopie hodnoty na p => vlastni: kopirovaci konstruktor, jinak vlastni kopie polozek */
void Basic::fix_copy (char * p, CmmType * type)
{
   if (! owns_value (type)) return;
   CmmClass * cls = class_of_type (type);
   if (CmmSimpleDecl * uc = user_copy_ctor (cls))
   {
      // vlastni kopirovaci konstruktor: zdroj je docasna bitova kopie
      long size = class_size (cls);
      char * tmp = (char *) malloc (size > 0 ? size : 1);
      memcpy (tmp, p, size);
      user_copy (p, tmp, cls, uc);
      free (tmp);
      return;
   }
   // a base with its own copy constructor: the base as a whole (as C++), then the table of
   // the class again; then the members, those of the bases first
   Sequence <CmmClass *> chain;
   CmmClass * whole = nullptr;
   copy_chain (cls, chain, whole);
   if (whole != nullptr)
   {
      fix_copy (p, whole);
      set_vptr (p, cls);
   }
   for (int ci = 0; ci < chain.size (); ci ++)
   {
      CmmClass * c = chain.get (ci);
      if (c->members != nullptr)
         for (CmmItem * item = c->members->first; item != nullptr; item = item->next)
            if (CmmSimpleDecl * f = item->toSimpleDecl ())
               if (is_field (f) && ! is_ref_decl (f))
               {
                  if (owns_value (f->item_type))
                     fix_copy (p + field_offset (f), f->item_type);
                  else
                  {
                     CmmExpr * lim = nullptr;
                     CmmClass * ec = class_of_array (f->item_type, lim);
                     if (ec != nullptr && owns_value (ec) && lim != nullptr)
                        for (long i = 0; i < eval (lim); i++)
                           fix_copy (p + field_offset (f) + i * class_size (ec), ec);
                  }
               }
   }
}

/* konec stare hodnoty na p pri prirazeni: destruktor jen objektum s vlastnim
   kopirovacim konstruktorem, i vnorenym */
void Basic::drop_value (char * p, CmmType * type)
{
   if (! owns_value (type)) return;
   if (user_copy_ctor (class_of_type (type)) != nullptr) { destruct (p, type); return; }   // vlastni kopie: destruktor
   CmmClass * cls = class_of_type (type);
   // (the old value is ended from its last part: the members of the class, those of its
   //  bases, the base with its own copy constructor as a whole)
   Sequence <CmmClass *> chain;
   CmmClass * whole = nullptr;
   copy_chain (cls, chain, whole);
   for (int ci = chain.size () - 1; ci >= 0; ci --)
   {
      CmmClass * c = chain.get (ci);
      if (c->members != nullptr)
         for (CmmItem * item = c->members->first; item != nullptr; item = item->next)
            if (CmmSimpleDecl * f = item->toSimpleDecl ())
               if (is_field (f) && ! is_ref_decl (f) && owns_value (f->item_type))
                  drop_value (p + field_offset (f), f->item_type);
   }
   if (whole != nullptr) destruct (p, whole);
}

/* docasna hodnota (vysledek funkce) na adrese src - presune se (bez destruktoru na konci vyrazu) */
bool Basic::take_temp (char * src)
{
   for (int i = cpp_live.size () - 1; i >= 0; i--)
      if (cpp_live [i].addr == src && cpp_live [i].type != nullptr && ! cpp_live [i].moved)
      {
         cpp_live [i].moved = true;
         return true;
      }
   return false;
}

/* a = b with objects, as C++ (cmm-classes.cc user_copy_assign; decided 2026-12-26): the
   operator = of the class, or its bases and members one after another - those that need it
   by the assignment of their class, the bytes between them copied. No constructor and no
   destructor of the target; a temporary on the right side is destroyed as any other. */
void Basic::assign_object (char * dst, char * src, CmmClass * cls)
{
   if (throwing || dst == src) return;
   long size = c_class_data_end (cls);   // (not the padding at the end: a derived class may have members there)
   if (CmmSimpleDecl * ua = user_copy_assign (cls))
   {
      Sequence <value_t> values;
      values.add ((value_t) src);   // const T & - adresa
      call_method (ua, dst, values, false);
      return;
   }
   if (! class_needs_assign (cls)) { memmove (dst, src, size); return; }
   long pos = 0;
   Sequence <CmmSimpleDecl *> fields;
   assign_fields (cls, fields);
   CmmClass * base = base_class (cls);
   if (base != nullptr && class_needs_assign (base))
   {
      long end = class_size (base);
      for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * f = item->toSimpleDecl ())
            if (is_field (f) && field_offset (f) < end) end = field_offset (f);
      assign_object (dst, src, base);
      pos = end;
   }
   for (int i = 0; i < fields.size (); i++)
   {
      CmmSimpleDecl * f = fields.get (i);
      CmmExpr * lim = nullptr;
      CmmClass * fc = nullptr;
      long n = 1;
      if (is_array_type (f->item_type))
      {
         fc = class_of_array (f->item_type, lim);
         n = lim != nullptr ? (long) eval (lim) : 0;
      }
      else fc = class_of_type (f->item_type);
      long fo = field_offset (f);
      if (fo > pos) memmove (dst + pos, src + pos, fo - pos);
      for (long k = 0; k < n; k++)
         assign_object (dst + fo + k * class_size (fc), src + fo + k * class_size (fc), fc);
      pos = fo + n * class_size (fc);
   }
   if (size > pos) memmove (dst + pos, src + pos, size - pos);
}

void Basic::assign_value (char * dst, char * src, CmmType * type)
{
   if (throwing) return;
   if (dst == src) return;
   CmmClass * cls = class_of_type (type);
   // (the class of the dynamic type of the target stays: Base & r = derived; r = b;)
   CmmClass * keep = cls != nullptr && has_vptr (cls) ? * (CmmClass * *) (dst + vptr_offset (cls)) : nullptr;
   assign_object (dst, src, cls);
   if (keep != nullptr) * (CmmClass * *) (dst + vptr_offset (cls)) = keep;
}

/* polozka o.f, p->f (i u objektu neznameho typu navazal comp.cc - resolve_types) */
CmmSimpleDecl * Basic::access_field (CmmAccessExpr * access)
{
   CmmDecl * decl = access->field_name->item_decl;
   if (decl == nullptr) decl = access->item_decl;
   CmmSimpleDecl * field = convSimpleDecl (decl);
   if (field == nullptr) fail ("Unknown field " + get_simple_name (access->field_name));
   return field;
}

/* adresa polozky objektu obj (staticka polozka - globalni promenna); reference: cil */
char * Basic::field_addr (CmmSimpleDecl * field, char * obj)
{
   if (is_static_field (field) || ! is_field (field))
   {
      BasicVar * v = var_of (field);
      if (v == nullptr) fail ("Unknown field " + field->item_name);
      return var_addr (v);
   }
   if (obj == nullptr) fail ("Field without object: " + field->item_name);
   char * a = obj + field_offset (field);
   if (is_ref_decl (field)) a = * (char * *) a;
   return a;
}

/* ramec metody, konstruktoru nebo funkce: parametry a lokalni promenne */
BasicFunc * Basic::frame_func (CmmSimpleDecl * defn)
{
   if (func_of_decl.contains (defn)) return func_of_decl.get (defn);
   BasicFunc * f = new BasicFunc;
   f->decl = defn;
   long offset = 0;
   bool vararg;
   param_list (defn, f->params, vararg);
   for (size_t k = 0; k < f->params.size (); k++)
   {
      alloc_local (f->params [k], offset);
      BasicVar * v = var_of (f->params [k]);
      v->is_array = false;   // int a [] - ukazatel
   }
   long max_offset = offset;
   scan_locals (defn->body, offset, max_offset);
   f->frame_size = max_offset;
   func_of_decl.store (defn, f);
   return f;
}

/* implicitni hodnota parametru inx (z prototypu ji do definice doplnil comp.cc - resolve_defaults) */
CmmExpr * Basic::default_value (CmmSimpleDecl * func, int inx)
{
   CmmItemSect * plist = params_of (func);
   int k = 0;
   if (plist != nullptr)
      for (CmmItem * p = plist->first; p != nullptr; p = p->next)
         if (CmmSimpleDecl * pd = p->toSimpleDecl ())
         {
            if (pd->item_name == "" || is_void_param (pd)) continue;
            if (k ++ == inx && simple_init (pd) != nullptr) return simple_init (pd);
         }
   return nullptr;
}

/* argument parametru reference: adresa l-hodnoty, jinak docasne misto
   (const string & s = "abc", const T & x = f ()) */
char * Basic::ref_arg (CmmSimpleDecl * param, CmmExpr * x)
{
   if (is_lvalue_expr (x)) return addr_of (x);
   CmmType * pt = strip_type (param->item_type);
   if (is_object_type (pt)) return (char *) eval (x);   // objekt: adresa
   char * t = (char *) calloc (1, 16);
   own_temp (t, nullptr);   // uvolni se na konci celeho vyrazu
   store (t, pt, convert (eval (x), type_of (x), pt));
   return t;
}

/* argumenty volani (v ramci volajiciho): reference - adresa, objekt hodnotou - adresa
   (kopie v ramci volaneho), chybejici - implicitni hodnoty */
void Basic::eval_args (CmmSimpleDecl * func, Sequence <CmmExpr *> & exprs, Sequence <value_t> & values)
{
   Sequence <CmmSimpleDecl *> params;
   bool vararg = false;
   param_list (func, params, vararg);
   for (size_t i = 0; i < exprs.size (); i++)
   {
      CmmExpr * x = exprs [i];
      if (i < params.size () && is_ref_decl (params [i]))
         values.add ((value_t) ref_arg (params [i], x));
      else if (i < params.size () && class_of_type (params [i]->item_type) != nullptr &&
               class_of_type (params [i]->item_type)->item_name == "QString" && ! is_object_type (type_of (x)))
      {
         // "text" => QString ("text"): object conversion through its constructor
         CmmType * target = params [i]->item_type;
         char * p = temp_object (target);
         own_temp (p, target);
         Sequence <CmmExpr *> one;
         one.add (x);
         construct (p, target, one);
         values.add ((value_t) p);
      }
      else if (i < params.size ())
         values.add (convert (eval (x), type_of (x), params [i]->item_type));
      else
         values.add (eval (x));   // ... (printf): double zustava double
   }
   if (func != nullptr)
      for (size_t i = exprs.size (); i < params.size (); i++)
      {
         CmmExpr * dv = default_value (func, i);
         if (dv == nullptr) fail ("Missing argument: " + params [i]->item_name);
         if (is_ref_decl (params [i])) values.add ((value_t) ref_arg (params [i], dv));
         else values.add (convert (eval (dv), type_of (dv), params [i]->item_type));
      }
}

/* argumenty polozky nebo baze z inicializacniho seznamu konstruktoru */
void Basic::member_args (CmmCtorInitializer * init, string name, Sequence <CmmExpr *> & args)
{
   if (init != nullptr)
      for (CmmMemberInitializer * m = init->first; m != nullptr; m = m->next)
         if (m->simp_name != nullptr && m->simp_name->id == name && m->params != nullptr)
            for (CmmItem * a = m->params->first; a != nullptr; a = a->next)
               if (CmmExpr * x = a->toExpr ())
                  args.add (x);
}

/* objekt nebo pole objektu na adrese addr; args v aktualnim ramci */
void Basic::construct (char * addr, CmmType * type, Sequence <CmmExpr *> & args)
{
   CmmClass * cls = class_of_type (type);
   if (cls != nullptr && is_cpp_class (cls) && is_cpp_object (type))
   {
      cpp_exec (cpp_plan_ctor (complete_class (cls), args), addr);   // konstruktor C++
      return;
   }
   if (cls != nullptr)
   {
      set_vptr (addr, cls);
      if (! needs_ctor (cls)) return;
      Sequence <CmmSimpleDecl *> ctors;
      constructors (cls, ctors);
      CmmSimpleDecl * ctor = nullptr;
      if (ctors.size () > 0)
      {
         int ctor_index = find_ctor (cls, args.size (), & args);
         if (ctor_index < 0)
         {
            // One constructor of the right arity: eval_args can still perform an
            // object conversion (const char * => QString) rejected by ov_score.
            int matches = 0;
            for (int i = 0; i < ctors.size (); i++)
            {
               int required = 0;
               int count = param_count (ctors [i], required);
               if (required <= args.size () && args.size () <= count) { ctor_index = i; matches ++; }
            }
            if (matches != 1) ctor_index = -1;
         }
         if (ctor_index < 0) ctor_index = select_ctor (cls, args.size (), nullptr, nullptr, & args);
         ctor = ctors.get (ctor_index);
      }
      Sequence <value_t> values;
      eval_args (ctor, args, values);
      run_ctor (cls, ctor, addr, values);
      return;
   }
   CmmExpr * lim = nullptr;
   cls = class_of_array (type, lim);
   if (cls != nullptr && needs_ctor (cls))
   {
      long n = eval (lim);
      long size = class_size (cls);
      Sequence <CmmExpr *> none;
      for (long i = 0; i < n; i++)
         construct (addr + i * size, cls, none);
   }
}

/* konstruktor: baze, vptr, polozky (inicializacni seznam, inicializace ve tride), telo */
void Basic::run_ctor (CmmClass * cls, CmmSimpleDecl * ctor, char * obj, Sequence <value_t> & values)
{
   CmmSimpleDecl * defn = ctor == nullptr ? nullptr : definition (cls, ctor);
   CmmCtorInitializer * init = nullptr;
   if (defn != nullptr)
      if (CmmConstructorDecl * c = defn->toConstructorDecl ())
         init = c->ctor_init;
   if (init == nullptr && ctor != nullptr)
      if (CmmConstructorDecl * c = ctor->toConstructorDecl ())
         init = c->ctor_init;
   CmmSimpleDecl * pdecl = defn != nullptr ? defn : ctor;

   // ramec konstruktoru: parametry (inicializacni seznam je pouziva)
   char * save_frame = frame;
   char * save_this = this_obj;
   CmmType * save_result = cur_result;
   BasicFunc * f = pdecl != nullptr ? frame_func (pdecl) : nullptr;
   frame = (char *) calloc (1, (f != nullptr ? f->frame_size : 0) + 8);
   this_obj = obj;
   cur_result = nullptr;
   CmmClass * save_class = cpp_current_class;
   cpp_current_class = cls;   // implicitni this ve tride odvozene od tridy C++
   // parametry hodnotou rusi CmmDestroyStat v tele (lower-lifetime.cc); kopie objektu C++ rusi volajici
   if (f != nullptr)
      for (size_t i = 0; i < values.size () && i < f->params.size (); i++)
      {
         BasicVar * v = var_of (f->params [i]);
         CmmType * pt = f->params [i]->item_type;
         if (v->is_ref || is_array_type (pt)) * (value_t *) var_addr (v) = values [i];
         else
            store (var_addr (v), pt, values [i]);
      }

   /* baze */
   CmmClass * base = base_class (cls);
   if (base != nullptr)
   {
      Sequence <CmmExpr *> args;
      member_args (init, base->item_name, args);
      int temps = cpp_full_begin ();
      construct (obj, base, args);
      cpp_full_end (temps);
      if (cpp_base_class_common (cls) != nullptr)
         cpp_derived_vtable (cls, obj);   // baze trida C++ (Qt): vlastni kopie vtable
   }

   /* ukazatel na tridu (virtualni metody v tele konstruktoru: tato trida) */
   set_vptr (obj, cls);

   /* polozky */
   if (cls->members != nullptr)
      for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * field = item->toSimpleDecl ())
            if (is_field (field))
            {
               Sequence <CmmExpr *> args;
               member_args (init, field->item_name, args);
               char * a = obj + field_offset (field);
               int temps = cpp_full_begin ();
               if (is_ref_decl (field))
               {
                  // adresa z : r (x) nebo z inicializatoru ve tride (T & r = x;)
                  CmmExpr * e = args.size () > 0 ? args.get (0) : simple_init (field);
                  if (e != nullptr) * (char * *) a = addr_of (e);
               }
               else if (class_of_type (field->item_type) != nullptr && is_object_type (field->item_type))
               {
                  CmmClass * fc = class_of_type (field->item_type);
                  CmmItemSect * ps = nullptr;
                  if (init != nullptr)
                     for (CmmMemberInitializer * m = init->first; m != nullptr; m = m->next)
                        if (m->simp_name != nullptr && m->simp_name->id == field->item_name) ps = m->params;
                  if (copy_init (fc, ps) != nullptr)
                  {
                     // a (x) - kopie objektu (i odvozene tridy - cast baze, vptr baze)
                     copy_value (a, (char *) eval (args.get (0)), field->item_type);
                     if (class_of_type (args.get (0)->item_type) != fc) set_vptr (a, fc);
                  }
                  else
                  {
                     if (args.size () == 0)
                        field_default_args (field, args);   // string name = "shape"; - hodnota ze tridy
                     construct (a, field->item_type, args);
                  }
               }
               else if (is_array_type (field->item_type))
               {
                  Sequence <CmmExpr *> none;
                  construct (a, field->item_type, none);
               }
               else if (args.size () > 0 || simple_init (field) != nullptr)
               {
                  CmmExpr * e = args.size () > 0 ? args.get (0) : simple_init (field);
                  long unit_off = 0, unit_size = 0, shift = 0, width = 0;
                  if (c_bit_field (field, unit_off, unit_size, shift, width))
                     store_bits (a, field, convert (eval (e), type_of (e), field->item_type));
                  else
                     store (a, field->item_type, convert (eval (e), type_of (e), field->item_type));
               }
               cpp_full_end (temps);
            }

   /* telo */
   if (defn != nullptr && defn->body != nullptr)
      exec (defn->body);

   free (frame);
   frame = save_frame;
   this_obj = save_this;
   cur_result = save_result;
   cpp_current_class = save_class;
}

void Basic::destruct (char * addr, CmmType * type)
{
   CmmClass * cls = class_of_type (type);
   if (cls != nullptr && is_cpp_object (type))
   {
      cpp_dtor_at (complete_class (cls), addr);   // objekt tridy C++
      return;
   }
   if (cls != nullptr)
   {
      if (is_object_type (type) && needs_dtor (cls)) run_dtor (cls, addr);
      return;
   }
   CmmExpr * lim = nullptr;
   cls = class_of_array (type, lim);
   if (cls != nullptr && needs_dtor (cls))
   {
      long n = eval (lim);
      long size = class_size (cls);
      for (long i = n - 1; i >= 0; i--)
         run_dtor (cls, addr + i * size);
   }
}

/* destruktor: vptr, telo, polozky (obracene), baze */
void Basic::run_dtor (CmmClass * cls, char * obj)
{
   CmmSimpleDecl * dtor = user_destructor (cls);
   CmmSimpleDecl * defn = dtor == nullptr ? nullptr : definition (cls, dtor);
   set_vptr (obj, cls);
   if (defn != nullptr && defn->body != nullptr)
   {
      Sequence <value_t> none;
      call_function (frame_func (defn), none, obj);
   }
   Sequence <CmmSimpleDecl *> fields;
   if (cls->members != nullptr)
      for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * field = item->toSimpleDecl ())
            if (is_field (field) && ! is_ref_decl (field))
               fields.add (field);
   for (size_t i = fields.size (); i > 0; i--)
      destruct (obj + field_offset (fields [i - 1]), fields [i - 1]->item_type);
   CmmClass * base = base_class (cls);
   if (cpp_base_class_common (cls) != nullptr)
      cpp_dtor_at (complete_class (base), obj);   // destruktor baze C++ (D1)
   else if (base != nullptr && has_dtor_function (base))
      run_dtor (base, obj);
}

void Basic::register_dtor (Sequence <BasicDtor> & list, char * addr, CmmType * type)
{
   CmmExpr * lim = nullptr;
   CmmClass * cls = class_of_type (type);
   if (cls == nullptr) cls = class_of_array (type, lim);
   if (cls != nullptr && is_cpp_class (cls) && ! is_cpp_object (type)) return;   // pole objektu C++ - ne
   if (cls == nullptr || (! needs_dtor (cls) && ! is_cpp_class (cls))) return;
   if (lim == nullptr && ! is_object_type (type)) return;
   BasicDtor d;
   d.addr = addr;
   d.type = type;
   list.add (d);
}

/* CmmDestroyStat (lower-lifetime.cc): end of one local variable or parameter by value
   (object: destructor) */
void Basic::destroy_local (CmmSimpleDecl * decl)
{
   BasicVar * v = var_of (decl);
   if (v == nullptr || v->global || v->is_ref) return;
   char * a = var_addr (v);
   destruct (a, decl->item_type);
}

/* metoda: this = obj; virtualni podle tridy dynamickeho typu */
value_t Basic::call_method (CmmSimpleDecl * func, char * obj, Sequence <value_t> & values, bool is_virtual)
{
   CmmClass * cls = member_class (func);
   if (is_virtual && obj != nullptr && func->virtual_method)
   {
      CmmClass * dyn = dynamic_class (obj, cls);
      if (dyn != nullptr && func->virtual_index < dyn->virtual_methods.size ())
      {
         CmmSimpleDecl * impl = dyn->virtual_methods.get (func->virtual_index);
         if (impl != nullptr)
         {
            func = impl;
            cls = member_class (impl);
         }
      }
   }
   if (is_pure (func) && definition (cls, func) == nullptr) fail ("Pure virtual method called: " + func->item_name);
   CmmSimpleDecl * defn = definition (cls, func);
   if (defn == nullptr || defn->body == nullptr) fail ("Method without body: " + func->item_name);
   return call_function (frame_func (defn), values, is_static_decl (func) ? nullptr : obj);
}

/* docasny objekt (T (args), vysledek funkce): uvolni se na konci celeho vyrazu
   (own_temp, cpp_own_result - basic-cpp.inc) */
char * Basic::temp_object (CmmType * type)
{
   CmmClass * cls = class_of_type (type);
   long size = cls != nullptr ? class_size (cls) : type_size (type);
   return (char *) calloc (1, size + 8);
}

value_t Basic::eval_new (CmmNewExpr * n)
{
   CmmNewTypeId * ti = n->type1;
   if (ti == nullptr) fail ("Unsupported new");
   bool ptr = ti->ptr != nullptr && ti->ptr->first != nullptr;
   CmmType * type = spec_type (ti->type_spec);
   long size = ptr ? 8 : type_size (type);
   CmmClass * cls = ptr ? nullptr : class_of_type (type);
   Sequence <CmmExpr *> args;
   if (n->init_list != nullptr)
      for (CmmItem * a = n->init_list->first; a != nullptr; a = a->next)
         if (CmmExpr * x = a->toExpr ())
            args.add (x);
   if (ti->first != nullptr)
   {
      // new T [n]: vynulovana pamet, objekty konstruktorem
      long count = eval (ti->first->value);
      char * p = (char *) calloc (count > 0 ? count : 1, size);
      if (cls != nullptr)
      {
         Sequence <CmmExpr *> none;
         for (long i = 0; i < count; i++) construct (p + i * size, cls, none);
      }
      return (value_t) p;
   }
   if (cls != nullptr && is_cpp_class (cls))
   {
      // QObject: QUiLoader / QMetaObject (basicqt.so); ostatni tridy libffi
      CppNode * plan = cpp_plan_ctor (complete_class (cls), args);
      char * qt = cpp_qt_create (plan);
      if (qt != nullptr) return (value_t) qt;
      // objekt tridy C++: presna velikost
      long exact = 0;
      bool ok = false;
      StrToLong (cpp_size (cls), exact, ok);
      char * q = cpp_operator_new (exact > 0 ? exact : size);   // operator new (Qt maze operatorem delete)
      construct (q, cls, args);
      return (value_t) q;
   }
   char * p = (char *) calloc (1, size + 8);
   if (cls != nullptr) construct (p, cls, args);
   else if (args.size () == 1) store (p, type, convert (eval (args.get (0)), type_of (args.get (0)), type));   // new int (5)
   return (value_t) p;
}

value_t Basic::eval_delete (CmmDeleteExpr * d)
{
   char * p = (char *) eval (d->param);
   if (p == nullptr) return 0;
   CmmClass * cls = class_of_ptr (d->param->item_type);
   if (cls != nullptr && is_cpp_class (cls) && ! d->a_array)
   {
      cpp_delete_object (cls, p);   // mazaci destruktor z vtable
      return 0;
   }
   if (cls != nullptr && ! d->a_array)
   {
      // virtualni destruktor: trida dynamickeho typu
      if (virtual_dtor_index (cls) >= 0) cls = dynamic_class (p, cls);
      if (needs_dtor (cls)) run_dtor (cls, p);
   }
   free (p);
   return 0;
}

/* ======================================================================

   Prikazy

   ====================================================================== */

static CmmExpr * cond_expr (CmmItem * item)
{
   if (item == nullptr) return nullptr;
   if (CmmSimpleStat * s = item->toSimpleStat ()) return s->inner_expr;
   return item->toExpr ();
}

void Basic::exec_local (CmmSimpleDecl * decl)
{
   BasicVar * v = var_of (decl);
   if (v == nullptr) return;
   if (v->global)
   {
      // staticka lokalni promenna: inicializace jen poprve, objekt - destruktor na konci main
      if (! v->initialized)
      {
         v->initialized = true;
         init_variable (decl, v->addr);
         if (! v->is_ref) register_dtor (fini, v->addr, decl->item_type);
      }
      return;
   }
   char * a = var_addr (v);
   memset (a, 0, v->is_ref ? 8 : decl_size (decl));
   init_variable (decl, a);
   // the destructor runs at CmmDestroyStat (lower-lifetime.cc); the interpreter keeps
   // no stack of local variables
}

/* return expr; (cleanup: CmmReturnCleanStat - destructors of the local variables after the value) */
BasicFlow Basic::exec_return (CmmExpr * expr, CmmItemSect * cleanup)
{
   int temps = cpp_full_begin ();
   if (expr == nullptr) return_value = 0;
   else if (cur_result != nullptr && cur_result->toReferenceDeclarator () != nullptr)
      return_value = (value_t) addr_of (expr);   // T & f (): adresa
   else if (is_object_type (cur_result))
   {
      // objekt: kopie do docasneho mista (lokalni objekty se pak zrusi)
      char * t = temp_object (cur_result);   // volajici ho prevezme (cpp_own_result)
      CmmClass * rc = complete_class (class_of_type (cur_result));
      CppArg a = cpp_arg (expr);
      if (rc != nullptr && is_cpp_class (rc) && ! (a.kind == A_OBJ && complete_class (a.cls) == rc))
      {
         // trida C++ z jineho vyrazu (return "#" ve funkci vracejici QString): konverze
         // konstruktorem primo do vysledku
         Sequence <CmmExpr *> none;
         cpp_init_object (t, rc, expr, none);
      }
      else if (moved_result_decl (expr) != nullptr && rc != nullptr)
         memmove (t, (char *) eval (expr), class_size (rc));   // return T (a): the hidden variable is the result - moved
      else
         move_or_copy (t, (char *) eval (expr), cur_result);
      return_value = (value_t) t;
   }
   else return_value = convert (eval (expr), type_of (expr), cur_result);
   value_t save = return_value;
   cpp_full_end (temps);   // docasne objekty C++ (vysledek uz zkopirovan)
   return_value = save;
   if (throwing) return FLOW_THROW;   // exception in the returned expression
   if (cleanup != nullptr)
   {
      // CmmReturnCleanStat (lower-lifetime.cc): the value is computed, now the local
      // variables are destroyed; their destructors may call functions (return_value kept)
      for (CmmItem * item = cleanup->first; item != nullptr; item = item->next)
         exec (item);
      return_value = save;
   }
   return FLOW_RETURN;
}

BasicFlow Basic::exec (CmmItem * stat)
{
   if (stat == nullptr) return FLOW_NORMAL;
   CmmKind kind = stat->kind;

   if (CmmCompoundStat * s = stat->toCompoundStat ())
   {
      // lokalni objekty bloku: CmmDestroyStat na konci bloku a pred return, break, continue, goto
      CmmItem * item = s->body->first;
      while (item != nullptr)
      {
         BasicFlow f = exec (item);
         if (f == FLOW_GOTO)
         {
            // goto na navesti v tomto bloku: pokracovat za nim
            CmmItem * target = nullptr;
            for (CmmItem * t = s->body->first; t != nullptr; t = t->next)
               if (CmmLabelStat * l = t->toLabelStat ())
                  if (get_simple_name (l->inner_expr) == goto_label) target = t;
            if (target != nullptr) { item = target->next; continue; }
         }
         if (f != FLOW_NORMAL) return f;
         item = item->next;
      }
   }
   else if (CmmSimpleStat * s = stat->toSimpleStat ())
   {
      int temps = cpp_full_begin ();
      eval (s->inner_expr);
      cpp_full_end (temps);
      if (throwing) return FLOW_THROW;
   }
   else if (CmmSimpleDecl * d = stat->toSimpleDecl ())
   {
      int temps = cpp_full_begin ();
      exec_local (d);
      if (d->continue_block != nullptr)
         for (CmmItem * item = d->continue_block->first; item != nullptr; item = item->next)
            if (CmmSimpleDecl * d2 = item->toSimpleDecl ())
               exec_local (d2);
      cpp_full_end (temps);
      if (throwing) return FLOW_THROW;
   }
   else if (CmmDestroyStat * s = stat->toDestroyStat ())
   {
      destroy_local (s->var);
   }
   else if (CmmTempInitStat * t = stat->toTempInitStat ())
   {
      // c ? A : B (lower_cond_temps): skryta promenna dostane hodnotu vetve (T cm_qN = A;)
      int temps = cpp_full_begin ();
      char * a = var_addr (var_of (t->var));
      if (t->elem > 0) a += (t->elem - 1) * decl_size (t->from);   // prvek pole (elem_init)
      init_variable (t->from, a);
      cpp_full_end (temps);
      if (throwing) return FLOW_THROW;
   }
   else if (CmmReturnStat * s = stat->toReturnStat ())
      return exec_return (s->return_expr, nullptr);
   else if (CmmReturnCleanStat * s = stat->toReturnCleanStat ())
      return exec_return (s->return_expr, s->cleanup);
   else if (CmmIfStat * s = stat->toIfStat ())
   {
      void * save_sj = setjmp_last;
      setjmp_last = nullptr;
      value_t c = eval_item (s->cond);
      void * mine = setjmp_last;   // if (_setjmp (cm_try_push (...)) == 0) - try block (exc_lower)
      setjmp_last = save_sj;
      if (throwing) return FLOW_THROW;
      BasicFlow f = c != 0 ? exec (s->then_stat) : exec (s->else_stat);
      if (f == FLOW_THROW && mine != nullptr && throw_target == mine)
      {
         // the exception lands here: second return of _setjmp (1) - catch handlers, cleanup
         throwing = false;
         throw_target = nullptr;
         setjmp_replay = true;
         c = eval_item (s->cond);
         setjmp_replay = false;
         f = c != 0 ? exec (s->then_stat) : exec (s->else_stat);
      }
      return f;
   }
   else if (CmmWhileStat * s = stat->toWhileStat ())
   {
      while (eval_item (s->cond) != 0 && ! throwing)
      {
         BasicFlow f = exec (s->body);
         if (f == FLOW_BREAK) break;
         if (f == FLOW_RETURN || f == FLOW_GOTO || f == FLOW_THROW) return f;
      }
      if (throwing) return FLOW_THROW;
   }
   else if (CmmDoStat * s = stat->toDoStat ())
   {
      do
      {
         BasicFlow f = exec (s->body);
         if (f == FLOW_BREAK) break;
         if (f == FLOW_RETURN || f == FLOW_GOTO || f == FLOW_THROW) return f;
      }
      while (eval_item (s->cond_expr) != 0 && ! throwing);
      if (throwing) return FLOW_THROW;
   }
   else if (CmmForStat * s = stat->toForStat ())
   {
      // for (T x : s) is an index loop since lower-lifetime.cc (docs/refactoring.md R4)
      // promenna s destruktorem z inicializace: lower-lifetime.cc ji presune pred cyklus (hoist_for)
      if (s->from_expr != nullptr) exec (s->from_expr);
      if (throwing) return FLOW_THROW;
      while ((s->cond_expr == nullptr || eval_item (s->cond_expr)) && ! throwing)
      {
         BasicFlow f = exec (s->body);
         if (f == FLOW_BREAK) break;
         if (f == FLOW_RETURN || f == FLOW_GOTO || f == FLOW_THROW) return f;
         if (s->step_expr != nullptr)
         {
            int temps = cpp_full_begin ();
            eval (s->step_expr);
            cpp_full_end (temps);
         }
      }
      if (throwing) return FLOW_THROW;
   }
   else if (CmmSwitchStat * s = stat->toSwitchStat ())
   {
      return exec_switch (s);
   }
   else if (kind == breakStat)
   {
      return FLOW_BREAK;
   }
   else if (CmmGotoStat * g = stat->toGotoStat ())
   {
      goto_label = g->goto_lab;
      return FLOW_GOTO;
   }
   else if (kind == labelStat)
   {
      // navesti - cil goto (v bloku)
   }
   else if (kind == continueStat)
   {
      return FLOW_CONTINUE;
   }
   else if (kind == emptyStat)
   {
   }
   else if (stat->toEnum () != nullptr || stat->toTypedef () != nullptr || stat->toClass () != nullptr || stat->toUsing () != nullptr)
   {
      // lokalni vycet, typedef, trida, using - jen deklarace
   }
   else
   {
      fail ("Unsupported statement: " + kind_to_str (kind));
   }
   return FLOW_NORMAL;
}

/* switch: od navesti case (default), propadani do dalsich case, break */
BasicFlow Basic::exec_switch (CmmSwitchStat * s)
{
   CmmExpr * e = cond_expr (s->cond);
   if (e == nullptr) fail ("Unsupported switch");
   CmmCompoundStat * body = s->body->toCompoundStat ();
   if (body == nullptr) fail ("Unsupported switch body");
   int temps = cpp_full_begin ();
   value_t v = eval (e);
   cpp_full_end (temps);
   if (throwing) return FLOW_THROW;
   CmmItem * start = nullptr;
   CmmItem * def = nullptr;
   for (CmmItem * item = body->body->first; item != nullptr && start == nullptr; item = item->next)
   {
      if (CmmCaseStat * c = item->toCaseStat ())
      {
         // (case low ... high: of GNU - the range was one value until 2026-12-26)
         if (c->case_high != nullptr)
         {
            if ((long) v >= (long) eval (c->case_expr) && (long) v <= (long) eval (c->case_high)) start = item;
         }
         else if (eval (c->case_expr) == v) start = item;
      }
      else if (item->kind == defaultStat)
         def = item;
   }
   if (start == nullptr) start = def;
   for (CmmItem * item = start; item != nullptr; item = item->next)
   {
      if (item->toCaseStat () != nullptr || item->kind == defaultStat) continue;
      BasicFlow f = exec (item);
      if (f == FLOW_BREAK) break;
      if (f != FLOW_NORMAL) return f;
   }
   return FLOW_NORMAL;
}

/* ======================================================================

   Program

   ====================================================================== */

void Basic::collect (CmmItemSect * list, Sequence <CmmSimpleDecl *> & vars)
{
   for (CmmItem * item = list->first; item != nullptr; item = item->next)
      collect_item (item, vars);
}

void Basic::collect_item (CmmItem * item, Sequence <CmmSimpleDecl *> & vars)
{
   {
      if (from_system (item)) return;
      if (CmmNamespace * ns = item->toNamespace ())
      {
         if (ns->members != nullptr) collect (ns->members, vars);
      }
      else if (CmmExtern * ext = item->toExtern ())
      {
         // extern "C" { ... }
         if (ext->members != nullptr) collect (ext->members, vars);
         // extern "C" int f (...) { ... } - one declaration (added 2026-12-02: such a function
         // defined in C-- was not found by the interpreter)
         if (ext->inner_declaration != nullptr) collect_item (ext->inner_declaration, vars);
      }
      else if (CmmSimpleDecl * d = item->toSimpleDecl ())
      {
         if (d->skip_code) return;
         if (d->is_function || is_func_decl (d))
         {
            // metody a konstruktory (i definovane mimo tridu) - ramec pri volani (frame_func)
            if (d->method_implementation || member_class (d) != nullptr || is_ctor_decl (d) || is_dtor_decl (d))
               return;
            if (d->body != nullptr)
            {
               BasicFunc * f = new BasicFunc;
               f->decl = d;
               f->frame_size = 0;
               if (! functions.contains (d->item_name)) function_list.add (f);
               functions.store (d->item_name, f);
            }
         }
         else if (d->method_implementation || member_class (d) != nullptr)
         {
            // int T::count = 0;
            CmmSimpleDecl * m = member_decl (member_class (d), d->item_name);
            if (m != nullptr && simple_init (d) != nullptr) static_inits.store (m, simple_init (d));
         }
         else if (d->kind != constructorDecl)
         {
            vars.add (d);
            if (d->continue_block != nullptr)
               for (CmmItem * c = d->continue_block->first; c != nullptr; c = c->next)
                  if (CmmSimpleDecl * d2 = c->toSimpleDecl ())
                     vars.add (d2);
         }
      }
   }
}

long long Basic::run (CmmItemSect * decl_list)
{
   cpp_collect_common (decl_list);   // tridy C++ z extern "C++" (cpp-common.cc), blok se odebere
   Sequence <CmmSimpleDecl *> vars;
   collect (decl_list, vars);

   // globalni promenne: pamet, inicializace v poradi deklaraci (const int N = 5; pred int a [N])
   for (size_t i = 0; i < vars.size (); i++)
   {
      global_variable (vars [i]);   // velikost pole podle drive inicializovane konstanty
      BasicVar * v = var_of (vars [i]);
      int temps = cpp_full_begin ();
      init_variable (vars [i], v->addr);
      cpp_full_end (temps);
      v->initialized = true;
      if (! v->is_ref) register_dtor (fini, v->addr, vars [i]->item_type);   // konec main
   }

   // ramce funkci: parametry a lokalni promenne
   for (int k = 0; k < function_list.size (); k++)
   {
      BasicFunc * f = function_list [k];
      long offset = 0;
      bool vararg;
      param_list (f->decl, f->params, vararg);
      for (size_t k = 0; k < f->params.size (); k++)
      {
         alloc_local (f->params [k], offset);
         BasicVar * v = var_of (f->params [k]);
         v->is_array = false;   // int a [] - ukazatel
      }
      long max_offset = offset;
      scan_locals (f->decl->body, offset, max_offset);
      f->frame_size = max_offset;
   }

   if (! functions.contains ("main")) fail ("Function main not found");
   BasicFunc * mainf = functions.get ("main");
   Sequence <value_t> args;
   if (mainf->params.size () >= 2)
   {
      // main (int argc, char * argv [])
      static char prog [] = "cmm";
      static char * argv [] = { prog, nullptr };
      args.add (1);
      args.add ((value_t) argv);
      for (size_t k = 2; k < mainf->params.size (); k++) args.add (0);
   }
   else
      for (size_t k = 0; k < mainf->params.size (); k++) args.add (0);
   fflush (stdout);
   basic_current = this;
   cm_set_unwind_hook (basic_unwind);   // exceptions without longjmp (FLOW_THROW)
   long long result = call_function (mainf, args);
   cm_set_unwind_hook (nullptr);
   // globalni a staticke lokalni objekty (od posledniho)
   for (size_t i = fini.size (); i > 0; i--)
      destruct (fini [i - 1].addr, fini [i - 1].type);
   fflush (stdout);
   return result;
}


/* ---------------------------------------------------------------------- */

long long basic_run (CmmItemSect * decl_list, string system_dir)
{
   Basic basic;
   basic.system_dirs.add (system_dir);
   return basic.run (decl_list);
}

CLOSE_NAMESPACE

/* kate: indent-width 1; show-tabs true; replace-tabs true; remove-trailing-spaces all */
