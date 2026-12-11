// error: Incompatible initialization of b: B <- A
class A { public: int x; };
class B { public: int y; };
int main () { A a; B b = a; return 0; }
