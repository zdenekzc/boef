/* bitfield.c - bit fields of a class of the source (docs/options-and-classes-plan.md B2): kept
   as bits, in the layout of g++ - the unit they share, a member in the rest of the unit, the
   value of an assignment, signed fields, bool and enum, static data, a constructor, a base
   with a bit field at its end and a member of the derived class behind it. The output of g++. */
#include <stdio.h>
struct F { unsigned a : 3; unsigned b : 5; int s : 4; char c; };
struct G
{
   unsigned long big : 40;
   unsigned flag : 1;
   bool on : 1;
   int n;
   G () : big (5), flag (1), on (true), n (7) { }
   G (int x) : big (x), flag (x), on (x > 2), n (x) { }
};
enum Color { red, green, blue };
struct H { Color c : 2; unsigned k : 30; short t : 9; };
struct Base { long x; unsigned a : 3; ~Base () { } };
struct Derived : Base { char c; };
F global = { 5, 17, -2, 'g' };
F table [2] = { { 1, 2, 3, 'a' }, { 7, 31, -8, 'b' } };
int sum (F f) { return f.a + f.b + f.s; }
void copy_base (Base & to, Base & from) { to = from; }
int main ()
{
   F f;
   f.a = 9; f.b = 33; f.s = -3; f.c = 'x';
   f.a += 2; f.s --; f.b <<= 1; ++ f.b;
   printf ("%d %u %u %d %c\n", (int) sizeof (F), f.a, f.b, f.s, f.c);
   F g = f;
   g.a = f.a + 4;
   f.b = g.b = 21;
   printf ("%u %u %u %u %d\n", f.a, g.a, f.b, g.b, sum (g));
   F l = { 3, 30, 7, 'l' };
   printf ("%u %u %d %c %u %u %d %c\n", l.a, l.b, l.s, l.c, global.a, global.b, global.s, global.c);
   printf ("%u %u %d %c %u %u %d %c\n", table [0].a, table [0].b, table [0].s, table [0].c, table [1].a, table [1].b, table [1].s, table [1].c);
   G d;
   G e (3);
   e.big += 0xFFFFFFFFFFUL;
   d.flag ++;
   F * p = & f;
   p->a = 6; p->s = p->a; p->a ^= 3;
   printf ("%d %lu %u %d %d %lu %u %d %d %u %d\n", (int) sizeof (G), (unsigned long) d.big, d.flag, (int) d.on, d.n, (unsigned long) e.big, e.flag, (int) e.on, e.n, p->a, p->s);
   H h;
   h.c = blue; h.k = 0x7FFFFFFF; h.t = 300;
   h.t -= 600;
   printf ("%d %d %u %d %d\n", (int) sizeof (H), (int) h.c, h.k, h.t, h.c == blue ? 1 : 0);
   Derived x, y;
   x.x = 1; x.a = 5; x.c = 'p';
   y.x = 2; y.a = 2; y.c = 'q';
   copy_base (x, y);
   // (not sizeof (Derived): 16 with the layout of the ABI, 24 in the structure types of LLVM)
   printf ("%d %ld %u %c\n", (int) sizeof (Base), x.x, x.a, x.c);
   int i = f.a > 3 ? f.a : f.b;
   unsigned u = (f.a = 15) + 1;
   printf ("%d %u\n", i, u);
   return 0;
}
