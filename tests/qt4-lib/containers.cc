// Qt 4 (cmm/test-qt4-lib.sh): QList, QHash, QVector, QVariant of the headers of Qt 4.8 - their
// methods (QTypeInfo of Qt 4, placement new without arguments) are compiled by cmm
#include <QList>
#include <QHash>
#include <QVector>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QPointF>
#include <QPair>
#include <QByteArray>
#include <stdio.h>
struct Item { int n; };
int main ()
{
   QList < QString > names;
   names.append ("one");
   names.append ("two");
   names << "three";
   QList < QByteArray > bytes;
   bytes.append (QByteArray ("abc"));
   QHash < QString, Item * > table;
   Item a; a.n = 7;
   table.insert ("a", & a);
   table ["b"] = & a;
   QVector < QPointF > points;
   points.append (QPointF (1, 2));
   points.append (QPointF (3, 4));
   QVector < QPair < double, int > > pairs;
   pairs.append (qMakePair (1.5, 2));
   QVariant v (QString ("text"));
   QString s = v.value < QString > ();
   int total = 0;
   for (int i = 0; i < names.size (); i ++) total += names.at (i).length ();
   printf ("%d %d %d %d %d\n", names.size (), total, bytes.size (), table.size (), table.value ("a")->n);
   printf ("%d %d %d %s\n", points.size (), (int) points.at (1).y (), pairs.size (), s.toLatin1 ().constData ());
   QList < QString > copy = names;
   copy.append ("four");
   printf ("%d %d %d\n", names.size (), copy.size (), (int) table.contains ("c"));
   return 0;
}
