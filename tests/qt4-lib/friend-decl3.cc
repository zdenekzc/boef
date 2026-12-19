// operators declared as friends and again in the namespace before their inline definitions
#include <friend-decl3.h>
#include <QString>
#include <QRect>
#include <stdio.h>
int main ()
{
    Box2 a (1, 2), b (1, 2), c (3, 4);
    Box2 d = - c;
    printf ("%d %d %d %d\n", a == b ? 1 : 0, a != c ? 1 : 0, d == Box2 (-3, -4) ? 1 : 0, a == c ? 1 : 0);
    QRect r (1, 2, 3, 4), s (1, 2, 3, 4);
    printf ("%d %d\n", r == s ? 1 : 0, (- QPoint (1, 2)).y ());   // (operator== of QRect: the same forms)
    return 0;
}
