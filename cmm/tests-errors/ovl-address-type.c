// error: No variant of overloaded function f matches the target type
void f (int x) { }
void f (const char * s) { }
int main () { void (* p) (double) = f; return 0; }
