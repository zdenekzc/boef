#include <QtCore/qobject.h>
#include <QtCore/qpointer.h>
#include <QtCore/qtimer.h>
#include <QtCore/qsize.h>
class Late
{
public:
    int v;
    QPointer<QObject> target;
    // the default values name members declared later in the class (qwidget_p.h)
    int paint (int base, int flags = DrawAsRoot) const;
    int draw (int base, int flags = DrawAsRoot | DrawRecursive, int extra = Step * 2) const;
    enum DrawFlags { DrawAsRoot = 0x01, DrawRecursive = 0x08 };
    static const int Step = 50;
    int run () const;
    int sync ();
    int interval () const;
private:
    friend int late_sync (Late *);
    friend int late_sync (QSize, Late *);
    friend int late_sync (QSize, Late *, bool);
};
