// error: templates of library headers are not instantiated
// an object of a class template of Qt (QList <QAction *>) cannot be used by value yet
#include <QApplication>
#include <QtWidgets>

int main (int argc, char * * argv)
{
   QApplication app (argc, argv);
   QMenu menu;
   int n = menu.actions ().size ();
   return n;
}
