/* qt-mask.cc - a second QApplication in one process is masked by the factory (qt-factory.cc,
   mask_application; asked by the user on 2026-12-25 for Run Basic of the IDE, where the program
   runs in the process of the IDE): its exec () is a loop of events that ends when the windows
   opened since its constructor are closed; the windows that were open before do not count. */
#include <stdio.h>
int run (int argc, char * * argv)
{
   QApplication app (argc, argv);   // masked: the process has an application
   QLabel * w = new QLabel;
   w->setText ("abc");
   w->show ();
   QTimer::singleShot (200, w, SLOT (close ()));
   int r = app.exec ();
   printf ("inner exec %d, visible %d\n", r, w->isVisible () ? 1 : 0);
   return r;
}
int main (int argc, char * * argv)
{
   QApplication app (argc, argv);
   QLabel * w = new QLabel;
   w->show ();
   run (argc, argv);
   run (argc, argv);
   QApplication none (argc, argv);   // masked, no window of its own: exec () returns at once
   printf ("empty exec %d\n", none.exec ());
   QTimer::singleShot (200, w, SLOT (close ()));
   int r = app.exec ();
   printf ("exec %d\n", r);
   return 0;
}
