/* qt-auto.cc - no #include of Qt: the header named as a class is read when the program names
   the class (cmm.bin -isystem ... --basic --load libcm-qt-factory.so). QString, QPoint, QTimer
   and the namespace Qt are not known to the factory: their headers. QLabel is made by the
   factory; when a member of it is asked for, its header is read too. */
#include <stdio.h>

int main (int argc, char * * argv)
{
   QApplication app (argc, argv);
   QLabel * t = new QLabel;
   QString s = "abc";
   t->setText (s + "def");
   printf ("%d\n", t->text ().size ());
   t->setAlignment (Qt::AlignCenter);
   printf ("%d\n", t->alignment () == Qt::AlignCenter ? 1 : 0);
   QTimer * timer = new QTimer (t);
   timer->setInterval (250);
   printf ("%d\n", timer->interval ());
   QPoint p (3, 4);
   p += QPoint (1, 1);
   printf ("%d %d\n", p.x (), p.y ());
   QPushButton * b = new QPushButton ("Run", t);
   printf ("%s\n", b->text ().toLatin1 ().constData ());
   printf ("%d\n", b->parentWidget () == t ? 1 : 0);
   delete t;
   return 0;
}
