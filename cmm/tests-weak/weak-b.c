/* druha jednotka k weak-a.c (test-weak.sh) */
#include <stdio.h>
#include "weak.h"
template <class T> T twice (T x) { return x + x; }
int sum_b () { Sequence <int> s; s.add (10); s.add (20); s.add (twice (3)); int t = 0; for (int i = 0; i < s.size (); i ++) t += s [i]; Cnt <int> c; return t + c.id (); }
