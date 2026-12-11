/* tploverload.c - pretizene funkcni sablony (comp.cc tpl_call, tpl_deduce, tpl_specificity):
   vyber podle poctu argumentu, podle uspechu odvozeni a specifictejsi vzor (T * pred T,
   Box <T> pred T).  Platne C++ - vzor g++ primo z tohoto souboru. */

#include <stdio.h>

template <class T> class Box
{
   public:
      T v;
      Box (T x) : v (x) { }
};

template <class T> T pick (T a) { return a; }
template <class T> T pick (T a, T b) { return a > b ? a : b; }
template <class T> T pick (T a, T b, T c) { return pick (pick (a, b), c); }

template <class T> T deref (T * p) { return * p; }
template <class T> T deref (T x) { return x + 100; }

template <class T> int kind (T x) { return 1; }
template <class T> int kind (T * x) { return 2; }
template <class T> int kind (Box <T> & b) { return 3; }
template <class T> int kind (T x, int n) { return 10 + n; }

int main ()
{
   int i = 3;
   double d = 2.5;
   printf ("pick %d %d %g %d\n", pick (5), pick (2, 7), pick (1.5, 0.5), pick (4, 9, 6));
   printf ("deref %d %d %g %g\n", deref (& i), deref (i), deref (& d), deref (d));
   Box <int> b (1);
   printf ("kind %d %d %d %d %d\n", kind (i), kind (& i), kind (b), kind (d, 5), kind (& d));
   return 0;
}
