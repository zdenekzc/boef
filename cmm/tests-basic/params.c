/* params.c - parametry hodnotou s destruktorem a kontejnerem: vlastni kopie, zrusi se
   na konci funkce (lower-lifetime.cc, managed_param). Volani jsou samostatne prikazy:
   C-- rusi parametry v podprogramu, g++ (Itanium ABI) v volajicim (konec vyrazu). Vzor: params_ref.cpp. */

#include <stdio.h>

class Res
{
   public:
      int id;
      Res (int k) { id = k; printf ("ctor %d\n", k); }
      ~Res () { printf ("dtor %d\n", id); }
};

void show (Res r)
{
   printf ("show %d\n", r.id);
}

int total (Sequence <int> q)
{
   int t = 0;
   for (int x : q)
      t += x;
   printf ("total %d\n", t);
   return t;
}

int early (Res r, int k)
{
   if (k > 0)
      return r.id * k;
   printf ("early zero\n");
   return 0;
}

int main ()
{
   Res a (1);
   show (a);
   printf ("after show\n");
   Sequence <int> s;
   s.add (2);
   s.add (3);
   printf ("%d\n", total (s));
   int e4 = early (a, 4);
   printf ("early %d\n", e4);
   int e0 = early (a, 0);
   printf ("early0 %d\n", e0);
   return 0;
}
