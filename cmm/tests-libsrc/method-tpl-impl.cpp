#include <stdio.h>
#include "method-tpl.h"
Col::Col () { r = 0; }
Col::Col (const Col & c) { r = c.r; }
Col::Col (int v) { r = v; }
Col::~Col () { }
Col & Col::operator = (const Col & c) { r = c.r; return * this; }
int Col::red () const { return r; }
Col Var::plain () const { return Col (100); }
int test (Var v);
int main () { Var v; v.k = 7; v.tail = 1000; printf ("%d\n", test (v)); return 0; }
