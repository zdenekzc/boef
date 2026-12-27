#include "instr-asm.h"

#include "conv.h"
#include "cmm_data.hpp"
#include "comp.h" // convExpr
#include "cmm-classes.h" // tridy (spolecne s c2c.cc a llvm-ir.cc)

#include <iostream>
// #include <fstream>
// #include <sstream>
#include <cassert>
#include <cstring> // memcpy
#include <functional>

#include <dlfcn.h> // dlsym
#include <cstdlib> // getenv, strtol, strtoll (pred pouzitim - c-mini)

/* symbol pro preklad do pameti (asmjit, asm64): knihovny z --load (seznam oddeleny ':',
   napr. ../_build/qt5/qt5-inline.so s knihovnami Qt) se nahraji pri prvnim hledani */
static bool asm_libs_loaded = false;

void * asm_extern_symbol (string name)
{
   if (! asm_libs_loaded)
   {
      asm_libs_loaded = true;
      if (cmm_sw.load != "")
      {
         string list = cmm_sw.load;
         string item = "";
         for (int i = 0; i <= (int) list.length (); i++)
            if (i == (int) list.length () || list [i] == ':')
            {
               if (item != "" && dlopen (item.c_str (), RTLD_LAZY | RTLD_GLOBAL) == nullptr)
                  fprintf (stderr, "cmm: error: Cannot load library %s (--load)\n", item.c_str ());
               item = "";
            }
            else
               item += list [i];
      }
   }
   void * sym = cm_host_symbol (name.c_str ());   // cminirt v cmm.bin (cm_copy, ...)
   if (sym == nullptr) sym = dlsym (RTLD_DEFAULT, name.c_str ());
   return sym;
}
#include "inf.h" // error
#include "textio.h" // recallFileName

using namespace std;

OPEN_NAMESPACE

#include "instr-asm-impl.h"   // helpers shared by instr-asm*.cc (docs/refactoring.md R7)



CmmExpr * simple_stat_to_expr (CmmItem * item)
{
    CmmExpr * result = nullptr;
    CmmSimpleStat * simple_stat = item->toSimpleStat ();
    if (item != nullptr)
    {
       result = simple_stat->inner_expr->toExpr();
    }
    return result;
}

CmmExpr * get_index (CmmIndexExpr * index_expr)
{
    CmmExpr * result = convExpr (index_expr->param_list->first);
    assert (result != nullptr && "Missing index");
    return result;
}

/* ---------------------------------------------------------------------- */

string reg_name (int reg)
{
   string result;
   switch (reg)
   {
      case rax: result = "rax"; break;
      case rcx: result = "rcx"; break;
      case rdx: result = "rdx"; break;
      case rbx: result = "rbx"; break;
      case rsp: result = "rsp"; break;
      case rbp: result = "rbp"; break;
      case rsi: result = "rsi"; break;
      case rdi: result = "rdi"; break;
      default:  result = "r" + IntToStr (reg); break;
   }
   return result;
}

string reg8_name (int reg)
{
   string result;
   switch (reg)
   {
      case rax: result = "al"; break;
      case rcx: result = "cl"; break;
      case rdx: result = "dl"; break;
      case rbx: result = "bl"; break;

      case rsp: result = "spl"; break;
      case rbp: result = "bpl"; break;
      case rsi: result = "sil"; break;
      case rdi: result = "dil"; break;

      default:  result = "r" + IntToStr (reg) + "b"; break;
   }
   return result;
}

string reg16_name (int reg)
{
   string result;
   switch (reg)
   {
      case rax: result = "ax"; break;
      case rcx: result = "cx"; break;
      case rdx: result = "dx"; break;
      case rbx: result = "bx"; break;
      case rsp: result = "sp"; break;
      case rbp: result = "bp"; break;
      case rsi: result = "si"; break;
      case rdi: result = "di"; break;
      default:  result = "r" + IntToStr (reg) + "w"; break;
   }
   return result;
}

string reg32_name (int reg)
{
   string result;
   switch (reg)
   {
      case rax: result = "eax"; break;
      case rcx: result = "ecx"; break;
      case rdx: result = "edx"; break;
      case rbx: result = "ebx"; break;
      case rsp: result = "esp"; break;
      case rbp: result = "ebp"; break;
      case rsi: result = "esi"; break;
      case rdi: result = "edi"; break;
      default:  result = "r" + IntToStr (reg) + "d"; break;
   }
   return result;
}

string reg_set (int regs)
{
    string result;
    for (int t = 0; t <= 15; t++)
        if ((regs & 1<<t) != 0)
        {
            if (result != "") result += " ";
            result += reg_name (t);
        }
   return result;
}

/* ---------------------------------------------------------------------- */

#if 0
#include <stdio.h>

void print (int a)
{
    // cout << "Result is " << a << endl;
    printf ("Result is %d \n", a);
}

void example (long a, long b, long c, long d, long e, long f, long g, long h)
{
    printf ("%ld %ld %ld %ld %ld %ld %ld %ld \n", a, b, c, d, e, f, g, h);
}
#endif

/* ======================================================================

   AsmModule - spolecny generator kodu x86-64 (instr-nasm.cc, instr-asmjit.cc)

   ====================================================================== */

/* ---------------------------------------------------------------------- */

AsmModule::AsmModule () :
   lab_cnt (0),
   depth (0),
   data_align (8),
   ret_label (0),
   frame_size (0),
   this_var (nullptr),
   pure_label (0),
   fini_tab (0),
   fini_count (0),
   fini_sites (0),
   use_fini (false),
   global_fini (0),
   cur_result (nullptr),
   cur_ref (false),
   cpp_temp_base (0),
   cpp_temp_size (0),
   cpp_temp_used (0),
   wide_int (cmm_wide_int)
{
}

void AsmModule::fail (string msg)
{
   // library headers: the function of a header that is compiled (the line alone says little)
   if (cmm_lib_dirs.size () > 0 && cur_func_name != "") msg = msg + " (in " + cur_func_name + ")";
   error (msg);
}

bool AsmModule::from_system (CmmBasic * item)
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

/* ======================================================================

   Konstanty

   ====================================================================== */

bool AsmModule::enum_value (CmmEnumItem * item, long long & v)
{
   return enum_item_value (item, v, this);   // cmm-classes.cc (sizeof - size_of)
}

/* celociselna konstanta (cmm-classes.cc); sizeof - velikosti tohoto generatoru */
bool AsmModule::const_value (CmmExpr * expr, long long & v)
{
   return const_int_value (expr, v, this);
}

/* sizeof v konstante: rozlozeni jako v C (cmm-classes.cc) */
bool AsmModule::size_of (CmmSizeofExpr * e, long long & v)
{
   if (c_sizeof (e, v)) return true;
   // T * p = malloc (sizeof (*p)); - the variable in its own value (C: its name is known there,
   // the parser of cmm declares it after the value): sizeof (p), sizeof (*p), sizeof *p
   if (cur_local != nullptr && e->value != nullptr)
   {
      CmmExpr * x = e->value;
      while (x != nullptr && x->toSubexprExpr () != nullptr) x = x->toSubexprExpr ()->param;
      bool deref = false;
      if (x != nullptr && x->kind == derefExpr)
      {
         deref = true;
         x = x->toUnaryExpr ()->param;
         while (x != nullptr && x->toSubexprExpr () != nullptr) x = x->toSubexprExpr ()->param;
      }
      if (x != nullptr && x->kind == simpleName && (x->item_decl == nullptr || x->item_decl == cur_local) &&
          x->toSimpleName ()->id == cur_local->item_name)
      {
         if (! deref) { v = c_decl_size (cur_local); return true; }
         if (CmmType * t = elem_type (cur_local->item_type)) { v = c_type_size (t); return true; }
      }
   }
   return false;
}

/* konstanta v plovouci carce (i cela cisla): 2.5, 1e3, 1.25f, -2.5, (double) 3 */
bool AsmModule::const_double (CmmExpr * e, double & v)
{
   if (e == nullptr) return false;
   CmmKind kind = e->kind;
   if (kind == realValue)
   {
      string text = e->toRealValue ()->value;
      while (text.length () > 0 && strchr ("fFlL", text [text.length () - 1]) != nullptr)
         text = text.substr (0, text.length () - 1);
      v = strtod (text.c_str (), nullptr);
      return true;
   }
   if (kind == subexprExpr) return const_double (e->toSubexprExpr ()->param, v);
   if (kind == castExpr) return const_double (e->toCastExpr ()->right, v);
   if (kind == plusExpr || kind == minusExpr)
   {
      if (! const_double (e->toUnaryExpr ()->param, v)) return false;
      if (kind == minusExpr) v = -v;
      return true;
   }
   if (cmm_lib_main != "")
   {
      // qreal (3.14159), static_cast <qreal> (x): the constant inside
      CmmExpr * inner = nullptr;
      if (kind == modernCastExpr) inner = e->toModernCastExpr ()->param;
      if (kind == callExpr)
      {
         CmmCallExpr * call = e->toCallExpr ();
         bool type_name = call->left != nullptr && (call->left->kind == simpleType ||
                          (call->left->item_decl != nullptr && call->left->item_decl->toTypedef () != nullptr));
         if (type_name && call->param_list != nullptr && call->param_list->first != nullptr &&
             call->param_list->first->next == nullptr)
            inner = call->param_list->first->toExpr ();
      }
      if (inner != nullptr && is_real_type (e->item_type))
      {
         if (! const_double (inner, v)) return false;
         if (is_float_type (e->item_type)) v = (double) (float) v;
         return true;
      }
      // a constant of a real type: static const qreal pi = qreal (3.14159265359);
      if (kind == simpleName && is_real_type (e->item_type))
         if (CmmSimpleDecl * d = convSimpleDecl (e->item_decl))
            if (! d->is_function && d->type_spec != nullptr && is_const_spec (d->type_spec) && ! is_ref_decl (d) &&
                var_of (d) != nullptr && var_of (d)->global && simple_init (d) != nullptr)
            {
               if (! const_double (simple_init (d), v)) return false;
               if (is_float_type (d->item_type)) v = (double) (float) v;
               return true;
            }
      // pi / qreal (2.0)
      if ((kind == addExpr || kind == subExpr || kind == mulExpr || kind == divExpr) && is_real_type (e->item_type))
         if (CmmBinaryExpr * b = e->toBinaryExpr ())
         {
            double x, y;
            if (! const_double (b->left, x) || ! const_double (b->right, y)) return false;
            if (is_float_type (e->item_type)) return false;   // (float arithmetic: at run time)
            if (kind == addExpr) v = x + y;
            else if (kind == subExpr) v = x - y;
            else if (kind == mulExpr) v = x * y;
            else v = x / y;
            return true;
         }
   }
   long long i;
   if (const_value (e, i)) { v = (double) i; return true; }
   return false;
}

/* hodnota v registru r z typu from na typ to (cela cisla <=> double, float) */
void AsmModule::convert (int r, CmmType * from, CmmType * to)
{
   if (from == nullptr || to == nullptr) return;
   // --lib-headers: a pointer to an object of a class of C++ for a pointer to its base that is not
   // at the start of the object (QPaintDevice * pd = widget; return widget; pd = & w): the offset
   // of the base is added, null stays null (the address of the object was stored)
   if (cmm_lib_main != "" && is_pointer_type (from) && is_pointer_type (to))
   {
      CmmClass * fc = complete_class (class_of_ptr (from));
      CmmClass * tc = complete_class (class_of_ptr (to));
      if (fc != nullptr && tc != nullptr && fc != tc && is_cpp_class (fc) && is_cpp_class (tc))
      {
         long up = cpp_base_offset (fc, tc);
         if (up > 0 && up < CPP_VBASE)
         {
            int skip = new_label ();
            a_test_rr (r, r);
            a_jcc (C_E, skip);
            a_op_ri (OP_ADD, r, up);
            a_bind (skip);
         }
      }
      return;
   }
   bool rf = is_real_type (from);
   bool rt = is_real_type (to);
   if (rt && ! rf)
   {
      if (is_pointer_type (from) || is_array_type (from)) return;
      a_cvt_i2d (r);
      if (is_float_type (to)) a_round_f (r);
   }
   else if (! rt && rf)
   {
      if (is_pointer_type (to) || is_array_type (to) || is_object_type (to)) return;
      a_cvt_d2i (r);
      if (is_char_type (to)) a_movsx8 (r);
   }
   else if (rt && rf && is_float_type (to) && ! is_float_type (from))
      a_round_f (r);
   if (is_bool_value (to) && ! is_bool_value (from))
   {
      // bool b = 256 => 1 (jako v C); double => bool: hodnota uz prevedena na cele cislo
      a_test_rr (r, r);
      a_setcc (C_NE, r);
   }
}

/* typ bool (ne ukazatel) */
bool AsmModule::is_bool_value (CmmType * type)
{
   CmmSimpleType * st = simple_type (type);
   return st != nullptr && st->a_bool && ! is_pointer_type (type);
}

/* hodnota v registru r (typ from) jako double */
void AsmModule::to_double (int r, CmmType * from)
{
   if (! is_real_type (from)) a_cvt_i2d (r);
}

/* velikost typu v bajtech (char 1, ostatni 8, pole) */
long AsmModule::type_size (CmmType * type)
{
   return c_type_size (type);   // rozlozeni jako v C (cmm-classes.cc)
}

/* velikost promenne: pole bez meze podle inicializace (char t [] = "abc") */
long AsmModule::decl_size (CmmSimpleDecl * decl)
{
   return c_decl_size (decl);   // pole bez meze podle inicializace (cmm-classes.cc)
}

/* ======================================================================

   Pocitani registru: reg_count, used_regs (znicene registry), is_imm

   ====================================================================== */

bool AsmModule::is_lvalue_var (CmmExpr * e)
{
   // promenna jako operand v pameti (skalar, ne reference, ne pole, ne char)
   if (e->kind != simpleName) return false;
   AsmVar * v = var_of (e->item_decl);
   return v != nullptr && ! v->is_ref && ! v->is_array && scalar_size (e->item_type) == 8;   // operand qword
}

bool AsmModule::simple_operand (CmmExpr * e)
{
   if (e->is_imm) return e->imm_value >= MIN_32_INT && e->imm_value <= MAX_32_INT;
   return is_lvalue_var (e);
}

CmmExpr * AsmModule::index_of (CmmIndexExpr * ix)
{
   CmmItem * first = ix->param_list->first;
   CmmExpr * e = first == nullptr ? nullptr : first->toExpr ();
   if (e == nullptr) fail ("Missing index");
   return e;
}

static bool is_div (CmmKind k) { return k == divExpr || k == modExpr || k == divAssignExpr || k == modAssignExpr; }
static bool is_shift (CmmKind k) { return k == shlExpr || k == shrExpr || k == shlAssignExpr || k == shrAssignExpr; }

/* ::name (return ::appName; in a method with a member of the same name): the name itself */
static CmmExpr * global_inner (CmmExpr * e)
{
   CmmExpr * inner = e->toGlobalName ()->inner_name;
   if (inner == nullptr) return nullptr;
   if (inner->item_decl == nullptr) inner->item_decl = e->item_decl;
   if (inner->item_type == nullptr) inner->item_type = e->item_type;
   return inner;
}

/* flags.testFlag (f) with flags of the type QFlags <E> - an int in the compiled source
   (--lib-headers): (flags & f) != 0, as the method of Qt 4.4.3 is; nullptr = another expression */
static Dictionary <CmmExpr *, CmmExpr *> flags_tests;

static CmmExpr * flags_test (CmmExpr * e)
{
   if (cmm_lib_main == "" || e->kind != callExpr) return nullptr;
   if (flags_tests.contains (e)) return flags_tests.get (e);
   CmmCallExpr * call = e->toCallExpr ();
   CmmExpr * result = nullptr;
   CmmAccessExpr * ac = call->left != nullptr && call->left->kind == fieldExpr ? call->left->toAccessExpr () : nullptr;
   if (ac != nullptr && ac->field_name != nullptr && ac->field_name->item_decl == nullptr && ac->item_decl == nullptr &&
       get_simple_name (ac->field_name) == "testFlag" && ac->left != nullptr && ac->left->item_type != nullptr &&
       class_of_type (ac->left->item_type) == nullptr && ! is_pointer_type (ac->left->item_type) &&
       call->param_list != nullptr && call->param_list->first != nullptr && call->param_list->first->next == nullptr &&
       call->param_list->first->toExpr () != nullptr)
   {
      CmmBinaryExpr * band = new CmmBinaryExpr;
      band->kind = bitAndExpr;
      band->left = ac->left;
      band->right = call->param_list->first->toExpr ();
      band->item_type = ac->left->item_type;
      CmmIntValue * zero = new CmmIntValue;
      zero->kind = intValue;
      zero->value = "0";
      zero->item_type = ac->left->item_type;
      CmmBinaryExpr * ne = new CmmBinaryExpr;
      ne->kind = neExpr;
      ne->left = band;
      ne->right = zero;
      ne->item_type = e->item_type != nullptr ? e->item_type : ac->left->item_type;
      band->src_file = e->src_file; band->src_line = e->src_line; band->src_col = e->src_col;
      zero->src_file = e->src_file; zero->src_line = e->src_line; zero->src_col = e->src_col;
      ne->src_file = e->src_file; ne->src_line = e->src_line; ne->src_col = e->src_col;
      result = ne;
   }
   flags_tests.store (e, result);
   return result;
}

