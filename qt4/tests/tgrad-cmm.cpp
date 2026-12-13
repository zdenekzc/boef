#include "tgrad.h"
QGradientStops gs_make (int k)
{
    QGradientStops tmp;
    tmp << QGradientStop(0, Qt::black) << QGradientStop(1, Qt::white);
    double n = 0.25; QColor c (10, 20, 30);
    tmp << QPair<qreal, QColor>(n, c);
    tmp << QGradientStop(k, QColor (1, 2, 3));
    tmp << QGradientStop(0.5, c) << QGradientStop(n * 3, Qt::red);
    return tmp;
}
