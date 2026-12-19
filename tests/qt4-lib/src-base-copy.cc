// the implicit copy constructor of a class of the source with a base of a library (struct
// QStyleSheetBackgroundData : public QSharedData of qstylesheetstyle.cpp, copied by
// QSharedDataPointer::detach)
#include <QSharedData>
#include <QString>
#include <stdio.h>
struct Back : public QSharedData
{
    Back (const QString & n, int w) : name (n), width (w) { }
    QString name;
    int width;
};
struct Plain : public Back
{
    Plain (int w) : Back (QString::fromLatin1 ("plain"), w), extra (w * 2) { }
    int extra;
};
int main ()
{
    QSharedDataPointer <Back> p (new Back (QString::fromLatin1 ("abc"), 3));
    QSharedDataPointer <Back> q = p;
    q->width = 4;   // detach: a copy of Back
    Plain a (5);
    Plain b (a);
    printf ("%d %d %d %d %d %d\n", p->name.length (), p->width, q->name.length (), q->width,
            b.name.length (), b.extra);
    return 0;
}
