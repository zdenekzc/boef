/* instr-asm-class.cc - AsmModule: classes, managed objects, globals, program (split from instr-asm.cc, docs/refactoring.md R7) */

#include "instr-asm.h"
#include "conv.h"
#include "cmm_data.hpp"
#include "comp.h" // convExpr
#include "cmm-classes.h" // tridy (spolecne s c2c.cc a llvm-ir.cc)
#include <iostream>
#include <cassert>
#include <cstring> // memcpy
#include <functional>
#include <dlfcn.h> // dlsym
#include <cstdlib> // getenv, strtol, strtoll (pred pouzitim - c-mini)
#include "inf.h" // error
#include "textio.h" // recallFileName
using namespace std;

OPEN_NAMESPACE

#include "instr-asm-impl.h"

/* ======================================================================

   Tridy: rozlozeni objektu, polozky, this, metody, konstruktory,
   destruktory, new / delete, tabulky virtualnich metod (jako llvm-ir.cc)

   ====================================================================== */

bool AsmModule::is_object_type (CmmType * type)
{
   if (type == nullptr || type->toPointerDeclarator () != nullptr) return false;
   return class_of_type (type) != nullptr;
}

bool AsmModule::is_aggregate (CmmType * type)
{
   return is_array_type (type) || is_object_type (type);
}

/* hodnota je adresa a kopie se dela po polozkach: objekt */
bool AsmModule::is_value_type (CmmType * type)
{
   return is_object_type (type);
}

long AsmModule::value_size (CmmType * type)
{
   return class_size (class_of_type (type));
}

/* the copy or the assignment is a call (a managed object, also in a member) - the addresses are kept in callee-saved registers */
bool AsmModule::copy_is_call (CmmType * type)
{
   CmmExpr * lim = nullptr;
   CmmClass * cls = class_of_type (type);
   if (cls == nullptr && is_array_type (type)) return copy_is_call (elem_type (type));
   if (cls == nullptr) return false;
   if (class_is_managed (cls)) return true;   // the copy function of the class
   if (class_needs_assign (cls)) return true;   // the assignment is a call
   for (CmmClass * c = cls; c != nullptr; c = base_class (c))
      if (c->members != nullptr)
         for (CmmItem * item = c->members->first; item != nullptr; item = item->next)
            if (CmmSimpleDecl * f = item->toSimpleDecl ())
               if (is_field (f) && ! is_ref_decl (f) && copy_is_call (f->item_type))
                  return true;
   (void) lim;
   return false;
}

/* a (x) v inicializacnim seznamu: kopie objektu (copy_init), jinak nullptr */
CmmExpr * AsmModule::copy_init_field (CmmSimpleDecl * field, CmmCtorInitializer * init)
{
   if (init == nullptr) return nullptr;
   CmmClass * c = class_of_type (field->item_type);
   if (c == nullptr || is_ref_decl (field)) return nullptr;
   for (CmmMemberInitializer * m = init->first; m != nullptr; m = m->next)
      if (m->simp_name != nullptr && m->simp_name->id == field->item_name)
         return copy_init (c, m->params);
   return nullptr;
}

/* kopie objektu z [src] do [dst]; dst, src v callee-saved registrech, pokud
   copy_is_call (type); tmp - pomocny registr */
void AsmModule::copy_value (int dst, int src, CmmType * type, int tmp)
{
   CmmClass * dcls = class_of_type (type);
   // --lib-headers: an object of a class of C++ whose copy is not a copy of its bytes (def (d)
   // with a QFontDef - two QStrings, no declared copy constructor - in the constructor of a
   // class of the source): its copy constructor, the declared or the implicit one
   if (cmm_lib_main != "" && dcls != nullptr && is_cpp_class (complete_class (dcls)) && cpp_nontrivial (complete_class (dcls)))
   {
      string csym = cpp_copy_symbol (complete_class (dcls), false);
      if (csym != "")
      {
         a_push (dst); depth ++;   // (kept for the caller)
         { int r = rax; a_mov_rr (r, dst); } rt_arg ();
         { int r = rax; a_mov_rr (r, src); } rt_arg ();
         for (int i = 2; i > 0; i --) { a_pop (PARAM_REGS [i - 1]); depth --; }
         bool pad = (depth % 2) != 0;
         if (pad) { a_op_ri (OP_SUB, rsp, 8); depth ++; }
         cpp_call_symbol (csym);
         if (pad) { a_op_ri (OP_ADD, rsp, 8); depth --; }
         a_pop (dst); depth --;
         return;
      }
   }
   // --lib-headers: a class of the source with members of classes of C++ (struct QShortcutEntry
   // { QKeySequence keyseq; ... }; QShortcutEntry entry = list.at (i);) - its copy constructor
   // of C++ (declared, or the implicit one that g++ makes in the object of the same source; the
   // code of cmm for it: a later step). It was a call of cm_copy of the run-time library of C--.
   if (cmm_lib_main != "" && dcls != nullptr && ! is_cpp_class (dcls) && class_is_managed (dcls))
   {
      // (the parameter const T & is a substitution: S_ for a class T, S0_ for Outer::T, S1_ for
      // A::B::T - one more for every enclosing class or namespace)
      int outer = 0;
      for (CmmScope * sc = complete_class (dcls)->item_context; sc != nullptr; sc = sc->item_context)
         if (sc->toClass () != nullptr || (sc->toNamespace () != nullptr && sc->toNamespace ()->item_name != "")) outer ++;
         else break;
      string subst = outer == 0 ? string ("S_") : "S" + IntToStr (outer - 1) + "_";
      string csym = cpp_special_symbol (complete_class (dcls), "C1ERK" + subst);
      if (csym != "")
      {
         { int r = rax; a_mov_rr (r, dst); } rt_arg ();
         { int r = rax; a_mov_rr (r, src); } rt_arg ();
         // (the real libstdc++: no object of g++ of the same source - the implicit constructor is
         // made by this unit, code_src_copies)
         int cl = cmm_imacros != "" ? src_copy_label (complete_class (dcls), csym) : 0;
         // (its own copy constructor - Key (const Key & o) : style (o.style), ... of QtFontStyle
         // of qfontdatabase.cpp, a parameter by value: the constructor of the class, code_class)
         if (cl == 0)
            if (CmmSimpleDecl * uc = user_copy_ctor (complete_class (dcls)))
            {
               Sequence <CmmSimpleDecl *> ctors;
               constructors (complete_class (dcls), ctors);
               for (int i = 0; i < ctors.size () && cl == 0; i ++)
                  if (ctors.get (i) == uc) cl = ctor_label (complete_class (dcls), i);
            }
         if (cl != 0)
         {
            for (int i = 2; i > 0; i --) { a_pop (PARAM_REGS [i - 1]); depth --; }
            CallTarget target;
            target.kind = CALL_LABEL;
            target.label = cl;
            call_aligned (target);
         }
         else rt_finish (csym, 2);
         return;
      }
   }
   if (class_is_managed (dcls))
   {
      // a managed object: the copy function of its class (obj_copy_label), the vptr of the target
      { int r = rax; a_mov_rr (r, dst); } rt_arg ();
      { int r = rax; a_mov_rr (r, src); } rt_arg ();
      rt_label (obj_copy_label (dcls), 2);
      set_vptr (dst, dcls, tmp);
      return;
   }
   CmmClass * cls = class_of_type (type);
   copy_object (dst, src, class_size (cls), tmp);
   set_vptr (dst, cls, tmp);
   copy_fields (dst, src, 0, cls);
}

/* ======================================================================

   Managed objects (docs/options-and-classes-plan.md B4): an object of a class of the source
   with a copy constructor (its own, or of a base or a member) or with a destructor. Its
   copy, assignment and end are code made here for the class - until 2026-12-26 calls of the
   run-time library (cm_copy, cm_set, cm_copy_set, cm_drop) with a description of the type
   (cm_Type: the offsets of the parts and the addresses of the constructor and destructor),
   written as data after the code. What the code does is what the library did:

      copy (dst, src)       the bytes; a class with its own T (const T &): that constructor;
                            otherwise the copy of every part (obj_parts)
      end                   the destructor of the class, when it has one; otherwise the end of
                            its parts, the last one first (obj_drop)
      assign (dst, src)     a = b as C++ (since 2026-12-26): the operator = of the class, or
                            its bases and members one after another - a part whose class
                            needs it by the assignment of that class, the other bytes copied;
                            no constructor and no destructor of the target. (Before: the
                            destructor of the old value of every part with its own copy
                            constructor and a copy by that constructor; a result of a call
                            was moved and not destroyed.)

   The parts of a class are its members that are managed objects (also those of its bases
   and the elements of an array of a known size), as the description listed them. Which
   class is managed: class_is_managed of cmm-classes.cc, one rule for all generators.

   ====================================================================== */

static CmmSimpleDecl * obj_user_copy (CmmClass * cls) { return user_copy_ctor (cls); }

/* where a part lies in the object */
long AsmModule::obj_part_offset (ObjPart * p)
{
   long off = p->outer != nullptr ? obj_part_offset (p->outer) : 0;
   if (p->field != nullptr)
   {
      off += field_offset (p->field);
      if (p->index > 0) off += p->index * class_size (p->cls);
   }
   return off;
}

/* the parts of an object (class_parts of cmm-classes.cc, one list for all generators) with
   their offsets */
void AsmModule::obj_parts (CmmClass * cls, Sequence <long> & offs, Sequence <CmmClass *> & classes)
{
   Sequence <ObjPart *> parts;
   class_parts (cls, parts, this);
   for (int i = 0; i < parts.size (); i++)
   {
      offs.add (obj_part_offset (parts.get (i)));
      classes.add (parts.get (i)->cls);
   }
}

/* the destructors that end an object, in the order of the parts - they are called from the
   last one (class_dtor_parts) */
void AsmModule::obj_dtor_parts (CmmClass * cls, bool old, Sequence <long> & offs, Sequence <CmmClass *> & classes)
{
   Sequence <ObjPart *> parts;
   class_dtor_parts (cls, old, parts, this);
   for (int i = 0; i < parts.size (); i++)
   {
      offs.add (obj_part_offset (parts.get (i)));
      classes.add (parts.get (i)->cls);
   }
}

/* the end of the object at m (a place of the frame) */
void AsmModule::obj_drop (Memory m, CmmClass * cls)
{
   Sequence <long> offs;
   Sequence <CmmClass *> classes;
   obj_dtor_parts (cls, false, offs, classes);
   for (int i = offs.size () - 1; i >= 0; i--)
   {
      Memory pm = m;
      pm.offset += offs.get (i);
      { int r = rax; a_lea (r, pm); } rt_arg ();
      rt_label (dtor_label (classes.get (i)), 1);
   }
}

int AsmModule::obj_helper (CmmClass * cls, int kind)
{
   // (written plainly: the file is compiled by cmini too)
   Dictionary <CmmClass *, int> * labels = & obj_assign_labels;
   string name = "_cm_assign";
   if (kind == 0) { labels = & obj_copy_labels; name = "_cm_copy"; }
   if (labels->contains (cls)) return labels->get (cls);
   int label = named_label (cls->item_name + name, true);
   labels->store (cls, label);
   obj_pending.add (cls);
   obj_pending_kind.add (kind);
   return label;
}

int AsmModule::obj_copy_label (CmmClass * cls) { return obj_helper (cls, 0); }
int AsmModule::obj_assign_label (CmmClass * cls) { return obj_helper (cls, 1); }

/* the bytes [from, to) of the object at src to the object at dst */
void AsmModule::copy_range (int dst, int src, long from, long to, int tmp)
{
   long off = from;
   while (off < to)
   {
      int n = to - off >= 8 ? 8 : to - off >= 4 ? 4 : to - off >= 2 ? 2 : 1;
      Memory ms = mem_reg (src); ms.offset = off; ms.size = n;
      Memory md = mem_reg (dst); md.offset = off; md.size = n;
      a_load (tmp, ms);
      a_store (md, tmp);
      off += n;
   }
}

/* a = b: the bytes from .. to of an object of the class cls without its pointer to the table of
   virtual methods - the assignment keeps the table of the target (Base & r = derived; r = b;) */
void AsmModule::assign_range (int dst, int src, long from, long to, CmmClass * cls, int tmp)
{
   if (cls != nullptr && has_vptr (cls))
   {
      long vo = vptr_offset (cls);
      if (vo >= from && vo < to)
      {
         copy_range (dst, src, from, vo, tmp);
         from = vo + 8;
      }
   }
   copy_range (dst, src, from, to, tmp);
}

/* the functions asked for (the list can grow: the copy of a class asks for the copies of its parts) */
void AsmModule::code_obj_helpers ()
{
   while (obj_done < obj_pending.size ())
   {
      CmmClass * cls = obj_pending.get (obj_done);
      int kind = obj_pending_kind.get (obj_done);
      obj_done ++;
      int label = kind == 0 ? obj_copy_labels.get (cls) : obj_assign_labels.get (cls);
      long size = class_size (cls);
      cpp_current_class = nullptr;
      cpp_abi_params = false;
      this_var = nullptr;
      cur_result = nullptr;
      cur_ref = false;
      flags_result = false;
      func_local = true;
      func_weak = false;
      frame_size = 16 + (size + 15) / 16 * 16;   // a place for one object
      func_prologue (label, label_text [label]);
      Memory aside = mem_reg (rbp);
      aside.offset = - frame_size;
      a_mov_rr (rbx, rdi);   // dst
      a_mov_rr (r12, rsi);   // src
      int done = new_label ();
      if (kind == 0)
      {
         // (a copy in its own place: the source is the bytes put aside)
         int go = new_label ();
         a_op_rr (OP_CMP, rbx, r12);
         a_jcc (C_NE, go);
         a_lea (r12, aside);
         copy_object (r12, rbx, size, r11);
         a_bind (go);
         copy_object (rbx, r12, size, r11);
         if (CmmSimpleDecl * uc = obj_user_copy (cls))
         {
            Sequence <CmmSimpleDecl *> ctors;
            constructors (cls, ctors);
            int ci = 0;
            for (int i = 0; i < ctors.size (); i++)
               if (ctors.get (i) == uc) ci = i;
            { int r = rax; a_mov_rr (r, rbx); } rt_arg ();
            { int r = rax; a_mov_rr (r, r12); } rt_arg ();
            rt_label (ctor_label (cls, ci), 2);
         }
         else
         {
            Sequence <long> offs;
            Sequence <CmmClass *> classes;
            obj_parts (cls, offs, classes);
            for (int i = 0; i < offs.size (); i++)
            {
               Memory md = mem_reg (rbx); md.offset = offs.get (i);
               Memory ms = mem_reg (r12); ms.offset = offs.get (i);
               { int r = rax; a_lea (r, md); } rt_arg ();
               { int r = rax; a_lea (r, ms); } rt_arg ();
               rt_label (obj_copy_label (classes.get (i)), 2);
            }
            set_vptr (rbx, cls, r11);   // (the constructor of a base stored the table of the base)
         }
      }
      else
      {
         // a = b as C++ (cmm-classes.cc user_copy_assign): the operator of the class, or its
         // bases and members one after another - those that need it by the assignment of
         // their class, the bytes between them copied
         a_op_rr (OP_CMP, rbx, r12);
         a_jcc (C_E, done);
         if (CmmSimpleDecl * ua = user_copy_assign (cls))
         {
            { int r = rax; a_mov_rr (r, rbx); } rt_arg ();
            { int r = rax; a_mov_rr (r, r12); } rt_arg ();
            rt_label (method_label (cls, ua), 2);
         }
         else
         {
            long pos = 0;
            Sequence <CmmSimpleDecl *> fields;
            assign_fields (cls, fields);
            CmmClass * base = base_class (cls);
            if (base != nullptr && class_needs_assign (base))
            {
               // (the members of the class may start inside the size of the base)
               long end = class_size (base);
               for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
                  if (CmmSimpleDecl * f = item->toSimpleDecl ())
                     if (is_field (f) && field_offset (f) < end) end = field_offset (f);
               if (has_vptr (cls) && ! has_vptr (base) && vptr_offset (cls) < end) end = vptr_offset (cls);
               { int r = rax; a_mov_rr (r, rbx); } rt_arg ();
               { int r = rax; a_mov_rr (r, r12); } rt_arg ();
               rt_label (obj_assign_label (base), 2);
               pos = end;
            }
            for (int i = 0; i < fields.size (); i++)
            {
               CmmSimpleDecl * f = fields.get (i);
               CmmExpr * lim = nullptr;
               CmmClass * fc = class_of_type (f->item_type);
               long long n = 1;
               if (fc == nullptr || is_array_type (f->item_type))
               {
                  fc = class_of_array (f->item_type, lim);
                  if (lim == nullptr || ! const_value (lim, n)) fail ("Assignment of an array of objects of an unknown size: " + f->item_name);
               }
               long fo = field_offset (f);
               assign_range (rbx, r12, pos, fo, cls, r11);
               for (long long k = 0; k < n; k++)
               {
                  Memory md = mem_reg (rbx); md.offset = fo + k * class_size (fc);
                  Memory ms = mem_reg (r12); ms.offset = fo + k * class_size (fc);
                  { int r = rax; a_lea (r, md); } rt_arg ();
                  { int r = rax; a_lea (r, ms); } rt_arg ();
                  rt_label (obj_assign_label (fc), 2);
               }
               pos = fo + n * class_size (fc);
            }
            assign_range (rbx, r12, pos, c_class_data_end (cls), cls, r11);   // (not the padding at the end: a derived class may have members there)
         }
      }
      a_bind (done);
      a_mov_rr (rax, rbx);
      func_epilogue ();
      func_local = false;
   }
}

/* hodnota vyrazu je docasna (vysledek volani v miste ret_slots) - presune se */
bool AsmModule::moves_from (CmmExpr * e)
{
   while (e != nullptr && e->kind == subexprExpr) e = e->toSubexprExpr ()->param;
   CmmCallExpr * call = e != nullptr ? e->toCallExpr () : nullptr;
   return call != nullptr && ret_slots.contains (call) && ! aliases_storage (call);
}

/* A result of a call may be moved as bytes to its new place. Not an object of a class of the
   source with members of classes of C++ (--lib-headers: struct Named { std::string name; };
   Named d = change (b); - a std::string with its text in its local buffer points into itself,
   the moved one pointed into the place of the result): it is copied by its copy constructor
   and the result is destroyed at the end of the expression. */
bool AsmModule::moves_bytes (CmmType * type)
{
   CmmClass * cls = class_of_type (type);
   if (cmm_lib_main == "" || cls == nullptr || is_pointer_type (type) || is_array_type (type)) return true;
   return is_cpp_class (cls) || ! class_is_managed (cls);
}

/* The local object made in the place of the result (nrvo_decl) is of a class of the source:
   struct Rec { std::string s; }; Rec f () { Rec r; ...; return r; } with --lib-headers - a
   class that is not moved as bytes (moves_bytes), so return r; copied r into the result and
   destroyed it. The variable holds the address the caller gave, as a reference does. */
bool AsmModule::src_result_var (CmmSimpleDecl * decl)
{
   if (decl == nullptr || decl != nrvo_decl) return false;
   CmmClass * cls = class_of_type (decl->item_type);
   return cls != nullptr && ! is_cpp_class (cls);
}

/* T x = f (); with a function of the source that returns an object of the class cls by value,
   in the place given by the caller: the call whose result can be made in the variable itself
   (ret_direct_call, ret_direct_off) - no copy constructor and no destructor of a result in
   the frame. nullptr: not such a call. */
CmmCallExpr * AsmModule::direct_result (CmmExpr * e, CmmClass * cls)
{
   while (e != nullptr && e->kind == subexprExpr) e = e->toSubexprExpr ()->param;
   CmmCallExpr * call = e != nullptr ? e->toCallExpr () : nullptr;
   if (call == nullptr || cls == nullptr || ! ret_slots.contains (call) || cpp_is_cpp_expr (call)) return nullptr;
   CmmSimpleDecl * f = called_decl (call);
   if (f == nullptr || ! returns_object (f)) return nullptr;
   if (complete_class (class_of_type (result_type (f))) != complete_class (cls)) return nullptr;
   return call;
}

/* vysledek volani se presunul (do promenne, prvku, vysledku funkce): bez cm_drop na konci vyrazu */
void AsmModule::unlive_slot (CmmExpr * e)
{
   while (e != nullptr && e->kind == subexprExpr) e = e->toSubexprExpr ()->param;
   CmmCallExpr * call = e != nullptr ? e->toCallExpr () : nullptr;
   if (call == nullptr || ! ret_slots.contains (call)) return;
   long off = ret_slots [call];
   for (int i = cpp_live_off.size () - 1; i >= 0; i--)
      if (cpp_live_off [i] == off && cpp_live_managed [i] != 0)
      {
         // odstranit polozku i (zbytek posunout)
         for (int k = i; k + 1 < cpp_live_off.size (); k++)
         {
            cpp_live_off [k] = cpp_live_off [k + 1];
            cpp_live_cls [k] = cpp_live_cls [k + 1];
            cpp_live_managed [k] = cpp_live_managed [k + 1];
            cpp_live_flag [k] = cpp_live_flag [k + 1];
         }
         cpp_live_off.pop ();
         cpp_live_cls.pop ();
         cpp_live_managed.pop ();
         cpp_live_flag.pop ();
         return;
      }
}

