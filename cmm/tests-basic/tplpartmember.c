/* metody castecne specializace definovane mimo tridu (docs/plan.md bod 7.26) - i jine jmeno parametru
   (U) a instance vytvorena pred definici metody (early) */
#include <stdio.h>
template <class T> class Box
{
public:
   T v;
   int kind ();
};
template <class T> class Box <T *>
{
public:
   T * v;
   int kind ();
   T deref ();
};
template <class K, class V> class Pair { public: int kind (); };
template <class K> class Pair <K, K> { public: K a; int kind (); K first (); };
template <class T> int Box <T>::kind () { return 1; }
Box <char *> early;
template <class U> int Box <U *>::kind () { return 2; }
template <class U> U Box <U *>::deref () { return * v; }
template <class K, class V> int Pair <K, V>::kind () { return 10; }
template <class K> int Pair <K, K>::kind () { return 20; }
template <class K> K Pair <K, K>::first () { return a; }
int main ()
{
   Box <int> a;
   Box <int *> b;
   int x = 7;
   b.v = & x;
   char c = 'z';
   early.v = & c;
   Pair <int, char> p1;
   Pair <double, double> p2;
   p2.a = 1.5;
   printf ("%d %d %d %d %c\n", a.kind (), b.kind (), b.deref (), early.kind (), early.deref ());
   printf ("%d %d %g\n", p1.kind (), p2.kind (), p2.first ());
   return 0;
}
