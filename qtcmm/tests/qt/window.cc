// window.cc - Qt 5 program for cmm/test-qt-run.sh: window with a layout, objects created by new,
// QString values (operator +, toUtf8); the output must be the same as with g++

#include <QApplication>
#include <QWidget>
#include <QVBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTimer>
#include <stdio.h>

int main (int argc, char * * argv)
{
   QApplication app (argc, argv);
   QWidget window;
   window.setWindowTitle ("Window");
   QVBoxLayout * layout = new QVBoxLayout (&window);
   QLabel * label = new QLabel ("Name:");
   QLineEdit * edit = new QLineEdit;
   QPushButton * button = new QPushButton ("OK");
   layout->addWidget (label);
   layout->addWidget (edit);
   layout->addWidget (button);
   edit->setText ("abc");
   window.resize (300, 120);
   window.show ();
   printf ("count %d\n", layout->count ());
   QString s = edit->text ();
   printf ("length %d\n", s.length ());
   QString t = label->text () + " " + s;
   printf ("text %s\n", t.toUtf8 ().constData ());
   printf ("title %s\n", window.windowTitle ().toLatin1 ().constData ());
   printf ("width %d\n", window.width ());
   QTimer::singleShot (100, &app, SLOT (quit ()));
   return app.exec ();
}
