/* instr-asm-stat.cc - AsmModule: conditions, statements, functions (split from instr-asm.cc, docs/refactoring.md R7) */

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

   Podminky: skok na label, kdyz podminka == jump_if

   ====================================================================== */

void AsmModule::gen_cond (CmmExpr * e, bool jump_if, int label, int avail)
{
   CmmKind kind = e->kind;
   if (e->is_imm)
   {
      if ((e->imm_value != 0) == jump_if) a_jmp (label);
      return;
   }
   if (kind == subexprExpr) { gen_cond (e->toSubexprExpr ()->param, jump_if, label, avail); return; }
   if (kind == logNotExpr)
   {
      // ! object of a library class: its operator ! (otherwise its conversion, below)
      if (CmmExpr * n = cpp_object_not (e->toUnaryExpr ()->param)) { gen_cond (n, jump_if, label, avail); return; }
      gen_cond (e->toUnaryExpr ()->param, ! jump_if, label, avail);
      return;
   }
   // an object of a library class as a condition: its conversion operator
   if (CmmExpr * v = cpp_object_value (e, nullptr)) { gen_cond (v, jump_if, label, avail); return; }
   if (cpp_classes.size () > 0 && cpp_is_cpp_expr (e))
   {
      // operator / metoda C++ s vysledkem bool (a == b, s.isEmpty ())
      gen (e, rax, avail);
      a_test_rr (rax, rax);
      a_jcc (jump_if ? C_NE : C_E, label);
      return;
   }
   if (kind == logAndExpr || kind == logOrExpr)
   {
      CmmBinaryExpr * b = e->toBinaryExpr ();
      bool and_op = kind == logAndExpr;
      // pravy operand se nemusi vyhodnotit: jeho docasne objekty C++ s priznakem (cpp_live_add)
      if (and_op != jump_if)
      {
         gen_cond (b->left, jump_if, label, avail);
         cpp_cond_depth ++;
         gen_cond (b->right, jump_if, label, avail);
         cpp_cond_depth --;
      }
      else
      {
         int skip = new_label ();
         gen_cond (b->left, ! jump_if, skip, avail);
         cpp_cond_depth ++;
         gen_cond (b->right, jump_if, label, avail);
         cpp_cond_depth --;
         a_bind (skip);
      }
      return;
   }
   if (is_compare (kind) && (is_real_type (e->toBinaryExpr ()->left->item_type) ||
                             is_real_type (e->toBinaryExpr ()->right->item_type)))
   {
      gen_real_cond (e->toBinaryExpr (), jump_if, label, avail);
      return;
   }
   // if (d->currentAction == action) with a QPointer <QAction>: an object of a library class
   // compared in a condition - its value by the conversion operator (gen), as in an expression.
   // (The address of the object was compared with the pointer: never equal.)
   if (is_compare (kind) && cmm_lib_main != "" && cpp_classes.size () > 0)
   {
      CmmBinaryExpr * cb = e->toBinaryExpr ();
      bool object = false;
      for (int side = 0; side < 2; side ++)
      {
         CmmExpr * op = side == 0 ? cb->left : cb->right;
         CmmType * ot = op != nullptr ? op->item_type : nullptr;
         if (ot == nullptr || is_pointer_type (ot) || is_array_type (ot)) continue;
         CmmClass * oc = class_of_type (ot);
         if (oc != nullptr && is_cpp_class (oc) && cpp_arg (op).kind == A_OBJ) object = true;
      }
      if (object)
      {
         int vt = pick (avail);
         gen (e, vt, avail);
         a_test_rr (vt, vt);
         a_jcc (jump_if ? C_NE : C_E, label);
         return;
      }
   }
   if (is_compare (kind))
   {
      CmmBinaryExpr * b = e->toBinaryExpr ();
      int t = pick (avail);
      if (simple_operand (b->right))
      {
         gen (b->left, t, avail);
         if (b->right->is_imm) a_op_ri (OP_CMP, t, b->right->imm_value);
         else { Memory m = var_mem (var_of (b->right->item_decl)); a_op_rm (OP_CMP, t, m); }
      }
      else
      {
         int ra, rb;
         gen_pair (b->left, b->right, t, avail, ra, rb);
         a_op_rr (OP_CMP, ra, rb);
      }
      AsmCond c = cond_of (kind);
      if (unsigned_operands (b->left, b->right)) c = unsigned_cond (c);
      a_jcc (jump_if ? c : negate_cond (c), label);
      return;
   }
   int t = pick (avail);
   gen (e, t, avail);
   test_value (t, e->item_type, jump_if, label);
}

/* pravdivost hodnoty v registru t: skok na label, je-li (t != 0) == jump_if */
void AsmModule::test_value (int t, CmmType * type, bool jump_if, int label)
{
   if (is_real_type (type))
   {
      // d != 0.0 (-0.0 je nepravda, NaN pravda)
      a_fcmp_zero (t);
      if (jump_if) { a_jcc (C_P, label); a_jcc (C_NE, label); }
      else
      {
         int skip = new_label ();
         a_jcc (C_P, skip);
         a_jcc (C_E, label);
         a_bind (skip);
      }
      return;
   }
   a_test_rr (t, t);
   a_jcc (jump_if ? C_NE : C_E, label);
}

/* porovnani v plovouci carce (ucomisd): a < b jako b > a (priznaky bez znamenka),
   NaN (neusporadane: ZF = PF = CF = 1) - vsechna porovnani nepravda, krome != */
void AsmModule::gen_real_cond (CmmBinaryExpr * b, bool jump_if, int label, int avail)
{
   CmmKind kind = b->kind;
   int t = pick (avail);
   int ra, rb;
   gen_pair (b->left, b->right, t, avail, ra, rb);
   to_double (ra, b->left->item_type);
   to_double (rb, b->right->item_type);
   if (kind == ltExpr || kind == leExpr)
   {
      a_fcmp (rb, ra);
      AsmCond c = kind == ltExpr ? C_A : C_AE;
      a_jcc (jump_if ? c : (c == C_A ? C_BE : C_B), label);
   }
   else if (kind == gtExpr || kind == geExpr)
   {
      a_fcmp (ra, rb);
      AsmCond c = kind == gtExpr ? C_A : C_AE;
      a_jcc (jump_if ? c : (c == C_A ? C_BE : C_B), label);
   }
   else
   {
      a_fcmp (ra, rb);
      bool equal = kind == eqExpr;
      if (equal == jump_if)
      {
         // skok pri rovnosti: usporadane a ZF
         int skip = new_label ();
         a_jcc (C_P, skip);
         a_jcc (C_E, label);
         a_bind (skip);
      }
      else
      {
         // skok pri nerovnosti: neusporadane nebo ne ZF
         a_jcc (C_P, label);
         a_jcc (C_NE, label);
      }
   }
}

/* hodnota podminky 0 / 1 (porovnani a ! v plovouci carce) */
void AsmModule::gen_bool_value (CmmExpr * e, int t, int avail)
{
   int f = new_label (), end = new_label ();
   gen_cond (e, false, f, avail);
   a_mov_ri (t, 1);
   a_jmp (end);
   a_bind (f);
   a_mov_ri (t, 0);
   a_bind (end);
}

CmmExpr * AsmModule::cond_expr (CmmItem * item)
{
   if (item == nullptr) return nullptr;
   if (CmmSimpleStat * s = item->toSimpleStat ()) return s->inner_expr;
   return item->toExpr ();
}

/* ======================================================================

   Prikazy

   ====================================================================== */

void AsmModule::code_expr (CmmExpr * e)
{
   count_expr (e);
   int mark = cpp_full_begin ();
   gen (e, rax, ALL_REGS);
   cpp_full_end (mark, true);   // docasne objekty C++ celeho vyrazu (vysledek v rax)
}

/* condition of if / while / do (a declaration there was moved into a block by
   lower-lifetime.cc, docs/refactoring.md R3) */
void AsmModule::code_cond (CmmItem * item, bool jump_if, int label)
{
   CmmExpr * e = cond_expr (item);
   if (e == nullptr) fail ("Unsupported condition");
   count_expr (e);
   if (cpp_classes.size () > 0 && cpp_expr_bytes (e) > 0)
   {
      // docasne objekty C++: hodnota podminky, destruktory, test
      int mark = cpp_full_begin ();
      if (cpp_is_cpp_expr (e)) gen (e, rax, ALL_REGS);   // operator C++ (QString == ...) - bool
      else gen_bool_value (e, rax, ALL_REGS);
      cpp_full_end (mark, true);
      a_test_rr (rax, rax);
      a_jcc (jump_if ? C_NE : C_E, label);
      return;
   }
   gen_cond (e, jump_if, label, ALL_REGS);
}

void AsmModule::code_local (CmmSimpleDecl * decl)
{
   CmmSimpleDecl * outer_local = cur_local;
   cur_local = decl;
   code_local_inner (decl);
   cur_local = outer_local;
}

/* the end of a local declaration: the temporary objects of its value. An object of a class of
   C++ made for the value of a variable that is not of such a class (Item r (a); with
   Item (std::string t) - the copy of a; Item i = item (a);) was never destroyed: cpp_local ends
   the temporaries of a variable of a class of C++ itself, the others were left. Left as it
   was (only the results with a descriptor are dropped): a reference (const QString & s = f ();
   - the object lives on) and a static variable (its value is computed once). */
