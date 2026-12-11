/* returns_ref.cpp - vzor pro tests-basic/returns.c (g++) */
#include <stdio.h>
#include <string>
#include <vector>
using namespace std;

class Guard
{
   public:
      int id;
      Guard (int k) { id = k; printf ("guard %d\n", k); }
      ~Guard () { printf ("release %d\n", id); }
};

class Pt
{
   public:
      int x;
      int y;
};

string make_name (int k)
{
   string s = "name";
   Guard g (k);
   vector <int> q;
   q.push_back (k);
   printf ("made %d\n", (int) q.size ());
   return s + "!";
}

vector <int> fill (int n)
{
   Guard g (n);
   vector <int> q;
   for (int i = 0; i < n; i++)
      q.push_back (i * i);
   printf ("filled\n");
   return q;
}

Pt make_pt (int k)
{
   Guard g (100 + k);
   Pt p;
   p.x = k;
   p.y = 2 * k;
   return p;
}

int main ()
{
   string a = make_name (1);
   printf ("%s\n", a.c_str ());
   vector <int> r = fill (4);
   printf ("%d %d\n", (int) r.size (), r [3]);
   Pt p = make_pt (5);
   printf ("%d %d\n", p.x, p.y);
   return 0;
}
