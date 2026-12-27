// a method that is not among the symbols either
class Counter;
extern "C" Counter * make_counter ();
int main () { Counter * c = make_counter (); c->nothing (1); return 0; }
