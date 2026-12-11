// error: Object of class F is not a function
class F { public: int k; };
int main () { F f; f.k = 1; return f (2); }
