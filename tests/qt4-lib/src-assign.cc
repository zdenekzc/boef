// a = b with objects of a class of the source that has members of classes of C++ (a QString, an
// array of them of one and two dimensions): the operator = of every member - the data stay shared
// (the bytes were copied: the counts of uses were wrong, a use after free)
#include <QString>
#include <stdio.h>
struct Single { QString name; int tail; };
struct Arr { QString names [2]; int tail; };
struct Arr2 { QString names [2] [2]; int tail; };
int main ()
{
    Single s, t;
    s.name = QString ("abc");
    t.name = QString ("zzz");
    t = s;
    printf ("%d\n", (int) s.name.isDetached ());
    Arr a, b;
    a.names [1] = QString ("def");
    b = a;
    printf ("%d\n", (int) a.names [1].isDetached ());
    Arr2 c, d;
    c.names [1] [1] = QString ("ghi");
    d = c;
    printf ("%d %s\n", (int) c.names [1] [1].isDetached (), d.names [1] [1].toLatin1 ().constData ());
    return 0;
}
