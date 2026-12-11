/* instr-asm-impl.h - helpers shared by instr-asm.cc, instr-asm-data.cc, instr-asm-stat.cc
   and instr-asm-class.cc (included inside the namespace; docs/refactoring.md R7) */

#ifndef INSTR_ASM_IMPL_H
#define INSTR_ASM_IMPL_H

static inline int max (int a, int b) { return a>b ? a : b; }

typedef CmmBasic_kind CmmKind;

static const int CALLER = (1 << rax) | (1 << rcx) | (1 << rdx) | (1 << rsi) | (1 << rdi) |
                          (1 << r8) | (1 << r9) | (1 << r10) | (1 << r11);
static const int CALLEE = (1 << rbx) | (1 << r12) | (1 << r13) | (1 << r14) | (1 << r15);
static const int ALL_REGS = CALLER | CALLEE;

static const int ORDER [] = { rax, rcx, rdx, rsi, rdi, r8, r9, r10, r11, rbx, r12, r13, r14, r15 };
static const int PARAM_REGS [] = { rdi, rsi, rdx, rcx, r8, r9 };

static inline int bit (int r) { return 1 << r; }

static inline int pick (int avail, int prefer = -1)
{
   if (prefer >= 0 && (avail & bit (prefer)) != 0) return prefer;
   for (int i = 0; i < 14; i++)
      if ((avail & bit (ORDER [i])) != 0)
         return ORDER [i];
   return -1;
}

static inline int max2 (int a, int b) { return a > b ? a : b; }
static inline int max3 (int a, int b, int c) { return max2 (a, max2 (b, c)); }
static inline int ershov (int a, int b) { return a == b ? a + 1 : max2 (a, b); }

static inline Memory mem_reg (int base, int size = 8)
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
   long disp;        // posun uvnitr promenne (prvek pole - elem_init)
   AsmVar () : global (false), label (0), offset (0), is_ref (false), is_array (false), disp (0) { }
};

static inline AsmVar * var_of (CmmDecl * decl)
{
   CmmSimpleDecl * simple = decl == nullptr ? nullptr : decl->toSimpleDecl ();
   if (simple == nullptr) return nullptr;
   return (AsmVar *) simple->addr;
}

static inline bool is_unsigned_char (CmmType * type)
{
   CmmSimpleType * st = simple_type (type);
   return st != nullptr && st->a_char && st->a_unsigned;
}

/* double => 64bitovy obraz (float: zaokrouhleny na presnost float) */
static inline long long double_bits (double v, bool single = false)
{
   if (single) v = (float) v;
   long long result;
   memcpy (&result, &v, 8);
   return result;
}

/* T & f (): vysledek je adresa - typ vysledku ukazatel na T (registr, ne objekt
   ani xmm0); volajici hodnotu nacte (gen, callExpr), return vraci adresu (cur_ref) */
static inline CmmType * ref_result_ptr (CmmType * t)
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
static inline CmmType * result_type (CmmSimpleDecl * d)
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
static inline bool is_inline_decl (CmmSimpleDecl * decl)
{
   if (decl->type_spec != nullptr)
      if (CmmDeclSpec * d = decl->type_spec->toDeclSpec ())
         return d->a_inline;
   return false;
}

/* text retezcoveho literalu vcetne pokracovani "ab" "cd" */
static inline string string_text (CmmStringValue * sv)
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


/* conditions (moved from instr-asm.cc) */
static inline bool is_unsigned_int (CmmType * type)
{
   CmmSimpleType * st = simple_type (type);
   return st != nullptr && st->a_unsigned && ! st->a_char && ! st->a_short;
}

static inline bool is_compare (CmmKind k)
{
   return k == ltExpr || k == leExpr || k == gtExpr || k == geExpr || k == eqExpr || k == neExpr;
}

static inline AsmCond cond_of (CmmKind k)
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

static inline AsmCond negate_cond (AsmCond c)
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
static inline AsmCond unsigned_cond (AsmCond c)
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

static inline bool unsigned_operands (CmmExpr * left, CmmExpr * right)
{
   return is_unsigned_int (left->item_type) || (right != nullptr && is_unsigned_int (right->item_type));
}

#endif
