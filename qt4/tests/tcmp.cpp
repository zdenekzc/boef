// an object of a library class compared in a condition (if (d->currentAction == action) with a
// QPointer <QAction> - QMenuBar::initStyleOption): its conversion operator; tcmp-cmm.cpp by cmm (test-cmm.sh)
#include "tcmp.h"
#include <QtGui/qapplication.h>
#include <stdio.h>
int main (int argc, char * * argv)
{
    QCoreApplication app (argc, argv);
    QAction a1 (QLatin1String ("File"), 0), a2 (QLatin1String ("Edit"), 0);
    CmpPriv d; d.itemsDirty = 0; d.popupState = 0; d.closePopupMode = 0; d.keyboardState = 0;
    for (int k = 0; k < 6; k ++)
    {
        QStyleOptionMenuItem o;
        d.currentAction = k == 0 ? 0 : (k % 2 ? &a1 : &a2);
        d.popupState = k >= 3; d.closePopupMode = k == 5;
        a1.setEnabled (k != 4);
        int r = cmp_init (&o, &a1, &d, k != 2, k == 1, QRect (1, 2, 30 + k, 40));
        printf ("%x ", cmp_bits (&o, &a1, &d, k != 2, k == 1, QRect ()));
        printf ("%x %d %d %d %s %d\n", r, o.menuRect.width (), (int) o.menuItemType, (int) o.checkType, o.text.toLatin1 ().constData (), (int) o.palette.currentColorGroup ());
    }
    QVBoxLayout outer; QHBoxLayout * in = new QHBoxLayout; outer.addLayout (in);
    printf ("%d\n", cmp_layout (&outer, in));
    return 0;
}
