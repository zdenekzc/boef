// error: Incompatible types in assignment: A * <- B *
class A { public: int x; };
class B { public: int y; };
int main () { A a; B b; A * pa = &a; B * pb = &b; pa = pb; return 0; }
