/* switch-cond.c - c ? A : B of a class in a branch of switch that is not a block: its hidden
   variable (T cm_qN; in the list of the switch) ends at the next case / default. Before, a
   return in a later branch destroyed it although the switch had jumped over its
   declaration - an object that was never made (found by cmm compiled by itself through LLVM:
   sem_code of sem-types.cc). The counter of the objects must come back to 0. */
#include <stdio.h>

int made = 0;
int gone = 0;

class Text
{
public:
   int n;
   Text (int k) { n = k; made ++; }
   Text (const Text & t) { n = t.n; made ++; }
   ~Text () { gone ++; }
};

int value (Text t) { return t.n; }

int pick (int kind, bool big)
{
   Text base (1);
   switch (kind)
   {
      case 1: return value (base);
      case 2: return value (big ? Text (20) : base);
      case 3:
         value (big ? Text (30) : base);   // falls through
      case 4: return value (base) + 3;
      default: return 0;
   }
}

int main ()
{
   int a = pick (1, true);
   int b = pick (2, true);
   int c = pick (2, false);
   int d = pick (3, true);
   int e = pick (4, false);
   int f = pick (9, false);
   printf ("%d %d %d %d %d %d\n", a, b, c, d, e, f);
   printf ("objects left %d\n", made - gone);   // (the number of copies is not a part of the test)
   return made - gone;
}