/* presun docasne hodnoty: bitova kopie, vptr tridy cile */
void AsmModule::move_value (int dst, int src, CmmType * type, int tmp)
{
   copy_object (dst, src, value_size (type), tmp);
   set_vptr (dst, class_of_type (type), tmp);
}

/* polozky objektu, ktery neni spravovany (i v bazi a vnorenych objektech): pole spravovanych objektu
   kopirovat neumi */
void AsmModule::copy_fields (int dst, int src, long base, CmmClass * cls)
{
   for (CmmClass * c = cls; c != nullptr; c = base_class (c))
      if (c->members != nullptr)
         for (CmmItem * item = c->members->first; item != nullptr; item = item->next)
            if (CmmSimpleDecl * f = item->toSimpleDecl ())
            {
               if (! is_field (f) || is_ref_decl (f)) continue;
               long off = base + field_offset (f);
               if (CmmClass * fc = class_of_type (f->item_type))
                  copy_fields (dst, src, off, fc);
               else if (is_array_type (f->item_type) && copy_is_call (f->item_type))
                  fail ("Copy of array of objects with strings is not supported (asm): " + f->item_name);
            }
}

/* [baze] [vptr] [polozky po 8 bajtech] */
void AsmModule::class_layout (CmmClass * cls)
{
   c_class_layout (cls);   // jako v C: polozky s prirozenym zarovnanim (cmm-classes.cc)
}

long AsmModule::class_size (CmmClass * cls)
{
   return c_class_size (cls);
}

long AsmModule::field_offset (CmmSimpleDecl * field)
{
   if (member_class (field) == nullptr) fail ("Unknown field " + field->item_name);
   return c_field_offset (field);
}

long AsmModule::vptr_offset (CmmClass * cls)
{
   return c_vptr_offset (cls);
}

CmmSimpleDecl * AsmModule::access_field (CmmAccessExpr * access, bool must)
{
   // i u objektu neznameho typu (dynamic_cast <T &> (x).f) navazal comp.cc - resolve_types
   CmmDecl * decl = access->field_name->item_decl;
   if (decl == nullptr) decl = access->item_decl;
   CmmSimpleDecl * field = convSimpleDecl (decl);
   if (field == nullptr && must) fail ("Unknown field " + get_simple_name (access->field_name) + ", line " + IntToStr (access->src_line));
   return field;
}

void AsmModule::load_this (int r)
{
   if (this_var == nullptr) fail ("this outside of method");
   Memory m = var_mem (this_var);
   a_load (r, m);
}

void AsmModule::lea_loc (int r, ObjLoc & loc)
{
   if (loc.in_this)
   {
      load_this (r);
      if (loc.off != 0) a_op_ri (OP_ADD, r, loc.off);
   }
   else if (loc.in_ptr)
   {
      Memory pm = mem_reg (rbp);
      pm.offset = loc.off;
      a_load (r, pm);
   }
   else a_lea (r, loc.mem);
}

bool AsmModule::object_needs (CmmType * type, bool ctor)
{
   CmmExpr * lim = nullptr;
   CmmClass * cls = class_of_type (type);
   if (cls == nullptr) cls = class_of_array (type, lim);
   long long count = 0;
   if (cls == nullptr) cls = cpp_array_class (type, count);
   if (cls == nullptr) return false;
   return ctor ? needs_ctor (cls) : needs_dtor (cls);
}

/* the items of a cleanup list (CmmReturnCleanStat), in order: CmmDestroyStat, or
   if (cm_fN) destroy (var); for an object that may not have been made (lower-lifetime.cc) */
void AsmModule::run_cleanup (CmmItemSect * cleanup)
{
   if (cleanup == nullptr) return;
   for (CmmItem * item = cleanup->first; item != nullptr; item = item->next)
      if (CmmDestroyStat * d = item->toDestroyStat ())
      {
         if (d->var != nullptr) destroy_local (d->var);
      }
      else code_stat (item);
}

/* one entry: object (destructor) */
void AsmModule::emit_dtor (DtorVar & d)
{
   destruct_object (d.loc, d.type);
}

/* CmmDestroyStat (lower-lifetime.cc): end of one local variable or parameter by value (since
   2026-12-02 the generator keeps no stack of its own: dtor_vars, break / continue marks removed) */
void AsmModule::destroy_local (CmmSimpleDecl * decl)
{
   AsmVar * v = var_of (decl);
   if (v == nullptr) return;
   if (decl == nrvo_decl && ! src_result_var (decl))
   {
      // (the object made in the place of the result, left by another way than its return:
      //  the variable holds its address)
      Memory pm = mem_reg (rbp);
      pm.offset = v->offset;
      a_load (rdi, pm);
      cpp_dtor_at (complete_class (class_of_type (decl->item_type)), rdi);
      return;
   }
   DtorVar dv;
   dv.loc.mem = var_mem (v);
   if (src_result_var (decl)) { dv.loc.in_ptr = true; dv.loc.off = v->offset; }   // (the variable holds the address of the object)
   dv.type = decl->item_type;
   // a copy of a class with copying (for-loop copy) is destroyed field by field too
   if (! object_needs (decl->item_type, false) && ! class_is_managed (class_of_type (decl->item_type)))
      return;
   emit_dtor (dv);
}

/* ---- navesti ---- */

string AsmModule::unique_name (string name)
{
   if (! label_names.contains (name)) { label_names [name] = 1; return name; }
   int k = ++ label_names [name];
   return name + "_" + IntToStr (k);
}

int AsmModule::named_label (string name, bool function)
{
   int l = new_label ();
   string text = unique_name (name);
   label_text [l] = text;
   a_symbol (l, text, function);
   return l;
}

/* deklarace metody ve tride (volani muze odkazovat na definici mimo tridu T::f) */
static CmmSimpleDecl * class_method (CmmClass * cls, CmmSimpleDecl * decl)
{
   if (cls == nullptr || cls->members == nullptr) return decl;
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (item == decl) return decl;
   int req1;
   int cnt = param_count (decl, req1);
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * d = item->toSimpleDecl ())
      {
         int req2;
         if (d->is_function && d->item_name == decl->item_name && param_count (d, req2) == cnt)
            return d;
      }
   return decl;
}

int AsmModule::method_label (CmmClass * cls, CmmSimpleDecl * decl)
{
   decl = class_method (cls, decl);
   if (! method_labels.contains (decl))
   {
      string name = cm_method_symbol (cls, decl);
      method_labels [decl] = named_label (name, true);
      one_class_label (cls, name, method_labels [decl]);
      // a method of an atomic integer of Qt called by its label: the generator makes its code
      int aop = 0, abytes = 0;
      if (cmm_lib_inline_all && ! lib_symbol_labels.contains (name) && lib_atomic_op (name, aop, abytes))
      {
         lib_symbol_labels.store (name, method_labels [decl]);
         lib_atomic_pending.add (name);
      }
   }
   // a method of a header with a body read on demand, named by its label (a call of a method of
   // an instance as a method of C--, a static method as a value): its code is made
   if (lib_lazy_by_decl.contains (decl)) lib_lazy_use (lib_lazy_by_decl.get (decl));
   return method_labels [decl];
}

/* &T::f: navesti metody; virtualni metoda - pomocna funkce T_f_cm_vthunk (this, ...) volajici pres
   tabulku virtualnich metod (jako T_f_virtual v C; 2026-12-10, drive primo metoda T bez virtualniho
   volani). Argumenty na zasobniku (vic nez 6) by posunul ramec pomocne funkce - neresi se. */
int AsmModule::method_value_label (CmmSimpleDecl * f)
{
   if (is_static_decl (f) || ! f->virtual_method) return method_label (member_class (f), f);
   if (! vthunk_labels.contains (f))
   {
      CmmClass * intro = intro_class (member_class (f), f->virtual_index);
      CmmSimpleDecl * im = intro->virtual_methods.get (f->virtual_index);
      vthunk_labels [f] = named_label (intro->item_name + "_" + im->item_name + "_cm_vthunk", true);
      vthunk_order.add (f);
   }
   return vthunk_labels [f];
}

int AsmModule::ctor_label (CmmClass * cls, int inx)
{
   int cnt = ctor_count.get (cls);
   while (cnt <= inx)
   {
      string cname = cm_ctor_symbol (cls, cnt, cls->item_name + "_ctor" + IntToStr (cnt));
      ctor_labels.store (cls->item_name + "#" + IntToStr (cnt), named_label (cname, true));
      one_class_label (cls, cname, ctor_labels.get (cls->item_name + "#" + IntToStr (cnt)));
      cnt ++;
   }
   ctor_count.store (cls, cnt);
   return ctor_labels.get (cls->item_name + "#" + IntToStr (inx));
}

int AsmModule::dtor_label (CmmClass * cls)
{
   if (! dtor_labels.contains (cls))
   {
      dtor_labels [cls] = named_label (cm_dtor_symbol (cls), true);
      one_class_label (cls, cm_dtor_symbol (cls), dtor_labels [cls]);
   }
   return dtor_labels [cls];
}

/* -fone-class (B5): the code of a constructor, destructor or method of a class of the compiled
   source is called by the plans of the classes of C++ by its symbol - the symbol is the label
   of that code, not a function of another object */
void AsmModule::one_class_label (CmmClass * cls, string symbol, int label)
{
   if (! cmm_sw.one_class || cmm_lib_main == "" || cls == nullptr || cmm_lib_file (cls->src_file)) return;
   if (symbol != "" && ! lib_symbol_labels.contains (symbol)) lib_symbol_labels.store (symbol, label);
}

/* the labels of all the constructors, destructors and methods of the classes of the source,
   before the first call planned by a symbol */
void AsmModule::one_class_labels ()
{
   if (one_class_done || ! cmm_sw.one_class || cmm_lib_main == "") return;
   one_class_done = true;
   return;   // (the classes of the source are coded by code_lib_methods now)
   for (size_t i = 0; i < all_classes.size (); i ++)
   {
      CmmClass * cls = all_classes [i];
      if (cls == nullptr || cls->members == nullptr || cls->template_decl != nullptr || cmm_lib_file (cls->src_file)) continue;
      Sequence <CmmSimpleDecl *> ctors;
      constructors (cls, ctors);
      if (ctors.size () > 0) ctor_label (cls, ctors.size () - 1);
      if (user_destructor (cls) != nullptr) dtor_label (cls);
      for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * m = item->toSimpleDecl ())
            if (m->is_function && ! is_ctor_decl (m) && ! is_dtor_decl (m) && m->template_decl == nullptr) method_label (cls, m);
   }
}

int AsmModule::vtable_label (CmmClass * cls)
{
   if (! vtable_labels.contains (cls))
      vtable_labels [cls] = named_label (cls->item_name + "_vtable", false);
   return vtable_labels [cls];
}

/* staticka polozka tridy => globalni promenna Trida_x */
static CmmSimpleDecl * member_decl (CmmClass * cls, string name);

int AsmModule::static_field_label (CmmSimpleDecl * field)
{
   // int T::x = 1; (definice mimo tridu) - navesti deklarace ve tride
   if (field->method_implementation)
      if (CmmSimpleDecl * m = member_decl (member_class (field), field->item_name))
         field = m;
   if (! static_field_labels.contains (field))
   {
      CmmClass * cls = member_class (field);
      static_field_order.add (field);
      string name = (cls != nullptr ? cls->item_name + "_" : string ("")) + field->item_name;
      // static member of a class of a library header: its symbol (_ZN7QObject16staticMetaObjectE)
      // (also of a class of the compiled source: its staticMetaObject is in the code of moc)
      if (cls != nullptr && cmm_lib_main != "")
      {
         string sym = cpp_special_symbol (cls, IntToStr ((int) field->item_name.length ()) + field->item_name + "E");
         if (sym != "") name = sym;
      }
      static_field_labels [field] = named_label (name, false);
      // the definition with a value is in a header (const int QXmlStreamReader_Table::lhs [] =
      // { ... }; of qxmlstream_p.h, included only by qxmlstream.cpp): the data are made here, as
      // g++ makes them in every unit that includes the definition (collect sees the main file only)
      if (cls != nullptr && cmm_lib_main != "" && ! static_field_defined.contains (field))
         for (int k = 0; k < cls->implementation_list.size (); k ++)
         {
            CmmSimpleDecl * d = cls->implementation_list.get (k);
            if (d == nullptr || d->item_name != field->item_name || d->is_function || is_func_decl (d)) continue;
            if (d->init == nullptr || d->init->value == nullptr || ! cmm_lib_file (d->src_file)) continue;
            static_field_defined.store (field, true);
            static_field_defns.store (field, d);
            if (simple_init (d) != nullptr) static_field_inits [field] = simple_init (d);
            if (d->init->value->toInitList () != nullptr) static_field_lists [field] = d->init->value;
            break;
         }
   }
   return static_field_labels [field];
}

/* ---- volani konstruktoru a destruktoru ---- */

/* volani bez argumentu (rdi, rsi uz nastavene): zarovnani zasobniku */
void AsmModule::call_aligned (CallTarget & target)
{
   SelfArg none;
   Sequence <CmmExpr *> args;
   emit_call (none, args, nullptr, target, CALLER);
}

/* konstruktor podle poctu argumentu; argumenty uz spocitane (count_expr) */
void AsmModule::call_ctor (CmmClass * cls, SelfArg & self, Sequence <CmmExpr *> & args,
                           CmmBasic * where, CmmClass * derived, int avail)
{
   if (! needs_ctor (cls)) return;
   Sequence <CmmSimpleDecl *> ctors;
   constructors (cls, ctors);
   int inx = ctors.size () == 0 ? 0 : select_ctor (cls, args.size (), where, derived, & args);
   CallTarget target;
   target.kind = CALL_LABEL;
   target.label = ctor_label (cls, inx);
   /* chybejici argumenty: implicitni hodnoty parametru (prvek pole T a [n], polozka bez
      inicializace - T (int k = 0)) */
   Sequence <CmmExpr *> all;
   for (int i = 0; i < args.size (); i++) all.add (args.get (i));
   CmmItemSect * params = ctors.size () > 0 ? params_of (ctors.get (inx)) : nullptr;
   int n = 0;
   for (CmmItem * p = params != nullptr ? params->first : nullptr; p != nullptr; p = p->next)
      if (CmmSimpleDecl * pd = p->toSimpleDecl ())
      {
         if (is_void_param (pd)) continue;
         if (n >= args.size () && pd->init != nullptr && pd->init->value != nullptr)
            if (CmmInitSimple * dv = pd->init->value->toInitSimple ())
               if (dv->inner_expr != nullptr)
               {
                  count_expr (dv->inner_expr);
                  all.add (dv->inner_expr);
               }
         n ++;
      }
   emit_call (self, all, ctors.size () > 0 ? ctors.get (inx) : nullptr, target, avail);
}

/* objekt nebo pole objektu na miste loc (na urovni prikazu - smi pouzit vsechny registry) */
void AsmModule::construct_object (ObjLoc loc, CmmType * type, Sequence <CmmExpr *> & args)
{
   long long acount = 0;
   if (CmmClass * ac = cpp_array_class (type, acount))
   {
      // member array of objects of a class of C++ (QBrush br [3] [20]): the default constructor
      // of every element
      if (! loc.in_this && cmm_lib_main != "" && args.size () == 0)
      {
         // a local array of objects of a class of C++ (QPointF pts [4]; QString ampm [2]; - the
         // destructors are called by destruct_object at the end of the variable):
         // the default constructor of every element
         Sequence <CmmExpr *> no_args;
         CppNode * plan = cpp_plan_ctor (complete_class (ac), no_args);
         if (plan->symbol == "") return;   // a class without constructors: the memory as it is
         if (plan->args.size () > 0)
            fail ("Unsupported array of objects of C++ class " + ac->item_name + ": default values of its constructor (asm)");
         if (acount > 16)
         {
            // QRgbMap table [1021]; a loop: the address of the element in rbx, the number of
            // the elements in r12 (kept by the called function, as below for the classes of C--)
            lea_loc (rbx, loc);
            a_mov_ri (r12, acount);
            int l = new_label ();
            a_bind (l);
            a_mov_rr (rdi, rbx);
            a_op_ri (OP_SUB, rsp, 8);
            cpp_call_symbol (plan->symbol);
            a_op_ri (OP_ADD, rsp, 8);
            a_op_ri (OP_ADD, rbx, cpp_class_exact (complete_class (ac)));
            a_op_ri (OP_SUB, r12, 1);
            a_jcc (C_NE, l);
            return;
         }
         for (long long k = 0; k < acount; k ++)
         {
            Memory em = loc.mem;
            em.offset += k * cpp_class_exact (complete_class (ac));   // (the size of an element, not rounded to 8 bytes)
            a_lea (rdi, em);
            a_op_ri (OP_SUB, rsp, 8);   // (five registers are saved: the stack is aligned for the call)
            cpp_call_symbol (plan->symbol);
            a_op_ri (OP_ADD, rsp, 8);
         }
         return;
      }
      if (! loc.in_this) fail ("Unsupported array of objects of C++ class " + ac->item_name + " (asm)");
      if (args.size () > 0) fail ("Unsupported initialization of an array of objects of " + ac->item_name + " (asm)");
      if (! needs_ctor (ac)) return;
      if (acount > 256) fail ("Array of " + IntToStr ((int) acount) + " objects of C++ class " + ac->item_name + " is not supported (asm)");
      Sequence <CmmExpr *> none;
      for (long long k = 0; k < acount; k ++)
         cpp_field_ctor (ac, loc.off + k * class_size (complete_class (ac)), none);
      return;
   }
   CmmClass * cls = class_of_type (type);
   if (cls != nullptr && is_cpp_class (cls))
   {
      // polozka tridy C-- typu trida C++: konstruktor C++ (lokalni a globalni objekty -
      // cpp_local, cpp_global)
      if (! loc.in_this) fail ("Unsupported object of C++ class " + cls->item_name + " (asm)");
      for (int i = 0; i < args.size (); i++) count_expr (args.get (i));
      cpp_field_ctor (cls, loc.off, args);
      return;
   }
   if (cls != nullptr)
   {
      if (! needs_ctor (cls)) return;
      for (int i = 0; i < args.size (); i++) count_expr (args.get (i));
      SelfArg self;
      self.mode = SELF_LOC;
      self.loc = loc;
      call_ctor (cls, self, args, nullptr, nullptr, ALL_REGS);
      return;
   }
   CmmExpr * lim = nullptr;
   cls = class_of_array (type, lim);
   if (cls != nullptr && needs_ctor (cls))
   {
      // pole objektu: adresa prvku v rbx, pocet v r12 (callee-saved)
      long long n = 0;
      if (! const_value (lim, n)) fail ("Array size must be constant");
      if (n <= 0) return;
      lea_loc (rbx, loc);
      a_mov_ri (r12, n);
      int l = new_label ();
      a_bind (l);
      SelfArg self;
      self.mode = SELF_REG;
      self.reg = rbx;
      Sequence <CmmExpr *> none;
      call_ctor (cls, self, none, nullptr, nullptr, ALL_REGS & ~ (bit (rbx) | bit (r12)));
      a_op_ri (OP_ADD, rbx, class_size (cls));
      a_op_ri (OP_SUB, r12, 1);
      a_jcc (C_NE, l);
   }
}

void AsmModule::destruct_object (ObjLoc loc, CmmType * type)
{
   long long acount = 0;
   if (CmmClass * ac = cpp_array_class (type, acount))
   {
      // member array of objects of a class of C++: destructors from the last element
      if (! needs_dtor (ac) || acount <= 0) return;
      long size = class_size (complete_class (ac));
      lea_loc (rbx, loc);
      a_op_ri (OP_ADD, rbx, (acount - 1) * size);
      a_mov_ri (r12, acount);
      int l = new_label ();
      a_bind (l);
      cpp_dtor_at (complete_class (ac), rbx);
      a_op_ri (OP_SUB, rbx, size);
      a_op_ri (OP_SUB, r12, 1);
      a_jcc (C_NE, l);
      return;
   }
   CmmClass * cls = class_of_type (type);
   if (cls != nullptr && is_cpp_class (cls))
   {
      lea_loc (rdi, loc);
      cpp_dtor_at (complete_class (cls), rdi);   // objekt tridy C++
      return;
   }
   SelfArg self;
   Sequence <CmmExpr *> none;
   CallTarget target;
   target.kind = CALL_LABEL;
   if (cls != nullptr)
   {
      if (! needs_dtor (cls)) return;
      self.mode = SELF_LOC;
      self.loc = loc;
      target.label = dtor_label (cls);
      emit_call (self, none, nullptr, target, ALL_REGS);
      return;
   }
   CmmExpr * lim = nullptr;
   cls = class_of_array (type, lim);
   if (cls != nullptr && needs_dtor (cls))
   {
      // pole objektu od posledniho prvku
      long long n = 0;
      if (! const_value (lim, n)) fail ("Array size must be constant");
      if (n <= 0) return;
      lea_loc (rbx, loc);
      a_op_ri (OP_ADD, rbx, (n - 1) * class_size (cls));
      a_mov_ri (r12, n);
      int l = new_label ();
      a_bind (l);
      self.mode = SELF_REG;
      self.reg = rbx;
      target.label = dtor_label (cls);
      emit_call (self, none, nullptr, target, ALL_REGS & ~ (bit (rbx) | bit (r12)));
      a_op_ri (OP_SUB, rbx, class_size (cls));
      a_op_ri (OP_SUB, r12, 1);
      a_jcc (C_NE, l);
   }
}

