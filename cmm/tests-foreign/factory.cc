/* factory.cc - classes the program does not declare at all: the library has a factory
   (cm_factory_...). Box is made by it - new Box, new Box (parent) - and used through pointers;
   Session has a size and a constructor from the factory, so it is an object of the program;
   delete of an object of such a class */
#include <stdio.h>

int main ()
{
   int n = 5;
   Session s (n, "first");
   s.list ();
   Box * a = new Box;
   a->fill (4);
   a->resize (2);
   a->show ();
   Box * b = new Box (a);
   b->show ();
   a->name ("first box");
   Sized * z = b;         // the second base of Box
   delete z;              // the destructor of the class of the object itself (Box), from its virtual table
   delete a;
   printf ("n = %d, run = %d\n", n, Session::run ());
   return 0;
}
