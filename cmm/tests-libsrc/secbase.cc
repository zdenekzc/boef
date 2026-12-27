// a pointer to a class converted to a pointer to its second base (class D : A, I): return, the
// value of a variable, static_cast, (I *) d, ?:, new D, and back (D *) i - as g++ (secbase-impl.cpp)
#include <stdio.h>
#include "secbase.h"
I * r1 (D * d) { return d; }
I * r2 (D * d) { I * p = d; return p; }
I * r3 (D * d) { return static_cast <I *> (d); }
I * r4 (D * d) { return (I *) d; }
I * r5 (D * d, bool c) { return c ? d : (I *) 0; }
I * r6 () { return new D; }
long r7 (I * p) { D * d = (D *) p; return d->d; }
long use (I * p) { return p->get (); }
int main ()
{
   D d;
   I * q = &d;
   printf ("q %ld\n", q->get ()); fflush (stdout);
   printf ("use %ld\n", use (&d)); fflush (stdout);
   printf ("r1 %ld\n", r1 (&d)->get ()); fflush (stdout);
   printf ("r2 %ld\n", r2 (&d)->get ()); fflush (stdout);
   printf ("r3 %ld\n", r3 (&d)->get ()); fflush (stdout);
   printf ("r4 %ld\n", r4 (&d)->get ()); fflush (stdout);
   printf ("r5 %ld\n", r5 (&d, true)->get ()); fflush (stdout);
   printf ("r6 %ld\n", r6 ()->get ()); fflush (stdout);
   printf ("r7 %ld\n", r7 (q)); fflush (stdout);
   return 0;
}