/* funkce fini do tabulky (vola se na konci main, od posledni) */
void AsmModule::register_fini (int label)
{
   fini_sites ++;
   Memory cnt; cnt.base = NO_REG; cnt.label = fini_count; cnt.size = 8;
   a_load (rcx, cnt);
   Memory tab; tab.base = NO_REG; tab.label = fini_tab;
   a_lea (rdx, tab);
   Memory f; f.base = NO_REG; f.label = label;
   a_lea (rax, f);
   Memory slot = mem_reg (rdx); slot.index = rcx; slot.scale = 8;
   a_store (slot, rax);
   a_op_ri (OP_ADD, rcx, 1);
   a_store (cnt, rcx);
}

/* staticka lokalni promenna (lazy_static): inicializace pri prvnim pruchodu, destruktor na konci main */
void AsmModule::static_object (CmmSimpleDecl * decl)
{
   AsmVar * v = var_of (decl);
   int guard = new_label ();
   guard_labels.add (guard);
   Memory g; g.base = NO_REG; g.label = guard; g.size = 8;
   int skip = new_label ();
   a_load (rax, g);
   a_test_rr (rax, rax);
   a_jcc (C_NE, skip);
   a_store_imm (g, 1);
   local_value (decl, v);   // jako lokalni promenna: konstruktor, kopie, hodnota
   ObjLoc loc;
   loc.mem = var_mem (v);
   if (global_needs_dtor (decl->item_type))
   {
      int fl = named_label ("cm_fini_" + decl->item_name, true);
      DtorVar dv;
      dv.loc = loc;
      dv.type = decl->item_type;
      Sequence <DtorVar> list;
      list.add (dv);
      add_pending_fini (fl, list);
      register_fini (fl);
   }
   a_bind (skip);
}

/* funkce fini k vygenerovani na konci programu: navesti a objekty (od posledniho) */
void AsmModule::add_pending_fini (int label, Sequence <DtorVar> & objects)
{
   pending_fini.add (label);
   for (int i = 0; i < objects.size (); i++)
      pending_objects.add (objects [i]);
   pending_fini_end.add (pending_objects.size ());
}

/* funkce, ktera zavola destruktory objektu (od posledniho) */
void AsmModule::code_fini (int label, string name, Sequence <DtorVar> & objects)
{
   frame_size = 0;
   this_var = nullptr;
   cur_result = nullptr;
   cur_ref = false;
   func_local = true;
   func_weak = false;
   func_prologue (label, name);
   for (size_t i = objects.size (); i > 0; i--)
      destruct_object (objects [i - 1].loc, objects [i - 1].type);
   func_epilogue ();
}

/* ---- dynamic_cast, static_cast, ... ---- */

/* popis tridy pro dynamic_cast: { jmeno, popis baze } (data na konci programu) */
int AsmModule::class_info_label (CmmClass * cls)
{
   if (! info_labels.contains (cls))
   {
      info_labels [cls] = named_label (cls->item_name + "_cm_info", false);
      info_order.add (cls);
      CmmClass * base = base_class (cls);
      if (base != nullptr) class_info_label (base);
   }
   return info_labels [cls];
}

/* dynamic_cast <T *> (p): cm_dyncast (p, posun vptr, popis T) - NULL, neni-li objekt T;
   dynamic_cast <T &> (x): cm_dyncast_ref (adresa, ...) - chyba bad_cast;
   static_cast, reinterpret_cast, const_cast: hodnota (cisla prevod), reference adresa */
void AsmModule::gen_modern_cast (CmmModernCastExpr * m, int t, int avail, bool want_addr)
{
   CmmType * target = spec_type (m->type->type_spec);
   CmmClass * cls = class_of_type (target);
   bool ref = m->type->declarator != nullptr && m->type->declarator->toReferenceDeclarator () != nullptr;
   CmmExpr * param = m->param;

   if (m->cast_kind == dynamicCast && cls != nullptr)
   {
      CmmClass * from = class_of_ptr (param->item_type);
      if (from == nullptr) from = class_of_type (param->item_type);
      // classes of library headers (--lib-headers: dynamic_cast <QTabWidget *> (widget)): objects
      // with the virtual tables and the type information of g++ - __dynamic_cast of the C++
      // run-time library (source, type information of both classes, -1: no hint); null stays null.
      // (cm_dyncast of cminirt read its own class information from the table of g++ and failed.)
      if (cmm_lib_main != "" && ! ref && from != nullptr && is_cpp_class (complete_class (cls)) && is_cpp_class (complete_class (from)))
      {
         string dst_vt = cpp_lib_vtable_symbol (complete_class (cls));
         string src_vt = cpp_lib_vtable_symbol (complete_class (from));
         long up = cpp_base_offset (complete_class (from), complete_class (cls));
         if (up >= 0)
         {
            // to a base: no run-time check, the pointer of the base subobject (null stays null)
            gen (param, t, avail);
            if (up > 0)
            {
               int skip = new_label ();
               a_test_rr (t, t);
               a_jcc (C_E, skip);
               a_op_ri (OP_ADD, t, up);
               a_bind (skip);
            }
            return;
         }
         if (dst_vt.length () > 4 && src_vt.length () > 4)
         {
            int all_regs = avail | CALLER;
            int do_cast = new_label ();
            int done = new_label ();
            gen (param, rax, all_regs);
            a_test_rr (rax, rax);
            a_jcc (C_NE, do_cast);
            a_jmp (done);
            a_bind (do_cast);
            rt_arg ();
            lib_lea_typeinfo (rax, complete_class (from)); rt_arg ();
            lib_lea_typeinfo (rax, complete_class (cls)); rt_arg ();
            a_mov_ri (rax, -1); rt_arg ();
            rt_finish ("__dynamic_cast", 4);
            a_bind (done);
            if (t != rax) a_mov_rr (t, rax);
            return;
         }
      }
      CmmClass * root = vptr_root (from != nullptr ? from : cls);
      long offset = has_vptr (root) ? vptr_offset (root) : 0;
      int all = avail | CALLER;
      int info = class_info_label (cls);
      {
         { int r = rax; if (ref) gen_addr (param, r, all); else gen (param, r, all); } rt_arg ();
         { int r = rax; a_mov_ri (r, offset); } rt_arg ();
         { int r = rax; Memory mi; mi.base = NO_REG; mi.label = info; a_lea (r, mi); } rt_arg ();
         rt_finish (ref ? "cm_dyncast_ref" : "cm_dyncast", 3);
      }
      if (t != rax) a_mov_rr (t, rax);
      return;
   }
   // static_cast <const QWidget *> (pd) with a QPaintDevice * (qt_x11Info of qpaintdevice_x11.cpp):
   // a pointer (or a reference) to a base that is not the first one becomes a pointer to the
   // derived object - the offset of the base is taken off (null stays null); to a base: added
   long shift = 0;
   // (the class of const QWidget *: the type without const)
   CmmClass * to_cls = cls;
   if (to_cls == nullptr && cmm_lib_main != "" && m->type->type_spec != nullptr)
   {
      CmmItem * ts = m->type->type_spec;
      for (int guard = 0; ts != nullptr && guard < 10; guard ++)
      {
         if (CmmConstSpecifier * cs = ts->toConstSpecifier ()) ts = cs->type_spec;
         else if (CmmDeclSpec * ds = ts->toDeclSpec ()) ts = ds->type_spec;
         else break;
      }
      if (CmmExpr * te = ts != nullptr ? ts->toExpr () : nullptr) to_cls = class_of_type (spec_type (te));
   }
   if (cmm_lib_main != "" && m->cast_kind == staticCast && to_cls != nullptr && param != nullptr && param->item_type != nullptr)
   {
      CmmClass * to = complete_class (to_cls);
      bool pointer = m->type->declarator != nullptr && m->type->declarator->toPointerDeclarator () != nullptr;
      CmmType * pt = param->item_type;
      if (CmmReferenceDeclarator * rd = pt->toReferenceDeclarator ()) pt = rd->type_from;
      CmmClass * from = nullptr;
      if (pointer && pt != nullptr && is_pointer_type (pt)) from = complete_class (class_of_ptr (pt));
      else if (ref && pt != nullptr && ! is_pointer_type (pt)) from = complete_class (class_of_type (pt));
      if (from != nullptr && to != nullptr && from != to && is_cpp_class (from) && is_cpp_class (to))
      {
         long down = cpp_base_offset (to, from);   // from is a base of to
         long up = cpp_base_offset (from, to);     // to is a base of from
         if (down > 0) shift = - down;
         else if (up > 0) shift = up;
      }
   }
   if (ref || want_addr)
   {
      gen_addr (param, t, avail);
      if (shift != 0) a_op_ri (OP_ADD, t, shift);
      return;
   }
   gen (param, t, avail);
   if (shift != 0)
   {
      int skip = new_label ();
      a_test_rr (t, t);
      a_jcc (C_E, skip);
      a_op_ri (OP_ADD, t, shift);
      a_bind (skip);
   }
   if (m->type->declarator == nullptr || m->type->declarator->kind == emptyDeclarator)
      convert (t, param->item_type, target);   // static_cast <double> (i) - deklarator je prazdny
}

/* ---- new, delete ---- */

void AsmModule::gen_new (CmmNewExpr * n, int t, int avail)
{
   if (cpp_new (n, t, avail)) return;   // trida C++
   CmmNewTypeId * ti = n->type1;
   if (ti == nullptr) fail ("Unsupported new (asm)");
   bool ptr = ti->ptr != nullptr && ti->ptr->first != nullptr;
   CmmType * type = spec_type (ti->type_spec);
   long size = ptr ? 8 : type_size (type);
   CmmClass * cls = ptr ? nullptr : class_of_type (type);
   Sequence <CmmExpr *> args;
   if (n->init_list != nullptr)
      for (CmmItem * a = n->init_list->first; a != nullptr; a = a->next)
         if (CmmExpr * x = a->toExpr ())
            args.add (x);

   CallTarget calloc_fn;
   calloc_fn.kind = CALL_EXTERN;
   calloc_fn.name = "calloc";

   if (ti->first != nullptr)
   {
      // new T [n]: vynulovana pamet (a class with a constructor or a destructor: the parser
      // made it the call of cm_new_objects <T>, lib/cmm-containers.h - lower_new_array in comp.cc)
      if (cls != nullptr && needs_ctor (cls)) fail ("new T [n] with constructor is not supported (asm)");
      gen (ti->first->value, rdi, avail | CALLER);
      a_mov_ri (rsi, size);
      call_aligned (calloc_fn);
      if (t != rax) a_mov_rr (t, rax);
      return;
   }

   a_mov_ri (rdi, 1);
   a_mov_ri (rsi, size);
   call_aligned (calloc_fn);
   // new T (other) of a class with constructors, none of them the copy constructor
   // (d_ptr = new QPrinterInfoPrivate (* src.d_ptr)): a copy of the object, as T c (other)
   bool new_copy = cls != nullptr && args.size () == 1 && cmm_lib_main != "" && needs_ctor (cls) &&
                   copy_init (cls, n->init_list) != nullptr && args.get (0)->item_type != nullptr &&
                   ! is_pointer_type (args.get (0)->item_type);
   if (! new_copy && ((cls != nullptr && needs_ctor (cls)) || (cls == nullptr && args.size () == 1)))
   {
      // ukazatel musi prezit volani konstruktoru (vypocet argumentu): callee-saved registr
      int r = pick (avail & CALLEE, (bit (t) & CALLEE) ? t : -1);
      if (r < 0) fail ("No register available (new)");
      a_mov_rr (r, rax);
      if (cls != nullptr)
      {
         SelfArg self;
         self.mode = SELF_REG;
         self.reg = r;
         call_ctor (cls, self, args, n, nullptr, avail & ~ bit (r));
      }
      else
      {
         // new int (5)
         int rv = pick (avail & ~ bit (r), -1);
         gen (args.get (0), rv, avail & ~ bit (r));
         store (mem_reg (r), rv, type);
      }
      if (t != r) a_mov_rr (t, r);
      return;
   }
   // new T (other) of a class of the source without a constructor (new UsageInfo (* src) of
   // QList <UsageInfo>::node_copy, compiled by cmm): a copy of the object
   if (cls != nullptr && args.size () == 1 && cmm_lib_main != "" && args.get (0)->item_type != nullptr &&
       ! is_pointer_type (args.get (0)->item_type) &&
       (new_copy || complete_class (class_of_type (args.get (0)->item_type)) == complete_class (cls)))
   {
      int r = pick (avail & CALLEE, (bit (t) & CALLEE) ? t : -1);
      int rs = pick (avail & CALLEE & ~ bit (r), -1);
      if (r < 0 || rs < 0) fail ("No register available (new)");
      a_mov_rr (r, rax);
      count_expr (args.get (0));
      gen_addr (args.get (0), rs, avail & ~ bit (r));
      int tmp = pick (avail & ~ bit (r) & ~ bit (rs), -1);
      if (tmp < 0) fail ("No register available (new)");
      copy_value (r, rs, type, tmp);
      if (t != r) a_mov_rr (t, r);
      return;
   }
   if (cls != nullptr && args.size () > 0) fail ("Constructor arguments for class without constructor (asm)");
   if (t != rax) a_mov_rr (t, rax);
}

void AsmModule::gen_delete (CmmDeleteExpr * d, int t, int avail)
{
   if (cpp_delete (d, t, avail)) return;   // trida C++
   CmmExpr * p = d->param;
   int r = pick (avail & CALLEE, (bit (t) & CALLEE) ? t : -1);
   if (r < 0) fail ("No register available (delete)");
   gen (p, r, avail);
   CmmClass * cls = class_of_ptr (p->item_type);
   SelfArg none;
   Sequence <CmmExpr *> no_args;
   // (delete [] p of objects with a destructor: cm_delete_objects <T>, lower_new_array in comp.cc)
   if (cls != nullptr && ! d->a_array && (virtual_dtor_index (cls) >= 0 || needs_dtor (cls)))
   {
      int skip = new_label ();
      a_test_rr (r, r);
      a_jcc (C_E, skip);
      SelfArg self;
      self.mode = SELF_REG;
      self.reg = r;
      CallTarget target;
      int inx = virtual_dtor_index (cls);
      if (inx >= 0)
      {
         target.kind = CALL_VIRTUAL;
         target.vptr_off = vptr_offset (cls);
         target.slot = inx + 1;
      }
      else
      {
         target.kind = CALL_LABEL;
         target.label = dtor_label (cls);
      }
      emit_call (self, no_args, nullptr, target, avail & ~ bit (r));
      a_bind (skip);
   }
   a_mov_rr (rdi, r);
   CallTarget free_fn;
   free_fn.kind = CALL_EXTERN;
   free_fn.name = "free";
   emit_call (none, no_args, nullptr, free_fn, avail & ~ bit (r));
   a_mov_ri (t, 0);
}

/* ---- metody, konstruktory, destruktory ---- */

void AsmModule::code_method (CmmClass * cls, CmmSimpleDecl * decl, CmmSimpleDecl * defn)
{
   bool st = is_static_decl (decl);
   Sequence <CmmSimpleDecl *> params;
   cpp_current_class = cls;   // implicitni this ve tride odvozene od tridy C++
   cpp_current_const = cpp_const_method (defn);
   cpp_abi_params = cmm_lib_main != "" && (is_cpp_class (cls) || src_abi_method (cls, decl));
   frame_size = frame_of (defn, defn->body, ! st, params);
   cur_result = result_type (decl);
   cur_ref = returns_ref (decl);
   int l = method_label (cls, decl);
   func_local = ! defn->method_implementation;   // telo ve tride - v kazdem souboru (T::f - globalni)
   func_weak = cm_weak_decl (decl);
   // --lib-headers: inline bool QRect::intersects (const QRect & r) const { ... } in a source
   // (qwidget_qws.cpp, the method is defined in qrect.cpp too): a weak symbol, as an inline
   // function of C++ is - two objects with it are linked together
   if (cmm_lib_main != "" && is_cpp_class (cls) && defn->method_implementation && is_inline_decl (defn))
      func_weak = true;
   if (lib_lazy_coding && ! func_local) func_weak = true;   // a method of a header: every unit that uses it has it
   if (cm_ti_global (decl)) func_local = false;   // --instances: globalni symbol
   func_prologue (l, label_text [l]);
   store_params (params, ! st);
   ret_label = new_label ();
   code_stat (defn->body);   // parametry hodnotou: CmmDestroyStat na konci tela
   a_mov_ri (rax, 0);
   a_bind (ret_label);
   func_epilogue ();
   this_var = nullptr;
}

/* konstruktor: baze, vptr, polozky (inicializacni seznam, inicializace ve tride), telo */
void AsmModule::code_constructor (CmmClass * cls, CmmSimpleDecl * ctor, int inx)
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

   Sequence <CmmSimpleDecl *> params;
   cpp_current_class = cls;
   cpp_current_const = false;
   cpp_abi_params = false;
   frame_size = frame_of (pdecl, defn != nullptr ? defn->body : nullptr, true, params, cls, init);
   long init_extra = cpp_ctor_init_bytes (pdecl, cls);   // argumenty konstruktoru baze C++
   if (init_extra > 0)
   {
      cpp_temp_base -= init_extra;   // oblast docasnych objektu nize (nad ni jsou promenne)
      cpp_temp_size += init_extra;
      frame_size = (frame_size + init_extra + 15) / 16 * 16;
   }
   cur_result = nullptr;
   cur_ref = false;
   int l = ctor_label (cls, inx);
   func_local = defn == nullptr || ! defn->method_implementation;   // implicitni nebo telo ve tride
   func_weak = false;
   func_prologue (l, label_text [l]);
   store_params (params, true);
   ret_label = new_label ();

   /* baze */
   CmmClass * base = base_class (cls);
   if (base != nullptr && cpp_base_class_common (cls) != nullptr)
   {
      // baze trida C++ (Qt): konstruktor C++, vlastni kopie vtable (instr-asm-cpp.inc)
      Sequence <CmmExpr *> args;
      if (init != nullptr)
         for (CmmMemberInitializer * m = init->first; m != nullptr; m = m->next)
            if (m->simp_name != nullptr && m->simp_name->id == base->item_name && m->params != nullptr)
               for (CmmItem * a = m->params->first; a != nullptr; a = a->next)
                  if (CmmExpr * x = a->toExpr ())
                     args.add (x);
      cpp_derived_ctor (cls, args);
   }
   else if (base != nullptr && needs_ctor (base))
   {
      Sequence <CmmExpr *> args;
      if (init != nullptr)
         for (CmmMemberInitializer * m = init->first; m != nullptr; m = m->next)
            if (m->simp_name != nullptr && m->simp_name->id == base->item_name && m->params != nullptr)
               for (CmmItem * a = m->params->first; a != nullptr; a = a->next)
                  if (CmmExpr * x = a->toExpr ())
                     args.add (x);
      for (int i = 0; i < args.size (); i++) count_expr (args.get (i));
      SelfArg self;
      self.mode = SELF_THIS;
      call_ctor (base, self, args, pdecl != nullptr ? (CmmBasic *) pdecl : cls, cls, ALL_REGS);
   }

   // a class of the source over a class of the source with a base of C++ (the second level): the
   // constructor of its base set the table of the base - now its own one
   if (base != nullptr && cpp_base_class_common (cls) == nullptr && cpp_root_class_common (cls) != nullptr)
      cpp_derived_vtable (cls);

   /* ukazatel na tabulku virtualnich metod */
   if (has_vptr (cls))
   {
      load_this (rax);
      Memory vt; vt.base = NO_REG; vt.label = vtable_label (cls);
      a_lea (rcx, vt);
      Memory m = mem_reg (rax); m.offset = vptr_offset (cls);
      a_store (m, rcx);
   }

   /* polozky */
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * field = item->toSimpleDecl ())
         if (is_field (field))
         {
            Sequence <CmmExpr *> args;
            if (init != nullptr)
               for (CmmMemberInitializer * m = init->first; m != nullptr; m = m->next)
                  if (m->simp_name != nullptr && m->simp_name->id == field->item_name && m->params != nullptr)
                     for (CmmItem * a = m->params->first; a != nullptr; a = a->next)
                        if (CmmExpr * x = a->toExpr ())
                           args.add (x);
            ObjLoc loc;
            loc.in_this = true;
            loc.off = field_offset (field);
            if (is_ref_decl (field))
            {
               // reference: adresa z inicializatoru konstruktoru (: r (x)) nebo z tridy
               // (T & r = x; - inicializace v tele tridy)
               CmmExpr * e = args.size () > 0 ? args.get (0) : simple_init (field);
               if (e != nullptr)
               {
                  count_expr (e);
                  gen_addr (e, rax, ALL_REGS);
                  load_this (rcx);
                  Memory m = mem_reg (rcx); m.offset = loc.off;
                  a_store (m, rax);
               }
            }
            else if (copy_init_field (field, init) != nullptr)
            {
               // cecko: B (A x) : a (x), value (v) - kopie objektu / struktury (jako T y = x;)
               CmmExpr * src = copy_init_field (field, init);
               count_expr (src);
               gen (src, rax, ALL_REGS);   // adresa zdroje
               a_mov_rr (r12, rax);
               load_this (rbx);
               Memory m = mem_reg (rbx); m.offset = loc.off;
               a_lea (rbx, m);
               copy_value (rbx, r12, field->item_type, rax);
            }
            else if (object_needs (field->item_type, true))
            {
               if (args.size () == 0)
                  field_default_args (field, args);   // string name = "shape"; - hodnota ze tridy
               // --lib-headers: a member of a class of C++ with a value in the class of the
               // source (std::string lang = "x"; - the value was left out, the member was made
               // by its default constructor)
               if (args.size () == 0 && cmm_lib_main != "" && field->init != nullptr)
                  if (CmmClass * fcls = class_of_type (field->item_type))
                     if (is_cpp_class (complete_class (fcls)))
                     {
                        bool found = false;
                        lib_field_args (nullptr, field, args, found);
                        for (int i = 0; i < args.size (); i++) count_expr (args.get (i));
                     }
               construct_object (loc, field->item_type, args);
            }
            else if (args.size () > 0 || simple_init (field) != nullptr)
            {
               CmmExpr * e = args.size () > 0 ? args.get (0) : simple_init (field);
               if (is_aggregate (field->item_type)) fail ("Unsupported field initialization: " + field->item_name);
               count_expr (e);
               gen (e, rax, ALL_REGS);
               convert (rax, e->item_type, field->item_type);
               load_this (rcx);
               Memory m = mem_reg (rcx); m.offset = loc.off;
               long bo = 0, bs = 0, bsh = 0, bw = 0;
               if (c_bit_field (field, bo, bs, bsh, bw)) store_bits (m, rax, field);
               else store (m, rax, field->item_type);
            }
         }

   /* telo */
   if (defn != nullptr && defn->body != nullptr)
      code_stat (defn->body);
   a_bind (ret_label);
   func_epilogue ();
   this_var = nullptr;
}

