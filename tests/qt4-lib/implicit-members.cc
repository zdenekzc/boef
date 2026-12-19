// implicit operator = of a polymorphic class, implicit members of a class with an array of objects
#include <implicit-members.h>
#include <stdio.h>
static int kind_of (const Ev * e) { return e->kind (); }
static int count (const Area & a) { int n = 0; for (int i = 0; i < 3; i ++) n += a.docks [i].items.count () + a.docks [i].title.length (); return n; }
int main ()
{
    MouseEv m (1, 2);
    WheelEv w;
    m = w;   // (the target stays a MouseEv)
    printf ("%d %d %d %d\n", kind_of (& m), m.type, m.x, m.name.length ());
    Area * a = new Area;
    a->sep = 4;
    a->docks [0].items << 1 << 2;
    a->docks [2].title = QString::fromLatin1 ("abc");
    a->label = QString::fromLatin1 ("x");
    Area b (* a);
    Area c;
    c = * a;
    delete a;
    b.docks [1].items << 7;
    printf ("%d %d %d %d\n", count (b), count (c), b.sep + c.sep, c.label.length ());
    return 0;
}
