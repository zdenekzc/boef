// HUGE_VAL, INFINITY, NAN of <math.h> of glibc: __builtin_huge_val (), __builtin_inff (), __builtin_nanf ("")
// are constants, also in the value of a global variable (qvalidator.cpp, qpainterpath.cpp)
#include <stdio.h>
#include <math.h>
static const double big = HUGE_VAL;
int main ()
{
    double h = HUGE_VAL;
    float f = INFINITY;
    double n = NAN;
    printf ("%d %d %d %d %g\n", isinf (h), isinf (f), isnan (n), h > 1e300, big);
    return 0;
}
