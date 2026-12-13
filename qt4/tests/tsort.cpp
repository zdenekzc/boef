// compiled by g++: calls the functions of tsort-cmm.cpp
#include <QtCore/QtCore>
#include <stdio.h>
void q1_swap (QList <int> & l); void q1_sort (QList <int> & l); void q1_sort2 (QVector <double> & v);
void q1_sort3 (QStringList & l); int q1_lower (const QList <int> & l, int v); void q1_sort4 (QStringList & l);
void d2_int (int * a, int n); void d2_dbl (double * a, int n); void d2_long (qint64 * a, int n);
int area (QSize s, int k); int both (const QSize & s); int rarea (QRect r); int rboth (const QRect & r);
int main ()
{
    QList <int> l; l << 5 << 3 << 9 << 1 << 7 << 2 << 8 << 6 << 4 << 0 << 11 << 10;
    q1_swap (l); printf ("%d %d\n", l.first (), l.last ());
    q1_sort (l); for (int i = 0; i < l.size (); i ++) printf ("%d ", l.at (i)); printf ("\n");
    QVector <double> v; v << 2.5 << -1 << 7.25 << 0.5;
    q1_sort2 (v); for (int i = 0; i < v.size (); i ++) printf ("%g ", v.at (i)); printf ("\n");
    QStringList s; s << "pear" << "apple" << "fig" << "kiwi" << "plum";
    q1_sort3 (s); printf ("%s\n", qPrintable (s.join (" ")));
    q1_sort4 (s); printf ("%s\n", qPrintable (s.join (" ")));
    printf ("%d %d %d\n", q1_lower (l, 4), q1_lower (l, 100), q1_lower (l, -5));
    int a [7] = { 25, -1, 72, 5, 3, 99, 0 }; double u [7] = { 3, 9, 1, 8, 2, 7, 4 }; qint64 w [4] = { 25, -1, 72, 5 };
    d2_int (a, 7); d2_dbl (u, 7); d2_long (w, 4);
    for (int i = 0; i < 7; i ++) printf ("%d %g ", a [i], u [i]);
    printf ("%d %d %d %d\n", (int) w [0], (int) w [1], (int) w [2], (int) w [3]);
    printf ("%d %d %d %d\n", area (QSize (3, 4), 5), both (QSize (2, 5)), rarea (QRect (0, 0, 3, 7)), rboth (QRect (1, 1, 2, 2)));
    return 0;
}
