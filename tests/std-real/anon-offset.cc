// offsetof (T, m) and & ((T *) 0)->m with m of an anonymous union or struct of a class of the
// compiled source: the offset of the anonymous member is added (it was the offset in the
// anonymous class alone: offsetof (Anon, i) was 0) - docs/options-and-classes-plan.md B2
#include <cstdio>
#include <cstddef>
struct Anon { int k; union { int i; float f; }; char t; };
struct Deep { long a; struct { char b; union { short s; long l; }; }; char z; };
static const long table [] = { (long) offsetof (Anon, i), (long) offsetof (Anon, t), (long) offsetof (Deep, b), (long) offsetof (Deep, l), (long) offsetof (Deep, z) };
Anon g;
int main ()
{
   Anon * p = & g;
   Anon * n = 0;
   Deep d;
   printf ("%d %d %d\n", (int) sizeof (Anon), (int) offsetof (Anon, i), (int) offsetof (Anon, t));
   printf ("%d\n", (int) ((char *) & p->i - (char *) p));
   printf ("%d\n", (int) (unsigned long) & n->i);
   printf ("%d\n", (int) (unsigned long) & ((Anon *) 0)->f);
   printf ("%d %d %d %d\n", (int) sizeof (Deep), (int) offsetof (Deep, b), (int) offsetof (Deep, l), (int) offsetof (Deep, z));
   printf ("%d %d\n", (int) ((char *) & d.s - (char *) & d), (int) ((char *) & d.z - (char *) & d));
   for (int k = 0; k < 5; k ++) printf ("%ld ", table [k]);
   printf ("\n");
   g.k = 1; g.i = 7; g.t = 't';
   d.a = 2; d.b = 'b'; d.l = 123456789012L; d.z = 'z';
   printf ("%d %d %c %ld %c %ld %c\n", g.k, p->i, g.t, d.a, d.b, d.l, d.z);
   return 0;
}
