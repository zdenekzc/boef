// values.cc - Qt 5 program for cmm/test-qt-run.sh: value classes (QString, QRect, QPoint, QSize,
// QColor, QVariant), operators, enum values and flags (Qt::AlignLeft | Qt::AlignTop) as arguments

#include <QApplication>
#include <QtWidgets>
#include <stdio.h>

int main (int argc, char * * argv)
{
   QApplication app (argc, argv);
   QString n = QString::number (42);
   printf ("%s\n", n.toUtf8 ().constData ());
   QString f = QString ("x=%1 y=%2").arg (1).arg (2.5);
   printf ("%s\n", f.toLatin1 ().constData ());
   QString s ("Hello");
   printf ("%d %d %d\n", (int) s.startsWith ("He"), (int) (s == "Hello"), s.indexOf ("l"));
   printf ("%s\n", s.toUpper ().toUtf8 ().constData ());
   QRect r (1, 2, 30, 40);
   printf ("%d %d %d\n", r.width (), r.right (), (int) r.contains (QPoint (5, 5)));
   QPoint p (1, 2);
   QPoint q = p + QPoint (10, 20);
   printf ("%d %d\n", q.x (), q.y ());
   QSize a (3, 4);
   QSize b = a * 2;
   printf ("%d %d %d\n", b.width (), b.height (), (int) (a == QSize (3, 4)));
   QColor c (255, 128, 0);
   printf ("%d %d %s\n", c.red (), c.green (), c.name ().toUtf8 ().constData ());
   QVariant v (12);
   printf ("%d %s\n", v.toInt (), v.toString ().toUtf8 ().constData ());
   QLabel l ("label");
   l.setAlignment (Qt::AlignCenter);
   printf ("%d\n", (int) l.alignment ());
   l.setAlignment (Qt::AlignLeft | Qt::AlignTop);
   printf ("%d\n", (int) l.alignment ());
   l.setFrameStyle (QFrame::Panel | QFrame::Sunken);
   printf ("%d\n", l.frameStyle ());
   return 0;
}
