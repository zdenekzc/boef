// int (x) as the first value of a list of initial values (PaperSize p = { Q_MM (w), Q_MM (h) };
// of qpdf.cpp)
#include <QSizeF>
#include <stdio.h>
#define Q_MM(n) int ((n * 720 + 127) / 254)
struct PaperSize { int width, height; };
struct Outer { struct Paper { int w, h; }; static Paper size (const QSizeF & s); };
Outer::Paper Outer::size (const QSizeF & s)
{
    Paper p = { Q_MM (s.width ()), Q_MM (s.height ()) };
    return p;
}
int main ()
{
    QSizeF s (210, 297);
    PaperSize p = { Q_MM (s.width ()), Q_MM (s.height ()) };
    int a [2] = { int (s.width ()), int (2.5) };
    Outer::Paper q = Outer::size (s);
    printf ("%d %d %d %d %d %d\n", p.width, p.height, a [0], a [1], q.w, q.h);
    return 0;
}