void AsmModule::count_expr (CmmExpr * e)
{
   if (e == nullptr) return;
   e->is_imm = false;
   if (e->kind == templateName && e->toTemplateName ()->left != nullptr && e->item_decl != nullptr &&
       e->item_decl->template_decl == nullptr && e->toTemplateName ()->left->item_decl == e->item_decl &&
       e->item_decl->toSimpleDecl () != nullptr)
   {
      // f <T> as a value (gen)
      CmmExpr * inner = e->toTemplateName ()->left;
      count_expr (inner);
      e->is_imm = inner->is_imm;
      e->reg_count = inner->reg_count;
      return;
   }
   if (CmmExpr * ft = flags_test (e))
   {
      count_expr (ft);
      e->is_imm = false;
      e->reg_count = ft->reg_count;
      e->used_regs = ft->used_regs;
      return;
   }
   if (e->kind == globalName && global_inner (e) != nullptr)
   {
      CmmExpr * inner = global_inner (e);
      count_expr (inner);
      e->is_imm = inner->is_imm;
      e->imm_value = inner->imm_value;
      e->reg_count = inner->reg_count;
      e->used_regs = inner->used_regs;
      return;
   }
   double dv;
   if (e->kind == realValue && const_double (e, dv))
   {
      // konstanta v plovouci carce: 64bitovy obraz (float zaokrouhleny)
      e->is_imm = true;
      e->imm_value = double_bits (dv, is_float_type (e->item_type));
      e->reg_count = 1;
      e->used_regs = 0;
      return;
   }
   long long v;
   if (const_value (e, v))
   {
      e->is_imm = true;
      e->imm_value = v;
      e->reg_count = 1;
      e->used_regs = 0;
      return;
   }

   CmmKind kind = e->kind;
   int need = 1;
   int fixed = 0;

   if (kind == subexprExpr)
   {
      CmmExpr * p = e->toSubexprExpr ()->param;
      count_expr (p);
      need = p->reg_count; fixed = p->used_regs;
   }
   else if (kind == castExpr && cmm_lib_main != "" && strip_parens (e) != e)
   {
      // (const T &) x with an object x of the class T of a library: the object
      CmmExpr * p = strip_parens (e);
      count_expr (p);
      need = p->reg_count; fixed = p->used_regs;
   }
   else if (kind == castExpr)
   {
      // (int) obj, (T *) obj with an object of a library class (QAtomicInt ref): its
      // conversion operator (the address of the object was converted)
      if (cmm_lib_main != "" && e->toCastExpr ()->right != nullptr)
      {
         CmmCastExpr * c = e->toCastExpr ();
         CmmType * to = e->item_type;
         if (CmmSubexprExpr * s = c->left != nullptr ? c->left->toSubexprExpr () : nullptr)
            if (s->param != nullptr && (s->ptr == nullptr || s->ptr->first == nullptr))
               to = spec_type (s->param);
         // (not (void) x of Q_UNUSED)
         bool to_void = false;
         if (to != nullptr)
            if (CmmSimpleType * vt = to->toSimpleType ()) to_void = vt->a_void;
         if (to != nullptr && ! to_void && ! is_value_type (to) && (class_of_type (to) == nullptr || is_pointer_type (to)))
            if (CmmExpr * ov = cpp_object_value (c->right, to))
               c->right = ov;
      }
      CmmExpr * p = e->toCastExpr ()->right;
      count_expr (p);
      need = p->reg_count; fixed = p->used_regs;
   }
   else if (kind == callExpr)
   {
      CmmCallExpr * call = e->toCallExpr ();
      // ::f (x) - the name itself
      if (call->left != nullptr)
         if (CmmGlobalName * gn = call->left->toGlobalName ())
            if (gn->inner_name != nullptr)
            {
               // (the declaration of the global scope: in a method the inner name alone is bound
               // to a member of the same name - ::scroll (...) in QWSMemorySurface::scroll)
               if (gn->item_decl != nullptr)
               {
                  gn->inner_name->item_decl = gn->item_decl;
                  if (gn->item_type != nullptr) gn->inner_name->item_type = gn->item_type;
               }
               if (gn->inner_name->item_type == nullptr) gn->inner_name->item_type = gn->item_type;
               call->left = gn->inner_name;
            }
      for (CmmItem * a = call->param_list->first; a != nullptr; a = a->next)
         if (CmmExpr * x = a->toExpr ())
            count_expr (x);
      count_expr (call->left);
      need = 1;
      fixed = CALLER;
      if (e->item_type == nullptr)
         e->item_type = result_type (called_decl (call));   // volani pres ukazatel na funkci
   }
   else if (kind == indexExpr)
   {
      CmmIndexExpr * ix = e->toIndexExpr ();
      CmmExpr * left = index_base (ix);
      CmmExpr * right = index_of (ix);
      count_expr (left); count_expr (right);
      need = ershov (left->reg_count, right->reg_count);
      fixed = left->used_regs | right->used_regs;
   }
   else if (kind == plusExpr || kind == minusExpr || kind == bitNotExpr || kind == logNotExpr ||
            kind == derefExpr || kind == addrExpr || kind == incExpr || kind == decExpr)
   {
      CmmExpr * p = e->toUnaryExpr ()->param;
      count_expr (p);
      if (kind == logNotExpr) count_truth (p);
      need = p->reg_count + ((kind == incExpr || kind == decExpr) ? 1 : 0);
      fixed = p->used_regs;
   }
   else if (kind == postIncExpr || kind == postDecExpr)
   {
      CmmExpr * p = e->toPostfixExpr ()->left;
      count_expr (p);
      need = p->reg_count + 1;
      fixed = p->used_regs;
   }
   else if (kind == condExpr)
   {
      CmmAssignmentExpr * c = e->toAssignmentExpr ();
      count_expr (c->left); count_expr (c->middle); count_expr (c->right);
      count_truth (c->left);
      need = max3 (c->left->reg_count, c->middle->reg_count, c->right->reg_count);
      fixed = c->left->used_regs | c->middle->used_regs | c->right->used_regs;
   }
   else if (kind == logAndExpr || kind == logOrExpr || kind == commaExpr)
   {
      CmmBinaryExpr * b = e->toBinaryExpr ();
      count_expr (b->left); count_expr (b->right);
      if (kind != commaExpr) { count_truth (b->left); count_truth (b->right); }
      need = max2 (b->left->reg_count, b->right->reg_count);
      fixed = b->left->used_regs | b->right->used_regs;
   }
   else if (CmmBinaryExpr * b = e->toBinaryExpr ())
   {
      count_expr (b->left); count_expr (b->right);
      bool real = is_real_type (b->left->item_type) || is_real_type (b->right->item_type);
      if (simple_operand (b->right) && ! is_div (kind) && ! real)
         need = b->left->reg_count + (kind >= assignExpr && kind <= orAssignExpr ? 1 : 0);
      else
         need = ershov (b->left->reg_count, b->right->reg_count);
      fixed = b->left->used_regs | b->right->used_regs;
      if (is_div (kind))
      {
         fixed |= bit (rax) | bit (rdx);
         need = max2 (need, 2) + 2;
      }
      if (is_shift (kind) && ! b->right->is_imm)
         fixed |= bit (rcx);
      if (kind == assignExpr && is_value_type (b->left->item_type))
      {
         need = max2 (b->left->reg_count, b->right->reg_count) + 2;   // kopie: adresy a pomocny registr
         if (copy_is_call (b->left->item_type)) fixed = CALLER;      // (the copy or assignment function of the class)
      }
   }
   else if (kind == fieldExpr || kind == ptrFieldExpr)
   {
      cpp_fix_arrow (e->toAccessExpr ());   // p->x with an object p: its operator ->
      CmmExpr * p = e->toAccessExpr ()->left;
      count_expr (p);
      need = p->reg_count; fixed = p->used_regs;
   }
   else if (kind == newExpr)
   {
      CmmNewExpr * n = e->toNewExpr ();
      if (n->init_list != nullptr)
         for (CmmItem * a = n->init_list->first; a != nullptr; a = a->next)
            if (CmmExpr * x = a->toExpr ())
               count_expr (x);
      if (n->type1 != nullptr && n->type1->first != nullptr) count_expr (n->type1->first->value);
      need = 1; fixed = CALLER;
   }
   else if (kind == deleteExpr)
   {
      // delete obj with an object of a library class (QAtomicPointer <T> reverseMap): its
      // conversion operator to a pointer (the address of the object itself was deleted)
      if (cmm_lib_main != "")
         if (CmmExpr * conv = cpp_delete_object (e->toDeleteExpr ()->param))
            e->toDeleteExpr ()->param = conv;
      count_expr (e->toDeleteExpr ()->param);
      need = 1; fixed = CALLER;
   }
   else if (kind == modernCastExpr)
   {
      CmmModernCastExpr * m = e->toModernCastExpr ();
      // static_cast <QMapData::Node *> (it) with an object that has a conversion operator
      // (const_iterator of QMap <Key, T>::upperBound: the address of the object was the value)
      if (cmm_lib_main != "" && m->cast_kind == staticCast && m->param != nullptr && m->type != nullptr &&
          ! (m->type->declarator != nullptr && m->type->declarator->toReferenceDeclarator () != nullptr))
      {
         CmmType * to = e->item_type;
         bool to_void = false;
         if (to != nullptr)
            if (CmmSimpleType * vt = to->toSimpleType ()) to_void = vt->a_void;
         if (to != nullptr && ! to_void && ! is_value_type (to) && (class_of_type (to) == nullptr || is_pointer_type (to)))
            if (CmmExpr * ov = cpp_object_value (m->param, to))
               m->param = ov;
      }
      count_expr (m->param);
      need = m->param->reg_count; fixed = m->param->used_regs;
      if (m->cast_kind == dynamicCast) { need = 1; fixed = CALLER; }   // cm_dyncast
   }
   else if (kind == simpleName || kind == compoundName || kind == thisExpr ||
            kind == specialName ||   // operator= (x) in a method: the name of the called operator
            kind == stringValue || kind == intValue || kind == charValue || kind == realValue)
   {
      need = 1;
   }
   else
   {
      fail ("Unsupported expression: " + kind_to_str (kind) + ", line " + IntToStr (e->src_line));
   }

   if ((kind == incExpr || kind == decExpr || kind == postIncExpr || kind == postDecExpr) &&
       is_real_type (e->item_type))
      need += 3;   // adresa, nova hodnota, 1.0

   e->reg_count = need;
   e->used_regs = fixed;
   if (cpp_classes.size () > 0 && (cpp_is_cpp_expr (e) || kind == newExpr || kind == deleteExpr))
      e->used_regs = CALLER;   // volani funkce C++ (operator, prirazeni objektu)
}

/* ======================================================================

   Dva podvyrazy: prvni vysledek musi prezit vypocet druheho

   ====================================================================== */

/* vypocte a, b; vysledky v ra, rb (ruzne, z avail);
   exclude - registry, ktere nesmi byt ra ani rb (rax, rdx pro deleni) */
void AsmModule::gen_pair (CmmExpr * a, CmmExpr * b, int t, int avail, int & ra, int & rb, int exclude)
{
   bool b_first = b->reg_count > a->reg_count;
   CmmExpr * first = b_first ? b : a;
   CmmExpr * second = b_first ? a : b;

   int usable = avail & ~ exclude;
   int hold = usable & ~ second->used_regs;     // prezije vypocet druheho
   int r1 = pick (hold, (usable & bit (t)) ? t : -1);
   int r2;

   if (r1 >= 0 && pick (usable & ~ bit (r1)) >= 0)
   {
      gen (first, r1, avail);
      r2 = pick (usable & ~ bit (r1), (usable & bit (t) & ~ bit (r1)) ? t : -1);
      gen (second, r2, avail & ~ bit (r1));
   }
   else
   {
      // vysledek prvniho na zasobnik
      int rt = pick (avail, t);
      gen (first, rt, avail);
      a_push (rt); depth ++;
      r2 = pick (usable, (usable & bit (t)) ? t : -1);
      if (r2 < 0) fail ("No register available");
      gen (second, r2, avail);
      r1 = pick (usable & ~ bit (r2));
      if (r1 < 0) fail ("No register available");
      a_pop (r1); depth --;
   }

   ra = b_first ? r2 : r1;
   rb = b_first ? r1 : r2;
}

/* ======================================================================

   Adresy (l-hodnoty)

   ====================================================================== */

Memory AsmModule::var_mem (AsmVar * v, int size)
{
   Memory m;
   m.size = size;
   if (v->global) { m.base = NO_REG; m.label = v->label; }
   else { m.base = rbp; m.offset = v->offset; }
   m.offset += v->disp;
   return m;
}

/* the symbol of a variable of another object: its name; the real libstdc++: a variable of
   a namespace of a library header has the symbol of C++ (std::cout is _ZSt4cout) */
string AsmModule::extern_var_name (CmmExpr * e)
{
   string name = get_simple_name (e);
   if (cmm_lib_main != "" && cmm_imacros != "" && e->item_decl != nullptr && cmm_lib_file (e->item_decl->src_file) &&
       e->item_decl->item_context != nullptr)
   {
      string sym = cpp_lib_var_symbol (e->item_decl);
      if (sym != "") return sym;
   }
   return name;
}

void AsmModule::gen_addr (CmmExpr * e, int t, int avail)
{
   if (e->kind == globalName && global_inner (e) != nullptr) { gen_addr (global_inner (e), t, avail); return; }
   if (CmmExpr * moved = cpp_lib_move_arg (e)) { count_expr (moved); gen_addr (moved, t, avail); return; }
   // (const T &) x with an object x of the class T of a library: the object (strip_parens)
   if (e->kind == castExpr && cmm_lib_main != "")
   {
      CmmExpr * inner = strip_parens (e);
      if (inner != e) { count_expr (inner); gen_addr (inner, t, avail); return; }
   }
   // (x .* pm, p ->* pm with a pointer to a data member: * cm_member_at (& x, pm) - lower_member_pointer in comp.cc)
   if (cpp_gen (e, t, avail, true)) return;   // objekt tridy C++ - vysledek volani (adresa)
   CmmKind kind = e->kind;
   // & a of a local array of a variable size (char tmp [n]; msg = (void *) & tmp; - the macros of
   // toaru/yutani-internal.h): the address of its elements - the variable holds it (vla_decl), the
   // address of the variable itself would be the place of that pointer
   if (kind == simpleName && cmm_lib_main != "" && e->item_decl != nullptr)
      if (CmmSimpleDecl * vd = convSimpleDecl (e->item_decl))
         if (var_of (vd) != nullptr && ! var_of (vd)->global && vla_decl (vd))
         {
            Memory vm = var_mem (var_of (vd));
            vm.size = 8;
            a_load (t, vm);
            return;
         }
   if (kind == modernCastExpr)
   {
      gen_modern_cast (e->toModernCastExpr (), t, avail, true);   // dynamic_cast <T &> (x)
      return;
   }
   if (kind == callExpr && returns_ref (called_decl (e->toCallExpr ())))
   {
      gen_call (e->toCallExpr (), t, avail);   // T & f (): vysledek je adresa
      return;
   }
   // (c ? string ("a") : string ("b") with a class of a library header: cpp_arg gives the
   // conditional expression its class)
   if (kind == condExpr && cmm_lib_main != "" && ! is_value_type (e->item_type))
   {
      CppArg ca = cpp_arg (e);
      if (ca.kind == A_OBJ && is_cpp_class (ca.cls)) { gen (e, t, avail); return; }
   }
   if (is_value_type (e->item_type) && (kind == callExpr || kind == condExpr))
   {
      gen (e, t, avail);   // objekt (vysledek funkce) - hodnota je adresa
      return;
   }
   // T::member (QScreen::d = x; Base::d_ptr in a method): the declaration of the name after ::
   if (kind == compoundName && e->item_decl == nullptr && cmm_lib_main != "")
      if (CmmCompoundName * qn = e->toCompoundName ())
         if (qn->right != nullptr) e->item_decl = qn->right->item_decl;
   if ((kind == simpleName || kind == compoundName) && e->item_decl != nullptr && is_static_field (e->item_decl))
   {
      a_lea_static (t, static_field_label (convSimpleDecl (e->item_decl)));
   }
   else if ((kind == simpleName || (kind == compoundName && cmm_lib_main != "")) && e->item_decl != nullptr && is_field (e->item_decl))
   {
      // polozka v metode: this->x
      CmmSimpleDecl * field = convSimpleDecl (e->item_decl);
      load_this (t);
      long off = field_offset (field) + lib_member_shift (cpp_current_class, field);
      if (off != 0) a_op_ri (OP_ADD, t, off);
      if (is_ref_decl (field)) { Memory mr = mem_reg (t); a_load (t, mr); }
   }
   else if (kind == fieldExpr || kind == ptrFieldExpr)
   {
      CmmAccessExpr * access = e->toAccessExpr ();
      cpp_fix_arrow (access);   // p->x with an object p (QPointer <T>, an iterator): its operator ->
      CmmSimpleDecl * field = access_field (access);
      if (is_static_field (field))
      {
         a_lea_static (t, static_field_label (field));
         return;
      }
      if (kind == ptrFieldExpr) gen (access->left, t, avail);
      else gen_addr (access->left, t, avail);
      CmmClass * oc = access->left != nullptr ? (kind == ptrFieldExpr ? class_of_ptr (access->left->item_type) : class_of_type (access->left->item_type)) : nullptr;
      long off = field_offset (field) + lib_member_shift (oc, field);
      if (off != 0) a_op_ri (OP_ADD, t, off);
      if (is_ref_decl (field)) { Memory mr = mem_reg (t); a_load (t, mr); }
   }
   else if (kind == thisExpr)
   {
      load_this (t);
   }
   else if (kind == simpleName && is_extern_var (e->item_decl))
   {
      a_lea_extern (t, extern_var_name (e));   // extern int x; &x
   }
   else if (kind == compoundName && convSimpleDecl (e->item_decl) != nullptr && convSimpleDecl (e->item_decl)->is_function)
   {
      gen (e, t, avail);   // &T::f - adresa metody (jako f)
   }
   else if (kind == simpleName)
   {
      AsmVar * v = var_of (e->item_decl);
      // the address of a static const variable of a library header (qMin (x, QLAYOUTSIZE_MAX)):
      // the variable is made in this unit
      // This also covers initialized data from an included .cpp (qchar.cpp in
      // qstring.cpp): the data are emitted in this translation unit on first use.
      if (v == nullptr && cmm_lib_main != "" && e->item_decl != nullptr)
         if (CmmSimpleDecl * cd = convSimpleDecl (e->item_decl))
            // (also a table: static const int PARAM_REGS [] = { rdi, rsi, ... }; in instr-asm-impl.h)
            if (! cd->is_function && member_class (cd) == nullptr &&
                lib_data_here (cd))
            {
               global_variable (cd, true);
               v = var_of (cd);
               // an object (const QString toolFormat = "application/x-tool"; in toolbutton.h): every
               // unit has its own one - constructed with the global objects of the unit (it was
               // never constructed: a null QString in ToolButton::ToolButton)
               if (! is_ref_decl (cd) && (object_needs (cd->item_type, true) || object_needs (cd->item_type, false)))
                  global_objects.add (cd);
            }
      if (v == nullptr)
      {
         // &f - adresa funkce (jako f)
         CmmSimpleDecl * f = convSimpleDecl (e->item_decl);
         if (f != nullptr && f->is_function) { gen (e, t, avail); return; }
         fail ("Unknown variable " + get_simple_name (e) + ", line " + IntToStr (e->src_line));
      }
      Memory m = var_mem (v);
      if (v->is_ref) a_load (t, m);
      else a_lea (t, m);
   }
   else if (kind == subexprExpr)
   {
      gen_addr (e->toSubexprExpr ()->param, t, avail);
   }
   else if (kind == derefExpr)
   {
      gen (e->toDerefExpr ()->param, t, avail);
   }
   else if (kind == indexExpr)
   {
      CmmIndexExpr * ix = e->toIndexExpr ();
      CmmExpr * left = index_base (ix);
      CmmExpr * right = index_of (ix);
      long size = type_size (e->item_type);
      bool base_is_array = is_array_type (left->item_type);
      if (base_is_array && left->kind == simpleName)
         if (AsmVar * pv = var_of (left->item_decl))
            if (! pv->is_array && ! pv->is_ref && ! pv->global) base_is_array = false; // parametr int a []
      if (right->is_imm)
      {
         if (base_is_array) gen_addr (left, t, avail); else gen (left, t, avail);
         long long off = right->imm_value * size;
         if (off != 0) a_op_ri (OP_ADD, t, off);
      }
      else
      {
         int rb, ri;
         gen_base_index (left, base_is_array, right, t, avail, rb, ri);
         Memory m = mem_reg (rb);
         if (size == 1 || size == 2 || size == 4 || size == 8)
         {
            m.index = ri; m.scale = size;
         }
         else
         {
            a_imul_rri (ri, ri, size);
            m.index = ri; m.scale = 1;
         }
         a_lea (t, m);
      }
   }
   else if (e->toCallExpr () != nullptr && ret_slots.contains (e->toCallExpr ()))
   {
      // volani vracejici objekt (vychozi argument, : s (a + b)): adresa mista vysledku
      gen (e, t, avail);
   }
   else if (kind == assignExpr && is_value_type (e->item_type))
   {
      // (a = b).f (), c = b = a with objects: the address of the target
      gen (e, t, avail);
   }
   else
   {
      fail ("Not an lvalue: " + kind_to_str (kind) + ", line " + IntToStr (e->src_line));
   }
}

