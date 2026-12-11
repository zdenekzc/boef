// virtual.cc - Qt 5 program for cmm/test-qt-run.sh: virtual methods called through a pointer to
// the base class (index in the virtual table computed by cmm), delete with a virtual destructor

#include <QApplication>
#include <QWidget>
#include <QPushButton>
#include <QLabel>
#include <QMetaObject>
#include <stdio.h>

static void describe (QWidget * w)
{
   const QMetaObject * m = w->metaObject ();          // virtual, QObject
   printf ("class %s\n", m->className ());
   QSize hint = w->sizeHint ();                         // virtual, QWidget
   printf ("hint %d\n", (int) (hint.width () > 0 && hint.height () > 0));
   printf ("height for width %d\n", w->heightForWidth (100));
}

int main (int argc, char * * argv)
{
   QApplication app (argc, argv);
   QWidget * a = new QWidget;
   QWidget * b = new QPushButton ("Button");
   QWidget * c = new QLabel ("Label with a longer text");
   describe (a);
   describe (b);
   describe (c);
   QObject * o = c;
   printf ("inherits %d %d\n", (int) o->inherits ("QLabel"), (int) o->inherits ("QPushButton"));
   delete a;
   delete b;
   delete o;                                            // virtual destructor
   printf ("done\n");
   return 0;
}
