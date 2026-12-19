// two functions of the source with the same name, the literal 0 for a pointer to a class of a
// header; a parameter without a name before parameters on the stack (qt_format_text of qpainter.cpp)
#include <QString>
#include <QRectF>
#include <QFont>
#include <QTextOption>
#include <stdio.h>
void fmt (const QFont & font, const QRectF & r, int tf, const QTextOption * option, const QString & str, QRectF * brect,
          int tabstops, int * tabarray, int tabarraylen, void * painter);
void fmt (const QFont & fnt, const QRectF & r, int tf, const QString & str, QRectF * brect,
          int tabstops, int * ta, int tabarraylen, void * painter)
{
    fmt (fnt, r, tf, 0, str, brect, tabstops, ta, tabarraylen, painter);
}
void fmt (const QFont & fnt, const QRectF & r, int tf, const QTextOption * option, const QString & str, QRectF * brect,
          int tabstops, int *, int tabarraylen, void * painter)
{
    printf ("%d %d %d %d\n", tf, option == 0 ? 1 : 0, str.length (), tabarraylen);
    if (brect) * brect = r;
}
int main ()
{
    QRectF b;
    QFont * f = 0;
    fmt (* f, QRectF (1, 2, 3, 4), 5, QString::fromLatin1 ("abc"), & b, 0, 0, 7, 0);
    printf ("%d\n", (int) b.width ());
    return 0;
}
