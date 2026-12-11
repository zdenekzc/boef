/* weak-a.c + weak-b.c: oddeleny preklad, obe jednotky pouzivaji Sequence <int> a twice <int> (test-weak.sh) */
#include <stdio.h>
#include "weak.h"
template <class T> T twice (T x) { return x + x; }
int sum_b ();
int main () { Sequence <int> s; s.add (1); s.add (2); Cnt <int> c; printf ("a %d %d b %d %d %d\n", s.size (), s [1], sum_b (), twice (5), c.id ()); return 0; }
