// temporaries and conditional temporaries in the initializers of a constructor (QSettings (QObject *) of qsettings.cpp)
#include <QObject>
#include <QString>
class LsPriv { public: QString org, app; static LsPriv * create (int f, const QString & org, const QString & app) { LsPriv * p = new LsPriv; p->org = org; p->app = app; return p; } };
class LsSettings
{
public:
    LsSettings (const QString & name, int scope);
    int length () const;
    LsPriv * d;
private:
    struct Holder { Holder (LsPriv * p) : p (p) { } LsPriv * p; } h;
};

#include <stdio.h>
static QString orgName (const QString & n) { return n; }
static QString orgDomain () { return QString::fromLatin1 ("domain"); }
LsSettings::LsSettings (const QString & name, int scope)
    : d (LsPriv::create (scope, orgName (name).isEmpty () ? orgDomain () : orgName (name), QString::fromLatin1 ("app"))),
      h (LsPriv::create (scope, orgName (name).isEmpty () ? orgDomain () : orgName (name), QString::fromLatin1 ("x")))
{
}
int LsSettings::length () const { return d->org.length () * 10 + h.p->org.length (); }
int main ()
{
    LsSettings a (QString::fromLatin1 ("ab"), 1), b (QString (), 2);
    printf ("%d %d\n", a.length (), b.length ());
    return 0;
}
