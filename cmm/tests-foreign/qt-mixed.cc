/* qt-mixed.cc - a widget made by the factory (no header of QLabel) with values of classes whose
   headers are included: a QString of the program as an argument, and as the result of a function
   that reads a property (text, objectName, size: the type from the meta object, the class from
   its header) */
#include <QString>
#include <QSize>
#include <stdio.h>

int main (int argc, char * * argv)
{
   QApplication app (argc, argv);
   QLabel * t = new QLabel;
   QString s = "abc";
   t->setText (s + "def");
   t->setIndent (s.size ());
   printf ("indent %d\n", t->indent ());
   printf ("%d\n", t->text ().size ());
   QString u = t->text ();
   printf ("%s\n", u.toUpper ().toLatin1 ().constData ());
   t->resize (QSize (120, 30));
   QSize z = t->size ();
   printf ("%d %d\n", z.width (), z.height ());
   t->setObjectName ("label");
   printf ("%s\n", t->objectName ().toLatin1 ().constData ());
   delete t;
   return 0;
}
