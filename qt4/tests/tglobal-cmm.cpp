#include "tglobal.h"
Q_GLOBAL_STATIC(QMutex, globalMutex)
QMutex * theMutex () { return globalMutex (); }
int test (QBasicAtomicPointer<QMutex> & p, QBasicAtomicInt & n)
{
    int r = 0;
    if (!p) r += 1;
    if (p) r += 2;
    QMutex * m = p;
    if (m != 0) r += 4;
    QMutex * q = 0;
    q = p;
    if (q == m) r += 8;
    int v = n;
    r += v * 100;
    if (!n) r += 16;
    if (n && p) r += 32;
    bool b = ! p;
    if (b) r += 64;
    return r;
}
