#include <stdio.h>
struct Base
{
   int a;
   virtual void show () { printf ("Base %d\n", a); }
};
struct Derived : Base
{
   int b;
   virtual void show () { printf ("Derived %d %d\n", a, b); }
};
struct Str
{
   int n;
   Str () { n = 0; }
   Str & operator = (const Str & o) { n = o.n + 100; return * this; }
};
struct MBase
{
   Str s;
   int a;
   virtual void show () { printf ("MBase %d %d\n", s.n, a); }
};
struct MDerived : MBase
{
   int b;
   virtual void show () { printf ("MDerived %d %d %d\n", s.n, a, b); }
};
void set (Base & r, Base & v) { r = v; }
void mset (MBase & r, MBase & v) { r = v; }
int main ()
{
   Derived d; d.a = 1; d.b = 2;
   Base x; x.a = 7;
   set (d, x);
   Base * p = & d;
   p->show ();
   * p = x;
   p->show ();
   x = d;
   x.show ();
   Base * q = & x;
   q->show ();

   MDerived md; md.a = 1; md.b = 2;
   MBase mx; mx.a = 7;
   mset (md, mx);
   MBase * mp = & md;
   mp->show ();
   * mp = mx;
   mp->show ();
   mx = md;
   MBase * mq = & mx;
   mq->show ();
   return 0;
}
