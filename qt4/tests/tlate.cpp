// default values of parameters that name members declared later in the class, friend functions
// with overloads called from a method, qobject_cast of a QPointer; tlate-cmm.cpp by cmm (test-cmm.sh)
#include "tlate.h"
#include <stdio.h>
int late_sync (Late * w) { return w->v; }
int late_sync (QSize s, Late * w) { return s.width () * 100 + w->v * 10; }
int late_sync (QSize s, Late * w, bool b) { return s.height () * 10000 + (b ? 100000 : 0); }
int main ()
{
    Late l; l.v = 7;
    printf ("%d\n", l.run ());
    printf ("%d\n", l.sync ());
    QTimer timer; timer.setInterval (250); QObject other;
    l.target = & timer; printf ("%d ", l.interval ());
    l.target = & other; printf ("%d ", l.interval ());
    l.target = 0; printf ("%d\n", l.interval ());
    return 0;
}
