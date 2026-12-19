// QApplicationPrivate of qapplication_p.h: static data members that are objects
#include <QString>
#include <QSize>
#include <QPalette>
class StaticHolder
{
public:
    static QString styleSheet;
    static QString * styleOverride;
    static QSize strut;
    static int count;
    static QString name ();
};
