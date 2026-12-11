/* lowering2.c - lifetime lowering without the destructor stacks of the backends
   (lower-lifetime.cc, ../../docs/lifetime-lowering.md section 19): goto backward and
   forward out of a block, a variable in the head of for, two declarators in one
   declaration, a function returning a reference, a function in extern "C".
   Expected output: lowering2_ref.cpp (g++). */

#include <stdio.h>

class Res
{
   public:
      int id;
      Res (int k) { id = k; printf ("ctor %d\n", k); }
      ~Res () { printf ("dtor %d\n", id); }
};

int counter = 0;

/* goto back to a label outside the block: the block variable is destroyed before the jump */
int back_goto (int n)
{
   int i = 0;
again:
   {
      Res r (10 + i);
      i ++;
      if (i < n) goto again;
   }
   return i;
}

/* goto forward out of a block */
int forward_goto (int k)
{
   Res a (20);
   {
      Res b (21);
      if (k) goto out;
      printf ("not taken\n");
   }
out:
   printf ("at out\n");
   return k;
}

/* variable in the head of for: destroyed after the loop */
void for_head ()
{
   for (Res r (30); r.id < 33; r.id ++)
      printf ("loop %d\n", r.id);
   printf ("after loop\n");
}

/* two declarators: destroyed in reverse order */
void two_declarators ()
{
   Res x (40), y (41);
   printf ("two %d %d\n", x.id, y.id);
}

/* reference result: the local variable is destroyed after the address is taken */
int & pick (int k)
{
   Res tmp (50 + k);
   counter = counter + k;
   return counter;
}

extern "C" int ext_fn (int k)
{
   Res e (60);
   return k + 1;
}

int main ()
{
   printf ("back_goto %d\n", back_goto (3));
   printf ("forward_goto %d\n", forward_goto (1));
   for_head ();
   two_declarators ();
   int & r = pick (2);
   printf ("pick %d\n", r);
   printf ("ext_fn %d\n", ext_fn (4));
   return 0;
}
