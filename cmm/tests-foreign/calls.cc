/* calls.cc - a class declared only by its name: its methods are found among the symbols of the
   library that is linked (cmm.bin --load libforeign.so --basic), each called as a procedure */
class Counter;
extern "C" Counter * make_counter ();

void twice (Counter & r)
{
   r.add (1);
   r.add (1);
}

int main ()
{
   Counter * c = make_counter ();
   c->add (3);                 // two functions add among the symbols: chosen by the arguments
   c->add (2, 10);
   c->show ();
   c->name ("total");
   twice (* c);
   c->show ();
   for (int i = 0; i < 3; i ++, c->add (i)) c->add (10), c->show ();
   if (c != nullptr) c->show ();
   Counter::banner ("done");   // asked for as Class::f: a static function
   return 0;
}
