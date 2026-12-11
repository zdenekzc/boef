// error: f (int): argument 1: int <- A; f (double): argument 1: double <- A
class A { public: int k; };
void f (int x) { }
void f (double x) { }
int main () { A a; f (a); return 0; }
