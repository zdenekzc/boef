/* returns.c - navratove hodnoty typu retezec, kontejner a objekt z funkce, ktera ma
   zivou lokalni promennou s destruktorem (lower-lifetime.cc: CmmReturnCleanStat -
   hodnota se spocita, potom se zrusi lokalni promenne). Vzor: returns_ref.cpp (g++). */

#include <stdio.h>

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
   Sequence <int> q;
   q.add (k);
   printf ("made %d\n", q.size ());
   return s + "!";
}

Sequence <int> fill (int n)
{
   Guard g (n);
   Sequence <int> q;
   for (int i = 0; i < n; i++)
      q.add (i * i);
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
   Sequence <int> r = fill (4);
   printf ("%d %d\n", r.size (), r.get (3));
   Pt p = make_pt (5);
   printf ("%d %d\n", p.x, p.y);
   return 0;
}
