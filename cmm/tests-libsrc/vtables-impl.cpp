// the "library" of vtables.cc, compiled by g++
#include <stdio.h>
#include "vtables.h"

Shape::Shape () : w (0) { }
Shape::~Shape () { printf ("~Shape\n"); }
int Shape::area () const { return -1; }
Named::~Named () { printf ("~Named\n"); }
int Named::id () const { return -2; }
Text::Text (const char * t) : s (t) { }
Text::~Text () { printf ("~Text %s\n", s); }

int run (Shape * s)
{
   printf ("%s: area %d\n", s->name (), s->area ());
   Named * n = dynamic_cast <Named *> (s);      // (to the second base)
   Marker * m = dynamic_cast <Marker *> (s);    // (to a base without a key function)
   Label * l = dynamic_cast <Label *> (s);
   int r = n->id () + m->mark ();
   printf ("id %d, mark %d, label %s\n", n->id (), m->mark (), l != nullptr ? l->text.s : "no");
   delete n;                                     // (thunk of the deleting destructor)
   return r;
}
