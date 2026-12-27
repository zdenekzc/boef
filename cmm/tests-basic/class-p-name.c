// a class whose name starts with P (the code of a class in the check of types is its name, P is a
// pointer in the codes): an object of a derived class for a reference to the base
#include <stdio.h>
struct PlainBase { int k; PlainBase (int a) { k = a; } };
struct Pd : public PlainBase { Pd (int a) : PlainBase (a + 1) { } };
static void showp (const PlainBase & a) { printf ("%d\n", a.k); }
void g () { showp (Pd (1)); Pd d (7); showp (d); }
int main () { g (); showp (Pd (9)); return 0; }
