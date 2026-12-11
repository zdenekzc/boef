/* arrays_ref.cpp - vzor pro arrays.c (g++). Puvodne: lokalni pole objektu s destruktorem (lower-lifetime.cc): konec bloku,
   return s hodnotou, break ve smycce. Vzor: arrays_ref.cpp (g++). */

#include <stdio.h>

class Res
{
   public:
      int id;
      Res () { id = 0; }
      ~Res () { printf ("dtor %d\n", id); }
};

int f (int k)
{
   Res items [2];
   items [0].id = 10 + k;
   items [1].id = 20 + k;
   if (k > 0)
      return items [1].id;
   printf ("end f\n");
   return 0;
}

int loop ()
{
   int i = 0;
   while (i < 3)
   {
      Res pair [2];
      pair [0].id = 30 + i;
      pair [1].id = 40 + i;
      i ++;
      if (i == 2)
         break;
      printf ("loop %d\n", i);
   }
   return i;
}

int main ()
{
   printf ("f %d\n", f (1));
   printf ("f0 %d\n", f (0));
   printf ("loop %d\n", loop ());
   return 0;
}
