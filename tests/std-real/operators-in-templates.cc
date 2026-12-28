// operators of the source with an object and a number, called in templates (qLowerBound of Qt 4)
// cmm-needs: one-class
#include <stdio.h>
template <typename It, typename V> inline int lower (It b, It e, const V & v)
{
   int n = 0;
   while (b != e && *b < v) { ++ b; ++ n; }
   return n;
}
template <typename It, typename V> inline int upper (It b, It e, const V & v)
{
   int n = 0;
   while (b != e && ! (v < *b)) { ++ b; ++ n; }
   return n;
}
struct Entry { int map [5]; };
inline bool operator < (int one, const Entry & o) { return one < o.map [0]; }
inline bool operator < (const Entry & o, int two) { return o.map [0] < two; }
struct Fix { int v; };
struct Check { Fix y; int pos; };
static bool operator < (const Check & c, Fix y) { return c.y.v < y.v; }
static bool operator < (const Check & c, int p) { return c.pos < p; }
static const Entry tab [] = { { { 1, 0, 0, 0, 0 } }, { { 4, 0, 0, 0, 0 } }, { { 9, 0, 0, 0, 0 } } };
int main ()
{
   Check c [3] = { { { 1 }, 10 }, { { 2 }, 20 }, { { 3 }, 30 } };
   Fix f; f.v = 3;
   printf ("%d %d\n", lower (tab, tab + 3, 5), upper (tab, tab + 3, 4));
   printf ("%d %d\n", lower (c, c + 3, 25), lower (c, c + 3, f));
   return 0;
}
