// main.cc - the constructors of classes of a header (values.h) compiled in this source store
// the values of the members written in the class
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "values.h"

Derived::Derived () { a [0] = 1; }
Node * Derived::get () { return first; }
bool Derived::is (Node * e) { return true; }
void Derived::on (Node * e) { }
More::More () { k = 3; }

int main ()
{
   // (the memory of the objects is not zero)
   for (int size = 16; size <= 128; size += 16)
      for (int i = 0; i < 20; i ++) { void * m = malloc (size); memset (m, 0x55, size); free (m); }
   Derived * x = new Derived;
   printf ("%d %d %d %d %c\n", x->first == nullptr, x->count, x->last == nullptr, (int) x->a [0], x->c);
   Derived * x2 = new Derived (5);
   printf ("%d %d %d %d %c\n", x2->first == nullptr, x2->count, x2->last == nullptr, (int) x2->a [0], x2->c);
   More * y = new More;
   printf ("%d %d %d %d %d %g\n", y->p == nullptr, y->n, y->b, y->m, (int) y->k, y->d);
   Plain * z = new Plain;
   printf ("%d %d %d %g\n", z->p == nullptr, z->n, z->b, z->d);
   char fill [64]; memset (fill, 0x55, sizeof (fill));
   Plain local;
   printf ("%d %d %d %g %d\n", local.p == nullptr, local.n, local.b, local.d, fill [1]);
   return 0;
}
