// QMap with a key QPair <int, int>: key1 < key2 of qMapLessThanKey <QPair <int, int> > in
// QMap <Key, T>::mutableFindNode is the operator template of qpair.h (QGridLayoutEngine:
// QMap <QPair <int, int>, QGridLayoutMultiCellData> - the method was left to the library)
#include <QMap>
#include <QPair>
#include <stdio.h>
int main ()
{
    QMap <QPair <int, int>, int> m;
    m [qMakePair (2, 1)] = 21;
    m [qMakePair (1, 5)] = 15;
    m [qMakePair (1, 2)] = 12;
    m [qMakePair (2, 1)] += 100;
    QMap <QPair <int, int>, int>::const_iterator it = m.constBegin ();
    for ( ; it != m.constEnd (); ++ it) printf ("%d %d: %d\n", it.key ().first, it.key ().second, it.value ());
    printf ("%d %d %d\n", m.size (), m.value (qMakePair (1, 5)), (int) m.contains (qMakePair (3, 3)));
    return 0;
}
