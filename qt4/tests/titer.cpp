// operators ->, unary *, ++ of library classes: QPointer <T>, iterators of QList <T> as
// local objects; titer-cmm.cpp by cmm (test-cmm.sh)
#include "titer.h"
#include <stdio.h>
int main (int argc, char * * argv)
{
    QApplication app (argc, argv, false);
    Holder h;
    QAction act (0); act.setCheckable (true); act.setChecked (true);
    h.action = &act;
    Rec a; a.r2 = 5; a.name = QString::fromLatin1 ("abc"); Rec b; b.r2 = 7; b.name = QString::fromLatin1 ("de");
    h.recs << a << b << a;
    h.nums << 1 << 2 << 3;
    printf ("%d %d %d ", h.test (5), h.test (7), h.walk ());
    printf ("%d %d\n", h.nums.at (0), h.walk ());
    return 0;
}
