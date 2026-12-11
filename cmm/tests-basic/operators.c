/* operators.c - operatory a pretizeni (docs/language-limits.md, 2026-12-04): slozena
   prirazeni &= |= ^= <<= >>= tridy C--, adresa pretizene funkce podle ciloveho typu
   (promenna, prirazeni, argument).  Platne C++ - vzor g++ primo z tohoto souboru. */

#include <stdio.h>

class Bits
{
   public:
      int v;
      Bits (int a) : v (a) { }
      Bits & operator&= (int m) { v = v & m; return *this; }
      Bits & operator|= (int m) { v = v | m; return *this; }
      Bits & operator^= (int m) { v = v ^ m; return *this; }
      Bits & operator<<= (int n) { v = v << n; return *this; }
      Bits & operator>>= (int n) { v = v >> n; return *this; }
};

int twice (int x) { return 2 * x; }
double twice (double x) { return 2.5 * x; }

int apply (int (* f) (int), int x) { return f (x); }

int main ()
{
   Bits b (12);
   b &= 10;
   printf ("and %d\n", b.v);
   b |= 5;
   printf ("or %d\n", b.v);
   b ^= 3;
   printf ("xor %d\n", b.v);
   b <<= 2;
   printf ("shl %d\n", b.v);
   b >>= 3;
   printf ("shr %d\n", b.v);

   int (* fi) (int) = twice;
   double (* fd) (double) = & twice;
   printf ("ptr %d %g\n", fi (3), fd (2.0));
   fi = & twice;
   printf ("assign %d\n", fi (4));
   printf ("arg %d\n", apply (twice, 5));
   return 0;
}
