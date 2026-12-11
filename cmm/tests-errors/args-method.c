// error: Too few arguments in call of set: 0, expected 1
class A { public: int k; void set (int v) { k = v; } };
int main () { A a; a.set (); return 0; }
