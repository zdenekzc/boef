// lowering-switch.c - switch with blocks of objects with a destructor, break and continue
// (docs/single-pass.md S0)
#include <stdio.h>

class Res
{
public:
   int id;
   Res (int i) { id = i; printf ("make %d\n", id); }
   ~Res () { printf ("drop %d\n", id); }
};

int pick (int k)
{
   Res outer (100);
   switch (k)
   {
      case 0:
      {
         Res a (1);
         printf ("zero\n");
         break;                     // a is destroyed
      }
      case 1:
      {
         Res b (2);
         if (k == 1) return 11;     // b and outer are destroyed
         break;
      }
      default:
         printf ("other\n");
   }
   return k;
}

int loop ()
{
   int sum = 0;
   for (int i = 0; i < 4; i++)
   {
      Res r (i);
      switch (i % 3)
      {
         case 0: continue;          // r is destroyed
         case 1: sum += 10; break;
         default: { Res s (50 + i); sum += 1; }
      }
      printf ("after switch %d\n", i);
   }
   return sum;
}

int main ()
{
   printf ("%d\n", pick (0));
   printf ("%d\n", pick (1));
   printf ("%d\n", pick (2));
   printf ("sum %d\n", loop ());
   return 0;
}
