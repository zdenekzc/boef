// error: Address of overloaded function f
#include <stdio.h>
void f (int x) { }
void f (const char * s) { }
int main () { printf ("%p\n", (void *) f); return 0; }
