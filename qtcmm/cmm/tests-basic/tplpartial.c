/* castecne specializace sablon trid (docs/plan.md bod 7.21): vyber nejspecifictejsi
   specializace jako g++ - uplna specializace ma prednost, Pair <K, K> vs Pair <K, int> */
#include <stdio.h>
template <class T> class Box { public: T v; int kind () { return 1; } };
template <class T> class Box <T *>
{
public:
   T * v;
   int kind () { return 2; }
   T deref () { return * v; }
   Box * self () { return this; }   // jmeno tridy uvnitr specializace = instance
};
template <class T> class Box <const T *> { public: int kind () { return 3; } };
template <class T> class Box <T * *> { public: int kind () { return 4; } };
template <class K, class V> class Pair { public: int kind () { return 1; } };
template <class K> class Pair <K, int> { public: K key; int kind () { return 2; } };
template <class K> class Pair <K, K> { public: int kind () { return 3; } };
template <class K, class V> class Pair <K *, V *> { public: int kind () { return 5; } };
template <> class Pair <char, int> { public: int kind () { return 4; } };
template <class T> class Box <Pair <T, int> > { public: T t; int kind () { return 5; } };   // sablona ve vzoru
template <class T> class Box <Box <T> > { public: int kind () { return 6; } };
int main ()
{
   Box <int> a;
   Box <int *> b;
   int x = 7;
   b.v = & x;
   Box <const char *> c;
   Box <double * *> d;
   Pair <double, char> p1;
   Pair <double, int> p2;
   Pair <char, char> p3;
   Pair <char, int> p4;
   Pair <int *, char *> p5;
   p2.key = 2.5;
   Box <Pair <double, int> > n1;
   Box <Pair <int, double> > n2;
   Box <Box <char> > n3;
   n1.t = 0.5;
   printf ("%d %d %d %d %d %d\n", a.kind (), b.kind (), b.deref (), b.self ()->kind (), c.kind (), d.kind ());
   printf ("%d %d %d %d %d %g\n", p1.kind (), p2.kind (), p3.kind (), p4.kind (), p5.kind (), p2.key);
   printf ("%d %d %d %g\n", n1.kind (), n2.kind (), n3.kind (), n1.t);
   return 0;
}
