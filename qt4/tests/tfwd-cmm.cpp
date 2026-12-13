#include "tfwd.h"
static int MARK = 0;
int fwd_mark (int * p) { try { if (p != &MARK) return 1; } catch (...) { throw; } return 0; }
int fwd_test (Disp * d)
{
    QList<QPair<int, int> > t = d->timers ();
    int sum = 0;
    for (int i = 0; i < t.size (); i ++) { const QPair<int, int> & p = t.at (i); sum += p.first + p.second; }
    QPair<int, int> f = d->first ();
    return sum + f.second * 1000 + fwd_mark (&MARK) * 100000 + fwd_mark (&sum) * 1000000;
}
