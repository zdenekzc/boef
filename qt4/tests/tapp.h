#include <QtCore/qset.h>
#include <QtCore/qpointer.h>
#include <QtCore/qobject.h>
#include <QtCore/qstring.h>
#include <QtCore/qstringlist.h>
#include <QtCore/qcoreevent.h>
// (as qwindowdefs.h: the template declared again after its definition, a typedef of its instance,
// and an instance of another template that names it - QSet <T>::toList ())
template<typename T> class QList;
typedef QList<QObject *> AppList;
template<class V> class QSet;
typedef QSet<QObject *> AppSet;
#define APP_INIT(name) do { extern int app_init_ ## name (); app_init_ ## name (); } while (0)
class App
{
public:
    QString appName () const;
    static AppList all (AppSet * created, AppList * mapped);
    static int init ();
    static int event (QObject * target, int type, const QString & text);
    static int clicks (QObject * o);
    static QString dataDir (int id);
    static int names (const char * name);
};
