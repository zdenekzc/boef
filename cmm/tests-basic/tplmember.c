/* tplmember.c - sablony metod (comp.cc tpl_call, parse_nested_members): ve tride i v sablone
   tridy, odvozeni z argumentu i explicitni argumenty (a.conv <double> (1), p->as <float> ()),
   pretizene sablony metod, sablona metody volana z jine metody.  Platne C++ - vzor g++ primo
   z tohoto souboru. */

#include <stdio.h>

class Acc
{
   public:
      int sum;
      Acc () : sum (0) { }
      template <class T> void add (T x) { sum = sum + (int) x; }
      template <class T> void add (T * p) { sum = sum + 10 * (int) * p; }
      template <class T> T conv (int k) { return (T) (sum + k); }
      void twice (int x) { add (x); add (x); }
};

template <class T> class Holder
{
   public:
      T v;
      Holder (T x) : v (x) { }
      template <class U> U as () { return (U) v; }
      template <class U> T plus (U u) { return v + (T) u; }
};

int main ()
{
   Acc a;
   a.add (2);
   a.add (2.5);
   int i = 3;
   a.add (& i);
   a.twice (1);
   printf ("acc %d %g %d\n", a.sum, a.conv <double> (1), a.conv <int> (0));
   Holder <double> h (3.75);
   Holder <double> * p = & h;
   printf ("holder %d %g %g\n", h.as <int> (), p->as <float> (), h.plus (2));
   Holder <int> hi (7);
   printf ("holder int %g %d\n", hi.as <double> () / 2, hi.plus ('a'));
   return 0;
}