void AsmModule::local_end (CmmSimpleDecl * decl, int mark)
{
   AsmVar * v = var_of (decl);
   if (v != nullptr && ! v->global && (! v->is_ref || src_result_var (decl)) && ! is_ref_decl (decl) && ! decl->is_function)
      cpp_full_end (mark, false);
   else
      cpp_full_end_desc (mark);
}

void AsmModule::code_local_inner (CmmSimpleDecl * decl)
{
   if (nested_funcs.contains (decl)) return;   // (a function defined in a function: its code is made with the others)
   AsmVar * v = var_of (decl);
   if (v == nullptr) return;
   // (an object of a class of the source made in the place of the result, src_result_var: the
   //  variable gets the address the caller gave and the object is made there, as any other)
   bool at_res = src_result_var (decl);
   if (decl == nrvo_decl && ! at_res) { cpp_local_result (decl); return; }
   bool is_ref = v->is_ref && ! at_res;
   if (at_res)
   {
      if (ret_var == nullptr || v->global) fail ("Internal error: the variable " + decl->item_name + " in the place of the result (asm)");
      Memory rm = var_mem (ret_var);
      a_load (rax, rm);
      Memory sm = mem_reg (rbp);
      sm.offset = v->offset;
      a_store (sm, rax);
      nrvo_made = true;
   }
   if (! v->global && ! is_ref && class_of_type (decl->item_type) != nullptr &&
       is_cpp_class (class_of_type (decl->item_type)) && decl->item_type->toPointerDeclarator () == nullptr)
   {
      cpp_local (decl);   // objekt tridy C++ (instr-asm-cpp.inc)
      return;
   }
   if (v->global)
   {
      CmmClass * sc = class_of_type (decl->item_type);
      // (static QGlobalStatic <T> x = { Q_BASIC_ATOMIC_INITIALIZER (0), false }; of Q_GLOBAL_STATIC
      // of Qt 4.8: a list of constants is the data of the variable, as for a global variable -
      // it was copied from a temporary object that nothing filled)
      bool aggregate_init = decl->init != nullptr && decl->init->value != nullptr && decl->init->value->toInitList () != nullptr;
      if (cmm_lib_main != "" && sc != nullptr && is_cpp_class (sc) && decl->item_type->toPointerDeclarator () == nullptr &&
          ! v->is_ref && ! v->is_array && aggregate_init)
         { }
      else if (cmm_lib_main != "" && sc != nullptr && is_cpp_class (sc) && decl->item_type->toPointerDeclarator () == nullptr &&
          ! v->is_ref && ! v->is_array)
         cpp_static_local (decl);   // static QString result; in a function of a library source
      else if (static_object_array (decl) != nullptr)
         cpp_static_local_array (decl);
      else if (lazy_static (decl))
         static_object (decl);   // inicializace pri prvnim pruchodu (cmm-classes.cc lazy_static, R8)
      return;
   }
   local_value (decl, v);
}

/* inicializace lokalni promenne na jejim miste (i staticke lokalni pri prvnim pruchodu) */
void AsmModule::local_value (CmmSimpleDecl * decl, AsmVar * v)
{
   if (vla_decl (decl))
   {
      // char * args [n + 1]; - n + 1 elements from the stack (a multiple of 16 bytes: the calls
      // keep their alignment), the address to the variable
      if (decl->init != nullptr) fail ("An array of a variable size with an initializer: " + decl->item_name);
      CmmArrayDeclarator * a = decl->item_type->toArrayDeclarator ();
      long es = type_size (a->type_from);
      if (depth != 5) fail ("An array of a variable size: the stack is in use");   // (5: the saved registers, code_function)
      count_expr (a->lim);
      gen (a->lim, rax, ALL_REGS);
      if (es != 1) a_imul_rri (rax, rax, es);
      a_op_ri (OP_ADD, rax, 15);
      a_op_ri (OP_AND, rax, -16);
      a_op_rr (OP_SUB, rsp, rax);
      a_mov_rr (rax, rsp);
      Memory m = var_mem (v);
      m.size = 8;
      a_store (m, rax);
      return;
   }
   if (decl->temp_storage)
   {
      // lower_cond_temps: vynulovane misto, hodnotu da CmmTempInitStat (prvky pole: elem_init)
      zero_mem (var_mem (v), decl_size (decl));
      if (decl->elem_init != nullptr)
         for (CmmItem * item = decl->elem_init->first; item != nullptr; item = item->next)
            code_stat (item);
      return;
   }
   // (src_result_var: the variable holds the address of the place of the result, the object
   //  is made there)
   bool at_res = src_result_var (decl);
   bool is_ref = v->is_ref && ! at_res;
   if (! is_ref && (is_value_type (decl->item_type) ||
                       (is_array_type (decl->item_type) && (object_needs (decl->item_type, true) ||
                        copy_is_call (decl->item_type)))))
   {
      // objekt, pole objektu: vynulovat (polozky - ukazatele);
      // presne velikost (prvek pole - elem_init: dalsi prvek uz muze byt inicializovany)
      if (at_res)
      {
         Memory pm = mem_reg (rbp);
         pm.offset = v->offset;
         a_load (rcx, pm);
         zero_mem (mem_reg (rcx), type_size (decl->item_type));
      }
      else zero_mem (var_mem (v), decl_size (decl));
   }
   if (! is_ref && is_value_type (decl->item_type))
   {
      // T x = y; T x (y) (bez konstruktoru s jednim parametrem): kopie polozek
      CmmClass * cls = class_of_type (decl->item_type);
      CmmExpr * src = nullptr;
      if (decl->init != nullptr && decl->init->value != nullptr && decl->init->value->toInitSimple () != nullptr)
         src = simple_init (decl);
      else if (cls != nullptr && decl->construction_list.size () == 1 && is_object_type (decl->construction_list.get (0)->item_type))
      {
         Sequence <CmmSimpleDecl *> ctors;
         constructors (cls, ctors);
         bool one = false;
         for (int i = 0; i < ctors.size (); i++)
         {
            int req;
            int cnt = param_count (ctors.get (i), req);
            if (req <= 1 && cnt >= 1) one = true;
         }
         if (! one) src = decl->construction_list.get (0);
      }
      if (src != nullptr)
      {
         count_expr (src);
         // (--lib-headers, a class with members of classes of C++, not moved as bytes: the
         //  result of a function of the source is made in the variable - it was copied)
         if (! v->global && ! at_res && ! moves_bytes (decl->item_type) && value_is_managed (decl->item_type))
            if (CmmCallExpr * dc = direct_result (src, cls))
            {
               Memory dm = var_mem (v);
               ret_direct_call = dc;
               ret_direct_off = dm.offset;
               gen (src, rax, ALL_REGS);
               if (ret_direct_call != nullptr) fail ("Internal error: the result of the call was not made in the variable " + decl->item_name + " (asm)");
               return;   // destruktor: CmmDestroyStat (lower-lifetime.cc)
            }
         gen (src, rax, ALL_REGS);   // adresa zdroje
         Memory m = var_mem (v);
         a_mov_rr (r12, rax);        // callee-saved (kopie spravovaneho objektu je volani)
         if (at_res) { m.size = 8; a_load (rbx, m); }   // (the address of the object)
         else a_lea (rbx, m);
         if (moves_from (src) && value_is_managed (decl->item_type) && moves_bytes (decl->item_type))
         {
            move_value (rbx, r12, decl->item_type, rax);   // T x = f (): presun vysledku
            unlive_slot (src);
         }
         else
            copy_value (rbx, r12, decl->item_type, rax);
         return;   // destruktor: CmmDestroyStat (lower-lifetime.cc)
      }
   }
   if (! is_ref && (object_needs (decl->item_type, true) || object_needs (decl->item_type, false)))
   {
      // objekt, pole objektu: konstruktor, destruktor na konci bloku
      ObjLoc loc;
      loc.mem = var_mem (v);
      if (at_res) { loc.in_ptr = true; loc.off = v->offset; }
      Sequence <CmmExpr *> args;
      for (int i = 0; i < decl->construction_list.size (); i++)
         args.add (decl->construction_list.get (i));
      construct_object (loc, decl->item_type, args);   // destruktor: CmmDestroyStat (lower-lifetime.cc)
      return;
   }
   if (at_res) return;
   if (is_value_type (decl->item_type) && ! v->is_ref && decl->init != nullptr && decl->init->value != nullptr &&
       decl->init->value->toInitList () == nullptr)
      fail ("Object initialization is not supported (asm): " + decl->item_name);
   if (decl->init != nullptr && decl->init->value != nullptr)
   {
      if (CmmInitList * list = decl->init->value->toInitList ())
      {
         // int a [3] = { 1, 2, 3 };  Command c [2] = { { "a", f }, ... };  Point p = { 1, 2 };
         // chybejici prvky a polozky jsou nulove (jako v C): napred cela promenna 0
         zero_mem (var_mem (v), decl_size (decl));
         init_local (var_mem (v), decl->item_type, list);
         return;
      }
      CmmExpr * value = simple_init (decl);
      if (value != nullptr && is_array_type (decl->item_type) && value->kind == stringValue)
      {
         // char buf [8] = "pole";  - bajty retezce do pole (ne adresa retezce, jako v C)
         init_local_string (var_mem (v), decl->item_type, value->toStringValue (), decl_size (decl));
      }
      else if (value != nullptr)
      {
         count_expr (value);
         if (v->is_ref) gen_addr (value, rax, ALL_REGS);
         else
         {
            if (CmmExpr * ov = cpp_object_value (value, decl->item_type)) value = ov;   // T * p = atomicPointer;
            gen (value, rax, ALL_REGS);
            convert (rax, value->item_type, decl->item_type);
            add_base_adj (rax, second_base_adj_expr (decl->item_type, value));   // I * p = new D;
         }
         store (var_mem (v), rax, v->is_ref ? nullptr : decl->item_type);
      }
   }
}

