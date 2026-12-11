// hello.cc - small Qt 5 program: the Qt headers are read by cmm itself (cmm.bin -isystem ...);
// cmm/test-qt-headers.sh parses and checks it, cmm/test-qt-run.sh compiles and runs it

#include <QApplication>
#include <QPushButton>
#include <QTimer>

int main (int argc, char * * argv)
{
   QApplication app (argc, argv);
   QPushButton button ("Hello");
   button.setFlat (true);
   button.show ();
   QTimer::singleShot (100, &app, SLOT (quit ()));   // the test runs without a user
   return app.exec ();
}
