/* The temporary objects of a declaration end with the declaration, not with the block
   (docs/options-and-classes-plan.md B3 step 5); the output is that of g++ */
#include <stdio.h>

struct T
{
   int v;
   T (int a) : v (a) { printf ("ctor %d\n", v); }
   T (const T & t) : v (t.v + 100) { printf ("copy %d\n", v); }
   ~T () { printf ("dtor %d\n", v); }
   int get () const { return v; }
};

int f (const T & t) { return t.v; }
T mk (int a) { return T (a); }

int cond (bool c)
{
   int q = c ? f (T (7)) : 0;
   printf ("after q %d\n", q);
   int p = c && f (T (8)) > 0;
   printf ("after p %d\n", p);
   return q + p;
}

int main ()
{
   int x = f (T (1));
   printf ("after x %d\n", x);
   int y = mk (2).get ();
   printf ("after y %d\n", y);
   T z = T (f (T (3)) + 10);
   printf ("after z %d\n", z.v);
   const T & r = T (4);
   printf ("after r %d\n", r.v);
   int a = f (T (5));
   int b = f (T (6));
   printf ("after ab %d %d\n", a, b);
   printf ("cond %d\n", cond (true));
   printf ("cond %d\n", cond (false));
   for (int i = 0; i < 2; i ++)
   {
      int k = f (T (20 + i));
      if (k == 20) continue;
      printf ("after k %d\n", k);
   }
   return 0;
}
