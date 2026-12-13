// methods of the containers of Qt compiled by cmm (--lib-inline): QHash <K, V>::operator [] with
// a pointer as the value (T () in the text of the instance), QList <T>::swap (qSwap <T>: using
// std::swap; swap (a, b) of two pointers), a list of QColor (QTypeInfo with a conditional
// expression in Q_DECLARE_TYPEINFO), the copy constructor of a list, QVector <QPointF>
// cmm-inline-only: without --lib-inline the methods of the containers would have to come from g++

#include <QHash>
#include <QString>
#include <QList>
#include <QColor>
#include <QVector>
#include <QPointF>
#include <QRectF>
#include <stdio.h>

int main ()
{
   QHash <QString, int *> h;
   int x = 3, y = 4;
   h [QString ("a")] = & x;
   h [QString ("b")] = & y;
   printf ("hash %d %d %d\n", h.size (), * h [QString ("a")], * h [QString ("b")]);
   int * none = h [QString ("c")];   // (a new item: the zero of the type)
   printf ("hash %d\n", (int) (none == nullptr));
   printf ("hash %d\n", h.size ());

   QList <QString> a, b;
   a.append (QString ("x"));
   a.append (QString ("yz"));
   a.swap (b);
   QList <QString> c (b);
   c.append (QString ("w"));
   printf ("lists %d %d %d %d\n", a.size (), b.size (), c.size (), b.at (1).length ());
   // removeAt: qWarning (...) of its body is QMessageLogger (file, line, function).warning (...),
   // a member of a temporary object
   c.removeAt (0);
   c.removeAt (7);
   fflush (stdout);
   qWarning ("a warning %d", 12);
   printf ("removed %d %d\n", c.size (), c.at (0).length ());

   QList <QColor> cols;
   cols.append (QColor (1, 2, 3));
   cols.append (QColor (40, 50, 60));
   QList <QColor> cols2 (cols);
   cols2 [0] = cols.at (1);
   printf ("colors %d %d %d %d\n", cols.size (), cols.at (0).green (), cols2.at (0).blue (), cols2.at (1).red ());

   // QVector <T>: realloc (a try block with local variables, QFlags <E>::testFlag,
   // QTypeInfoQuery <T>::isRelocatable), append (new (p) T (std::move (copy)) of a class copied as bytes)
   QVector <QPointF> points;
   for (int i = 0; i < 40; i ++) points.append (QPointF (i, 2 * i));
   QVector <QPointF> other (points);
   other.append (QPointF (100, 200));
   double sum = 0;
   for (int i = 0; i < other.size (); i ++) sum += other.at (i).x () + other.at (i).y ();
   printf ("points %d %d %d %d\n", points.size (), other.size (), (int) points.at (39).y (), (int) sum);

   // a list of a large class copied as bytes: new T (* src) in node_copy has no constructor to call
   QList <QRectF> rects;
   rects.append (QRectF (1, 2, 3, 4));
   rects.append (QRectF (5, 6, 7, 8));
   QList <QRectF> rects2 (rects);
   rects2 [1] = QRectF (10, 20, 30, 40);
   printf ("rects %d %d %d %d\n", rects.size (), (int) rects.at (1).width (), (int) rects2.at (0).height (), (int) rects2.at (1).x ());
   return 0;
}
