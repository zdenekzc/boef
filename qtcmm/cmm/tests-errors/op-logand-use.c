// error: No operator && for class B
class B { public: bool v; B (bool a) : v (a) { } };
int main () { B a (true); B b (false); return a && b ? 1 : 0; }
