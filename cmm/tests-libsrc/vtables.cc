// source compiled by cmm --lib-headers: the classes of the header whose key functions are
// defined here get their virtual tables, type information and thunks from cmm; a class without
// a key function (Marker) weak ones; the implicit destructor of Label is made by cmm too

#include <stdio.h>
#include "vtables.h"

Rect::Rect (int a, int b) { w = a; h = b; n = 7; }
Rect::~Rect () { printf ("~Rect %d\n", w * h); }
int Rect::area () const { return w * h; }
const char * Rect::name () const { return "rect"; }
int Rect::id () const { return 100 + n; }
int Rect::mark () const { return 42; }

Label::Label () : Rect (2, 3), text ("label") { }
int Label::area () const { return 1000 + Rect::area (); }

int main ()
{
   Shape * a = new Rect (4, 5);
   Shape * b = new Label ();
   int r = run (a) + run (b);
   Rect * c = new Rect (1, 1);
   Marker * m = dynamic_cast <Marker *> (c);
   printf ("mark %d\n", m != nullptr ? m->mark () : -1);
   printf ("result %d\n", r);
   return 0;
}
