// error: Call of overloaded function g is ambiguous
void g (long x) { }
void g (short x) { }
int main () { g (1); return 0; }
