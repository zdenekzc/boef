/* sablony trid: textove rozvinuti i sablony v AST (CMM_AST_TEMPLATES=1, comp.cc
   tpl_instantiate_class) - vnorene argumenty, ukazatel, dva parametry, instance v instanci */
#include <stdio.h>

template <class T>
class Box
{
public:
   T v;
   Box (T a) { v = a; }
   T get () { return v; }
   Box <T> twice () { return Box <T> (v + v); }
};

template <class K, class V>
class Pair
{
public:
   K key;
   V val;
   Pair (K k, V x) { key = k; val = x; }
   V value () { return val; }
};

template <class T>
class Holder
{
public:
   Box <T> inner;
   Holder (T a) : inner (a) { }
   T get () { return inner.get () + 1; }
};

struct Point { int x; int y; };

int main ()
{
   Box <int> b (3);
   Box <double> d (1.5);
   printf ("%d %g %d\n", b.get (), d.get (), b.twice ().get ());
   Pair <int, double> p (7, 2.5);
   printf ("%d %g\n", p.key, p.value ());
   Holder <int> h (10);
   printf ("%d\n", h.get ());
   Point pt;
   pt.x = 4;
   pt.y = 5;
   Box <Point *> bp (&pt);
   printf ("%d\n", bp.get ()->x + bp.get ()->y);
   return 0;
}
