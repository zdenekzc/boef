// QFlags <E> & of a function that changes the flags (adjustFlags (data.window_flags, q) of qwidget.cpp):
// the address of the variable, not of a temporary; tflags-cmm.cpp by cmm (test-cmm.sh)
#include "tflags.h"
#include <stdio.h>
int main ()
{
    QObject o; FPriv p; p.q = & o;
    p.init (0, 0); printf ("%x %d %d %d\n", (int) p.data.window_flags, (int) p.isWindow (), p.type (), p.data.tail);
    p.init (0, Qt::Dialog); printf ("%x %d %d %d\n", (int) p.data.window_flags, (int) p.isWindow (), p.type (), p.data.tail);
    p.init (& o, Qt::Tool | Qt::FramelessWindowHint); printf ("%x %d %d %d\n", (int) p.data.window_flags, (int) p.isWindow (), p.type (), p.data.tail);
    Qt::WindowFlags f = Qt::Tool; FPriv::adjust (f, & o); printf ("%x\n", (int) f);
    return 0;
}
