// cmm-options: -isystem tests-libsrc/sys
// Static methods of class templates keep static and inline when the instance is written as text.
#include <static-template.h>
#include <stdio.h>

int main ()
{
   int x = 0;
   int a = B <int>::f (& x);
   int b = B <int>::g (& x);
   printf ("%d %d %d %d\n", a, b, x, B <int>::g (& x));
   return x == 2 and B <int>::f (& x) == 1 ? 0 : 1;
}
