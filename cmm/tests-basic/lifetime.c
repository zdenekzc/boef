/* lifetime.c - zruseni lokalnich promennych v interpretu basic (lower-lifetime.cc):
   konec bloku (obracene poradi), return s hodnotou uvnitr vnorenych bloku,
   break a continue ve smycce, retezec a kontejner v bloku, goto (since 2026-12-02 the
   pass lowers it too: the variables are destroyed before the jump). Vzor: lifetime_ref.cpp (g++). */

#include <stdio.h>

class Res
{
   public:
      int id;
      Res (int k) { id = k; printf ("ctor %d\n", k); }
      ~Res () { printf ("dtor %d\n", id); }
};

int blocks (int x)
{
   Res a (1);
   {
      Res b (2);
      string s = "inner";
      Sequence <int> q;
      q.add (x);
      printf ("in block %d %d\n", q.size (), s.size ());
   }
   Res c (3);
   printf ("end of blocks\n");
   return x + 1;
}

int loops ()
{
   int i = 0;
   while (i < 5)
   {
      Res w (10 + i);
      i ++;
      if (i == 2) continue;
      if (i == 4) break;
      printf ("loop %d\n", i);
   }
   return i;
}

int early (int k)
{
   Res e (20);
   if (k > 0)
   {
      Res f (21);
      return k * 2;
   }
   return -1;
}

int with_goto (int k)
{
   Res g (30);
   if (k == 0) goto done;
   printf ("not zero\n");
done:
   return k;
}

int main ()
{
   printf ("blocks %d\n", blocks (5));
   printf ("loops %d\n", loops ());
   printf ("early %d\n", early (3));
   printf ("early0 %d\n", early (0));
   printf ("goto %d\n", with_goto (0));
   return 0;
}
