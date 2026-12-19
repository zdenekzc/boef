#include <QString>
#include <QList>
#include <QStringList>
#include <stdio.h>
struct Reg { Reg () : n (7) { } ~Reg () { printf ("Reg destroyed %d\n", n); } int n; QString s; };
Q_GLOBAL_STATIC (Reg, regs)
Q_GLOBAL_STATIC (QStringList, names)
int main ()
{
    regs ()->n ++;
    names ()->append (QLatin1String ("a")); names ()->append (QLatin1String ("b"));
    printf ("%d %d\n", regs ()->n, names ()->size ());
    return 0;
}
