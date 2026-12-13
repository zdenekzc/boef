// cmm-options: -isystem tests-libsrc/sys
// source compiled by cmm --lib-headers with a -isystem directory: the methods of instances of
// class templates of a header of the program are compiled by cmm - the text of an instance gets
// the tokens of the bodies of the pattern (defined in the class and outside of it), the bodies
// are read on demand; members of anonymous unions and structs (lookup, offsets, initializer)

#include <stdio.h>
#include "tpl-own.h"

int main ()
{
   Box <int> b;
   b.put (20);
   b.put (21);
   printf ("%d %d %d\n", b.get (), b.count (), b.twice ());
   Data dd;
   dd.ref = 1;
   dd.size = 40;
   Arr <int> a (& dd);
   a.p.ref = 2;
   printf ("%d %d %d %d\n", a.size (), a.raw (), (int) sizeof (a), library_value ());
   return 0;
}
