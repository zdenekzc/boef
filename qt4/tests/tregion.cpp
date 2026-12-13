// operators of library classes (region & mask), objects in ? :, a qualified call of the base
// class returning an object, return with a cleanup: tregion-cmm.cpp by cmm (test-cmm.sh)
#include "tregion.h"
#include <stdio.h>
int R4::hint (int h, const QStyleOption * o, const QWidget *, QStyleHintReturn * r) const
{
    if (h < 5) if (QStyleHintReturnMask * m = qstyleoption_cast <QStyleHintReturnMask *> (r)) m->region = QRegion (QRect (15, 25, 10, 10));
    return h;
}
QRegion R4::test (const QRect & rect, int which) { return base (rect, which); }
QRegion R4::base (const QRect & rect, int which) { QRegion r (rect); return r | QRegion (0, 0, 5, 5); }
static void show (const QRegion & r) { QRect b = r.boundingRect (); printf ("%d %d %d %d %d\n", b.x (), b.y (), b.width (), b.height (), (int) r.rects ().size ()); }
int main (int argc, char * * argv)
{
    QApplication app (argc, argv, false);
    R5 r; QRect rc (10, 20, 30, 40);
    for (int w = 1; w < 8; w += 2) show (r.test (rc, w));
    return 0;
}
