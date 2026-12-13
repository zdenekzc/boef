// compiled by g++: calls the functions of tptr-cmm.cpp
#include <QtGui/QtGui>
#include <stdio.h>
#include "tptr.h"
QPair <QString, int> i1_pair (const QString & s); I1 i1_make (const QString & s); int i1_use (const I1 & a);
int main ()
{
    printf ("%s %d %d\n", P1::encode (QString ("abc")).constData (), P1::len (QString ("hello")), P1::area (QSize (2, 3)));
    S1 s; printf ("%d\n", s.scroll (QRect (0, 0, 7, 2)));
    QDir dir ("/usr"); dir.setFilter (QDir::Files); QStringList nf; nf << "*.a" << "*.b" << "*.c"; dir.setNameFilters (nf);
    Y1 a (dir, Y1::C); Y1 b (QString ("/tmp"), QDir::Dirs | QDir::Hidden, Y1::B); Y1 c (QString ("/x"), QDir::NoFilter);
    printf ("%d %d %d\n", a.get (), b.get (), c.get ());
    QPair <QString, int> p = i1_pair ("hello"); I1 x = i1_make ("abc");
    printf ("%s %d %s %d %d %d %d\n", qPrintable (p.first), p.second, qPrintable (x.name), x.n, x.list.size (), x.pos.x (), i1_use (x));
    return 0;
}
