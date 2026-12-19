// a class of the source with an array of objects of two dimensions (class QPalettePrivate
// { QAtomicInt ref; QBrush br [QPalette::NColorGroups] [QPalette::NColorRoles]; ... } of
// qpalette.cpp): every element is constructed, destroyed, copied and assigned once
// ("free(): invalid pointer" in ~QPalette of the widgets test of qt4-x11)
#include <array2d-objects.h>
#include <QString>
#include <stdio.h>
int Counted::made = 0;
int Counted::gone = 0;
int Counted::copied = 0;
int Counted::assigned = 0;
Counted::Counted () : value (made ++) { }
Counted::Counted (const Counted & other) : value (other.value) { copied ++; }
Counted::~Counted () { gone ++; }
Counted & Counted::operator= (const Counted & other) { value = other.value; assigned ++; return * this; }
class Priv
{
public:
    Priv () : ref (1), ser_no (7) { }
    int ref;
    Counted br [3] [4];
    QString names [2] [2];
    int ser_no;
};
struct Plain
{
    Counted cells [2] [3];
    int tail;
};
static void show (const char * what)
{
    printf ("%s: made %d gone %d copied %d assigned %d\n", what, Counted::made, Counted::gone, Counted::copied, Counted::assigned);
}
int main ()
{
    {
        Priv * d = new Priv;
        show ("new");
        d->names [1] [0] = QString ("x");
        printf ("%d %d %d %d %s\n", d->br [0] [0].value, d->br [2] [3].value, d->ref, d->ser_no, d->names [1] [0].toLatin1 ().constData ());
        Priv * x = new Priv (* d);
        show ("copy");
        printf ("%d %d %s\n", x->br [2] [3].value, x->ser_no, x->names [1] [0].toLatin1 ().constData ());
        Priv * y = new Priv;
        * y = * d;
        show ("assign");
        for (int g = 0; g < 3; g ++)
            for (int r = 0; r < 4; r ++)
                y->br [g] [r] = x->br [2 - g] [3 - r];
        printf ("%d %d\n", y->br [0] [0].value, y->br [2] [3].value);
        delete d;
        delete x;
        delete y;
        show ("delete");
    }
    {
        Plain a;
        Plain b (a);
        Plain c;
        c = a;
        printf ("%d %d\n", (int) sizeof (Plain), c.cells [1] [2].value);
    }
    show ("plain");
    return 0;
}
