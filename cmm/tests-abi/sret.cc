// a result object (a class with a destructor) between cmm and g++: f (), the method T::get (),
// 8 arguments, a function of cmm called by g++ (ARM64: its address in x8, AAPCS64)
#include <stdio.h>
#include "sret.h"
S cmm_make (long x, long y, long z, long w, long v, long u, long t) { S s; s.a = x + y; s.b = z + w + v; s.c = u * 10 + t; return s; }
S cmm_make10 (long p1, long p2, long p3, long p4, long p5, long p6, long p7, long p8, long p9, long p10) { S s; s.a = p1 + p10; s.b = p2 * p9; s.c = p3 + p4 + p5 + p6 + p7 + p8; return s; }
D::D () { a = 1; i = 2; d = 3; }
S D::get2 (long k) { S s; s.a = a + d; s.b = k; s.c = i; return s; }
I * make_d () { return new D; }
int main ()
{
   S s = make (6, 7);
   S r = make8 (1, 2, 3, 4, 5, 6, 7, 8);
   T t; t.base = 100;
   S q = t.get (5);
   printf ("%ld %ld %ld | %ld %ld %ld | %ld %ld %ld | %ld\n", s.a, s.b, s.c, r.a, r.b, r.c, q.a, q.b, q.c, total ());
   S m = make10 (1, 2, 3, 4, 5, 6, 7, 8, 9, 10);
   printf ("%ld %ld %ld | %ld\n", m.a, m.b, m.c, total10 ());
   I * p = make_d ();
   S g = p->get2 (7);
   printf ("%ld %ld %ld | %ld\n", g.a, g.b, g.c, call_get2 (p, 5));
   return 0;
}
