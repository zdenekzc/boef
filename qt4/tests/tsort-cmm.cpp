// compiled by cmm: qSort, qLowerBound (function templates of headers with function objects and
// pointers to functions), functions with objects by value
#include <QtCore/QtCore>
bool q1_gt (const QString & a, const QString & b) { return a > b; }
void q1_swap (QList <int> & l) { QList <int>::iterator a = l.begin (); QList <int>::iterator b = l.end (); -- b; qSwap (*a, *b); }
void q1_sort (QList <int> & l) { qSort (l); }
void q1_sort2 (QVector <double> & v) { qSort (v.begin (), v.end ()); }
void q1_sort3 (QStringList & l) { qSort (l.begin (), l.end (), q1_gt); }
int q1_lower (const QList <int> & l, int v) { return qLowerBound (l.begin (), l.end (), v) - l.begin (); }
void q1_sort4 (QStringList & l) { qSort (l); }
void d2_int (int * a, int n) { qSort (a, a + n); }
void d2_dbl (double * a, int n) { qSort (a, a + n); }
void d2_long (qint64 * a, int n) { qSort (a, a + n); }
int area (QSize s, int k) { return s.width () * s.height () + k; }
static int area2 (QSize s) { return s.width () + s.height (); }
int both (const QSize & s) { return area (s, 1) * 100 + area2 (s); }
int rarea (QRect r) { return r.width () * r.height (); }
int rboth (const QRect & r) { return rarea (r); }
