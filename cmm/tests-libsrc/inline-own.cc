// cmm-options: -isystem tests-libsrc/sys
// source compiled by cmm --lib-headers with a -isystem directory: the inline functions, methods,
// constructors and destructors of the header of the program (inline-own.h) are compiled by cmm
// (bodies read on demand); the class of the library (Base) is in the object of g++

#include "inline-own.h"

int main ()
{
   Counter * c = new Counter (5);
   c->add (2);
   int r = c->add (3, 4);
   Pair p;
   printf ("%d %d %d %d\n", r, twice (p.sum ()), twice (2, 3), c->value ());
   Point pa;
   Point pb (1);
   Point pc (2, 3);
   printf ("points %d %d %d\n", pa.sum (), pb.sum (), pc.sum ());
   printf ("use %d\n", use (c));
   return 0;
}
