#include "tvalue.h"
int call (const V1 & v)
{
    S8 s; s.w = 6; s.h = 8;
    S16 r; r.x1 = 1; r.y1 = 2; r.x2 = 11; r.y2 = 22;
    D16 p; p.x = 1.5; p.y = 2.5;
    S32 q; q.a = 1; q.b = 2; q.c = 3; q.d = 4;
    S8 h = v.half (s);
    S16 g = v.grow (r, 2);
    D16 d = v.scale (p, 2.0);
    S32 n = v.neg (q);
    return v.area (s) + v.width (r, 3) + (int) v.len (p, 0.5) + (int) v.sum (q, 2) + h.w + h.h + g.x1 + g.y2 + (int) d.x + (int) d.y
           + (int) n.a + (int) n.d + v.mixed (1, r, s, p, q, 2);
}
