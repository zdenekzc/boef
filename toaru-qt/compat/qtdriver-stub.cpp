/* Constructors of the Linux QWS drivers that are not compiled for ToaruOS.
   QWS_DISPLAY=cmfb, QWS_KEYBOARD=none, QWS_MOUSE_PROTO=none: these are never created,
   the symbols only have to exist for the driver factories to link. */
#include <QtCore/QString>

class QLinuxFbScreen { public: QLinuxFbScreen (int); };
QLinuxFbScreen::QLinuxFbScreen (int) { }

class QMultiScreen { public: QMultiScreen (int); };
QMultiScreen::QMultiScreen (int) { }

class QWSTtyKeyboardHandler { public: QWSTtyKeyboardHandler (const QString &); };
QWSTtyKeyboardHandler::QWSTtyKeyboardHandler (const QString &) { }

class QWSLinuxTPMouseHandler { public: QWSLinuxTPMouseHandler (const QString &, const QString &); };
QWSLinuxTPMouseHandler::QWSLinuxTPMouseHandler (const QString &, const QString &) { }

class QWSPcMouseHandler { public: QWSPcMouseHandler (const QString &, const QString &); };
QWSPcMouseHandler::QWSPcMouseHandler (const QString &, const QString &) { }
