// an argument is left out: the symbols do not give default values, the function is not used
// (decided by the user on 2026-12-25) - an error of the compiler, no value is invented
class Counter;
extern "C" Counter * make_counter ();
int main () { Counter * c = make_counter (); c->name (); c->show (); return 0; }
