// compiled by g++: calls the functions of ttable-cmm.cpp
#include <QtGui/QtGui>
#include <stdio.h>
#include "ttable.h"
int s1_find (const char * n); int s1_sum (); int c1 (int a, int b); int w1 (QObject * o);
int e1 (); int n1 (); int k1_child (QObject * w); int k1_children (QObject * q); int k1_local (int a);
int main (int argc, char ** argv)
{
    QCoreApplication app (argc, argv);
    QObject o; QTimer t;
    printf ("%d %d %d\n", s1_find ("int"), s1_find ("x"), s1_sum ());
    printf ("%d %d %d\n", c1 (7, 4), w1 (&o), w1 (&t));
    int n = 0; for (int i = 0; i < 1000; i ++) { D3 d; n += d.get (); } printf ("%d\n", n);
    QObject * top = new QObject; QTimer * le = new QTimer (top); QThread * b1 = new QThread (top); b1->setObjectName ("ok"); QThread * b2 = new QThread (top);
    printf ("%d %d %d %d\n", k1_child (top), k1_children (top), k1_local (5), k1_local (1));
    printf ("%d\n", e1 ()); fflush (stdout); n1 ();
    return 0;
}
