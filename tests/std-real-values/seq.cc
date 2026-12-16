// seq.cc - Sequence of an enum (an argument without a constructor and a destructor: new (p) T (x)
// and p->~T () of the instance), a Dictionary named only by new and delete
#include "seq.h"
static Dictionary <string, Sequence <Style> *> * decls = nullptr;
void Out::run ()
{
   styles.add (bold); styles.add (italic); styles.pop ();
   access.add (hidden);
   printf ("%d %d %d %d\n", styles.size (), (int) styles.last (), access.size (), lists.size ());
   styles.clear ();
}
int main ()
{
   Out o; o.run ();
   decls = new Dictionary <string, Sequence <Style> *>;
   Sequence <Style> * s = new Sequence <Style>;
   s->add (bold);
   decls->store ("a", s);
   printf ("%d %d\n", decls->size (), decls->get ("a")->size ());
   delete s;
   delete decls;
   return 0;
}
