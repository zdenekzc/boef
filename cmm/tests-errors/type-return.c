// error: Incompatible return value of f: int <- char *
int f () { return "abc"; }
int main () { return f (); }