/* destruktor: vptr, telo, polozky (obracene), baze */
void AsmModule::code_destructor (CmmClass * cls)
{
   CmmSimpleDecl * dtor = user_destructor (cls);
   CmmSimpleDecl * defn = dtor == nullptr ? nullptr : definition (cls, dtor);
   Sequence <CmmSimpleDecl *> params;
   cpp_abi_params = false;
   frame_size = frame_of (nullptr, defn != nullptr ? defn->body : nullptr, true, params);
   cur_result = nullptr;
   cur_ref = false;
   int l = dtor_label (cls);
   func_local = defn == nullptr || ! defn->method_implementation;
   func_weak = false;
   func_prologue (l, label_text [l]);
   store_params (params, true);
   ret_label = new_label ();

   if (has_vptr (cls))
   {
      // virtualni metody v tele destruktoru: tato trida (ne odvozena)
      load_this (rax);
      Memory vt; vt.base = NO_REG; vt.label = vtable_label (cls);
      a_lea (rcx, vt);
      Memory m = mem_reg (rax); m.offset = vptr_offset (cls);
      a_store (m, rcx);
   }

   if (defn != nullptr && defn->body != nullptr)
      code_stat (defn->body);
   a_bind (ret_label);   // return v tele destruktoru: polozky a baze se zrusi

   Sequence <CmmSimpleDecl *> fields;
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * field = item->toSimpleDecl ())
         if (is_field (field) && ! is_ref_decl (field))
            fields.add (field);
   for (size_t i = fields.size (); i > 0; i--)
   {
      CmmSimpleDecl * field = fields [i - 1];
      if (object_needs (field->item_type, false))
      {
         ObjLoc loc;
         loc.in_this = true;
         loc.off = field_offset (field);
         destruct_object (loc, field->item_type);
      }
   }
   CmmClass * base = base_class (cls);
   if (base != nullptr && cpp_base_class_common (cls) != nullptr)
      cpp_derived_dtor (cls);   // destruktor baze C++ (D1)
   else if (base != nullptr && has_dtor_function (base))
   {
      SelfArg self;
      self.mode = SELF_THIS;
      Sequence <CmmExpr *> none;
      CallTarget target;
      target.kind = CALL_LABEL;
      target.label = dtor_label (base);
      emit_call (self, none, nullptr, target, ALL_REGS);
   }
   func_epilogue ();
   this_var = nullptr;
}

void AsmModule::code_class (CmmClass * cls)
{
   class_layout (cls);
   Sequence <CmmSimpleDecl *> ctors;
   constructors (cls, ctors);
   // oddeleny preklad: konstruktor / destruktor deklarovany ve tride bez definice v tomto
   // souboru (T::T () v jinem souboru) se negeneruje - navesti je extern
   if (needs_ctor (cls))
   {
      if (ctors.size () == 0) code_constructor (cls, nullptr, 0);
      for (int i = 0; i < ctors.size (); i++)
         if (definition (cls, ctors.get (i)) != nullptr)
            code_constructor (cls, ctors.get (i), i);
         else
            ctor_label (cls, i);   // jen navesti (volani)
   }
   CmmSimpleDecl * user_dtor = user_destructor (cls);
   if (has_dtor_function (cls) && (user_dtor == nullptr || definition (cls, user_dtor) != nullptr))
      code_destructor (cls);

   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * decl = item->toSimpleDecl ())
         if (decl->is_function && ! is_ctor_decl (decl) && ! is_dtor_decl (decl) && ! is_pure (decl))
         {
            CmmSimpleDecl * defn = definition (cls, decl);
            if (defn != nullptr && defn->body != nullptr)
               code_method (cls, decl, defn);
         }
   if (cpp_root_class_common (cls) != nullptr)
      cpp_derived_thunks (cls);   // D1, D0 pro vtable (instr-asm-cpp.inc)
}

/* ======================================================================

   Globalni promenne

   ====================================================================== */

/* the function of the init array of a unit without main */
void AsmModule::code_unit_init ()
{
   CmmSimpleDecl * decl = new CmmSimpleDecl;
   decl->item_name = unique_name ("cm_unit_init");
   decl->is_function = true;
   CmmCompoundStat * body = new CmmCompoundStat;
   body->body = new CmmItemSect;
   decl->body = body;
   unit_init_decl = decl;
   code_function (decl);
   a_init_array (func_label (decl->item_name));
}

/* __attribute__ ((aligned (N))) of a global variable or of the class of its type (the page
   tables and the GDT of the kernel of ToaruOS): the alignment of its data, 8 otherwise */
long AsmModule::global_align (CmmSimpleDecl * decl)
{
   long a = 8;
   if (decl == nullptr || cmm_lib_main == "") return a;
   if (cmm_var_aligned.contains (decl->item_name) && cmm_var_aligned.get (decl->item_name) > a) a = cmm_var_aligned.get (decl->item_name);
   CmmType * t = decl->item_type;
   while (t != nullptr && t->toArrayDeclarator () != nullptr) t = t->toArrayDeclarator ()->type_from;
   if (t != nullptr && t->toPointerDeclarator () == nullptr)
      if (CmmClass * cls = complete_class (class_of_type (t)))
         if (cmm_class_aligned.contains (cls) && cmm_class_aligned.get (cls) > a) a = cmm_class_aligned.get (cls);
   return a;
}

void AsmModule::global_variable (CmmSimpleDecl * decl, bool local_static)
{
   AsmVar * v = new AsmVar;
   v->global = true;
   v->is_array = is_array_type (decl->item_type);
   v->label = new_label ();
   // (the real libstdc++: a variable of the program has its symbol of C++ - the name, with the
   // ABI tag when its type is a std::string: the code of g++ names it so)
   string vsym = decl->item_name;
   if (! local_static && cmm_lib_main != "" && cmm_imacros != "" && cpp_lib_var_symbol (decl) != "") vsym = cpp_lib_var_symbol (decl);
   a_symbol (v->label, local_static ? "S_" + decl->item_name + "_" + IntToStr (v->label) : vsym, false);
   decl->addr = v;
   // --pic: a global variable with a symbol is used as an extern one - its address from the
   // global offset table (is_extern_var); the variable itself is kept for its data
   if (cmm_pic && cmm_lib_main != "" && ! local_static && ! is_static_decl (decl) &&
       ! (decl->type_spec != nullptr && is_const_spec (decl->type_spec)))
   {
      pic_vars.store (decl, v);
      extern_vars.store (decl, true);
      decl->addr = nullptr;
   }
   data_vars.add (decl);
   data_static.add (local_static);
}

/* a global variable of a simple type (a number, a pointer) with a value that is a call of a
   function: the value is computed when the program starts (--lib-headers) */
bool AsmModule::global_dynamic_value (CmmSimpleDecl * d)
{
   if (d == nullptr || d->item_type == nullptr || is_ref_decl (d) || is_array_type (d->item_type)) return false;
   if (is_object_type (d->item_type) || is_value_type (d->item_type)) return false;
   CmmExpr * e = simple_init (d);
   while (e != nullptr && e->kind == subexprExpr && e->toSubexprExpr ()->param != nullptr) e = e->toSubexprExpr ()->param;
   if (e == nullptr || e->kind != callExpr) return false;
   CmmCallExpr * call = e->toCallExpr ();
   if (call->left == nullptr || convClass (call->left->item_decl) != nullptr) return false;   // T (x)
   long long v;
   double dv;
   if (const_value (e, v) || const_double (e, dv)) return false;
   return true;
}

void AsmModule::global_init (CmmExpr * e, long size, CmmType * type)
{
   // (x), static_cast <T> (x) with a constant inside
   if (cmm_lib_main != "" && e != nullptr)
   {
      if (e->kind == subexprExpr && e->toSubexprExpr ()->param != nullptr && e->toSubexprExpr ()->param->kind == stringValue)
      { global_init (e->toSubexprExpr ()->param, size, type); return; }
      if (e->kind == modernCastExpr && ! is_real_type (type))
         if (CmmModernCastExpr * mc = e->toModernCastExpr ())
         {
            long long cv;
            if (mc->param != nullptr && const_value (mc->param, cv)) { global_init (mc->param, size, type); return; }
            // reinterpret_cast <QMetaType::Constructor> (qConstructQFont) of qguivariant.cpp: a
            // pointer to a function converted to another type of a pointer - the same address
            if (mc->param != nullptr && size == 8 && ! is_real_type (mc->param->item_type))
            {
               CmmExpr * inner = mc->param;
               while (inner->kind == subexprExpr && inner->toSubexprExpr ()->param != nullptr) inner = inner->toSubexprExpr ()->param;
               if (inner->kind == simpleName || inner->kind == templateName || inner->kind == addrExpr)
               { global_init (inner, size, type); return; }
            }
         }
      // (QT_FT_Raster_Render_Func) qt_ft_black_render of qblackraster.c, (void *) & x: a cast of
      // C of an address (a function, a global variable) - the same address
      if (e->kind == castExpr && size == 8 && ! is_real_type (type))
         if (CmmCastExpr * ce = e->toCastExpr ())
            if (ce->right != nullptr && ! is_real_type (ce->right->item_type))
            {
               CmmExpr * inner = ce->right;
               while (inner->kind == subexprExpr && inner->toSubexprExpr ()->param != nullptr) inner = inner->toSubexprExpr ()->param;
               long long cv;
               if (! const_value (e, cv) &&
                   (inner->kind == simpleName || inner->kind == templateName || inner->kind == addrExpr ||
                    inner->kind == stringValue || inner->kind == castExpr))
               { global_init (inner, size, type); return; }
            }
      // static const QConstructQFont qConstructQFont = qMetaTypeConstructHelper <QFont>; used in
      // the initializer of another global: the value of that constant (a function)
      if (e->kind == simpleName)
         if (CmmSimpleDecl * cd = convSimpleDecl (e->item_decl))
            if (! cd->is_function && ! is_func_decl (cd) && member_class (cd) == nullptr && cd->item_type != nullptr &&
                is_const_spec (cd->type_spec))
               if (CmmExpr * ci = simple_init (cd))
               {
                  CmmExpr * inner = ci;
                  while (inner->kind == subexprExpr && inner->toSubexprExpr ()->param != nullptr) inner = inner->toSubexprExpr ()->param;
                  if (inner->kind == templateName || (inner->kind == simpleName && inner->item_decl != nullptr &&
                      convSimpleDecl (inner->item_decl) != nullptr && convSimpleDecl (inner->item_decl)->is_function))
                  { global_init (inner, size, type); return; }
               }
   }
   if (is_real_type (type))
   {
      // double, float: 64bitovy obraz (float zaokrouhleny)
      double d;
      if (! const_double (e, d)) fail ("Global initializer must be constant");
      if (is_float_type (type))
      {
         // float: 4 bajty (little endian)
         float f = (float) d;
         int bits = 0;
         memcpy (&bits, &f, 4);
         for (int i = 0; i < 4; i++) a_data_b ((bits >> (8 * i)) & 0xFF);
      }
      else
         a_data_q (double_bits (d, false));
      return;
   }
   long long v;
   if (const_value (e, v))
   {
      v = c_int_fit (v, type);   // bool b = 256 => 1, char c = 300
      if (size == 8) a_data_q (v);
      else
         for (long i = 0; i < size; i++) a_data_b ((v >> (8 * i)) & 0xFF);   // short, int (little endian)
      return;
   }
   if (e->kind == stringValue)
   {
      int n = new_label ();
      a_string_const (n, string_text (e->toStringValue ()));
      a_data_q_label (n);
      return;
   }
   if (e->kind == addrExpr)
      if (AsmVar * var = var_of (e->toAddrExpr ()->param->item_decl))
         if (var->global)
         {
            a_data_q_label (var->label);
            return;
         }
   // & x, x an extern variable of another unit (extern char end []; static uintptr_t top =
   // (uintptr_t) & end; - a symbol of the link script of the kernel of ToaruOS): its address
   if (e->kind == addrExpr && cmm_lib_main != "" && size == 8)
   {
      CmmExpr * xp = e->toAddrExpr ()->param;
      if (xp != nullptr && xp->kind == simpleName && is_extern_var (xp->item_decl))
      {
         a_data_q_extern (extern_var_name (xp));
         return;
      }
   }
   // & T::staticMember (the code of moc: & QWidget::staticMetaObject)
   if (e->kind == addrExpr && cmm_lib_main != "")
   {
      CmmExpr * ap = e->toAddrExpr ()->param;
      CmmDecl * ad = ap->item_decl;
      if (ad == nullptr)
         if (CmmCompoundName * cn = ap->toCompoundName ())
            if (cn->right != nullptr) ad = cn->right->item_decl;
      // & staticMember in the definition of another static member of the same class (the code
      // of the moc of Qt 4: & staticMetaObjectExtraData in staticMetaObject) - the name is not
      // bound, the class that is initialized is known
      if ((ad == nullptr || ! is_static_field (ad)) && ap->kind == simpleName && global_init_class != nullptr)
         if (CmmSimpleDecl * own = member_decl (global_init_class, get_simple_name (ap)))
            ad = own;
      if (ad != nullptr && is_static_field (ad))
      {
         a_data_q_label (static_field_label (convSimpleDecl (ad)));
         return;
      }
   }
   // variable.member where the member is an array at the start of a global variable
   // (qt_meta_stringdata_Edit.data of the code of moc): the address of the variable
   if (e->kind == fieldExpr && cmm_lib_main != "")
      if (CmmAccessExpr * fa = e->toAccessExpr ())
         if (fa->left != nullptr && fa->left->kind == simpleName)
            if (AsmVar * var = var_of (fa->left->item_decl))
            {
               CmmSimpleDecl * f = convSimpleDecl (fa->field_name != nullptr && fa->field_name->item_decl != nullptr ? fa->field_name->item_decl : e->item_decl);
               if (var->global && f != nullptr && is_field (f) && is_array_type (f->item_type))
               {
                  if (field_offset (f) != 0)
                     fail ("Global initializer: address of the member " + f->item_name + " that is not at the start of the variable, line " + IntToStr (e->src_line));
                  a_data_q_label (var->label);
                  return;
               }
            }
   // A self-reference in static data, for example T::x = { ..., x.array, ... }.
   // The parser leaves item_decl of both names empty here, but the class being
   // initialized is known and both declarations can be found by their names.
   if (e->kind == fieldExpr && cmm_lib_main != "" && global_init_class != nullptr)
      if (CmmAccessExpr * fa = e->toAccessExpr ())
         if (fa->left != nullptr && fa->left->kind == simpleName)
            if (CmmSimpleDecl * owner = member_decl (global_init_class, get_simple_name (fa->left)))
            {
               CmmSimpleDecl * f = field_by_name (class_of_type (owner->item_type), get_simple_name (fa->field_name));
               if (f != nullptr && is_field (f) && is_array_type (f->item_type))
               {
                  const int label = static_field_label (owner);
                  a_data_q_extern_off (label_text [label], field_offset (f));
                  return;
               }
            }
   // QMetaObject::SuperData::link <QTextEdit::staticMetaObject> () (the code of moc, Qt 5.15):
   // a constexpr function of Qt whose value is the address of its template argument
   if (e->kind == callExpr && cmm_lib_main != "")
   {
      CmmCallExpr * call = e->toCallExpr ();
      CmmName * callee = call->left != nullptr ? call->left->toName () : nullptr;
      while (callee != nullptr && callee->toCompoundName () != nullptr) callee = callee->toCompoundName ()->right;
      CmmTemplateName * tn = callee != nullptr ? callee->toTemplateName () : nullptr;
      bool no_params = call->param_list == nullptr || call->param_list->first == nullptr;
      if (tn != nullptr && no_params && tn->item_decl != nullptr && tn->item_decl->item_name == "link" &&
          tn->template_args != nullptr && tn->template_args->first != nullptr && tn->template_args->first->next == nullptr)
      {
         CmmItem * av = tn->template_args->first->value;
         CmmExpr * ae = nullptr;
         if (av != nullptr && av->toSimpleDecl () != nullptr) ae = av->toSimpleDecl ()->type_spec;
         else if (av != nullptr) ae = av->toExpr ();
         CmmDecl * ad = ae != nullptr ? ae->item_decl : nullptr;
         if (ae != nullptr)
            if (CmmCompoundName * cn = ae->toCompoundName ())
            {
               if (cn->right != nullptr && cn->right->item_decl != nullptr) ad = cn->right->item_decl;
               if ((ad == nullptr || ! is_static_field (ad)) && cn->left != nullptr && cn->right != nullptr)
               {
                  // (the argument is read as a type: the member is looked up in the class here)
                  CmmClass * oc = complete_class (convClass (cn->left->item_decl));
                  if (oc == nullptr) oc = complete_class (class_of_type (cn->left->item_type));
                  if (oc != nullptr) ad = field_by_name (oc, get_simple_name (cn->right));
               }
            }
         if (ad != nullptr && is_static_field (ad))
         {
            a_data_q_label (static_field_label (convSimpleDecl (ad)));
            return;
         }
      }
   }
   // array + n: the address of an element of a global array
   // (static const RangeIter g_base_end = g_base_begin + sizeof (g_base_begin) / sizeof (QXmlCharRange);)
   if (e->kind == addExpr && cmm_lib_main != "")
      if (CmmBinaryExpr * b = e->toBinaryExpr ())
         if (b->left != nullptr && b->left->kind == simpleName)
            if (AsmVar * var = var_of (b->left->item_decl))
            {
               long long n;
               CmmType * at = strip_type (b->left->item_type);
               if (var->global && var->is_array && at != nullptr && at->toArrayDeclarator () != nullptr && const_value (b->right, n))
               {
                  a_data_q_label_off (var->label, n * type_size (at->toArrayDeclarator ()->type_from));
                  return;
               }
            }
   // f <T> as a value, bound to its instance (tpl_value): the name of the instance
   // (static const DestFetchProc destFetchProc [] = { destFetch <qrgb555>, ... } of qdrawhelper.cpp)
   if (e->kind == templateName && e->toTemplateName ()->left != nullptr && e->item_decl != nullptr &&
       e->item_decl->template_decl == nullptr && e->toTemplateName ()->left->item_decl == e->item_decl &&
       e->item_decl->toSimpleDecl () != nullptr)
      e = e->toTemplateName ()->left;
   if (e->kind == simpleName)
   {
      string name = get_simple_name (e);
      if (CmmSimpleDecl * fd = convSimpleDecl (e->item_decl))   // (renamed instance, gen)
         if (fd->is_function && ! is_defined_function (name) && is_defined_function (fd->item_name)) name = fd->item_name;
      if (is_defined_function (name)) { a_data_q_label (func_label (name)); return; }
      if (CmmSimpleDecl * f = convSimpleDecl (e->item_decl))
         if (f->is_function) { a_data_q_extern (name); return; }   // funkce z knihovny (puts)
      // (an array of a header whose data this unit makes when it is used - const char * frame0 []
      //  = { ... }; of apps/nyancat/animation.h, named in the value of frames []: made now)
      if (cmm_lib_main != "" && e->item_decl != nullptr && var_of (e->item_decl) == nullptr)
         if (CmmSimpleDecl * hd = convSimpleDecl (e->item_decl))
            if (! hd->is_function && ! is_func_decl (hd) && member_class (hd) == nullptr && is_array_type (hd->item_type) &&
                ! extern_vars.contains (hd) && lib_data_here (hd))
               global_variable (hd, true);
      if (AsmVar * var = var_of (e->item_decl))
         if (var->global && var->is_array) { a_data_q_label (var->label); return; }
      // in the definition of a static member of a class: a static method of that class
      // (qt_static_metacall in staticMetaObject of the code of moc)
      if (global_init_class != nullptr && global_init_class->members != nullptr)
         for (CmmItem * item = global_init_class->members->first; item != nullptr; item = item->next)
            if (CmmSimpleDecl * m = item->toSimpleDecl ())
               if (is_func_decl (m) && m->item_name == name && is_static_decl (m))
               {
                  a_data_q_label (method_label (global_init_class, m));
                  return;
               }
      // a global variable that is not an array (static HB_AttributeFunction thai_attributes = 0;
      // in a table of harfbuzz-shaper.cpp): in C++ a dynamic initialization that reads it before
      // anything changes it - the value of its own constant initializer (none: 0)
      if (cmm_lib_main != "")
         if (CmmSimpleDecl * vd = convSimpleDecl (e->item_decl))
            if (AsmVar * var = var_of (vd))
               if (var->global && ! var->is_array && ! vd->is_function && ! is_func_decl (vd) && size <= 8)
               {
                  CmmExpr * vi = simple_init (vd);
                  long long cv;
                  if (vi == nullptr) { for (long i = 0; i < size; i++) a_data_b (0); return; }
                  if (vi != e && (const_value (vi, cv) || vi->kind == simpleName || vi->kind == addrExpr || vi->kind == stringValue))
                  { global_init (vi, size, type); return; }
               }
   }
   fail ("Global initializer must be constant: " + kind_to_str (e->kind) + ", line " + IntToStr (e->src_line));
}