void AsmModule::gen_base_index (CmmExpr * left, bool base_is_array, CmmExpr * right, int t, int avail, int & rb, int & ri)
{
   // jako gen_pair, ale levy operand je adresa (pole) nebo hodnota (ukazatel)
   bool right_first = right->reg_count > left->reg_count;
   if (! right_first)
   {
      int hold = avail & ~ right->used_regs;
      int r1 = pick (hold, (hold & bit (t)) ? t : -1);
      if (r1 >= 0 && pick (avail & ~ bit (r1)) >= 0)
      {
         if (base_is_array) gen_addr (left, r1, avail); else gen (left, r1, avail);
         int r2 = pick (avail & ~ bit (r1));
         gen (right, r2, avail & ~ bit (r1));
         rb = r1; ri = r2;
         return;
      }
      int rt = pick (avail, t);
      if (base_is_array) gen_addr (left, rt, avail); else gen (left, rt, avail);
      a_push (rt); depth ++;
      ri = pick (avail, t);
      gen (right, ri, avail);
      rb = pick (avail & ~ bit (ri));
      a_pop (rb); depth --;
   }
   else
   {
      int hold = avail & ~ left->used_regs;
      int r1 = pick (hold, (hold & bit (t)) ? t : -1);
      if (r1 >= 0 && pick (avail & ~ bit (r1)) >= 0)
      {
         gen (right, r1, avail);
         int r2 = pick (avail & ~ bit (r1));
         if (base_is_array) gen_addr (left, r2, avail & ~ bit (r1)); else gen (left, r2, avail & ~ bit (r1));
         rb = r2; ri = r1;
         return;
      }
      int rt = pick (avail, t);
      gen (right, rt, avail);
      a_push (rt); depth ++;
      rb = pick (avail, t);
      if (base_is_array) gen_addr (left, rb, avail); else gen (left, rb, avail);
      ri = pick (avail & ~ bit (rb));
      a_pop (ri); depth --;
   }
}

/* hodnota typu type z pameti: char, bool, short, int po svych bajtech, v registru
   rozsirena podle typu (se znamenkem, unsigned a bool nulami) */
void AsmModule::load (int t, Memory m, CmmType * type)
{
   if (is_float_type (type))
   {
      // float: 4 bajty v pameti, v registru obraz double (cvtss2sd pres xmm0)
      m.size = 4;
      m.sign = false;
      a_load (t, m);
      a_movq_xr (0, t);
      a_cvt_x (true, 0);
      a_movq_rx (t, 0);
      return;
   }
   m.size = scalar_size (type);
   m.sign = ! is_unsigned_type (type);
   a_load (t, m);   // char: movsx
   if (m.size == 1)
      if (CmmSimpleType * st = simple_type (type))
         if (st->a_unsigned || st->a_bool) a_op_ri (OP_AND, t, 0xFF);   // unsigned char, bool
}

/* velikost skalarni hodnoty v pameti: 1, 2, 4 nebo 8 (ukazatel, objekt - adresa) */
int AsmModule::scalar_size (CmmType * type)
{
   CmmType * t = strip_type (type);
   if (t == nullptr) return 8;
   if (t->toEnum () != nullptr) return 4;
   if (CmmSimpleType * st = t->toSimpleType ())
   {
      if (st->a_double || st->a_long_double) return 8;
      long n = c_type_size (t);   // float 4 (load / store - prevod)
      return n == 1 || n == 2 || n == 4 ? (int) n : 8;
   }
   if (t->toName () != nullptr && spec_type (t) != t) return scalar_size (spec_type (t));
   return 8;
}

/* ---- bit fields: of the classes of library headers and of the classes of the source with
        the layout of the ABI (c_bit_field, cmm-classes.cc) ---- */

CmmSimpleDecl * AsmModule::bit_field_of (CmmExpr * e)
{
   while (e != nullptr && e->kind == subexprExpr) e = e->toSubexprExpr ()->param;
   if (e == nullptr) return nullptr;
   CmmSimpleDecl * field = nullptr;
   if (e->kind == simpleName && e->item_decl != nullptr && is_field (e->item_decl)) field = convSimpleDecl (e->item_decl);
   else if (e->kind == fieldExpr || e->kind == ptrFieldExpr) field = access_field (e->toAccessExpr (), false);
   if (field == nullptr || ! is_field (field)) return nullptr;
   long unit_off = 0, unit_size = 0, shift = 0, width = 0;
   return c_bit_field (field, unit_off, unit_size, shift, width) ? field : nullptr;
}

void AsmModule::load_bits (int t, Memory m, CmmSimpleDecl * field)
{
   long unit_off = 0, unit_size = 0, shift = 0, width = 0;
   c_bit_field (field, unit_off, unit_size, shift, width);
   m.size = (int) unit_size;
   m.sign = false;
   a_load (t, m);
   CmmType * type = field->item_type;
   bool sign = ! is_unsigned_type (type) && ! is_bool_value (type) && strip_type (type) != nullptr && strip_type (type)->toEnum () == nullptr;
   a_shift_ri (true, t, (int) (64 - shift - width));
   if (sign) a_shift_ri (false, t, (int) (64 - width));
   else a_shr_ri (t, (int) (64 - width));
}

/* the value in r as the bit field keeps it: the value of f.a = 9 with unsigned a : 3 is 1 */
void AsmModule::narrow_bits (int r, CmmSimpleDecl * field)
{
   long unit_off = 0, unit_size = 0, shift = 0, width = 0;
   c_bit_field (field, unit_off, unit_size, shift, width);
   if (width <= 0 || width >= 64) return;
   CmmType * type = field->item_type;
   bool sign = ! is_unsigned_type (type) && ! is_bool_value (type) && strip_type (type) != nullptr && strip_type (type)->toEnum () == nullptr;
   a_shift_ri (true, r, (int) (64 - width));
   if (sign) a_shift_ri (false, r, (int) (64 - width));
   else a_shr_ri (r, (int) (64 - width));
}

void AsmModule::store_bits (Memory m, int r, CmmSimpleDecl * field)
{
   long unit_off = 0, unit_size = 0, shift = 0, width = 0;
   c_bit_field (field, unit_off, unit_size, shift, width);
   if (m.base == r10 || m.base == r11 || r == r10) fail ("Bit field " + field->item_name + ": no register (asm)");
   m.size = (int) unit_size;
   m.sign = false;
   if (unit_size > 4)
   {
      // a unit of 64 bits (uint64_t present : 1; of the page tables of ToaruOS): the mask does not
      // fit an immediate value - the bits of old ^ (value << shift) outside the field are shifted out
      a_mov_rr (r11, r);
      if (shift > 0) a_shift_ri (true, r11, (int) shift);
      a_load (r10, m);
      a_op_rr (OP_XOR, r11, r10);
      if (64 - shift - width > 0) a_shift_ri (true, r11, (int) (64 - shift - width));
      if (64 - width > 0) a_shr_ri (r11, (int) (64 - width));
      if (shift > 0) a_shift_ri (true, r11, (int) shift);
      a_op_rr (OP_XOR, r11, r10);
      a_store (m, r11);
      return;
   }
   long long mask = ((1LL << width) - 1) << shift;
   if (mask & 0x80000000LL) mask = mask | ~ 0xFFFFFFFFLL;   // imm32 with a sign (the upper half of the unit is zero)
   // new = old ^ ((old ^ (value << shift)) & mask)
   a_mov_rr (r11, r);
   if (shift > 0) a_shift_ri (true, r11, (int) shift);
   a_load (r10, m);
   a_op_rr (OP_XOR, r11, r10);
   a_op_ri (OP_AND, r11, mask);
   a_op_rr (OP_XOR, r11, r10);
   a_store (m, r11);
}

void AsmModule::load_lv (int t, Memory m, CmmType * type, CmmExpr * e)
{
   if (CmmSimpleDecl * bf = bit_field_of (e)) load_bits (t, m, bf);
   else load (t, m, type);
}

void AsmModule::store_lv (Memory m, int r, CmmType * type, CmmExpr * e)
{
   if (CmmSimpleDecl * bf = bit_field_of (e)) store_bits (m, r, bf);
   else store (m, r, type);
}

void AsmModule::store (Memory m, int r, CmmType * type)
{
   if (is_float_type (type))
   {
      // float: cvtsd2ss do 4 bajtu; v r zustane hodnota zaokrouhlena na float (double)
      a_movq_xr (0, r);
      a_cvt_x (false, 0);
      a_movq_rx (r, 0);
      m.size = 4;
      a_store (m, r);
      a_cvt_x (true, 0);
      a_movq_rx (r, 0);
      return;
   }
   m.size = scalar_size (type);
   if (is_bool_value (type))
   {
      // bool: nenulove => 1 (jako v C - i kdyz hodnota nebyla prevedena)
      a_test_rr (r, r);
      a_setcc (C_NE, r);
   }
   a_store (m, r);
}

/* ======================================================================

   Vyrazy: gen (e, t, avail) - hodnota e do registru t

   ====================================================================== */


void AsmModule::gen (CmmExpr * e, int t, int avail)
{
   // f <T> as a value - the address of an instance of a function template (comp.cc, tpl_value)
   if (e->kind == templateName && e->toTemplateName ()->left != nullptr && e->item_decl != nullptr &&
       e->item_decl->template_decl == nullptr && e->toTemplateName ()->left->item_decl == e->item_decl &&
       e->item_decl->toSimpleDecl () != nullptr)
   {
      gen (e->toTemplateName ()->left, t, avail);
      return;
   }
   if (e->kind == globalName && global_inner (e) != nullptr) { gen (global_inner (e), t, avail); return; }
   // QTypeInfo <T>::isLarge ... of Qt: the value computed by the parser (comp.cc lib_typeinfo_value)
   if (e->kind == compoundName && cmm_lib_main != "")
   {
      long long tv = 0;
      int tk = cpp_lib_typeinfo (e, tv);
      if (tk == 1) { a_mov_ri (t, tv); return; }
      if (tk == 2) fail ("QTypeInfo: the value for this type is not known, line " + IntToStr (e->src_line));
   }
   if (CmmExpr * ft = flags_test (e)) { gen (ft, t, avail); return; }
   avail |= bit (t);
   CmmKind kind = e->kind;

   if (e->is_imm)
   {
      a_mov_ri (t, e->imm_value);
      return;
   }

   // va_start / va_arg (before the plans of the calls of C++: gen_va)
   if (e != nullptr && e->kind == callExpr && e->toCallExpr ()->left != nullptr && e->toCallExpr ()->left->kind == simpleName)
   {
      string vn = get_simple_name (e->toCallExpr ()->left);
      if (vn == "__cm_va_start" || vn == "__cm_va_arg_addr") { gen_va (vn == "__cm_va_start", e->toCallExpr (), t, avail); return; }
   }
   if (e != nullptr && e->kind == callExpr && lib_scalar_swap (e->toCallExpr (), t, avail, true)) return;   // swap (a, b) of two scalars
   if (CmmExpr * moved = cpp_lib_move_arg (e)) { count_expr (moved); gen (moved, t, avail); return; }   // std::move (x)
   if (CmmExpr * oc = lib_operator_call (e)) { count_expr (oc); gen (oc, t, avail); return; }   // operator == (a, b)
   if (cpp_gen (e, t, avail, false)) return;   // tridy C++ (Qt): plan volani (instr-asm-cpp.inc)

   switch (kind)
   {
      case compoundName:
      case simpleName:
      {
         if (e->item_decl != nullptr && (is_field (e->item_decl) || is_static_field (e->item_decl)))
         {
            // polozka v metode (this->x), staticka polozka T::x
            gen_addr (e, t, avail);
            if (! is_aggregate (e->item_type)) load_lv (t, mem_reg (t), e->item_type, e);
            return;
         }
         AsmVar * v = var_of (e->item_decl);
         if (v == nullptr)
         {
            // Arrays from included sources decay to pointers here (specialCaseMap,
            // uc_properties), not only in gen_addr. Create their data on first use.
            if (cmm_lib_main != "" && e->item_decl != nullptr)
               if (CmmSimpleDecl * cd = convSimpleDecl (e->item_decl))
                  if (! cd->is_function && member_class (cd) == nullptr &&
                      lib_data_here (cd))
                  {
                     global_variable (cd, true);
                     v = var_of (cd);
                     if (! is_ref_decl (cd) && (object_needs (cd->item_type, true) || object_needs (cd->item_type, false)))
                        global_objects.add (cd);
                  }
            if (v == nullptr)
            {
            // funkce jako hodnota (ukazatel na funkci)
            CmmSimpleDecl * f = convSimpleDecl (e->item_decl);
            string name = get_simple_name (e);
            if (f != nullptr && f->is_function && member_class (f) != nullptr)   // i staticka (&T::s)
            {
               // &T::f - ukazatel na metodu (comp.cc fix_member_pointer): funkce T_f (this, ...)
               // a method of a class of a library (& QAction::triggered): the address the library
               // itself has, from the global offset table
               if (cmm_lib_main != "" && cmm_lib_file (f->src_file) && ! f->virtual_method && f->body == nullptr && cpp_symbol (f) != "" &&
                   ! lib_symbol_labels.contains (cpp_symbol (f)) && ! func_labels.contains (cpp_symbol (f)))
               {
                  a_got_extern (t, cpp_symbol (f));
                  return;
               }
               Memory m; m.base = NO_REG; m.label = method_value_label (f);
               a_lea (t, m);
               return;
            }
            // (the name of an instance bound by tpl_value, f <T> as a value: the instance was renamed
            // later to its symbol, _Z10twice_chari - the name of the declaration)
            if (f != nullptr && f->is_function && ! is_defined_function (name) && is_defined_function (f->item_name))
               name = f->item_name;
            if (f != nullptr && f->is_function)
            {
               // a function of a library header as a value (stream << hex, qAddPostRoutine (f)):
               // its symbol
               if (cmm_lib_main != "" && cmm_lib_file (f->src_file) && ! is_defined_function (name) && cpp_symbol (f) != "")
               {
                  string fs = cpp_symbol (f);
                  lib_lazy_use (fs);
                  if (lib_symbol_labels.contains (fs)) { Memory m; m.base = NO_REG; m.label = lib_symbol_labels.get (fs); a_lea (t, m); }
                  else if (func_labels.contains (fs)) { Memory m; m.base = NO_REG; m.label = func_labels.get (fs); a_lea (t, m); }
                  else a_lea_extern (t, fs);
                  return;
               }
               if (is_defined_function (name))
               {
                  Memory m; m.base = NO_REG; m.label = func_label (name);
                  a_lea (t, m);
               }
               else a_lea_extern (t, name);
               return;
            }
            // const T x = value; in a header of the program (const str_size_type str_npos =
            // string::npos; of utils/str.h): a constant of every unit, not a variable of another one
            if (cmm_lib_main != "" && cmm_imacros != "" && e->item_decl != nullptr && cmm_lib_file (e->item_decl->src_file))
               if (CmmSimpleDecl * cd = convSimpleDecl (e->item_decl))
                  if (CmmExpr * cv = simple_init (cd))
                  {
                     long long cval = 0;
                     if (! is_aggregate (cd->item_type) && class_of_type (cd->item_type) == nullptr && ! is_real_type (cd->item_type) &&
                         ! is_pointer_type (cd->item_type) && const_value (cv, cval))
                     {
                        a_mov_ri (t, cval);
                        return;
                     }
                  }
            if (is_extern_var (e->item_decl))
            {
               a_lea_extern (t, extern_var_name (e));   // adresa promenne z jineho souboru (stdout)
               if (! is_array_type (e->item_type) && ! is_aggregate (e->item_type))
                  load (t, mem_reg (t), e->item_type);
               return;
            }
            // static const double Q_PI = 3.14...; static const int QLAYOUTSIZE_MAX = ...; of a
            // library header: the value
            if (cmm_lib_main != "" && e->item_decl != nullptr && cmm_lib_file (e->item_decl->src_file))
               if (CmmSimpleDecl * cd = convSimpleDecl (e->item_decl))
                  if (CmmExpr * cv = simple_init (cd))
                     if (! is_aggregate (cd->item_type))
                     {
                        count_expr (cv);
                        gen (cv, t, avail);
                        convert (t, cv->item_type, cd->item_type);
                        return;
                     }
            fail ("Unknown variable " + name + ", line " + IntToStr (e->src_line));
            }
         }
         Memory m = var_mem (v);
         if (v->is_array || (is_value_type (e->item_type) && ! v->is_ref)) a_lea (t, m);
         else if (v->is_ref)
         {
            a_load (t, m);
            if (! is_aggregate (e->item_type))
               load (t, mem_reg (t), e->item_type);
         }
         else load (t, m, e->item_type);
         return;
      }

      case thisExpr:
         load_this (t);
         return;

      case fieldExpr:
      case ptrFieldExpr:
         gen_addr (e, t, avail);
         if (! is_aggregate (e->item_type))
            load_lv (t, mem_reg (t), e->item_type, e);
         return;

      case newExpr:
         gen_new (e->toNewExpr (), t, avail);
         return;

      case deleteExpr:
         gen_delete (e->toDeleteExpr (), t, avail);
         return;

      case modernCastExpr:
         gen_modern_cast (e->toModernCastExpr (), t, avail, false);
         return;

      case stringValue:
      {
         int n = new_label ();
         a_string_const (n, string_text (e->toStringValue ()));
         Memory m; m.base = NO_REG; m.label = n;
         a_lea (t, m);
         return;
      }

      case subexprExpr:
         gen (e->toSubexprExpr ()->param, t, avail);
         return;

      case castExpr:
      {
         CmmCastExpr * c = e->toCastExpr ();
         if (cmm_lib_main != "")
         {
            CmmExpr * inner = strip_parens (e);   // (const T &) x: the object x
            if (inner != e) { count_expr (inner); gen_addr (inner, t, avail); return; }
         }
         gen (c->right, t, avail);
         CmmType * to = e->item_type;
         if (CmmSubexprExpr * s = c->left->toSubexprExpr ())   // (value_t) d - typ z typedef
            if (s->param != nullptr && (s->ptr == nullptr || s->ptr->first == nullptr))
               to = spec_type (s->param);
         // (I *) d of class D : A, I - as static_cast: the place of the second base (back: (D *) i)
         if (long up = second_base_adj (to, c->right->item_type)) { add_base_adj (t, up); return; }
         if (long down = second_base_adj (c->right->item_type, to))
         {
            int skip = new_label ();
            a_test_rr (t, t);
            a_jcc (C_E, skip);
            a_op_ri (OP_SUB, t, down);
            a_bind (skip);
            return;
         }
         if (is_real_type (c->right->item_type) || is_real_type (to))
         {
            convert (t, c->right->item_type, to);   // (int) d, (double) i, (float) d
            return;
         }
         // (char) x, (unsigned char) x, (int) x, (uint32_t) x, ... - oriznuti na sirku typu
         if (CmmSubexprExpr * s = c->left->toSubexprExpr ())
            if (s->param != nullptr && (s->ptr == nullptr || s->ptr->first == nullptr))
            {
               if (is_char_type (s->param) && ! is_unsigned_char (s->param)) a_movsx8 (t);
               else fit_int (t, spec_type (s->param), false);   // i typedef (uint32_t)
            }
         return;
      }

      case indexExpr:
      case derefExpr:
         gen_addr (e, t, avail);
         if (! is_aggregate (e->item_type))
            load (t, mem_reg (t), e->item_type);
         return;

      case addrExpr:
      {
         gen_addr (e->toAddrExpr ()->param, t, avail);
         return;
      }

      case callExpr:
         gen_call (e->toCallExpr (), t, avail);
         if (returns_ref (called_decl (e->toCallExpr ())) && ! is_aggregate (e->item_type))
            load (t, mem_reg (t), e->item_type);   // T & f (): hodnota z adresy
         return;

      case plusExpr:
         gen (e->toUnaryExpr ()->param, t, avail);
         return;

      case minusExpr:
         gen (e->toUnaryExpr ()->param, t, avail);
         if (is_real_type (e->item_type)) a_fneg (t); else { a_neg (t); normalize (t, e->item_type); }
         return;

      case bitNotExpr:
         gen (e->toUnaryExpr ()->param, t, avail);
         a_not (t);
         normalize (t, e->item_type);
         return;

      case logNotExpr:
         if (cpp_object_not (e->toUnaryExpr ()->param) != nullptr || cpp_object_value (e->toUnaryExpr ()->param, nullptr) != nullptr)
         {
            gen_bool_value (e, t, avail);   // ! object: operator ! or the conversion operator (gen_cond)
            return;
         }
         if (is_real_type (e->toUnaryExpr ()->param->item_type))
         {
            gen_bool_value (e, t, avail);   // !d (-0.0 i NaN)
            return;
         }
         gen (e->toUnaryExpr ()->param, t, avail);
         a_test_rr (t, t);
         a_setcc (C_E, t);
         return;

      case incExpr:
      case decExpr:
      case postIncExpr:
      case postDecExpr:
         gen_inc_dec (e, t, avail);
         return;

      case logAndExpr:
      case logOrExpr:
      {
         int f = new_label (), end = new_label ();
         gen_cond (e, false, f, avail);
         a_mov_ri (t, 1);
         a_jmp (end);
         a_bind (f);
         a_mov_ri (t, 0);
         a_bind (end);
         return;
      }

      case condExpr:
      {
         CmmAssignmentExpr * c = e->toAssignmentExpr ();
         int f = new_label (), end = new_label ();
         if (cmm_elvis.contains (e))
         {
            // a ?: b of GNU: a, when it is not zero, else b
            CmmType * rt = e->item_type != nullptr && ! is_real_type (c->left->item_type) && ! is_real_type (c->right->item_type) &&
                           is_pointer_type (c->left->item_type) ? c->left->item_type : e->item_type;
            gen (c->left, t, avail);
            if (is_real_type (c->left->item_type)) fail ("a ?: b with a number in floating point as a is not supported");
            a_test_rr (t, t);
            a_jcc (C_E, f);
            if (is_real_type (c->right->item_type)) to_double (t, c->left->item_type);
            else convert (t, c->left->item_type, rt);
            a_jmp (end);
            a_bind (f);
            gen (c->right, t, avail);
            if (! is_real_type (c->right->item_type)) convert (t, c->right->item_type, rt);
            a_bind (end);
            return;
         }
         gen_cond (c->left, false, f, avail);
         cpp_cond_depth ++;   // docasne objekty vetvi jen s priznakem (cpp_live_add)
         gen (c->middle, t, avail);
         convert (t, c->middle->item_type, e->item_type);
         a_jmp (end);
         a_bind (f);
         gen (c->right, t, avail);
         convert (t, c->right->item_type, e->item_type);
         cpp_cond_depth --;
         a_bind (end);
         return;
      }

      case commaExpr:
      {
         CmmBinaryExpr * b = e->toBinaryExpr ();
         gen (b->left, t, avail);
         gen (b->right, t, avail);
         return;
      }

      default:
         break;
   }

   if (kind >= assignExpr && kind <= orAssignExpr)
   {
      gen_assign (e->toBinaryExpr (), t, avail);
      normalize (t, e->toBinaryExpr ()->left->item_type);   // hodnota = ulozena hodnota
      return;
   }

   if (CmmBinaryExpr * b = e->toBinaryExpr ())
   {
      gen_binary (b, t, avail);
      if (! is_compare (kind) && kind != logAndExpr && kind != logOrExpr && kind != commaExpr)
         normalize (t, e->item_type);   // int: preteceni jako v C
      return;
   }

   fail ("Unsupported expression: " + kind_to_str (kind) + ", line " + IntToStr (e->src_line));
}