/* inicializace seznamem na miste m: pole, struktura (polozky v poradi), hodnota */
void AsmModule::init_local (Memory m, CmmType * type, CmmInitItem * init)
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
            Memory e = m; e.offset += off;
            init_local (e, et, it);
            off += es;
         }
      }
      else if (CmmClass * cls = class_of_type (type))
      {
         order_fields (cls, list);
         // (values of members of a union without a name: at the places of those members)
         {
            Sequence <CmmInitItem *> a_items;
            Sequence <CmmSimpleDecl *> a_fields;
            for (int k = 0; k < anon_items.size (); k ++) { a_items.add (anon_items.get (k)); a_fields.add (anon_fields.get (k)); }
            for (int k = 0; k < a_items.size (); k ++)
            {
               Memory e = m; e.offset += field_offset (a_fields.get (k)) + lib_member_shift (cls, a_fields.get (k));
               init_local (e, a_fields.get (k)->item_type, a_items.get (k));
            }
         }
         CmmInitItem * it = list->first;
         if (cls->members != nullptr)
            for (CmmItem * item = cls->members->first; item != nullptr && it != nullptr; item = item->next)
               if (CmmSimpleDecl * f = item->toSimpleDecl ())
                  if (is_field (f))
                  {
                     Memory e = m; e.offset += field_offset (f);
                     long unit_off = 0, unit_size = 0, shift = 0, width = 0;
                     CmmInitSimple * bs = it->toInitSimple ();
                     if (bs != nullptr && bs->inner_expr != nullptr && c_bit_field (f, unit_off, unit_size, shift, width))
                     {
                        // bit field (uint connectionType : 3 of a class of a library header)
                        count_expr (bs->inner_expr);
                        gen (bs->inner_expr, rax, ALL_REGS);
                        store_bits (e, rax, f);
                     }
                     else
                        init_local (e, f->item_type, it);
                     it = it->next;
                  }
      }
      else if (list->first != nullptr)
         init_local (m, type, list->first);   // int x = { 5 };
      return;
   }
   CmmInitSimple * s = init->toInitSimple ();
   if (s == nullptr) return;
   CmmExpr * e = s->inner_expr;
   // a value that is not an object for a member that is a structure or an array (C: the braces
   // left out - struct SliceAndPower stack [64] = {0}; of obj_list.c of Kuroko, the member begin
   // is a structure): the first member (element) inside takes the value
   if (cmm_c_source () &&
       e != nullptr && e->kind != stringValue && e->item_type != nullptr &&
       class_of_type (e->item_type) == nullptr && ! is_array_type (e->item_type))
   {
      if (is_array_type (type))
      {
         init_local (m, elem_type (type), init);
         return;
      }
      if (CmmClass * cls = complete_class (class_of_type (type)))
         if (! is_pointer_type (type) && cls->members != nullptr)
         {
            for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
               if (CmmSimpleDecl * f = item->toSimpleDecl ())
                  if (is_field (f))
                  {
                     Memory fm = m; fm.offset += field_offset (f);
                     init_local (fm, f->item_type, init);
                     return;
                  }
         }
   }
   count_expr (e);
   if (! is_array_type (type) && class_of_type (type) != nullptr)
   {
      // Op a [] = { mk (5), x };  prvek struktura: kopie objektu (hodnota vyrazu je adresa)
      gen (e, rcx, ALL_REGS);
      a_lea (rdx, m);
      copy_object (rdx, rcx, value_size (type), rax);
      return;
   }
   else
   {
      gen (e, rax, ALL_REGS);
      convert (rax, e->item_type, type);
      add_base_adj (rax, second_base_adj_expr (type, e));
   }
   store (m, rax, type);
}

/* lokalni pole inicializovane retezcem: nulovat cele pole, pak zkopirovat bajty retezce */
void AsmModule::init_local_string (Memory m, CmmType * type, CmmStringValue * sv, long size)
{
   string bytes = string_literal_bytes (sv);
   CmmType * et = elem_type (type);
   zero_mem (m, size);
   for (int i = 0; i < (int) bytes.length () && i < size; i++)
   {
      Memory e = m; e.offset += i;
      a_mov_ri (rax, (unsigned char) bytes [i]);
      store (e, rax, et);
   }
}

/* return expr; (cleanup: CmmReturnCleanStat - the value is computed, then the lowered
   variables are destroyed, then the remaining destructors) */
void AsmModule::code_return (CmmExpr * expr, CmmItemSect * cleanup)
{
   if (expr != nullptr && cpp_return (expr, cleanup))
   {
      // objekt tridy C++ (instr-asm-cpp.inc): vysledek v rax
   }
   else if (expr != nullptr)
   {
      if (cur_ref)
      {
         // T & f (): adresa
         count_expr (expr);
         gen_addr (expr, rax, ALL_REGS);
      }
      else if (is_value_type (cur_result))
      {
         // vysledek objekt: kopie do mista volajiciho (ret_var), adresa v rax;
         // vysledek volani (docasny spravovany objekt) se presune
         if (nrvo_decl != nullptr)
         {
            // return r; with the local object that is made in the place of the result
            // (src_result_var): nothing to copy, the other variables are destroyed
            if (moved_result_decl (expr) != nrvo_decl || ! nrvo_made || ret_var == nullptr)
               fail ("Internal error: a return that does not give the variable " + nrvo_decl->item_name + " made in the place of the result (asm)");
            if (cleanup != nullptr) run_cleanup (cleanup);   // CmmReturnCleanStat (lower-lifetime.cc), without the variable
            Memory nm = var_mem (ret_var);
            a_load (rax, nm);
            a_jmp (ret_label);
            return;
         }
         count_expr (expr);
         int live = cpp_full_begin ();
         gen (expr, rax, ALL_REGS);   // adresa zdroje
         a_mov_rr (r12, rax);
         Memory rm = var_mem (ret_var);
         a_load (rbx, rm);
         if (moves_bytes (cur_result) && (moved_result_decl (expr) != nullptr || (moves_from (expr) && value_is_managed (cur_result))))
         {
            // (return T (a): the hidden variable is the result - moved, not destroyed)
            move_value (rbx, r12, cur_result, rax);
            unlive_slot (expr);
         }
         else
         {
            copy_value (rbx, r12, cur_result, rax);
            // (return T (a) of a class that is not moved as bytes: the hidden variable is
            //  copied, and destroyed here - the lifetime took it for moved)
            if (CmmSimpleDecl * md = moved_result_decl (expr))
            {
               a_push (rbx); depth ++;
               destroy_local (md);
               a_pop (rbx); depth --;
            }
         }
         a_mov_rr (rax, rbx);
         cpp_full_end (live, true);
      }
      else
      {
         if (CmmExpr * ov = cpp_object_value (expr, cur_result)) expr = ov;   // return atomicPointer;
         code_expr (expr);
         convert (rax, expr->item_type, cur_result);
         add_base_adj (rax, second_base_adj_expr (cur_result, expr));   // return new D; for I *
         if (flags_result && ret_var != nullptr)
         {
            // QFlags <E> of Qt 4: the int goes to the place of the caller, its address is returned
            Memory rm = var_mem (ret_var);
            a_load (rbx, rm);
            Memory tm = mem_reg (rbx);
            store (tm, rax, cur_result);
            a_mov_rr (rax, rbx);
         }
      }
   }
   if (cleanup != nullptr && cleanup->first != nullptr)
   {
      // CmmReturnCleanStat (lower-lifetime.cc): vysledek v r13 (callee-saved, destruktory
      // poli pouzivaji rbx a r12), spravovane promenne, vysledek zpet do rax
      a_mov_rr (r13, rax);
      run_cleanup (cleanup);
      a_mov_rr (rax, r13);
   }
   a_jmp (ret_label);
}

