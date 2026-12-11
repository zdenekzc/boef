/* obycejna funkce stejneho jmena jako funkcni sablona a sablony metod mimo tridu (docs/plan.md
   bod 7.23): ne-sablona vyhrava jen pri presne shode typu argumentu (jako g++), jinak instance */
#include <stdio.h>
template <class T> T f (T x) { return x + 1; }
int f (int x) { return x + 100; }                 // za sablonou
int g (int x) { return x + 200; }
template <class T> T g (T x) { return x + 2; }    // pred sablonou
double h (double x, double y) { return x * y; }
template <class T> T h (T x, int y) { return x + y; }
class A
{
public:
   int k;
   template <class U> U conv (U x);
};
template <class U> U A::conv (U x) { return x + k; }   // sablona metody obycejne tridy mimo tridu
template <class T> class Box
{
public:
   T v;
   template <class U> U add (U x);
};
template <class T> template <class U> U Box <T>::add (U x) { return x + v; }
int main ()
{
   A a;
   a.k = 3;
   Box <int> b;
   b.v = 10;
   Box <double> d;
   d.v = 0.5;
   printf ("%d %g %d %g %d\n", f (1), f (1.5), g (1), g (1.5), (int) f ('a'));
   printf ("%g %g %d\n", h (1.5, 2.0), h (1.5, 2), h (1, 2));
   printf ("%d %g %d %g %g\n", a.conv (1), a.conv (0.5), b.add (1), b.add (0.25), d.add (1.0));
   return 0;
}
