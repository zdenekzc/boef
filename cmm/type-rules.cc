/* type-rules.cc - pravidla typu vyrazu na jednom miste (type-rules.h, popis cmm/cmm.cdl) */

#include "type-rules.h"
#include "cmm-classes.h"   // strip_type, c_type_size, is_real_type

#include <cstdlib>   // strtoull

OPEN_NAMESPACE

/* ---- jmena a sirky typu, povyseni, spolecny typ ---- */

/* celociselny typ (ne ukazatel, ne double): sirka v bitech a bez znamenka */
bool int_type_info (CmmType * type, int & bits, bool & uns)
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

/* int, unsigned, long, unsigned long - sdileny uzel typu */
CmmSimpleType * int_type (bool uns, bool lng)
{
   static CmmSimpleType * types [4] = { nullptr, nullptr, nullptr, nullptr };
   int inx = (uns ? 1 : 0) + (lng ? 2 : 0);
   if (types [inx] == nullptr)
   {
      CmmSimpleType * t = new CmmSimpleType;
      t->kind = simpleType;
      t->a_int = ! lng;
      t->a_long = lng;
      t->a_unsigned = uns;
      types [inx] = t;
   }
   return types [inx];
}

/* povyseni: char, short, bool, vycet => int; int, long beze zmeny (nullptr - neni cele cislo) */
CmmType * promoted_int (CmmType * type)
{
   int bits = 0;
   bool uns = false;
   if (! int_type_info (type, bits, uns)) return nullptr;
   if (bits < 32) return int_type (false, false);
   return int_type (uns, bits >= 64);
}

/* spolecny typ dvou celociselnych operandu (vetsi sirka; pri stejne sirce unsigned,
   je-li jeden z nich unsigned; long pojme kazdy unsigned int) */
CmmType * common_int (CmmType * a, CmmType * b)
{
   int sa = 0, sb = 0;
   bool ua = false, ub = false;
   if (! int_type_info (a, sa, ua) || ! int_type_info (b, sb, ub)) return nullptr;
   if (sa < 32) { sa = 32; ua = false; }
   if (sb < 32) { sb = 32; ub = false; }
   if (sa == sb) return int_type (ua || ub, sa >= 64);
   return sa > sb ? int_type (ua, sa >= 64) : int_type (ub, sb >= 64);
}

/* typ celociselneho literalu jako v C: pripona u / l, jinak podle hodnoty (desitkovy
   int, long; sestnactkovy a osmickovy i unsigned) - parser dava vsem typ int */
CmmType * int_literal_type (string text)
{
   bool u = false, l = false;
   while (text.length () > 0)
   {
      char c = text [text.length () - 1];
      if (c == 'u' || c == 'U') u = true;
      else if (c == 'l' || c == 'L') l = true;
      else break;
      text = text.substr (0, text.length () - 1);
   }
   bool dec = ! (text.length () > 1 && text [0] == '0');   // 0x.., 0..
   unsigned long long v = strtoull (text.c_str (), nullptr, 0);
   if (! l && v <= 0x7FFFFFFFULL && ! u) return int_type (false, false);   // int
   if (! l && v <= 0xFFFFFFFFULL && (u || ! dec)) return int_type (true, false);   // unsigned
   if (v <= 0x7FFFFFFFFFFFFFFFULL && ! u) return int_type (false, true);   // long
   return int_type (true, true);   // unsigned long
}

/* typ celociselne binarni operace: posun - povyseny levy operand, jinak spolecny typ
   (1ULL << n je unsigned long, u + 1 unsigned) */
CmmType * binary_int_type (CmmKind kind, CmmType * left, CmmType * right)
{
   bool shift = kind == shlExpr || kind == shrExpr || kind == shlAssignExpr || kind == shrAssignExpr;
   return shift ? promoted_int (left) : common_int (left, right);
}

/* -x, ~x, +x: povyseny typ operandu (~0u je unsigned, -c je int) */
CmmType * unary_int_type (CmmType * operand)
{
   return promoted_int (operand);
}

/* + - * / s realnym operandem: realny typ, double ma prednost pred float
   ((double) i / 4 - parser neznal typ pretypovani) */
CmmType * binary_real_type (CmmType * left, CmmType * right)
{
   if (! is_real_type (left) && ! is_real_type (right)) return nullptr;
   if (is_real_type (left) && ! is_float_type (left)) return left;
   if (is_real_type (right)) return right;
   return left;
}

/* ---- vypocet celociselnych operaci ---- */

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

/* celociselna operace jako v C (konstanty v prvni fazi i interpret basic): operandy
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

CLOSE_NAMESPACE
