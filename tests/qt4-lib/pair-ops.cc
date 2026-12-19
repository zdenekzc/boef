// a < b, a == b with objects of an instance of a class template of a header whose operators are
// free operator templates (QPair): the instance of the operator is called (key1 < key2 in
// qMapLessThanKey <QPair <int, int> > of QMap::mutableFindNode, qLess <QPair <int, int> >,
// QVector <QPair <qreal, QColor> >::operator== - "No operator ltExpr for an object of the class")
#include <pair-ops.h>
#include <QColor>
#include <stdio.h>
struct NoEq { int x; };   // (no operator ==: the operator == of a vector of pairs with it is not used)
int main ()
{
    MPair <int, int> a (1, 2), b (1, 3), c (1, 2);
    mPairLess <MPair <int, int> > less;
    MVec <MPair <double, QColor> > v, w;
    v.append (MPair <double, QColor> (0.5, QColor (Qt::red)));
    w.append (MPair <double, QColor> (0.5, QColor (Qt::red)));
    bool same = v == w;
    w.append (MPair <double, QColor> (1.0, QColor (Qt::blue)));
    MVec <MPair <int, NoEq> > u;
    u.append (MPair <int, NoEq> ());
    printf ("%d %d %d %d %d %d %d %d %d\n", u.n, a == c, a == b, a != b, a < b, mLessThanKey (b, a), less (a, b), same, v == w);
    return 0;
}
