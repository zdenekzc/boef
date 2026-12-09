#include "instr-asm.h"

#include "conv.h"
#ifdef PYTHON_GRM
#include "cmm_parser.hpp"
#else
#include "cmm_data.hpp"
#endif
#include "comp.h" // convExpr
#include "cmm-classes.h" // tridy, typy, rozlozeni dat

#include <iostream>
// #include <fstream>
// #include <sstream>
#include <cassert>
#include <cstring> // memcpy
#include <functional>

#include <cstdlib> // getenv, strtol, strtoll (pred pouzitim - c-mini)
#include "inf.h" // error
#include "textio.h" // recallFileName

using namespace std;

OPEN_NAMESPACE

inline int max (int a, int b) { return a>b ? a : b; }

#ifdef PYTHON_GRM
typedef CmmBasicKind CmmKind;
#else
typedef CmmBasic_kind CmmKind;
#endif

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

   AsmModule - generator kodu x86-64 (vystup instrukci: instr-pasm.cc)

   ====================================================================== */

static const int CALLER = (1 << rax) | (1 << rcx) | (1 << rdx) | (1 << rsi) | (1 << rdi) |
                          (1 << r8) | (1 << r9) | (1 << r10) | (1 << r11);
static const int CALLEE = (1 << rbx) | (1 << r12) | (1 << r13) | (1 << r14) | (1 << r15);
static const int ALL_REGS = CALLER | CALLEE;

static const int ORDER [] = { rax, rcx, rdx, rsi, rdi, r8, r9, r10, r11, rbx, r12, r13, r14, r15 };
static const int PARAM_REGS [] = { rdi, rsi, rdx, rcx, r8, r9 };

static inline int bit (int r) { return 1 << r; }

static int pick (int avail, int prefer = -1)
{
   if (prefer >= 0 && (avail & bit (prefer)) != 0) return prefer;
   for (int i = 0; i < 14; i++)
      if ((avail & bit (ORDER [i])) != 0)
         return ORDER [i];
   return -1;
}

static int max2 (int a, int b) { return a > b ? a : b; }
static int max3 (int a, int b, int c) { return max2 (a, max2 (b, c)); }
static int ershov (int a, int b) { return a == b ? a + 1 : max2 (a, b); }

static Memory mem_reg (int base, int size = 8)
{
   Memory m;
   m.base = base;
   m.size = size;
   return m;
}

/* ---------------------------------------------------------------------- */

/* umisteni promenne (CmmSimpleDecl::addr) */
class AsmVar
{
public:
   bool global;      // label, jinak [rbp + offset]
   int label;
   long offset;
   bool is_ref;      // reference: v promenne je adresa
   bool is_array;    // jmeno pole = adresa
   AsmVar () : global (false), label (0), offset (0), is_ref (false), is_array (false) { }
};

static AsmVar * var_of (CmmDecl * decl)
{
   CmmSimpleDecl * simple = decl == nullptr ? nullptr : decl->toSimpleDecl ();
   if (simple == nullptr) return nullptr;
   return (AsmVar *) simple->addr;
}

static bool is_unsigned_char (CmmType * type)
{
   CmmSimpleType * st = simple_type (type);
   return st != nullptr && st->a_char && st->a_unsigned;
}

/* double => 64bitovy obraz (float: zaokrouhleny na presnost float) */
static long long double_bits (double v, bool single = false)
{
   if (single) v = (float) v;
   long long result;
   memcpy (&result, &v, 8);
   return result;
}

/* T & f (): vysledek je adresa - typ vysledku ukazatel na T (registr, ne objekt
   ani xmm0); volajici hodnotu nacte (gen, callExpr), return vraci adresu (cur_ref) */
static CmmType * ref_result_ptr (CmmType * t)
{
   if (t != nullptr)
      if (CmmReferenceDeclarator * r = t->toReferenceDeclarator ())
      {
         CmmPointerDeclarator * p = new CmmPointerDeclarator;
         p->type_from = r->type_from;
         return p;
      }
   return t;
}

/* typ vysledku funkce (i metody); T & f () - ukazatel (ref_result_ptr) */
static CmmType * result_type (CmmSimpleDecl * d)
{
   if (d == nullptr || d->item_type == nullptr) return nullptr;
   if (CmmFunctionDeclarator * f = d->item_type->toFunctionDeclarator ())
      return ref_result_ptr (f->type_from);
   if (d->is_function) return nullptr;
   // promenna, polozka: ukazatel na funkci (i pres typedef)
   CmmType * t = strip_type (d->item_type);
   if (t != nullptr)
      if (CmmPointerDeclarator * p = t->toPointerDeclarator ())
      {
         CmmType * ft = strip_type (p->type_from);
         if (ft != nullptr)
            if (CmmFunctionDeclarator * f = ft->toFunctionDeclarator ())
               return f->type_from;
      }
   return nullptr;
}

/* inline funkce (v hlavicce) - v kazdem souboru vlastni (lokalni symbol) */
static bool is_inline_decl (CmmSimpleDecl * decl)
{
   if (decl->type_spec != nullptr)
      if (CmmDeclSpec * d = decl->type_spec->toDeclSpec ())
         return d->a_inline;
   return false;
}

/* const string & - predava se hodnota (retezec se nemeni; i retezcova konstanta) */
static bool const_str_ref (CmmSimpleDecl * p)
{
   if (! is_ref_decl (p) || ! is_string_type (p->item_type)) return false;
   for (CmmItem * t = p->type_spec; t != nullptr; )
   {
      if (t->toConstSpecifier () != nullptr) return true;
      if (CmmDeclSpec * d = t->toDeclSpec ()) t = d->type_spec; else break;
   }
   return false;
}

/* text retezcoveho literalu vcetne pokracovani "ab" "cd" */
static string string_text (CmmStringValue * sv)
{
   string text = sv->value;
   if (sv->cont != nullptr)
      for (CmmStringItem * it = sv->cont->first; it != nullptr; it = it->next)
      {
         string more = it->value;
         text = text.substr (0, text.length () - 1) + more.substr (1);
      }
   return text;
}

/* ---------------------------------------------------------------------- */

AsmModule::AsmModule () :
   lab_cnt (0),
   depth (0),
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
   return c_sizeof (e, v);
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
   long long i;
   if (const_value (e, i)) { v = (double) i; return true; }
   return false;
}

