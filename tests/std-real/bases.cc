// classes of the compiled source with several bases, and with virtual functions over a base
// that has none (the table pointer first, the base after it): the layout and the pointers to
// the bases of g++ - the classes of the source are classes of C++ as those of headers
// (docs/options-and-classes-plan.md B2, B5)
// cmm-needs: one-class
#include <cstdio>
#include <string>
using namespace std;
struct NV { int x; NV () : x (1) { } };
struct V : NV { int y; V () : y (2) { } virtual int f () { return x + y; } virtual ~V () { } };
struct V2 : V { char c; V2 () : c ('c') { } int f () { return 10 + x + y; } };
struct A { int a; A () : a (3) { } virtual int fa () { return a; } virtual ~A () { } };
struct B { string name; B () : name ("b") { } virtual int fb () { return (int) name.length (); } virtual ~B () { } };
struct C : A, B { int c; C () : c (5) { } int fa () { return 100 + a; } int fb () { return 200 + c; } };
int useA (A * p) { return p->fa (); }
int useB (B * p) { return p->fb (); }
int main ()
{
   V v; V2 w;
   NV * n = & w;
   V * pv = & w;
   printf ("NV %d V %d V2 %d\n", (int) sizeof (NV), (int) sizeof (V), (int) sizeof (V2));
   printf ("%d %d %d %d\n", v.f (), pv->f (), n->x, (int) ((char *) n - (char *) & w));
   C c;
   B * pb = & c;
   A * pa = & c;
   printf ("C %d %d %d %d %s\n", (int) sizeof (C), useA (& c), useB (& c), (int) ((char *) pb - (char *) & c), pb->name.c_str ());
   printf ("%d %d\n", pa->fa (), pb->fb ());
   C * back = static_cast <C *> (pb);
   printf ("%d %d\n", back->c, (int) (back == & c));
   A * heap = new C;
   printf ("%d\n", heap->fa ());
   delete heap;
   return 0;
}
