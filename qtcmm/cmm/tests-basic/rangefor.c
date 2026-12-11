/* rangefor.c - kopie prvku v for (T x : seq) a prvky kontejneru s destruktorem:
   kopie se rusi v kazde iteraci, prvky pri zniceni kontejneru od prvniho (jako g++).
   Vzor: rangefor_ref.cpp (g++). */

#include <stdio.h>

class Res
{
   public:
      int id;
      Res () { id = 0; }
      ~Res () { printf ("dtor %d\n", id); }
};

int main ()
{
   Sequence <Res> s;
   Res a;
   a.id = 1;
   s.add (a);
   a.id = 2;
   s.add (a);
   for (Res x : s)
      printf ("item %d\n", x.id);
   printf ("end\n");
   return 0;
}
