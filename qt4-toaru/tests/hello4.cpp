// hello4.cpp - Qt 4.4.3 (QWS) on the cmfb backend: a window with a label, a line edit and
// a button; the test script types a text and clicks the button, the program prints what
// it received (qt4/test-ref.sh)

#include <QtGui/QApplication>
#include <QtGui/QWidget>
#include <QtGui/QVBoxLayout>
#include <QtGui/QLabel>
#include <QtGui/QLineEdit>
#include <QtGui/QPushButton>
#include <stdio.h>
#include "cmfb-qws.h"

class Window : public QWidget
{
    Q_OBJECT
public:
    Window ()
    {
        QVBoxLayout * layout = new QVBoxLayout (this);
        label = new QLabel ("Name:");
        edit = new QLineEdit;
        button = new QPushButton ("OK");
        layout->addWidget (label);
        layout->addWidget (edit);
        layout->addWidget (button);
        connect (button, SIGNAL (clicked ()), this, SLOT (accept ()));
        connect (edit, SIGNAL (textChanged (QString)), this, SLOT (changed (QString)));
    }
    QLabel * label;
    QLineEdit * edit;
    QPushButton * button;
public slots:
    void accept ()
    {
        printf ("clicked, text \"%s\"\n", edit->text ().toLatin1 ().constData ());
        fflush (stdout);
        label->setText ("Hello " + edit->text ());
    }
    void changed (const QString & text)
    {
        printf ("text %s\n", text.toLatin1 ().constData ());
        fflush (stdout);
    }
};

int main (int argc, char * * argv)
{
    cmfb_qt_init ();
    QApplication app (argc, argv, QApplication::GuiServer);
    Window window;
    window.setGeometry (20, 20, 300, 140);
    window.show ();
    window.edit->setFocus ();
    int result = app.exec ();
    printf ("label \"%s\"\n", window.label->text ().toLatin1 ().constData ());
    return result;
}

#include "hello4.moc"