void AsmModule::code_stat (CmmItem * stat)
{
   if (stat == nullptr) return;
   CmmKind kind = stat->kind;

   if (CmmCompoundStat * s = stat->toCompoundStat ())
   {
      // lokalni promenne bloku rusi CmmDestroyStat (lower-lifetime.cc)
      for (CmmItem * item = s->body->first; item != nullptr; item = item->next)
         code_stat (item);
   }
   else if (CmmSimpleStat * s = stat->toSimpleStat ())
   {
      code_expr (s->inner_expr);
   }
   else if (CmmSimpleDecl * d = stat->toSimpleDecl ())
   {
      int live = cpp_full_begin ();   // nepresunute vysledky volani (objekty C--) - cm_drop
      code_local (d);
      local_end (d, live);
      if (d->continue_block != nullptr)
         for (CmmItem * item = d->continue_block->first; item != nullptr; item = item->next)
            if (CmmSimpleDecl * d2 = item->toSimpleDecl ())
            {
               live = cpp_full_begin ();
               code_local (d2);
               local_end (d2, live);
            }
   }
   else if (CmmDestroyStat * s = stat->toDestroyStat ())
   {
      if (s->var != nullptr) destroy_local (s->var);
   }
   else if (CmmTempInitStat * t = stat->toTempInitStat ())
   {
      // c ? A : B (lower_cond_temps): skryta promenna dostane hodnotu vetve (T cm_qN = A;)
      int live = cpp_full_begin ();
      for (int i = 0; i < t->from->construction_list.size (); i++)
         count_expr (t->from->construction_list.get (i));   // from neni ve strome
      if (simple_init (t->from) != nullptr) count_expr (simple_init (t->from));
      AsmVar ev = * var_of (t->var);
      if (t->elem > 0) ev.disp += (t->elem - 1) * type_size (t->from->item_type);   // prvek pole
      ev.is_array = false;
      local_value (t->from, & ev);
      cpp_full_end_desc (live);
   }
   else if (CmmReturnStat * s = stat->toReturnStat ())
      code_return (s->return_expr, nullptr);
   else if (CmmReturnCleanStat * s = stat->toReturnCleanStat ())
      code_return (s->return_expr, s->cleanup);
   else if (CmmIfStat * s = stat->toIfStat ())
   {
      int else_label = new_label (), end = new_label ();
      code_cond (s->cond, false, else_label);
      code_stat (s->then_stat);
      if (s->else_stat != nullptr)
      {
         a_jmp (end);
         a_bind (else_label);
         code_stat (s->else_stat);
         a_bind (end);
      }
      else a_bind (else_label);
   }
   else if (CmmWhileStat * s = stat->toWhileStat ())
   {
      int begin = new_label (), end = new_label ();
      a_bind (begin);
      code_cond (s->cond, false, end);
      loop_body (s->body, end, begin);
      a_jmp (begin);
      a_bind (end);
   }
   else if (CmmDoStat * s = stat->toDoStat ())
   {
      int begin = new_label (), cont = new_label (), end = new_label ();
      a_bind (begin);
      loop_body (s->body, end, cont);
      a_bind (cont);
      code_cond (s->cond_expr, true, begin);
      a_bind (end);
   }
   else if (CmmForStat * s = stat->toForStat ())
   {
      // for (T x : s) is an index loop since lower-lifetime.cc (docs/refactoring.md R4)
      int begin = new_label (), cont = new_label (), end = new_label ();
      // promenna s destruktorem z inicializace: lower-lifetime.cc ji presune pred cyklus (hoist_for)
      if (s->from_expr != nullptr) code_stat (s->from_expr);
      a_bind (begin);
      if (s->cond_expr != nullptr) { count_expr (s->cond_expr); gen_cond (s->cond_expr, false, end, ALL_REGS); }
      loop_body (s->body, end, cont);
      a_bind (cont);
      if (s->step_expr != nullptr)
         code_expr (s->step_expr);
      a_jmp (begin);
      a_bind (end);
   }
   else if (CmmSwitchStat * s = stat->toSwitchStat ())
   {
      code_switch (s);
   }
   else if (kind == breakStat)
   {
      if (break_labels.size () == 0) fail ("break outside of loop");
      a_jmp (break_labels.last ());
   }
   else if (kind == continueStat)
   {
      if (continue_labels.size () == 0) fail ("continue outside of loop");
      a_jmp (continue_labels.last ());
   }
   else if (kind == emptyStat)
   {
   }
   else if (CmmLabelStat * s = stat->toLabelStat ())
   {
      a_bind (goto_label (get_simple_name (s->inner_expr)));   // again:
   }
   else if (CmmGotoStat * s = stat->toGotoStat ())
   {
      a_jmp (goto_label (s->goto_lab));
   }
   else if (stat->toEnum () != nullptr)
   {
      // lokalni vycet - jen hodnoty (polozky navazal comp.cc)
   }
   else if (kind == typedefDecl)
   {
   }
   else if (kind == classDecl)
   {
      // local class or union without methods - only its layout is used
   }
   else if (kind == tryStat && cmm_lib_main != "" && stat->toTryStat () != nullptr && stat->toTryStat ()->body != nullptr)
   {
      // --lib-headers: try { A } catch (...) { B } in a function of a header (QT_TRY of QList <T>) is
      // the block A, as in the source itself (exc_strip) and in a Qt built without exceptions
      // (QT_TRY is if (true), QT_CATCH else): an exception of C++ passes through the code of cmm
      // without its handlers
      code_stat (stat->toTryStat ()->body);
   }
   else if (kind == usingDecl && cmm_lib_main != "")
   {
      // using std::swap; in a function of a header (qSwap <T>): the names were found by the parser
   }
   else if ((kind == caseStat || kind == defaultStat) && nested_case_labels.contains (stat))
   {
      // case in a statement of the body of a switch (switch_labels)
      a_bind (nested_case_labels.get (stat));
   }
   else
   {
      fail ("Unsupported statement: " + kind_to_str (kind));
   }
}

/* telo cyklu; destruktory pred break / continue jsou CmmDestroyStat (lower-lifetime.cc) */
void AsmModule::loop_body (CmmItem * body, int brk, int cont)
{
   break_labels.push (brk);
   continue_labels.push (cont);
   code_stat (body);
   break_labels.pop ();
   continue_labels.pop ();
}

/* case and default inside a statement of the body of a switch - Duff's device (qt_memfill of
   Qt 4): switch (n) { case 0: do { * p ++ = v; case 7: * p ++ = v; ... } while (-- k > 0); }
   The comparisons are made with the others, the labels are bound where the statements are
   (code_stat). The bodies of nested switches have their own labels. */
void AsmModule::switch_labels (CmmItem * stat, Dictionary <CmmItem *, int> & labels, int & default_label)
{
   if (stat == nullptr) return;
   if (CmmCaseStat * c = stat->toCaseStat ())
   {
      long long v;
      if (! const_value (c->case_expr, v)) fail ("case value must be constant");
      int l = new_label ();
      labels.store (stat, l);
      case_compare (c, v, l);
   }
   else if (stat->kind == defaultStat)
   {
      int l = new_label ();
      labels.store (stat, l);
      default_label = l;
   }
   else if (CmmCompoundStat * s = stat->toCompoundStat ())
   {
      if (s->body != nullptr)
         for (CmmItem * item = s->body->first; item != nullptr; item = item->next)
            switch_labels (item, labels, default_label);
   }
   else if (CmmIfStat * s = stat->toIfStat ())
   {
      switch_labels (s->then_stat, labels, default_label);
      switch_labels (s->else_stat, labels, default_label);
   }
   else if (CmmWhileStat * s = stat->toWhileStat ()) switch_labels (s->body, labels, default_label);
   else if (CmmDoStat * s = stat->toDoStat ()) switch_labels (s->body, labels, default_label);
   else if (CmmForStat * s = stat->toForStat ()) switch_labels (s->body, labels, default_label);
}

/* the comparison of the value of the switch (rax) with a case: one value, or the range
   case low ... high: of GNU */
void AsmModule::case_compare (CmmCaseStat * c, long long v, int label)
{
   if (c->case_high == nullptr)
   {
      a_op_ri (OP_CMP, rax, v);
      a_jcc (C_E, label);
      return;
   }
   long long high;
   if (! const_value (c->case_high, high)) fail ("case value must be constant");
   int skip = new_label ();
   a_op_ri (OP_CMP, rax, v);
   a_jcc (C_L, skip);
   a_op_ri (OP_CMP, rax, high);
   a_jcc (C_LE, label);
   a_bind (skip);
}

/* switch: porovnani s konstantami case, telo s navestimi */
void AsmModule::code_switch (CmmSwitchStat * s)
{
   CmmExpr * e = cond_expr (s->cond);
   if (e == nullptr) fail ("Unsupported switch");
   CmmCompoundStat * body = s->body->toCompoundStat ();
   if (body == nullptr) fail ("Unsupported switch body");
   code_expr (e);
   int end = new_label ();
   int default_label = end;
   Dictionary <CmmItem *, int> labels;
   for (CmmItem * item = body->body->first; item != nullptr; item = item->next)
   {
      if (CmmCaseStat * c = item->toCaseStat ())
      {
         long long v;
         if (! const_value (c->case_expr, v)) fail ("case value must be constant");
         int l = new_label ();
         labels.store (item, l);
         case_compare (c, v, l);
      }
      else if (item->kind == defaultStat)
      {
         int l = new_label ();
         labels.store (item, l);
         default_label = l;
      }
      else switch_labels (item, nested_case_labels, default_label);
   }
   a_jmp (default_label);
   break_labels.push (end);
   for (CmmItem * item = body->body->first; item != nullptr; item = item->next)
   {
      if (labels.contains (item)) a_bind (labels.get (item));
      else code_stat (item);
   }
   break_labels.pop ();
   a_bind (end);
}

/* ======================================================================

   Funkce

   ====================================================================== */

/* a local array whose size is not a constant (C99: char * args [argc + 1];) - its place is taken
   from the stack when the declaration is reached (local_value), the variable holds its address
   as a parameter T a [] does. The place is given back at the end of the function. */
bool AsmModule::vla_decl (CmmSimpleDecl * decl)
{
   if (cmm_lib_main == "" || decl == nullptr || decl->item_type == nullptr || is_ref_decl (decl)) return false;
   CmmArrayDeclarator * a = decl->item_type->toArrayDeclarator ();
   long long n = 0;
   return a != nullptr && a->lim != nullptr && ! const_value (a->lim, n);
}

/* a source of C (--lib-headers, the main file is a .c): a parameter and a result of the type
   float of every function are passed in single precision, as the ABI of C says - the functions
   of the source are called by code of other compilers too. (In a register a float is kept as
   a double; a source of C++ keeps the double between its own functions.) */
bool AsmModule::c_float_abi ()
{
   return cmm_c_source ();
}

