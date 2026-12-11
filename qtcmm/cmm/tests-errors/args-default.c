// error: Too few arguments in call of g: 0, expected at least 1
int g (int a, int b = 2, int c = 3) { return a + b + c; }
int main () { return g (); }
