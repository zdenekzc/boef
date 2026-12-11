// button.cc - Qt 5 program for cmm/test-qt-run.sh: compiled by cmm (pasm) with the Qt headers
// read by cmm itself, linked with the Qt libraries; the output must be the same as with g++

#include <QApplication>
#include <QPushButton>
#include <QTimer>
#include <stdio.h>

int main (int argc, char * * argv)
{
   QApplication app (argc, argv);
   QPushButton button ("Hello");
   button.setFlat (true);
   button.resize (200, 50);
   button.show ();
   printf ("visible %d\n", (int) button.isVisible ());
   printf ("size %d x %d\n", button.width (), button.height ());
   printf ("flat %d\n", (int) button.isFlat ());
   QTimer::singleShot (100, &app, SLOT (quit ()));
   int result = app.exec ();
   printf ("exec %d\n", result);
   return result;
}
