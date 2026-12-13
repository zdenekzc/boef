// an atomic pointer indexed (types [n] with a QBasicAtomicPointer <int>: the index belongs to the pointer),
// compared and set, a list of byte arrays (queued connections of qobject.cpp); tconn-cmm.cpp by cmm (test-cmm.sh)
#include "tconn.h"
#include <stdio.h>
int main ()
{
    QList<QByteArray> names; names << QByteArray ("int") << QByteArray ("char*") << QByteArray ("QString");
    int * t = conn_types (names);
    printf ("%d %d %d %d\n", t [0], t [1], t [2], t [3]);
    Conn c = { 0, 1, 2, { 0 } };
    printf ("%d ", (int) conn_set (c, t)); printf ("%d ", (int) (c.argumentTypes == t)); printf ("%d\n", (int) conn_set (c, 0));
    void * argv [4] = { 0, (void *) 100, (void *) 200, (void *) 300 };
    int ot [4]; long oa [4];
    long cs = conn_sum (c, argv, ot, oa);
    printf ("%ld %d %d %d %ld %ld\n", cs, ot [1], ot [2], ot [3], oa [1], oa [3]);
    Conn d = { 0, 1, 2, { 0 } };
    printf ("%d %d\n", (int) conn_set (d, 0), (int) (d.argumentTypes != 0));
    return 0;
}
