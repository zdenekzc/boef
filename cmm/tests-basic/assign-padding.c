/* assign-padding.c - an assignment of a plain object through a reference to a base: the padding
   at the end of the base is not copied, a derived class may have its members there (the
   struct of C puts them there for every base, the layout of the ABI for a base that is not
   a POD - Deep::d is in the padding of Derived). The output of g++. */
#include <stdio.h>
struct Base { long x; int a; };
struct Derived : Base { char c; };
struct Deep : Derived { char d; };
void copy_base (Base & to, Base & from) { to = from; }
void copy_mid (Derived & to, Derived & from) { to = from; }
Base make (int n) { Base b; b.x = n; b.a = n + 1; return b; }
int main ()
{
   Deep x, y;
   x.x = 1; x.a = 5; x.c = 'p'; x.d = 'r';
   y.x = 2; y.a = 2; y.c = 'q'; y.d = 's';
   copy_base (x, y);
   printf ("%ld %d %c %c\n", x.x, x.a, x.c, x.d);
   y.c = 't';
   copy_mid (x, y);
   printf ("%ld %d %c %c\n", x.x, x.a, x.c, x.d);
   Base & r = x;
   r = make (7);
   printf ("%ld %d %c %c\n", x.x, x.a, x.c, x.d);
   return 0;
}
