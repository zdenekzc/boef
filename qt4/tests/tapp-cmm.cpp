#include "tapp.h"
static QString appName = QLatin1String ("tapp");
static int app_counter = 0;
// ::name in a method with a member of the same name
QString App::appName () const { return ::appName; }
AppList App::all (AppSet * created, AppList * mapped)
{
    AppList list;
    if (mapped)
        list += *mapped;
    if (created)
        list += created->toList ();
    return list;
}
// extern in a block, written in the source and made by a macro
int App::init ()
{
    APP_INIT (first);
    if (app_counter == 0) {
        extern int app_init_second ();
        app_counter = app_init_second ();
    }
    return app_counter;
}
// int (x) among the arguments of the constructor of a local variable
int App::event (QObject * target, int type, const QString & text)
{
    QTimerEvent e (int (text.length ()) + type);
    return e.timerId () + (target ? 1000 : 0);
}
// a class of the source with an implicit constructor, its method called through a QPointer
class Clicker : public QObject
{
public:
    int count;
    bool raiseOnClick () { count ++; return count > 1; }
};
int App::clicks (QObject * o)
{
    Clicker * c = new Clicker; c->count = 0;
    QPointer<Clicker> widget = c;
    int r = 0;
    if (widget->raiseOnClick ()) r += 1;
    if (widget->raiseOnClick ()) r += 10;
    r += widget->count * 100;
    delete c;
    return r + (widget ? 1000 : 0);
}
// static objects in functions: constructed at the first pass, kept between the calls
QString App::dataDir (int id)
{
    static QString result;
    if (!result.isEmpty())
        return result;
    result = QString(QLatin1String("/tmp/dir-%1")).arg(id);
    return result;
}
int App::names (const char * name)
{
    static QStringList names;
    static QString prefix (QLatin1String ("n:"));
    names << prefix + QLatin1String (name);
    return names.size () * 100 + names.last ().size ();
}
