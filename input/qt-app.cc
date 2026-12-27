/* qt-app.cc - a program with its own QApplication for Run Basic of the IDE (qview): in the
   process of the IDE the factory masks the application object (cmm/qt-factory.cc,
   mask_application) and exec () lasts while the window of the program is open. The same
   program runs with a real application by Run Basic (new process) and by cmm.bin --basic. */
#include <stdio.h>
int main (int argc, char * * argv)
{
   QApplication app (argc, argv);
   QLabel * w = new QLabel;
   w->setText ("close me");
   w->show ();
   QTimer::singleShot (500, w, SLOT (close ()));   // (for the test: the window closes by itself)
   int r = app.exec ();
   printf ("exec %d\n", r);
   return 5;
}
