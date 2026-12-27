/* qt-widgets.cc - a program of Qt with no header and no declaration (cmm.bin --basic --load
   libcm-qt-factory.so): the application is an object made in the factory, the widgets are made
   by the factory and used through pointers, their methods come from the symbols of Qt, the
   results of isChecked, indent from the meta objects */
#include <stdio.h>

int main (int argc, char * * argv)
{
   QApplication app (argc, argv);
   QWidget * w = new QWidget;
   QVBoxLayout * l = new QVBoxLayout (w);
   QPushButton * b = new QPushButton (w);
   QLabel * t = new QLabel (w);
   l->addWidget (b, 0, 0);          // (the symbols do not give the default values of parameters)
   l->addWidget (t, 0, 0);
   b->setCheckable (true);
   printf ("checked %d\n", b->isChecked () ? 1 : 0);
   b->setChecked (true);            // QAbstractButton, a base of QPushButton
   printf ("checked %d\n", b->isChecked () ? 1 : 0);
   t->setIndent (7);
   printf ("indent %d\n", t->indent ());
   w->show ();                      // QWidget
   QApplication::processEvents ();
   delete w;
   return 0;
}
