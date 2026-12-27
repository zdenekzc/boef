/* qt-window.cc - a program for Run Basic of the IDE (qview): a window of Qt made in the
   process of the IDE - no application object (the IDE has one) and no #include of Qt (the header
   named as a class is read: QLabel from the factory, QString from its header). The window
   stays open after main returns. */
#include <stdio.h>
int main ()
{
   QLabel * w = new QLabel;
   QString s = "abc";
   w->setText (s + "def");
   w->show ();
   printf ("%d\n", w->text ().size ());
   return 3;
}
