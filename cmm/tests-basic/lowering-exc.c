// lowering-exc.c - exceptions through blocks with objects with a destructor (docs/single-pass.md S0)
#include <stdio.h>

class Res
{
public:
   int id;
   Res (int i) { id = i; printf ("make %d\n", id); }
   ~Res () { printf ("drop %d\n", id); }
};

class Fault
{
public:
   int code;
   Fault (int c) { code = c; }
};

void inner (int k)
{
   Res a (1);
   {
      Res b (2);
      if (k == 1) throw Fault (11);
      for (int i = 0; i < 3; i++)
      {
         Res c (10 + i);
         if (k == 2 && i == 1) throw Fault (12);
      }
   }
   Res d (3);
   if (k == 3) throw 13;
}

int middle (int k)
{
   Res m (5);
   try
   {
      inner (k);
   }
   catch (int e)
   {
      printf ("middle caught int %d\n", e);
      return e;
   }
   return 0;
}

int main ()
{
   for (int k = 0; k <= 3; k++)
   {
      try
      {
         Res top (100 + k);
         printf ("middle %d\n", middle (k));
      }
      catch (Fault & f)
      {
         printf ("main caught Fault %d\n", f.code);
      }
   }
   return 0;
}
