// lowering-goto-into.c - goto into a block that skips no declaration of an object with a
// destructor (docs/single-pass.md S0); the interpreter does not jump into a block (.skip)
#include <stdio.h>

class Res
{
public:
   int id;
   Res (int i) { id = i; printf ("make %d\n", id); }
   ~Res () { printf ("drop %d\n", id); }
};

int into (int k)
{
   // a jump into a block that does not skip a declaration of an object with a destructor
   if (k) goto inside;
   printf ("before\n");
   {
inside:
      Res d (4);
      printf ("in the block\n");
   }
   return 0;
}

int main ()
{
   into (1);
   into (0);
   return 0;
}
