// lowering-goto.c - goto forward and back over objects with a destructor
// (docs/single-pass.md S0: the cases of the lowering while a function is read)
#include <stdio.h>

class Res
{
public:
   int id;
   Res (int i) { id = i; printf ("make %d\n", id); }
   ~Res () { printf ("drop %d\n", id); }
};

int back (int n)
{
   int count = 0;
again:
   {
      Res r (10 + count);
      count ++;
      if (count < n) goto again;   // back: r is destroyed before the jump
   }
   return count;
}

int forward (int k)
{
   Res a (1);
   {
      Res b (2);
      if (k > 0) goto out;          // forward: b is destroyed, a stays
      printf ("not jumped\n");
   }
out:
   printf ("at out\n");
   return k;
}

int nested (int k)
{
   Res a (3);
   for (int i = 0; i < 3; i++)
   {
      Res b (20 + i);
      {
         Res c (30 + i);
         if (i == k) goto done;      // out of two blocks and a loop
      }
   }
   printf ("loop ended\n");
done:
   printf ("done\n");
   return 0;
}

int main ()
{
   printf ("back %d\n", back (3));
   forward (1);
   forward (0);
   nested (1);
   nested (5);
   return 0;
}
