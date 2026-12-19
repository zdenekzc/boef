// x->ref = 1 with a QAtomicInt: QAtomicInt::operator= (int) calls (void) QBasicAtomicInt::operator=
// (value); - a qualified call of an operator of the base (operator== (int) was called and the
// value was not stored: the shared empty QBrush of Q_GLOBAL_STATIC_WITH_INITIALIZER, the variant
// of QT_NO_THREAD of Qt 4.4.3 copied here, had the count 0 - free(): invalid pointer in ~QPalette)
#include <QAtomicInt>
#include <QColor>
#include <QTransform>
#include <QRect>
#include <stdio.h>
struct BData
{
    QAtomicInt ref;
    Qt::BrushStyle style;
    QColor color;
    QTransform transform;
    QRect sourceRect;
    uint hasTransform : 1;
};
template <typename T>
class GStatic
{
public:
    T * pointer;
    inline GStatic (T * p) : pointer (p) { }
    inline ~GStatic () { pointer = 0; }
};
#define G_STATIC_WITH_INITIALIZER(TYPE, NAME, INITIALIZER) \
    static TYPE *NAME()                                           \
    {                                                             \
        static TYPE this_##NAME;                                  \
        static GStatic<TYPE > global_##NAME(0);             \
        if (!global_##NAME.pointer) {                             \
            TYPE *x = global_##NAME.pointer = &this_##NAME;       \
            INITIALIZER;                                          \
        }                                                         \
        return global_##NAME.pointer;                             \
    }
G_STATIC_WITH_INITIALIZER(BData, nullInstance,
                                 {
                                     x->ref = 1;
                                     x->style = Qt::BrushStyle(0);
                                     x->color = Qt::black;
                                     x->hasTransform = false;
                                 })
int main ()
{
    BData * d = nullInstance ();
    printf ("%d %d\n", (int) d->ref, (int) d->style);
    d->ref.ref ();
    BData * e = nullInstance ();
    printf ("%d %d %d\n", (int) e->ref, (int) (d == e), e->color.alpha ());
    BData local;
    local.ref = 5;
    printf ("%d\n", (int) local.ref);
    return 0;
}
