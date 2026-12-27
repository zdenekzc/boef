/* qt-values.cc - classes of Qt used by value (cmm.bin --lib-headers --basic --load
   libcm-qt-factory.so): the declaration and the size of QString, QPoint, QSize come from their
   headers, their inline functions (QString (const char *), ~QString, size, operator+) are
   symbols of the library of the factory, the other functions symbols of Qt */
#include <QString>
#include <QPoint>
#include <QSize>
#include <stdio.h>

int length (QString a)
{
   return a.size ();
}

QString twice (const QString & a)
{
   return a + a;
}

int main ()
{
   QString s = "abc";
   QString t = s + "def";
   QString u = t.toUpper ();
   QPoint p (3, 4);
   QSize z (10, 20);
   printf ("%d\n", t.size ());
   printf ("%d %d\n", t.size (), p.x () + p.y ());
   printf ("%d %d %s\n", t.size (), p.x () + p.y (), u.toLatin1 ().constData ());
   printf ("%s\n", twice (s).toLatin1 ().constData ());
   printf ("%d\n", length (u + s));
   printf ("%d\n", z.width () * z.height ());
   p += QPoint (1, 1);
   printf ("%d %d\n", p.x (), p.y ());
   printf ("%d %d\n", s == "abc" ? 1 : 0, s == t ? 1 : 0);
   return 0;
}
