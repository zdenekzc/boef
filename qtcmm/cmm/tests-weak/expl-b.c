/* expl-b.c: viz expl-a.c - metody Box <int>, sq <double>, add3 <long> jen jako deklarace */
#include "expl.h"
extern template class Box <int>;
extern template double sq <double> (double);
extern template long add3 (long, long, long);
extern template long Box <int>::scale <long> (long);
extern template double Calc::conv (double);
int use_b ()
{
   Box <int> b;
   b.v = 5;
   Calc c;
   c.k = 1;
   return b.twice () + b.shift (1) + (int) sq (2.0) + (int) add3 (1L, 2L, 3L) +   // 10 + 6 + 4 + 6
          (int) b.scale (2L) + (int) c.conv (1.0);                                // 10 + 2
}
