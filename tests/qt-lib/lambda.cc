/* lambda.cc - lambda expressions as slots of Qt 5 (make -C cmm test-qt-lib): the forms used
   in qview - connect (action, & QAction::triggered, [=] { ... }), with a context object,
   QMenu::addAction (text, [=] { ... }) - and a lambda with the parameter of the signal.
   cmm-qt4-connect: compiled also with the connect made for Qt 4 (CMM_QT4_CONNECT=1). */

#include <QApplication>
#include <QAction>
#include <QMenu>
#include <QString>
#include <cstdio>

class Window : public QObject
{
public:
   int count;
   QAction * acts [4];
   Window () : count (0) { }
   void show (QString text) { count ++; printf ("show %s (%d)\n", text.toLatin1 ().constData (), count); }
   void fill (QMenu * menu);
};

void Window::fill (QMenu * menu)
{
   QString name = "first";
   int number = 7;

   QAction * act = menu->addAction ("one");
   connect (act, & QAction::triggered, [=] { show (name); });
   acts [0] = act;

   act = menu->addAction ("two");
   connect (act, & QAction::triggered, this, [=] { show (name + " with context"); count += number; });
   acts [1] = act;

   acts [2] = menu->addAction ("three", [=] { show ("added " + QString::number (number)); });

   act = menu->addAction ("four");
   act->setCheckable (true);
   connect (act, & QAction::toggled, [this] (bool on) { printf ("toggled %d\n", (int) on); count += 100; });
   acts [3] = act;

   int total = 0;
   act = menu->addAction ("five");
   connect (act, & QAction::triggered, [&total, number] { total += number; });
   act->trigger ();
   act->trigger ();
   printf ("total %d\n", total);

   // a lambda in a variable: called, given to connect, and captured by another lambda
   // (qview/view.cc: auto show = [=] () { ... }; connect (proc, & QProcess::readyRead, this, show);)
   auto note = [this, number] () { count += number; printf ("note %d\n", count); };
   note ();
   act = menu->addAction ("six");
   connect (act, & QAction::triggered, this, note);
   connect (act, & QAction::toggled, this, [this, note] (bool on) { note (); printf ("six toggled %d\n", (int) on); });
   act->trigger ();
   act->setCheckable (true);
   act->toggle ();
}

int main (int argc, char * * argv)
{
   QApplication app (argc, argv);
   Window w;
   QMenu menu;
   w.fill (& menu);
   for (int i = 0; i < 4; i ++)
      w.acts [i]->trigger ();
   printf ("count %d\n", w.count);
   return 0;
}