void AsmModule::alloc_local (CmmSimpleDecl * decl, long & offset)
{
   AsmVar * v = new AsmVar;
   if (vla_decl (decl))
   {
      v->is_ref = false;
      v->is_array = false;
      offset -= 8;
      v->offset = offset;
      decl->addr = v;
      return;
   }
   v->is_ref = is_ref_decl (decl) || decl == nrvo_decl;   // (nrvo_decl: the variable holds the address of the place of the result)
   v->is_array = is_array_type (decl->item_type) && ! v->is_ref;
   if (! v->is_ref && global_align (decl) > 8)
      fail ("Local variable " + decl->item_name + " with an alignment over 8 bytes (__attribute__ ((aligned))) is not supported");
   long size = v->is_ref ? 8 : decl_size (decl);
   size = (size + 7) / 8 * 8;
   offset -= size;
   v->offset = offset;
   decl->addr = v;
}

/* the calls __cm_literal_array (...) in the body of a function */
class LiteralCalls : public TreeIfc
{
public:
   Sequence <CmmCallExpr *> found;
   void add (string name, CmmBasic * value) override { visit (value); }
   void visit (CmmBasic * b)
   {
      if (b == nullptr) return;
      b->subitems (this);
      if (CmmCallExpr * c = b->toCallExpr ())
         if (c->left != nullptr && c->left->kind == simpleName && c->left->item_decl == nullptr && c->param_list != nullptr &&
             c->param_list->first != nullptr && get_simple_name (c->left) == "__cm_literal_array")
            found.add (c);
   }
};

/* the size of an element of ( T [] ) { ... }: the first argument of the call is (T) 0 */
long AsmModule::literal_elem (CmmCallExpr * call)
{
   CmmExpr * first = call->param_list->first->toExpr ();
   CmmCastExpr * ce = first != nullptr ? first->toCastExpr () : nullptr;
   CmmSubexprExpr * sub = ce != nullptr && ce->left != nullptr ? ce->left->toSubexprExpr () : nullptr;
   if (sub == nullptr || sub->param == nullptr) fail ("Compound literal: the type of the array is not known");
   if (sub->ptr != nullptr && sub->ptr->first != nullptr) return 8;   // ( T * [] ) { ... }
   CmmType * t = spec_type (sub->param);
   if (t == nullptr || is_real_type (t)) fail ("Compound literal: the type of the element is not supported");
   long size = type_size (t);
   if (size != 1 && size != 2 && size != 4 && size != 8) fail ("Compound literal: an array of objects is not supported");
   return size;
}

void AsmModule::scan_locals (CmmItem * stat, long & offset, long & min_offset)
{
   if (stat == nullptr) return;
   if (CmmCompoundStat * s = stat->toCompoundStat ())
   {
      long save = offset;
      for (CmmItem * item = s->body->first; item != nullptr; item = item->next)
         scan_locals (item, offset, min_offset);
      offset = save; // promenne bloku - misto se znovu pouzije
   }
   else if (stat->toClass () != nullptr || (stat->toSimpleDecl () != nullptr && stat->toSimpleDecl ()->item_name == "" &&
                                            stat->toSimpleDecl ()->type_spec != nullptr && stat->toSimpleDecl ()->type_spec->toClass () != nullptr))
   {
      // --lib-headers: a local anonymous union (union { QHashData * d; Node * e; }; of qhash.cpp):
      // its members are local variables at the same place
      CmmClass * lc = stat->toClass () != nullptr ? stat->toClass () : stat->toSimpleDecl ()->type_spec->toClass ();
      bool lone = false;   // (the parser entered its members as local variables)
      if (cmm_lib_main != "" && lc->item_name == "" && lc->members != nullptr)
         for (CmmItem * item = lc->members->first; item != nullptr; item = item->next)
            if (cm_local_union_members.contains (item->toDecl ())) lone = true;
      if (lone)
      {
         long size = 0;
         for (CmmItem * item = lc->members->first; item != nullptr; item = item->next)
            if (CmmSimpleDecl * m = item->toSimpleDecl ())
               if (m->item_name != "" && ! m->is_function && ! is_func_decl (m))
               {
                  long ms = is_ref_decl (m) ? 8 : decl_size (m);
                  if (ms > size) size = ms;
               }
         size = (size + 7) / 8 * 8;
         offset -= size;
         for (CmmItem * item = lc->members->first; item != nullptr; item = item->next)
            if (CmmSimpleDecl * m = item->toSimpleDecl ())
               if (m->item_name != "" && ! m->is_function && ! is_func_decl (m))
               {
                  AsmVar * v = new AsmVar;
                  v->is_ref = false;
                  v->is_array = is_array_type (m->item_type);
                  v->offset = offset;
                  m->addr = v;
               }
      }
   }
   else if (CmmSimpleDecl * d = stat->toSimpleDecl ())
   {
      if (nested_funcs.contains (d)) return;   // (a function defined here: not a variable)
      if (is_static_decl (d)) { global_variable (d, true); return; }
      alloc_local (d, offset);
      if (d->continue_block != nullptr)
         for (CmmItem * item = d->continue_block->first; item != nullptr; item = item->next)
            if (CmmSimpleDecl * d2 = item->toSimpleDecl ())
               alloc_local (d2, offset);
   }
   else if (CmmIfStat * s = stat->toIfStat ())
   {
      long save = offset;
      scan_locals (s->then_stat, offset, min_offset);
      scan_locals (s->else_stat, offset, min_offset);
      if (offset < min_offset) min_offset = offset;
      offset = save;
   }
   else if (CmmWhileStat * s = stat->toWhileStat ())
   {
      long save = offset;
      scan_locals (s->body, offset, min_offset);
      if (offset < min_offset) min_offset = offset;
      offset = save;
   }
   else if (CmmDoStat * s = stat->toDoStat ()) scan_locals (s->body, offset, min_offset);
   else if (CmmTryStat * s = stat->toTryStat ()) scan_locals (s->body, offset, min_offset);   // (--lib-headers: the block alone)
   else if (CmmSwitchStat * s = stat->toSwitchStat ())
   {
      long save = offset;
      scan_locals (s->body, offset, min_offset);
      if (offset < min_offset) min_offset = offset;
      offset = save;
   }
   else if (CmmForStat * s = stat->toForStat ())
   {
      long save = offset;
      scan_locals (s->from_expr, offset, min_offset);
      scan_locals (s->body, offset, min_offset);
      if (offset < min_offset) min_offset = offset;
      offset = save;
   }
   if (offset < min_offset) min_offset = offset;
}

/* The returns of a function with a result of a class of C++: var is the local variable that
   every one of them gives (return s; marked by the lifetime, moved_result_decl), ok is false
   when they differ or one gives another value. Such a variable is made in the place of the
   result (the named return value optimization): no copy at the return. */
void AsmModule::nrvo_scan (CmmItem * stat, CmmSimpleDecl * & var, bool & ok)
{
   if (stat == nullptr || ! ok) return;
   CmmExpr * value = nullptr;
   bool ret = false;
   if (CmmReturnStat * s = stat->toReturnStat ()) { ret = true; value = s->return_expr; }
   else if (CmmReturnCleanStat * s = stat->toReturnCleanStat ()) { ret = true; value = s->return_expr; }
   if (ret)
   {
      CmmSimpleDecl * d = value != nullptr ? moved_result_decl (value) : nullptr;
      CmmClass * dc = d != nullptr ? class_of_type (d->item_type) : nullptr;
      if (d == nullptr || d->moved_result || dc == nullptr || (! is_cpp_class (dc) && moves_bytes (d->item_type)) || is_static_decl (d) || is_ref_decl (d) ||
          is_pointer_type (d->item_type) || is_array_type (d->item_type) || d->item_name.substr (0, 3) == "cm_" ||
          (d->init != nullptr && d->init->value != nullptr && d->init->value->toInitList () != nullptr) ||
          (var != nullptr && var != d))
         ok = false;
      else var = d;
      return;
   }
   if (CmmCompoundStat * s = stat->toCompoundStat ())
   {
      if (s->body != nullptr)
         for (CmmItem * item = s->body->first; item != nullptr; item = item->next)
            nrvo_scan (item, var, ok);
   }
   else if (CmmSimpleDecl * d = stat->toSimpleDecl ())
   {
      if (d->elem_init != nullptr)
         for (CmmItem * item = d->elem_init->first; item != nullptr; item = item->next)
            nrvo_scan (item, var, ok);
   }
   else if (CmmIfStat * s = stat->toIfStat ()) { nrvo_scan (s->then_stat, var, ok); nrvo_scan (s->else_stat, var, ok); }
   else if (CmmWhileStat * s = stat->toWhileStat ()) nrvo_scan (s->body, var, ok);
   else if (CmmDoStat * s = stat->toDoStat ()) nrvo_scan (s->body, var, ok);
   else if (CmmTryStat * s = stat->toTryStat ()) nrvo_scan (s->body, var, ok);
   else if (CmmSwitchStat * s = stat->toSwitchStat ()) nrvo_scan (s->body, var, ok);
   else if (CmmForStat * s = stat->toForStat ()) { nrvo_scan (s->from_expr, var, ok); nrvo_scan (s->body, var, ok); }
}

/* prolog: push rbp, ramec, callee-saved registry (rsp = rbp - frame - 40) */
int AsmModule::goto_label (string name)
{
   if (! goto_labels.contains (name)) goto_labels.store (name, new_label ());
   return goto_labels.get (name);
}

/* promenna z jineho souboru: extern int x; nebo z nahradni hlavicky (stdout, stderr) -
   adresa pres a_lea_extern (nasm: GOT, asm64 a asmjit: dlsym) */
