/* new-array.c - new T [n] and delete [] of a class with a constructor and a destructor (templates of lib/cmm-containers.h) */
#include <stdio.h>
static int made = 0;
class Item
{
public:
   int v;
   Item () { v = ++ made; printf ("Item %d\n", v); }
   ~Item () { printf ("~Item %d\n", v); }
};
class Only
{
public:
   int v;
   Only () { v = 7; }
};
int main ()
{
   Item * a = new Item [3];
   printf ("%d %d %d\n", a [0].v, a [1].v, a [2].v);
   delete [] a;
   Only * b = new Only [2];
   printf ("%d %d\n", b [0].v, b [1].v);
   delete [] b;
   Item * none = nullptr;
   delete [] none;
   return 0;
}
