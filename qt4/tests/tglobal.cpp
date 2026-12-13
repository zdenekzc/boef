// Q_GLOBAL_STATIC and objects of library classes as conditions and values (operator !,
// conversion operators of QBasicAtomicPointer <T>, QBasicAtomicInt): tglobal-cmm.cpp by cmm
#include "tglobal.h"
#include <stdio.h>
int main ()
{
    QMutex * a = theMutex ();
    QMutex * b = theMutex ();
    printf ("same %d locked %d\n", (int) (a == b && a != 0), (int) a->tryLock ());
    a->unlock ();
    QBasicAtomicPointer<QMutex> p = Q_BASIC_ATOMIC_INITIALIZER (0);
    QBasicAtomicInt n = Q_BASIC_ATOMIC_INITIALIZER (3);
    printf ("%d", test (p, n));
    p = a;
    printf (" %d", test (p, n));
    n = 0;
    printf (" %d\n", test (p, n));
    return 0;
}
