/* connect.cc - connect (sender, & C::signal, receiver, & D::method [, type]) of Qt 5, the form
   made by c2cpp from .t sources (make -C cmm test-qt-lib): methods without and with the
   parameters of the signal, connected in the constructor of the class. */

#include <QApplication>
#include <QPushButton>
#include <QLineEdit>
#include <QCheckBox>
#include <cstdio>

class Window : public QWidget
{
public :
   QPushButton * button;
   QLineEdit * edit;
   QCheckBox * box;
   int count;
   Window ()
   {
      count = 0;
      button = new QPushButton (this);
      edit = new QLineEdit (this);
      box = new QCheckBox (this);
      QObject::connect (button, &QPushButton::clicked, this, &Window::click);
      connect (edit, &QLineEdit::textChanged, this, &Window::changed);
      connect (box, &QCheckBox::toggled, this, &Window::toggled);
      connect (box, &QCheckBox::toggled, this, &Window::click, Qt::DirectConnection);
   }
   void click () { count ++; printf ("click %d\n", count); }
   void changed (const QString & t) { printf ("text %s\n", t.toLatin1 ().constData ()); }
   void toggled (bool on) { printf ("toggled %d\n", (int) on); }
};

int main (int argc, char * * argv)
{
   QApplication appl (argc, argv);
   Window * w = new Window;
   w->button->click ();
   w->button->click ();
   w->edit->setText ("abc");
   w->box->setChecked (true);
   w->box->setChecked (false);
   printf ("count %d\n", w->count);
   delete w;
   return 0;
}
