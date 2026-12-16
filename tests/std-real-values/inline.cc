// inline.cc - code of a header of the program that nothing in the source names (no support
// code of g++ in this test: a function that is not made is an error of the linker)
//   - functions called only by static inline functions of the header (num, num2, num3)
//   - methods that override virtual methods without the word virtual: named by the virtual table
#include "inline.h"
Win::Win () : tree (3) { }
void Win::run () { printf ("run\n"); }
int main ()
{
   printf ("%s %s %s\n", suffix (3).c_str (), plain (4).c_str (), with_p (5).c_str ());
   Win w;
   Ifc * i = & w;
   i->addNote (4);
   printf ("%d %d\n", i->getTree (), (int) i->wide ());
   return 0;
}
