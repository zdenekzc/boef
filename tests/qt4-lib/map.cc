// Qt 4 (cmm/test-qt4-lib.sh): QMap of Qt 4.8 - union { ... } x; in detach_helper,
// qMapLessThanKey <Key>, __alignof__
#include <QMap>
#include <stdio.h>
struct S { int v; };
struct A { QMap < int, int > m; QMap < int, S * > p; };
int main ()
{
   A a;
   S s; s.v = 7;
   a.m [1] = 2;
   a.m [5] = 6;
   a.p [3] = & s;
   printf ("%d %d %d %d\n", a.m.value (1), a.m [5], (int) a.m.contains (4), a.p [3]->v);
   a.m.clear ();
   printf ("%d %d\n", (int) a.m.contains (1), a.m.size ());
   return 0;
}