/* ------------------------------------------------------------------------ */




/* cele cislo bez znamenka (unsigned, unsigned long, size_t, uint64_t, ...): deleni,
   zbytek, posun vpravo a porovnani bez znamenka (unsigned char a short se rozsiri na int) */



static AsmBinOp op_of (CmmKind k)
{
   switch (k)
   {
      case addExpr: case addAssignExpr: return OP_ADD;
      case subExpr: case subAssignExpr: return OP_SUB;
      case mulExpr: case mulAssignExpr: return OP_IMUL;
      case bitAndExpr: case andAssignExpr: return OP_AND;
      case bitOrExpr: case orAssignExpr: return OP_OR;
      case bitXorExpr: case xorAssignExpr: return OP_XOR;
      default: return OP_CMP;
   }
}

/* ra = ra op rb (rb < 0: right_operand jako konstanta / promenna); uns - porovnani bez znamenka */
void AsmModule::emit_op (CmmKind kind, int ra, int rb, CmmExpr * right, bool uns)
{
   AsmBinOp op = is_compare (kind) ? OP_CMP : op_of (kind);
   if (! is_compare (kind) && op == OP_CMP) fail ("Unsupported operator: " + kind_to_str (kind));
   if (rb >= 0) a_op_rr (op, ra, rb);
   else if (right->is_imm) a_op_ri (op, ra, right->imm_value);
   else { Memory m = var_mem (var_of (right->item_decl)); a_op_rm (op, ra, m); }
   if (is_compare (kind)) a_setcc (uns ? unsigned_cond (cond_of (kind)) : cond_of (kind), ra);
}

/* ra = ra op rb pro deleni a posuny (rb neni rax, rdx; posun: cl); uns - bez znamenka
   (deleni: div, posun vpravo: shr) */
/* vysledek celociselne operace v registru r jako hodnota typu type (int, unsigned,
   short, char - jako v C: preteceni modulo 2^32 ...): znamenkove nebo nulami rozsireny;
   --wide-int: mezivysledky zustanou 64bitove (zkrati se az pri ulozeni do pameti) */
void AsmModule::normalize (int r, CmmType * type)
{
   if (wide_int || type == nullptr || is_real_type (type) || is_pointer_type (type) || is_array_type (type)) return;
   CmmType * t = strip_type (type);
   if (t == nullptr || (t->toSimpleType () == nullptr && t->toEnum () == nullptr)) return;
   if (scalar_size (type) >= 8) return;
   fit_int (r, type, false);
}

void AsmModule::emit_special (CmmKind kind, int ra, int rb, CmmExpr * right, bool uns, CmmType * ltype)
{
   if (is_div (kind))
   {
      if (ra != rax) a_mov_rr (rax, ra);
      if (uns) { a_op_rr (OP_XOR, rdx, rdx); a_div (rb); }
      else { a_cqo (); a_idiv (rb); }
      int res = (kind == divExpr || kind == divAssignExpr) ? rax : rdx;
      if (ra != res) a_mov_rr (ra, res);
   }
   else
   {
      bool left = kind == shlExpr || kind == shlAssignExpr;
      // pocet bitu: 32bitovy int jako instrukce x86 s 32bitovym operandem (& 31)
      int mask = ! wide_int && ltype != nullptr && ! is_pointer_type (ltype) && scalar_size (ltype) <= 4 ? 31 : 63;
      if (right->is_imm)
      {
         if (uns && ! left) a_shr_ri (ra, right->imm_value & mask);
         else a_shift_ri (left, ra, right->imm_value & mask);
      }
      else
      {
         if (rb != rcx) a_mov_rr (rcx, rb);
         if (mask == 31) a_op_ri (OP_AND, rcx, 31);
         if (uns && ! left) a_shr_rcl (ra);
         else a_shift_rcl (left, ra);
      }
   }
}

