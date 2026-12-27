// new with two arguments of a class the factory makes: the factory takes only the parent
int main () { Box * a = new Box; Box * b = new Box (a, 2); b->show (); return 0; }
