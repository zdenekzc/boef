/* temporaries in a part of an expression that is not always evaluated (a branch of ?:, the
   right side of && and ||) live to the end of the whole expression, as in C++
   (docs/lifetime-lowering.md 22): a pointer into such an object is valid in the rest of the
   expression, the destructors run after it; c ? a : T (x) with a reference and a class
   without a constructor without arguments */
#include <stdio.h>

int live = 0;

class Val
{
public:
   int v;
   Val (int x) { v = x; live ++; }
   Val (const Val & o) { v = o.v; live ++; }
   ~Val () { live --; v = -1; }
   const int * ptr () const { return & v; }
};

Val mk (int x) { return Val (x); }
int show (const char * s, const int * p) { printf ("%s %d live %d\n", s, * p, live); return * p; }
int get (const Val & a) { return a.v; }
bool note (const char * s) { printf ("%s live %d\n", s, live); return true; }
bool big (const Val & a) { return a.v > 50; }

int pick (int k, const Val & a)
{
   return get (k ? a : Val (9));
}

const int * keep (int k)
{
   static int zero = 0;
   const int * p = k > 0 ? mk (5).ptr () : & zero;   // dangles after the statement, not used
   return & zero;
}

int main (int argc, char * * argv)
{
   int zero = 0;
   int one = argc > 0 ? 1 : 0;
   show ("ptr", one ? mk (7).ptr () : & zero);
   show ("ptr", one == 0 ? mk (7).ptr () : & zero);
   printf ("after live %d\n", live);
   bool b = one && big (Val (60)) && note ("and");
   printf ("b %d live %d\n", b, live);
   bool c = one == 0 || (big (Val (70)) && note ("or"));
   printf ("c %d live %d\n", c, live);
   Val a (40);
   printf ("pick %d %d live %d\n", pick (1, a), pick (0, a), live);
   for (int k = 0; k < 3; k ++)
   {
      if (k == 1 && show ("if", mk (k).ptr ()) == 1) printf ("  then live %d\n", live);
      if (k == 2) continue;
      int w = k > 0 ? * mk (k + 10).ptr () : -1;
      printf ("  k %d w %d live %d\n", k, w, live);
   }
   int m = 0;
   while (m < 3 && big (Val (60 + m)) && note ("while")) m ++;
   printf ("m %d live %d\n", m, live);
   keep (1);
   printf ("end live %d\n", live);
   return 0;
}
