/* ovnames.c - the choice of an overload and of a conversion operator by SemType
   (docs/sem-types-plan.md step 3). By the text codes of the types a class whose name starts
   with E was an enumeration (a number) and one that starts with P a pointer: f (e) below was
   ambiguous, and the operator of Price was taken for a conversion to a pointer. */
#include <stdio.h>

class Edge { public: int n; };
class Elem { public: int n; };

class Price
{
public:
   int value;
   operator int () { return value; }
};

void f (int x) { printf ("f int %d\n", x); }
void f (Edge e) { printf ("f Edge %d\n", e.n); }

void g (long x) { printf ("g long\n"); }
void g (Elem * p) { printf ("g Elem * %d\n", p->n); }

void h (double d) { printf ("h double\n"); }
void h (const char * s) { printf ("h text %s\n", s); }

/* by the codes the number 3 fitted Edge (an "enumeration", 6) better than double (4) */
void k (Edge e) { printf ("k Edge\n"); }
void k (double d) { printf ("k double\n"); }

int main ()
{
   Edge e;
   e.n = 7;
   Elem m;
   m.n = 9;
   f (e);
   f (3);
   g (& m);
   g (4);
   k (3);
   h (1.5);
   h ("abc");
   Price p;
   p.value = 42;
   int v = p;
   printf ("price %d\n", v);
   if (p) printf ("price is set\n");
   return 0;
}
