// static data members defined in a header included by the source
#include <member-table.h>
#include <QString>
#include <stdio.h>
int main ()
{
    printf ("%d %d %s %d\n", Table3::lhs [0], Table3::lhs [2], Table3::spell [1], Table3::count);
    return 0;
}
