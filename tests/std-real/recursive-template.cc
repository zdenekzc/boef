// a recursive call in an instance of a function template (qSortHelper, qMerge of Qt 4): a call of
// this instance, not of the pattern
// cmm-needs: one-class
#include <stdio.h>
template <typename T> inline void swp (T & a, T & b) { T t = a; a = b; b = t; }
template <typename T> struct Less { bool operator () (const T & a, const T & b) const { return a < b; } };
namespace Priv {
template <typename It, typename T, typename L>
void sorth (It s, It e, const T & t, L less)
{
   if (e - s < 2) return;
   It lo = s;
   for (It i = s + 1; i != e; ++ i) if (less (*i, *s)) { ++ lo; swp (*lo, *i); }
   swp (*s, *lo);
   sorth (s, lo, t, less);
   sorth (lo + 1, e, t, less);
}
template <typename It, typename T>
inline void sorth (It s, It e, const T & d) { sorth (s, e, d, Less <T> ()); }
}
template <typename It> inline void srt (It s, It e) { if (s != e) Priv::sorth (s, e, *s); }
struct Tree { int v; Tree * l, * r; };
template <typename T> void walk (Tree & n, T & f, int depth = 0)
{
   f.see (n, depth);
   if (n.l) ::walk <T> (*n.l, f, depth + 1);
   if (n.r) ::walk <T> (*n.r, f, depth + 1);
}
struct Sum { int s; void see (Tree & n, int d) { s += n.v * (d + 1); } };
int main ()
{
   int a [6] = { 5, 3, 9, 1, 7, 2 };
   srt (a, a + 6);
   for (int i = 0; i < 6; i ++) printf ("%d ", a [i]);
   Tree x = { 1, 0, 0 }, y = { 2, 0, 0 }, z = { 3, & x, & y };
   Sum s; s.s = 0;
   ::walk <Sum> (z, s);
   printf ("%d\n", s.s);
   return 0;
}