/* { .b = 2, .a = 1 } of C99 for an object of the class cls: the values of the list (with the
   names of their members in cmm_init_field, comp.cc on_init_list) are put in the order of the
   members, empty lists (zeros) at the places of the members without a value. A value without
   a name belongs to the member after the one before it. */
void AsmModule::order_fields (CmmClass * cls, CmmInitList * list)
{
   anon_items.clear ();
   anon_fields.clear ();
   bool named = false;
   Sequence <CmmInitItem *> items;
   for (CmmInitItem * it = list->first; it != nullptr; it = it->next)
   {
      items.add (it);
      if (cmm_init_field.contains (it) && cmm_init_field.get (it) != "") named = true;
   }
   if (! named) return;
   Sequence <string> fields;
   if (cls->members != nullptr)
      for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * f = item->toSimpleDecl ())
            if (is_field (f)) fields.add (f->item_name);
   Sequence <CmmInitItem *> slots;
   int cur = 0;
   for (int k = 0; k < items.size (); k ++)
   {
      CmmInitItem * it = items.get (k);
      it->remove ();
      if (cmm_init_field.contains (it) && cmm_init_field.get (it) != "")
      {
         string name = cmm_init_field.get (it);
         int found = -1;
         for (int q = 0; q < fields.size (); q ++) if (fields.get (q) == name) found = q;
         cmm_init_field.store (it, "");   // (in its place now)
         if (found < 0)
         {
            // a member of a union or struct without a name inside the class (struct MatchQualifier
            // { ...; union { char matchChar; ... }; } of apps/grep.c): its value is stored at
            // its place after the others (init_local)
            CmmSimpleDecl * af = nullptr;
            if (cls->members != nullptr)
               for (CmmItem * item = cls->members->first; item != nullptr && af == nullptr; item = item->next)
                  if (CmmClass * inner = item->toClass ())
                     if (inner->item_name == "" && inner->members != nullptr)
                        for (CmmItem * im = inner->members->first; im != nullptr; im = im->next)
                           if (CmmSimpleDecl * f = im->toSimpleDecl ())
                              if (is_field (f) && f->item_name == name) { af = f; break; }
            if (af == nullptr) fail ("Initializer: the class " + cls->item_name + " has no member " + name);
            anon_items.add (it);
            anon_fields.add (af);
            continue;
         }
         cur = found;
      }
      while (slots.size () <= cur) slots.add (nullptr);
      slots.change (cur, it);
      cur ++;
   }
   for (int k = 0; k < slots.size (); k ++)
   {
      CmmInitItem * value = slots.get (k);
      if (value == nullptr)
      {
         CmmInitList * zero = new CmmInitList;
         zero->kind = initList;
         value = zero;
      }
      list->add (value);
   }
}

/* data globalni promenne podle typu a inicializace (i vnorene - pole struktur
   { { A, "a" }, { B, "b" } }); vypise nejvyse size bajtu, vraci pocet vypsanych */
long AsmModule::global_data (CmmType * type, CmmInitItem * init, long size)
{
   long used = 0;
   if (CmmInitList * list = init->toInitList ())
   {
      // char t [] = { "text" };  (the strings of moc)
      if (is_array_type (type) && list->first != nullptr && list->first->next == nullptr)
         if (CmmInitSimple * one = list->first->toInitSimple ())
            if (one->inner_expr != nullptr && one->inner_expr->kind == stringValue)
               return global_data (type, list->first, size);
      // { Q_BASIC_ATOMIC_INITIALIZER (-1) }, that is { (-1) }, for an atomic integer of Qt (the
      // reference count in the static data of moc): the object is the number itself. (Its
      // member _q_value has no place in the layout - the methods of the class are made by the
      // generator, code_lib_atomics.)
      if (cmm_lib_main != "" && ! is_array_type (type) && list->first != nullptr && list->first->next == nullptr)
         if (CmmClass * ac = class_of_type (type))
            if (ac->item_name.substr (0, 20) == "QBasicAtomicInteger_")
            {
               long cs = class_size (ac);
               CmmInitItem * one = list->first;
               while (one != nullptr && one->toInitList () != nullptr) one = one->toInitList ()->first;
               long long v = 0;
               if ((cs == 1 || cs == 2 || cs == 4 || cs == 8) && one != nullptr && one->toInitSimple () != nullptr &&
                   const_value (one->toInitSimple ()->inner_expr, v))
               {
                  for (long i = 0; i < cs; i ++) a_data_b ((v >> (8 * i)) & 0xFF);
                  return cs;
               }
            }
      if (is_array_type (type))
      {
         CmmType * et = elem_type (type);
         long es = type_size (et);
         for (CmmInitItem * it = list->first; it != nullptr && used + es <= size; it = it->next)
         {
            long n = global_data (et, it, es);
            if (n < es) a_data_zero (es - n);
            used += es;
         }
      }
      else if (CmmClass * cls = class_of_type (type))
      {
         // polozky v poradi deklarace na svych posunech (jako init_local)
         order_fields (cls, list);
         if (anon_items.size () > 0) fail ("Global initializer: a value of a member of a union without a name is not supported");
         CmmInitItem * it = list->first;
         // bit fields of a class of a library header (uint alloc : 31; uint capacityReserved : 1;
         // of QArrayData - the static data of moc): gathered into their unit, written with the
         // next member that is not in it
         long bf_off = -1, bf_size = 0;
         long long bf_val = 0;
         if (cls->members != nullptr)
            for (CmmItem * item = cls->members->first; item != nullptr && it != nullptr; item = item->next)
               if (item->toClass () != nullptr && item->next != nullptr && item->next->toSimpleStat () != nullptr &&
                   item->next->toSimpleStat ()->inner_expr != nullptr && item->next->toSimpleStat ()->inner_expr->kind == simpleName &&
                   cmm_lib_main != "")
               {
                  // struct { ... } d; of a library class (QMetaObject): a member of that type
                  CmmClass * ic = complete_class (item->toClass ());
                  long off = (used + 7) / 8 * 8;
                  if (off > used) { a_data_zero (off - used); used = off; }
                  long fs = class_size (ic);
                  long n = global_data (ic, it, fs);
                  if (n < fs) a_data_zero (fs - n);
                  used += fs;
                  it = it->next;
               }
               else if (CmmSimpleDecl * f = item->toSimpleDecl ())
                  if (is_field (f))
                  {
                     long unit_off = 0, unit_size = 0, shift = 0, width = 0;
                     if (c_bit_field (f, unit_off, unit_size, shift, width))
                     {
                        if (bf_size > 0 && unit_off != bf_off)
                        {
                           // another unit: the bytes before it are written; the rest of the
                           // old unit lies in the new one (unsigned a : 12; unsigned char b : 3;
                           // - b is in the second byte of the unit of a)
                           long k = bf_size;
                           if (unit_off > bf_off && unit_off - bf_off < k) k = unit_off - bf_off;
                           for (long i = 0; i < k; i ++) a_data_b ((bf_val >> (8 * i)) & 0xFF);
                           used += k;
                           long rest = bf_size - k;
                           bf_val = rest > 0 ? (long long) ((unsigned long long) bf_val >> (8 * k)) : 0;
                           bf_size = 0;
                           if (unit_off > used) { a_data_zero (unit_off - used); used = unit_off; }
                           bf_off = unit_off;
                           bf_size = unit_size > rest ? unit_size : rest;
                        }
                        if (bf_size == 0)
                        {
                           if (unit_off > used) { a_data_zero (unit_off - used); used = unit_off; }
                           bf_off = unit_off;
                           bf_size = unit_size;
                           bf_val = 0;
                        }
                        else if (unit_size > bf_size) bf_size = unit_size;   // (a wider unit at the same place)
                        long long v = 0;
                        CmmInitItem * one = it;
                        while (one != nullptr && one->toInitList () != nullptr) one = one->toInitList ()->first;   // { 1 }
                        if (one == nullptr || one->toInitSimple () == nullptr || ! const_value (one->toInitSimple ()->inner_expr, v))
                           fail ("Global initializer of a bit field must be constant");
                        long long mask = width >= 64 ? -1LL : (1LL << width) - 1;
                        bf_val = bf_val | ((v & mask) << shift);
                        it = it->next;
                        continue;
                     }
                     long off = field_offset (f);
                     if (bf_size > 0)
                     {
                        // (the member may lie in the unit of the bit fields: struct { unsigned
                        //  a : 3; char c; } - c is the second byte of the unit of a)
                        long k = bf_size;
                        if (off >= used && off - used < k) k = off - used;
                        for (long i = 0; i < k; i ++) a_data_b ((bf_val >> (8 * i)) & 0xFF);
                        used += k;
                        bf_size = 0;
                     }
                     if (off > used) { a_data_zero (off - used); used = off; }
                     long fs = decl_size (f);
                     used += global_data (f->item_type, it, fs);
                     it = it->next;
                  }
         if (bf_size > 0)
         {
            long k = bf_size;
            if (size > used && size - used < k) k = size - used;   // (not over the end of the object)
            for (long i = 0; i < k; i ++) a_data_b ((bf_val >> (8 * i)) & 0xFF);
            used += k;
         }
      }
      else if (list->first != nullptr)
         used = global_data (type, list->first, size);   // int x = { 5 };
      return used;
   }
   CmmInitSimple * s = init->toInitSimple ();
   if (s == nullptr) return 0;
   CmmExpr * e = s->inner_expr;
   if (is_array_type (type) && e->kind == stringValue)
   {
      // char t [] = "abc";  (i polozka struktury)
      string text = string_text (e->toStringValue ());
      a_data_string (text);
      return string_literal_bytes (e->toStringValue ()).length () + 1;
   }
   long n = scalar_size (type);   // double 8, float 4
   global_init (e, n, type);
   return n;
}

/* ======================================================================

   Program

   ====================================================================== */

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

/* functions defined in the statements of the body of a function (collect) */
void AsmModule::collect_nested (CmmItem * stat, Sequence <CmmSimpleDecl *> & funcs)
{
   if (stat == nullptr) return;
   if (CmmCompoundStat * s = stat->toCompoundStat ())
   {
      if (s->body != nullptr)
         for (CmmItem * item = s->body->first; item != nullptr; item = item->next)
            collect_nested (item, funcs);
   }
   else if (CmmSimpleDecl * d = stat->toSimpleDecl ())
   {
      if ((d->is_function || is_func_decl (d)) && d->body != nullptr)
      {
         nested_funcs.store (d, true);
         funcs.add (d);
         collect_nested (d->body, funcs);
      }
   }
   else if (CmmIfStat * s = stat->toIfStat ()) { collect_nested (s->then_stat, funcs); collect_nested (s->else_stat, funcs); }
   else if (CmmWhileStat * s = stat->toWhileStat ()) collect_nested (s->body, funcs);
   else if (CmmDoStat * s = stat->toDoStat ()) collect_nested (s->body, funcs);
   else if (CmmForStat * s = stat->toForStat ()) collect_nested (s->body, funcs);
   else if (CmmSwitchStat * s = stat->toSwitchStat ()) collect_nested (s->body, funcs);
}

void AsmModule::collect (CmmItemSect * list, Sequence <CmmSimpleDecl *> & funcs, Sequence <CmmSimpleDecl *> & vars)
{
   for (CmmItem * item = list->first; item != nullptr; item = item->next)
   {
      if (from_system (item)) continue;
      if (CmmNamespace * ns = item->toNamespace ())
      {
         if (ns->members != nullptr) collect (ns->members, funcs, vars);
      }
      else if (CmmExtern * ext = item->toExtern ())
      {
         // extern "C" { ... }; extern int x; (promenna z jineho souboru - bez dat)
         if (ext->members != nullptr) collect (ext->members, funcs, vars);
         if (ext->inner_declaration != nullptr)
         {
            CmmSimpleDecl * d = ext->inner_declaration->toSimpleDecl ();
            if (d != nullptr && ! d->is_function && ! is_func_decl (d) && d->init == nullptr)
            {
               extern_vars.store (d, true);
               extern_decls.add (d);
               if (d->continue_block != nullptr)
                  for (CmmItem * c = d->continue_block->first; c != nullptr; c = c->next)
                     if (CmmSimpleDecl * d2 = c->toSimpleDecl ()) { extern_vars.store (d2, true); extern_decls.add (d2); }
            }
            else if (d != nullptr && (d->is_function || is_func_decl (d)))
            {
               if (d->body != nullptr) funcs.add (d);   // extern "C" int main () { ... }
            }
         }
      }
      else if (CmmSimpleDecl * d = item->toSimpleDecl ())
      {
         if (d->skip_code) continue;
         if (d->is_function || is_func_decl (d))
         {
            // metody definovane mimo tridu - u tridy (code_class)
            if (d->method_implementation || member_class (d) != nullptr || is_ctor_decl (d) || is_dtor_decl (d))
               continue;
            if (d->body != nullptr) funcs.add (d);
            // a source of C: a function defined in the body of a function (GNU: int comparator
            // (...) { ... } given to qsort, apps/file-browser.c) - a function of the unit, when it
            // uses nothing of the function around it
            if (d->body != nullptr && cmm_c_source ())
               collect_nested (d->body, funcs);
         }
         else if (d->method_implementation || member_class (d) != nullptr)
         {
            // int T::count = 0;
            CmmSimpleDecl * m = member_decl (member_class (d), d->item_name);
            if (m != nullptr) static_field_defined.store (m, true);
            if (m != nullptr) static_field_defns.store (m, d);
            if (m != nullptr && simple_init (d) != nullptr) static_field_inits [m] = simple_init (d);
            if (m != nullptr && d->init != nullptr && d->init->value != nullptr && d->init->value->toInitList () != nullptr)
               static_field_lists [m] = d->init->value;
            // Definitions must reach the object file even when this unit does not
            // reference the field (QListData::shared_null is used by other units).
            if (m != nullptr) static_field_label (m);
            // --lib-headers: QString QApplicationPrivate::styleSheet; - a static member that is an
            // object of a class with a constructor or a destructor: constructed with the global
            // objects of the unit (it was never constructed)
            bool list_init = d->init != nullptr && d->init->value != nullptr && d->init->value->toInitList () != nullptr;
            if (m != nullptr && cmm_lib_main != "" && ! is_ref_decl (d) && ! list_init && d->item_type != nullptr &&
                ! is_pointer_type (d->item_type) && ! is_array_type (d->item_type) && class_of_type (d->item_type) != nullptr &&
                (object_needs (d->item_type, true) || object_needs (d->item_type, false)) && ! static_object_field.contains (d))
            {
               static_object_field.store (d, m);
               global_objects.add (d);
            }
         }
         else if (d->kind != constructorDecl)
         {
            long long v;
            // const int N = 8 - jen hodnota; const char * p = ... je promenna (konstantni je cil ukazatele)
            if (d->type_spec != nullptr && is_const_spec (d->type_spec) && ! is_array_type (d->item_type) &&
                ! is_pointer_type (d->item_type) &&
                const_value (simple_init (d), v))
               continue; // const int N = 8; - jen hodnota
            vars.add (d);
            if (d->continue_block != nullptr)
               for (CmmItem * c = d->continue_block->first; c != nullptr; c = c->next)
                  if (CmmSimpleDecl * d2 = c->toSimpleDecl ())
                     vars.add (d2);
         }
      }
      else if (CmmClass * cls = item->toClass ())
      {
         if (cls->template_decl == nullptr && cls->members != nullptr)
            all_classes.add (cls);
      }
      else if (CmmTypedef * td = item->toTypedef ())
      {
         // typedef struct _POINTBLOCK { QPoint pts [200]; ... } POINTBLOCK; of qregion.cpp: the
         // class defined in the typedef (its constructor, destructor, methods)
         CmmClass * cls = td->type_spec != nullptr ? td->type_spec->toClass () : nullptr;
         if (cls != nullptr && cls->template_decl == nullptr && cls->members != nullptr && ! from_system (cls))
         {
            bool known = false;
            for (size_t i = 0; i < all_classes.size () && ! known; i++) known = all_classes [i] == cls;
            if (! known) all_classes.add (cls);
         }
      }
   }
}

/* methods of classes of library headers defined in the main file (QSize::scale in qsize.cpp:
   the source of the library itself is compiled): code with the symbol of C++; this and the
   members by the computed layout of the class */
/* call of a function of C++ by its symbol: the code compiled in this unit (method of a library
   class defined in the main file, static inline function or template instance of a header),
   otherwise an external symbol */
string lib_special_variant (string sym, string from, string to);   // instr-asm-cpp.inc

/* T::T (const T &) of a class of the source that does not declare it and has members of
   classes of C++ (struct Named { std::string name; int value; }): the members that need their
   copy constructors - classes of the library, and classes of the source of the same kind.
   false = not made here (a base class, an array of objects, a member without a symbol). */
bool AsmModule::src_copy_parts (CmmClass * cls, Sequence <long> & offsets, Sequence <string> & symbols, int depth)
{
   cls = complete_class (cls);
   if (cls == nullptr || cls->members == nullptr || depth > 20 || user_copy_ctor (cls) != nullptr) return false;
   // one base that is not virtual, at the offset 0, in a class without virtual methods
   // (struct QStyleSheetBackgroundData : public QSharedData): the copy constructor of the base first
   if (cls->base_list != nullptr && cls->base_list->first != nullptr)
   {
      CmmBaseItem * bi = cls->base_list->first;
      if (bi->next != nullptr || bi->a_virtual || has_vptr (cls)) return false;
      CmmClass * bc = base_class (cls);
      if (bc == nullptr || has_vptr (bc)) return false;
      string sym = "";
      if (is_cpp_class (bc))
      {
         if (cpp_nontrivial (bc)) sym = cpp_copy_symbol (bc, false);
         else bc = nullptr;
      }
      else if (class_is_managed (bc))
      {
         Sequence <long> o2;
         Sequence <string> s2;
         if (! src_copy_parts (bc, o2, s2, depth + 1)) return false;
         sym = src_copy_symbol (bc);
      }
      else bc = nullptr;
      if (bc != nullptr)
      {
         if (sym == "") return false;
         offsets.add (0);
         symbols.add (sym);
      }
   }
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * field = item->toSimpleDecl ())
         if (is_field (field))
         {
            if (is_ref_decl (field)) continue;
            long long acount = 0;
            if (CmmClass * ac = cpp_array_class (field->item_type, acount))
            {
               // an array of objects with copy constructors (QBrush colors [4] of
               // QStyleSheetBorderData): each element
               if (! cpp_nontrivial (ac)) continue;
               LibLayout * al = cpp_lib_layout (complete_class (ac));
               string asym = cpp_copy_symbol (ac, false);
               if (asym == "" || al == nullptr || al->state != LL_OK || acount <= 0) return false;
               for (long long e = 0; e < acount; e ++)
               {
                  offsets.add (field_offset (field) + e * al->size);
                  symbols.add (asym);
               }
               continue;
            }
            if (is_array_type (field->item_type) && class_of_type (field->item_type) != nullptr) return false;
            if (is_pointer_type (field->item_type)) continue;
            CmmClass * fc = complete_class (class_of_type (field->item_type));
            if (fc == nullptr) continue;
            string sym = "";
            if (is_cpp_class (fc))
            {
               if (! cpp_nontrivial (fc)) continue;
               sym = cpp_copy_symbol (fc, false);
            }
            else if (class_is_managed (fc))
            {
               Sequence <long> o2;
               Sequence <string> s2;
               if (! src_copy_parts (fc, o2, s2, depth + 1)) return false;
               sym = src_copy_symbol (fc);
            }
            else continue;
            if (sym == "") return false;
            offsets.add (field_offset (field));
            symbols.add (sym);
         }
   return true;
}

