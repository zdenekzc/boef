// tbyval-cmm.cpp by cmm (test-cmm.sh)
#include "tbyval.h"
#include <stdio.h>
int bv_gxx (QString s) { s += QLatin1String ("zz"); return s.size (); }
int main ()
{
    QString a = QLatin1String ("abc");
    printf ("%d\n", bv_test (a));
    printf ("%d %d %d %d\n", bv_cmm (a, 1), bv_cmm (a, 3), bv_cmm (a + a, 2), a.size ());
    return 0;
}
