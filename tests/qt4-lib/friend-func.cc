// a function known only as a friend declared in a class of a header (qt_qwidget_data of QWidget)
#include <friend-func.h>
#include <QPoint>
#include <stdio.h>
FData * f_owner_data (FOwner * w) { return & w->d; }
int f_owner_sum (const FOwner & w, int n) { return w.d.a + n; }
struct User { int run (FOwner * w) { QPoint p = f_owner_data (w)->wrect.topLeft (); return p.x () * 10 + p.y (); } };
int main ()
{
    FOwner o;
    User u;
    printf ("%d %d %d\n", u.run (& o), f_owner_data (& o)->a, f_owner_sum (o, 5));
    return 0;
}
