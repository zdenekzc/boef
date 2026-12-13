// source compiled by cmm --lib-headers: a method template of a class of a header
// (v.value <Col> (): an instance compiled here), default values from the prototype of a header,
// an array member with a constant dimension (layout of Var: tail)
#include "method-tpl.h"

int scale (int a, int b, int c) { return a * b + c; }

int test (Var v)
{
   Col c1 = v.plain ();
   Col color = v.value <Col> ();
   int n = v.value <int> ();
   return color.red () + c1.red () + n + scale (2) + scale (2, 5) + v.tail;
}
