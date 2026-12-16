// spec.cc - methods of full specializations of class templates of a header (spec.h); no support
// code of g++: a method that cmm does not make is an error of the linker
#include "spec.h"
int main ()
{
   Var v;
   Color c = v.value <Color> ();
   printf ("%d %d %d\n", c.rgb, idOf <Color> (), TypeId <Color>::type_id ());
   TextList l; Text t; t.n = 4;
   printf ("%d %d\n", l.join (t), l.join2 (5));
   return 0;
}
