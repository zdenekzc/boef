/* staticka metoda definovana mimo tridu (static jen v deklaraci ve tride) - volani A::f, f ve tride
   i pres objekt a ukazatel (docs/plan.md bod 3, 2026-12-10) */
#include <stdio.h>
class A
{
public:
   int k;
   static int twice (int x);
   static int cnt;
   static A * make (int k);
   int use () { return twice (k) + A::twice (1); }
};
int A::cnt = 5;
int A::twice (int x) { return 2 * x + cnt; }
A * A::make (int k) { A * a = new A; a->k = k; return a; }
int main ()
{
   A a;
   a.k = 3;
   A * p = A::make (7);
   printf ("%d %d %d %d %d\n", A::twice (4), a.use (), a.twice (0), p->twice (1), p->make (2)->k);
   delete p;
   return 0;
}
