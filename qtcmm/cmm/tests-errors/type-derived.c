// error: Incompatible types in assignment: D * <- A *
class A { public: int x; };
class D : public A { public: int y; };
int main () { D d; A * pa = &d; D * pd = &d; pd = pa; return 0; }
