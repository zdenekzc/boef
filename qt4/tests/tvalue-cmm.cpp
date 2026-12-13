#include "tvalue.h"
int V1::area (S8 s) const { return s.w * s.h + base; }
int V1::width (S16 r, int k) const { return (r.x2 - r.x1) * k + base; }
double V1::len (D16 p, double z) const { return p.x * p.x + p.y * p.y + z; }
double V1::sum (S32 q, int k) const { return (q.a + q.b + q.c + q.d) * k; }
S8 V1::half (S8 s) const { S8 r; r.w = s.w / 2; r.h = s.h / 2 + base; return r; }
S16 V1::grow (S16 r, int d) const { S16 t; t.x1 = r.x1 - d; t.y1 = r.y1 - d; t.x2 = r.x2 + d; t.y2 = r.y2 + d + base; return t; }
D16 V1::scale (D16 p, double f) const { D16 t; t.x = p.x * f; t.y = p.y * f + base; return t; }
S32 V1::neg (S32 q) const { S32 t; t.a = - q.a; t.b = - q.b; t.c = - q.c; t.d = - q.d + base; return t; }
int V1::mixed (int a, S16 r, S8 s, D16 p, S32 q, int b) const { return a + r.y2 + s.h + (int) p.y + (int) q.d + b + base; }
