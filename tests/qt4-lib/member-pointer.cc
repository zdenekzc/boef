// pointers to data members (int T::* pm, x .* pm), operator () of a class template of the source,
// operators of a library base class for a class of the source, (const T &) x with an object
// (qgridlayout.cpp, qformlayout.cpp, qurl.cpp, qtextlayout.cpp of Qt 4.4.3)
#include <QVector>
#include <QString>
#include <QStringList>
#include <QPointF>
#include <QPoint>
#include <stdio.h>
struct LS { int a; int b; int spacing; };
template <typename T, int N> class Matrix {
public:
    Matrix () { }
    const T & operator() (int r, int c) const { return m [r * N + c]; }
    T & operator() (int r, int c) { return m [r * N + c]; }
    void addRow (const T & v) { for (int i = 0; i < N; i ++) m.append (v); }
    QVector <T> m;
};
class WL : public QStringList {
public:
    inline WL () { * this << QLatin1String ("ac") << QLatin1String ("at") << QLatin1String ("br"); }
};
static int len (const QString & s) { return s.length (); }
int main ()
{
    QVector <LS> v (3);
    for (int i = 0; i < 3; i ++) { v [i].a = i + 1; v [i].b = 10 * (i + 1); v [i].spacing = 100; }
    int LS::* size = & LS::b;
    int h = 0;
    for (int r = 0; r < 3; r ++) h += v.at (r).*size + v.at (r).spacing;
    size = & LS::a;
    for (int r = 0; r < 3; r ++) h += v.at (r).*size;
    printf ("%d\n", h);

    Matrix <int, 2> mx;
    mx.addRow (5); mx.addRow (7);
    mx (1, 1) = 9;
    int label = mx (0, 0), field = mx (1, 1);
    printf ("%d %d\n", label, field);

    WL w;
    printf ("%d\n", w.size ());

    QString text;
    printf ("%d\n", len (text.isNull () ? (const QString &) QString::fromLatin1 ("abc") : text));

    QPoint p (3, 4);
    QPointF f = p;
    QPointF g = QPointF (p) + QPointF (0.5, 0.5);
    printf ("%g %g\n", f.x () + g.x (), g.y ());
    return 0;
}
