// derived.cc - Qt 5 program for cmm/test-qt-run.sh: a class of C-- derived from QWidget overrides
// virtual methods; Qt calls them through the virtual table (copy of the table of QWidget)

#include <QApplication>
#include <QWidget>
#include <QKeyEvent>
#include <stdio.h>

class Counter : public QWidget
{
public:
   int presses;
   int last_key;
   Counter () : QWidget (nullptr) { presses = 0; last_key = 0; }
   QSize sizeHint () const override { return QSize (123, 45); }
   void keyPressEvent (QKeyEvent * e) override
   {
      presses ++;
      last_key = e->key ();
   }
};

int main (int argc, char * * argv)
{
   QApplication app (argc, argv);
   Counter c;
   QWidget * w = &c;
   QSize s = w->sizeHint ();                      // virtual call from C--: method of C--
   printf ("hint %d x %d\n", s.width (), s.height ());
   QKeyEvent a (QEvent::KeyPress, Qt::Key_A, Qt::NoModifier);
   QKeyEvent b (QEvent::KeyPress, Qt::Key_B, Qt::NoModifier);
   QApplication::sendEvent (w, &a);               // Qt calls the method of C-- through the table
   QApplication::sendEvent (w, &b);
   printf ("presses %d last %d\n", c.presses, c.last_key);
   printf ("class %s\n", w->metaObject ()->className ());
   return 0;
}
