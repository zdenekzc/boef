// printf-real.cc - numbers in floating point after ... of a function of a header of glibc (xmm registers)
#include <stdio.h>
struct W { int n; double d; };
void more ();
int main ()
{
   double q = 2.5;
   printf ("%g %g\n", q, 1.5);
   W w; w.d = 3.5; w.n = 2;
   printf ("%d %g\n", w.n, w.d);
   W * p = &w;
   printf ("%d %g\n", p->n, p->d);
   double r = p->d;
   printf ("%g\n", r);
   more ();
   return 0;
}
void more ()
{
   float f = 1.25f; int i = 3; long l = 4;
   printf ("%g %d %g %ld %g %g %g %g %g %g %g %g\n", f, i, f * 2, l, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0);
}
