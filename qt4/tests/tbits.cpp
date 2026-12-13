// bit fields of a class of a header: the methods are compiled by cmm (tbits-cmm.cpp),
// the program by g++ (test-cmm.sh)
#include "tbits.h"
#include <stdio.h>
int get (B1 * p);
void put (B1 & r, int v);
static void show (const char * s, B1 & x) { printf ("%s tag %d a %d b %d c %d d %d e %d f %d g %d h %u i %d tail %d sum %d\n", s, x.tag, x.a, x.b, x.c, (int) x.d, (int) x.e, x.f, x.g, x.h, x.i, x.tail, x.sum ()); }
int main ()
{
    B1 x; show ("ctor", x);
    x.set (6); show ("set", x);
    x.bump (); show ("bump", x);
    x.bump (); x.bump (); show ("bump3", x);
    put (x, -17); show ("put", x);
    printf ("get %d size %d\n", get (&x), (int) sizeof (B1));
    return 0;
}
