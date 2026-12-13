#include <QtGui/qstyleoption.h>
#include <QtGui/qaction.h>
#include <QtGui/qstyle.h>
#include <QtCore/qpointer.h>
#include <QtGui/qlayout.h>
#include <QtGui/qboxlayout.h>
struct CmpPriv { QPointer<QAction> currentAction; uint itemsDirty : 1; uint popupState : 1; uint closePopupMode : 1; uint keyboardState : 1; };
int cmp_init (QStyleOptionMenuItem * option, const QAction * action, const CmpPriv * d, bool enabled, bool focus, const QRect & r);
int cmp_bits (QStyleOptionMenuItem * option, const QAction * action, const CmpPriv * d, bool enabled, bool focus, const QRect & r);
int cmp_layout (QLayout * l, QLayout * inner);
