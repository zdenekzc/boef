// a static inline function of a header named only by a body read on demand
#include <lazy-static.h>
#include <QString>
#include <stdio.h>
int main ()
{
    Size2 a = { 1.0, 2.0 };
    Size2 b = { 1.0, 2.0005 };
    Size2 c = { 1.5, 2.0 };
    printf ("%d %d\n", a == b ? 1 : 0, a == c ? 1 : 0);
    return 0;
}
