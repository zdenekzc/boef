// error: No operator -> for class F
class F { public: int k; };
int main () { F f; f.k = 1; return f->k; }