/* the symbol of the copy constructor of a class of the source (the parameter const T & is
   a substitution: S_ for a class T, S0_ for Outer::T, ...) */
string AsmModule::src_copy_symbol (CmmClass * cls)
{
   cls = complete_class (cls);
   int outer = 0;
   for (CmmScope * sc = cls->item_context; sc != nullptr; sc = sc->item_context)
      if (sc->toClass () != nullptr || (sc->toNamespace () != nullptr && sc->toNamespace ()->item_name != "")) outer ++;
      else break;
   string subst = outer == 0 ? string ("S_") : "S" + IntToStr (outer - 1) + "_";
   return cpp_special_symbol (cls, "C1ERK" + subst);
}

/* its label, 0 = the constructor is not made by this unit */
int AsmModule::src_copy_label (CmmClass * cls, string csym)
{
   if (src_copy_labels.contains (csym)) return src_copy_labels.get (csym);
   Sequence <long> offsets;
   Sequence <string> symbols;
   int label = 0;
   if (csym != "" && ! func_labels.contains (csym) && ! lib_symbol_labels.contains (csym) && src_copy_parts (cls, offsets, symbols, 0))
   {
      label = named_label (csym, true);
      src_copy_pending.add (cls);
   }
   src_copy_labels.store (csym, label);
   return label;
}

void AsmModule::code_src_copies ()
{
   while (src_copy_done < src_copy_pending.size ())   // (the list can grow)
   {
      CmmClass * cls = complete_class (src_copy_pending.get (src_copy_done ++));
      string csym = src_copy_symbol (cls);
      Sequence <long> offsets;
      Sequence <string> symbols;
      if (! src_copy_parts (cls, offsets, symbols, 0)) fail ("Implicit copy constructor of " + cls->item_name + " cannot be made (asm)");
      cpp_current_class = nullptr;
      cpp_abi_params = false;
      cur_result = nullptr;
      cur_ref = false;
      flags_result = false;
      func_local = false;
      func_weak = true;
      frame_size = 16;
      int l1 = src_copy_labels.get (csym);
      func_prologue (l1, label_text [l1]);
      a_mov_rr (r13, rdi);
      a_mov_rr (r14, rsi);
      copy_object (rdi, rsi, class_size (cls), r11);
      for (int k = 0; k < offsets.size (); k ++)
      {
         Memory md = mem_reg (r13); md.offset = offsets.get (k);
         Memory ms = mem_reg (r14); ms.offset = offsets.get (k);
         a_lea (rdi, md);
         a_lea (rsi, ms);
         a_op_ri (OP_SUB, rsp, 8);   // (five registers are saved: the stack is aligned for the call)
         int ml = 0;
         // (the base of a class of the source, src_copy_parts: its constructor is made here too)
         CmmClass * bc = offsets.get (k) == 0 ? base_class (cls) : nullptr;
         if (bc != nullptr && (is_cpp_class (bc) || src_copy_symbol (bc) != symbols.get (k))) bc = nullptr;
         if (src_copy_labels.contains (symbols.get (k))) ml = src_copy_labels.get (symbols.get (k));
         else if (bc != nullptr) ml = src_copy_label (bc, symbols.get (k));
         else
         {
            // (a member of a class of the source: its constructor is made here too)
            for (CmmItem * item = cls->members->first; item != nullptr && ml == 0; item = item->next)
               if (CmmSimpleDecl * field = item->toSimpleDecl ())
                  if (is_field (field) && field_offset (field) == offsets.get (k))
                     if (CmmClass * fc = complete_class (class_of_type (field->item_type)))
                        if (! is_cpp_class (fc)) ml = src_copy_label (fc, symbols.get (k));
         }
         if (ml != 0) a_call_label (ml);
         else cpp_call_symbol (symbols.get (k));
         a_op_ri (OP_ADD, rsp, 8);
      }
      a_mov_rr (rax, r13);
      func_epilogue ();
      func_weak = false;
   }
}

/* a = b with objects of a class of the source that has members of classes of C++ with their
   own operators = (struct Entry { QString name; QBrush colors [4]; int n; }): the operator of
   every such member (also in a base, in a member of a class of the source and in the elements
   of an array of any dimensions), the bytes between them. The parts: offset in the object, size
   and symbol of the operator. false = not made here. (The copy of the bytes alone left the
   counts of uses of the shared data as they were: a use after free.) */
bool AsmModule::src_assign_parts (CmmClass * cls, long base, Sequence <long> & offsets, Sequence <long> & sizes, Sequence <string> & symbols, int depth)
{
   cls = complete_class (cls);
   if (cls == nullptr || cls->members == nullptr || depth > 20 || is_cpp_class (cls)) return false;
   // a base or a member of a class of the source with its own operator = (const T &): that
   // operator (the symbol "@N": the method src_assign_methods [N]). It was copied as bytes.
   if (depth > 0)
      if (CmmSimpleDecl * ua = user_copy_assign (cls))
      {
         LibLayout * ul = cpp_lib_layout (cls);
         offsets.add (base);
         sizes.add (ul != nullptr && ul->state == LL_OK ? ul->dsize : class_size (cls));
         symbols.add ("@" + IntToStr (src_assign_methods.size ()));
         src_assign_methods.add (ua);
         return true;
      }
   if (cls->base_list != nullptr && cls->base_list->first != nullptr)
   {
      CmmBaseItem * bi = cls->base_list->first;
      if (bi->next != nullptr || bi->a_virtual || has_vptr (cls)) return false;
      CmmClass * bc = complete_class (base_class (cls));
      if (bc == nullptr || has_vptr (bc)) return false;
      if (is_cpp_class (bc))
      {
         if (cpp_nontrivial (bc) && ! cpp_trivial_assign (bc, 0))
         {
            string sym = cpp_copy_symbol (bc, true);
            if (sym == "") return false;
            offsets.add (base);
            sizes.add (cpp_class_exact (bc));
            symbols.add (sym);
         }
      }
      else if (! src_assign_parts (bc, base, offsets, sizes, symbols, depth + 1)) return false;
   }
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * field = item->toSimpleDecl ())
         if (is_field (field))
         {
            if (is_ref_decl (field)) continue;
            long long acount = 0;
            if (CmmClass * ac = cpp_array_class (field->item_type, acount))
            {
               if (cpp_bytes_assign (ac)) continue;
               LibLayout * al = cpp_lib_layout (complete_class (ac));
               string asym = cpp_copy_symbol (ac, true);
               if (asym == "" || al == nullptr || al->state != LL_OK || acount <= 0) return false;
               for (long long e = 0; e < acount; e ++)
               {
                  offsets.add (base + field_offset (field) + e * al->size);
                  sizes.add (cpp_class_exact (ac));
                  symbols.add (asym);
               }
               continue;
            }
            if (is_array_type (field->item_type))
            {
               // an array of objects of a class of the source: each element as a member
               CmmExpr * alim = nullptr;
               long long an = 0;
               CmmClass * ec = complete_class (class_of_array (field->item_type, alim));
               if (ec == nullptr || is_cpp_class (ec)) continue;   // (an array of numbers or pointers; of a class of C++: above)
               if (alim == nullptr || ! const_value (alim, an)) return false;
               for (long long e = 0; e < an; e ++)
                  if (! src_assign_parts (ec, base + field_offset (field) + e * class_size (ec), offsets, sizes, symbols, depth + 1)) return false;
               continue;
            }
            if (is_pointer_type (field->item_type)) continue;
            CmmClass * fc = complete_class (class_of_type (field->item_type));
            if (fc == nullptr) continue;
            if (is_cpp_class (fc))
            {
               if (cpp_bytes_assign (fc)) continue;
               string sym = cpp_copy_symbol (fc, true);
               if (sym == "") return false;
               offsets.add (base + field_offset (field));
               sizes.add (cpp_class_exact (fc));
               symbols.add (sym);
            }
            else if (! src_assign_parts (fc, base + field_offset (field), offsets, sizes, symbols, depth + 1)) return false;
         }
   return true;
}

/* the label of the function that assigns an object of the class, 0 = the bytes are copied */
int AsmModule::src_assign_label (CmmClass * cls)
{
   cls = complete_class (cls);
   if (cls == nullptr) return 0;
   if (src_assign_labels.contains (cls)) return src_assign_labels.get (cls);
   Sequence <long> offsets, sizes;
   Sequence <string> symbols;
   int label = 0;
   string csym = src_copy_symbol (cls);
   if (csym != "" && src_assign_parts (cls, 0, offsets, sizes, symbols, 0) && offsets.size () > 0)
   {
      label = named_label ("cm_assign_" + csym, true);
      src_assign_pending.add (cls);
   }
   src_assign_labels.store (cls, label);
   return label;
}

void AsmModule::code_src_assigns ()
{
   while (src_assign_done < src_assign_pending.size ())
   {
      CmmClass * cls = complete_class (src_assign_pending.get (src_assign_done ++));
      Sequence <long> offsets, sizes;
      Sequence <string> symbols;
      if (! src_assign_parts (cls, 0, offsets, sizes, symbols, 0)) fail ("Assignment of " + cls->item_name + " cannot be made (asm)");
      for (int i = 1; i < offsets.size (); i ++)
         for (int k = i; k > 0 && offsets.get (k - 1) > offsets.get (k); k --)
         {
            long o = offsets.get (k); offsets [k] = offsets.get (k - 1); offsets [k - 1] = o;
            long z = sizes.get (k); sizes [k] = sizes.get (k - 1); sizes [k - 1] = z;
            string y = symbols.get (k); symbols [k] = symbols.get (k - 1); symbols [k - 1] = y;
         }
      cpp_current_class = nullptr;
      cpp_abi_params = false;
      cur_result = nullptr;
      cur_ref = false;
      flags_result = false;
      func_local = false;
      func_weak = true;
      frame_size = 16;
      int l1 = src_assign_labels.get (cls);
      func_prologue (l1, label_text [l1]);
      a_mov_rr (r13, rdi);
      a_mov_rr (r14, rsi);
      long pos = 0;
      // (the data of the object, not the padding at its end: a derived class may have members
      // there - struct Base { std::string s; int a; }; struct Derived : Base { int b; }; has b
      // at 36 of the 40 bytes of Base, and r = v through a Base & set it to 0)
      LibLayout * tl = cpp_lib_layout (cls);
      long total = tl != nullptr && tl->state == LL_OK ? tl->dsize : class_size (cls);
      for (int k = 0; k <= offsets.size (); k ++)
      {
         long stop = k < offsets.size () ? offsets.get (k) : total;
         while (pos < stop)   // the bytes before the part
         {
            // (the pointer to the table of virtual methods of the target stays)
            if (has_vptr (cls) && pos == vptr_offset (cls)) { pos += 8; continue; }
            long room = stop - pos;
            int n = room >= 8 ? 8 : room >= 4 ? 4 : room >= 2 ? 2 : 1;
            Memory ms = mem_reg (r14); ms.offset = pos; ms.size = n;
            Memory md = mem_reg (r13); md.offset = pos; md.size = n;
            a_load (r11, ms);
            a_store (md, r11);
            pos += n;
         }
         if (k == offsets.size ()) break;
         Memory md = mem_reg (r13); md.offset = offsets.get (k);
         Memory ms = mem_reg (r14); ms.offset = offsets.get (k);
         a_lea (rdi, md);
         a_lea (rsi, ms);
         a_op_ri (OP_SUB, rsp, 8);   // (five registers are saved: the stack is aligned for the call)
         if (symbols.get (k).substr (0, 1) == "@")
         {
            // (an operator = of a class of the source)
            long mi = 0;
            bool mok = false;
            StrToLong (symbols.get (k).substr (1), mi, mok);
            CmmSimpleDecl * ua = src_assign_methods.get ((int) mi);
            a_call_label (method_label (complete_class (member_class (ua)), ua));
         }
         else cpp_call_symbol (symbols.get (k));
         a_op_ri (OP_ADD, rsp, 8);
         if (offsets.get (k) + sizes.get (k) > pos) pos = offsets.get (k) + sizes.get (k);
      }
      a_mov_rr (rax, r13);
      func_epilogue ();
      func_weak = false;
   }
}

/* parts of an object of a library class that need their copy constructors (bases and members
   of classes that are not trivial); false = the implicit copy constructor cannot be made here */
bool AsmModule::implicit_copy_parts (CmmClass * cls, Sequence <long> & offsets, Sequence <string> & symbols)
{
   cls = complete_class (cls);
   LibLayout * l = cls != nullptr ? cpp_lib_layout (cls) : nullptr;
   if (l == nullptr || l->state != LL_OK || cls->members == nullptr) return false;
   // a polymorphic class (QBitmap: a QPixmap): its own pointers to the virtual tables are stored
   // after the bases (code_implicit_copies) - the source may be an object of a derived class
   if (l->polymorphic && (l->vbases.size () > 0 || cpp_lib_vtable_symbol (cls) == "" || cpp_lib_vtable_bytes (cls) < 0)) return false;
   for (int i = 0; i < l->bases.size (); i ++)
   {
      CmmClass * base = complete_class (l->bases.get (i));
      if (base == nullptr) return false;
      if (! cpp_nontrivial (base)) continue;
      string sym = cpp_copy_symbol (base, false);
      string sym2 = lib_special_variant (sym, "C1", "C2");
      if (sym2 == "") return false;
      offsets.add (l->base_offsets.get (i));
      symbols.add (sym2);
   }
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * field = item->toSimpleDecl ())
         if (is_field (field) && ! is_ref_decl (field))
         {
            long long acount = 0;
            if (CmmClass * ac = cpp_array_class (field->item_type, acount))
            {
               // an array of objects with copy constructors (QDockAreaLayoutInfo docks [4]): each element
               if (! cpp_nontrivial (ac)) continue;
               LibLayout * al = cpp_lib_layout (complete_class (ac));
               string asym = cpp_copy_symbol (ac, false);
               if (asym == "" || al == nullptr || al->state != LL_OK || acount <= 0) return false;
               for (long long e = 0; e < acount; e ++)
               {
                  offsets.add (field_offset (field) + e * al->size);
                  symbols.add (asym);
               }
               continue;
            }
            if (is_pointer_type (field->item_type)) continue;
            CmmClass * fc = class_of_type (field->item_type);
            if (fc == nullptr || ! is_cpp_class (fc) || ! cpp_nontrivial (fc)) continue;
            string sym = cpp_copy_symbol (fc, false);
            if (sym == "") return false;
            offsets.add (field_offset (field));
            symbols.add (sym);
         }
   return true;
}

/* T::T (const T &) that the class does not declare, called by this unit: a weak function - the
   bytes of the object, then the copy constructors of its bases and members. (A C++ compiler
   emits it where it is used; the calls of cmm had no definition: return list; with a
   QPair <QString, int>.) */
void AsmModule::code_implicit_copies ()
{
   while (implicit_copy_done < implicit_copy_pending.size ())   // (the list can grow)
   {
      CmmClass * cls = complete_class (implicit_copy_pending.get (implicit_copy_done ++));
      string sym = cpp_lib_copy_symbol (cls, false);
      string sym2 = lib_special_variant (sym, "C1", "C2");
      Sequence <long> offsets;
      Sequence <string> symbols;
      if (! implicit_copy_parts (cls, offsets, symbols)) fail ("Implicit copy constructor of " + cls->item_name + " cannot be made (asm)");
      cpp_current_class = nullptr;
      cpp_abi_params = false;
      cur_result = nullptr;
      cur_ref = false;
      flags_result = false;
      func_local = false;
      func_weak = true;
      frame_size = 16;
      int l1 = lib_symbol_labels.get (sym);
      int l2 = lib_symbol_labels.get (sym2);
      a_func_begin (l1, label_text [l1]);
      a_jmp (l2);
      func_prologue (l2, label_text [l2]);
      a_mov_rr (r13, rdi);
      a_mov_rr (r14, rsi);
      copy_object (rdi, rsi, cpp_class_exact (cls), r11);
      for (int k = 0; k < offsets.size (); k ++)
      {
         Memory md = mem_reg (r13); md.offset = offsets.get (k);
         Memory ms = mem_reg (r14); ms.offset = offsets.get (k);
         a_lea (rdi, md);
         a_lea (rsi, ms);
         a_op_ri (OP_SUB, rsp, 8);   // (five registers are saved: the stack is aligned for the call)
         cpp_call_symbol (symbols.get (k));
         a_op_ri (OP_ADD, rsp, 8);
      }
      lib_store_vptrs_at (cls, r13);   // (nothing for a class that is not polymorphic)
      func_epilogue ();
      func_weak = false;
   }
}

/* parts of an object of a library class assigned by their own operator = (bases and members of
   classes that are not copied as bytes), in the order of their offsets; false = the implicit
   copy assignment operator cannot be made here */
bool AsmModule::implicit_assign_parts (CmmClass * cls, Sequence <long> & offsets, Sequence <long> & sizes, Sequence <string> & symbols)
{
   cls = complete_class (cls);
   LibLayout * l = cls != nullptr ? cpp_lib_layout (cls) : nullptr;
   if (l == nullptr || l->state != LL_OK || l->is_union || cls->members == nullptr) return false;
   // a polymorphic class (QMouseEvent: a QEvent): the pointers to the virtual tables of the target
   // stay (code_implicit_assigns leaves out their bytes); not with virtual bases
   if (l->polymorphic && (l->vbases.size () > 0 || cpp_lib_vtable_size (cls) < 0)) return false;
   for (int i = 0; i < l->bases.size (); i ++)
   {
      CmmClass * base = complete_class (l->bases.get (i));
      LibLayout * bl = base != nullptr ? cpp_lib_layout (base) : nullptr;
      if (bl == nullptr || bl->state != LL_OK) return false;
      if (cpp_bytes_assign (base)) continue;
      string sym = cpp_copy_symbol (base, true);
      if (sym == "") return false;
      offsets.add (l->base_offsets.get (i));
      sizes.add (bl->dsize);
      symbols.add (sym);
   }
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * field = item->toSimpleDecl ())
         if (is_field (field))
         {
            if (is_ref_decl (field)) return false;   // (no implicit operator =)
            if (field->type_spec != nullptr && field->type_spec->toConstSpecifier () != nullptr && ! is_pointer_type (field->item_type)) return false;
            long long acount = 0;
            if (CmmClass * ac = cpp_array_class (field->item_type, acount))
            {
               // an array of objects with operators = (QToolBarAreaLayoutInfo docks [4]): each element
               if (cpp_bytes_assign (ac)) continue;
               LibLayout * al = cpp_lib_layout (complete_class (ac));
               string asym = cpp_copy_symbol (ac, true);
               long aoff = field_offset (field);
               if (asym == "" || aoff < 0 || al == nullptr || al->state != LL_OK || acount <= 0) return false;
               for (long long e = 0; e < acount; e ++)
               {
                  offsets.add (aoff + e * al->size);
                  sizes.add (cpp_class_exact (ac));
                  symbols.add (asym);
               }
               continue;
            }
            if (is_pointer_type (field->item_type)) continue;
            CmmClass * fc = class_of_type (field->item_type);
            if (fc == nullptr || ! is_cpp_class (fc) || cpp_bytes_assign (fc)) continue;
            string sym = cpp_copy_symbol (fc, true);
            long off = field_offset (field);
            if (sym == "" || off < 0) return false;
            offsets.add (off);
            sizes.add (cpp_class_exact (fc));
            symbols.add (sym);
         }
   // (members follow the bases in the object; sorted to be sure)
   for (int i = 1; i < offsets.size (); i ++)
      for (int k = i; k > 0 && offsets.get (k - 1) > offsets.get (k); k --)
      {
         long o = offsets.get (k); offsets [k] = offsets.get (k - 1); offsets [k - 1] = o;
         long z = sizes.get (k); sizes [k] = sizes.get (k - 1); sizes [k - 1] = z;
         string y = symbols.get (k); symbols [k] = symbols.get (k - 1); symbols [k - 1] = y;
      }
   return true;
}

/* T & T::operator = (const T &) that the class does not declare, called by this unit: a weak
   function - the operators of its bases and members, the bytes between them. (A C++ compiler
   emits it where it is used: selections [i] = s; with a QTextEdit::ExtraSelection in
   QList <T>::node_copy had no definition.) */
