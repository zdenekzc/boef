/* templates.c - sablony (TplExpander, cmm-classes.cc; docs/language-limits.md §1): funkcni sablona
   s parametrem a vysledkem typu sablony tridy (Box <T> &, const Pt <T> &, Box <T> *, Pair <K, Box <V> >),
   netypovy parametr, implicitni argument, explicitni argumenty, metoda mimo tridu, operator
   v sablone tridy.  Platne C++ - vzor g++ primo z tohoto souboru. */

#include <stdio.h>

template <class T> class Box
{
   public:
      T v;
      Box (T x) : v (x) { }
      T get () { return v; }
};

template <class T> class Pt
{
   public:
      T x;
      Pt (T a) : x (a) { }
      Pt operator+ (const Pt & o) const { return Pt (x + o.x); }
};

template <class K, class V> class Pair
{
   public:
      K k;
      V v;
      Pair (K a, V b) : k (a), v (b) { }
};

template <class T, int N> class Arr
{
   public:
      T d [N];
      int size () { return N; }
};

template <class T = int> class Def
{
   public:
      T v;
};

template <class T> class Stack
{
   public:
      T a [8];
      int n;
      Stack () : n (0) { }
      void push (T x);
      T pop () { n --; return a [n]; }
};

template <class T> void Stack <T>::push (T x) { a [n] = x; n ++; }

template <class T> T unbox (Box <T> & b) { return b.get (); }
template <class T> T unbox_ptr (Box <T> * b) { return b->v; }
template <class T> Pt <T> twice (const Pt <T> & p) { return p + p; }
template <class K, class V> V second (Pair <K, Box <V> > & p) { return p.v.get (); }
template <class T> T sq (T x) { return x * x; }
template <class T> T make (T x) { Box <T> b (x); return b.get (); }

int main ()
{
   Box <int> bi (6);
   Box <double> bd (1.5);
   printf ("unbox %d %g %d\n", unbox (bi), unbox (bd), unbox_ptr (& bi));

   Pt <int> p (2);
   Pt <int> q = twice (p);
   printf ("twice %d\n", q.x);

   Pair <int, Box <int> > pr (1, Box <int> (9));
   printf ("second %d\n", second (pr));

   printf ("sq %d %g %d\n", sq (3), sq (1.5), sq <int> (4));
   printf ("make %d\n", make (7));

   Arr <int, 4> a;
   a.d [0] = 5;
   Def <> d;
   d.v = 2;
   printf ("arr %d %d def %d\n", a.size (), a.d [0], d.v);

   Stack <int> s;
   s.push (1);
   s.push (2);
   int top = s.pop ();
   printf ("stack %d %d\n", top, s.pop ());
   return 0;
}
