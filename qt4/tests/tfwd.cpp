// an instance of a template that is only declared when it is first named (typedef QPair <int, int>
// TimerInfo; QList <TimerInfo>): one class with QList <QPair <int, int> > of the source;
// try / catch in a source of a library (as with -fno-exceptions); tfwd-cmm.cpp by cmm (test-cmm.sh)
#include "tfwd.h"
#include <stdio.h>
QList<Disp::TimerInfo> Disp::timers () const { QList<TimerInfo> l; l << TimerInfo (1, 2) << TimerInfo (30, 40); return l; }
Disp::TimerInfo Disp::first () const { return TimerInfo (5, 6); }
int main () { Disp d; printf ("%d\n", fwd_test (& d)); return 0; }
