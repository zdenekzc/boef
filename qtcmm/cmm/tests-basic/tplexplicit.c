/* explicitni instance a extern template (docs/plan.md bod 7.19) v jednom souboru - jako g++:
   template class Box <int>; prelozi vsechny metody, extern template jen potlaci definici */
#include <stdio.h>
template <class T> class Box
{
public:
   T v;
   Box () { v = 0; }
   T get () { return v; }
   T twice () { return v + v; }
};
template <class T> T sq (T x) { return x * x; }
template <class T> T add3 (T a, T b, T c) { return a + b + c; }
template class Box <int>;
template class Box <double>;
template double sq <double> (double);
template long add3 (long, long, long);
int main ()
{
   Box <int> b;
   b.v = 4;
   Box <double> d;
   d.v = 1.25;
   printf ("%d %d %g %g %ld\n", b.get (), b.twice (), d.get (), sq (1.5), add3 (1L, 2L, 3L));
   return 0;
}
