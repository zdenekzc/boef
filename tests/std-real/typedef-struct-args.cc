// typedef struct X_ { ... } X; as the type of parameters of a method
// cmm-needs: one-class
#include <stdio.h>
typedef signed int Pos;
typedef struct  Vec_ { Pos x; Pos y; } Vec;
typedef struct Outl_ { short n; Vec * points; } Outl;
class Conv { public: int n; void merge (Vec a, Vec b); void curve (const Vec & a, const Vec & b); };
void Conv::curve (const Vec & pa, const Vec & pb)
{
   Vec bz [4 + 3 * 32];
   Vec * b = bz;
   b [0] = pa; b [3] = pb;
   merge (b [0], b [3]);
}
void Conv::merge (Vec a, Vec b) { n = a.x + a.y + b.x + b.y; }
int main () { Conv c; Vec a, b; a.x = 1; a.y = 2; b.x = 3; b.y = 4; c.curve (a, b); printf ("%d\n", c.n); return 0; }
