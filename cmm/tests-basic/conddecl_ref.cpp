/* conddecl_ref.cpp - reference for conddecl.c (g++). Original: declarations in the condition of if, while and switch
   (lowered to blocks by lower-lifetime.cc, docs/refactoring.md R3):
   else-if chain, while with continue and break (objects with a destructor in the
   body are destroyed before the jump), switch on a declared value.
   Reference output: conddecl_ref.cpp (g++). */

#include <stdio.h>

class Res
{
   public:
      int id;
      Res () { id = 0; }
      ~Res () { printf ("dtor %d\n", id); }
};

int data [6] = { 3, 7, 0, 5, 9, 2 };
int pos = 0;

int * next_item ()
{
   if (pos >= 6) return nullptr;
   return & data [pos ++];
}

int classify (int k)
{
   if (int a = k % 3)
   {
      if (int b = a - 1)
         return 10 + b;
      else
         return 20 + b;
   }
   else if (int c = k / 3)
      return 30 + c;
   else
      return 40;
}

int main ()
{
   while (int * p = next_item ())
   {
      Res r;
      r.id = * p;
      if (* p == 0) continue;
      if (* p == 9) break;
      printf ("item %d\n", * p);
   }
   printf ("pos %d\n", pos);

   for (int i = 0; i < 7; i ++)
      printf ("classify %d = %d\n", i, classify (i));

   for (int i = 0; i < 4; i ++)
   {
      switch (int m = i * 2)
      {
         case 0: printf ("zero\n"); break;
         case 2: printf ("two %d\n", m); break;
         default: printf ("other %d\n", m);
      }
   }

   int n = 0;
   while (int left = 3 - n)
   {
      printf ("left %d\n", left);
      n ++;
   }
   return 0;
}
