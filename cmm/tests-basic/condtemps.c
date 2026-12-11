/* c ? A : B s hodnotou tridy C-- (lower_cond_temps, docs/refactoring.md R9 krok 2):
   vznikne jen vyhodnocena vetev, kopie promenne, vysledek funkce; vsechny objekty
   se zrusi (pocitadlo zivych objektu) */
#include <stdio.h>

int live = 0;
int made = 0;

class Val
{
public:
   int v;
   Val () { v = 0; live ++; made ++; }
   Val (int x) { v = x; live ++; made ++; }
   Val (const Val & o) { v = o.v; live ++; made ++; }
   ~Val () { live --; }
};

Val operator + (const Val & a, const Val & b) { return Val (a.v + b.v); }

Val twice (int x) { return Val (2 * x); }
bool big (const Val & a) { return a.v > 50; }
int get (const Val & a) { return a.v; }

int table (int k)
{
   static const Val t [] = { 11, 12, Val (13) };
   Val loc [] = { Val (k), 20 + k };
   return t [k].v + loc [1].v;
}

int pick (bool c)
{
   Val n (5);
   return get (c ? Val (1) : n);
}

int main ()
{
   Val a (10);
   for (int k = 0; k < 3; k++)
   {
      int before = made;
      Val x = k == 0 ? Val (7) : k == 1 ? twice (k) : a;
      Val s = Val (100) + (k > 0 ? a : Val (3));
      printf ("k %d: x %d s %d get %d\n", k, x.v, s.v, get (k == 2 ? twice (4) : x));
      printf ("  made %s\n", made - before > 0 ? "yes" : "no");
   }
   printf ("pick %d %d\n", pick (true), pick (false));
   {
      Val w = made > 0 ? Val (11) : Val (12);   // docasne objekty v obou vetvich (typ ?: v parseru)
      printf ("both %d\n", w.v);
   }
   for (int k = 0; k < 2; k++)
   {
      int before = made;
      bool b1 = k > 0 && big (Val (60));
      bool b2 = k > 0 || big (Val (k + 70));
      bool b3 = k == 0 && get (k ? a : Val (9)) == 9;
      printf ("k %d: %d %d %d made %d\n", k, b1, b2, b3, made - before);
   }
   int n = 0;
   while (get (Val (n)) < 3) n ++;
   for (int i = 0; get (twice (i)) < 6; i ++) n += 10;
   bool z = n > 0 && twice (n).v > 0;
   printf ("loops %d %d\n", n, z);
   printf ("table %d %d\n", table (0), table (2));
   printf ("live %d\n", live);
   return 0;
}