/* hodnota v registru r z typu from na typ to (cela cisla <=> double, float) */
void AsmModule::convert (int r, CmmType * from, CmmType * to)
{
   if (from == nullptr || to == nullptr) return;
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

void AsmModule::count_expr (CmmExpr * e)
{
   if (e == nullptr) return;
   e->is_imm = false;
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
   else if (kind == castExpr)
   {
      CmmExpr * p = e->toCastExpr ()->right;
      count_expr (p);
      need = p->reg_count; fixed = p->used_regs;
   }
   else if (kind == callExpr)
   {
      CmmCallExpr * call = e->toCallExpr ();
      for (CmmItem * a = call->param_list->first; a != nullptr; a = a->next)
         if (CmmExpr * x = a->toExpr ())
            count_expr (x);
      count_expr (call->left);
      need = 1;
      fixed = CALLER;
      if (e->item_type == nullptr)
         e->item_type = result_type (called_decl (call));   // volani pres ukazatel na funkci
      // s.get (i), s.last (), d.get (k): typ prvku
      if (CmmAccessExpr * access = call->left->toAccessExpr ())
      {
         bool p;
         if (CmmTemplateName * tn = cont_of_expr (access->left, p))
         {
            string name = get_simple_name (access->field_name);
            if (name == "get" || name == "last" || name == "top")
               e->item_type = targ_type (tn, is_seq (tn) ? 0 : 1);
         }
      }
   }
   else if (kind == indexExpr)
   {
      CmmIndexExpr * ix = e->toIndexExpr ();
      CmmExpr * left = ix->left;
      CmmExpr * right = index_of (ix);
      count_expr (left); count_expr (right);
      need = ershov (left->reg_count, right->reg_count);
      fixed = left->used_regs | right->used_regs;
      bool p;
      if (CmmTemplateName * tn = cont_of_expr (left, p))
         if (! p)
         {
            fixed = CALLER;   // cm_seq_at, cm_dict_ref
            e->item_type = targ_type (tn, is_seq (tn) ? 0 : 1);
         }
   }
   else if (kind == plusExpr || kind == minusExpr || kind == bitNotExpr || kind == logNotExpr ||
            kind == derefExpr || kind == addrExpr || kind == incExpr || kind == decExpr)
   {
      CmmExpr * p = e->toUnaryExpr ()->param;
      count_expr (p);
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
      need = max3 (c->left->reg_count, c->middle->reg_count, c->right->reg_count);
      fixed = c->left->used_regs | c->middle->used_regs | c->right->used_regs;
   }
   else if (kind == logAndExpr || kind == logOrExpr || kind == commaExpr)
   {
      CmmBinaryExpr * b = e->toBinaryExpr ();
      count_expr (b->left); count_expr (b->right);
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
         if (needs_rt_copy (b->left->item_type)) fixed = CALLER;      // cm_seq_copy_to, ...
      }
      if (str_expr (b->left) || str_expr (b->right) || is_string_type (b->left->item_type))
         fixed = CALLER;   // std::string: funkce cminirt (cm_cat, cm_strcmp, ...)
   }
   else if (kind == fieldExpr || kind == ptrFieldExpr)
   {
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
      count_expr (e->toDeleteExpr ()->param);
      need = 1; fixed = CALLER;
   }
   else if (kind == modernCastExpr)
   {
      CmmModernCastExpr * m = e->toModernCastExpr ();
      count_expr (m->param);
      need = m->param->reg_count; fixed = m->param->used_regs;
      if (m->cast_kind == dynamicCast) { need = 1; fixed = CALLER; }   // cm_dyncast
   }
   else if (kind == simpleName || kind == compoundName || kind == thisExpr ||
            kind == stringValue || kind == intValue || kind == charValue || kind == realValue)
   {
      need = 1;
   }
   else
   {
      fail ("Unsupported expression: " + kind_to_str (kind));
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
   return m;
}

void AsmModule::gen_addr (CmmExpr * e, int t, int avail)
{
   if (cpp_gen (e, t, avail, true)) return;   // objekt tridy C++ - vysledek volani (adresa)
   CmmKind kind = e->kind;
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
   if (is_value_type (e->item_type) && (kind == callExpr || kind == condExpr))
   {
      gen (e, t, avail);   // objekt (vysledek funkce) - hodnota je adresa
      return;
   }
   if ((kind == simpleName || kind == compoundName) && e->item_decl != nullptr && is_static_field (e->item_decl))
   {
      Memory m; m.base = NO_REG; m.label = static_field_label (convSimpleDecl (e->item_decl));
      a_lea (t, m);
   }
   else if (kind == simpleName && e->item_decl != nullptr && is_field (e->item_decl))
   {
      // polozka v metode: this->x
      CmmSimpleDecl * field = convSimpleDecl (e->item_decl);
      load_this (t);
      long off = field_offset (field);
      if (off != 0) a_op_ri (OP_ADD, t, off);
      if (is_ref_decl (field)) { Memory mr = mem_reg (t); a_load (t, mr); }
   }
   else if (kind == fieldExpr || kind == ptrFieldExpr)
   {
      CmmAccessExpr * access = e->toAccessExpr ();
      CmmSimpleDecl * field = access_field (access);
      if (is_static_field (field))
      {
         Memory m; m.base = NO_REG; m.label = static_field_label (field);
         a_lea (t, m);
         return;
      }
      if (kind == ptrFieldExpr) gen (access->left, t, avail);
      else gen_addr (access->left, t, avail);
      long off = field_offset (field);
      if (off != 0) a_op_ri (OP_ADD, t, off);
      if (is_ref_decl (field)) { Memory mr = mem_reg (t); a_load (t, mr); }
   }
   else if (kind == thisExpr)
   {
      load_this (t);
   }
   else if (kind == simpleName && is_extern_var (e->item_decl))
   {
      a_lea_extern (t, get_simple_name (e));   // extern int x; &x
   }
   else if (kind == compoundName && convSimpleDecl (e->item_decl) != nullptr && convSimpleDecl (e->item_decl)->is_function)
   {
      gen (e, t, avail);   // &T::f - adresa metody (jako f)
   }
   else if (kind == simpleName)
   {
      AsmVar * v = var_of (e->item_decl);
      if (v == nullptr)
      {
         // &f - adresa funkce (jako f)
         CmmSimpleDecl * f = convSimpleDecl (e->item_decl);
         if (f != nullptr && f->is_function) { gen (e, t, avail); return; }
         fail ("Unknown variable " + get_simple_name (e));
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
   else if (kind == indexExpr && container_index (e->toIndexExpr (), t, avail))
   {
      // s [i], d [k]: adresa prvku (cm_seq_at, cm_dict_ref)
   }
   else if (kind == indexExpr)
   {
      CmmIndexExpr * ix = e->toIndexExpr ();
      CmmExpr * left = ix->left;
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
   else
   {
      fail ("Not an lvalue: " + kind_to_str (kind));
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
   if (is_string_type (type) && ! is_pointer_type (type) && ! is_array_type (type))
      str_retain_inline (r);   // retezec: ulozeni drzi referenci (bez volani - zive registry)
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

static bool is_compare (CmmKind k)
{
   return k == ltExpr || k == leExpr || k == gtExpr || k == geExpr || k == eqExpr || k == neExpr;
}

void AsmModule::gen (CmmExpr * e, int t, int avail)
{
   avail |= bit (t);
   CmmKind kind = e->kind;

   if (e->is_imm)
   {
      a_mov_ri (t, e->imm_value);
      return;
   }

   if (cpp_gen (e, t, avail, false)) return;   // tridy C++ (Qt): plan volani (instr-asm-cpp.inc)
   if (string_expr (e, t, avail)) return;   // std::string: +, +=, =, porovnani, s [i]

   switch (kind)
   {
      case compoundName:
      case simpleName:
      {
         if (e->item_decl != nullptr && (is_field (e->item_decl) || is_static_field (e->item_decl)))
         {
            // polozka v metode (this->x), staticka polozka T::x
            gen_addr (e, t, avail);
            if (! is_aggregate (e->item_type)) load (t, mem_reg (t), e->item_type);
            return;
         }
         AsmVar * v = var_of (e->item_decl);
         if (v == nullptr)
         {
            // funkce jako hodnota (ukazatel na funkci)
            CmmSimpleDecl * f = convSimpleDecl (e->item_decl);
            string name = get_simple_name (e);
            if (f != nullptr && f->is_function && member_class (f) != nullptr && ! is_static_decl (f))
            {
               // &T::f - ukazatel na metodu (comp.cc fix_member_pointer): funkce T_f (this, ...)
               Memory m; m.base = NO_REG; m.label = method_label (member_class (f), f);
               a_lea (t, m);
               return;
            }
            if (f != nullptr && f->is_function)
            {
               if (is_defined_function (name))
               {
                  Memory m; m.base = NO_REG; m.label = func_label (name);
                  a_lea (t, m);
               }
               else a_lea_extern (t, name);
               return;
            }
            if (is_extern_var (e->item_decl))
            {
               a_lea_extern (t, name);   // adresa promenne z jineho souboru (stdout)
               if (! is_array_type (e->item_type) && ! is_aggregate (e->item_type))
                  load (t, mem_reg (t), e->item_type);
               return;
            }
            fail ("Unknown variable " + name);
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
            load (t, mem_reg (t), e->item_type);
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
         gen (c->right, t, avail);
         CmmType * to = e->item_type;
         if (CmmSubexprExpr * s = c->left->toSubexprExpr ())   // (value_t) d - typ z typedef
            if (s->param != nullptr && (s->ptr == nullptr || s->ptr->first == nullptr))
               to = spec_type (s->param);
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
         gen_addr (e->toAddrExpr ()->param, t, avail);
         return;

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
         gen_cond (c->left, false, f, avail);
         gen (c->middle, t, avail);
         convert (t, c->middle->item_type, e->item_type);
         a_jmp (end);
         a_bind (f);
         gen (c->right, t, avail);
         convert (t, c->right->item_type, e->item_type);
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

   fail ("Unsupported expression: " + kind_to_str (kind));
}

/* ------------------------------------------------------------------------ */

static AsmCond cond_of (CmmKind k)
{
   switch (k)
   {
      case ltExpr: return C_L;
      case leExpr: return C_LE;
      case gtExpr: return C_G;
      case geExpr: return C_GE;
      case eqExpr: return C_E;
      default:     return C_NE;
   }
}

static AsmCond negate_cond (AsmCond c)
{
   switch (c)
   {
      case C_L:  return C_GE;
      case C_LE: return C_G;
      case C_G:  return C_LE;
      case C_GE: return C_L;
      case C_B:  return C_AE;
      case C_BE: return C_A;
      case C_A:  return C_BE;
      case C_AE: return C_B;
      case C_E:  return C_NE;
      default:   return C_E;
   }
}

/* porovnani bez znamenka: <, <=, >, >= => below, above */
static AsmCond unsigned_cond (AsmCond c)
{
   switch (c)
   {
      case C_L:  return C_B;
      case C_LE: return C_BE;
      case C_G:  return C_A;
      case C_GE: return C_AE;
      default:   return c;
   }
}

/* cele cislo bez znamenka (unsigned, unsigned long, size_t, uint64_t, ...): deleni,
   zbytek, posun vpravo a porovnani bez znamenka (unsigned char a short se rozsiri na int) */
static bool is_unsigned_int (CmmType * type)
{
   CmmSimpleType * st = simple_type (type);
   return st != nullptr && st->a_unsigned && ! st->a_char && ! st->a_short;
}

static bool unsigned_operands (CmmExpr * left, CmmExpr * right)
{
   return is_unsigned_int (left->item_type) || (right != nullptr && is_unsigned_int (right->item_type));
}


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
            else fail ("Pointer difference with this element size is not supported");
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
   if (e->kind == simpleName)
   {
      AsmVar * v = var_of (e->item_decl);
      bool member = e->item_decl != nullptr && (is_field (e->item_decl) || is_static_field (e->item_decl) ||
                                                is_extern_var (e->item_decl));
      if (v == nullptr && ! member) fail ("Unknown variable " + get_simple_name (e));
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
      type = type->toReferenceDeclarator ()->type_from;   // f () = x pro T & f () (operator []): objekt s popisem
   if (is_value_type (type))
   {
      // a = b: kopie polozek (kontejnery vlastni kopie), vptr leve strany zustava
      if (kind != assignExpr) fail ("Unsupported operator for objects: " + kind_to_str (kind));
      int pool = needs_rt_copy (type) ? (avail & CALLEE) : avail;   // adresy prezijou volani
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
      int d = desc_value (type, left);
      if (d != 0)
      {
         // stara hodnota se uvolni; docasna hodnota (vysledek volani) se presune, jinak kopie
         bool move = moves_from (right);
         { int r = rax; a_mov_rr (r, r2); } rt_arg ();
         { int r = rax; a_mov_rr (r, r3); } rt_arg ();
         desc_arg (d);
         rt_finish (move ? "cm_set" : "cm_copy_set", 3);
         if (move) unlive_slot (right);
         if (cont_kind (type) == "") set_vptr (r2, class_of_type (type), tmp);
      }
      else
         copy_value (r2, r3, type, tmp);
      if (t != r2) a_mov_rr (t, r2);
      return;
   }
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
          ! is_char_type (type) && ! real)
      {
         mem.size = scalar_size (type);
         long long iv = c_int_fit (right->imm_value, type);   // bool b = 256 => 1, char c = 300
         a_store_imm (mem, iv);
         a_mov_ri (t, iv);
         return;
      }
      if (right->is_imm) a_mov_ri (rv, right->imm_value);
      convert (rv, right->item_type, type);
      store (mem, rv, type);
      if (t != rv) a_mov_rr (t, rv);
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
   load (rx, mem, type);
   bool uns = unsigned_operands (left, is_shift (kind) ? nullptr : right);
   if (is_div (kind) || is_shift (kind))
      emit_special (kind, rx, rv, right, uns, type);
   else
      emit_op (kind, rx, rv, right, uns);
   store (mem, rx, type);
   if (t != rx) a_mov_rr (t, rx);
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

void AsmModule::gen_call (CmmCallExpr * call, int t, int avail)
{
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
   if (is_string_ctor_call (call)) { string_ctor (args, t, avail); return; }   // string (p, n), ...
   if (container_method (call, t, avail)) return;                               // s.add (x), d.get (k), ...
   if (string_method (call, t, avail)) return;                                  // s.c_str (), ...
   if (to_string_call (call, args, t, avail)) return;                           // std::to_string (x)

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
      bool by_pointer = ! (func != nullptr && func->is_function) &&
                        ! (call->left->kind == simpleName && func == nullptr);
      if (by_pointer)
      {
         // (*f) (x) je totez co f (x)
         CmmExpr * fp = call->left;
         while (fp->kind == subexprExpr || fp->kind == derefExpr)
            fp = fp->kind == subexprExpr ? fp->toSubexprExpr ()->param : fp->toDerefExpr ()->param;
         if (class_of_type (fp->item_type) != nullptr && ! is_pointer_type (fp->item_type))
            fail ("Call of object without operator () (asm): " + get_simple_name (fp));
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
      if (! ret_slots.contains (call)) fail ("Object result outside of function body is not supported (asm)");
      SelfArg ret;
      ret.mode = SELF_LOC;
      ret.loc.mem = mem_reg (rbp);
      ret.loc.mem.offset = ret_slots [call];
      emit_call (self, args, func, target, avail, &ret);
      a_lea (t, ret.loc.mem);
      CmmClass * rc = class_of_type (result_type (func));
      if (rc != nullptr && is_cpp_class (rc))
      {
         cpp_live_off.add (ret_slots [call]);   // objekt C++ (QString f ()): destruktor na konci vyrazu
         cpp_live_cls.add (complete_class (rc));
         cpp_live_desc.add (0);
      }
      else if (int d = desc_value (result_type (func), call))
      {
         // objekt s retezci, kontejner: uvolni se na konci vyrazu, nepresune-li se (unlive_slot)
         cpp_live_off.add (ret_slots [call]);
         cpp_live_cls.add (rc);
         cpp_live_desc.add (d);
      }
      return;
   }
   emit_call (self, args, func, target, avail);
   if (t != rax) a_mov_rr (t, rax);
}

/* std::to_string (x) (include/string) - cm_str_long, ... (to_string_runtime) */
bool AsmModule::to_string_call (CmmCallExpr * call, Sequence <CmmExpr *> & args, int t, int avail)
{
   string rt = to_string_runtime (call);
   if (rt == "") return false;
   CallTarget target;
   target.kind = CALL_EXTERN;
   target.name = rt;
   SelfArg none;
   emit_call (none, args, nullptr, target, avail);
   if (t != rax) a_mov_rr (t, rax);
   return true;
}

bool AsmModule::returns_object (CmmSimpleDecl * d)
{
   if (d == nullptr || is_ctor_decl (d) || is_dtor_decl (d)) return false;
   CmmClass * rc = class_of_type (result_type (d));
   if (rc != nullptr && is_cpp_class (rc) && ! cpp_nontrivial (rc)) return false;   // QSize: rax (ABI)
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
      if (returns_object (called_decl (c))) out.add (c);
      obj_calls_expr (c->left, out);
      for (CmmItem * a = c->param_list->first; a != nullptr; a = a->next)
         obj_calls_expr (a->toExpr (), out);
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
      if (d->continue_block != nullptr)
         for (CmmItem * item = d->continue_block->first; item != nullptr; item = item->next)
            obj_calls_stat (item, out);
   }
   else if (CmmReturnStat * s = stat->toReturnStat ()) obj_calls_expr (s->return_expr, out);
   else if (CmmIfStat * s = stat->toIfStat ())
   {
      obj_calls_stat (s->cond, out);
      obj_calls_stat (s->then_stat, out);
      obj_calls_stat (s->else_stat, out);
   }
   else if (CmmWhileStat * s = stat->toWhileStat ()) { obj_calls_stat (s->cond, out); obj_calls_stat (s->body, out); }
   else if (CmmDoStat * s = stat->toDoStat ()) { obj_calls_stat (s->body, out); obj_calls_stat (s->cond_expr, out); }
   else if (CmmForStat * s = stat->toForStat ())
   {
      obj_calls_stat (s->from_expr, out);
      obj_calls_expr (s->iter_expr, out);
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
void AsmModule::emit_call (SelfArg & self, Sequence <CmmExpr *> & args, CmmSimpleDecl * fdecl,
                           CallTarget & target, int avail, SelfArg * ret)
{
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
   Sequence <CmmClass *> copy_cls;   // parametr tridy C++ hodnotou: kopie argumentu (instr-asm-cpp.inc)
   CmmItemSect * plist = params_of (fdecl);
   CmmItem * param = plist != nullptr ? plist->first : nullptr;
   while (param != nullptr && param->toSimpleDecl () != nullptr && is_void_param (param->toSimpleDecl ()))
      param = param->next;
   for (int i = 0; i < args.size (); i++)
   {
      bool ref = false;
      CmmType * ptype = nullptr;
      CmmClass * cc = nullptr;
      if (param != nullptr)
      {
         if (CmmSimpleDecl * p = param->toSimpleDecl ())
         {
            ref = (is_ref_decl (p) && ! const_str_ref (p)) || is_value_type (p->item_type);   // objekt hodnotou: adresa, kopii udela volany
            ptype = p->item_type;
            CmmClass * pc = class_of_type (p->item_type);
            if (pc != nullptr && is_cpp_class (pc) && ! is_ref_decl (p) && p->item_type->toPointerDeclarator () == nullptr)
               cc = complete_class (pc);
         }
         param = param->next;
      }
      copy_cls.add (cc);
      by_ref.add (ref);
      ptypes.add (ref ? nullptr : ptype);
   }
   bool external = target.kind == CALL_EXTERN;
   CmmType * rtype = result_type (fdecl);

   // plovouci carka v argumentech: obecny postup (xmm, prevody)
   bool any_real = false;
   for (int k = 0; k < args.size (); k++)
   {
      if (! by_ref.get (k) && (is_real_type (ptypes [k]) || is_real_type (args.get (k)->item_type)))
         any_real = true;
      if (! by_ref.get (k) && is_string_type (ptypes [k]) && ! str_expr (args.get (k)))
         any_real = true;   // prevod na string (char *, znak) - obecny postup
   }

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
            cpp_arg_addr (args.get (k), copy_cls [k], rax, avail_call);
         else if (is_string_type (ptypes [k]))
            str_value (args.get (k), rax, avail_call);
         else
         {
            gen (args.get (k), rax, avail_call);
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
               if (external && i >= first && ptypes [i - first] != nullptr && is_float_type (ptypes [i - first]))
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
         if (by_ref.get (k)) cpp_arg_addr (args.get (k), copy_cls [k], rax, avail_call);
         else gen (args.get (k), rax, avail_call);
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
            else if (by_ref.get (i - first)) cpp_arg_addr (args.get (i - first), copy_cls [i - first], r, avail_call & ~ filled);
            else gen (args.get (i - first), r, avail_call & ~ filled);
            filled |= bit (r);
         }
      }
      else
      {
         for (int i = 0; i < nreg; i++)
         {
            if (i < first) self_into (* hidden [i], rax, avail_call);
            else if (by_ref.get (i - first)) cpp_arg_addr (args.get (i - first), copy_cls [i - first], rax, avail_call);
            else gen (args.get (i - first), rax, avail_call);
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
      if (external && is_float_type (rtype)) a_cvt_x (true, 0);
      a_movq_rx (rax, 0);
   }
   else if (external && rtype != nullptr)
      fit_int (rax, rtype, true);   // int z knihovny C jen v eax (strcmp (a, b) < 0)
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

/* ======================================================================

   std::string: hodnota = cm_string (char *, NULL = ""),
   retezec se nemeni (cm_append, cm_str_set vytvori novy) - kopie je kopie
   ukazatele; operace funkcemi ../cminirt/cminirt.c

   ====================================================================== */

/* volani funkce behove knihovny: kazdy argument se spocita do rax a rt_arg ho ulozi
   na zasobnik; rt_finish je vyzvedne do registru parametru a zavola funkci (vysledek v rax)
   (drive rt_call se seznamem lambda funkci - cecko: samopreklad bez std::function)

      { int r = rax; gen (x, r, all); } rt_arg ();
      rt_finish ("cm_str", 1);
*/
void AsmModule::rt_arg ()
{
   a_push (rax); depth ++;
}

void AsmModule::rt_finish (string name, int count)
{
   for (int i = count; i > 0; i--)
   {
      a_pop (PARAM_REGS [i - 1]); depth --;
   }
   CallTarget target;
   target.kind = CALL_EXTERN;
   target.name = name;
   call_aligned (target);
}

/* hodnota typu string: string, retezcova konstanta, char * (kopie), znak, NULL */
void AsmModule::str_value (CmmExpr * x, int t, int avail)
{
   if (x == nullptr) { a_mov_ri (t, 0); return; }
   string id = get_simple_name (x);
   if (id == "nullptr" || id == "NULL") { a_mov_ri (t, 0); return; }
   int all = avail | CALLER;
   if (str_expr (x) || x->kind == stringValue) { gen (x, t, avail); return; }
   if (ptr_size (x) > 0)
      {
         { int r = rax; gen (x, r, all); } rt_arg ();
         rt_finish ("cm_str", 1);
      }
   else
      {
         { int r = rax; gen (x, r, all); } rt_arg ();
         rt_finish ("cm_str_char", 1);
      }
   if (t != rax) a_mov_rr (t, rax);
}

/* operand retezcove operace (const char *): string, char *, znak */
void AsmModule::str_operand (CmmExpr * x, int t, int avail)
{
   if (str_expr (x) || x->kind == stringValue || ptr_size (x) > 0)
   {
      gen (x, t, avail);
      return;
   }
   int all = avail | CALLER;
   {
      { int r = rax; gen (x, r, all); } rt_arg ();
      rt_finish ("cm_str_char", 1);
   }
   if (t != rax) a_mov_rr (t, rax);
}

/* NULL => "" (cm_cstr) */
void AsmModule::str_cstr (int t)
{
   if (empty_label == 0)
   {
      empty_label = new_label ();
      a_string_const (empty_label, "\"\"");
   }
   int ok = new_label ();
   a_test_rr (t, t);
   a_jcc (C_NE, ok);
   Memory m; m.base = NO_REG; m.label = empty_label;
   a_lea (t, m);
   a_bind (ok);
}

/* operatory se std::string */
bool AsmModule::string_expr (CmmExpr * e, int t, int avail)
{
   CmmKind kind = e->kind;
   int all = avail | CALLER;
   if (CmmBinaryExpr * b = e->toBinaryExpr ())
   {
      if (kind == condExpr || kind == commaExpr) return false;
      CmmExpr * left = b->left;
      CmmExpr * right = b->right;
      bool ls = str_expr (left);
      bool rs = str_expr (right);

      if (kind == addExpr && (ls || rs))
      {
         {
            { int r = rax; str_operand (left, r, all); } rt_arg ();
            { int r = rax; str_operand (right, r, all); } rt_arg ();
            rt_finish ("cm_cat", 2);
         }
         if (t != rax) a_mov_rr (t, rax);
         return true;
      }
      if (kind == addAssignExpr && ls)
      {
         {
            { int r = rax; gen_addr (left, r, all); } rt_arg ();
            { int r = rax; str_operand (right, r, all); } rt_arg ();
            rt_finish ((owned_string (left) || owned_place (left)) ? "cm_append_own" : "cm_append", 2);
         }
         if (t != rax) a_mov_rr (t, rax);
         return true;
      }
      if (kind == assignExpr)
      {
         if (CmmIndexExpr * index = left->toIndexExpr ())
            if (str_expr (index->left))
            {
               // s [i] = c => cm_str_set (&s, i, c) (kopie retezce)
               {
                  { int r = rax; gen_addr (index->left, r, all); } rt_arg ();
                  { int r = rax; gen (index_of (index), r, all); } rt_arg ();
                  { int r = rax; gen (right, r, all); } rt_arg ();
                  rt_finish ((owned_string (index->left) || owned_place (index->left)) ? "cm_str_set_own" : "cm_str_set", 3);
               }
               if (t != rax) a_mov_rr (t, rax);
               return true;
            }
         if (ls || is_string_type (left->item_type))
         {
            // s = x: cm_assign (vlastni lokalni retezec - stara hodnota -1), jinak cm_store (+1)
            {
               { int r = rax; gen_addr (left, r, all); } rt_arg ();
               { int r = rax; str_value (right, r, all); } rt_arg ();
               rt_finish ((owned_string (left) || owned_place (left)) ? "cm_assign" : "cm_store", 2);
            }
            if (t != rax) a_mov_rr (t, rax);
            return true;
         }
      }
      if ((ls || rs) && is_compare (kind))
      {
         {
            { int r = rax; str_operand (left, r, all); } rt_arg ();
            { int r = rax; str_operand (right, r, all); } rt_arg ();
            rt_finish ("cm_strcmp", 2);
         }
         // vysledek int (32 bitu): porovnani s nulou
         a_shift_ri (true, rax, 32);
         a_shift_ri (false, rax, 32);   // sar - znamenko
         a_op_ri (OP_CMP, rax, 0);
         a_setcc (cond_of (kind), rax);
         if (t != rax) a_mov_rr (t, rax);
         return true;
      }
   }
   // s [i] (cteni) - NULL je prazdny retezec
   if (CmmIndexExpr * index = e->toIndexExpr ())
      if (str_expr (index->left))
      {
         gen (index->left, t, avail);
         str_cstr (t);
         CmmExpr * i = index_of (index);
         a_push (t); depth ++;
         int ri = pick (avail & ~ bit (t), -1);
         if (ri < 0) ri = t;
         gen (i, ri, avail);
         int rp = pick (avail & ~ bit (ri));
         a_pop (rp); depth --;
         Memory m = mem_reg (rp); m.index = ri; m.scale = 1; m.size = 1;
         a_load (t, m);
         return true;
      }
   return false;
}

/* vyraz typu std::string - i string (p, n) a soucty s nim (typ neurcil comp.cc) */
bool AsmModule::str_expr (CmmExpr * x)
{
   if (x == nullptr) return false;
   if (is_str_expr (x)) return true;
   bool p;
   if (CmmIndexExpr * ix = x->toIndexExpr ())
      if (CmmTemplateName * tn = cont_of_expr (ix->left, p))
         if (! p) return arg_is_string (tn, is_seq (tn) ? 0 : 1);   // w [i] (Sequence <string>)
   if (CmmCallExpr * c = x->toCallExpr ())
   {
      if (CmmAccessExpr * access = c->left->toAccessExpr ())
         if (CmmTemplateName * tn = cont_of_expr (access->left, p))
         {
            string name = get_simple_name (access->field_name);
            return (name == "get" || name == "last" || name == "top") && arg_is_string (tn, is_seq (tn) ? 0 : 1);
         }
      return is_string_ctor_call (c);
   }
   if (x->kind == subexprExpr) return str_expr (x->toSubexprExpr ()->param);
   if (x->kind == addExpr) return str_expr (x->toBinaryExpr ()->left) || str_expr (x->toBinaryExpr ()->right);
   return false;
}

bool AsmModule::is_string_ctor_call (CmmCallExpr * call)
{
   CmmDecl * decl = call->left->item_decl;
   if (decl != nullptr && decl->toClass () != nullptr) return is_string_class (decl->toClass ());
   return decl == nullptr && get_simple_name (call->left) == "string";
}

/* string (p, n), string (n, c), string (x), string () */
void AsmModule::string_ctor (Sequence <CmmExpr *> & args, int t, int avail)
{
   int all = avail | CALLER;
   if (args.size () == 0) { a_mov_ri (t, 0); return; }
   if (args.size () == 1) { str_value (args.get (0), t, avail); return; }
   CmmExpr * a0 = args.get (0);
   CmmExpr * a1 = args.get (1);
   string name = ptr_size (a0) > 0 ? "cm_str_n" : "cm_str_rep";   // string (p, n), string (n, c)
   {
      { int r = rax; gen (a0, r, all); } rt_arg ();
      { int r = rax; gen (a1, r, all); } rt_arg ();
      rt_finish (name, 2);
   }
   if (t != rax) a_mov_rr (t, rax);
}

/* s.c_str (), s.length (), ... */
bool AsmModule::string_method (CmmCallExpr * call, int t, int avail)
{
   CmmAccessExpr * access = call->left->toAccessExpr ();
   if (access == nullptr) return false;
   CmmExpr * obj = access->left;
   bool is_ptr = access->kind == ptrFieldExpr;
   bool str = false;
   if (is_ptr)
   {
      CmmType * pt = strip_type (obj->item_type);
      if (pt != nullptr)
         if (CmmPointerDeclarator * p = pt->toPointerDeclarator ())
            str = is_string_type (p->type_from);
   }
   else
      str = str_expr (obj);
   if (! str) return false;

   string name = get_simple_name (access->field_name);
   Sequence <CmmExpr *> args;
   for (CmmItem * a = call->param_list->first; a != nullptr; a = a->next)
      if (CmmExpr * x = a->toExpr ())
         args.add (x);
   int all = avail | CALLER;

   if (name == "c_str" || name == "data")
   {
      str_obj_value (obj, is_ptr, t, all);
      str_cstr (t);
   }
   else if (name == "length" || name == "size" || name == "empty")
   {
      {
         { int r = rax; str_obj_value (obj, is_ptr, r, all); str_cstr (r); } rt_arg ();
         rt_finish ("strlen", 1);
      }
      if (name == "empty")
      {
         a_test_rr (rax, rax);
         a_setcc (C_E, rax);
      }
      if (t != rax) a_mov_rr (t, rax);
   }
   else if (name == "clear")
   {
      cont_addr (obj, is_ptr, t, all);
      Memory m = mem_reg (t);
      a_store_imm (m, 0);
      a_mov_ri (t, 0);
   }
   else if (name == "reserve")
      a_mov_ri (t, 0);
   else if (name == "substr")
   {
      {
         { int r = rax; str_obj_value (obj, is_ptr, r, all); } rt_arg ();
         { int r = rax; if (args.size () > 0) gen (args.get (0), r, all); else a_mov_ri (r, 0); } rt_arg ();
         { int r = rax; if (args.size () > 1) gen (args.get (1), r, all); else a_mov_ri (r, -1); } rt_arg ();
         rt_finish ("cm_substr", 3);
      }
      if (t != rax) a_mov_rr (t, rax);
   }
   else if (name == "find" || name == "rfind")
   {
      {
         { int r = rax; str_obj_value (obj, is_ptr, r, all); } rt_arg ();
         { int r = rax; if (args.size () > 0) str_operand (args.get (0), r, all); else a_mov_ri (r, 0); } rt_arg ();
         { int r = rax; if (args.size () > 1) gen (args.get (1), r, all);
                                             else a_mov_ri (r, name == "find" ? 0 : -1); } rt_arg ();
         rt_finish ("cm_" + name, 3);
      }
      if (t != rax) a_mov_rr (t, rax);
   }
   else
      fail ("Unknown method of std::string: " + name);
   return true;
}

/* ======================================================================

   Sequence <T>, Dictionary <K, V>: cm_Seq, cm_Dict
   (../cminirt/cminirt.h); prvky po 8 bajtech (char 1), funkce cminirt
   s prvkem hodnotou (cm_seq_add_v, ...)

   Prvek objekt (struktura bez kontejneru v polozkach): v kontejneru cely
   (velikost prvku = velikost objektu), jako hodnota je to jeho adresa
   (get, s [i], d [k]); vlozeni cm_seq_add (adresa), ulozeni a range-for
   kopie po 8 bajtech (copy_object).  Kontejner kontejneru, objekt
   s kontejnerem (bitova kopie by sdilela data), klic slovniku objekt
   a contains (operator ==) - chyba.

   ====================================================================== */

CmmType * AsmModule::pointer_to (CmmType * t)
{
   CmmPointerDeclarator * p = new CmmPointerDeclarator;
   p->type_from = t;
   return p;
}

/* typ argumentu sablony (T, K, V) */
CmmType * AsmModule::targ_type (CmmTemplateName * tn, int inx)
{
   CmmTemplateArg * arg = template_arg (tn, inx);
   if (arg == nullptr || arg->value == nullptr) return nullptr;
   if (CmmSimpleDecl * s = arg->value->toSimpleDecl ())
   {
      if (s->item_type != nullptr) return s->item_type;
      CmmType * t = spec_type (s->type_spec);
      for (CmmDeclarator * d = s->declarator; d != nullptr; d = d->inner_declarator)
         if (d->kind == pointerDeclarator) t = pointer_to (t);
      return t;
   }
   if (CmmExpr * e = arg->value->toExpr ()) return spec_type (e);
   return nullptr;
}

/* cele cislo (int) na adrese m - 32 bitu se znamenkem (size v cm_Seq, cm_Dict) */
void AsmModule::load32 (int r, Memory m)
{
   m.size = 8;
   a_load (r, m);
   a_shift_ri (true, r, 32);
   a_shift_ri (false, r, 32);
}

/* velikost prvku kontejneru */
long AsmModule::elem_size (CmmType * et)
{
   if (cont_kind (et) != "") fail ("Container of containers is not supported (asm)");
   if (is_value_type (et))
   {
      if (needs_rt_copy (et) && desc_class (class_of_type (et)) == 0)
         fail ("Container of objects with containers is not supported (asm)");
      return value_size (et);
   }
   return type_size (et);
}

/* klic slovniku: cele cislo, ukazatel, retezec */
void AsmModule::check_dict_key (CmmTemplateName * tn)
{
   if (is_value_type (targ_type (tn, 0))) fail ("Dictionary with object key is not supported (asm)");
}

/* hodnota prvku do registru r: string (kopie, znak), jinak prevod na typ prvku */
void AsmModule::elem_value (CmmTemplateName * tn, int inx, CmmExpr * x, int r, int all)
{
   if (arg_is_string (tn, inx)) { str_value (x, r, all); return; }
   gen (x, r, all);
   convert (r, x->item_type, targ_type (tn, inx));
}

/* klic slovniku (cele cislo, ukazatel, retezec) */
void AsmModule::dict_key (CmmTemplateName * tn, CmmExpr * x, int r, int all)
{
   if (arg_is_string (tn, 0)) str_operand (x, r, all);
   else gen (x, r, all);
}

/* s [i], d [k] - adresa prvku do t */
bool AsmModule::container_index (CmmIndexExpr * ix, int t, int avail)
{
   bool is_ptr;
   CmmTemplateName * tn = cont_of_expr (ix->left, is_ptr);
   if (tn == nullptr || is_ptr) return false;
   int all = avail | CALLER;
   CmmExpr * index = index_of (ix);
   if (is_seq (tn))
   {
      long es = elem_size (targ_type (tn, 0));
      {
         { int r = rax; gen_addr (ix->left, r, all); } rt_arg ();
         { int r = rax; gen (index, r, all); } rt_arg ();
         { int r = rax; a_mov_ri (r, es); } rt_arg ();
         rt_finish ("cm_seq_at", 3);
      }
   }
   else
   {
      long vs = elem_size (targ_type (tn, 1));
      check_dict_key (tn);
      int kind = arg_is_string (tn, 0) ? 1 : 0;
      {
         { int r = rax; gen_addr (ix->left, r, all); } rt_arg ();
         { int r = rax; a_mov_ri (r, kind); } rt_arg ();
         { int r = rax; dict_key (tn, index, r, all); } rt_arg ();
         { int r = rax; a_mov_ri (r, vs); } rt_arg ();
         rt_finish ("cm_dict_ref", 4);
      }
   }
   if (t != rax) a_mov_rr (t, rax);
   return true;
}

/* s.add (x), d.store (k, v), ... */
bool AsmModule::container_method (CmmCallExpr * call, int t, int avail)
{
   CmmAccessExpr * access = call->left->toAccessExpr ();
   if (access == nullptr) return false;
   bool is_ptr;
   CmmTemplateName * tn = cont_of_expr (access->left, is_ptr);
   if (tn == nullptr) return false;
   if (access->kind == ptrFieldExpr) is_ptr = true;

   string name = get_simple_name (access->field_name);
   Sequence <CmmExpr *> args;
   for (CmmItem * a = call->param_list->first; a != nullptr; a = a->next)
      if (CmmExpr * x = a->toExpr ())
         args.add (x);
   CmmExpr * a0 = args.size () > 0 ? args.get (0) : nullptr;
   CmmExpr * a1 = args.size () > 1 ? args.get (1) : nullptr;
   int all = avail | CALLER;

   if (is_seq (tn))
   {
      CmmType * et = targ_type (tn, 0);
      long es = elem_size (et);
      int ed = desc_targ (tn, 0);
      if ((name == "add" || name == "push" || name == "insertFirst") && is_value_type (et) && ed != 0 &&
          ! moves_from (a0))
      {
         // objekt s retezci z l-hodnoty: prvek je kopie (cm_copy)
         {
            { int r = rax; if (is_ptr) gen (access->left, r, all); else gen_addr (access->left, r, all); } rt_arg ();
            { int r = rax; gen (a0, r, all); } rt_arg ();
            { int r = rax; a_mov_ri (r, es); } rt_arg ();
            desc_arg (ed);
            rt_finish (name == "insertFirst" ? "cm_seq_insert_first_t" : "cm_seq_add_t", 4);
         }
         a_mov_ri (t, 0);
      }
      else if ((name == "pop" || name == "clear") && ed != 0)
      {
         {
            { int r = rax; if (is_ptr) gen (access->left, r, all); else gen_addr (access->left, r, all); } rt_arg ();
            desc_arg (ed);
            rt_finish (name == "pop" ? "cm_seq_pop_t" : "cm_seq_clear_t", 2);
         }
         a_mov_ri (t, 0);
      }
      else if (name == "add" || name == "push" || name == "insertFirst")
      {
         bool obj = is_value_type (et);   // objekt: adresa, cm_seq_add zkopiruje es bajtu
         {
            { int r = rax; if (is_ptr) gen (access->left, r, all); else gen_addr (access->left, r, all); } rt_arg ();
            { int r = rax; if (obj) gen (a0, r, all); else elem_value (tn, 0, a0, r, all);
                           if (! obj && arg_is_string (tn, 0)) str_retain_inline (r); } rt_arg ();   // prvek drzi referenci
            { int r = rax; a_mov_ri (r, es); } rt_arg ();
            if (obj) rt_finish (name == "insertFirst" ? "cm_seq_insert_first" : "cm_seq_add", 3);
            else rt_finish (name == "insertFirst" ? "cm_seq_insert_first_v" : "cm_seq_add_v", 3);
         }
         if (obj) unlive_slot (a0);       // docasny objekt (vysledek volani) se presunul
         a_mov_ri (t, 0);
      }
      else if (name == "get" || name == "last" || name == "top")
      {
         {
            { int r = rax; if (is_ptr) gen (access->left, r, all); else gen_addr (access->left, r, all); } rt_arg ();
            { int r = rax; if (name == "get") { gen (a0, r, all); }
                           else
                           {
                              cont_addr (access->left, is_ptr, r, all);   // size - 1
                              Memory m = mem_reg (r); m.offset = 8;
                              load32 (r, m);
                              a_op_ri (OP_SUB, r, 1);
                           } } rt_arg ();
            { int r = rax; a_mov_ri (r, es); } rt_arg ();
            rt_finish ("cm_seq_at", 3);
         }
         elem_result (t, et);   // prvek na adrese v rax => t
      }
      else if (name == "change")
      {
         {
            { int r = rax; if (is_ptr) gen (access->left, r, all); else gen_addr (access->left, r, all); } rt_arg ();
            { int r = rax; gen (a0, r, all); } rt_arg ();
            { int r = rax; a_mov_ri (r, es); } rt_arg ();
            rt_finish ("cm_seq_at", 3);
         }
         store_elem (tn, 0, a1, et, all);
         a_mov_ri (t, 0);
      }
      else if (name == "contains")
      {
         if (arg_is_string (tn, 0))
         {
            {
               { int r = rax; if (is_ptr) gen (access->left, r, all); else gen_addr (access->left, r, all); } rt_arg ();
               { int r = rax; str_operand (a0, r, all); } rt_arg ();
               rt_finish ("cm_seq_contains_str", 2);
            }
            bool_result (t);
         }
         else if (is_value_type (et))
            fail ("Sequence <object>::contains is not supported (asm)");   // operator ==
         else
         {
            {
               { int r = rax; if (is_ptr) gen (access->left, r, all); else gen_addr (access->left, r, all); } rt_arg ();
               { int r = rax; elem_value (tn, 0, a0, r, all); } rt_arg ();
               { int r = rax; a_mov_ri (r, es); } rt_arg ();
               rt_finish ("cm_seq_contains_v", 3);
            }
            if (t != rax) a_mov_rr (t, rax);
         }
      }
      else if (name == "pop")
      {
         {
            { int r = rax; if (is_ptr) gen (access->left, r, all); else gen_addr (access->left, r, all); } rt_arg ();
            rt_finish ("cm_seq_pop", 1);
         }
         a_mov_ri (t, 0);
      }
      else if (name == "clear")
      {
         // size = 0 (i cap - dalsi add pamet zvetsi pres realloc)
         cont_addr (access->left, is_ptr, t, all);
         Memory m = mem_reg (t); m.offset = 8; m.size = 8;
         a_store_imm (m, 0);
         a_mov_ri (t, 0);
      }
      else if (name == "size" || name == "empty")
      {
         cont_addr (access->left, is_ptr, t, all);
         Memory m = mem_reg (t); m.offset = 8;
         load32 (t, m);
         if (name == "empty") { a_test_rr (t, t); a_setcc (C_E, t); }
      }
      else
         fail ("Unknown method of Sequence: " + name);
   }
   else
   {
      CmmType * vt = targ_type (tn, 1);
      long vs = elem_size (vt);
      check_dict_key (tn);
      int kind = arg_is_string (tn, 0) ? 1 : 0;
      if (name == "store")
      {
         dict_ref (tn, access->left, is_ptr, kind, a0, vs, false, all);
         store_elem (tn, 1, a1, vt, all);
         a_mov_ri (t, 0);
      }
      else if (name == "get")
      {
         dict_ref (tn, access->left, is_ptr, kind, a0, vs, true, all);
         elem_result (t, vt);
      }
      else if (name == "contains")
      {
         {
            { int r = rax; if (is_ptr) gen (access->left, r, all); else gen_addr (access->left, r, all); } rt_arg ();
            { int r = rax; a_mov_ri (r, kind); } rt_arg ();
            { int r = rax; dict_key (tn, a0, r, all); } rt_arg ();
            rt_finish ("cm_dict_contains", 3);
         }
         bool_result (t);
      }
      else if (name == "clear")
      {
         // hodnoty s popisem a klice retezce se uvolni
         {
            { int r = rax; if (is_ptr) gen (access->left, r, all); else gen_addr (access->left, r, all); } rt_arg ();
            int vd = desc_targ (tn, 1);
            if (vd != 0) desc_arg (vd); else { int r = rax; a_mov_ri (r, 0); rt_arg (); }
            rt_finish ("cm_dict_clear_t", 2);
         }
         a_mov_ri (t, 0);
      }
      else if (name == "size" || name == "empty")
      {
         cont_addr (access->left, is_ptr, t, all);
         Memory m = mem_reg (t); m.offset = 24;
         load32 (t, m);
         if (name == "empty") { a_test_rr (t, t); a_setcc (C_E, t); }
      }
      else
         fail ("Unknown method of Dictionary: " + name);
   }
   return true;
}

/* hodnota (cm_string) promenne s retezcem (obj je retezec nebo ukazatel na nej) => r */
void AsmModule::str_obj_value (CmmExpr * obj, bool is_ptr, int r, int all)
{
   gen (obj, r, all);
   if (is_ptr) { Memory m = mem_reg (r); a_load (r, m); }
}

/* adresa kontejneru (obj je kontejner nebo ukazatel na nej) => r */
void AsmModule::cont_addr (CmmExpr * obj, bool is_ptr, int r, int all)
{
   if (is_ptr) gen (obj, r, all); else gen_addr (obj, r, all);
}

/* adresa hodnoty ve slovniku pro klic key => rax (cm_dict_get / cm_dict_ref) */
void AsmModule::dict_ref (CmmTemplateName * tn, CmmExpr * obj, bool is_ptr, int kind, CmmExpr * key, long vs, bool get, int all)
{
   { int r = rax; cont_addr (obj, is_ptr, r, all); } rt_arg ();
   { int r = rax; a_mov_ri (r, kind); } rt_arg ();
   { int r = rax; dict_key (tn, key, r, all); } rt_arg ();
   { int r = rax; a_mov_ri (r, vs); } rt_arg ();
   rt_finish (get ? "cm_dict_get" : "cm_dict_ref", 4);
}

/* ulozeni hodnoty prvku x na adresu v rax (vypocet hodnoty muze volat - adresa na zasobniku) */
void AsmModule::store_elem (CmmTemplateName * tn, int inx, CmmExpr * x, CmmType * et, int all)
{
   a_push (rax); depth ++;
   if (is_value_type (et))
   {
      int d = desc_targ (tn, inx);
      gen (x, rcx, all);   // adresa objektu
      a_pop (rdx); depth --;
      if (d != 0)
      {
         // objekt s retezci: stary prvek se uvolni, docasna hodnota se presune, jinak kopie
         bool move = moves_from (x);
         a_mov_rr (rax, rdx); rt_arg ();
         a_mov_rr (rax, rcx); rt_arg ();
         desc_arg (d);
         rt_finish (move ? "cm_set" : "cm_copy_set", 3);
         if (move) unlive_slot (x);
         return;
      }
      copy_object (rdx, rcx, value_size (et), rax);
      return;
   }
   elem_value (tn, inx, x, rcx, all);
   a_pop (rdx); depth --;
   if (arg_is_string (tn, inx))
   {
      // retezec: stary prvek -1, novy +1
      a_mov_rr (rax, rdx); rt_arg ();
      a_mov_rr (rax, rcx); rt_arg ();
      rt_finish ("cm_assign", 2);
      return;
   }
   store (mem_reg (rdx), rcx, et);
}

/* prvek na adrese v rax => t: objekt - adresa, jinak hodnota */
void AsmModule::elem_result (int t, CmmType * et)
{
   if (is_value_type (et)) { if (t != rax) a_mov_rr (t, rax); }
   else load (t, mem_reg (rax), et);
}

/* vysledek bool z cminirt (al) => t */
void AsmModule::bool_result (int t)
{
   a_op_ri (OP_AND, rax, 0xFF);
   if (t != rax) a_mov_rr (t, rax);
}

/* for (T x : s), for (T & x : s) - Sequence; index a adresa kontejneru v ramci (range_slots) */
void AsmModule::range_for (CmmForStat * s)
{
   CmmSimpleDecl * var = s->from_expr == nullptr ? nullptr : s->from_expr->toSimpleDecl ();
   bool is_ptr;
   CmmTemplateName * tn = cont_of_expr (s->iter_expr, is_ptr);
   if (var == nullptr || tn == nullptr || ! is_seq (tn)) fail ("Range for is supported only for Sequence (asm)");
   CmmType * et = targ_type (tn, 0);
   long es = elem_size (et);
   Memory mi = mem_reg (rbp); mi.offset = range_slots [s];       // index
   Memory mc = mem_reg (rbp); mc.offset = range_slots [s] + 8;   // adresa kontejneru

   count_expr (s->iter_expr);
   if (is_ptr) gen (s->iter_expr, rax, ALL_REGS); else gen_addr (s->iter_expr, rax, ALL_REGS);
   a_store (mc, rax);
   a_store_imm (mi, 0);
   int begin = new_label (), cont = new_label (), end = new_label ();
   a_bind (begin);
   a_load (rcx, mi);
   a_load (rdx, mc);
   Memory ms = mem_reg (rdx); ms.offset = 8;
   load32 (rax, ms);
   a_op_rr (OP_CMP, rcx, rax);
   a_jcc (C_GE, end);
   {
      { int r = rax; a_load (r, mc); } rt_arg ();
      { int r = rax; a_load (r, mi); } rt_arg ();
      { int r = rax; a_mov_ri (r, es); } rt_arg ();
      rt_finish ("cm_seq_at", 3);
   }
   AsmVar * v = var_of (var);
   Memory vm = var_mem (v);
   size_t mark = dtor_vars.size ();
   int vd = v->is_ref ? 0 : desc_class (class_of_type (et));
   if (v->is_ref) a_store (vm, rax);             // for (T & x : s) - adresa prvku
   else if (vd != 0)
   {
      // for (T x : s), objekt s retezci: vlastni kopie (cm_copy), uvolni se na konci pruchodu
      a_mov_rr (r12, rax);
      a_lea (rbx, vm);
      copy_value (rbx, r12, et, rax);
      DtorVar dv;
      dv.loc.mem = vm;
      dv.type = et;
      dtor_vars.add (dv);
   }
   else if (is_value_type (et))
   {
      a_lea (rcx, vm);                           // for (T x : s) - kopie objektu
      copy_object (rcx, rax, value_size (et), rdx);
   }
   else
   {
      load (rcx, mem_reg (rax), et);
      convert (rcx, et, var->item_type);
      store (vm, rcx, var->item_type);
   }
   loop_body (s->body, end, cont, (long) mark);
   emit_dtors (mark);
   while (dtor_vars.size () > (int) mark) dtor_vars.pop ();
   a_bind (cont);
   a_load (rcx, mi);
   a_op_ri (OP_ADD, rcx, 1);
   a_store (mi, rcx);
   a_jmp (begin);
   a_bind (end);
}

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
   if (kind == logNotExpr) { gen_cond (e->toUnaryExpr ()->param, ! jump_if, label, avail); return; }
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
      if (and_op != jump_if)
      {
         gen_cond (b->left, jump_if, label, avail);
         gen_cond (b->right, jump_if, label, avail);
      }
      else
      {
         int skip = new_label ();
         gen_cond (b->left, ! jump_if, skip, avail);
         gen_cond (b->right, jump_if, label, avail);
         a_bind (skip);
      }
      return;
   }
   if (is_compare (kind) && (str_expr (e->toBinaryExpr ()->left) || str_expr (e->toBinaryExpr ()->right)))
   {
      int t = pick (avail);
      gen (e, t, avail);   // cm_strcmp => 0 / 1
      a_test_rr (t, t);
      a_jcc (jump_if ? C_NE : C_E, label);
      return;
   }
   if (is_compare (kind) && (is_real_type (e->toBinaryExpr ()->left->item_type) ||
                             is_real_type (e->toBinaryExpr ()->right->item_type)))
   {
      gen_real_cond (e->toBinaryExpr (), jump_if, label, avail);
      return;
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

/* deklarace v podmince - if (T * p = f ()), while (...), switch (...): inicializace
   promenne (misto v ramci z scan_locals) a jeji hodnota v registru t; while ji
   pocita v kazdem pruchodu (podminka se vyhodnoti na zacatku cyklu) */
void AsmModule::cond_decl_value (CmmSimpleDecl * decl, int t)
{
   if (is_value_type (decl->item_type) || is_string_type (decl->item_type))
      fail ("Unsupported condition declaration (object, string): " + decl->item_name);
   AsmVar * v = var_of (decl);
   if (v == nullptr) fail ("Unsupported condition declaration: " + decl->item_name);
   code_local (decl);
   Memory m = var_mem (v);
   if (v->is_ref)
   {
      a_load (t, m);   // adresa (reference)
      Memory target;   // [t] (C-- nezna docasny objekt Memory ())
      target.base = t;
      load (t, target, decl->item_type);
      return;
   }
   load (t, m, decl->item_type);
}

void AsmModule::code_cond (CmmItem * item, bool jump_if, int label)
{
   if (CmmSimpleDecl * decl = item != nullptr ? item->toSimpleDecl () : nullptr)
   {
      cond_decl_value (decl, rax);
      test_value (rax, decl->item_type, jump_if, label);
      return;
   }
   CmmExpr * e = cond_expr (item);
   if (e == nullptr) fail ("Unsupported condition");
   count_expr (e);
   if (str_temps (e))
   {
      // docasne retezce: hodnota podminky, cm_tmp_end, test
      str_mark_begin ();
      int mark = cpp_full_begin ();
      if (cpp_classes.size () > 0 && cpp_is_cpp_expr (e)) gen (e, rax, ALL_REGS);
      else gen_bool_value (e, rax, ALL_REGS);
      cpp_full_end (mark, true);
      str_mark_end (true);
      a_test_rr (rax, rax);
      a_jcc (jump_if ? C_NE : C_E, label);
      return;
   }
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
   AsmVar * v = var_of (decl);
   if (v == nullptr) return;
   if (! v->global && ! v->is_ref && class_of_type (decl->item_type) != nullptr &&
       is_cpp_class (class_of_type (decl->item_type)) && decl->item_type->toPointerDeclarator () == nullptr)
   {
      cpp_local (decl);   // objekt tridy C++ (instr-asm-cpp.inc)
      return;
   }
   if (v->global)
   {
      if (! is_ref_decl (decl) && (object_needs (decl->item_type, true) || object_needs (decl->item_type, false) ||
                                   aggregate_init (decl->item_type, decl->construction_list.size ())))
         static_object (decl);
      return;
   }
   if (! v->is_ref && is_string_type (decl->item_type))
   {
      // string s; string s = x; string s (p, n)
      Sequence <CmmExpr *> args;
      for (int i = 0; i < decl->construction_list.size (); i++)
         args.add (decl->construction_list.get (i));
      CmmExpr * value = simple_init (decl);
      for (int i = 0; i < args.size (); i++) count_expr (args.get (i));
      if (value != nullptr) { count_expr (value); str_value (value, rax, ALL_REGS); }
      else string_ctor (args, rax, ALL_REGS);
      a_mov_rr (rdi, rax);
      rt_call0 ("cm_retain");   // vlastni reference (vraci tutez hodnotu)
      Memory m = var_mem (v);
      a_store (m, rax);
      if (! is_static_decl (decl))
      {
         DtorVar dv;
         dv.loc.mem = m;
         dv.type = decl->item_type;
         dv.str = true;
         dtor_vars.add (dv);
         owned_strings.store (decl, true);
      }
      return;
   }
   if (! v->is_ref && (is_value_type (decl->item_type) ||
                       (is_array_type (decl->item_type) && (object_needs (decl->item_type, true) ||
                        is_string_type (elem_type (decl->item_type)) || needs_rt_copy (decl->item_type)))))
   {
      // objekt, pole objektu nebo retezcu: vynulovat (polozky string, ukazatele)
      long size = decl_size (decl);
      for (long off = 0; off < size; off += 8)
      {
         Memory m = var_mem (v);
         m.offset += off;
         a_store_imm (m, 0);
      }
   }
   if (! v->is_ref && is_value_type (decl->item_type))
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
         // Outer x (inner) u agregatu bez konstruktoru: polozka, ne kopie (aggregate_init)
         if (! one && (ctors.size () > 0 || complete_class (class_of_type (decl->construction_list.get (0)->item_type)) == complete_class (cls)))
            src = decl->construction_list.get (0);
      }
      if (src != nullptr)
      {
         count_expr (src);
         gen (src, rax, ALL_REGS);   // adresa zdroje
         Memory m = var_mem (v);
         a_mov_rr (r12, rax);        // callee-saved (kopie kontejneru vola cminirt)
         a_lea (rbx, m);
         if (moves_from (src) && desc_value (decl->item_type, src) != 0)
         {
            move_value (rbx, r12, decl->item_type, rax);   // T x = f (): presun vysledku
            unlive_slot (src);
         }
         else
            copy_value (rbx, r12, decl->item_type, rax, desc_decl (decl));
         if (object_needs (decl->item_type, false))
         {
            DtorVar dv;
            dv.loc.mem = m;
            dv.type = decl->item_type;
            dtor_vars.add (dv);
         }
         else if (cont_kind (decl->item_type) != "" && desc_decl (decl) != 0 && ! is_static_decl (decl))
         {
            DtorVar dv;
            dv.loc.mem = m;
            dv.type = decl->item_type;
            dv.desc = desc_decl (decl);
            dtor_vars.add (dv);   // kontejner: cm_drop na konci bloku
         }
         return;
      }
      if (cont_kind (decl->item_type) != "" && desc_decl (decl) != 0 && ! is_static_decl (decl))
      {
         DtorVar dv;
         dv.loc.mem = var_mem (v);
         dv.type = decl->item_type;
         dv.desc = desc_decl (decl);
         dtor_vars.add (dv);   // kontejner bez inicializace: cm_drop na konci bloku
      }
   }
   // T x (a, b), T x {a, b}, docasny objekt T {a, b} (cm_tN, resolve_temps) - trida bez
   // konstruktoru: polozky v poradi (jako T x = {a, b}), zbytek nulovy
   bool aggregate = ! v->is_ref && aggregate_init (decl->item_type, decl->construction_list.size ());
   if (aggregate && ! object_needs (decl->item_type, true) && ! object_needs (decl->item_type, false))
   {
      zero_mem (var_mem (v), decl_size (decl));
      init_local (var_mem (v), decl->item_type, aggregate_list (decl->construction_list));
      return;
   }
   if (! v->is_ref && (object_needs (decl->item_type, true) || object_needs (decl->item_type, false)))
   {
      // objekt, pole objektu: konstruktor, destruktor na konci bloku
      ObjLoc loc;
      loc.mem = var_mem (v);
      Sequence <CmmExpr *> args;
      for (int i = 0; i < decl->construction_list.size (); i++)
         args.add (decl->construction_list.get (i));
      construct_object (loc, decl->item_type, args);   // i agregat T x (a, b)
      if (object_needs (decl->item_type, false))
      {
         DtorVar dv;
         dv.loc = loc;
         dv.type = decl->item_type;
         dtor_vars.add (dv);
      }
      return;
   }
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
            gen (value, rax, ALL_REGS);
            convert (rax, value->item_type, decl->item_type);
         }
         store (var_mem (v), rax, v->is_ref ? nullptr : decl->item_type);
      }
   }
}

/* trida (i se svymi bazemi) bez polozek a virtualnich metod */
static bool empty_class (CmmClass * cls, int depth = 0)
{
   if (cls == nullptr || depth > 50) return true;
   if (has_vptr (cls) || is_cpp_class (cls)) return false;
   if (cls->members != nullptr)
      for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * d = item->toSimpleDecl ())
            if (is_field (d)) return false;
   if (cls->base_list != nullptr)
      for (CmmBaseItem * b = cls->base_list->first; b != nullptr; b = b->next)
         if (b->from_cls != nullptr && ! empty_class (complete_class (convClass (b->from_cls->item_decl)), depth + 1))
            return false;
   return true;
}

/* trida bez uzivatelskeho konstruktoru inicializovana argumenty (T x (a, b), T {a, b}):
   agregat - polozky v poradi */
bool AsmModule::aggregate_init (CmmType * type, int arg_count)
{
   if (arg_count <= 0 || is_string_type (type) || cont_kind (type) != "") return false;
   CmmClass * cls = complete_class (class_of_type (type));
   if (cls == nullptr || is_cpp_class (cls)) return false;
   Sequence <CmmSimpleDecl *> ctors;
   constructors (cls, ctors);
   if (ctors.size () > 0) return false;
   if (base_class (cls) != nullptr && ! empty_class (base_class (cls)))
      fail ("Aggregate initialization of derived class is not supported (asm): " + cls->item_name);
   return true;
}

/* argumenty T (a, b) jako seznam { a, b } pro init_local */
CmmInitList * AsmModule::aggregate_list (Sequence <CmmExpr *> & args)
{
   CmmInitList * list = new CmmInitList;
   list->kind = initList;
   for (int i = 0; i < args.size (); i++)
   {
      CmmInitSimple * s = new CmmInitSimple;
      s->kind = initSimple;
      s->inner_expr = args.get (i);
      list->add (s);
   }
   return list;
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
         CmmInitItem * it = list->first;
         if (cls->members != nullptr)
            for (CmmItem * item = cls->members->first; item != nullptr && it != nullptr; item = item->next)
               if (CmmSimpleDecl * f = item->toSimpleDecl ())
                  if (is_field (f))
                  {
                     Memory e = m; e.offset += field_offset (f);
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
   count_expr (e);
   if (is_string_type (type)) str_value (e, rax, ALL_REGS);
   else if (! is_array_type (type) && class_of_type (type) != nullptr)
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

void AsmModule::code_stat (CmmItem * stat)
{
   if (stat == nullptr) return;
   CmmKind kind = stat->kind;

   if (CmmCompoundStat * s = stat->toCompoundStat ())
   {
      size_t mark = dtor_vars.size ();
      for (CmmItem * item = s->body->first; item != nullptr; item = item->next)
         code_stat (item);
      emit_dtors (mark);
      while (dtor_vars.size () > (int) mark) dtor_vars.pop ();
   }
   else if (CmmSimpleStat * s = stat->toSimpleStat ())
   {
      bool mark = str_temps (s->inner_expr);
      if (mark) str_mark_begin ();
      code_expr (s->inner_expr);
      if (mark) str_mark_end (false);
   }
   else if (CmmSimpleDecl * d = stat->toSimpleDecl ())
   {
      bool mark = ! d->is_function && str_temps (d);
      if (mark) str_mark_begin ();
      int live = cpp_full_begin ();   // nepresunute vysledky volani (objekty C--) - cm_drop
      code_local (d);
      if (d->continue_block != nullptr)
         for (CmmItem * item = d->continue_block->first; item != nullptr; item = item->next)
            if (CmmSimpleDecl * d2 = item->toSimpleDecl ())
               code_local (d2);
      cpp_full_end_desc (live);
      if (mark) str_mark_end (false);
   }
   else if (CmmReturnStat * s = stat->toReturnStat ())
   {
      if (s->return_expr != nullptr && cpp_return (s->return_expr))
      {
         // objekt tridy C++ (instr-asm-cpp.inc): vysledek v rax
      }
      else if (s->return_expr != nullptr)
      {
         if (cur_ref)
         {
            // T & f (): adresa
            count_expr (s->return_expr);
            gen_addr (s->return_expr, rax, ALL_REGS);
         }
         else if (is_value_type (cur_result))
         {
            // vysledek objekt, kontejner: kopie do mista volajiciho (ret_var), adresa v rax;
            // vysledek volani (docasna hodnota s popisem cm_Type) se presune
            count_expr (s->return_expr);
            int live = cpp_full_begin ();
            gen (s->return_expr, rax, ALL_REGS);   // adresa zdroje
            a_mov_rr (r12, rax);
            Memory rm = var_mem (ret_var);
            a_load (rbx, rm);
            if (moves_from (s->return_expr) && desc_value (cur_result, s->return_expr) != 0)
            {
               move_value (rbx, r12, cur_result, rax);
               unlive_slot (s->return_expr);
            }
            else
               copy_value (rbx, r12, cur_result, rax, desc_value (cur_result, s->return_expr));
            a_mov_rr (rax, rbx);
            cpp_full_end (live, true);
         }
         else if (is_string_type (cur_result))
         {
            // +1 pro volajiciho, konec prikazu; po destruktorech cm_tmp_own (nize)
            str_mark_begin ();
            count_expr (s->return_expr);
            str_value (s->return_expr, rax, ALL_REGS);
            a_mov_rr (rdi, rax);
            rt_call0 ("cm_retain");
            str_mark_end (true);
         }
         else
         {
            code_expr (s->return_expr);
            convert (rax, s->return_expr->item_type, cur_result);
         }
      }
      if (dtor_vars.size () > 0)
      {
         // vysledek v r13 (callee-saved, destruktory poli pouzivaji rbx a r12)
         a_mov_rr (r13, rax);
         emit_dtors (0);
         a_mov_rr (rax, r13);
      }
      if (s->return_expr != nullptr && ! cur_ref && is_string_type (cur_result))
      {
         a_mov_rr (rdi, rax);
         rt_call0 ("cm_tmp_own");   // vysledek na zasobnik volajiciho
      }
      a_jmp (ret_label);
   }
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
      if (s->iter_expr != nullptr) { range_for (s); return; }
      int begin = new_label (), cont = new_label (), end = new_label ();
      size_t for_mark = dtor_vars.size ();   // promenne z inicializace (for (string t = ...))
      if (s->from_expr != nullptr) code_stat (s->from_expr);
      a_bind (begin);
      if (s->cond_expr != nullptr) { count_expr (s->cond_expr); gen_cond (s->cond_expr, false, end, ALL_REGS); }
      loop_body (s->body, end, cont);
      a_bind (cont);
      if (s->step_expr != nullptr)
      {
         bool mark = str_temps (s->step_expr);
         if (mark) str_mark_begin ();
         code_expr (s->step_expr);
         if (mark) str_mark_end (false);
      }
      a_jmp (begin);
      a_bind (end);
      emit_dtors (for_mark);   // misto v ramci po cyklu prevezme jina promenna
      while (dtor_vars.size () > for_mark) dtor_vars.pop ();
   }
   else if (CmmSwitchStat * s = stat->toSwitchStat ())
   {
      code_switch (s);
   }
   else if (kind == breakStat)
   {
      if (break_labels.size () == 0) fail ("break outside of loop");
      emit_dtors (break_marks.last ());
      a_jmp (break_labels.last ());
   }
   else if (kind == continueStat)
   {
      if (continue_labels.size () == 0) fail ("continue outside of loop");
      emit_dtors (continue_marks.last ());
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
   else
   {
      fail ("Unsupported statement: " + kind_to_str (kind));
   }
}

void AsmModule::loop_body (CmmItem * body, int brk, int cont, long mark)
{
   break_labels.push (brk);
   continue_labels.push (cont);
   break_marks.add (mark >= 0 ? mark : dtor_vars.size ());   // mark: promenna cyklu (range-for) se uvolni i pri break
   continue_marks.add (mark >= 0 ? mark : dtor_vars.size ());
   code_stat (body);
   break_labels.pop ();
   continue_labels.pop ();
   break_marks.pop ();
   continue_marks.pop ();
}

/* switch: porovnani s konstantami case, telo s navestimi */
void AsmModule::code_switch (CmmSwitchStat * s)
{
   CmmSimpleDecl * decl = s->cond != nullptr ? s->cond->toSimpleDecl () : nullptr;
   CmmExpr * e = cond_expr (s->cond);
   if (e == nullptr && decl == nullptr) fail ("Unsupported switch");
   CmmCompoundStat * body = s->body->toCompoundStat ();
   if (body == nullptr) fail ("Unsupported switch body");
   if (decl != nullptr) cond_decl_value (decl, rax);   // switch (int k = f ())
   else code_expr (e);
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
         a_op_ri (OP_CMP, rax, v);
         a_jcc (C_E, l);
      }
      else if (item->kind == defaultStat)
      {
         int l = new_label ();
         labels.store (item, l);
         default_label = l;
      }
   }
   a_jmp (default_label);
   break_labels.push (end);
   break_marks.add (dtor_vars.size ());
   size_t mark = dtor_vars.size ();
   for (CmmItem * item = body->body->first; item != nullptr; item = item->next)
   {
      if (labels.contains (item)) a_bind (labels.get (item));
      else code_stat (item);
   }
   emit_dtors (mark);
   while (dtor_vars.size () > (int) mark) dtor_vars.pop ();
   break_labels.pop ();
   break_marks.pop ();
   a_bind (end);
}

/* ======================================================================

   Funkce

   ====================================================================== */

void AsmModule::alloc_local (CmmSimpleDecl * decl, long & offset)
{
   AsmVar * v = new AsmVar;
   v->is_ref = is_ref_decl (decl);
   v->is_array = is_array_type (decl->item_type) && ! v->is_ref;
   long size = v->is_ref ? 8 : decl_size (decl);
   size = (size + 7) / 8 * 8;
   offset -= size;
   v->offset = offset;
   decl->addr = v;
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
   else if (CmmSimpleDecl * d = stat->toSimpleDecl ())
   {
      if (is_static_decl (d)) { global_variable (d, true); return; }
      alloc_local (d, offset);
      if (d->continue_block != nullptr)
         for (CmmItem * item = d->continue_block->first; item != nullptr; item = item->next)
            if (CmmSimpleDecl * d2 = item->toSimpleDecl ())
               alloc_local (d2, offset);
   }
   else if (CmmIfStat * s = stat->toIfStat ())
   {
      // if (T * p = ...): promenna podminky jako lokalni promenna (i pro else)
      long save = offset;
      scan_locals (s->cond->toSimpleDecl (), offset, min_offset);
      scan_locals (s->then_stat, offset, min_offset);
      scan_locals (s->else_stat, offset, min_offset);
      if (offset < min_offset) min_offset = offset;
      offset = save;
   }
   else if (CmmWhileStat * s = stat->toWhileStat ())
   {
      long save = offset;
      scan_locals (s->cond->toSimpleDecl (), offset, min_offset);
      scan_locals (s->body, offset, min_offset);
      if (offset < min_offset) min_offset = offset;
      offset = save;
   }
   else if (CmmDoStat * s = stat->toDoStat ()) scan_locals (s->body, offset, min_offset);
   else if (CmmSwitchStat * s = stat->toSwitchStat ())
   {
      long save = offset;
      scan_locals (s->cond->toSimpleDecl (), offset, min_offset);
      scan_locals (s->body, offset, min_offset);
      if (offset < min_offset) min_offset = offset;
      offset = save;
   }
   else if (CmmForStat * s = stat->toForStat ())
   {
      long save = offset;
      if (s->iter_expr != nullptr)
      {
         // for (T x : s): index a adresa kontejneru
         offset -= 16;
         range_slots [s] = offset;
      }
      scan_locals (s->from_expr, offset, min_offset);
      scan_locals (s->body, offset, min_offset);
      if (offset < min_offset) min_offset = offset;
      offset = save;
   }
   if (offset < min_offset) min_offset = offset;
}

/* prolog: push rbp, ramec, callee-saved registry (rsp = rbp - frame - 40) */
int AsmModule::goto_label (string name)
{
   if (! goto_labels.contains (name)) goto_labels.store (name, new_label ());
   return goto_labels.get (name);
}

/* promenna z jineho souboru: extern int x; nebo z nahradni hlavicky (stdout, stderr) -
   adresa pres a_lea_extern */
bool AsmModule::is_extern_var (CmmDecl * decl)
{
   CmmSimpleDecl * d = convSimpleDecl (decl);
   if (d == nullptr || d->is_function || is_func_decl (d) || is_field (decl) || is_static_field (decl)) return false;
   if (var_of (decl) != nullptr) return false;
   return extern_vars.contains (d) || from_system (d);
}

void AsmModule::func_prologue (int label, string name)
{
   goto_labels.clear ();
   a_func_begin (label, name);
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
   if (cur_result != nullptr && is_real_type (cur_result))
      a_movq_xr (0, rax);   // vysledek double v xmm0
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
long AsmModule::frame_of (CmmSimpleDecl * pdecl, CmmItem * body, bool with_this, Sequence <CmmSimpleDecl *> & params)
{
   long offset = 0;
   this_var = nullptr;
   ret_var = nullptr;
   dtor_vars.clear ();
   break_marks.clear ();
   continue_marks.clear ();
   ret_slots.clear ();
   range_slots.clear ();
   if (returns_object (pdecl))
   {
      // adresa mista pro vysledek (skryty prvni parametr)
      ret_var = new AsmVar;
      offset -= 8;
      ret_var->offset = offset;
   }
   if (with_this)
   {
      this_var = new AsmVar;
      offset -= 8;
      this_var->offset = offset;
   }
   // parametry: cela cisla a ukazatele rdi, rsi, ... (6), double xmm0 .. xmm7, dalsi na zasobniku
   param_src.clear ();
   int ngp = (ret_var != nullptr ? 1 : 0) + (with_this ? 1 : 0), nxmm = 0, nstack = 0;
   CmmItemSect * plist = params_of (pdecl);
   if (plist != nullptr)
      for (CmmItem * p = plist->first; p != nullptr; p = p->next)
         if (CmmSimpleDecl * s = p->toSimpleDecl ())
         {
            if (s->item_name == "" || is_void_param (s)) continue; // f (void)
            bool ref = is_ref_decl (s) && ! const_str_ref (s);   // const string &: hodnota
            bool real = is_real_type (s->item_type) && ! ref;
            int src;
            if (real ? nxmm < 8 : ngp < 6) src = real ? 100 + nxmm ++ : ngp ++;
            else src = -1;
            if (src < 0)
            {
               // parametr na zasobniku volajiciho: [rbp + 16 + 8 k]
               AsmVar * v = new AsmVar;
               v->is_ref = ref;
               v->offset = 16 + 8 * nstack ++;
               s->addr = v;
               if (is_value_type (s->item_type) && ! ref) fail ("Object parameter on stack is not supported (asm)");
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
            {
               alloc_local (s, offset);
               if (const_str_ref (s)) var_of (s)->is_ref = false;
            }
            params.add (s);
            param_src.add (src);
         }
   long min_offset = offset;
   scan_locals (body, offset, min_offset);

   // mista pro vysledky volani vracejicich objekt (kazde volani sve)
   Sequence <CmmCallExpr *> calls;
   obj_calls_stat (body, calls);
   for (size_t i = 0; i < calls.size (); i++)
      if (! ret_slots.contains (calls [i]))
      {
         min_offset -= (value_size (result_type (called_decl (calls [i]))) + 7) / 8 * 8;
         ret_slots [calls [i]] = min_offset;
      }
   // docasne objekty trid C++ (instr-asm-cpp.inc)
   cpp_temp_size = cpp_stat_bytes (body);
   if (pdecl != nullptr && pdecl->item_name == "main")
      for (size_t i = 0; i < global_objects.size (); i++)
         cpp_temp_size += cpp_stat_bytes (global_objects [i]);   // globalni objekty trid C++
   min_offset -= cpp_temp_size;
   cpp_temp_base = min_offset;
   cpp_temp_used = 0;
   cpp_live_off.clear ();
   cpp_live_cls.clear ();
   cpp_live_desc.clear ();
   return (- min_offset + 15) / 16 * 16;
}

/* parametry z registru do promennych (this v rdi) */
void AsmModule::store_params (Sequence <CmmSimpleDecl *> & params, bool with_this)
{
   int k = 0;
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
      if (src < 0) continue;   // na zasobniku
      CmmSimpleDecl * p = params.get (i);
      Memory m = var_mem (var_of (p));
      if (src >= 100)
      {
         a_movq_rx (rax, src - 100);
         store (m, rax, p->item_type);   // double 8 bajtu, float 4 (cvtsd2ss)
      }
      else if (is_value_type (p->item_type) || is_ref_decl (p) || is_array_type (p->item_type) || is_string_type (p->item_type))
         a_store (m, PARAM_REGS [src]);   // objekt hodnotou: zatim adresa originalu; retezec - vypujceny
      else
         store (m, PARAM_REGS [src], p->item_type);   // skalar: na typ parametru (bool, int) jako v C
   }
   // objekty a kontejnery hodnotou: vlastni kopie (az po ulozeni vsech parametru - volani)
   for (int i = 0; i < params.size (); i++)
   {
      CmmSimpleDecl * p = params.get (i);
      if (param_src [i] < 0 || ! is_value_type (p->item_type) || is_ref_decl (p)) continue;
      Memory m = var_mem (var_of (p));
      a_load (r12, m);
      a_lea (rbx, m);
      copy_value (rbx, r12, p->item_type, rax, desc_decl (p));
      bool cpp_param = class_of_type (p->item_type) != nullptr && is_cpp_class (class_of_type (p->item_type));
      if (object_needs (p->item_type, false) && ! cpp_param)   // trida C++: kopii (docasny objekt) rusi volajici
      {
         DtorVar dv;
         dv.loc.mem = m;
         dv.type = p->item_type;
         dtor_vars.add (dv);   // destruktor kopie na konci funkce
      }
      else if (cont_kind (p->item_type) != "" && desc_decl (p) != 0)
      {
         DtorVar dv;
         dv.loc.mem = m;
         dv.type = p->item_type;
         dv.desc = desc_decl (p);
         dtor_vars.add (dv);   // kopie kontejneru: cm_drop na konci funkce
      }
   }
}

void AsmModule::code_function (CmmSimpleDecl * decl)
{
   Sequence <CmmSimpleDecl *> params;
   cpp_current_class = nullptr;
   frame_size = frame_of (decl, decl->body, false, params);
   cur_result = result_type (decl);
   cur_ref = returns_ref (decl);
   bool is_main = decl->item_name == "main";

   func_local = is_static_decl (decl) || is_inline_decl (decl);   // static void usage (), inline - v kazdem souboru zvlast
   func_prologue (func_label (decl->item_name), decl->item_name);
   store_params (params, false);
   ret_label = new_label ();

   if (is_main)
   {
      // globalni objekty: konstruktory pred telem main, destruktory (cm_global_fini) na konci
      Sequence <DtorVar> fini;
      for (size_t i = 0; i < global_objects.size (); i++)
      {
         CmmSimpleDecl * d = global_objects [i];
         ObjLoc loc;
         loc.mem = var_mem (var_of (d));
         Sequence <CmmExpr *> args;
         for (int k = 0; k < d->construction_list.size (); k++)
            args.add (d->construction_list.get (k));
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
      if (fini.size () > 0)
      {
         global_fini = named_label ("cm_global_fini", true);
         add_pending_fini (global_fini, fini);
         register_fini (global_fini);
      }
   }

   code_stat (decl->body);
   emit_dtors (0);    // parametry hodnotou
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

/* ======================================================================

   Tridy: rozlozeni objektu, polozky, this, metody, konstruktory,
   destruktory, new / delete, tabulky virtualnich metod

   ====================================================================== */

bool AsmModule::is_object_type (CmmType * type)
{
   if (type == nullptr || type->toPointerDeclarator () != nullptr) return false;
   return class_of_type (type) != nullptr;
}

bool AsmModule::is_aggregate (CmmType * type)
{
   return is_array_type (type) || is_object_type (type) || cont_kind (type) != "";
}

/* "Sequence", "Dictionary" nebo "" */
string AsmModule::cont_kind (CmmType * t)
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

/* hodnota je adresa a kopie se dela po polozkach: objekt, Sequence, Dictionary */
bool AsmModule::is_value_type (CmmType * type)
{
   return is_object_type (type) || cont_kind (type) != "";
}

long AsmModule::value_size (CmmType * type)
{
   string k = cont_kind (type);
   if (k == "Sequence") return 24;     // cm_Seq: data, size, cap, esize
   if (k == "Dictionary") return 40;   // cm_Dict: keys, vals, used, size, cap, vsize, kind
   return class_size (class_of_type (type));
}

/* kopie potrebuje volani (kontejner, i v polozce objektu) - adresy v callee-saved registrech */
bool AsmModule::needs_rt_copy (CmmType * type)
{
   if (cont_kind (type) != "") return true;
   CmmExpr * lim = nullptr;
   CmmClass * cls = class_of_type (type);
   if (cls == nullptr && is_array_type (type)) return needs_rt_copy (elem_type (type));
   if (cls == nullptr) return false;
   if (desc_class (cls) != 0) return true;   // retezce, kontejnery: cm_copy
   for (CmmClass * c = cls; c != nullptr; c = base_class (c))
      if (c->members != nullptr)
         for (CmmItem * item = c->members->first; item != nullptr; item = item->next)
            if (CmmSimpleDecl * f = item->toSimpleDecl ())
               if (is_field (f) && ! is_ref_decl (f) && needs_rt_copy (f->item_type))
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

/* kopie hodnoty (objekt, kontejner) z [src] do [dst]; dst, src v callee-saved registrech,
   pokud needs_rt_copy (type); tmp - pomocny registr */
void AsmModule::copy_value (int dst, int src, CmmType * type, int tmp, int cdesc)
{
   string k = cont_kind (type);
   CmmClass * dcls = k == "" ? class_of_type (type) : nullptr;
   if (int d = desc_class (dcls))
   {
      // objekt s retezci a kontejnery: cm_copy (retezce +1, vlastni kontejnery), vptr cile
      { int r = rax; a_mov_rr (r, dst); } rt_arg ();
      { int r = rax; a_mov_rr (r, src); } rt_arg ();
      desc_arg (d);
      rt_finish ("cm_copy", 3);
      set_vptr (dst, dcls, tmp);
      return;
   }
   if (k != "")
   {
      int d = cdesc;   // popis kontejneru (z deklarace, vyrazu)
      CmmType * st = d == 0 ? strip_type (type) : nullptr;
      if (st != nullptr)
         if (CmmTemplateName * tn = st->toTemplateName ())
            d = desc_cont (tn);
      if (d != 0)
      {
         // kontejner: cm_copy podle popisu (retezce v prvcich +1, objekty vlastni kopie)
         { int r = rax; a_mov_rr (r, dst); } rt_arg ();
         { int r = rax; a_mov_rr (r, src); } rt_arg ();
         desc_arg (d);
         rt_finish ("cm_copy", 3);
         return;
      }
      {
         { int r = rax; a_mov_rr (r, dst); } rt_arg ();
         { int r = rax; a_mov_rr (r, src); } rt_arg ();
         rt_finish (k == "Sequence" ? "cm_seq_copy_to" : "cm_dict_copy_to", 2);
      }
      return;
   }
   CmmClass * cls = class_of_type (type);
   copy_object (dst, src, class_size (cls), tmp);
   set_vptr (dst, cls, tmp);
   copy_fields (dst, src, 0, cls);
}

/* ======================================================================

   Popisy typu cm_Type (cminirt): uvolneni a kopie retezcu, kontejneru a objektu
   s retezci (cm_drop, cm_copy, cm_set, cm_seq_add_t, ...) - data za kodem
   (emit_descs): { kind, size, elem, dtor, nfields, fields }, polozky { offset, typ }

   ====================================================================== */

int AsmModule::desc_new (string key, long kind, long size)
{
   int label = new_label ();
   desc_keys.store (key, label);
   desc_label.add (label);
   desc_kind.add (kind);
   desc_size.add (size);
   desc_elem.add (0);
   desc_dtor.add (0);
   desc_first.add (desc_foff.size ());
   desc_nf.add (0);
   return label;
}

static int desc_index (Sequence <int> & labels, int label)
{
   for (int i = 0; i < labels.size (); i++)
      if (labels.get (i) == label) return i;
   return -1;
}

int AsmModule::desc_str ()
{
   if (desc_keys.contains ("str")) return desc_keys.get ("str");
   return desc_new ("str", 1, 8);   // CM_T_STR
}

int AsmModule::desc_cont (CmmTemplateName * tn)
{
   bool seq = is_seq (tn);
   int elem = desc_targ (tn, seq ? 0 : 1);
   string key = string (seq ? "seq:" : "dict:") + IntToStr (elem);
   if (desc_keys.contains (key)) return desc_keys.get (key);
   int label = desc_new (key, seq ? 2 : 3, seq ? 24 : 40);   // CM_T_SEQ, CM_T_DICT
   desc_elem [desc_label.size () - 1] = elem;
   return label;
}

/* prvek kontejneru (T, V): 0 = bez uvolnovani */
int AsmModule::desc_targ (CmmTemplateName * tn, int inx)
{
   CmmTemplateArg * arg = template_arg (tn, inx);
   if (arg == nullptr || arg->value == nullptr) return 0;
   if (arg_is_string (tn, inx)) return desc_str ();
   if (CmmSimpleDecl * s = arg->value->toSimpleDecl ())
   {
      if (decl_has_pointer (s)) return 0;
      if (CmmTemplateName * inner = cont_of_typespec (s->type_spec)) return desc_cont (inner);
   }
   CmmType * t = targ_type (tn, inx);
   if (t == nullptr || is_pointer_type (t)) return 0;
   return desc_class (class_of_type (t));
}

/* trida s retezci a kontejnery v polozkach (i v bazi, vnorenych objektech) */
int AsmModule::desc_class (CmmClass * cls)
{
   if (cls == nullptr || cls->members == nullptr || is_cpp_class (cls) || is_string_class (cls) ||
       is_container_class (cls) || ! class_needs_copy (cls))
      return 0;
   string key = "obj:" + cls->item_name;
   if (desc_keys.contains (key)) return desc_keys.get (key);
   if (CmmSimpleDecl * uc = user_copy_ctor (cls))
   {
      // vlastni kopirovaci konstruktor: CM_T_UOBJ, elem = T_ctorN (cminirt cm_copy), dtor
      Sequence <CmmSimpleDecl *> ctors;
      constructors (cls, ctors);
      int ci = 0;
      for (int i = 0; i < ctors.size (); i++)
         if (ctors.get (i) == uc) ci = i;
      int ulabel = desc_new (key, 5, class_size (cls));
      int uinx = desc_label.size () - 1;
      desc_elem [uinx] = ctor_label (cls, ci);
      if (has_dtor_function (cls)) desc_dtor [uinx] = dtor_label (cls);
      return ulabel;
   }
   int label = desc_new (key, 4, class_size (cls));   // CM_T_OBJ
   int inx = desc_label.size () - 1;
   if (has_dtor_function (cls)) desc_dtor [inx] = dtor_label (cls);
   // polozky (rekurze muze pridat dalsi popisy - polozky se sbiraji zvlast)
   Sequence <long> offs;
   Sequence <int> labs;
   for (CmmClass * c = cls; c != nullptr; c = base_class (c))
      if (c->members != nullptr)
         for (CmmItem * item = c->members->first; item != nullptr; item = item->next)
            if (CmmSimpleDecl * f = item->toSimpleDecl ())
               if (is_field (f))
               {
                  int d = desc_decl (f);
                  if (d != 0)
                  {
                     offs.add (field_offset (f));
                     labs.add (d);
                     continue;
                  }
                  CmmExpr * lim = nullptr;
                  CmmClass * ec = class_of_array (f->item_type, lim);
                  long long n = 0;
                  int ed = desc_class (ec);
                  if (ed != 0 && lim != nullptr && const_value (lim, n))
                     for (long long i = 0; i < n; i++)
                     {
                        offs.add (field_offset (f) + i * class_size (ec));
                        labs.add (ed);
                     }
               }
   inx = desc_index (desc_label, label);
   desc_first [inx] = desc_foff.size ();
   desc_nf [inx] = offs.size ();
   for (int i = 0; i < offs.size (); i++)
   {
      desc_foff.add (offs.get (i));
      desc_flab.add (labs.get (i));
   }
   return label;
}

/* promenna, parametr, polozka hodnotou: retezec, kontejner, objekt s popisem */
int AsmModule::desc_decl (CmmSimpleDecl * decl)
{
   if (decl == nullptr || is_ref_decl (decl) || decl_has_pointer (decl)) return 0;
   bool ptr;
   if (CmmTemplateName * tn = cont_of_decl (decl, ptr)) return ptr ? 0 : desc_cont (tn);
   if (is_string_type (decl->item_type)) return desc_str ();
   return desc_class (class_of_type (decl->item_type));
}

/* hodnota typu type (objekt, kontejner - typ prvku z vyrazu e) */
int AsmModule::desc_value (CmmType * type, CmmExpr * e)
{
   if (cont_kind (type) != "")
   {
      bool ptr;
      CmmTemplateName * tn = e != nullptr ? cont_of_expr (e, ptr) : nullptr;
      return tn != nullptr ? desc_cont (tn) : 0;
   }
   if (type != nullptr && type->toReferenceDeclarator () != nullptr) return 0;
   return desc_class (class_of_type (type));
}

void AsmModule::desc_arg (int desc)
{
   int r = rax;
   Memory m; m.base = NO_REG; m.label = desc;
   a_lea (r, m);
   rt_arg ();
}

void AsmModule::emit_descs ()
{
   for (int i = 0; i < desc_label.size (); i++)
   {
      int fields = desc_nf [i] > 0 ? new_label () : 0;
      a_data_begin (desc_label [i], false);
      a_data_q (desc_kind [i]);
      a_data_q (desc_size [i]);
      if (desc_elem [i] != 0) a_data_q_label (desc_elem [i]); else a_data_q (0);
      if (desc_dtor [i] != 0) a_data_q_label (desc_dtor [i]); else a_data_q (0);
      a_data_q (desc_nf [i]);
      if (fields != 0) a_data_q_label (fields); else a_data_q (0);
      if (fields != 0)
      {
         a_data_begin (fields, false);
         for (int k = desc_first [i]; k < desc_first [i] + desc_nf [i]; k++)
         {
            a_data_q (desc_foff [k]);
            a_data_q_label (desc_flab [k]);
         }
      }
   }
}

/* hodnota vyrazu je docasna (vysledek volani v miste ret_slots) - presune se */
bool AsmModule::moves_from (CmmExpr * e)
{
   while (e != nullptr && e->kind == subexprExpr) e = e->toSubexprExpr ()->param;
   CmmCallExpr * call = e != nullptr ? e->toCallExpr () : nullptr;
   return call != nullptr && ret_slots.contains (call) && ! aliases_storage (call);
}

/* vysledek volani se presunul (do promenne, prvku, vysledku funkce): bez cm_drop na konci vyrazu */
void AsmModule::unlive_slot (CmmExpr * e)
{
   while (e != nullptr && e->kind == subexprExpr) e = e->toSubexprExpr ()->param;
   CmmCallExpr * call = e != nullptr ? e->toCallExpr () : nullptr;
   if (call == nullptr || ! ret_slots.contains (call)) return;
   long off = ret_slots [call];
   for (int i = cpp_live_off.size () - 1; i >= 0; i--)
      if (cpp_live_off [i] == off && cpp_live_desc [i] != 0)
      {
         // odstranit polozku i (zbytek posunout)
         for (int k = i; k + 1 < cpp_live_off.size (); k++)
         {
            cpp_live_off [k] = cpp_live_off [k + 1];
            cpp_live_cls [k] = cpp_live_cls [k + 1];
            cpp_live_desc [k] = cpp_live_desc [k + 1];
         }
         cpp_live_off.pop ();
         cpp_live_cls.pop ();
         cpp_live_desc.pop ();
         return;
      }
}

/* presun docasne hodnoty: bitova kopie (bez +1 retezcu, bez kopie kontejneru), vptr tridy cile */
void AsmModule::move_value (int dst, int src, CmmType * type, int tmp)
{
   copy_object (dst, src, value_size (type), tmp);
   if (cont_kind (type) == "") set_vptr (dst, class_of_type (type), tmp);
}

/* kontejnery v polozkach objektu (i v bazi a vnorenych objektech): vlastni kopie */
void AsmModule::copy_fields (int dst, int src, long base, CmmClass * cls)
{
   for (CmmClass * c = cls; c != nullptr; c = base_class (c))
      if (c->members != nullptr)
         for (CmmItem * item = c->members->first; item != nullptr; item = item->next)
            if (CmmSimpleDecl * f = item->toSimpleDecl ())
            {
               if (! is_field (f) || is_ref_decl (f)) continue;
               long off = base + field_offset (f);
               string k = cont_kind (f->item_type);
               if (k != "")
                  {
                     { int r = rax; a_mov_rr (r, dst); if (off != 0) a_op_ri (OP_ADD, r, off); } rt_arg ();
                     { int r = rax; a_mov_rr (r, src); if (off != 0) a_op_ri (OP_ADD, r, off); } rt_arg ();
                     rt_finish (k == "Sequence" ? "cm_seq_copy_to" : "cm_dict_copy_to", 2);
                  }
               else if (CmmClass * fc = class_of_type (f->item_type))
                  copy_fields (dst, src, off, fc);
               else if (is_array_type (f->item_type) && needs_rt_copy (f->item_type))
                  fail ("Copy of array of containers is not supported (asm): " + f->item_name);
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
   if (field == nullptr && must) fail ("Unknown field " + get_simple_name (access->field_name));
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
   else a_lea (r, loc.mem);
}

bool AsmModule::object_needs (CmmType * type, bool ctor)
{
   CmmExpr * lim = nullptr;
   CmmClass * cls = class_of_type (type);
   if (cls == nullptr) cls = class_of_array (type, lim);
   if (cls == nullptr) return false;
   return ctor ? needs_ctor (cls) : needs_dtor (cls);
}

void AsmModule::emit_dtors (size_t mark)
{
   for (size_t i = dtor_vars.size (); i > mark; i--)
      if (dtor_vars [i - 1].str)
      {
         // vlastni lokalni retezec: -1 reference
         Memory m = dtor_vars [i - 1].loc.mem;
         m.size = 8;
         a_load (rdi, m);
         rt_call0 ("cm_release");
      }
      else if (dtor_vars [i - 1].desc != 0)
      {
         // kontejner (lokalni, parametr hodnotou): data a prvky - cm_drop
         { int r = rax; lea_loc (r, dtor_vars [i - 1].loc); } rt_arg ();
         desc_arg (dtor_vars [i - 1].desc);
         rt_finish ("cm_drop", 2);
      }
      else
         destruct_object (dtor_vars [i - 1].loc, dtor_vars [i - 1].type);
}

/* ======================================================================

   Retezce s pocitanim referenci (cminirt): prikaz s docasnymi retezci ma znacku
   zasobniku (cm_tmp_mark pred nim, cm_tmp_end za nim - znacka na strojovem
   zasobniku), ulozeni retezce zvysi pocet (store, cm_store), vlastni lokalni
   retezec se uvolni na konci bloku (emit_dtors), return retezce: +1, konec prikazu,
   destruktory, cm_tmp_own (zasobnik volajiciho); parametry jsou vypujcene

   ====================================================================== */

bool AsmModule::owned_string (CmmExpr * e)
{
   while (e != nullptr && e->kind == subexprExpr) e = e->toSubexprExpr ()->param;
   if (e == nullptr || e->kind != simpleName) return false;
   CmmSimpleDecl * d = convSimpleDecl (e->item_decl);
   return d != nullptr && owned_strings.contains (d);
}

void AsmModule::rt_call0 (string name)
{
   CallTarget target;
   target.kind = CALL_EXTERN;
   target.name = name;
   call_aligned (target);
}

/* cm_retain bez volani (registry zustanou): r != NULL, hlavicka [r - 8] = magic,
   refs [r - 4] > 0 => refs + 1 (pomocny registr ulozen na zasobniku) */
void AsmModule::str_retain_inline (int r)
{
   int skip = new_label ();
   int done = new_label ();
   int tmp = r == r11 ? r10 : r11;
   a_test_rr (r, r);
   a_jcc (C_E, skip);
   a_push (tmp); depth ++;
   Memory mg = mem_reg (r); mg.offset = -8; mg.size = 4; mg.sign = false;
   a_load (tmp, mg);
   a_op_ri (OP_CMP, tmp, 0x52545343LL);   // CM_STR_MAGIC
   a_jcc (C_NE, done);
   Memory mr = mem_reg (r); mr.offset = -4; mr.size = 4; mr.sign = true;
   a_load (tmp, mr);
   a_op_ri (OP_CMP, tmp, 0);
   a_jcc (C_LE, done);
   a_op_mi (OP_ADD, mr, 1);
   a_bind (done);
   a_pop (tmp); depth --;
   a_bind (skip);
}

void AsmModule::str_mark_begin ()
{
   rt_call0 ("cm_tmp_mark");
   a_push (rax); depth ++;
}

void AsmModule::str_mark_end (bool keep_rax)
{
   a_pop (rdi); depth --;
   if (keep_rax) { a_push (rax); depth ++; }
   rt_call0 ("cm_tmp_end");
   if (keep_rax) { a_pop (rax); depth --; }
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
      method_labels [decl] = named_label (cls->item_name + "_" + decl->item_name, true);
   return method_labels [decl];
}

int AsmModule::ctor_label (CmmClass * cls, int inx)
{
   int cnt = ctor_count.get (cls);
   while (cnt <= inx)
   {
      ctor_labels.store (cls->item_name + "#" + IntToStr (cnt), named_label (cls->item_name + "_ctor" + IntToStr (cnt), true));
      cnt ++;
   }
   ctor_count.store (cls, cnt);
   return ctor_labels.get (cls->item_name + "#" + IntToStr (inx));
}

int AsmModule::dtor_label (CmmClass * cls)
{
   if (! dtor_labels.contains (cls))
      dtor_labels [cls] = named_label (cls->item_name + "_dtor", true);
   return dtor_labels [cls];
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
      static_field_labels [field] = named_label ((cls != nullptr ? cls->item_name + "_" : string ("")) + field->item_name, false);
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
   CmmClass * cls = class_of_type (type);
   if (cls != nullptr && aggregate_init (type, args.size ()))
   {
      // trida bez konstruktoru s argumenty: implicitni konstruktor (vptr, polozky), pak polozky v poradi
      Sequence <CmmExpr *> none;
      construct_object (loc, type, none);
      init_local (loc.mem, type, aggregate_list (args));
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

/* staticky lokalni objekt: konstrukce pri prvnim pruchodu, destruktor na konci main */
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
   ObjLoc loc;
   loc.mem = var_mem (v);
   Sequence <CmmExpr *> args;
   for (int i = 0; i < decl->construction_list.size (); i++)
      args.add (decl->construction_list.get (i));
   construct_object (loc, decl->item_type, args);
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
   if (ref || want_addr) { gen_addr (param, t, avail); return; }
   gen (param, t, avail);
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
      // new T [n]: vynulovana pamet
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
   if ((cls != nullptr && needs_ctor (cls)) || (cls == nullptr && args.size () == 1))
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
   frame_size = frame_of (defn, defn->body, ! st, params);
   cur_result = result_type (decl);
   cur_ref = returns_ref (decl);
   int l = method_label (cls, decl);
   func_local = ! defn->method_implementation;   // telo ve tride - v kazdem souboru (T::f - globalni)
   func_prologue (l, label_text [l]);
   store_params (params, ! st);
   ret_label = new_label ();
   code_stat (defn->body);
   emit_dtors (0);    // parametry hodnotou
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
   frame_size = frame_of (pdecl, defn != nullptr ? defn->body : nullptr, true, params);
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
               copy_value (rbx, r12, field->item_type, rax, 0);
            }
            else if (object_needs (field->item_type, true))
               construct_object (loc, field->item_type, args);
            else if (args.size () > 0 || simple_init (field) != nullptr)
            {
               CmmExpr * e = args.size () > 0 ? args.get (0) : simple_init (field);
               if (is_aggregate (field->item_type)) fail ("Unsupported field initialization: " + field->item_name);
               count_expr (e);
               if (is_string_type (field->item_type)) str_value (e, rax, ALL_REGS);
               else
               {
                  gen (e, rax, ALL_REGS);
                  convert (rax, e->item_type, field->item_type);
               }
               load_this (rcx);
               Memory m = mem_reg (rcx); m.offset = loc.off;
               store (m, rax, field->item_type);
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
   frame_size = frame_of (nullptr, defn != nullptr ? defn->body : nullptr, true, params);
   cur_result = nullptr;
   cur_ref = false;
   int l = dtor_label (cls);
   func_local = defn == nullptr || ! defn->method_implementation;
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
      int fd = desc_decl (field);
      bool fptr;
      if (fd != 0 && is_string_type (field->item_type) && cont_of_decl (field, fptr) == nullptr)
      {
         // retezec v polozce: -1
         load_this (rax);
         Memory m = mem_reg (rax); m.offset = field_offset (field); m.size = 8;
         a_load (rdi, m);
         rt_call0 ("cm_release");
      }
      else if (fd != 0 && cont_of_decl (field, fptr) != nullptr)
      {
         // kontejner v polozce: data a prvky
         { int r = rax; load_this (r); if (field_offset (field) != 0) a_op_ri (OP_ADD, r, field_offset (field)); } rt_arg ();
         desc_arg (fd);
         rt_finish ("cm_drop", 2);
      }
      else if (object_needs (field->item_type, false))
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
   // rozlozeni objektu zna jen prvni bazi (cmm-classes.cc base_class, c_class_layout):
   // dalsi baze jen prazdna (bez polozek a virtualnich metod), jinak chyba (ne spatny kod)
   if (cls->base_list != nullptr && cls->base_list->first != nullptr)
      for (CmmBaseItem * b = cls->base_list->first->next; b != nullptr; b = b->next)
         if (b->from_cls != nullptr && ! empty_class (complete_class (convClass (b->from_cls->item_decl))))
            fail ("Multiple inheritance is not supported (asm): " + cls->item_name);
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
   if (cpp_base_class_common (cls) != nullptr)
      cpp_derived_thunks (cls);   // D1, D0 pro vtable (instr-asm-cpp.inc)
}

/* ======================================================================

   Globalni promenne

   ====================================================================== */

void AsmModule::global_variable (CmmSimpleDecl * decl, bool local_static)
{
   AsmVar * v = new AsmVar;
   v->global = true;
   v->is_array = is_array_type (decl->item_type);
   v->label = new_label ();
   a_symbol (v->label, local_static ? "S_" + decl->item_name + "_" + IntToStr (v->label) : decl->item_name, false);
   decl->addr = v;
   data_vars.add (decl);
   data_static.add (local_static);
}

void AsmModule::global_init (CmmExpr * e, long size, CmmType * type)
{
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
   if (e->kind == simpleName)
   {
      string name = get_simple_name (e);
      if (is_defined_function (name)) { a_data_q_label (func_label (name)); return; }
      if (CmmSimpleDecl * f = convSimpleDecl (e->item_decl))
         if (f->is_function) { a_data_q_extern (name); return; }   // funkce z knihovny (puts)
      if (AsmVar * var = var_of (e->item_decl))
         if (var->global && var->is_array) { a_data_q_label (var->label); return; }
   }
   fail ("Global initializer must be constant");
}

/* data globalni promenne podle typu a inicializace (i vnorene - pole struktur
   { { A, "a" }, { B, "b" } }); vypise nejvyse size bajtu, vraci pocet vypsanych */
long AsmModule::global_data (CmmType * type, CmmInitItem * init, long size)
{
   long used = 0;
   if (CmmInitList * list = init->toInitList ())
   {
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
         CmmInitItem * it = list->first;
         if (cls->members != nullptr)
            for (CmmItem * item = cls->members->first; item != nullptr && it != nullptr; item = item->next)
               if (CmmSimpleDecl * f = item->toSimpleDecl ())
                  if (is_field (f))
                  {
                     long off = field_offset (f);
                     if (off > used) { a_data_zero (off - used); used = off; }
                     long fs = decl_size (f);
                     used += global_data (f->item_type, it, fs);
                     it = it->next;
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
         }
         else if (d->method_implementation || member_class (d) != nullptr)
         {
            // int T::count = 0;
            CmmSimpleDecl * m = member_decl (member_class (d), d->item_name);
            if (m != nullptr) static_field_defined.store (m, true);
            if (m != nullptr && simple_init (d) != nullptr) static_field_inits [m] = simple_init (d);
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
         if (cls->template_decl == nullptr && cls->members != nullptr &&
             ! is_string_class (cls) && ! is_container_class (cls))
            all_classes.add (cls);
      }
   }
}

void AsmModule::code_program (CmmItemSect * decl_list)
{
   cpp_collect_common (decl_list);   // tridy C++ z extern "C++" (cpp-common.cc)
   Sequence <CmmSimpleDecl *> funcs;
   Sequence <CmmSimpleDecl *> vars;
   collect (decl_list, funcs, vars);

   for (int i = 0; i < funcs.size (); i++)
   {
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
      bool list_init = d->init != nullptr && d->init->value != nullptr && d->init->value->toInitList () != nullptr;
      if (! is_ref_decl (d) && ! list_init &&
          (object_needs (d->item_type, true) || object_needs (d->item_type, false) ||
           aggregate_init (d->item_type, d->construction_list.size ())))   // T g (a, b) - polozky na zacatku main
         global_objects.add (d);
   }

   // extern bool x; (hlavicka) a definice bool x = ...; ve stejnem souboru - jedna
   // promenna (extern deklarace dostane adresu definice, neni externi symbol)
   for (int i = 0; i < extern_decls.size (); i++)
   {
      CmmSimpleDecl * e = extern_decls.get (i);
      if (global_defs.contains (e->item_name) && e->addr == nullptr)
         e->addr = global_defs [e->item_name]->addr;
   }

   for (size_t i = 0; i < all_classes.size (); i++)
      code_class (all_classes [i]);

   for (int i = 0; i < funcs.size (); i++)
      code_function (funcs.get (i));

   for (int i = 0; i < pending_fini.size (); i++)
   {
      Sequence <DtorVar> objects;
      for (long j = i > 0 ? pending_fini_end [i - 1] : 0; j < pending_fini_end [i]; j++)
         objects.add (pending_objects [j]);
      code_fini (pending_fini [i], label_text [pending_fini [i]], objects);
   }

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
      a_func_begin (pure_label, label_text [pure_label]);
      a_op_ri (OP_SUB, rsp, 8);
      a_call_extern ("abort");
   }

   /* data globalnich promennych (po kodu - staticke lokalni promenne) */
   for (int i = 0; i < data_vars.size (); i++)
   {
      CmmSimpleDecl * decl = data_vars.get (i);
      AsmVar * v = var_of (decl);
      long size = decl_size (decl);
      // static a const (C++: vnitrni vazba - const string x = ... v hlavicce) - jen v souboru;
      // const s predchozi deklaraci extern (asm/reg.h: extern const char RegTable [] ...) - vnejsi vazba
      CmmSimpleDecl * dv = data_vars.get (i);
      bool internal = is_static_decl (dv) || (dv->type_spec != nullptr && is_const_spec (dv->type_spec));
      if (internal && ! is_static_decl (dv))
         for (int k = 0; k < extern_decls.size (); k++)
            if (extern_decls.get (k)->item_name == dv->item_name) internal = false;
      a_data_begin (v->label, ! data_static.get (i) && ! internal);
      CmmInitItem * init = decl->init != nullptr ? decl->init->value : nullptr;
      long used = 0;
      if (init != nullptr && init->toInitSimple () != nullptr && is_value_type (decl->item_type) &&
          ! is_string_type (decl->item_type) && cont_kind (decl->item_type) == "" &&
          ! (class_of_type (decl->item_type) != nullptr && is_cpp_class (class_of_type (decl->item_type))))
         fail ("Global object initialization is not supported (asm): " + decl->item_name);   // comp.cc global_object_init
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

   emit_descs ();   // popisy typu cm_Type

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
      long size = (decl_size (field) + 7) / 8 * 8;
      a_data_begin (static_field_labels [field], defined);
      CmmExpr * init = static_field_inits.contains (field) ? static_field_inits [field] : in_class;
      if (init != nullptr && ! is_aggregate (field->item_type))
      {
         global_init (init, 8, field->item_type);
         size -= 8;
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
}

/* ---------------------------------------------------------------------- */

#include "instr-asm-cpp.inc"   // tridy C++ (Qt): vykonani planu z cpp-common.cc

CLOSE_NAMESPACE

// kate: indent-width 1; show-tabs true; replace-tabs true; remove-trailing-spaces all
