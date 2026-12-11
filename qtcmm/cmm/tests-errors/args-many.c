// error: Too many arguments in call of f: 3, expected 2
int f (int a, int b = 0) { return a + b; }
int main () { return f (1, 2, 3); }
