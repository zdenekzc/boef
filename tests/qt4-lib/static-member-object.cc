// static data members of a class of a header that are objects, defined in the source without
// a value (QString QApplicationPrivate::styleSheet; of qapplication.cpp): their constructors
// run before main (styleSheet.isEmpty () in QApplication::style () read a QString that was
// never constructed - a segmentation fault at the start of the widgets test of qt4-x11)
#include <static-member-object.h>
#include <stdio.h>
QString StaticHolder::styleSheet;
QString * StaticHolder::styleOverride = 0;
QSize StaticHolder::strut;
int StaticHolder::count = 3;
static QString unitText;
QString StaticHolder::name () { return styleSheet.isEmpty () ? QString ("empty") : styleSheet; }
int main ()
{
    printf ("%d %d %s\n", (int) StaticHolder::styleSheet.isEmpty (), (int) unitText.isEmpty (), StaticHolder::name ().toLatin1 ().constData ());
    StaticHolder::styleSheet = QString ("sheet");
    unitText = StaticHolder::styleSheet + QString ("!");
    printf ("%s %s %d %d %d\n", StaticHolder::name ().toLatin1 ().constData (), unitText.toLatin1 ().constData (),
            StaticHolder::strut.width (), StaticHolder::count, (int) (StaticHolder::styleOverride == 0));
    return 0;
}
