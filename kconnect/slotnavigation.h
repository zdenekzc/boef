#ifndef CONNECT_SLOTNAVIGATION_H
#define CONNECT_SLOTNAVIGATION_H

#include <QString>
#include <QStringList>

class QUrl;

namespace ConnectModule
{

/* Najde Qt auto-connect slot ve zdrojich KDevelopu, nebo vytvori jeho
   deklaraci a definici. Vysledna zprava je urcena pro panel KConnect. */
bool navigateToSourceSlot (const QUrl & uiUrl,
                           const QString & objectName,
                           const QString & signalSignature,
                           const QStringList & parameterNames,
                           QString * resultMessage);

} // namespace ConnectModule

#endif // CONNECT_SLOTNAVIGATION_H
