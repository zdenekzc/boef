// static variables of a header with a value in braces
#include <static-union.h>
#include <QString>
#include <stdio.h>
int main ()
{
    printf ("%g %d %d\n", two_value (), pair_value.a, pair_value.b);
    return 0;
}
