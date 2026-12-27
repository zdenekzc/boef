#include <stdio.h>

struct Node { int v; };

int pick (Node * n) { return n == nullptr ? 0 : n->v + 1; }
int count = 100;

int main ()
{
   Node a;
   a.v = 4;
   int pick = 0;
   int count = 1;
   if (a.v > 0)
      pick = ::pick (& a);
   count = count + ::count;
   printf ("%d %d\n", pick, count);
   return 0;
}
