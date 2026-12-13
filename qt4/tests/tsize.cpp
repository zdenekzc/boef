#include <QtCore/QSize>
#include <QtCore/QPoint>
#include <QtCore/QDataStream>
#include <QtCore/QByteArray>
#include <stdio.h>

int main ()
{
    QSize a (100, 50);
    a.transpose ();
    printf ("transpose %d %d\n", a.width (), a.height ());
    QSize b (100, 50);
    b.scale (QSize (40, 40), Qt::KeepAspectRatio);
    printf ("keep %d %d\n", b.width (), b.height ());
    QSize c (100, 50);
    c.scale (QSize (40, 40), Qt::KeepAspectRatioByExpanding);
    printf ("expand %d %d\n", c.width (), c.height ());
    QSize d (100, 50);
    d.scale (QSize (40, 30), Qt::IgnoreAspectRatio);
    printf ("ignore %d %d\n", d.width (), d.height ());
    QSizeF f (10.5, 4.0);
    f.transpose ();
    f.scale (QSizeF (2.0, 2.0), Qt::KeepAspectRatio);
    printf ("float %.3f %.3f\n", f.width (), f.height ());

    QByteArray buffer;
    QDataStream out (&buffer, QIODevice::WriteOnly);
    out << QSize (7, 9) << QSizeF (1.5, 2.5) << QPoint (3, -4) << QPointF (0.25, 8.0);
    printf ("bytes %d\n", buffer.size ());
    QDataStream in (&buffer, QIODevice::ReadOnly);
    QSize s; QSizeF sf; QPoint p; QPointF pf;
    in >> s >> sf >> p >> pf;
    printf ("read %d %d %.2f %.2f %d %d %.2f %.2f\n", s.width (), s.height (), sf.width (), sf.height (), p.x (), p.y (), pf.x (), pf.y ());
    printf ("manhattan %d\n", QPoint (3, -4).manhattanLength ());
    return 0;
}
