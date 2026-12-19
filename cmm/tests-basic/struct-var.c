/* a variable declared with the definition of its structure or union:
   struct { ... } x;  union U { ... } u;  struct N { ... } * p, q;  (comp.cc class_variable) */
#include <stdio.h>

struct D { int n; };

struct { int a; int b; } g;
struct N { int a; } n, * pn;

struct M
{
   D * d;
   void help ();
};

void M::help ()
{
   union { D * d; long * e; } x;
   static D one;
   x.d = & one;
   x.d->n = 5;
   if (x.e != 0) d = x.d;
}

typedef struct { int k; } T;   /* not a variable */

int main ()
{
   M m;
   m.help ();
   printf ("%d\n", m.d->n);
   union { int a; char b; } u;
   u.a = 65;
   printf ("%d\n", u.b);
   struct { int a; int b; } w;
   w.a = 1; w.b = 2;
   struct W { int a; int b; } v, * pv;
   pv = & v;
   pv->a = 10; v.b = 20;
   g.a = 3; g.b = 4;
   pn = & n;
   pn->a = 6;
   T t;
   t.k = 9;
   printf ("%d %d %d %d %d\n", w.a + w.b, v.a + v.b, g.a + g.b, n.a, t.k);
   return 0;
}
