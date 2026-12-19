// qSwap (* begin, * (begin + 1)) in an instance of qMerge: the type of * (begin + 1) is the result
// of the operators of the iterator (it + n, then *) - it was not known and the call was bound to
// the last explicit specialization, qSwap <QVariant> (symbols qSwap, QVariant::data_ptr without a
// definition)
#include <swap-iter.h>
#include <stdio.h>
int main ()
{
    MList <MIdx> l;
    for (int i = 0; i < 4; i ++) l.items [i] = MIdx (4 - i);
    MIdx t;
    mMerge (l.begin (), l.begin () + 1, l.begin () + 2, t, mLess <MIdx> ());
    printf ("%d %d %d %d\n", l.items [0].n, l.items [1].n, l.items [2].n, l.items [3].n);
    mReverse (l.begin (), l.end ());
    MVar x (1), y (2);
    mSwap (x, y);
    MHolder <MVar> h (x, y);
    h.flip ();
    printf ("%d %d %d %d %d\n", l.items [0].n, l.items [3].n, x.value (), h.a.value (), int (l.end () - l.begin ()));
    return 0;
}
