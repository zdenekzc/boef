#include <QtCore/qstring.h>
#include <QtCore/qmutex.h>
#include <QtCore/qatomic.h>
QMutex * theMutex ();
int test (QBasicAtomicPointer<QMutex> & p, QBasicAtomicInt & n);