void AsmModule::code_implicit_assigns ()
{
   while (implicit_assign_done < implicit_assign_pending.size ())   // (the list can grow)
   {
      CmmClass * cls = complete_class (implicit_assign_pending.get (implicit_assign_done ++));
      string sym = cpp_lib_copy_symbol (cls, true);
      Sequence <long> offsets, sizes;
      Sequence <string> symbols;
      if (! implicit_assign_parts (cls, offsets, sizes, symbols)) fail ("Implicit assignment operator of " + cls->item_name + " cannot be made (asm)");
      cpp_current_class = nullptr;
      cpp_abi_params = false;
      cur_result = nullptr;
      cur_ref = false;
      flags_result = false;
      func_local = false;
      func_weak = true;
      frame_size = 16;
      int l1 = lib_symbol_labels.get (sym);
      func_prologue (l1, label_text [l1]);
      a_mov_rr (r13, rdi);
      a_mov_rr (r14, rsi);
      long pos = 0;
      // up to the end of the data of the class, not of the object: a class derived from it may
      // have its members in the padding at the end (struct Base { std::string s; int a; };
      // struct Derived : Base { int b; }; - Base & r = derived; r = x; wrote over b)
      long total = cpp_lib_layout (cls)->dsize;
      // (the places of the pointers to the virtual tables: the target keeps its own ones)
      Sequence <long> vptrs;
      if (cpp_lib_layout (cls)->polymorphic)
      {
         vptrs.add (0);
         Sequence <CmmClass *> sc;
         Sequence <int> so, sp;
         cpp_lib_secondary_vptrs (cls, sc, so, sp);
         for (int q = 0; q < so.size (); q ++) vptrs.add (so [q]);
      }
      for (int k = 0; k <= offsets.size (); k ++)
      {
         long stop = k < offsets.size () ? offsets.get (k) : total;
         while (pos < stop)   // the bytes before the part
         {
            bool vptr = false;
            long next_vptr = stop;
            for (int q = 0; q < vptrs.size (); q ++)
            {
               if (vptrs.get (q) == pos) vptr = true;
               else if (vptrs.get (q) > pos && vptrs.get (q) < next_vptr) next_vptr = vptrs.get (q);
            }
            if (vptr) { pos += 8; continue; }
            long room = next_vptr - pos;
            int n = room >= 8 ? 8 : room >= 4 ? 4 : room >= 2 ? 2 : 1;
            Memory ms = mem_reg (r14); ms.offset = pos; ms.size = n;
            Memory md = mem_reg (r13); md.offset = pos; md.size = n;
            a_load (r11, ms);
            a_store (md, r11);
            pos += n;
         }
         if (k == offsets.size ()) break;
         Memory md = mem_reg (r13); md.offset = offsets.get (k);
         Memory ms = mem_reg (r14); ms.offset = offsets.get (k);
         a_lea (rdi, md);
         a_lea (rsi, ms);
         a_op_ri (OP_SUB, rsp, 8);   // (five registers are saved: the stack is aligned for the call)
         cpp_call_symbol (symbols.get (k));
         a_op_ri (OP_ADD, rsp, 8);
         if (offsets.get (k) + sizes.get (k) > pos) pos = offsets.get (k) + sizes.get (k);
      }
      a_mov_rr (rax, r13);
      func_epilogue ();
      func_weak = false;
   }
}

/* labels of the header functions found needed while the code is generated (a friend operator
   defined in its class): their code is made after the functions of the program */
void AsmModule::late_labels ()
{
   while (late_done < cpp_late_functions.size ())
   {
      CmmSimpleDecl * f = cpp_late_functions.get (late_done ++);
      if (late_own.contains (f)) continue;   // an instance called by its own name (emit_call)
      string sym = cpp_lib_symbol (f);
      if (sym == "") fail ("No symbol for a function of a header defined in a class");
      if (! cm_source_names.contains (f)) cm_source_names.store (f, f->item_name);   // (the name as written, for calls resolved later)
      f->item_name = sym;
      cm_decl_renames ++;
      if (func_labels.contains (sym)) continue;   // compiled with the functions of the program
      label_names [sym] = 1;
      int l = new_label ();
      func_labels.store (sym, l);
      a_symbol (l, sym, true);
      late_own.store (f, true);
   }
}

/* a function that is not compiled without an error (a function of a header left to the library,
   a method of a library class defined in the source without its symbol): the link may miss it */
void AsmModule::not_compiled (string what)
{
   lib_not_compiled.add (what);
   if (cmm_sw.verbose) info ("not compiled: " + what);
}

/* one line at the end of the unit (-v: each function at once) */
void AsmModule::report_not_compiled ()
{
   int n = lib_not_compiled.size ();
   if (n == 0 || cmm_sw.verbose) return;
   err_putln ("not compiled: " + IntToStr (n) + " functions (left to the library; -v: each), first: " +
              lib_not_compiled.get (0));
}

void AsmModule::code_late_functions ()
{
   for (int i = 0; i < cpp_late_functions.size (); i ++)   // (the list can grow)
   {
      late_labels ();
      CmmSimpleDecl * f = cpp_late_functions.get (i);
      if (late_coded_set.contains (f) && late_coded_set.get (f)) continue;
      late_coded_set.store (f, true);
      late_coded ++;
      late_coded_now.add (f);
      late_current = f;
      if (late_own.contains (f) && ! lib_failed_symbols.contains (f->item_name))
      {
         // a function of a header asked for by a function whose code was taken back (code_lib_lazy:
         // the friend operator != of an iterator of std::map, asked for by QMap (const std::map &)
         // of Qt 4) is made here, outside of that attempt: when its code cannot be made, it is a
         // call of the library as well - not an error of the program
         if (cmm_lib_main != "" && ! lib_lazy_coding && cmm_lib_file (f->src_file))
         {
            void * mark = a_code_mark ();
            jmp_buf s_jump;
            memcpy (s_jump, error_jump, sizeof (jmp_buf));
            bool s_ready = error_jump_ready;
            disable_error_messages ();
            error_jump_ready = true;
            lib_lazy_coding = true;
            bool ok = false;
            if (setjmp (error_jump) == 0)
            {
               code_function (f);
               ok = true;
            }
            memcpy (error_jump, s_jump, sizeof (jmp_buf));
            error_jump_ready = s_ready;
            enable_error_messages ();
            func_weak = false;
            lib_lazy_coding = false;
            if (! ok)
            {
               Sequence <int> labels;
               lib_failed_symbols.store (f->item_name, true);
               if (func_labels.contains (f->item_name)) labels.add (func_labels.get (f->item_name));
               if (! a_code_rollback (mark, labels)) fail ("Function of a header cannot be compiled: " + last_error_msg);
               inplace_params.clear ();
               this_var = nullptr;
               ret_var = nullptr;
               depth = 0;
               lib_lazy_failed ++;
               not_compiled ("function of a header " + f->item_name + " (a call of the library): " + last_error_msg);
            }
         }
         else code_function (f);
      }
      late_current = nullptr;
   }
   late_scanned = cpp_late_functions.size ();   // (every item is coded or was coded before)
   late_retry = false;
}

void AsmModule::cpp_call_symbol (string symbol)
{
   late_labels ();
   one_class_labels ();
   // an implicit copy constructor: its label, the code is made at the end (code_implicit_copies)
   // (the variant C2 of a base, Shape::Shape (const Shape &) called by the copy constructor of
   // Circle: the class is known by the symbol C1)
   string copy1 = symbol;
   if (cmm_lib_main != "" && ! cpp_lib_implicit_copy.contains (copy1))
   {
      string c1 = lib_special_variant (symbol, "C2", "C1");
      if (c1 != "" && cpp_lib_implicit_copy.contains (c1)) copy1 = c1;
   }
   if (cmm_lib_main != "" && ! lib_symbol_labels.contains (symbol) && cpp_lib_implicit_copy.contains (copy1))
   {
      CmmClass * cls = cpp_lib_implicit_copy.get (copy1);
      string sym2 = lib_special_variant (copy1, "C1", "C2");
      Sequence <long> offsets;
      Sequence <string> symbols;
      if (sym2 != "" && ! lib_symbol_labels.contains (copy1) && ! implicit_copy_refused.contains (copy1) &&
          implicit_copy_parts (cls, offsets, symbols))
      {
         lib_symbol_labels.store (copy1, named_label (copy1, true));
         lib_symbol_labels.store (sym2, named_label (sym2, true));
         implicit_copy_pending.add (cls);
      }
      else implicit_copy_refused.store (copy1, true);
   }
   // an implicit copy assignment operator: the same (code_implicit_assigns)
   if (cmm_lib_main != "" && ! lib_symbol_labels.contains (symbol) && cpp_lib_implicit_assign.contains (symbol) &&
       ! implicit_assign_refused.contains (symbol))
   {
      CmmClass * cls = cpp_lib_implicit_assign.get (symbol);
      Sequence <long> offsets, sizes;
      Sequence <string> symbols;
      if (cpp_header_kind (cls) && implicit_assign_parts (cls, offsets, sizes, symbols))
      {
         lib_symbol_labels.store (symbol, named_label (symbol, true));
         implicit_assign_pending.add (cls);
      }
      else implicit_assign_refused.store (symbol, true);
   }
   if (cmm_lib_main != "" && ! lib_symbol_labels.contains (symbol) && cpp_lib_implicit_ctor.contains (symbol))
      lib_implicit_ctor (cpp_lib_implicit_ctor.get (symbol));
   lib_lazy_use (symbol);
   // an instance of a function template of a header that was not compiled (made for a body read
   // on demand: qMax <int> (a, b) in a method of QHash <K, V>): its code is made now
   if (cmm_lib_main != "" && ! lib_symbol_labels.contains (symbol) && ! func_labels.contains (symbol))
      if (CmmSimpleDecl * of = cmm_lib_optional_function (symbol))
         if (! cmm_lib_instance (of))
         {
            cmm_lib_force (of);
            cpp_late_functions.add (of);
            late_labels ();
         }
   if (cmm_lib_inline_all && ! lib_symbol_labels.contains (symbol) && ! func_labels.contains (symbol))
   {
      int aop = 0, abytes = 0;
      if (lib_atomic_op (symbol, aop, abytes))
      {
         lib_symbol_labels.store (symbol, named_label (symbol, true));
         lib_atomic_pending.add (symbol);
      }
   }
   if (lib_failed_symbols.contains (symbol)) fail ("Call of a function of a header that cannot be compiled: " + symbol);
   // a function of a header compiled on demand that calls a class of the C++ standard library
   // (std::map <K, V>::operator [] of Dictionary <K, V>): cmm knows only its replacement
   // declaration, the symbol is in no library - the whole function stays a call of the library
   if (lib_lazy_coding && ! lib_symbol_labels.contains (symbol) && ! func_labels.contains (symbol) &&
       cmm_imacros == "" &&   // (not with the real libstdc++: its symbols are real)
       (symbol.substr (0, 5) == "_ZNSt" || symbol.substr (0, 6) == "_ZNKSt" || symbol.substr (0, 4) == "_ZSt"))
      fail ("Call of the C++ standard library in a function of a header: " + symbol);
   // ... or a method of an instance of a template with a class defined in this source as an
   // object (QList <UsageInfo>): no other object can have the method, when cmm does not make it
   if (lib_lazy_coding && ! lib_symbol_labels.contains (symbol) && ! func_labels.contains (symbol) && lib_local_class_symbol (symbol))
      fail ("Call of a method of a template instance with a class of the source in a function of a header: " + symbol);
   // a constructor or the destructor of the class of a lambda expression, called by its symbol
   // (the object given by value to an instance of a template of a header, QMenu::addAction
   // (text, functor)): the label of this source
   if (! lib_symbol_labels.contains (symbol) && ! func_labels.contains (symbol))
      for (int k = 0; k < cmm_lambda_classes.size (); k ++)
      {
         CmmClass * lc = cmm_lambda_classes.get (k);
         if (symbol.find (lc->item_name) == string::npos) continue;
         Sequence <CmmSimpleDecl *> ctors;
         constructors (lc, ctors);
         for (int i = 0; i < ctors.size (); i ++)
            if (cm_ctor_symbol (lc, i, "") == symbol) { a_call_label (ctor_label (lc, i)); return; }
         if (cm_dtor_symbol (lc) == symbol) { a_call_label (dtor_label (lc)); return; }
      }
   if (lib_symbol_labels.contains (symbol)) a_call_label (lib_symbol_labels.get (symbol));
   else if (cmm_lib_dirs.size () > 0 && func_labels.contains (symbol)) a_call_label (func_labels.get (symbol));
   else a_call_extern (symbol);
}

/* a method (decl: its declaration in the class), constructor or destructor of a class of a header
   with a body read on demand (defn): its labels - the symbols; the code is made when the unit
   uses one of them */
/* the symbol names an instance of a template with a class defined in this source as an object
   (QList <UsageInfo>::append): no other object can have the function */
bool AsmModule::lib_local_class_symbol (string symbol)
{
   // (the real libstdc++: there is no object of g++ of the same source that could have the
   // methods of such an instance - they are compiled here as the others)
   if (cmm_imacros != "") return false;
   for (size_t i = 0; i < all_classes.size (); i ++)
   {
      CmmClass * lc = all_classes [i];
      if (lc == nullptr || lc->item_name == "" || cmm_lib_file (lc->src_file)) continue;
      string part = IntToStr ((int) lc->item_name.length ()) + lc->item_name;
      if (symbol.find ("I" + part) != string::npos || symbol.find ("_" + part) != string::npos)
         return true;
   }
   return false;
}

void AsmModule::lib_lazy_register (CmmClass * cls, CmmSimpleDecl * decl, CmmSimpleDecl * defn)
{
   bool ctor = is_ctor_decl (defn);
   bool dtor = is_dtor_decl (defn);
   string msym = cpp_lib_symbol (ctor || dtor ? defn : decl);
   if (msym == "" || lib_symbol_labels.contains (msym)) return;
   // The methods of such an instance are all left to the compiler of the library (the object of
   // g++ of the same source has those the source uses): one that cmm could not compile after its
   // callers were compiled would be in no object at all
   if (cmm_lib_inst_name.contains (cls) && cmm_lib_file (cls->src_file) && lib_local_class_symbol (msym)) return;
   if (ctor || dtor)
   {
      string s2 = lib_special_variant (msym, dtor ? "D1" : "C1", dtor ? "D2" : "C2");
      if (s2 == "") return;
      lib_symbol_labels.store (msym, named_label (msym, true));
      lib_symbol_labels.store (s2, named_label (s2, true));
      lib_lazy_decls.store (s2, defn);
      if (dtor && cpp_lib_layout (cls)->polymorphic)
      {
         string s0 = lib_special_variant (msym, "D1", "D0");
         lib_symbol_labels.store (s0, named_label (s0, true));
         lib_lazy_decls.store (s0, defn);
      }
   }
   else
   {
      // (the label has the name of the symbol: without code here it is a call of the library)
      CmmSimpleDecl * md = class_method (cls, decl);
      if (! method_labels.contains (md)) method_labels [md] = named_label (msym, true);
      lib_symbol_labels.store (msym, method_label (cls, decl));
      lib_lazy_by_decl.store (md, msym);
   }
   lib_lazy_decls.store (msym, defn);
   lib_lazy_class.store (defn, cls);
   lib_lazy_decl_of.store (defn, decl);
}

/* the declaration in the class cls of the method with the symbol sym (not defn itself) - the
   symbols of the methods of a class are made once (before: for every definition outside of the
   class, the symbols of all the members again) */
CmmSimpleDecl * AsmModule::member_by_symbol (CmmClass * cls, string sym, CmmSimpleDecl * defn)
{
   if (! symbol_indexed.contains (cls))
   {
      symbol_indexed.store (cls, true);
      for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * d = item->toSimpleDecl ())
            if (d->is_function && d->template_decl == nullptr)
            {
               string s = cpp_lib_symbol (d);
               if (s != "" && ! member_symbols.contains (s)) member_symbols.store (s, d);
            }
   }
   if (member_symbols.contains (sym))
   {
      CmmSimpleDecl * d = member_symbols.get (sym);
      if (d != defn && d->up == cls->members) return d;
   }
   // (the first one is defn itself, or of another class with the same symbol: as before)
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * d = item->toSimpleDecl ())
         if (d != defn && d->is_function && d->template_decl == nullptr && cpp_lib_symbol (d) == sym)
            return d;
   return nullptr;
}

/* -fone-class (B5): a file of the compiled source - its classes are coded as the classes of
   headers are: a body in the class when the unit uses its symbol (lib_lazy_register), a
   definition outside of the class as it stands */
static bool one_class_file (int file)
{
   return cmm_sw.one_class && cmm_lib_main != "" && cmm_lib_dirs.size () > 0 && ! cmm_lib_file (file);
}

static bool lazy_body_file (int file)
{
   return cmm_lib_lazy_file (file) || one_class_file (file);
}

void AsmModule::code_lib_methods (bool labels_only)
{
   // functions of namespaces of headers with bodies read on demand: labels (the symbols)
   if (labels_only)
      for (int i = 0; i < cmm_lib_lazy_functions.size (); i ++)
      {
         CmmSimpleDecl * f = cmm_lib_lazy_functions.get (i);
         string sym = f->body != nullptr ? cpp_lib_symbol (f) : string ("");
         if (sym == "" || lib_symbol_labels.contains (sym) || func_labels.contains (sym)) continue;
         if (! cm_source_names.contains (f)) cm_source_names.store (f, f->item_name);   // (the name as written, for calls resolved later)
         f->item_name = sym;
         cm_decl_renames ++;
         label_names [sym] = 1;
         int l = new_label ();
         label_text [l] = sym;
         a_symbol (l, sym, true);
         func_labels.store (sym, l);
         lib_symbol_labels.store (sym, l);
         lib_lazy_decls.store (sym, f);
      }
   // the classes of the headers, and the instances of their templates made while a header was
   // read (QList <QString> of QStringList: not among the collected classes)
   Sequence <CmmClass *> classes;
   Dictionary <CmmClass *, bool> listed;
   for (int i = 0; i < (int) cpp_classes.size () + cmm_lib_inst_classes.size (); i ++)
   {
      CmmClass * c = complete_class (i < (int) cpp_classes.size () ? cpp_classes [i] : cmm_lib_inst_classes.get (i - (int) cpp_classes.size ()));
      if (c == nullptr || listed.contains (c)) continue;
      listed.store (c, true);
      classes.add (c);
   }
   // (-fone-class: the classes of the source that are not items of the program - a class
   //  declared in the body of a function, the class of a typedef)
   for (size_t i = 0; i < all_classes.size (); i ++)
   {
      CmmClass * c = complete_class (all_classes [i]);
      if (c == nullptr || listed.contains (c) || ! one_class_file (c->src_file) || ! is_lib_class (c)) continue;
      listed.store (c, true);
      classes.add (c);
   }
   for (int i = 0; i < classes.size (); i ++)
   {
      CmmClass * cls = classes.get (i);
      if (cls == nullptr || cls->members == nullptr) continue;
      if (! cpp_header_kind (cls)) continue;
      // instances of method templates made for calls of this unit (v.value <QColor> () of
      // QVariant): members with a body, compiled here as local functions
      for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * inst = item->toSimpleDecl ())
            if (inst->is_function && inst->body != nullptr && inst->template_decl == nullptr && cmm_lib_instance (inst))
            {
               string isym = cpp_lib_symbol (inst);
               if (isym == "") continue;
               if (labels_only) lib_symbol_labels.store (isym, method_label (cls, inst));
               else code_method (cls, inst, inst);
            }
      // inline methods, constructors and destructors of a class of a header whose bodies were read
      // on demand: labels now, the code when the unit uses the symbol (code_lib_lazy)
      if (labels_only && lazy_body_file (cls->src_file) && cpp_lib_layout (cls) != nullptr && cpp_lib_layout (cls)->state == LL_OK)
      {
         for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
            if (CmmSimpleDecl * m = item->toSimpleDecl ())
               if (m->body != nullptr && m->template_decl == nullptr && ! cmm_lib_instance (m) && ! cmm_lib_kept.contains (m) &&
                   (m->is_function || is_ctor_decl (m) || is_dtor_decl (m)) && lazy_body_file (m->src_file))
                  lib_lazy_register (cls, m, m);
         // defined outside of the class in a header (inline qreal QPointF::x () const { return xp; })
         for (int k = 0; k < cls->implementation_list.size (); k ++)
         {
            CmmSimpleDecl * defn = cls->implementation_list.get (k);
            if (defn->body == nullptr || defn->template_decl != nullptr || ! cmm_lib_file (defn->src_file) || ! cmm_lib_lazy_file (defn->src_file)) continue;
            if (is_ctor_decl (defn) || is_dtor_decl (defn)) { lib_lazy_register (cls, defn, defn); continue; }
            string dsym = cpp_lib_symbol (defn);
            CmmSimpleDecl * decl = dsym != "" ? member_by_symbol (cls, dsym, defn) : nullptr;
            if (decl != nullptr) lib_lazy_register (cls, decl, defn);
         }
      }
      // every definition in the main file: the declaration in the class with the same symbol
      // (names are not enough: overloads, operators - the declaration of a header keeps operator>>)
      for (int k = 0; k < cls->implementation_list.size (); k ++)
      {
         CmmSimpleDecl * defn = cls->implementation_list.get (k);
         if (defn->body == nullptr || cmm_lib_file (defn->src_file)) continue;   // inline in a header: not our code
         if (defn->template_decl != nullptr) continue;
         if (is_ctor_decl (defn) || is_dtor_decl (defn))
         {
            // T::T (...) { }, T::~T () { }: C1 and C2 (D2, D1 and D0) are the same code - no virtual bases
            string csym = cpp_lib_symbol (defn);
            LibLayout * cl = cpp_lib_layout (cls);
            if (csym == "" || cl == nullptr || cl->state != LL_OK)
            {
               if (labels_only) not_compiled ("constructor / destructor of " + cls->item_name + ": no symbol or layout");
               continue;
            }
            if (labels_only) continue;
            if (is_dtor_decl (defn)) code_lib_dtor (cls, defn, csym);
            else code_lib_ctor (cls, defn, csym);
            continue;
         }
         string sym = cpp_lib_symbol (defn);
         CmmSimpleDecl * decl = sym != "" ? member_by_symbol (cls, sym, defn) : nullptr;
         if (decl == nullptr)
         {
            if (labels_only) not_compiled ("method " + cls->item_name + "::" + defn->item_name + ": no declaration with the symbol " + sym);
            continue;
         }
         if (labels_only) lib_symbol_labels.store (sym, method_label (cls, decl));
         else code_method (cls, decl, defn);
      }
   }
}

