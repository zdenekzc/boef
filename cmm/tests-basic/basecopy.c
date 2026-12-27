/* The copy of an object of a derived class: the copy constructor of the base is called for
   the base as a whole, before the copies of the members (docs/options-and-classes-plan.md
   B4); a class with virtual methods keeps its own table. The output is that of g++. */
#include <stdio.h>

struct Base
{
   int id;
   Base () : id (1) { }
   Base (const Base & b) : id (b.id + 100) { printf ("Base copy %d\n", id); }
   ~Base () { printf ("~Base %d\n", id); }
};

struct Part
{
   int v;
   Part () : v (5) { }
   Part (const Part & p) : v (p.v + 10) { printf ("Part copy %d\n", v); }
};

struct Derived : Base
{
   Part part;
   int n;
};

struct Top : Derived
{
   int k;
};

struct VBase
{
   int id;
   VBase () : id (2) { }
   VBase (const VBase & b) : id (b.id + 200) { }
   virtual int kind () { return 1; }
};

struct VDerived : VBase
{
   Part part;
   int kind () override { return 2; }
};

int pass (VDerived v) { return v.kind () * 1000 + v.id; }

int main ()
{
   Derived a;
   a.n = 3;
   Derived b = a;
   printf ("b %d %d %d\n", b.id, b.part.v, b.n);
   Top t;
   t.k = 9;
   Top u = t;
   printf ("u %d %d %d\n", u.id, u.part.v, u.k);
   VDerived v;
   VDerived w = v;
   VBase * p = & w;
   printf ("w %d %d %d\n", p->kind (), w.id, w.part.v);
   printf ("pass %d\n", pass (v));
   return 0;
}
