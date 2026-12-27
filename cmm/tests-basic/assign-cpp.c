/* The assignment of objects is that of C++: a declared operator = of the class, of a base or
   of a member is called, the other parts are copied as bytes; no constructor and no destructor
   runs for the target, a temporary on the right side is destroyed
   (docs/options-and-classes-plan.md B4). The output is that of g++. */
#include <stdio.h>

struct Res
{
   int id;
   Res () : id (1) { }
   Res (const Res & r) : id (r.id + 100) { printf ("Res copy %d\n", id); }
   Res & operator = (const Res & r) { id = r.id + 1000; printf ("Res assign %d\n", id); return * this; }
   ~Res () { printf ("~Res %d\n", id); }
};

struct Plain
{
   int v;
   Plain () : v (5) { }
   Plain (const Plain & p) : v (p.v + 10) { printf ("Plain copy %d\n", v); }
   ~Plain () { printf ("~Plain %d\n", v); }
};

struct Base
{
   int b;
   Res res;
   Base () : b (2) { }
};

struct Holder : Base
{
   Plain plain;
   Res pair [2];
   int n;
   Holder () : n (0) { }
};

struct Virt
{
   Res r;
   virtual int kind () { return 1; }
};

struct VirtD : Virt
{
   int extra;
   int kind () override { return 2; }
};

/* an operator = only in the base: the class has its own (implicit) one, which calls it and
   copies the members of the class */
struct OpBase
{
   int id;
   OpBase () : id (1) { }
   OpBase & operator = (const OpBase & b) { id = b.id + 1000; return * this; }
};

struct OpDerived : OpBase
{
   int n;
   OpDerived () : n (0) { }
};

struct Tmp
{
   int id;
   Tmp (int i) : id (i) { }
   Tmp & operator = (const Tmp & t) { id = t.id + 1000; return * this; }
   ~Tmp () { printf ("~Tmp %d\n", id); }
};

struct Bytes
{
   int id;
   Bytes (int i) : id (i) { }
   ~Bytes () { printf ("~Bytes %d\n", id); }
};

Tmp make (int n) { return Tmp (n); }
Bytes bytes (int n) { return Bytes (n); }

int main ()
{
   Plain p, q;
   q.v = 7;
   p = q;
   printf ("p %d\n", p.v);
   Holder a, c;
   a.n = 3; a.b = 4; a.plain.v = 6;
   c = a;
   printf ("c %d %d %d %d %d %d\n", c.b, c.res.id, c.plain.v, c.pair [0].id, c.pair [1].id, c.n);
   Tmp t (1);
   t = make (9);
   printf ("t %d\n", t.id);
   Bytes y (1);
   y = bytes (7);
   printf ("y %d\n", y.id);
   VirtD d, e;
   d.extra = 8;
   Virt v;
   v = d;
   e = d;
   printf ("v %d %d e %d %d %d\n", v.kind (), v.r.id, e.kind (), e.r.id, e.extra);
   OpDerived oa, ob;
   oa.n = 5; oa.id = 2;
   ob = oa;
   printf ("ob %d %d\n", ob.id, ob.n);
   printf ("end\n");
   return 0;
}
