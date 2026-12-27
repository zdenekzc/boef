/* bases.cc - a class declared only by its name, with two bases in its library: a method of a
   base is found (the bases come from the type information of the class), the object of the
   second base is not at the start (Sized at 16 in Box) */
class Box;
class Sized;
extern "C" Box * make_box ();
extern "C" void report (const Sized * s);

void wider (Sized * s)
{
   s->resize (9);
}

int main ()
{
   Box * b = make_box ();
   b->show ();
   b->fill (3);
   b->name ("box");       // Named::name, the first base
   b->resize (7);         // Sized::resize, the second base
   b->show ();
   b->hello ();
   b->size ();
   wider (b);             // Box * => Sized *: the pointer is moved to the base
   report (b);
   return 0;
}
