/* calls.c - volani: hodnoty drzene pres volani (rbx, r12 .. r15 / push),
   vnorena volani v argumentech, 6 parametru, rekurze, hluboke vyrazy */
#include <stdio.h>

int sq (int x) { return x * x; }
int add6 (int a, int b, int c, int d, int e, int f) { return a + 2 * b + 3 * c + 4 * d + 5 * e + 6 * f; }
int fib (int n) { return n < 2 ? n : fib (n - 1) + fib (n - 2); }
int fact (int n) { if (n <= 1) return 1; return n * fact (n - 1); }
int gcd (int a, int b) { while (b != 0) { int t = a % b; a = b; b = t; } return a; }
int ack (int m, int n)
{
   if (m == 0) return n + 1;
   if (n == 0) return ack (m - 1, 1);
   return ack (m - 1, ack (m, n - 1));
}

int main ()
{
   int a = 3, b = 4;
   printf ("held %d\n", a * 10 + sq (b) + sq (a) * sq (b) - a);
   printf ("nested %d\n", sq (sq (a) + sq (b)));
   printf ("six %d %d\n", add6 (1, 2, 3, 4, 5, 6), add6 (sq (1), sq (2), sq (3), sq (4), sq (5), sq (6)));
   printf ("fib %d %d fact %d gcd %d ack %d\n", fib (15), fib (20), fact (10), gcd (1071, 462), ack (2, 3));
   int x1 = 1, x2 = 2, x3 = 3, x4 = 4, x5 = 5, x6 = 6, x7 = 7, x8 = 8;
   int deep = ((x1 + x2) * (x3 + x4) + (x5 + x6) * (x7 + x8)) * (((x1 - x2) * (x3 - x4) - (x5 - x6) * (x7 - x8)) + 
              ((x1 * x2 + x3 * x4) * (x5 * x6 + x7 * x8) - ((x1 + x3) * (x5 + x7) + (x2 + x4) * (x6 + x8))));
   printf ("deep %d\n", deep);
   int mix = (sq (x1) + sq (x2)) * (sq (x3) + sq (x4)) + (fib (x5) + fib (x6)) * (fact (x3) - fact (x2)) / (x2 + sq (x1));
   printf ("mix %d\n", mix);
   int dv = (fib (12) * 7 + 3) / (sq (2) + 1) % (fib (6) + 1) + (100 << sq (1)) / (fact (3) >> 1);
   printf ("div %d\n", dv);
   return 0;
}