/* local classes with methods in the bodies of the functions (struct RowAdHocData { ... inline void
   init (int row) { ... } }; in QGridLayoutEngine::ensureColumnAndRowData of qgridlayoutengine.cpp):
   their methods are made with the classes of the unit (code_class) */
class LocalClassItems : public TreeIfc
{
public:
   Sequence <CmmBasic *> nodes;
   void add (string name, CmmBasic * value) override
   {
      if (value != nullptr) nodes.add (value);
   }
};

static bool local_class_has_methods (CmmClass * cls)
{
   if (cls == nullptr || cls->members == nullptr || cls->template_decl != nullptr) return false;
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * d = item->toSimpleDecl ())
         if (d->body != nullptr) return true;
   return false;
}

void AsmModule::collect_local_classes (CmmBasic * b, int depth, bool statement)
{
   if (b == nullptr || depth > 200) return;
   CmmClass * lc = b->toClass ();
   if (lc == nullptr)
      if (CmmSimpleDecl * d = b->toSimpleDecl ())
         if (d->type_spec != nullptr && d->type_spec->toClass () != nullptr) lc = d->type_spec->toClass ();
   if (lc != nullptr)
   {
      if (! statement) return;   // (a class named by another node: not a declaration in the body)
      // (only a class defined in the source of the unit: a node can name a class of a header)
      if (! cmm_lib_file (lc->src_file) && local_class_has_methods (lc))
      {
         bool known = false;
         for (size_t i = 0; i < all_classes.size () && ! known; i ++)
            if (all_classes [i] == lc) known = true;
         if (! known) all_classes.add (lc);
      }
      return;   // (its methods are not searched: a class in a method of a local class is rare)
   }
   LocalClassItems sub;
   b->subitems (& sub);
   for (int i = 0; i < sub.nodes.size (); i ++)
      if (CmmItemSect * sect = sub.nodes [i]->toItemSect ())
      {
         for (CmmItem * s = sect->first; s != nullptr; s = s->next) collect_local_classes (s, depth + 1, true);
      }
      else collect_local_classes (sub.nodes [i], depth + 1, false);
}

/* the bodies of the functions and methods of the unit (also defined in a class) */
void AsmModule::collect_body_classes (CmmItemSect * list)
{
   if (list == nullptr) return;
   for (CmmItem * item = list->first; item != nullptr; item = item->next)
   {
      if (from_system (item)) continue;
      if (CmmNamespace * ns = item->toNamespace ()) collect_body_classes (ns->members);
      else if (CmmExtern * ext = item->toExtern ()) collect_body_classes (ext->members);
      else if (CmmSimpleDecl * d = item->toSimpleDecl ())
      {
         if (d->body != nullptr) collect_local_classes (d->body, 0, false);
      }
      else if (CmmClass * cls = item->toClass ())
      {
         if (cls->template_decl == nullptr) collect_body_classes (cls->members);
      }
   }
}

void AsmModule::code_program (CmmItemSect * decl_list)
{
   cmm_time (nullptr);
   cpp_collect_common (decl_list);   // tridy C++ z extern "C++" (cpp-common.cc)
   cmm_time ("g-collect-common");
   Sequence <CmmSimpleDecl *> funcs;
   Sequence <CmmSimpleDecl *> vars;
   collect (decl_list, funcs, vars);
   cmm_time ("g-collect");
   if (cmm_lib_main != "") collect_body_classes (decl_list);   // local classes with methods
   cmm_time ("g-body-classes");

   for (int i = 0; i < funcs.size (); i++)
   {
      // function of a library header compiled here (static inline, template instance): its
      // label is its symbol of C++ - overloads have different labels, calls find it
      if (cmm_lib_dirs.size () > 0 && cmm_lib_file (funcs.get (i)->src_file))
      {
         string sym = cpp_lib_symbol (funcs.get (i));
         if (sym != "" && ! cm_source_names.contains (funcs.get (i))) cm_source_names.store (funcs.get (i), funcs.get (i)->item_name);
         if (sym != "") funcs.get (i)->item_name = sym;
      }
      string name = funcs.get (i)->item_name;
      label_names [name] = 1;   // jmena funkci se nemeni (main, ...)
      int l = new_label ();
      func_labels.store (name, l);
      a_symbol (l, name, true);
   }

   // tabulka funkci fini (destruktory statickych a globalnich objektu na konci main)
   for (size_t i = 0; i < all_classes.size (); i++)
      if (needs_dtor (all_classes [i])) use_fini = true;
   if (use_fini)
   {
      fini_tab = named_label ("cm_fini_tab", false);
      fini_count = named_label ("cm_fini_count", false);
   }

   for (int i = 0; i < vars.size (); i++)   // globalni objekt tridy C++ s destruktorem
      if (class_of_type (vars.get (i)->item_type) != nullptr && is_cpp_class (class_of_type (vars.get (i)->item_type)) &&
          vars.get (i)->item_type->toPointerDeclarator () == nullptr && ! use_fini)
      {
         use_fini = true;
         fini_tab = named_label ("cm_fini_tab", false);
         fini_count = named_label ("cm_fini_count", false);
      }
   Dictionary <string, CmmSimpleDecl *> global_defs;   // globalni promenne definovane v tomto souboru
   for (int i = 0; i < vars.size (); i++)
   {
      CmmSimpleDecl * d = vars.get (i);
      global_variable (d);
      global_defs [d->item_name] = d;
      bool aggregate_init = d->init != nullptr && d->init->value != nullptr && d->init->value->toInitList () != nullptr;
      if (! is_ref_decl (d) && ! aggregate_init &&
          (object_needs (d->item_type, true) || object_needs (d->item_type, false)))
         global_objects.add (d);
      // --lib-headers: static int v = f (); - a value that is a call: made when the program starts,
      // with the global objects (static int qt_forced_resource_init = qt_force_resource_init ();)
      else if (cmm_lib_main != "" && global_dynamic_value (d))
      {
         global_objects.add (d);
         dynamic_data.store (d, true);
      }
      // --lib-headers: const QColor table [n] = { f (...), ... }; - an array of objects of a C++
      // class with a list of values: the values are made when the program starts
      else if (cmm_lib_main != "" && aggregate_init && ! is_ref_decl (d))
      {
         long long acount = 0;
         CmmClass * ac = cpp_array_class (d->item_type, acount);
         // (a table of structs of C, every element with its own list { k, "text" } - KeyTable of
         // ../asm/key.c: constant data as in a source without headers)
         bool nested = true;
         CmmInitList * values = d->init->value->toInitList ();
         for (CmmInitItem * it = values->first; it != nullptr; it = it->next)
            if (it->toInitList () == nullptr) nested = false;
         if (values->first == nullptr) nested = false;
         // (a source of C has no objects of C++: static union PML table [2][512] = {0}; of
         // ToaruOS is constant data - the struct of the union got 0 as an argument of a constructor)
         if (ac != nullptr && is_cpp_class (ac) && ! nested && ! c_float_abi ())
         {
            global_arrays.add (d);
            dynamic_data.store (d, true);
         }
      }
   }

   // extern bool x; (hlavicka) a definice bool x = ...; ve stejnem souboru - jedna
   // promenna (extern deklarace dostane adresu definice, neni externi symbol)
   for (int i = 0; i < extern_decls.size (); i++)
   {
      CmmSimpleDecl * e = extern_decls.get (i);
      if (global_defs.contains (e->item_name) && e->addr == nullptr)
         e->addr = global_defs [e->item_name]->addr;
   }

   cmm_time ("g-labels-vars");
   if (cmm_lib_dirs.size () > 0) code_lib_methods (true);   // labels first: calls between the methods
   cmm_time ("g-lib-labels");
   for (size_t i = 0; i < all_classes.size (); i++)
   {
      // (-fone-class: a class of the source that is a class of C++ - code_lib_methods)
      if (one_class_file (all_classes [i]->src_file) && is_lib_class (all_classes [i])) continue;
      code_class (all_classes [i]);
   }
   cmm_time ("g-classes");
   if (cmm_lib_dirs.size () > 0) code_lib_methods (false);
   cmm_time ("g-lib-methods");

   for (int i = 0; i < funcs.size (); i++)
   {
      // (a static function with a body in a header of a source of C - spin_lock of
      // toaru/spinlock.h - is in this list and, when called, among the late functions too: once)
      late_coded_set.store (funcs.get (i), true);
      code_function (funcs.get (i));
      // __attribute__ ((constructor)): the address of the function in .init_array
      if (cmm_lib_main != "" && cmm_ctor_names.contains (funcs.get (i)->item_name))
         a_init_array (func_label (funcs.get (i)->item_name));
   }
   cmm_time ("g-functions");
   // header functions found needed while the code was generated (the list can grow)
   code_late_functions ();
   cmm_time ("g-late");
   // --lib-headers, no main in the unit (a source of a library): its global objects are
   // constructed by a function of the init array (they were not constructed at all)
   if (cmm_lib_main != "" && (global_objects.size () > 0 || global_arrays.size () > 0))
   {
      bool has_main = false;
      for (int i = 0; i < funcs.size (); i++)
         if (funcs.get (i)->item_name == "main") has_main = true;
      if (! has_main) code_unit_init ();
   }
   // the functions that destroy the global objects, and what the code of the unit asked for: each
   // of them can ask for the others (a constructor for the tables of its class, the tables for
   // the destructor and for the type information of the bases; an implicit copy constructor or
   // the destructor of a global object for an inline method of a header - QList <QString> (other)
   // in the copy of a QStringList, ~QHash () of a global table)
   int fini_done = 0;
   bool more = true;
   while (more)
   {
      for (; fini_done < pending_fini.size (); fini_done ++)
      {
         int i = fini_done;
         Sequence <DtorVar> objects;
         for (long j = i > 0 ? pending_fini_end [i - 1] : 0; j < pending_fini_end [i]; j++)
            objects.add (pending_objects [j]);
         code_fini (pending_fini [i], label_text [pending_fini [i]], objects);
      }
      more = false;
      if (cmm_lib_main != "")
      {
         code_lib_atomics ();       // methods of the atomic integers of Qt
         code_lib_lazy ();          // inline methods of the headers of the program the unit uses
         code_late_functions ();
         code_implicit_ctors ();
         code_lib_tables ();        // virtual tables, type information, thunks
         code_implicit_dtors ();
         code_implicit_assigns ();
         code_implicit_copies ();
         code_src_copies ();
         code_src_assigns ();
         more = src_copy_done < src_copy_pending.size () || src_assign_done < src_assign_pending.size () || implicit_assign_done < implicit_assign_pending.size () || lib_atomic_done < lib_atomic_pending.size () || lib_lazy_done < lib_lazy_pending.size () || late_scanned < cpp_late_functions.size () || late_retry ||
                implicit_ctor_done < implicit_ctor_pending.size () || lib_tables_done < lib_tables_pending.size () ||
                implicit_dtor_done < implicit_dtor_pending.size () || implicit_copy_done < implicit_copy_pending.size ();
      }
      code_obj_helpers ();   // copies and assignments of managed objects
      if (obj_done < obj_pending.size ()) more = true;
      if (fini_done < pending_fini.size ()) more = true;
   }

   cmm_time ("g-rounds");
   /* tabulky virtualnich metod: [info, sloty]; ciste virtualni => cm_pure_virtual (abort) */
   Sequence <CmmClass *> vt_classes;
   for (size_t i = 0; i < all_classes.size (); i++)
      if (has_vptr (all_classes [i])) vt_classes.add (all_classes [i]);
   Sequence <int> vt_slots;        // sloty vsech tabulek za sebou
   Sequence <int> vt_start;        //   zacatek tabulky trid vt_classes [k]
   for (int k = 0; k < vt_classes.size (); k++)
   {
      CmmClass * cls = vt_classes [k];
      vt_start.add (vt_slots.size ());
      for (int i = 0; i < cls->virtual_count; i++)
      {
         CmmSimpleDecl * impl = cls->virtual_methods.get (i);
         if (is_dtor_decl (impl))
            vt_slots.add (dtor_label (cls));
         else if (is_pure (impl))
         {
            if (pure_label == 0) pure_label = named_label ("cm_asm_pure_virtual", true);
            vt_slots.add (pure_label);
         }
         else
            vt_slots.add (method_label (member_class (impl), impl));
      }
   }
   vt_start.add (vt_slots.size ());
   if (pure_label != 0)
   {
      func_local = true;
      func_weak = false;
      a_func_begin (pure_label, label_text [pure_label]);
      a_op_ri (OP_SUB, rsp, 8);
      a_call_extern ("abort");
   }
   for (int i = 0; i < vthunk_order.size (); i++)   // &T::f virtualni metody (method_value_label)
   {
      CmmSimpleDecl * f = vthunk_order.get (i);
      CmmClass * intro = intro_class (member_class (f), f->virtual_index);
      int l = vthunk_labels [f];
      func_local = true;
      func_weak = false;
      a_func_begin (l, label_text [l]);
      a_push (rbp);
      a_mov_rr (rbp, rsp);
      // this v rdi (rsi, je-li vysledek objekt): vptr, slot tabulky
      Memory m = mem_reg (PARAM_REGS [returns_object (f) && ! a_sret_in_x8 () ? 1 : 0]);
      m.offset = vptr_offset (intro);
      a_load (r11, m);
      Memory s = mem_reg (r11);
      s.offset = 8 * (f->virtual_index + 1);
      a_load (r11, s);
      a_call_r (r11);
      a_leave ();
      a_ret ();
   }

   // --pic: the code is made - the variables have their places again (a value of a global
   // variable can be the address of another one: int * p = & table [2];)
   for (int i = 0; i < data_vars.size (); i++)
      if (pic_vars.contains (data_vars.get (i))) data_vars.get (i)->addr = pic_vars.get (data_vars.get (i));
   /* data globalnich promennych (po kodu - staticke lokalni promenne) */
   for (int i = 0; i < data_vars.size (); i++)
   {
      CmmSimpleDecl * decl = data_vars.get (i);
      AsmVar * v = var_of (decl);
      if (v == nullptr && pic_vars.contains (decl)) v = pic_vars.get (decl);   // --pic
      long size = decl_size (decl);
      // static a const (C++: vnitrni vazba - const string x = ... v hlavicce) - jen v souboru;
      // const s predchozi deklaraci extern (asm/reg.h: extern const char RegTable [] ...) - vnejsi vazba
      CmmSimpleDecl * dv = data_vars.get (i);
      bool internal = is_static_decl (dv) || (dv->type_spec != nullptr && is_const_spec (dv->type_spec));
      // const T * p = 0; (Q_CORE_EXPORT const QMetaTypeGuiHelper * qMetaTypeGuiHelper = 0; of
      // qmetatype.cpp, used by qguivariant.cpp): the target is const, the pointer is a variable
      // with external linkage - only T * const p is a constant
      if (internal && ! is_static_decl (dv) && cmm_lib_main != "")
      {
         CmmPointerDeclarator * last = nullptr;   // the pointer next to the name
         for (CmmDeclarator * dc = dv->declarator; dc != nullptr; dc = dc->inner_declarator)
            if (CmmPointerDeclarator * pd = dc->toPointerDeclarator ()) last = pd;
         if (last != nullptr && ! (last->cv_spec != nullptr && last->cv_spec->cv_const)) internal = false;
      }
      // a source of C: const has no meaning for the linkage - const int png_pass_start [] = { ... };
      // of png.c, the tables _dist_code and _length_code of zlib are used by the other sources
      if (internal && ! is_static_decl (dv) && cmm_c_source ())
         internal = false;
      if (internal && ! is_static_decl (dv))
         for (int k = 0; k < extern_decls.size (); k++)
            if (extern_decls.get (k)->item_name == dv->item_name) internal = false;
      // (--lib-headers: the declaration extern const QColor bookmark_colors [n]; is in a header of
      // the program - a library header: the constant of edit.cc was local, tree.cc did not find it)
      if (internal && ! is_static_decl (dv) && cmm_lib_main != "" && dv->item_context != nullptr)
      {
         CmmScope * sc = dv->item_context;
         for (int k = 0; k < sc->item_list.size () && internal; k ++)
            if (CmmSimpleDecl * o = convSimpleDecl (sc->item_list.get (k)))
               if (o != dv && o->item_name == dv->item_name && ! o->is_function && cmm_lib_file (o->src_file)) internal = false;
      }
      data_align = global_align (data_vars.get (i));
      a_data_begin (v->label, ! data_static.get (i) && ! internal);
      data_align = 8;
      CmmInitItem * init = decl->init != nullptr ? decl->init->value : nullptr;
      if (data_static.get (i) && lazy_static (decl)) init = nullptr;   // hodnota az pri prvnim pruchodu
      if (dynamic_data.contains (dv)) init = nullptr;                  // values made at the start (init_global_arrays)
      if (data_static.get (i) && static_object_array (dv) != nullptr) init = nullptr;   // (cpp_static_local_array)
      long used = 0;
      // seznam { ... } i pro tridy (agregat bez konstruktoru - pole struktur s string)
      if (init != nullptr && (! is_object_type (decl->item_type) || init->toInitList () != nullptr))
      {
         if (init->toInitSimple () != nullptr && ! v->is_array &&
             init->toInitSimple ()->inner_expr->kind != stringValue)
         {
            global_init (init->toInitSimple ()->inner_expr, size, decl->item_type);
            used = size;
         }
         else
            used = global_data (decl->item_type, init, size);
      }
      if (size > used) a_data_zero (size - used);
   }

   for (size_t k = 0; k < vt_classes.size (); k++)
   {
      a_data_begin (vtable_label (vt_classes [k]), false);
      a_data_q_label (class_info_label (vt_classes [k]));   // popis tridy pro dynamic_cast
      for (int i = vt_start [k]; i < vt_start [k + 1]; i++)
         a_data_q_label (vt_slots [i]);
   }


   // popisy trid { jmeno, baze } (i baze bez virtualnich metod)
   for (size_t k = 0; k < info_order.size (); k++)
   {
      CmmClass * cls = info_order [k];
      int name = new_label ();
      a_string_const (name, "\"" + cls->item_name + "\"");
      a_data_begin (info_labels [cls], false);
      a_data_q_label (name);
      CmmClass * base = base_class (cls);
      if (base != nullptr) a_data_q_label (info_labels [base]); else a_data_q (0);
   }

   /* staticke polozky: static const int max = 4 * 1024; (hodnota ve tride) - v kazdem
      souboru; int T::x = 1; - globalni data v souboru s definici; jinak extern */
   for (int k = 0; k < static_field_order.size (); k++)
   {
      CmmSimpleDecl * field = static_field_order [k];
      CmmExpr * in_class = simple_init (field);
      bool defined = static_field_defined.contains (field);
      if (! defined && in_class == nullptr) continue;   // definice v jinem souboru
      // (the type of the definition: int T::t [] = { 5, 6, 7 }; has the size, the member t [] has not)
      CmmSimpleDecl * defn = static_field_defns.contains (field) ? static_field_defns.get (field) : field;
      long size = (decl_size (defn) + 7) / 8 * 8;
      a_data_begin (static_field_labels [field], defined);
      CmmExpr * init = static_field_inits.contains (field) ? static_field_inits [field] : in_class;
      if (init != nullptr && ! is_aggregate (defn->item_type))
      {
         global_init (init, 8, defn->item_type);
         size -= 8;
      }
      else if (static_field_lists.contains (field))
      {
         // an object with a list of values (the code of moc: staticMetaObject)
         global_init_class = member_class (field);
         long used = global_data (defn->item_type, static_field_lists [field], size);
         global_init_class = nullptr;
         size -= used;
      }
      if (size > 0) a_data_zero (size);
   }

   for (size_t i = 0; i < guard_labels.size (); i++)
   {
      a_data_begin (guard_labels [i], false);
      a_data_q (0);
   }

   if (use_fini)
   {
      a_data_begin (fini_count, false);
      a_data_q (0);
      a_data_begin (fini_tab, false);
      a_data_zero (8 * (fini_sites > 0 ? fini_sites : 1));
   }
   cmm_time ("g-data");
   report_not_compiled ();
}

/* ---------------------------------------------------------------------- */

#include "instr-asm-cpp.inc"   // tridy C++ (Qt): vykonani planu z cpp-common.cc

CLOSE_NAMESPACE

// kate: indent-width 1; show-tabs true; replace-tabs true; remove-trailing-spaces all
