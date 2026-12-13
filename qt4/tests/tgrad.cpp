// values for const double & (a whole number, an int variable, a literal: temporaries) and an enum
// value for a const QColor & - QGradientStop (0, Qt::black) of qbrush.cpp; tgrad-cmm.cpp by cmm (test-cmm.sh)
#include "tgrad.h"
#include <stdio.h>
int main ()
{
    QGradientStops s = gs_make (3);
    for (int i = 0; i < s.size (); i ++) printf ("%g %d %d %d\n", s.at (i).first, s.at (i).second.red (), s.at (i).second.green (), s.at (i).second.blue ());
    return 0;
}
