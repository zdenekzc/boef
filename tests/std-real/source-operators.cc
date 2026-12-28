// operators outside of classes in the source with an object of a class of the source: chosen by the
// rules of C++, also - a, ! a, 2 * a and a value converted by a constructor
// cmm-needs: one-class
#include <stdio.h>
struct Str { int n; Str () : n (0) { } Str (const char * s) : n (0) { while (s [n]) n ++; } };
inline Str operator + (const Str & a, const Str & b) { Str r; r.n = a.n + b.n; return r; }
inline Str operator - (const Str & a) { Str r; r.n = - a.n; return r; }
inline bool operator ! (const Str & a) { return a.n == 0; }
inline Str & operator ++ (Str & a) { a.n ++; return a; }
inline Str operator * (int k, const Str & a) { Str r; r.n = k * a.n; return r; }
inline Str operator * (const Str & a, double k) { Str r; r.n = (int) (k * a.n * 100); return r; }
inline Str operator * (const Str & a, int k) { Str r; r.n = k * a.n; return r; }
inline Str & operator << (Str & a, const char * s) { a.n += s [0]; return a; }
inline Str & operator << (Str & a, long s) { a.n += s; return a; }
int main ()
{
   Str s ("abc"), t;
   t = s + "de"; printf ("%d\n", t.n);
   t = - s; printf ("%d %d\n", t.n, (int) ! t);
   ++ t; printf ("%d\n", t.n);
   t = 2 * s; printf ("%d\n", t.n);
   t = s * 3; printf ("%d\n", t.n);
   t = s * 2.0; printf ("%d\n", t.n);
   t << "A" << 5L; printf ("%d\n", t.n);
   return 0;
}
