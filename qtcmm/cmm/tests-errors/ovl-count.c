// error: h (int, int): 1 arguments, expected 2; h (double, double, double): 1 arguments, expected 3
void h (int a, int b) { }
void h (double a, double b, double c) { }
int main () { h (1); return 0; }
