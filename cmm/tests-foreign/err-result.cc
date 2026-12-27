// the result of a function found among the symbols is used: an error (the symbols do not give its type)
class Counter;
extern "C" Counter * make_counter ();
void use (Counter & r) { r.add (1); r.show (); }
int main () { Counter * c = make_counter (); use (* c); int v = c->value (); return v; }