bool AsmModule::is_extern_var (CmmDecl * decl)
{
   CmmSimpleDecl * d = convSimpleDecl (decl);
   if (d == nullptr || d->is_function || is_func_decl (d) || is_field (decl) || is_static_field (decl)) return false;
   if (var_of (decl) != nullptr) return false;
   // (--lib-headers: a variable declared in a header - extern QScreen * qt_screen;)
   // (a static const variable of a header with a value is a constant: gen)
   if (cmm_lib_main != "" && cmm_lib_file (d->src_file) && member_class (d) == nullptr && ! lib_data_here (d)) return true;
   return extern_vars.contains (d) || from_system (d);
}

/* a variable of a header (or of a source included by the main file) whose data this unit makes
   when it is used: with a simple value, a table (static const int T [] = { ... };), a static
   variable with a value in braces (static const union { unsigned char c [8]; double d; }
   qt_be_inf_bytes = { { 0x7f, 0xf0, ... } }; of qnumeric_p.h - no other unit has its symbol) */
bool AsmModule::lib_data_here (CmmSimpleDecl * d)
{
   if (pic_vars.contains (d)) return false;   // --pic: a variable of this unit used through the GOT
   if (simple_init (d) != nullptr) return true;
   if (d->init == nullptr || d->init->value == nullptr) return false;
   // (a source of C: a variable of a header with a value in braces is defined there - struct
   //  { ... } yutani_options = { .nested = 0, ... }; of toaru/yutani-server.h)
   if (cmm_c_source ()) return true;
   return is_array_type (d->item_type) || is_static_decl (d);
}

/* the variable of a global object of this unit: --pic keeps it out of var_of (its users take
   its address from the GOT) - the constructors of the unit address its data by its label */
AsmVar * AsmModule::own_var (CmmSimpleDecl * d)
{
   AsmVar * v = var_of (d);
   if (v == nullptr && pic_vars.contains (d)) v = pic_vars.get (d);
   return v;
}

void AsmModule::func_prologue (int label, string name)
{
   goto_labels.clear ();
   cur_func_name = name;
   a_func_begin (label, name);
   if (frame_sret) a_func_sret (frame_stack_args);   // (before the first step: ARM64 moves the registers of the arguments)
   frame_sret = false;
   a_push (rbp);
   a_mov_rr (rbp, rsp);
   if (frame_size > 0) a_op_ri (OP_SUB, rsp, frame_size);
   a_push (rbx);
   a_push (r12);
   a_push (r13);
   a_push (r14);
   a_push (r15);
   depth = 5; // rsp = rbp - frame - 40: pri volani zarovnat
}

void AsmModule::func_epilogue ()
{
   // objects taken by value: their bytes back to the temporaries of the caller (frame_of)
   for (int q = 0; q < inplace_params.size (); q ++)
   {
      CmmSimpleDecl * p = inplace_params.get (q);
      Memory sm = mem_reg (rbp);
      sm.offset = inplace_slot.get (q);
      sm.size = 8;
      a_load (rdi, sm);
      Memory pm = var_mem (var_of (p));
      a_lea (rsi, pm);
      copy_object (rdi, rsi, class_size (class_of_type (p->item_type)), r11);
   }
   inplace_params.clear ();
   inplace_slot.clear ();
   if (cur_result != nullptr && is_real_type (cur_result))
   {
      a_movq_xr (0, rax);   // vysledek double v xmm0
      if (c_float_abi () && is_float_type (cur_result)) a_cvt_x (false, 0);   // (a float: single precision)
   }
   Memory m = mem_reg (rbp);
   m.offset = - (frame_size + 40);
   a_lea (rsp, m);
   a_pop (r15);
   a_pop (r14);
   a_pop (r13);
   a_pop (r12);
   a_pop (rbx);
   a_leave ();
   a_ret ();
}

