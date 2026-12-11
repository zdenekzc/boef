// error: Call of overloaded function h is ambiguous
void h (int x, double y) { }
void h (double x, int y) { }
int main () { h (1, 1); return 0; }
