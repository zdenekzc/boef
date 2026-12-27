// globals.cc - global variables whose constructor is the implicit one: a structure of a header
// with values written at its members and members of classes (std::string, Sequence), and
// instances of Dictionary that only the global variables name (the constructor and the
// destructor of the instance are needed for the variable alone); the same values in classes
// of the source itself, with the implicit constructor and with a declared one
#include "globals.h"

struct Item { int id; };

struct Local { bool on = true; string name = "local"; int n = 5; };
struct Made { string name = "made"; string other; int n = 6; Made () : other ("o") { } Made (int k) : name ("given"), n (k) { } };
Local global_local;

Switches sw;
Dictionary <Item *, Sequence <string> *> bodies;
Dictionary <Item *, bool> marks;
Dictionary <Local *, int> only_defined;   // (no function names it: the constructor and the destructor are needed all the same)

int main ()
{
   printf ("%d [%s] %d %d %s %d\n", (int) sw.time, sw.lang.c_str (), sw.includes.size (), (int) sw.check, sw.load.c_str (), sw.level);
   sw.includes.add ("a.h");
   sw.lang = "c++";
   printf ("[%s] %d\n", sw.lang.c_str (), sw.includes.size ());
   Item a;
   a.id = 1;
   printf ("%d %d\n", (int) bodies.contains (& a), (int) marks.contains (& a));
   Sequence <string> * list = new Sequence <string>;
   list->add ("x");
   bodies.store (& a, list);
   marks.store (& a, true);
   printf ("%d %d %d\n", (int) bodies.contains (& a), bodies.get (& a)->size (), (int) marks.get (& a));
   delete list;
   Local l;
   Made m, k (9);
   printf ("%d %s %d | %s %d | %s %s %d | %s %s %d\n", (int) l.on, l.name.c_str (), l.n, global_local.name.c_str (), global_local.n,
           m.name.c_str (), m.other.c_str (), m.n, k.name.c_str (), k.other.c_str (), k.n);
   return 0;
}
