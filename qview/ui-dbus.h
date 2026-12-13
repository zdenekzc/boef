/* ui-dbus.h */

#ifndef UI_DBUS_H
#define UI_DBUS_H

#include <QObject>
#include <QTextEdit>

#include "ifc.h"

OPEN_NAMESPACE

/* ---------------------------------------------------------------------- */

class Receiver : public QObject
{
   Q_OBJECT
   Q_CLASSINFO ("D-Bus Interface", "org.example.ReceiverInterface")

   public:
      explicit Receiver (QWidget * parent, QTextEdit * info_param);
      ~Receiver();

   public slots:
       Q_SCRIPTABLE void hello (QString s);
       Q_SCRIPTABLE void navigateToSlot (const QString & objectName, const QString & signalSignature, const QStringList & parameterNames);

   private:
      QTextEdit * info;
};

/* ---------------------------------------------------------------------- */

void callHello (QString msg);
void callNavigateToSlot (const QString & objectName, const QString & signalSignature, const QStringList & parameterNames);

/* ---------------------------------------------------------------------- */

CLOSE_NAMESPACE

#endif // UI_DBUS_H
