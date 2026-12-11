/* rangefor_ref.cpp - vzor pro rangefor.c (g++; s.reserve: bez prealokace vektoru). Puvodne: kopie prvku v for (T x : seq) a prvky kontejneru s destruktorem:
   kopie se rusi v kazde iteraci, prvky pri zniceni kontejneru od prvniho (jako g++).
   Vzor: rangefor_ref.cpp (g++). */

#include <stdio.h>
#include <vector>
using namespace std;

class Res
{
   public:
      int id;
      Res () { id = 0; }
      ~Res () { printf ("dtor %d\n", id); }
};

int main ()
{
   vector <Res> s;
   s.reserve (2);
   Res a;
   a.id = 1;
   s.push_back (a);
   a.id = 2;
   s.push_back (a);
   for (Res x : s)
      printf ("item %d\n", x.id);
   printf ("end\n");
   return 0;
}
