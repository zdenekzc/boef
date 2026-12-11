// error: Incompatible argument 2 of f: parameter s: S <- int
class S { public: S (const char * p) { } };
int f (int a, S s) { return a; }
int main () { return f (1, 2); }
