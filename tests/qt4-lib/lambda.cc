/* lambda.cc - lambda expressions as slots with Qt 4 (cmm/test-qt4-lib.sh): Qt 4 has no connect
   with a pointer to a signal; cmm makes it for the signals Qt 4 has (docs/lambda.md). g++ does
   not compile this program with Qt 4: the expected output is lambda.txt (the output of
   ../qt-lib/lambda.cc with Qt 5). */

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

   acts [2] = menu->addAction ("three");
   connect (acts [2], & QAction::triggered, [=] { show ("added " + QString::number (number)); });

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
