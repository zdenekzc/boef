// global-const.cc - global values: the address of an element of an array, a table of constants
// made by static_cast, real constants (qreal (x), pi / qreal (2.0), a float constant)
#include <QString>
#include <stdio.h>
struct Range { ushort min; ushort max; };
typedef const Range * RangeIter;
static const Range g_begin [] = { {1, 2}, {3, 4}, {5, 6} };
static const RangeIter g_end = g_begin + sizeof (g_begin) / sizeof (Range);
enum NameChar { NameBeginning, NameNotBeginning, NotName };
static const char NotN = static_cast <char> (NotName);
static const char Begi = static_cast <char> (NameBeginning);
static const char table [4] = { NotN, Begi, NotN, NotN };
static const qreal pi = qreal (3.14159265359);
static const qreal halfPi = pi / qreal (2.0);
static const float small = 0.1f;
static const double viaFloat = small;
int main ()
{
    int n = 0; for (RangeIter it = g_begin; it != g_end; ++ it) n += it->max;
    printf ("%d %d %d %.6f %.6f %.12f\n", n, (int) table [0], (int) table [1], pi, halfPi, viaFloat);
    return 0;
}
