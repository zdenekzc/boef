// constructs of qapplication.cpp and qapplication_qws.cpp: ::name, extern in a block (also from
// a macro), int (x) among constructor arguments, instances of templates that name each other,
// a method of a class of the source through a QPointer, static objects in functions; tapp-cmm.cpp by cmm (test-cmm.sh)
#include "tapp.h"
#include <stdio.h>
int app_init_first () { return 5; }
int app_init_second () { return 7; }
int main ()
{
    App a; printf ("%s\n", a.appName ().toLatin1 ().constData ());
    QObject o1, o2, o3; AppSet s; s << &o1; AppList m; m << &o2 << &o3;
    AppList l = App::all (&s, &m);
    printf ("%d %d %d\n", l.size (), (int) (l.at (0) == &o2), (int) (l.at (2) == &o1));
    printf ("%d %d\n", App::init (), App::init ());
    printf ("%d\n", App::event (&o1, 30, QLatin1String ("abcd")));
    printf ("%d\n", App::clicks (&o1));
    QString d1 = App::dataDir (3); QString d2 = App::dataDir (4);
    printf ("%s %s\n", d1.toLatin1 ().constData (), d2.toLatin1 ().constData ());
    int n1 = App::names ("a"); int n2 = App::names ("bcd"); int n3 = App::names ("ef");
    printf ("%d %d %d\n", n1, n2, n3);
    return 0;
}
