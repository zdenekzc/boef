// lowering-temps.c - temporary objects in the kinds of statements (docs/single-pass.md S0).
// Left out, cmm differs from g++ there (docs/single-pass.md, "Found in S0"): a temporary object
// in the value of a declaration of another type (int a = val (T (1));), in a branch of ?:, and
// the result of a function that returns T (x) (an extra copy).
#include <stdio.h>

class T
{
public:
   int v;
   T (int x) { v = x; printf ("T %d\n", v); }
   T (const T & o) { v = o.v; printf ("copy %d\n", v); }
   ~T () { printf ("~T %d\n", v); }
   int get () const { return v; }
};

int val (const T & t) { return t.v; }

int main ()
{
   T c = T (1);                                  // declaration: T c (1)
   int a = 0;
   printf ("c %d\n", c.v);
   a = val (T (2)) + val (T (3));                // expression statement
   printf ("a %d\n", a);
   if (val (T (4)) > 3) printf ("if\n");         // condition of if
   int n = 0;
   while (n < 2 && val (T (5)) > 0) n ++;        // condition of while
   printf ("n %d\n", n);
   for (int i = 0; i < val (T (6)) - 5; i++)     // condition of for
      printf ("for %d\n", i);
   switch (val (T (7))) { case 7: printf ("seven\n"); break; }
   return val (T (0));                           // return
}