/* ramec: this ([rbp - 8]), parametry, lokalni promenne; vraci velikost ramce */
long AsmModule::frame_of (CmmSimpleDecl * pdecl, CmmItem * body, bool with_this, Sequence <CmmSimpleDecl *> & params,
                          CmmClass * ctor_cls, CmmCtorInitializer * ctor_init)
{
   long offset = 0;
   this_var = nullptr;
   ret_var = nullptr;
   ret_slots.clear ();
   flags_result = cpp_flags_result (pdecl);
   frame_sret = returns_object (pdecl) || flags_result;
   nrvo_decl = nullptr;
   nrvo_made = false;
   if (returns_object (pdecl) || flags_result)
   {
      // adresa mista pro vysledek (skryty prvni parametr)
      ret_var = new AsmVar;
      offset -= 8;
      ret_var->offset = offset;
      // std::string f () { std::string s; ...; return s; } - every return gives the same local
      // object of the class of the result: it is made in the place of the result
      CmmClass * rc = complete_class (class_of_type (result_type (pdecl)));
      // (also of a class of the source with members of classes of C++, which is not moved as
      //  bytes: struct Rec { std::string s; }; Rec f () { Rec r; ...; return r; })
      if (! flags_result && cmm_sw.named_cpp_return && rc != nullptr && (is_cpp_class (rc) || ! moves_bytes (result_type (pdecl))))
      {
         CmmSimpleDecl * var = nullptr;
         bool ok = true;
         nrvo_scan (body, var, ok);
         if (ok && var != nullptr && complete_class (class_of_type (var->item_type)) == rc) nrvo_decl = var;
      }
   }
   if (with_this)
   {
      this_var = new AsmVar;
      offset -= 8;
      this_var->offset = offset;
   }
   // parametry: cela cisla a ukazatele rdi, rsi, ... (6), double xmm0 .. xmm7, dalsi na zasobniku
   param_src.clear ();
   abi_obj_param.clear ();
   abi_obj_part.clear ();
   abi_obj_reg.clear ();
   int ngp = (ret_var != nullptr ? 1 : 0) + (with_this ? 1 : 0), nxmm = 0, nstack = 0;
   CmmItemSect * plist = params_of (pdecl);
   if (plist != nullptr)
      for (CmmItem * p = plist->first; p != nullptr; p = p->next)
         if (CmmSimpleDecl * s = p->toSimpleDecl ())
         {
            if (is_void_param (s)) continue; // f (void)
            if (s->item_name == "")
            {
               // a parameter without a name (void qt_format_text (..., int tabstops, int *, int
               // tabarraylen, QPainter * painter) { } of qpainter.cpp) has no variable, but it
               // takes its register or its place on the stack: the next ones are behind it
               bool uref = is_ref_decl (s);
               CmmClass * uc = cpp_abi_params && ! uref ? class_of_type (s->item_type) : nullptr;
               if (uc != nullptr && is_cpp_class (uc) && ! cpp_nontrivial (uc))
               {
                  int uk [2];
                  int ub = cpp_classify (uc, uk);
                  int ugp = 0, ux = 0;
                  for (int k = 0; k < ub; k ++) { if (uk [k] == 1) ux ++; else ugp ++; }
                  if (ub > 0 && ngp + ugp <= 6 && nxmm + ux <= 8) { ngp += ugp; nxmm += ux; }
                  else nstack += (int) (cpp_class_bytes (complete_class (uc)) / 8);
                  continue;
               }
               bool ureal = is_real_type (s->item_type) && ! uref;
               if (ureal ? nxmm < 8 : ngp < 6) { if (ureal) nxmm ++; else ngp ++; }
               else nstack ++;
               continue;
            }
            bool ref = is_ref_decl (s);
            // method of a library class: a trivial object by value comes in registers (eightbytes
            // by their kinds) or, larger than 16 bytes or without free registers, on the stack
            CmmClass * vc = cpp_abi_params && ! ref ? class_of_type (s->item_type) : nullptr;
            if (vc != nullptr && is_cpp_class (vc) && ! cpp_nontrivial (vc))
            {
               int ek [2];
               int nb = cpp_classify (vc, ek);
               int need_gp = 0, need_x = 0;
               for (int k = 0; k < nb; k ++) { if (ek [k] == 1) need_x ++; else need_gp ++; }
               if (nb > 0 && ngp + need_gp <= 6 && nxmm + need_x <= 8)
               {
                  alloc_local (s, offset);
                  for (int k = 0; k < nb; k ++)
                  {
                     abi_obj_param.add (s);
                     abi_obj_part.add (k);
                     abi_obj_reg.add (ek [k] == 1 ? 100 + nxmm ++ : ngp ++);
                  }
               }
               else
               {
                  AsmVar * v = new AsmVar;   // the object itself is in the frame of the caller
                  v->offset = 16 + 8 * nstack;
                  s->addr = v;
                  nstack += (int) (cpp_class_bytes (complete_class (vc)) / 8);
               }
               params.add (s);
               param_src.add (-1);
               continue;
            }
            bool real = is_real_type (s->item_type) && ! ref;
            int src;
            if (real ? nxmm < 8 : ngp < 6) src = real ? 100 + nxmm ++ : ngp ++;
            else src = -1;
            if (src < 0)
            {
               // parametr na zasobniku volajiciho: [rbp + 16 + 8 k]
               int at = 16 + 8 * nstack ++;
               if (is_value_type (s->item_type) && ! ref)
               {
                  // objekt hodnotou: na zasobniku adresa originalu (jako v registru),
                  // vlastni kopie v ramci (store_params)
                  alloc_local (s, offset);
                  src = -at;
               }
               else
               {
                  AsmVar * v = new AsmVar;
                  v->is_ref = ref;
                  v->offset = at;
                  s->addr = v;
               }
            }
            else if (is_array_type (s->item_type) && ! ref)
            {
               // int a [] - ukazatel
               AsmVar * v = new AsmVar;
               offset -= 8;
               v->offset = offset;
               s->addr = v;
            }
            else
               alloc_local (s, offset);
            params.add (s);
            param_src.add (src);
         }
   frame_stack_args = nstack;   // (a_func_sret)
   // a function with ... : the place for the registers of the arguments and for its va_list
   va_save_off = 0;
   if (pdecl != nullptr && ov_has_dots (pdecl))
   {
      offset -= 176;
      va_save_off = offset;
      offset -= 32;   // (24 bytes of System V x86-64, 32 of AAPCS64)
      va_struct_off = offset;
      va_gp = ngp;
      va_fp = nxmm;
      va_stack = nstack;
   }
   // void repaintDecoration (QRegion r, bool post) { r &= ...; } - the parameter is the temporary
   // that the caller made by the copy constructor and destroys after the call. The callee moved
   // its bytes to the frame and changed the copy: the caller then destroyed the old state (a
   // QString or QRegion shared with the variable of the caller lost its data). The bytes are
   // moved back before the return (func_epilogue).
   inplace_params.clear ();
   inplace_slot.clear ();
   if (cmm_lib_main != "")
      for (int i = 0; i < params.size (); i ++)
      {
         CmmSimpleDecl * s = params.get (i);
         CmmClass * pc = class_of_type (s->item_type);
         if (param_src [i] != -1 && is_value_type (s->item_type) && ! is_ref_decl (s) && pc != nullptr &&
             is_cpp_class (pc) && cpp_nontrivial (complete_class (pc)))
         {
            // the real libstdc++: the object stays where the caller made it - the variable of
            // the parameter holds its address, as a reference does. Moved to the frame as bytes,
            // a std::string with its text in its local buffer still pointed into the temporary
            // of the caller and took the bytes of the text for its capacity.
            if (cmm_imacros != "" && var_of (s) != nullptr && ! var_of (s)->global)
            {
               var_of (s)->is_ref = true;
               continue;
            }
            offset -= 8;
            inplace_params.add (s);
            inplace_slot.add (offset);
         }
      }
   long min_offset = offset;
   scan_locals (body, offset, min_offset);

   // mista pro vysledky volani vracejicich objekt (kazde volani sve)
   Sequence <CmmCallExpr *> calls;
   obj_calls_stat (body, calls);
   // the function that constructs the global objects (main, or the init function of a unit of
   // a library): calls in their values
   if (pdecl != nullptr && (pdecl->item_name == "main" || pdecl == unit_init_decl) && cmm_lib_main != "")
   {
      for (size_t i = 0; i < global_objects.size (); i++)
      {
         obj_calls_expr (simple_init (global_objects [i]), calls);
         for (int k = 0; k < global_objects [i]->construction_list.size (); k++)
            obj_calls_expr (global_objects [i]->construction_list.get (k), calls);
      }
      for (int i = 0; i < global_arrays.size (); i++)
         if (CmmInitList * list = global_arrays.get (i)->init->value->toInitList ())
            for (CmmInitItem * it = list->first; it != nullptr; it = it->next)
               if (CmmInitSimple * one = it->toInitSimple ()) obj_calls_expr (one->inner_expr, calls);
   }
   // konstruktor: argumenty v inicializatorech (: s (a + b)) a hodnoty polozek ve tride
   if (ctor_init != nullptr)
      for (CmmMemberInitializer * m = ctor_init->first; m != nullptr; m = m->next)
         if (m->params != nullptr)
            for (CmmItem * a = m->params->first; a != nullptr; a = a->next)
               obj_calls_expr (a->toExpr (), calls);
   if (ctor_cls != nullptr && ctor_cls->members != nullptr)
      for (CmmItem * item = ctor_cls->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * field = item->toSimpleDecl ())
            if (is_field (field))
            {
               obj_calls_expr (simple_init (field), calls);
               for (int i = 0; i < field->construction_list.size (); i++)
                  obj_calls_expr (field->construction_list.get (i), calls);
            }
   // ( T [] ) { a, b } of C99, the call __cm_literal_array ((T) 0, a, b) of comp.cc: the array has
   // its place in the frame of the function
   {
      LiteralCalls lc;
      lc.visit (body);
      for (int i = 0; i < lc.found.size (); i ++)
      {
         CmmCallExpr * c = lc.found.get (i);
         long n = 0;
         for (CmmItem * a = c->param_list->first; a != nullptr; a = a->next) n ++;
         long bytes = (n - 1) * literal_elem (c);
         min_offset -= (bytes + 15) / 8 * 8;
         literal_slots.store (c, min_offset);
      }
   }
   for (size_t i = 0; i < calls.size (); i++)
      if (! ret_slots.contains (calls [i]))
      {
         min_offset -= (value_size (result_type (called_decl (calls [i]))) + 7) / 8 * 8;
         ret_slots [calls [i]] = min_offset;
      }
   // docasne objekty trid C++ (instr-asm-cpp.inc); return: misto podle typu vysledku (cpp_return)
   cpp_stat_result = nullptr;
   if (pdecl != nullptr && ! returns_ref (pdecl))
   {
      CmmClass * rc = class_of_type (result_type (pdecl));
      if (rc != nullptr && is_cpp_class (rc)) cpp_stat_result = complete_class (rc);
   }
   cpp_temp_size = cpp_stat_bytes (body);
   if (pdecl != nullptr && (pdecl->item_name == "main" || pdecl == unit_init_decl))
   {
      for (size_t i = 0; i < global_objects.size (); i++)
         cpp_temp_size += cpp_stat_bytes (global_objects [i]);   // globalni objekty trid C++
      cpp_temp_size += global_arrays_bytes ();
   }
   // priznaky podminenych docasnych objektu nad nimi (konstruktor posouva cpp_temp_base niz)
   cpp_flag_size = 8 * cpp_cond_nodes (body, false);
   // a constructor: the temporaries of the initializers of the bases and of the members
   // (: QObject (* QSettingsPrivate::create (..., name ().isEmpty () ? a () : b (), ...)) of
   // qsettings.cpp; the values of the members written in the class, QTextStreamPrivate)
   if (cmm_lib_main != "")
   {
      if (ctor_init != nullptr)
         for (CmmMemberInitializer * m = ctor_init->first; m != nullptr; m = m->next)
            if (m->params != nullptr)
               for (CmmItem * a = m->params->first; a != nullptr; a = a->next)
               {
                  cpp_temp_size += cpp_stat_bytes (a);
                  cpp_flag_size += 8 * cpp_cond_nodes (a, false);
               }
      if (ctor_cls != nullptr && ctor_cls->members != nullptr)
         for (CmmItem * item = ctor_cls->members->first; item != nullptr; item = item->next)
            if (CmmSimpleDecl * field = item->toSimpleDecl ())
               if (is_field (field))
               {
                  if (CmmExpr * fi = simple_init (field))
                  {
                     cpp_temp_size += cpp_stat_bytes (fi);
                     cpp_flag_size += 8 * cpp_cond_nodes (fi, false);
                  }
                  for (int i = 0; i < field->construction_list.size (); i++)
                  {
                     cpp_temp_size += cpp_stat_bytes (field->construction_list.get (i));
                     cpp_flag_size += 8 * cpp_cond_nodes (field->construction_list.get (i), false);
                  }
                  // a member of a class of the library made by its default constructor: the values of
                  // its default arguments (ConverterState (ConversionFlags f = DefaultConversion) of
                  // QTextCodec, three members of QTextStreamPrivate) - 8 bytes for each of them
                  CmmClass * fc = class_of_type (field->item_type);
                  if (fc != nullptr && is_cpp_class (fc) && simple_init (field) == nullptr &&
                      field->construction_list.size () == 0 && ! is_pointer_type (field->item_type))
                     cpp_temp_size += 32;
                  // the same member with a value in the class (std::string lang = "x";): the
                  // temporaries of the constructor that takes the value
                  else if (fc != nullptr && is_cpp_class (fc) && ! is_pointer_type (field->item_type) && ! is_ref_decl (field))
                  {
                     Sequence <CmmExpr *> fargs;
                     bool found = false;
                     lib_field_args (nullptr, field, fargs, found);
                     if (found) cpp_temp_size += cpp_plan_temp_bytes (cpp_plan_ctor (complete_class (fc), fargs)) + 16;
                  }
               }
   }
   min_offset -= cpp_flag_size;
   cpp_flag_base = min_offset;
   cpp_flag_used = 0;
   cpp_cond_depth = 0;
   min_offset -= cpp_temp_size;
   cpp_temp_base = min_offset;
   cpp_temp_used = 0;
   cpp_live_off.clear ();
   cpp_live_cls.clear ();
   cpp_live_managed.clear ();
   cpp_live_flag.clear ();
   return (- min_offset + 15) / 16 * 16;
}

