// members declared together (int alloc, begin, end;), a bit field and an array member:
// offsets and pointer arithmetic (QListData::Data); tfields-cmm.cpp by cmm (test-cmm.sh)
#include "tfields.h"
#include <stdio.h>
#include <stdlib.h>
long off (U1 * p);
int main ()
{
    D1 x; x.d = (D1::Data *) calloc (1, 400); x.d->begin = 2; x.d->end = 5;
    for (int i = 0; i < 20; i ++) x.d->array [i] = (void *) (long) (100 + i);
    void * * a = x.append (); void * * b = x.at (1);
    printf ("%d %d %d %d ", (int) (a - x.d->array), (int) (b - x.d->array), x.d->end, x.index (b));
    x.move (4); printf ("%ld %ld %d\n", (long) x.d->array [4], (long) x.d->array [7], (int) sizeof (D1::Data));
    D2 y; y.a = 1; y.acts [0] = 0; y.acts [1] = 0; y.acts [2] = 0; y.tail = 77;
    printf ("%d %ld\n", y.last (), y.size ());
    U1 u; U1::Shared sh; sh.ref = 3; u.shared = &sh; u.data.i = 0; u.set (4);
    printf ("%ld %d %d %d %ld\n", u.get (), u.data.argb.g, u.simple.window, u.kind, off (&u));
    printf ("%d\n", tf_pick (1, 2, 3, 4, 5));
    return 0;
}
