// QVector <T> and QVarLengthArray <T> with classes of the source: placement new of
// QVector <T>::realloc and of the constructor of QVarLengthArray for a class with a constructor
// (Field), with members of classes of the library (Entry) and for a struct of C (Pt)
#include <QVector>
#include <QVarLengthArray>
#include <QString>
#include <stdio.h>
struct Pt { int x; int y; };
struct Field { Field () : n (3), s (QLatin1String ("f")) { } Field (int a, const QString & b) : n (a), s (b) { } int n; QString s; };
struct Entry { QString name; int v; };
int main ()
{
    QVector <Field> v;
    v.append (Field (1, QString ("a")));
    v.append (Field (2, QString ("bb")));
    v.resize (4);
    int sum = 0;
    for (int i = 0; i < v.size (); i ++) sum += v [i].n * 10 + v [i].s.length ();
    printf ("%d %d\n", v.size (), sum);

    QVector <Entry> e (3);
    e [1].name = QString ("xyz"); e [1].v = 5;
    e.resize (6);
    printf ("%d %d %d\n", e.size (), e [1].name.length (), e [1].v);

    QVector <Pt> p (2);
    p [0].x = 4; p [1].y = 6;
    p.resize (40);
    printf ("%d %d %d %d\n", p.size (), p [0].x, p [1].y, p [30].x);

    QVarLengthArray <Pt, 8> a (20);
    for (int i = 0; i < 20; i ++) { a [i].x = i; a [i].y = 2 * i; }
    printf ("%d %d\n", a.size (), a [19].x + a [19].y);
    return 0;
}
