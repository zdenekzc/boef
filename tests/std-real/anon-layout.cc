// a class of the compiled source with an anonymous union or struct has the layout of the ABI:
// the anonymous member and the members after it in the tail padding of a base that is not a
// POD (t of D was at 20, 16 in g++; i was at 12 by the ABI already - two layouts in one class)
// - docs/options-and-classes-plan.md B2
#include <cstdio>
#include <cstddef>
struct B { long x; int a; B () : x (1), a (2) { } };
struct D : B { union { char c; int i; }; char t; };
struct E : D { char e; };
struct H { char h; struct { char p; short q; }; char z; };
int main ()
{
   D d; E e;
   d.i = 0x01020304; d.t = 't';
   e.i = 5; e.t = 'u'; e.e = 'e';
   printf ("D %d i %d t %d\n", (int) sizeof (D), (int) ((char *) & d.i - (char *) & d), (int) ((char *) & d.t - (char *) & d));
   printf ("E %d e %d\n", (int) sizeof (E), (int) ((char *) & e.e - (char *) & e));
   printf ("H %d %d %d\n", (int) sizeof (H), (int) offsetof (H, q), (int) offsetof (H, z));
   printf ("%ld %d %d %c %d %c %c\n", d.x, d.a, d.c, d.t, e.i, e.t, e.e);
   D copy = d;
   copy.x = 9;
   d = copy;
   printf ("%ld %x %c\n", d.x, d.i, d.t);
   return 0;
}
