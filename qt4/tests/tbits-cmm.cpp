// compiled by cmm: methods of the class of tbits.h (bit fields read, written, changed)
#include "tbits.h"
B1::B1 () : tag (1), a (5), b (0), c (-3), d (true), e (M2), f (300), g (1), h (0x7fffffff), i (0), tail (77) { }
int B1::sum () const { return a + b * 10 + c * 100 + (d ? 1000 : 0) + e * 10000 + f + g + (int) (h & 0xff) + i; }
void B1::set (int x) { a = x; b = x + 1; c = - x; d = x > 2; e = (Mode) (x & 3); f = x * 100; g = x & 1; h = x; i = 1; }
void B1::bump () { a ++; -- c; b += 3; f |= 1; h ++; ++ h; e = M1; if (d) d = false; }
int get (B1 * p) { return p->a + p->c + p->f + p->i; }
void put (B1 & r, int v) { r.c = v; r.b = r.a; r.i = v & 1; }