/* parametry z registru do promennych (this v rdi) */
void AsmModule::store_params (Sequence <CmmSimpleDecl *> & params, bool with_this)
{
   int k = 0;
   if (va_save_off != 0)
   {
      // a function with ... : all the registers of the arguments, for va_arg (the register save
      // area of the ABI: rdi .. r9 at 0 .. 40, xmm0 .. xmm7 at 48, 64, ... 160)
      for (int i = 0; i < 6; i ++)
      {
         Memory m = mem_reg (rbp);
         m.offset = va_save_off + 8 * i;
         m.size = 8;
         a_store (m, PARAM_REGS [i]);
      }
      for (int i = 0; i < 8; i ++)
      {
         a_movq_rx (r11, i);
         Memory m = mem_reg (rbp);
         m.offset = va_save_off + 48 + 16 * i;
         m.size = 8;
         a_store (m, r11);
      }
   }
   if (ret_var != nullptr)
   {
      Memory m = var_mem (ret_var);
      a_store (m, PARAM_REGS [k ++]);
   }
   if (with_this)
   {
      Memory m = var_mem (this_var);
      a_store (m, PARAM_REGS [k ++]);
   }
   for (int i = 0; i < params.size (); i++)
   {
      int src = param_src [i];
      if (src < 0) continue;   // na zasobniku (-1; objekt hodnotou -16 - 8 k: kopie nize)
      CmmSimpleDecl * p = params.get (i);
      Memory m = var_mem (var_of (p));
      if (src >= 100)
      {
         if (c_float_abi () && is_float_type (p->item_type)) a_cvt_x (true, src - 100);   // (the float of the ABI to a double)
         a_movq_rx (rax, src - 100);
         store (m, rax, p->item_type);   // double 8 bajtu, float 4 (cvtsd2ss)
      }
      else if (is_value_type (p->item_type) || is_ref_decl (p) || is_array_type (p->item_type))
         a_store (m, PARAM_REGS [src]);   // objekt hodnotou: zatim adresa originalu
      else if (cpp_abi_params && cpp_flags_param (p))
      {
         // QFlags <E> of Qt 4: the register holds the address of the int
         Memory fm = mem_reg (PARAM_REGS [src]);
         load (rax, fm, p->item_type);
         store (m, rax, p->item_type);
      }
      else
         store (m, PARAM_REGS [src], p->item_type);   // skalar: na typ parametru (bool, int) jako v C
   }
   // trivial objects by value in registers (method of a library class): their eightbytes
   for (int i = 0; i < abi_obj_param.size (); i ++)
   {
      Memory m = var_mem (var_of (abi_obj_param.get (i)));
      m.offset += 8 * abi_obj_part.get (i);
      m.size = 8;
      int r = abi_obj_reg.get (i);
      if (r >= 100) { a_movq_rx (rax, r - 100); a_store (m, rax); }
      else a_store (m, PARAM_REGS [r]);
   }
   // objekty hodnotou: vlastni kopie (az po ulozeni vsech parametru - volani)
   for (int i = 0; i < params.size (); i++)
   {
      CmmSimpleDecl * p = params.get (i);
      if (param_src [i] == -1 || ! is_value_type (p->item_type) || is_ref_decl (p)) continue;
      Memory m = var_mem (var_of (p));
      if (var_of (p)->is_ref)
      {
         // (the object in the place of the caller: the address from the stack of the caller;
         // one passed in a register is stored already)
         if (param_src [i] < 0)
         {
            Memory a = m;
            a.offset = - param_src [i];
            a.size = 8;
            a_load (r12, a);
            Memory pm = m; pm.size = 8;
            a_store (pm, r12);
         }
         continue;
      }
      if (param_src [i] < 0)
      {
         // objekt na zasobniku volajiciho: adresa originalu v [rbp + 16 + 8 k]
         Memory a = m;
         a.offset = - param_src [i];
         a.size = 8;
         a_load (r12, a);
      }
      else
         a_load (r12, m);
      for (int q = 0; q < inplace_params.size (); q ++)
         if (inplace_params.get (q) == p)
         {
            Memory sm = mem_reg (rbp);
            sm.offset = inplace_slot.get (q);
            sm.size = 8;
            a_store (sm, r12);   // the address of the temporary of the caller
         }
      a_lea (rbx, m);
      copy_value (rbx, r12, p->item_type, rax);
      // kopii rusi CmmDestroyStat na konci tela a pred return (lower-lifetime.cc, managed_param);
      // trida C++: kopii (docasny objekt) rusi volajici
   }
   cpp_zero_flags ();   // priznaky podminenych docasnych objektu C++
}

void AsmModule::code_function (CmmSimpleDecl * decl)
{
   Sequence <CmmSimpleDecl *> params;
   cpp_current_class = nullptr;
   // --lib-headers: a function too takes trivial objects by value as C++ does (int area (QSize s):
   // in registers) - its callers, of g++ and of cmm, pass them so
   cpp_abi_params = cmm_lib_main != "";
   frame_size = frame_of (decl, decl->body, false, params);
   cur_result = result_type (decl);
   cur_ref = returns_ref (decl);
   bool is_main = decl->item_name == "main";
   bool unit_init = decl == unit_init_decl;   // --lib-headers: the global objects of a unit without main

   func_local = is_static_decl (decl) || is_inline_decl (decl);   // static void usage (), inline - v kazdem souboru zvlast
   // a source of C: inline uint32_t rgb (...) { ... } in the source itself, declared in its header
   // without inline (lib/graphics.c of ToaruOS) - the definition of the function for the others
   if (func_local && ! is_static_decl (decl) && cmm_c_source () &&
       recallFileName (decl->src_file) == cmm_lib_main)
      func_local = false;
   func_weak = cm_weak_decl (decl);   // an instance of a function template: a weak symbol
   if (cmm_lib_main != "" && cmm_weak_names.contains (decl->item_name)) func_weak = true;   // __attribute__ ((weak))
   if (unit_init) func_local = true;
   func_prologue (func_label (decl->item_name), decl->item_name);
   store_params (params, false);
   ret_label = new_label ();

   if (is_main || unit_init)
   {
      // globalni objekty: konstruktory pred telem main, destruktory (cm_global_fini) na konci
      Sequence <DtorVar> fini;
      for (size_t i = 0; i < global_objects.size (); i++)
      {
         CmmSimpleDecl * d = global_objects [i];
         ObjLoc loc;
         if (static_object_field.contains (d))
         {
            // (QString T::s; - the place of the static member)
            Memory sm;
            sm.base = NO_REG;
            sm.label = static_field_label (static_object_field.get (d));
            loc.mem = sm;
         }
         else loc.mem = var_mem (own_var (d));
         Sequence <CmmExpr *> args;
         for (int k = 0; k < d->construction_list.size (); k++)
            args.add (d->construction_list.get (k));
         if (cmm_lib_main != "" && dynamic_data.contains (d) && global_dynamic_value (d))
         {
            // static int v = f (); - the value of a call (instr-asm-class.cc global_dynamic_value)
            CmmExpr * ve = simple_init (d);
            count_expr (ve);
            if (is_real_type (d->item_type)) fail ("Global variable " + d->item_name + ": a real value of a call is not supported (asm)");
            gen (ve, rax, ALL_REGS);
            convert (rax, ve->item_type, d->item_type);
            store (loc.mem, rax, d->item_type);
            continue;
         }
         if (class_of_type (d->item_type) != nullptr && is_cpp_class (class_of_type (d->item_type)))
            cpp_global (d, loc);   // objekt tridy C++ (instr-asm-cpp.inc)
         else
            construct_object (loc, d->item_type, args);
         if (global_needs_dtor (d->item_type))
         {
            DtorVar dv;
            dv.loc = loc;
            dv.type = d->item_type;
            fini.add (dv);
         }
      }
      init_global_arrays ();
      if (fini.size () > 0 && unit_init)
      {
         // the destructors at the end of the program: __cxa_atexit (function, 0, 0)
         int ufini = named_label ("cm_unit_fini", true);
         add_pending_fini (ufini, fini);
         Memory f; f.base = NO_REG; f.label = ufini;
         a_lea (rdi, f);
         a_mov_ri (rsi, 0);
         a_mov_ri (rdx, 0);
         a_op_ri (OP_SUB, rsp, 8);   // (five registers are saved: the stack is aligned for the call)
         a_call_extern ("__cxa_atexit");
         a_op_ri (OP_ADD, rsp, 8);
      }
      else if (fini.size () > 0)
      {
         global_fini = named_label ("cm_global_fini", true);
         add_pending_fini (global_fini, fini);
         register_fini (global_fini);
      }
   }

   code_stat (decl->body);   // parametry hodnotou: CmmDestroyStat na konci tela
   a_mov_ri (rax, 0); // main bez return: 0
   a_bind (ret_label);

   if (is_main && use_fini)
   {
      // funkce fini od posledni registrovane (destruktory statickych a globalnich objektu);
      // vysledek main v r13
      a_mov_rr (r13, rax);
      int loop = new_label (), done = new_label ();
      a_bind (loop);
      Memory cnt; cnt.base = NO_REG; cnt.label = fini_count; cnt.size = 8;
      a_load (rcx, cnt);
      a_test_rr (rcx, rcx);
      a_jcc (C_E, done);
      a_op_ri (OP_SUB, rcx, 1);
      a_store (cnt, rcx);
      Memory tab; tab.base = NO_REG; tab.label = fini_tab;
      a_lea (rdx, tab);
      Memory slot = mem_reg (rdx); slot.index = rcx; slot.scale = 8;
      a_load (rax, slot);
      a_op_ri (OP_SUB, rsp, 8);   // depth 5 => zarovnani
      a_call_r (rax);
      a_op_ri (OP_ADD, rsp, 8);
      a_jmp (loop);
      a_bind (done);
      a_mov_rr (rax, r13);
   }
   func_epilogue ();
}

CLOSE_NAMESPACE

// kate: indent-width 1; show-tabs true; replace-tabs true; remove-trailing-spaces all
