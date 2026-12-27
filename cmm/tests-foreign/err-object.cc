// an object of a class found among the symbols: an error (the symbols do not give its size)
class Counter;
extern "C" Counter * make_counter ();
int main () { Counter * c = make_counter (); c->show (); Counter d; d.show (); return 0; }
