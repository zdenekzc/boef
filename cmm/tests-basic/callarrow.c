/* operator () a operator -> tridy C-- (comp-lower.cc OperatorLower: f (x) => f.operator_call (x),
   p->k => p.operator_arrow ()->k, i retezene pres dalsi tridu s operator ->) */
#include <stdio.h>

class Adder
{
public:
   int base;
   Adder (int b) { base = b; }
   int operator () (int x) { return base + x; }
   int operator () (int x, int y) { return base + x * y; }
};

struct Point { int x; int y; int sum () { return x + y; } };

class Ptr
{
public:
   Point * p;
   Ptr (Point * q) { p = q; }
   Point * operator -> () { return p; }
};

class Holder
{
public:
   Ptr inner;
   Holder (Point * q) : inner (q) { }
   Ptr operator -> () { return inner; }   // retezeni: Holder -> Ptr -> Point *
};

int apply (Adder & a, int v) { return a (v); }

int main ()
{
   Adder add (10);
   printf ("%d %d %d\n", add (5), add (2, 3), apply (add, 7));
   Point pt;
   pt.x = 3;
   pt.y = 4;
   Ptr p (&pt);
   p->x = 30;
   printf ("%d %d %d\n", p->x, p->y, p->sum ());
   Holder h (&pt);
   h->y = 40;
   printf ("%d %d\n", h->sum (), pt.y);
   return 0;
}
