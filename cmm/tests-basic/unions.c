/* unions.c - a union in every generator: all members at one place, the size of the largest
   one, a value in braces for the first member (also inside a structure and an array, and an
   address), a copy of the whole union. The LLVM back end laid a union out as a structure
   until 2026-12-26. */
#include <stdio.h>

union Num { int i; unsigned char b [8]; double d; };
union Small { char c; short s; };
union Text { const char * s; long n; };
struct Rec { int kind; union Num num; char tail; };
struct Buf { char b [4]; int n; };

union Num one = { 0x01020304 };
union Text word = { "word" };
struct Rec rec = { 7, { 65 }, 'z' };
struct Buf buf = { "abc", 3 };   /* an array as the first member of a global structure */
union Small pair [3] = { { 'a' }, { 'b' } };
static const union { unsigned char c [8]; double d; } big = { { 0, 0, 0, 0, 0, 0, 0xf0, 0x7f } };

int low (union Num n) { return n.b [0]; }

int main ()
{
   printf ("%d %d %d\n", (int) sizeof (union Num), (int) sizeof (union Small), (int) sizeof (struct Rec));
   printf ("%d %d %d %d\n", one.b [0], one.b [1], one.b [3], low (one));
   printf ("%s %d\n", word.s, word.n != 0);
   printf ("%d %c %c %d %c %c %d\n", rec.kind, rec.num.b [0], rec.tail, rec.num.b [1], pair [0].c, pair [1].c, pair [2].s);
   printf ("%d %c %d\n", big.d > 1e300, buf.b [1], buf.n);
   union Num x;
   x.d = 1.0;
   union Num y = x;
   y.b [7] = 0x40;   /* the top byte of the double */
   union Num * p = & y;
   printf ("%d %d %d %d\n", (int) x.d, (int) y.d, x.b [7], (int) (p->d * 10));
   struct Rec r = rec;
   r.num.i = 66;
   printf ("%c %c %c\n", r.num.b [0], rec.num.b [0], r.tail);
   return 0;
}
