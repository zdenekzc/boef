// T (x) and T v = x; with an object of a class that has operator T () (QPainterPath::Element
// for QPointF), T x (y); with an object y of another class (QChar status (zero); with a
// QLatin1Char: the argument was read as a parameter without a name)
#include <QPointF>
#include <QPoint>
#include <QRect>
#include <QString>
#include <QChar>
#include <stdio.h>
#include <conv-object.h>
struct Data { int a; QRect wrect; };
static Data dd;
static Data * data_of (int) { return & dd; }
static const El & at (El * e, int i) { return e [i]; }
int main ()
{
    El e [2]; e [0].x = 1.5; e [0].y = 2; e [1].x = 4; e [1].y = 8.25;
    int i = 0;
    QPointF a = at (e, i);
    QPointF b = at (e, ++ i);
    QPointF c = QPointF (at (e, 0)) + b;
    printf ("%g %g %g %g\n", a.x (), b.y (), c.x (), c.y ());
    dd.wrect = QRect (3, 4, 10, 20);
    QPoint w = data_of (1)->wrect.topLeft ();
    printf ("%d %d\n", w.x (), w.y ());
    const QLatin1Char zero (48);
    QChar status (zero);
    QLatin1String ls ("ab");
    QString s (ls);
    printf ("%d %d\n", (int) status.unicode (), s.length ());
    return 0;
}
