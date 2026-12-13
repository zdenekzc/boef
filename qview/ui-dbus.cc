
/* ui-dbus.cc */

#include "ui-dbus.h"

#include <QDBusConnection>
#include <QDBusInterface>

#include <iostream>
using namespace std;

OPEN_NAMESPACE

/* ---------------------------------------------------------------------- */

Receiver::Receiver (QWidget * parent, QTextEdit * info_param) :
    QObject (parent),
    info (info_param)
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (bus.isConnected ())
        if (bus.registerService ("org.example.receiver"))
            if (bus.registerObject ("/org/example/ReceiverObject", this, QDBusConnection::ExportAllSlots))
                info->append ("DBus Receiver ready\n");

            #if 0 // #ifdef JS
            for (QGraphicsItem * item : getScene ()->items())
            {
                QString name = item->toolTip ();
                QAbstractGraphicsShapeItem * shape = dynamic_cast < QAbstractGraphicsShapeItem * > (item);
                if (shape != nullptr)
                {
                    QObject * obj = new JsShape (shape);
                    if (bus.registerObject ("/shape/" + name, obj, QDBusConnection::ExportAllContents))
                        info->append ("ready " + name);
                }
            }
            #endif
}

Receiver::~Receiver()
{
    // info->append ("DBus Receiver finished");
    cout << "DBus Receiver finished" << endl;
}

void Receiver::hello (QString s)
{
    info->append ("Receiver - method hello : " + s);
}

void Receiver::navigateToSlot (const QString & objectName, const QString & signalSignature, const QStringList & parameterNames)
{
    info->append ("Receiver - method navigateToSlot (" + objectName + ", " + signalSignature + ", [" + parameterNames.join (",") + "])" );
}

/* ---------------------------------------------------------------------- */

void callHello (QString msg)
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (bus.isConnected ())
    {
        cout << "BUS" << endl;
        QDBusInterface ifc ("org.example.receiver", "/org/example/ReceiverObject", "org.example.ReceiverInterface", bus);
        if (ifc.isValid ())
        {
            cout << "INTERFACE" << endl;
            ifc.call ("hello", msg);
        }
    }
}

void callNavigateToSlot (const QString & objectName, const QString & signalSignature, const QStringList & parameterNames)
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (bus.isConnected ())
    {
        cout << "BUS" << endl;
        QDBusInterface ifc ("org.example.receiver", "/org/example/ReceiverObject", "org.example.ReceiverInterface", bus);
        if (ifc.isValid())
        {
            cout << "INTERFACE" << endl;
            ifc.call ("navigateToSlot", objectName, signalSignature, parameterNames);
        }
    }
}

/* ---------------------------------------------------------------------- */

#if 0

DbusSendPanel::DbusSendPanel ()
{
    lineEdit = new QLineEdit;
    lineEdit->setText ("abc");

    sendButton = new QPushButton;
    sendButton->setText ("Send");
    connect (sendButton, &QPushButton::clicked, this, &DbusSendPanel::send);

    QVBoxLayout * layout = new QVBoxLayout;
    layout->addWidget (lineEdit);
    layout->addWidget (sendButton);

    QWidget * center = new QWidget;
    center->setLayout (layout);

    setWidget (center);
    setWindowTitle ("DBus Send");
    // resize (640, 480);
}

void DbusSendPanel::send ()
{
    QString text = lineEdit->text();

    QDBusInterface ifc ("org.example.receiver",
                        "/org/example/ReceiverObject"
                        /* , "org.example.ReceiverInterface" */ );

    if (ifc.isValid ())
    {
       ifc.call ("hello", text);
       put ("hello " + ifc.lastError().message());
    }

    QDBusInterface shape ("org.example.receiver",
                          "/shape/obdelnik"
                          /* , "org.example.ShapeInterface" */ );

    if (shape.isValid ())
    {
        shape.call ("setWidth", 40.0);
        put ("setWidth " + shape.lastError().message());

        shape.setProperty ("height", 40);
        put ("height " + shape.lastError().message());

        shape.setProperty ("x", 0);
        put ("x " + shape.lastError().message());

        shape.setProperty ("brushName", "lime");
        put ("brushName " + shape.lastError().message());

        shape.setProperty ("penName", "red");
        put ("penName " + shape.lastError().message());
    }
}

#endif

/* ---------------------------------------------------------------------- */

CLOSE_NAMESPACE

/*
  yum install qt-qdbusviewer
  qdbusviewer, vyhledat org.example.receiver

  nebo

  yum install qt5-qdbusviewer
  qdbusviewer-qt5
*/

// kate: indent-width 1; show-tabs true; replace-tabs true; remove-trailing-spaces all
