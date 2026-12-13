// Required Qt 4 widget classes compiled by cmm: QObject, QApplication, QWidget,
// QTreeView and QTextEdit, on the minimal cmfb QWS backend.
#include <QtGui/QApplication>
#include <QtGui/QTreeView>
#include <QtGui/QTextEdit>
#include <QtGui/QStandardItemModel>
#include <QtCore/QTimer>
#include <stdio.h>
#include "cmfb-qws.h"

int main (int argc, char * * argv)
{
    cmfb_qt_init ();
    QApplication app (argc, argv, QApplication::GuiServer);
    QTreeView tree;
    QStandardItemModel model (1, 1);
    tree.setModel (& model);
    tree.show ();
    QTextEdit edit;
    edit.setPlainText ("ok");
    edit.show ();
    QTimer::singleShot (0, & app, SLOT (quit ()));
    int result = app.exec ();
    printf ("tree %d text %s\n", model.rowCount (), edit.toPlainText ().toLatin1 ().constData ());
    return result;
}