/* velikost prvku, je-li vyraz ukazatel nebo pole (aritmetika ukazatelu), jinak 0 */
long AsmModule::ptr_size (CmmExpr * e)
{
   if (e == nullptr || e->is_imm) return 0;
   if (e->kind == subexprExpr) return ptr_size (e->toSubexprExpr ()->param);
   if (is_pointer_type (e->item_type) || is_array_type (e->item_type))
      return type_size (elem_type (e->item_type));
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

void AsmModule::scale (int r, long size)
{
   if (size == 1) return;
   if (size == 2 || size == 4 || size == 8)
      a_shift_ri (true, r, size == 2 ? 1 : size == 4 ? 2 : 3);
   else
      a_imul_rri (r, r, size);
}

void AsmModule::gen_binary (CmmBinaryExpr * b, int t, int avail)
{
   CmmKind kind = b->kind;
   CmmExpr * left = b->left;
   CmmExpr * right = b->right;
   // an operator of numbers with an object of a library class (no operator of the class was
   // found): an error, not an operation with the address of the object
   if (cmm_lib_main != "" && kind != commaExpr)
      for (int side = 0; side < 2; side ++)
      {
         CmmExpr * op = side == 0 ? left : right;
         CmmType * ot = op != nullptr ? op->item_type : nullptr;
         if (ot == nullptr || is_pointer_type (ot) || is_array_type (ot)) continue;
         CmmClass * oc = class_of_type (ot);
         if (oc != nullptr && is_cpp_class (oc) && cpp_arg (op).kind == A_OBJ)
         {
            // (a class with a conversion to a number: keySequence & mask - operator int ())
            // (with a pointer on the other side - cur == it of QMap <Key, T>::erase, a QMapData::Node *
            // and an iterator: the conversion operator to that pointer, not the private operator
            // bool () of the iterator that returns false)
            CmmExpr * other = side == 0 ? right : left;
            CmmType * want = other != nullptr && other->item_type != nullptr && is_pointer_type (other->item_type) ? other->item_type : nullptr;
            if (want != nullptr)
            {
               CppType wp;
               cpp_from_type (want, wp);
               if (cpp_conv_operator (complete_class (oc), wp) == nullptr) want = nullptr;
            }
            if (cpp_truth_operator (complete_class (oc)) != nullptr)
               if (CmmExpr * ov = cpp_object_value (op, want))
               {
                  if (side == 0) left = ov; else right = ov;
                  continue;
               }
            fail ("No operator " + kind_to_str (kind) + " for an object of the class " + oc->item_name + " (asm), line " + IntToStr (b->src_line));
         }
      }

   /* plovouci carka: operandy jako double (xmm0, xmm1), float zaokrouhlit */
   if (is_real_type (left->item_type) || is_real_type (right->item_type))
   {
      if (is_compare (kind)) { gen_bool_value (b, t, avail); return; }
      AsmFOp op;
      switch (kind)
      {
         case addExpr: op = FOP_ADD; break;
         case subExpr: op = FOP_SUB; break;
         case mulExpr: op = FOP_MUL; break;
         case divExpr: op = FOP_DIV; break;
         default: fail ("Unsupported operator for float / double: " + kind_to_str (kind)); return;
      }
      int ra, rb;
      gen_pair (left, right, t, avail, ra, rb);
      to_double (ra, left->item_type);
      to_double (rb, right->item_type);
      a_fop (op, ra, rb);
      if (is_float_type (b->item_type)) a_round_f (ra);
      if (t != ra) a_mov_rr (t, ra);
      return;
   }

   /* aritmetika ukazatelu: p + n, n + p, p - n, p - q */
   if (kind == addExpr || kind == subExpr)
   {
      long ls = ptr_size (left);
      long rs = ptr_size (right);
      if ((ls > 1 && rs == 0) || (kind == addExpr && rs > 1 && ls == 0) || (kind == subExpr && ls > 1 && rs > 0))
      {
         AsmBinOp op = kind == addExpr ? OP_ADD : OP_SUB;
         if (ls > 0 && rs == 0 && right->is_imm)
         {
            gen (left, t, avail);
            a_op_ri (op, t, right->imm_value * ls);
            return;
         }
         int ra, rb;
         gen_pair (left, right, t, avail, ra, rb);
         if (ls > 0 && rs == 0) scale (rb, ls);
         else if (ls == 0) scale (ra, rs);
         a_op_rr (op, ra, rb);
         if (ls > 0 && rs > 0 && ls > 1)
         {
            // p - q: pocet prvku
            if (ls == 2 || ls == 4 || ls == 8)
               a_shift_ri (false, ra, ls == 2 ? 1 : ls == 4 ? 2 : 3);
            else if ((ls & (ls - 1)) == 0)
            {
               // elements of 16, 32, ... bytes (QPair <T *, int> in qStableSort): a shift too
               int sh = 0;
               for (long q = ls; q > 1; q = q / 2) sh ++;
               a_shift_ri (false, ra, sh);
            }
            else
            {
               // elements of another size (24 bytes of QScriptItem, 12 of QLayoutStruct): the
               // difference is a multiple of the size - a shift by the power of two in it and a
               // multiplication by the inverse of its odd part modulo 2^64 (no division: any
               // registers)
               int sh = 0;
               unsigned long long odd = (unsigned long long) ls;
               while ((odd & 1) == 0) { odd = odd / 2; sh ++; }
               unsigned long long inv = odd;
               for (int it = 0; it < 6; it ++) inv = inv * (2 - odd * inv);
               if (sh > 0) a_shift_ri (false, ra, sh);
               a_mov_ri (rb, (long long) inv);
               a_op_rr (OP_IMUL, ra, rb);
            }
         }
         if (t != ra) a_mov_rr (t, ra);
         return;
      }
   }

   // bez znamenka: deleni a porovnani podle obou operandu, posun podle leveho
   bool uns = unsigned_operands (left, is_shift (kind) ? nullptr : right);
   if (is_div (kind) || is_shift (kind))
   {
      if (is_shift (kind) && right->is_imm)
      {
         gen (left, t, avail);
         emit_special (kind, t, -1, right, uns, left->item_type);
         return;
      }
      int exclude = is_div (kind) ? (bit (rax) | bit (rdx)) : bit (rcx);
      int ra, rb;
      gen_pair (left, right, t, avail, ra, rb, exclude);
      emit_special (kind, ra, rb, right, uns, left->item_type);
      if (t != ra) a_mov_rr (t, ra);
      return;
   }

   if (simple_operand (right))
   {
      gen (left, t, avail);
      emit_op (kind, t, -1, right, uns);
      return;
   }

   int ra, rb;
   gen_pair (left, right, t, avail, ra, rb);
   emit_op (kind, ra, rb, right, uns);
   if (t != ra) a_mov_rr (t, ra);
}

/* ------------------------------------------------------------------------ */

/* l-hodnota; adresu pripadne spocita do registru areg (jinak areg = -1) */
Memory AsmModule::lvalue (CmmExpr * e, int & areg, int avail, int prefer)
{
   areg = -1;
   if (e->kind == subexprExpr) return lvalue (e->toSubexprExpr ()->param, areg, avail, prefer);
   if (e->kind == globalName && global_inner (e) != nullptr) return lvalue (global_inner (e), areg, avail, prefer);
   if (e->kind == simpleName)
   {
      AsmVar * v = var_of (e->item_decl);
      if (v == nullptr && cmm_lib_main != "" && e->item_decl != nullptr)
         if (CmmSimpleDecl * cd = convSimpleDecl (e->item_decl))
            if (! cd->is_function && member_class (cd) == nullptr &&
                lib_data_here (cd))
            {
               global_variable (cd, true);
               v = var_of (cd);
               if (! is_ref_decl (cd) && (object_needs (cd->item_type, true) || object_needs (cd->item_type, false)))
                  global_objects.add (cd);
            }
      bool member = e->item_decl != nullptr && (is_field (e->item_decl) || is_static_field (e->item_decl) ||
                                                is_extern_var (e->item_decl));
      if (v == nullptr && ! member) fail ("Unknown variable " + get_simple_name (e) + ", line " + IntToStr (e->src_line));
      if (v != nullptr && ! v->is_ref) return var_mem (v);
      // polozka tridy v metode (++ x, x += ...): adresa this + posun (gen_addr)
   }
   areg = pick (avail, prefer);
   gen_addr (e, areg, avail);
   return mem_reg (areg);
}

void AsmModule::gen_assign (CmmBinaryExpr * b, int t, int avail)
{
   CmmKind kind = b->kind;
   CmmExpr * left = b->left;
   CmmExpr * right = b->right;
   CmmType * type = left->item_type;
   if (type != nullptr && type->toReferenceDeclarator () != nullptr && is_value_type (type->toReferenceDeclarator ()->type_from))
      type = type->toReferenceDeclarator ()->type_from;   // f () = x pro T & f () (operator []): spravovany objekt
   if (is_value_type (type))
   {
      // a = b: kopie polozek, vptr leve strany zustava
      if (kind != assignExpr) fail ("Unsupported operator for objects: " + kind_to_str (kind));
      int pool = copy_is_call (type) ? (avail & CALLEE) : avail;   // adresy prezijou volani
      int r1 = pick (avail, t);
      gen (right, r1, avail);                 // adresa zdroje
      a_push (r1); depth ++;
      int r2 = pick (pool, (bit (t) & pool) ? t : -1);
      if (r2 < 0) fail ("No register available");
      gen_addr (left, r2, avail);
      int r3 = pick (pool & ~ bit (r2));
      if (r3 < 0) fail ("No register available");
      a_pop (r3); depth --;
      int tmp = pick (avail & ~ bit (r2) & ~ bit (r3));
      if (tmp < 0) fail ("No register available");
      bool d = value_is_managed (type);
      // --lib-headers: a class of the source with members of classes of C++ that have their
      // operators = (struct { QString name; ... }): those operators (code_src_assigns)
      int al = cmm_lib_main != "" && cmm_imacros != "" && ! is_cpp_class (complete_class (class_of_type (type))) ?
               src_assign_label (class_of_type (type)) : 0;
      if (al != 0)
      {
         a_push (r2); depth ++;   // (the result: the address of the target)
         { int r = rax; a_mov_rr (r, r2); } rt_arg ();
         { int r = rax; a_mov_rr (r, r3); } rt_arg ();
         for (int i = 2; i > 0; i --) { a_pop (PARAM_REGS [i - 1]); depth --; }
         CallTarget target;
         target.kind = CALL_LABEL;
         target.label = al;
         call_aligned (target);
         a_pop (r2); depth --;
      }
      else if (class_needs_assign (class_of_type (type)))
      {
         // a = b as C++: the assignment of the class (obj_assign_label); a result of a call on
         // the right side is destroyed at the end of the expression, as any temporary
         { int r = rax; a_mov_rr (r, r2); } rt_arg ();
         { int r = rax; a_mov_rr (r, r3); } rt_arg ();
         rt_label (obj_assign_label (class_of_type (type)), 2);
      }
      else if (d || (cmm_lib_main == "" && class_of_type (type) != nullptr && ! is_cpp_class (complete_class (class_of_type (type))) && has_vptr (class_of_type (type))))
      {
         // (an object without an operator = in any part: its bytes. The pointer to the table of
         // virtual methods of the target stays - Base & r = derived; r = b; is still a Derived)
         assign_range (r2, r3, 0, c_class_data_end (class_of_type (type)), class_of_type (type), tmp);
      }
      else if (class_of_type (type) != nullptr && ! is_cpp_class (complete_class (class_of_type (type))) &&
               ! class_is_managed (class_of_type (type)) &&
               c_class_data_end (class_of_type (type)) < class_size (class_of_type (type)))
      {
         // a plain object with padding at its end: a derived class may have members there
         // (struct Mid : Base { char c; }; struct Deep : Mid { char d; }; - d in the padding
         // of Mid; Mid & r = deep; r = m; wrote over d) - the bytes of its data only
         assign_range (r2, r3, 0, c_class_data_end (class_of_type (type)), class_of_type (type), tmp);
      }
      else
         copy_value (r2, r3, type, tmp);
      if (t != r2) a_mov_rr (t, r2);
      return;
   }
   if (CmmExpr * ov = cpp_object_value (right, type)) right = ov;   // p = atomicPointer;
   int special = (is_div (kind) ? bit (rax) | bit (rdx) : 0) | (is_shift (kind) ? bit (rcx) : 0);

   // adresa leve strany musi prezit vypocet prave
   AsmVar * lv = left->kind == simpleName ? var_of (left->item_decl) : nullptr;
   bool simple_left = lv != nullptr && ! lv->is_ref;
   int areg = -1;
   Memory mem;
   bool pushed = false;

   if (simple_left)
   {
      mem = var_mem (lv);
   }
   else
   {
      int hold = avail & ~ right->used_regs & ~ bit (t) & ~ special;
      int r = pick (hold);
      if (r >= 0 && pick (avail & ~ bit (r)) >= 0)
      {
         areg = r;
         gen_addr (left, areg, avail);
      }
      else
      {
         int rt = pick (avail, t);
         gen_addr (left, rt, avail);
         a_push (rt); depth ++;
         pushed = true;
      }
   }

   int avail2 = areg >= 0 ? avail & ~ bit (areg) : avail;
   int rv = pick (avail2 & ~ special, t);
   if (rv < 0) fail ("No register available");
   if (! (kind == assignExpr && right->is_imm))
      gen (right, rv, avail2);

   if (pushed)
   {
      areg = pick (avail2 & ~ bit (rv) & ~ special);
      if (areg < 0) fail ("No register available");
      a_pop (areg); depth --;
   }
   if (areg >= 0) mem = mem_reg (areg);

   bool real = is_real_type (type) || is_real_type (right->item_type);
   if (kind == assignExpr)
   {
      if (right->is_imm && right->imm_value >= MIN_32_INT && right->imm_value <= MAX_32_INT &&
          ! is_char_type (type) && ! real && bit_field_of (left) == nullptr)
      {
         mem.size = scalar_size (type);
         long long iv = c_int_fit (right->imm_value, type);   // bool b = 256 => 1, char c = 300
         a_store_imm (mem, iv);
         a_mov_ri (t, iv);
         return;
      }
      if (right->is_imm) a_mov_ri (rv, right->imm_value);
      convert (rv, right->item_type, type);
      store_lv (mem, rv, type, left);
      if (t != rv) a_mov_rr (t, rv);
      if (CmmSimpleDecl * bf = bit_field_of (left)) narrow_bits (t, bf);   // (the value of the assignment: the stored bits)
      return;
   }

   if (real)
   {
      // x op= y v plovouci carce (i int op= double): x = (typ x) ((double) x op (double) y)
      int rx = pick (avail2 & ~ bit (rv) & ~ special);
      if (rx < 0) fail ("No register available");
      if (right->is_imm) a_mov_ri (rv, right->imm_value);
      AsmFOp op;
      switch (kind)
      {
         case addAssignExpr: op = FOP_ADD; break;
         case subAssignExpr: op = FOP_SUB; break;
         case mulAssignExpr: op = FOP_MUL; break;
         case divAssignExpr: op = FOP_DIV; break;
         default: fail ("Unsupported operator for float / double: " + kind_to_str (kind)); return;
      }
      load (rx, mem, type);
      to_double (rx, type);
      to_double (rv, right->item_type);
      a_fop (op, rx, rv);
      if (is_real_type (type))
      {
         if (is_float_type (type)) a_round_f (rx);
      }
      else
      {
         a_cvt_d2i (rx);
         if (is_char_type (type)) a_movsx8 (rx);
      }
      store (mem, rx, type);
      if (t != rx) a_mov_rr (t, rx);
      return;
   }

   // p += n, p -= n: krok podle velikosti prvku
   if ((kind == addAssignExpr || kind == subAssignExpr) && ptr_size (left) > 1)
      scale (rv, ptr_size (left));

   // x op= y: x = x op y
   int rx = pick (avail2 & ~ bit (rv) & ~ special);
   if (rx < 0) fail ("No register available");
   load_lv (rx, mem, type, left);
   bool uns = unsigned_operands (left, is_shift (kind) ? nullptr : right);
   if (is_div (kind) || is_shift (kind))
      emit_special (kind, rx, rv, right, uns, type);
   else
      emit_op (kind, rx, rv, right, uns);
   store_lv (mem, rx, type, left);
   if (t != rx) a_mov_rr (t, rx);
   if (CmmSimpleDecl * bf = bit_field_of (left)) narrow_bits (t, bf);
}

void AsmModule::gen_inc_dec (CmmExpr * e, int t, int avail)
{
   if (is_real_type (e->item_type)) { gen_real_inc_dec (e, t, avail); return; }
   CmmKind kind = e->kind;
   CmmExpr * p = (kind == incExpr || kind == decExpr) ? e->toUnaryExpr ()->param : e->toPostfixExpr ()->left;
   bool inc = kind == incExpr || kind == postIncExpr;
   bool post = kind == postIncExpr || kind == postDecExpr;
   int areg;
   Memory mem = lvalue (p, areg, avail & ~ bit (t), -1);
   // ukazatel: krok podle velikosti prvku
   long step = 1;
   if (is_pointer_type (p->item_type)) step = type_size (elem_type (p->item_type));
   if (CmmSimpleDecl * bf = bit_field_of (p))
   {
      load_bits (t, mem, bf);
      a_op_ri (inc ? OP_ADD : OP_SUB, t, step);
      store_bits (mem, t, bf);
      if (post) a_op_ri (inc ? OP_SUB : OP_ADD, t, step);
      else narrow_bits (t, bf);
      return;
   }
   mem.size = scalar_size (p->item_type);
   if (post) load (t, mem, p->item_type);
   a_op_mi (inc ? OP_ADD : OP_SUB, mem, step);
   if (! post) load (t, mem, p->item_type);
}

/* d ++, -- d (double, float): x = x +- 1.0 */
void AsmModule::gen_real_inc_dec (CmmExpr * e, int t, int avail)
{
   CmmKind kind = e->kind;
   CmmExpr * p = (kind == incExpr || kind == decExpr) ? e->toUnaryExpr ()->param : e->toPostfixExpr ()->left;
   bool inc = kind == incExpr || kind == postIncExpr;
   bool post = kind == postIncExpr || kind == postDecExpr;
   int areg;
   Memory mem = lvalue (p, areg, avail & ~ bit (t), -1);
   int free_regs = avail & ~ bit (t) & ~ (areg >= 0 ? bit (areg) : 0);
   int rn = pick (free_regs);
   int r1 = pick (free_regs & ~ bit (rn));
   if (rn < 0 || r1 < 0) fail ("No register available");
   load (rn, mem, p->item_type);
   if (post) a_mov_rr (t, rn);
   a_mov_ri (r1, double_bits (1.0));
   a_fop (inc ? FOP_ADD : FOP_SUB, rn, r1);
   if (is_float_type (p->item_type)) a_round_f (rn);
   store (mem, rn, p->item_type);
   if (! post) a_mov_rr (t, rn);
}

/* ------------------------------------------------------------------------ */

/* operator == (a, b) - a function that is an operator called by its name (inline bool operator !=
   (QChar c1, QChar c2) { return ! operator == (c1, c2); } of Qt): the expression a == b */
CmmExpr * AsmModule::lib_operator_call (CmmExpr * e)
{
   CmmCallExpr * call = e != nullptr && cmm_lib_main != "" ? e->toCallExpr () : nullptr;
   if (call == nullptr || call->left == nullptr || call->left->kind != specialName || call->param_list == nullptr) return nullptr;
   if (lib_operator_calls.contains (e)) return lib_operator_calls.get (e);
   CmmExpr * result = nullptr;
   if (CmmBinaryExpr * b = cpp_lib_operator_expr (call))
   {
      parser_cpp_node (b, nullptr, cpp_current_class);   // the operator and its type
      if (b->item_type == nullptr) b->item_type = e->item_type;
      result = b;
   }
   lib_operator_calls.store (e, result);
   return result;
}

/* emit = false: only the question */
bool AsmModule::lib_scalar_swap (CmmCallExpr * call, int t, int avail, bool emit)
{
   // using std::swap; swap (a, b); of qSwap <T> with a pointer or an integer: std::swap is a function
   // template of the C++ library (the parser finds no swap, or a template for another class -
   // swap (QPair <A, B> &, QPair <A, B> &)): the two values are exchanged here
   if (cmm_lib_main != "" && call != nullptr && call->left != nullptr && call->left->kind == simpleName && get_simple_name (call->left) == "swap" &&
       call->param_list != nullptr && call->param_list->first != nullptr && call->param_list->first->next != nullptr &&
       call->param_list->first->next->next == nullptr)
   {
      CmmSimpleDecl * sd = call->left->item_decl != nullptr ? call->left->item_decl->toSimpleDecl () : nullptr;
      CmmExpr * a0 = call->param_list->first->toExpr ();
      CmmExpr * a1 = call->param_list->first->next->toExpr ();
      // (or a swap of two objects of a class of Qt, Q_DECLARE_SHARED: for two scalars any swap is this one)
      if ((call->left->item_decl == nullptr || sd != nullptr) && a0 != nullptr && a1 != nullptr)
      {
         CmmType * t0 = strip_ref (a0->item_type);
         CmmType * t1 = strip_ref (a1->item_type);
         long n0 = t0 == nullptr ? 0 : is_pointer_type (t0) ? 8 : c_type_size (t0);
         long n1 = t1 == nullptr ? 0 : is_pointer_type (t1) ? 8 : c_type_size (t1);
         bool scalar = t0 != nullptr && t1 != nullptr && class_of_type (t0) == nullptr && class_of_type (t1) == nullptr &&
                       ! is_real_type (t0) && ! is_real_type (t1) && n0 == n1 && (n0 == 1 || n0 == 2 || n0 == 4 || n0 == 8);
         if (scalar && ! emit) return true;
         if (scalar)
         {
            count_expr (a0);
            count_expr (a1);
            int pool = avail | CALLER;
            int r1 = pick (pool, t);
            gen_addr (a0, r1, pool);
            a_push (r1); depth ++;
            int r2 = pick (pool, t);
            gen_addr (a1, r2, pool);
            int r3 = pick (pool & ~ bit (r2));
            int tmp = pick (pool & ~ bit (r2) & ~ bit (r3));
            if (r2 < 0 || r3 < 0 || tmp < 0) fail ("No register available");
            a_pop (r3); depth --;
            Memory m3 = mem_reg (r3); m3.size = n0;
            Memory m2 = mem_reg (r2); m2.size = n0;
            a_load (tmp, m3);
            a_push (tmp);
            a_load (tmp, m2);
            a_store (m3, tmp);
            a_pop (tmp);
            a_store (m2, tmp);
            a_mov_ri (t, 0);
            return true;
         }
         // (a template that is only a pattern has no code)
         if (sd != nullptr && sd->template_decl != nullptr && lib_lazy_coding) fail ("Call of swap: no instance of the function template for these arguments");
      }
   }
   return false;
}

/* va_start: the va_list of this function (gp_offset, fp_offset, overflow_arg_area,
   reg_save_area), its address is the value; va_arg: the address of the next argument of the type
   of the second argument (T *), from the saved registers or from the stack of the caller */
void AsmModule::gen_va (bool start, CmmCallExpr * call, int t, int avail)
{
   if (a_va_aapcs ()) { gen_va_aapcs (start, call, t, avail); return; }
   if (start)
   {
      if (va_save_off == 0) fail ("va_start in a function without ...");
      Memory s = mem_reg (rbp); s.offset = va_struct_off; s.size = 4;
      a_mov_ri (t, 8 * va_gp);
      a_store (s, t);
      s.offset = va_struct_off + 4;
      a_mov_ri (t, 48 + 16 * va_fp);
      a_store (s, t);
      Memory o = mem_reg (rbp); o.offset = 16 + 8 * va_stack;
      a_lea (t, o);
      s.offset = va_struct_off + 8; s.size = 8;
      a_store (s, t);
      Memory r = mem_reg (rbp); r.offset = va_save_off;
      a_lea (t, r);
      s.offset = va_struct_off + 16;
      a_store (s, t);
      Memory v = mem_reg (rbp); v.offset = va_struct_off;
      a_lea (t, v);
      return;
   }
   CmmItemSect * pl = call->param_list;
   CmmExpr * ap = pl != nullptr && pl->first != nullptr ? pl->first->toExpr () : nullptr;
   CmmExpr * te = ap != nullptr && ap->next != nullptr ? ap->next->toExpr () : nullptr;
   if (ap == nullptr || te == nullptr || te->item_type == nullptr) fail ("va_arg: the argument or its type is missing");
   CmmType * at = elem_type (te->item_type);
   if (at == nullptr) fail ("va_arg: the type is not known");
   bool real = is_real_type (at);
   if (! real && (is_value_type (at) || is_object_type (at)) && ! is_pointer_type (at))
      fail ("va_arg: an object by value is not supported (asm)");
   count_expr (ap);
   gen (ap, t, avail);   // t = the address of the va_list
   int x = pick (avail & ~ bit (t), -1);
   if (x < 0) fail ("No register available (va_arg)");
   long field = real ? 4 : 0;
   long limit = real ? 176 : 48;
   long step = real ? 16 : 8;
   int over = new_label (), done = new_label ();
   Memory f = mem_reg (t); f.offset = field; f.size = 4; f.sign = false;
   a_load (x, f);
   a_op_ri (OP_CMP, x, limit);
   a_jcc (C_AE, over);
   a_op_ri (OP_ADD, x, step);
   a_store (f, x);
   a_op_ri (OP_SUB, x, step);
   Memory rs = mem_reg (t); rs.offset = 16; rs.size = 8;
   a_op_rm (OP_ADD, x, rs);   // reg_save_area + offset
   a_mov_rr (t, x);
   a_jmp (done);
   a_bind (over);
   Memory ov = mem_reg (t); ov.offset = 8; ov.size = 8;
   a_load (x, ov);
   a_op_mi (OP_ADD, ov, 8);
   a_mov_rr (t, x);
   a_bind (done);
}

/* va_list of AAPCS64 (ARM64): void * __stack, void * __gr_top, void * __vr_top, int __gr_offs,
   int __vr_offs - over the same register save area (x0 .. x5 at 0 .. 40, d0 .. d7 at 48, 64, ..
   160) and the arguments on the stack from [rbp + 16] (x6, x7 stored there by the start of the
   function, then the stack of the caller): the general registers are 6 here, a va_arg of a
   function of gcc reads the rest from __stack as the next ones. A va_list given to a function
   of gcc (vsnprintf of libstdc++) is read by it, one of gcc is read by va_arg here. */
void AsmModule::gen_va_aapcs (bool start, CmmCallExpr * call, int t, int avail)
{
   if (start)
   {
      if (va_save_off == 0) fail ("va_start in a function without ...");
      Memory s = mem_reg (rbp); s.size = 8;
      Memory o = mem_reg (rbp); o.offset = 16 + 8 * va_stack;
      a_lea (t, o);
      s.offset = va_struct_off;            // __stack
      a_store (s, t);
      Memory g = mem_reg (rbp); g.offset = va_save_off + 48;
      a_lea (t, g);
      s.offset = va_struct_off + 8;        // __gr_top
      a_store (s, t);
      Memory v = mem_reg (rbp); v.offset = va_save_off + 176;
      a_lea (t, v);
      s.offset = va_struct_off + 16;       // __vr_top
      a_store (s, t);
      s.size = 4;
      a_mov_ri (t, 8 * va_gp - 48);
      s.offset = va_struct_off + 24;       // __gr_offs
      a_store (s, t);
      a_mov_ri (t, 16 * va_fp - 128);
      s.offset = va_struct_off + 28;       // __vr_offs
      a_store (s, t);
      Memory l = mem_reg (rbp); l.offset = va_struct_off;
      a_lea (t, l);
      return;
   }
   CmmItemSect * pl = call->param_list;
   CmmExpr * ap = pl != nullptr && pl->first != nullptr ? pl->first->toExpr () : nullptr;
   CmmExpr * te = ap != nullptr && ap->next != nullptr ? ap->next->toExpr () : nullptr;
   if (ap == nullptr || te == nullptr || te->item_type == nullptr) fail ("va_arg: the argument or its type is missing");
   CmmType * at = elem_type (te->item_type);
   if (at == nullptr) fail ("va_arg: the type is not known");
   bool real = is_real_type (at);
   if (! real && (is_value_type (at) || is_object_type (at)) && ! is_pointer_type (at))
      fail ("va_arg: an object by value is not supported (asm)");
   count_expr (ap);
   gen (ap, t, avail);   // t = the address of the va_list
   int x = pick (avail & ~ bit (t), -1);
   if (x < 0) fail ("No register available (va_arg)");
   long field = real ? 28 : 24;       // __vr_offs / __gr_offs
   long top = real ? 16 : 8;          // __vr_top / __gr_top
   long step = real ? 16 : 8;
   int over = new_label (), done = new_label ();
   Memory f = mem_reg (t); f.offset = field; f.size = 4; f.sign = true;
   a_load (x, f);                     // offs (negative: in the registers)
   a_op_ri (OP_CMP, x, 0);
   a_jcc (C_GE, over);
   a_op_ri (OP_ADD, x, step);
   a_store (f, x);
   a_op_ri (OP_CMP, x, 0);
   a_jcc (C_G, over);                 // (the last register was used before)
   a_op_ri (OP_SUB, x, step);
   Memory tp = mem_reg (t); tp.offset = top; tp.size = 8;
   a_op_rm (OP_ADD, x, tp);           // top + offs
   a_mov_rr (t, x);
   a_jmp (done);
   a_bind (over);
   Memory ov = mem_reg (t); ov.offset = 0; ov.size = 8;
   a_load (x, ov);                    // __stack
   a_op_mi (OP_ADD, ov, 8);
   a_mov_rr (t, x);
   a_bind (done);
}

void AsmModule::gen_call (CmmCallExpr * call, int t, int avail)
{
   // the check of Q_OBJECT in qobject_cast <T> (a member template called with a null pointer,
   // only for the compiler): no code
   if (cmm_lib_main != "")
   {
      // (the instance of the member template has the name of the argument, also mangled:
      // _ZNK6QTimer33qt_check_for_QOBJECT_macro_QTimerERKS_)
      string called = "";
      if (CmmSimpleDecl * cd = called_decl (call)) called = cd->item_name;
      if (call->left != nullptr)
         if (CmmAccessExpr * acc = call->left->toAccessExpr ())
            if (acc->field_name != nullptr) called += " " + get_simple_name (acc->field_name);
      if (called.find ("qt_check_for_QOBJECT_macro") != string::npos) { a_mov_ri (t, 0); return; }
   }
   // va_start / va_arg of a function with ... (the macros of cmm-front.cc: (v) = __cm_va_start (),
   // * (T *) __cm_va_arg_addr (v, (T *) 0)): the va_list of the ABI of System V x86-64
   if (call->left != nullptr && call->left->kind == simpleName)
   {
      string vn = get_simple_name (call->left);
      if (vn == "__cm_va_start" || vn == "__cm_va_arg_addr")
      {
         gen_va (vn == "__cm_va_start", call, t, avail);
         return;
      }
   }
   // p->~T () (the parser and the text of an instance of a template write it as p->__cm_destroy ()):
   // the destructor of the class of the object, nothing for a class without one
   if (call->left != nullptr)
      if (CmmAccessExpr * da = call->left->toAccessExpr ())
         if (da->field_name != nullptr && da->item_decl == nullptr && da->field_name->item_decl == nullptr &&
             get_simple_name (da->field_name) == "__cm_destroy" && da->left != nullptr)
         {
            bool arrow = da->kind == ptrFieldExpr;
            CmmClass * dc = arrow ? class_of_ptr (da->left->item_type) : class_of_type (da->left->item_type);
            dc = complete_class (dc);
            // (a type that is no class, named by a typedef of a pointer to a function: nothing)
            if (dc == nullptr && arrow)
               if (CmmType * et = elem_type (da->left->item_type))
                  if (class_of_type (et) == nullptr) { a_mov_ri (t, 0); return; }
            // (a class of the source without a destructor, p->~UsageInfo () in a method of
            // QList <UsageInfo>: nothing)
            if (dc != nullptr && ! is_cpp_class (dc) && ! needs_dtor (dc)) { a_mov_ri (t, 0); return; }
            // a class of the source with a destructor (p->~QModifKeyName () in a method of
            // QList <QModifKeyName>): its destructor
            if (dc != nullptr && ! is_cpp_class (dc) && needs_dtor (dc))
            {
               int rd = pick ((avail | CALLER) & CALLEE & avail, -1);
               if (rd < 0) fail ("No register available (explicit destructor)");
               count_expr (da->left);
               if (arrow) gen (da->left, rd, avail);
               else gen_addr (da->left, rd, avail);
               SelfArg dself;
               dself.mode = SELF_REG;
               dself.reg = rd;
               Sequence <CmmExpr *> dnone;
               CallTarget dtarget;
               dtarget.kind = CALL_LABEL;
               dtarget.label = dtor_label (dc);
               emit_call (dself, dnone, nullptr, dtarget, avail & ~ bit (rd));
               a_mov_ri (t, 0);
               return;
            }
            if (dc == nullptr || ! is_cpp_class (dc)) fail ("Explicit call of a destructor: the class of the object is not known");
            count_expr (da->left);
            if (arrow) gen (da->left, rax, avail | CALLER);
            else gen_addr (da->left, rax, avail | CALLER);
            if (cpp_needs_dtor (dc)) cpp_dtor_at (dc, rax);
            a_mov_ri (t, 0);
            return;
         }
   if (lib_placement_new (call, t, avail)) return;   // new (p) T (x) (instr-asm-cpp.inc)
   // __builtin_ctz (v), __builtin_ctzll (v) of qCountTrailingZeroBits: the number of zero bits
   // below the lowest one (a loop over the bits; v is not zero)
   if (cmm_lib_main != "" && call->left != nullptr && call->left->kind == simpleName && call->left->item_decl == nullptr &&
       (get_simple_name (call->left) == "__builtin_ctz" || get_simple_name (call->left) == "__builtin_ctzll") &&
       call->param_list != nullptr && call->param_list->first != nullptr && call->param_list->first->next == nullptr &&
       call->param_list->first->toExpr () != nullptr)
   {
      bool wide = get_simple_name (call->left) == "__builtin_ctzll";
      CmmExpr * x = call->param_list->first->toExpr ();
      count_expr (x);
      int pool = avail | CALLER;
      int r1 = pick (pool, t);
      gen (x, r1, pool);
      int r2 = pick (pool & ~ bit (r1));
      int tmp = pick (pool & ~ bit (r1) & ~ bit (r2));
      if (r1 < 0 || r2 < 0 || tmp < 0) fail ("No register available");
      if (! wide) { a_shift_ri (true, r1, 32); a_shift_ri (false, r1, 32); }
      int loop = new_label (), done = new_label ();
      a_mov_ri (r2, 0);
      a_test_rr (r1, r1);
      a_jcc (C_E, done);   // (not defined for zero: no endless loop)
      a_bind (loop);
      a_mov_rr (tmp, r1);
      a_op_ri (OP_AND, tmp, 1);
      a_test_rr (tmp, tmp);
      a_jcc (C_NE, done);
      a_shift_ri (false, r1, 1);
      a_op_ri (OP_ADD, r2, 1);
      a_jmp (loop);
      a_bind (done);
      if (t != r2) a_mov_rr (t, r2);
      return;
   }
   // __builtin_clz (v), __builtin_clzl (v), __builtin_clzll (v) (the bins of malloc of ToaruOS): the
   // number of zero bits above the highest one (a loop over the bits; v is not zero)
   if (cmm_lib_main != "" && call->left != nullptr && call->left->kind == simpleName && call->left->item_decl == nullptr &&
       (get_simple_name (call->left) == "__builtin_clz" || get_simple_name (call->left) == "__builtin_clzl" ||
        get_simple_name (call->left) == "__builtin_clzll") &&
       call->param_list != nullptr && call->param_list->first != nullptr && call->param_list->first->next == nullptr &&
       call->param_list->first->toExpr () != nullptr)
   {
      bool wide = get_simple_name (call->left) != "__builtin_clz";
      CmmExpr * x = call->param_list->first->toExpr ();
      count_expr (x);
      int pool = avail | CALLER;
      int r1 = pick (pool, t);
      gen (x, r1, pool);
      int r2 = pick (pool & ~ bit (r1));
      int tmp = pick (pool & ~ bit (r1) & ~ bit (r2));
      if (r1 < 0 || r2 < 0 || tmp < 0) fail ("No register available");
      if (! wide) a_shift_ri (true, r1, 32);
      int loop = new_label (), done = new_label ();
      a_mov_ri (r2, 0);
      a_test_rr (r1, r1);
      a_jcc (C_E, done);   // (not defined for zero: no endless loop)
      a_bind (loop);
      a_mov_rr (tmp, r1);
      a_shr_ri (tmp, 63);
      a_test_rr (tmp, tmp);
      a_jcc (C_NE, done);
      a_shift_ri (true, r1, 1);
      a_op_ri (OP_ADD, r2, 1);
      a_jmp (loop);
      a_bind (done);
      if (t != r2) a_mov_rr (t, r2);
      return;
   }
   // ( T [] ) { a, b } of C99 (the call made by comp.cc compound_literal): the values are stored
   // to the place of the array in the frame, the value is its address
   if (cmm_lib_main != "" && call->left != nullptr && call->left->kind == simpleName && call->left->item_decl == nullptr &&
       get_simple_name (call->left) == "__cm_literal_array" && literal_slots.contains (call))
   {
      long slot = literal_slots.get (call);
      long es = literal_elem (call);
      long k = 0;
      for (CmmItem * a = call->param_list->first->next; a != nullptr; a = a->next, k ++)
      {
         CmmExpr * x = a->toExpr ();
         if (x == nullptr) fail ("Compound literal: a value is not an expression");
         count_expr (x);
         gen (x, t, avail);
         Memory m = mem_reg (rbp);
         m.offset = slot + k * es;
         m.size = (int) es;
         a_store (m, t);
      }
      Memory base = mem_reg (rbp);
      base.offset = slot;
      a_lea (t, base);
      return;
   }
   // __builtin_alloca (n) (alloca of <alloca.h>): n bytes from the stack (a multiple of 16), given
   // back at the end of the function - when nothing else is on the stack (the value of a
   // variable: char * p = alloca (n);)
   if (cmm_lib_main != "" && call->left != nullptr && call->left->kind == simpleName && call->left->item_decl == nullptr &&
       get_simple_name (call->left) == "__builtin_alloca" && call->param_list != nullptr && call->param_list->first != nullptr &&
       call->param_list->first->next == nullptr && call->param_list->first->toExpr () != nullptr)
   {
      if (depth != 5) fail ("alloca: the stack is in use (only as the whole value of a statement)");
      CmmExpr * x = call->param_list->first->toExpr ();
      count_expr (x);
      gen (x, t, avail);
      a_op_ri (OP_ADD, t, 15);
      a_op_ri (OP_AND, t, -16);
      a_op_rr (OP_SUB, rsp, t);
      a_mov_rr (t, rsp);
      return;
   }
   // __builtin_frame_address (0), __builtin_return_address (0): the frame of this function (rbp)
   // and the address it returns to
   if (cmm_lib_main != "" && call->left != nullptr && call->left->kind == simpleName && call->left->item_decl == nullptr &&
       (get_simple_name (call->left) == "__builtin_frame_address" || get_simple_name (call->left) == "__builtin_return_address"))
   {
      if (get_simple_name (call->left) == "__builtin_frame_address") a_mov_rr (t, rbp);
      else { Memory ra = mem_reg (rbp); ra.offset = 8; ra.size = 8; a_load (t, ra); }
      return;
   }
   // __builtin_expect (x, v) of Q_LIKELY and Q_UNLIKELY: the value of x
   if (cmm_lib_main != "" && call->left != nullptr && call->left->kind == simpleName && call->left->item_decl == nullptr &&
       get_simple_name (call->left) == "__builtin_expect" && call->param_list != nullptr && call->param_list->first != nullptr &&
       call->param_list->first->toExpr () != nullptr)
   {
      CmmExpr * x = call->param_list->first->toExpr ();
      count_expr (x);
      gen (x, t, avail);
      return;
   }
   // __builtin_addressof (x) of std::addressof: the address of x
   if (cmm_lib_main != "" && call->left != nullptr && call->left->kind == simpleName && call->left->item_decl == nullptr &&
       get_simple_name (call->left) == "__builtin_addressof" && call->param_list != nullptr && call->param_list->first != nullptr &&
       call->param_list->first->next == nullptr && call->param_list->first->toExpr () != nullptr)
   {
      CmmExpr * x = call->param_list->first->toExpr ();
      count_expr (x);
      gen_addr (x, t, avail);
      return;
   }
   // flags.testFlag (f) of QFlags <E> (an integer for cmm, its methods are not read):
   // (i & f) == f && (f != 0 || i == f)
   if (cmm_lib_main != "" && call->left != nullptr)
      if (CmmAccessExpr * fa = call->left->toAccessExpr ())
         if (fa->field_name != nullptr && fa->item_decl == nullptr && fa->field_name->item_decl == nullptr && fa->kind == fieldExpr &&
             get_simple_name (fa->field_name) == "testFlag" && fa->left != nullptr && call->param_list != nullptr &&
             call->param_list->first != nullptr && call->param_list->first->next == nullptr && call->param_list->first->toExpr () != nullptr)
         {
            CmmExpr * flag = call->param_list->first->toExpr ();
            count_expr (fa->left);
            count_expr (flag);
            int pool = avail | CALLER;
            int r1 = pick (pool, t);
            gen (fa->left, r1, pool);
            a_push (r1); depth ++;
            int r2 = pick (pool, t);
            gen (flag, r2, pool);
            int r3 = pick (pool & ~ bit (r2));
            int tmp = pick (pool & ~ bit (r2) & ~ bit (r3));
            if (r2 < 0 || r3 < 0 || tmp < 0) fail ("No register available");
            a_pop (r3); depth --;
            a_shift_ri (true, r2, 32); a_shift_ri (false, r2, 32);
            a_shift_ri (true, r3, 32); a_shift_ri (false, r3, 32);
            int no = new_label (), yes = new_label (), end = new_label ();
            a_mov_rr (tmp, r3);
            a_op_rr (OP_AND, tmp, r2);
            a_op_rr (OP_CMP, tmp, r2);
            a_jcc (C_NE, no);
            a_test_rr (r2, r2);
            a_jcc (C_NE, yes);
            a_test_rr (r3, r3);
            a_jcc (C_NE, no);
            a_bind (yes);
            a_mov_ri (t, 1);
            a_jmp (end);
            a_bind (no);
            a_mov_ri (t, 0);
            a_bind (end);
            return;
         }
   // alignof (T) in a function of a header (QArrayData::deallocate (d, sizeof (T), alignof (AlignmentDummy))):
   // the alignment of a class from its layout, of a pointer or of a builtin type
   if (cmm_lib_main != "" && call->left != nullptr && call->left->kind == simpleName && call->left->item_decl == nullptr &&
       (get_simple_name (call->left) == "alignof" || get_simple_name (call->left) == "__alignof__") && call->param_list != nullptr && call->param_list->first != nullptr &&
       call->param_list->first->next == nullptr)
   {
      CmmExpr * a = call->param_list->first->toExpr ();
      CmmDecl * ad = a != nullptr ? a->item_decl : nullptr;
      if (ad == nullptr && a != nullptr && a->toCompoundName () != nullptr && a->toCompoundName ()->right != nullptr)
         ad = a->toCompoundName ()->right->item_decl;
      long align = 0;
      if (CmmTypedef * td = ad != nullptr ? ad->toTypedef () : nullptr)
         if (td->item_type != nullptr && td->item_type->toClass () != nullptr) ad = td->item_type->toClass ();
      if (CmmClass * ac = ad != nullptr ? ad->toClass () : nullptr)
      {
         LibLayout * al = cpp_lib_layout (complete_class (ac));
         if (al != nullptr && al->state == LL_OK) align = al->align;
      }
      if (align <= 0) fail ("alignof: the alignment of the type is not known");
      a_mov_ri (t, align);
      return;
   }
   if (lib_scalar_swap (call, t, avail, true)) return;
   // T (x) with a qualified name of an enum or of a typedef of a library header
   // (Qt::FocusPolicy (n), Qt::KeyboardModifiers (m), QFontDatabase::WritingSystem (i)): a cast
   if (cmm_lib_main != "" && call->left != nullptr)
      if (CmmCompoundName * cn = call->left->toCompoundName ())
      {
         CmmDecl * td = cn->item_decl != nullptr ? cn->item_decl : (cn->right != nullptr ? cn->right->item_decl : nullptr);
         CmmEnum * en = td != nullptr ? td->toEnum () : nullptr;
         CmmTypedef * tdef = td != nullptr ? td->toTypedef () : nullptr;
         if (en != nullptr || tdef != nullptr)
         {
            CppType ct;
            if (tdef != nullptr) cpp_from_type (tdef, ct);
            // (a typedef of a pointer too: Qt::HANDLE (currentThread ()) of qthread.h, HANDLE is
            // void * in Qt for Embedded Linux - the pointer as it is)
            bool ptr_typedef = en == nullptr && ct.ptr > 0 && ! ct.ref;
            if (en != nullptr || ptr_typedef || (ct.ptr == 0 && (ct.kind == T_INT || ct.kind == T_CHAR || ct.kind == T_BOOL || ct.kind == T_REAL)))
            {
               CmmExpr * arg = call->param_list != nullptr && call->param_list->first != nullptr ? call->param_list->first->toExpr () : nullptr;
               if (arg == nullptr) { a_mov_ri (t, 0); return; }
               if (ptr_typedef) { gen (arg, t, avail); return; }
               if (CmmExpr * ov = cpp_object_value (arg, nullptr)) arg = ov;
               gen (arg, t, avail);
               if (en != nullptr || ct.is_enum || ct.is_flags)
               {
                  if (is_real_type (arg->item_type)) a_cvt_d2i (t);
                  a_shift_ri (true, t, 32);
                  a_shift_ri (false, t, 32);
               }
               else if (tdef != nullptr && tdef->item_type != nullptr)
                  convert (t, arg->item_type, tdef->item_type);
               return;
            }
         }
      }
   Sequence <CmmExpr *> args;
   for (CmmItem * a = call->param_list->first; a != nullptr; a = a->next)
      if (CmmExpr * x = a->toExpr ())
         args.add (x);

   // E (0) - pretypovani na vycet zapsane jako volani (GrmEbnf_Mark (0))
   if (call->left->kind == simpleName && call->left->item_decl != nullptr &&
       call->left->item_decl->toEnum () != nullptr && args.size () == 1)
   {
      gen (args.get (0), t, avail);
      return;
   }

   /* metody: o.f (), p->f (), f () v metode, T::f () (bez virtualniho volani) */
   CmmExpr * left = call->left;
   CmmExpr * obj = nullptr;
   bool is_ptr = true;
   bool qualified = false;
   CmmDecl * decl = left->item_decl;
   if (CmmAccessExpr * access = left->toAccessExpr ())
   {
      obj = access->left;
      is_ptr = access->kind == ptrFieldExpr;
      decl = access->field_name->item_decl;
      if (decl == nullptr) decl = access->item_decl;
      if (access->field_name->toCompoundName () != nullptr) qualified = true;
   }
   else if (CmmCompoundName * cn = left->toCompoundName ())
   {
      qualified = true;
      if (decl == nullptr) decl = cn->right->item_decl;
   }
   CmmSimpleDecl * func = convSimpleDecl (decl);
   // (*p) (x), (*T::p) (x): the variable with the pointer (parameters and result of its type)
   if (func == nullptr && (left->kind == subexprExpr || left->kind == derefExpr))
      if (CmmSimpleDecl * pv = called_decl (call))
         if (! pv->is_function && ! is_func_decl (pv)) func = pv;

   SelfArg self;
   CallTarget target;
   if (func != nullptr && is_method (func))
   {
      CmmClass * cls = member_class (func);
      if (! is_static_decl (func))
      {
         if (obj == nullptr)
         {
            if (this_var == nullptr) fail ("Method call without object: " + func->item_name);
            self.mode = SELF_THIS;
         }
         else
         {
            self.mode = is_ptr ? SELF_VALUE : SELF_ADDR;
            self.expr = obj;
         }
      }
      if (func->virtual_method && ! qualified && self.mode != SELF_NONE)
      {
         target.kind = CALL_VIRTUAL;
         target.vptr_off = vptr_offset (cls);
         target.slot = func->virtual_index + 1;
      }
      else if (cmm_lib_main != "" && ! qualified && self.mode != SELF_NONE && cpp_root_class_common (cls) != nullptr &&
               ! is_ctor_decl (func) && ! is_dtor_decl (func) && cpp_overridden (cpp_root_class_common (cls), func) != nullptr)
      {
         // a method of a class of the source that overrides a virtual method of its base of C++:
         // a class of the source derived from this one may override it again (send_expr of
         // ToLowered and of TplPrinter, dump.cc) - called by the table of C++ of the object
         // (the object points to the entry 2 of its table, cpp_derived_vtable)
         target.kind = CALL_VIRTUAL;
         target.vptr_off = 0;
         target.slot = cpp_vindex (cpp_overridden (cpp_root_class_common (cls), func));
      }
      else
      {
         target.kind = CALL_LABEL;
         target.label = method_label (cls, func);
      }
   }
   else
   {
      // ukazatel na funkci: adresa do r11 az po argumentech
      string name = get_simple_name (call->left);
      if (call->left->kind == compoundName && func != nullptr && func->is_function)
         name = func->item_name;   // N::f (x) - funkce z prostoru jmen (i pretizena N_f__i)
      // (an instance of a function template renamed to its symbol after the call was bound to it -
      // cm_member_at <T> of lib/cmm-containers.h with --mangle=itanium: the name of the declaration)
      if (call->left->kind == simpleName && func != nullptr && func->is_function && name != func->item_name &&
          ! is_defined_function (name) && is_defined_function (func->item_name))
         name = func->item_name;
      bool by_pointer = ! (func != nullptr && func->is_function) &&
                        ! (call->left->kind == simpleName && func == nullptr);
      if (by_pointer)
      {
         // (*f) (x) je totez co f (x)
         CmmExpr * fp = call->left;
         fp = called_pointer (fp);
         target.kind = CALL_POINTER;
         target.pointer = fp;
      }
      else if (is_defined_function (name))
      {
         target.kind = CALL_LABEL;
         target.label = func_label (name);
      }
      else
      {
         target.kind = CALL_EXTERN; // funkce z libc
         target.name = name;
      }
   }
   if (target.kind == CALL_EXTERN && target.name == "assert" && args.size () == 1)
   {
      // assert (podminka) - v C makro, v C-- funkce bez definice (glibc ji nema)
      int ok = new_label ();
      gen_cond (args.get (0), true, ok, avail | CALLER);
      CallTarget ab;
      ab.kind = CALL_EXTERN;
      ab.name = "abort";
      call_aligned (ab);
      a_bind (ok);
      a_mov_ri (t, 0);
      return;
   }

   // chybejici argumenty: implicitni hodnoty parametru (i z jine deklarace funkce)
   if (func != nullptr && (func->is_function || is_method (func)))
   {
      CmmItemSect * plist = params_of (func);
      int k = 0;
      if (plist != nullptr)
         for (CmmItem * p = plist->first; p != nullptr; p = p->next)
            if (CmmSimpleDecl * pd = p->toSimpleDecl ())
            {
               if (pd->item_name == "" || is_void_param (pd)) continue;
               if (k ++ < args.size ()) continue;
               CmmExpr * dv = default_value (func, k - 1);
               if (dv == nullptr) fail ("Missing argument: " + pd->item_name);
               count_expr (dv);
               args.add (dv);
            }
   }

   if (func != nullptr && returns_object (func))
   {
      // vysledek objekt: misto v ramci volajiciho, skryty ukazatel v rdi
      if (! ret_slots.contains (call)) fail ("Object result outside of function body is not supported (asm), line " + IntToStr (call->src_line));
      SelfArg ret;
      ret.mode = SELF_LOC;
      ret.loc.mem = mem_reg (rbp);
      ret.loc.mem.offset = ret_slots [call];
      // (T x = f (); - the result is made in the variable itself, direct_result)
      bool direct = call == ret_direct_call;
      if (direct) { ret.loc.mem.offset = ret_direct_off; ret_direct_call = nullptr; }
      emit_call (self, args, func, target, avail, &ret);
      a_lea (t, ret.loc.mem);
      CmmClass * rc = class_of_type (result_type (func));
      if (direct)
      {
         // (the variable: destroyed at the end of its block, not at the end of the expression)
      }
      else if (rc != nullptr && is_cpp_class (rc))
      {
         cpp_live_add (ret_slots [call], complete_class (rc), 0);   // objekt C++ (QString f ()): destruktor na konci vyrazu
      }
      else if (value_is_managed (result_type (func)))
      {
         // a managed object: destroyed at the end of the expression unless it is moved (unlive_slot)
         cpp_live_add (ret_slots [call], rc, 1);
      }
      return;
   }
   emit_call (self, args, func, target, avail);
   if (func != nullptr && returns_trivial_object (func))
   {
      // a trivial object of a library class (QSize, QRect) comes in registers (ABI): its
      // eightbytes are stored to a place of the frame, the value of the call is its address
      if (! ret_slots.contains (call)) fail ("Object result outside of function body is not supported (asm), line " + IntToStr (call->src_line));
      CmmClass * rc = complete_class (class_of_type (result_type (func)));
      int ek [2];
      int nb = cpp_classify (rc, ek);
      int ngp = 0, nx = 0;
      for (int k = 0; k < nb; k ++)
      {
         Memory mk = mem_reg (rbp);
         mk.offset = ret_slots [call] + 8 * k;
         if (ek [k] == 1) { a_movq_rx (r11, nx ++); a_store (mk, r11); }
         else a_store (mk, ngp ++ == 0 ? rax : rdx);
      }
      Memory m = mem_reg (rbp);
      m.offset = ret_slots [call];
      a_lea (t, m);
      return;
   }
   if (t != rax) a_mov_rr (t, rax);
}

/* function (not of the library: called without a plan) that returns a trivial object of a
   library class of at most 16 bytes - in registers */
bool AsmModule::returns_trivial_object (CmmSimpleDecl * d)
{
   if (d == nullptr || cmm_lib_main == "" || is_ctor_decl (d) || is_dtor_decl (d) || returns_ref (d)) return false;
   CmmType * rt = result_type (d);
   if (rt == nullptr || is_pointer_type (rt)) return false;
   CmmClass * rc = class_of_type (rt);
   return rc != nullptr && is_cpp_class (rc) && ! cpp_nontrivial (rc) && cpp_class_bytes (complete_class (rc)) <= 16;
}

bool AsmModule::returns_object (CmmSimpleDecl * d)
{
   if (d == nullptr || is_ctor_decl (d) || is_dtor_decl (d)) return false;
   CmmClass * rc = class_of_type (result_type (d));
   if (rc != nullptr && is_cpp_class (rc) && ! cpp_nontrivial (rc) && cpp_class_bytes (complete_class (rc)) <= 16)
      return false;   // QSize, QRect: rax, rdx (ABI); a larger object: hidden pointer
   return is_value_type (result_type (d));
}

/* kopie objektu: size bajtu z [src] do [dst] po 8 bajtech (pomocny registr tmp) */
/* size bajtu na miste m nulove (po 8 bajtech, zbytek po bajtech; meni rax) */
void AsmModule::zero_mem (Memory m, long size)
{
   if (size <= 0) return;
   a_mov_ri (rax, 0);
   long off = 0;
   for (; off + 8 <= size; off += 8)
   {
      Memory e = m; e.offset += off; e.size = 8;
      a_store (e, rax);
   }
   for (; off < size; off ++)
   {
      Memory e = m; e.offset += off; e.size = 1;
      a_store (e, rax);
   }
}

void AsmModule::copy_object (int dst, int src, long size, int tmp)
{
   long off = 0;
   while (off < size)
   {
      // po 8 bajtech, zbytek po 4, 2, 1 (objekt nemusi mit velikost nasobek 8)
      int n = size - off >= 8 ? 8 : size - off >= 4 ? 4 : size - off >= 2 ? 2 : 1;
      Memory ms = mem_reg (src); ms.offset = off; ms.size = n;
      Memory md = mem_reg (dst); md.offset = off; md.size = n;
      a_load (tmp, ms);
      a_store (md, tmp);
      off += n;
   }
}

/* ukazatel na tabulku virtualnich metod podle statickeho typu cile */
void AsmModule::set_vptr (int obj, CmmClass * cls, int tmp)
{
   if (cls == nullptr || ! has_vptr (cls)) return;
   Memory vt; vt.base = NO_REG; vt.label = vtable_label (cls);
   a_lea (tmp, vt);
   Memory m = mem_reg (obj); m.offset = vptr_offset (cls);
   a_store (m, tmp);
}

/* volani vracejici objekt v prikazu nebo vyrazu - misto pro vysledek v ramci */
void AsmModule::obj_calls_expr (CmmExpr * e, Sequence <CmmCallExpr *> & out)
{
   if (e == nullptr) return;
   if (CmmCallExpr * c = e->toCallExpr ())
   {
      // (a call of a function of C++ is planned in cpp-common: its result is a temporary of the
      // plan, and the declaration found by the name need not be the chosen overload)
      if (! cpp_is_cpp_expr (c) && (returns_object (called_decl (c)) || returns_trivial_object (called_decl (c)))) out.add (c);
      obj_calls_expr (c->left, out);
      int n = 0;
      for (CmmItem * a = c->param_list->first; a != nullptr; a = a->next, n ++)
         obj_calls_expr (a->toExpr (), out);
      // vychozi hodnoty chybejicich argumentu (void f (string s = a + b)) - pocitaji se u volajiciho
      if (CmmSimpleDecl * f = called_decl (c))
         if (params_of (f) != nullptr)
         {
            int k = 0;
            for (CmmItem * p = params_of (f)->first; p != nullptr; p = p->next)
               if (CmmSimpleDecl * pd = p->toSimpleDecl ())
               {
                  if (pd->item_name == "" || is_void_param (pd)) continue;
                  if (k >= n) obj_calls_expr (default_value (f, k), out);
                  k ++;
               }
         }
      return;
   }
   if (CmmIndexExpr * ix = e->toIndexExpr ())
   {
      obj_calls_expr (ix->left, out);
      for (CmmItem * a = ix->param_list->first; a != nullptr; a = a->next)
         obj_calls_expr (a->toExpr (), out);
      return;
   }
   if (CmmAccessExpr * ac = e->toAccessExpr ()) { obj_calls_expr (ac->left, out); return; }
   if (CmmPostfixExpr * pf = e->toPostfixExpr ()) { obj_calls_expr (pf->left, out); return; }
   if (CmmAssignmentExpr * as = e->toAssignmentExpr ())
   {
      obj_calls_expr (as->left, out);
      obj_calls_expr (as->middle, out);
      obj_calls_expr (as->right, out);
      return;
   }
   if (CmmCastExpr * c = e->toCastExpr ()) { obj_calls_expr (c->right, out); return; }
   if (CmmBinaryExpr * b = e->toBinaryExpr ()) { obj_calls_expr (b->left, out); obj_calls_expr (b->right, out); return; }
   if (CmmSubexprExpr * sub = e->toSubexprExpr ()) { obj_calls_expr (sub->param, out); return; }
   if (CmmNewExpr * n = e->toNewExpr ())
   {
      if (n->init_list != nullptr)
         for (CmmItem * a = n->init_list->first; a != nullptr; a = a->next)
            obj_calls_expr (a->toExpr (), out);
      return;
   }
   if (CmmUnaryExpr * u = e->toUnaryExpr ()) { obj_calls_expr (u->param, out); return; }
}

void AsmModule::obj_calls_stat (CmmItem * stat, Sequence <CmmCallExpr *> & out)
{
   if (stat == nullptr) return;
   if (CmmExpr * e = stat->toExpr ()) { obj_calls_expr (e, out); return; }
   if (CmmCompoundStat * s = stat->toCompoundStat ())
   {
      for (CmmItem * item = s->body->first; item != nullptr; item = item->next)
         obj_calls_stat (item, out);
   }
   else if (CmmSimpleStat * s = stat->toSimpleStat ()) obj_calls_expr (s->inner_expr, out);
   else if (CmmSimpleDecl * d = stat->toSimpleDecl ())
   {
      obj_calls_expr (simple_init (d), out);
      if (d->init != nullptr && d->init->value != nullptr)
         if (CmmInitList * list = d->init->value->toInitList ())
            for (CmmInitItem * it = list->first; it != nullptr; it = it->next)
               if (CmmInitSimple * si = it->toInitSimple ())
                  obj_calls_expr (si->inner_expr, out);
      for (int i = 0; i < d->construction_list.size (); i++)
         obj_calls_expr (d->construction_list.get (i), out);
      if (d->elem_init != nullptr)   // T a [] = { f (), ... } (lower_cond_temps)
         for (CmmItem * item = d->elem_init->first; item != nullptr; item = item->next)
            obj_calls_stat (item, out);
      if (d->continue_block != nullptr)
         for (CmmItem * item = d->continue_block->first; item != nullptr; item = item->next)
            obj_calls_stat (item, out);
   }
   else if (CmmReturnStat * s = stat->toReturnStat ()) obj_calls_expr (s->return_expr, out);
   else if (CmmReturnCleanStat * s = stat->toReturnCleanStat ()) obj_calls_expr (s->return_expr, out);
   else if (CmmTempInitStat * s = stat->toTempInitStat ()) obj_calls_stat (s->from, out);
   else if (CmmIfStat * s = stat->toIfStat ())
   {
      obj_calls_stat (s->cond, out);
      obj_calls_stat (s->then_stat, out);
      obj_calls_stat (s->else_stat, out);
   }
   else if (CmmWhileStat * s = stat->toWhileStat ()) { obj_calls_stat (s->cond, out); obj_calls_stat (s->body, out); }
   else if (CmmTryStat * s = stat->toTryStat ()) obj_calls_stat (s->body, out);   // (--lib-headers: the block alone)
   else if (CmmDoStat * s = stat->toDoStat ()) { obj_calls_stat (s->body, out); obj_calls_stat (s->cond_expr, out); }
   else if (CmmForStat * s = stat->toForStat ())
   {
      obj_calls_stat (s->from_expr, out);
      obj_calls_expr (s->cond_expr, out);
      obj_calls_expr (s->step_expr, out);
      obj_calls_stat (s->body, out);
   }
   else if (CmmSwitchStat * s = stat->toSwitchStat ()) { obj_calls_stat (s->cond, out); obj_calls_stat (s->body, out); }
}

/* implicitni hodnota parametru inx (z prototypu ji do definice doplnil comp.cc - resolve_defaults) */
CmmExpr * AsmModule::default_value (CmmSimpleDecl * func, int inx)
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

/* skryty prvni argument (this) do registru r */
void AsmModule::self_into (SelfArg & self, int r, int avail)
{
   switch (self.mode)
   {
      case SELF_VALUE: gen (self.expr, r, avail); break;
      case SELF_ADDR:  gen_addr (self.expr, r, avail); break;
      case SELF_REG:   if (self.reg != r) a_mov_rr (r, self.reg); break;
      case SELF_THIS:  load_this (r); break;
      case SELF_LOC:   lea_loc (r, self.loc); break;
      default: break;
   }
}

/* argumenty (self, args) do registru parametru a na zasobnik, volani; vysledek v rax
   (double: obraz z xmm0). fdecl - deklarace funkce (parametry - reference: adresa
   argumentu; typy parametru - prevody int <=> double) */
/* an argument that is a pointer, moved to a base of its class (adj > 0); null stays null */
/* --lib-headers: a pointer to a class of C++ converted to a pointer to its second base (QLayout *
   for QLayoutItem *, D * for I * of class D : A, I): the place of the base in the object (0: no
   change) */
long AsmModule::second_base_adj (CmmType * to, CmmType * from)
{
   if (cmm_lib_main == "" || to == nullptr || from == nullptr || ! is_pointer_type (to) || ! is_pointer_type (from)) return 0;
   CmmType * pto = strip_type (to);
   CmmType * ato = strip_type (from);
   pto = pto != nullptr && pto->toPointerDeclarator () != nullptr ? strip_type (pto->toPointerDeclarator ()->type_from) : nullptr;
   ato = ato != nullptr && ato->toPointerDeclarator () != nullptr ? strip_type (ato->toPointerDeclarator ()->type_from) : nullptr;
   CmmClass * pcl = pto != nullptr ? pto->toClass () : nullptr;
   CmmClass * acl = ato != nullptr ? ato->toClass () : nullptr;
   if (pcl == nullptr || acl == nullptr || ! is_cpp_class (pcl) || complete_class (pcl) == complete_class (acl)) return 0;
   long off = cpp_base_offset (complete_class (acl), complete_class (pcl));
   return off > 0 ? off : 0;
}

/* the same for the value of new D, which has no type (item_type): its class is that of new.
   (A value with a type is moved by convert.) */
long AsmModule::second_base_adj_expr (CmmType * to, CmmExpr * e)
{
   if (e == nullptr || e->item_type != nullptr) return 0;
   while (e->kind == subexprExpr && e->toSubexprExpr ()->param != nullptr) e = e->toSubexprExpr ()->param;
   CmmNewExpr * n = e->toNewExpr ();
   if (cmm_lib_main == "" || n == nullptr || n->type1 == nullptr || to == nullptr || ! is_pointer_type (to)) return 0;
   CmmClass * acl = new_class (n);
   CmmType * pto = strip_type (to);
   pto = pto != nullptr && pto->toPointerDeclarator () != nullptr ? strip_type (pto->toPointerDeclarator ()->type_from) : nullptr;
   CmmClass * pcl = pto != nullptr ? pto->toClass () : nullptr;
   if (pcl == nullptr || acl == nullptr || ! is_cpp_class (pcl) || complete_class (pcl) == complete_class (acl)) return 0;
   long off = cpp_base_offset (complete_class (acl), complete_class (pcl));
   return off > 0 ? off : 0;
}

/* r += adj, when r is not null */
void AsmModule::add_base_adj (int r, long adj)
{
   if (adj <= 0) return;
   int skip = new_label ();
   a_test_rr (r, r);
   a_jcc (C_E, skip);
   a_op_ri (OP_ADD, r, adj);
   a_bind (skip);
}

void AsmModule::gen_arg (CmmExpr * e, int r, int avail, long adj)
{
   gen (e, r, avail);
   if (adj > 0)
   {
      int skip = new_label ();
      a_test_rr (r, r);
      a_jcc (C_E, skip);
      a_op_ri (OP_ADD, r, adj);
      a_bind (skip);
   }
}

void AsmModule::emit_call (SelfArg & self, Sequence <CmmExpr *> & args, CmmSimpleDecl * fdecl,
                           CallTarget & target, int avail, SelfArg * ret)
{
   // --lib-headers: an instance of a function template of a header made for a body that was read
   // on demand (qMax <int> in a method of QList <T>) has no code yet: it is made as the functions
   // of headers found needed while the code is generated (late_labels: its label is its symbol)
   if (cmm_lib_main != "" && fdecl != nullptr && fdecl->body != nullptr && cmm_lib_file (fdecl->src_file) &&
       cmm_lib_kept.contains (fdecl) && ! cmm_lib_instance (fdecl) && member_class (fdecl) == nullptr)
   {
      // (the call names it as a function of the program: late_labels leaves its name and label)
      cmm_lib_force (fdecl);
      late_own.store (fdecl, true);
      cpp_late_functions.add (fdecl);
   }
   // skryte argumenty: adresa vysledku (objekt), this; pak args
   SelfArg * hidden [2];
   int first = 0;
   if (ret != nullptr) hidden [first ++] = ret;
   if (self.mode != SELF_NONE) hidden [first ++] = &self;
   int this_reg = PARAM_REGS [ret != nullptr ? 1 : 0];
   int total = first + args.size ();

   // parametry - reference a objekty: adresa argumentu; typy parametru
   Sequence <bool> by_ref;
   Sequence <CmmType *> ptypes;
   Sequence <long> ptr_adj;         // pointer to a second base: the offset to add (not for null)
   Sequence <CmmClass *> ref_cls;    // const T & with a class of the library
   Sequence <CmmClass *> copy_cls;   // parametr tridy C++ hodnotou: kopie argumentu (instr-asm-cpp.inc)
   Sequence <long> val_bytes;        // a small object of C++ given in a register (src_abi_method): its size, 0 = no
   bool abi_values = fdecl != nullptr && src_abi_method (member_class (fdecl), fdecl);
   CmmItemSect * plist = params_of (fdecl);
   // a variable with a pointer to a function declared by a typedef (the comparison of qSort):
   // the parameters of the function type - references take the addresses of the arguments
   if (plist == nullptr && fdecl != nullptr && ! fdecl->is_function && fdecl->item_type != nullptr)
   {
      CmmType * t = strip_type (fdecl->item_type);
      if (t != nullptr)
         if (CmmPointerDeclarator * pd = t->toPointerDeclarator ())
         {
            CmmType * ft = strip_type (pd->type_from);
            if (ft != nullptr)
               if (CmmFunctionDeclarator * f = ft->toFunctionDeclarator ()) plist = f->parameters;
         }
   }
   // a call through any expression with the type of a pointer to a function (table [a] [b] (...),
   // (* c) (...), h.fn (...)): the parameters of that type
   bool ptr_params = plist != nullptr && fdecl != nullptr && ! fdecl->is_function && params_of (fdecl) == nullptr;
   if (plist == nullptr && target.kind == CALL_POINTER && target.pointer != nullptr && cmm_lib_main != "")
   {
      CmmType * t = strip_type (target.pointer->item_type);
      if (t != nullptr)
         if (CmmPointerDeclarator * pd = t->toPointerDeclarator ()) t = strip_type (pd->type_from);
      if (t != nullptr)
         if (CmmFunctionDeclarator * f = t->toFunctionDeclarator ()) { plist = f->parameters; ptr_params = plist != nullptr; }
   }
   CmmItem * param = plist != nullptr ? plist->first : nullptr;
   while (param != nullptr && param->toSimpleDecl () != nullptr && is_void_param (param->toSimpleDecl ()))
      param = param->next;
   for (int i = 0; i < args.size (); i++)
   {
      bool ref = false;
      CmmType * ptype = nullptr;
      CmmClass * cc = nullptr;
      CmmClass * rc = nullptr;
      if (param != nullptr)
      {
         if (CmmSimpleDecl * p = param->toSimpleDecl ())
         {
            ref = is_ref_decl (p) || is_value_type (p->item_type);   // objekt hodnotou: adresa, kopii udela volany
            ptype = p->item_type;
            CmmClass * pc = class_of_type (p->item_type);
            if (pc != nullptr && is_cpp_class (pc) && ! is_ref_decl (p) && p->item_type->toPointerDeclarator () == nullptr)
               cc = complete_class (pc);
            // QFlags <E> of Qt 4 by value in a call through a pointer to a function (converter
            // (image.d, d, flags) of qimage.cpp): it has a copy constructor - the ABI of C++ passes
            // the address of an object, and the function of the source reads it so. (The value
            // was put into the register.)
            if (ptr_params && cmm_lib_main != "" && ! is_ref_decl (p) && cpp_flags_param (p))
            {
               ref = true;
               cc = nullptr;
               flags_value_args.store (args.get (i), true);   // (cpp_arg_addr_v: the value in a temporary)
            }
            // a parameter written as an array, void longjmp (struct __jmp_buf_tag env [1], int) of
            // glibc: a pointer - the address of the argument, no copy of an object
            if (cmm_lib_main != "" && is_array_type (p->item_type) && ! is_ref_decl (p)) { cc = nullptr; ref = false; ptype = nullptr; }
            // const T & with a class of the library: a value of another type is converted by a
            // constructor of the class (cpp_arg_addr)
            if (cmm_lib_main != "" && pc != nullptr && is_cpp_class (pc) && is_ref_decl (p))
            {
               CppType pt = cpp_param_type (p);
               if (pt.kind == T_CLASS && pt.ref && pt.is_const && pt.ptr == 0) rc = complete_class (pc);
            }
         }
         param = param->next;
      }
      // an object of a class of C++ for a parameter that is a pointer or a number: its conversion
      // operator (loadXlfds (family.toLatin1 (), -1) of qfontdatabase_x11.cpp, a QByteArray for a
      // const char *: the address of the object was given - no font of X11 was found)
      if (cmm_lib_main != "" && ! ref && ptype != nullptr && ! is_value_type (ptype) && ! is_array_type (ptype) &&
          (class_of_type (ptype) == nullptr || is_pointer_type (ptype)))
      {
         CmmExpr * av = args.get (i);
         CmmType * at = av != nullptr ? av->item_type : nullptr;
         CmmClass * ac = at != nullptr && ! is_pointer_type (at) && ! is_array_type (at) ? complete_class (class_of_type (strip_ref (at))) : nullptr;
         if (ac != nullptr && is_cpp_class (ac))
         {
            CppType pt;
            cpp_from_type (ptype, pt);
            if (cpp_conv_operator (ac, pt) != nullptr)
               if (CmmExpr * ov = cpp_object_value (av, ptype)) args [i] = ov;
         }
      }
      // a pointer to a class of C++ for a parameter that is a pointer to its second base
      // (removeWidgetRecursively (this, w) with QLayout * for QLayoutItem *): the place of the
      // base in the object is added. (The pointer was passed as it was.)
      long adj = ref ? 0 : second_base_adj (ptype, args.get (i)->item_type);
      // a method of a class of the source that overrides a virtual method of a class of C++
      // (bool nodeNameEquals (NodePtr node, ...) of QStyleSheetStyleSelector): a small object by
      // value is in a register, as the callers through the virtual table give it
      long vb = 0;
      if (abi_values && cc != nullptr && ref && src_abi_value (cc)) { vb = cpp_class_bytes (cc); cc = nullptr; }
      val_bytes.add (vb);
      ptr_adj.add (adj);
      ref_cls.add (rc);
      copy_cls.add (cc);
      by_ref.add (ref);
      ptypes.add (ref ? nullptr : ptype);
   }
   bool external = target.kind == CALL_EXTERN;
   // a source of C: every function passes a float as the ABI says (single precision in xmm) -
   // also the ones of the source, which a program of gcc calls (draw_sprite_alpha (..., float))
   bool c_floats = external || c_float_abi ();
   CmmType * rtype = result_type (fdecl);

   // plovouci carka v argumentech: obecny postup (xmm, prevody)
   bool any_real = false;
   for (int k = 0; k < args.size (); k++)
      if (! by_ref.get (k) && (is_real_type (ptypes [k]) || is_real_type (args.get (k)->item_type)))
         any_real = true;

   // volatilni registry neobsahuji zive hodnoty (used_regs volani = CALLER)
   int avail_call = avail | CALLER;
   int nstack = 0;
   bool pad = false;
   int nxmm = 0;

   // slozity ukazatel na funkci (ops [i], choose (0), cmds [i].op): napred, na zasobnik
   bool ptr_first = target.kind == CALL_POINTER &&
                    (target.pointer->used_regs & ~ (bit (r10) | bit (r11))) != 0;
   if (ptr_first)
   {
      gen (target.pointer, rax, avail_call);
      a_push (rax); depth ++;
   }

   if (any_real)
   {
      // trida argumentu: 0 .. 5 registr, 100 + k xmm k, -1 zasobnik (poradi jako parametry)
      Sequence <int> dest;
      for (int i = 0; i < total; i++) dest.add (0);
      int ngp = 0;
      for (int i = 0; i < total; i++)
      {
         bool real = false;
         if (i >= first)
         {
            int k = i - first;
            real = ! by_ref.get (k) &&
                   (ptypes [k] != nullptr ? is_real_type (ptypes [k]) : is_real_type (args.get (k)->item_type));
            // RISC-V: a double after ... of a function of C is passed as an integer (instr-riscv64.cc)
            if (real && external && ptypes [k] == nullptr && a_variadic_real_gp ()) real = false;
         }
         if (real ? nxmm < 8 : ngp < 6) dest [i] = real ? 100 + nxmm ++ : ngp ++;
         else { dest [i] = -1; nstack ++; }
      }
      if (ptr_first && nstack > 0) fail ("Too complex function pointer expression with stack arguments");
      pad = ! ptr_first && ((depth + nstack) % 2) != 0;
      if (pad) { a_op_ri (OP_SUB, rsp, 8); depth ++; }

      // poradi vypoctu: argumenty na zasobnik (od posledniho), potom do registru
      Sequence <int> order;
      for (int i = total - 1; i >= 0; i--)
         if (dest [i] < 0) order.add (i);
      for (int i = 0; i < total; i++)
         if (dest [i] >= 0) order.add (i);

      // argument i do rax (prevod na typ parametru; float za ... je double)
      for (int n = 0; n < order.size (); n++)
      {
         int i = order [n];
         int k = i - first;
         if (i < first)
            self_into (* hidden [i], rax, avail_call);
         else if (by_ref.get (k))
            cpp_arg_addr_v (args.get (k), copy_cls [k], ref_cls [k], rax, avail_call, val_bytes.get (k));
         else
         {
            gen_arg (args.get (k), rax, avail_call, ptr_adj.get (k));
            if (ptypes [k] != nullptr) convert (rax, args.get (k)->item_type, ptypes [k]);
         }
         a_push (rax); depth ++;
      }
      for (int i = total - 1; i >= 0; i--)
         if (dest [i] >= 0)
         {
            if (dest [i] >= 100)
            {
               int x = dest [i] - 100;
               a_pop (r11);
               a_movq_xr (x, r11);
               // funkce z knihovny s parametrem float: jednoducha presnost
               if (c_floats && i >= first && ptypes [i - first] != nullptr && is_float_type (ptypes [i - first]))
                  a_cvt_x (false, x);
            }
            else a_pop (PARAM_REGS [dest [i]]);
            depth --;
         }
   }
   else
   {
      // argumenty 7, 8, ... na zasobnik (od posledniho), zarovnani pred nimi
      int nreg = total < 6 ? total : 6;
      nstack = total - nreg;
      if (ptr_first && nstack > 0) fail ("Too complex function pointer expression with stack arguments");
      pad = ! ptr_first && ((depth + nstack) % 2) != 0;
      if (pad) { a_op_ri (OP_SUB, rsp, 8); depth ++; }
      for (int i = total - 1; i >= 6; i--)
      {
         int k = i - first;
         if (by_ref.get (k)) cpp_arg_addr_v (args.get (k), copy_cls [k], ref_cls [k], rax, avail_call, val_bytes.get (k));
         else gen_arg (args.get (k), rax, avail_call, ptr_adj.get (k));
         a_push (rax); depth ++;
      }

      // primo do registru parametru, pokud dalsi argument nenici predchozi
      bool direct = true;
      int filled = 0;
      for (int i = 0; i < nreg; i++)
      {
         int used = 0;
         if (i >= first) used = args.get (i - first)->used_regs;
         else if (hidden [i]->mode == SELF_VALUE || hidden [i]->mode == SELF_ADDR) used = hidden [i]->expr->used_regs;
         // an object of a class of C++ by value: the copy constructor is called for the argument
         // (d->repaint (r, false) lost its this, already in rdi)
         if (i >= first && copy_cls [i - first] != nullptr) used |= CALLER;
         // an object of another class for a parameter const T & of a class of C++: the constructor
         // of the temporary is called (qt_format_text (d->state->font, r, ...) with a QRect for a
         // const QRectF &: the font, already in rdi, was lost - a segmentation fault in
         // QPainter::drawText)
         if (i >= first && ref_cls [i - first] != nullptr) used |= CALLER;
         if ((used & filled) != 0) direct = false;
         filled |= bit (PARAM_REGS [i]);
      }

      if (direct)
      {
         filled = 0;
         for (int i = 0; i < nreg; i++)
         {
            int r = PARAM_REGS [i];
            if (i < first) self_into (* hidden [i], r, avail_call & ~ filled);
            else if (by_ref.get (i - first)) cpp_arg_addr_v (args.get (i - first), copy_cls [i - first], ref_cls [i - first], r, avail_call & ~ filled, val_bytes.get (i - first));
            else gen_arg (args.get (i - first), r, avail_call & ~ filled, ptr_adj.get (i - first));
            filled |= bit (r);
         }
      }
      else
      {
         for (int i = 0; i < nreg; i++)
         {
            if (i < first) self_into (* hidden [i], rax, avail_call);
            else if (by_ref.get (i - first)) cpp_arg_addr_v (args.get (i - first), copy_cls [i - first], ref_cls [i - first], rax, avail_call, val_bytes.get (i - first));
            else gen_arg (args.get (i - first), rax, avail_call, ptr_adj.get (i - first));
            a_push (rax); depth ++;
         }
         for (int i = nreg - 1; i >= 0; i--)
         {
            a_pop (PARAM_REGS [i]); depth --;
         }
      }
   }

   if (ptr_first)
   {
      // ukazatel ze zasobniku, potom zarovnani (argumenty uz jsou v registrech)
      a_pop (r11); depth --;
      pad = (depth % 2) != 0;
      if (pad) { a_op_ri (OP_SUB, rsp, 8); depth ++; }
   }
   else if (target.kind == CALL_POINTER)
   {
      // r10, r11 nejsou registry parametru
      gen (target.pointer, r11, bit (r10) | bit (r11));
   }

   a_mov_ri (rax, nxmm); // al = pocet argumentu v registrech xmm (printf, ...)
   a_call_args (nstack);
   a_call_sret (ret != nullptr);

   switch (target.kind)
   {
      case CALL_POINTER: a_call_r (r11); break;
      case CALL_LABEL:   a_call_label (target.label); break;
      case CALL_EXTERN:  a_call_extern (target.name); break;
      case CALL_VIRTUAL:
      {
         // this v rdi (rsi, je-li vysledek objekt): vptr, slot tabulky
         Memory m = mem_reg (this_reg); m.offset = target.vptr_off;
         a_load (r11, m);
         Memory s = mem_reg (r11); s.offset = 8 * target.slot;
         a_load (r11, s);
         a_call_r (r11);
         break;
      }
   }

   int drop = nstack + (pad ? 1 : 0);
   if (drop > 0) a_op_ri (OP_ADD, rsp, 8 * drop);
   depth -= drop;

   // vysledek double: z xmm0 (float z knihovny: jednoducha presnost)
   if (rtype != nullptr && is_real_type (rtype))
   {
      if (c_floats && is_float_type (rtype)) a_cvt_x (true, 0);
      a_movq_rx (rax, 0);
   }
   else if (external && rtype != nullptr)
      fit_int (rax, rtype, true);   // int z knihovny C jen v eax (strcmp (a, b) < 0)
   // --lib-headers: the function behind a pointer can be code of g++ (bool only in al)
   else if (target.kind == CALL_POINTER && cmm_lib_main != "" && rtype != nullptr)
      fit_int (rax, rtype, true);
}

/* cele cislo v registru r na sirku typu: int, unsigned (32 bitu), short (16), char (8),
   bool (8, jen with_bool - vysledek funkce z knihovny C: horni bity nedefinovane);
   long, ukazatel, double - beze zmeny */
void AsmModule::fit_int (int r, CmmType * type, bool with_bool)
{
   CmmSimpleType * st = simple_type (type);
   if (st == nullptr || st->a_void || st->a_long || st->a_long_long ||
       st->a_float || st->a_double || st->a_long_double) return;
   if (st->a_bool && ! with_bool) return;
   int bits;
   if (st->a_bool || (st->a_char && ! st->a_int)) bits = 8;
   else if (st->a_short) bits = 16;
   else bits = 32;   // int, unsigned, signed, wchar_t
   a_shift_ri (true, r, 64 - bits);
   if (st->a_unsigned || st->a_bool) a_shr_ri (r, 64 - bits);   // shr - nuly
   else a_shift_ri (false, r, 64 - bits);                       // sar - znamenko
}

CLOSE_NAMESPACE

// kate: indent-width 1; show-tabs true; replace-tabs true; remove-trailing-spaces all
