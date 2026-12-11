// error: Incompatible types in assignment: int <- int *
int main () { int a = 1; int * p = &a; a = p; return 0; }
