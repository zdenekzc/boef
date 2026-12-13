#include "tlate.h"
int Late::paint (int base, int flags) const { return base + flags; }
int Late::draw (int base, int flags, int extra) const { return base + flags * 10 + extra * 1000; }
int Late::run () const { return paint (100) + draw (0) + draw (1, DrawRecursive) + paint (2, 4); }
int Late::sync ()
{
    int r = 0;
    if (v > 0) {
        extern int late_sync (Late * w);
        r = late_sync (this);
    }
    return r + late_sync (QSize (3, 4), this) + late_sync (QSize (5, 6), this, true);
}
// qobject_cast with an object that converts to a pointer (a QPointer <QObject>)
int Late::interval () const
{
    QTimer * t = qobject_cast<QTimer *>(target);
    return t ? t->interval () : -1;
}
