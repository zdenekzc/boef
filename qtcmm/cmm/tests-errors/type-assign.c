// error: Incompatible types in assignment: int * <- double *
int main () { int a = 1; double d = 2; int * p = &a; double * q = &d; p = q; return 0; }
