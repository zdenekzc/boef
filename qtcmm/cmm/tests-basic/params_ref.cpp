/* params_ref.cpp - vzor pro tests-basic/params.c (g++) */
#include <stdio.h>
#include <vector>
using namespace std;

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

int total (vector <int> q)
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
   vector <int> s;
   s.push_back (2);
   s.push_back (3);
   printf ("%d\n", total (s));
   int e4 = early (a, 4);
   printf ("early %d\n", e4);
   int e0 = early (a, 0);
   printf ("early0 %d\n", e0);
   return 0;
}
