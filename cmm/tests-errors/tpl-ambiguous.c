// error: Call of overloaded function template f is ambiguous
/* dve stejne specificke pretizene funkcni sablony (g++: call of overloaded 'f(int, int)' is ambiguous) */
template <class T> int f (T a, int b) { return 1; }
template <class T> int f (int a, T b) { return 2; }
int main () { return f (1, 2); }
