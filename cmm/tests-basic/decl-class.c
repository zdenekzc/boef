/* decl-class.c - a class with a body after the specifiers of a declaration (comp.cc decl_class):
   static const union { ... } x = { ... }; (qnumeric_p.h of Qt 4), also in a function */
#include <stdio.h>
static const union { unsigned char c[8]; double d; } inf_bytes = { { 0, 0, 0, 0, 0, 0, 0xf0, 0x7f } };
int g ();
int main () { printf ("%d %d\n", inf_bytes.d > 1e300, g ()); return 0; }
struct K { static int f () { static const struct { int a; int b; } t [2] = { { 1, 2 }, { 3, 4 } }; const union { int i; char c [4]; } u = { 65 }; return t [1].b + u.c [0]; } };
int g () { return K::f (); }
