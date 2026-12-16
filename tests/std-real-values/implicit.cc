// implicit.cc - classes of the source over a class of a header (implicit.h) WITHOUT a constructor:
// the implicit one sets the table of virtual methods (new T, local, member, global objects)
#include "implicit.h"
class CS : public Sizes
{
public:
   bool size_of (int e, long long & v) override { v = e * 2; return true; }
};
class CW : public CS
{
public:
   bool wide () override { return true; }
};
struct Holder { CS first; CW second; int n; };
static CW global;
static int ask (Sizes * s) { long long v = 0; s->size_of (3, v); return (int) v + (s->wide () ? 100 : 0); }
int main ()
{
   CS local;
   CW local2;
   Holder h;
   Holder * p = new Holder;
   Sizes * q = new CW;
   printf ("%d %d %d %d %d %d %d %d\n", ask (& local), ask (& local2), ask (& h.first), ask (& h.second),
           ask (& p->first), ask (& p->second), ask (q), ask (& global));
   delete p;
   return 0;
}
