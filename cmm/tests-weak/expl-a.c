/* expl-a.c + expl-b.c: explicitni instance a extern template (test-weak.sh) */
#include <stdio.h>
#include "expl.h"
template class Box <int>;
template double sq <double> (double);
template long add3 (long, long, long);
template long Box <int>::scale <long> (long);
template double Calc::conv (double);
int use_b ();
int main () { Box <int> b; b.v = 4; printf ("a %d %g b %d\n", b.get (), sq (1.5), use_b ()); return 0; }
