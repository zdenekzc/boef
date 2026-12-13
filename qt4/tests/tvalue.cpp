// objects passed and returned by value (ABI: registers by eightbytes, memory over 16 bytes):
// the methods (tvalue-cmm.cpp) and a caller (tvalue-call.cpp) are compiled by cmm and by g++
// in both combinations, the program by g++ (test-cmm.sh)
#include "tvalue.h"
#include <stdio.h>
int call (const V1 & v);
int main ()
{
    V1 v; v.base = 100;
    S8 s = { 6, 8 }; S16 r = { 1, 2, 11, 22 }; D16 p = { 1.5, 2.5 }; S32 q = { 1, 2, 3, 4 };
    printf ("area %d width %d len %.2f sum %.2f\n", v.area (s), v.width (r, 3), v.len (p, 0.5), v.sum (q, 2));
    S8 h = v.half (s); S16 g = v.grow (r, 2); D16 d = v.scale (p, 2.0); S32 n = v.neg (q);
    printf ("half %d %d grow %d %d %d %d scale %.2f %.2f neg %.1f %.1f %.1f %.1f\n", h.w, h.h, g.x1, g.y1, g.x2, g.y2, d.x, d.y, n.a, n.b, n.c, n.d);
    printf ("mixed %d call %d\n", v.mixed (1, r, s, p, q, 2), call (v));
    return 0;
}
