// new T [n] of a class without a constructor: the memory of n elements (it was the memory of one)
// cmm-needs: one-class
#include <stdio.h>
struct V { int x, y, f; };
struct K { int x, y, f; K () : f (1) { } };
int main () { V * a = new V [40]; K * k = new K [40]; int * i = new int [40]; int s = 0; for (int j = 0; j < 40; j ++) { a [j].f = j; i [j] = j; s += k [j].f + a [j].f + i [j]; } printf ("%d\n", s); delete [] a; delete [] k; delete [] i; return 0; }
