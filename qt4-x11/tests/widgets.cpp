// Pure cmm --pasm X11 smoke test: required Qt classes, no g++ objects.
#include <QtGui/QApplication>
#include <QtGui/QWidget>
#include <QtGui/QTreeView>
#include <QtGui/QTextEdit>
#include <QtGui/QStandardItemModel>
#include <QtGui/QVBoxLayout>
#include <QtCore/QTimer>
#include <stdio.h>

int main (int argc, char * * argv)
{
    QApplication app (argc, argv);
    QWidget window;
    QVBoxLayout layout (& window);
    QTreeView tree;
    QStandardItemModel model (1, 1);
    tree.setModel (& model);
    layout.addWidget (& tree);
    QTextEdit edit;
    edit.setPlainText ("ok");
    layout.addWidget (& edit);
    window.show ();
    QTimer::singleShot (50, & app, SLOT (quit ()));
    int result = app.exec ();
    printf ("tree %d text %s\n", model.rowCount (), edit.toPlainText ().toLatin1 ().constData ());
    return result;
}
