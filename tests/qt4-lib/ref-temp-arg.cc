// a function of the source with parameters const T & of classes of Qt, called with an object of
// another class that is converted by a constructor (qt_format_text (d->state->font, r, flags, ...)
// of QPainter::drawText: a QRect for a const QRectF &) - the constructor of the temporary is
// called while the arguments are computed; the argument before it, already in its register, was lost
#include <QRect>
#include <QRectF>
#include <QString>
#include <stdio.h>
struct State { int pad; QString font; };
static int format (const QString & fnt, const QRectF & r, int flags, const void * option, const QString & str, QRectF * brect)
{
    if (brect != 0) * brect = r;
    return fnt.length () * 1000 + (int) r.width () * 10 + flags + str.length () * 100 + (option == 0 ? 0 : 5);
}
int main ()
{
    State * state = new State;
    state->font = QString ("Sans");
    QRect r (1, 2, 30, 40);
    QRect * br = & r;
    QRectF bounds;
    QString text ("ab");
    int a = format (state->font, r, 1, 0, text, br ? & bounds : 0);
    int b = format (state->font, QRect (0, 0, 7, 7), 2, 0, text, 0);
    printf ("%d %d %.0f %.0f\n", a, b, bounds.width (), bounds.height ());
    return 0;
}
