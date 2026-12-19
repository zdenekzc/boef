// QMap with a key that is a class of the source derived from QString with more members
// (QMap <QSettingsKey, QByteArray> of qsettings.cpp: class QSettingsKey : public QString
// { QString theOriginalKey; int theOriginalKeyPosition; }) - begin, end, upperBound, key (),
// value (), erase, as in QConfFileSettingsPrivate::ensureSectionParsed
#include <QMap>
#include <QString>
#include <QByteArray>
#include <stdio.h>
class SKey : public QString
{
public:
    inline SKey (const QString & key, Qt::CaseSensitivity cs, int position = -1)
         : QString (key), theOriginalKey (key), theOriginalKeyPosition (position)
    {
        if (cs == Qt::CaseInsensitive)
            QString::operator= (toLower ());
    }
    inline QString originalCaseKey () const { return theOriginalKey; }
    inline int originalKeyPosition () const { return theOriginalKeyPosition; }
private:
    QString theOriginalKey;
    int theOriginalKeyPosition;
};
typedef QMap <SKey, QByteArray> SMap;
struct Conf
{
    int before;
    SMap sections;
    SMap parsed;
};
static void parse (Conf * conf, const SKey & key)
{
    if (conf->sections.isEmpty ())
        return;
    SMap::iterator i;
    int indexOfSlash = key.indexOf (QLatin1Char ('/'));
    if (indexOfSlash != -1) {
        i = conf->sections.upperBound (key);
        if (i == conf->sections.begin ())
            return;
        -- i;
        if (i.key ().isEmpty () || ! key.startsWith (i.key ()))
            return;
    } else {
        i = conf->sections.begin ();
        if (i == conf->sections.end () || ! i.key ().isEmpty ())
            return;
    }
    printf ("parse [%s] %s (%s %d)\n", i.key ().toLatin1 ().constData (), i.value ().constData (),
            i.key ().originalCaseKey ().toLatin1 ().constData (), i.key ().originalKeyPosition ());
    conf->parsed.insert (i.key (), i.value ());
    conf->sections.erase (i);
}
int main ()
{
    Conf conf;
    conf.before = 1;
    parse (& conf, SKey (QString ("a"), Qt::CaseInsensitive));
    QByteArray & general = conf.sections [SKey (QString (), Qt::CaseInsensitive, 0)];
    general += "x=1";
    conf.sections [SKey (QString ("Qt/"), Qt::CaseInsensitive, 1)] += "style=plastique";
    conf.sections [SKey (QString ("Other/"), Qt::CaseInsensitive, 2)] += "k=v";
    printf ("%d %d %d\n", (int) sizeof (SKey), conf.sections.size (), (int) conf.sections.contains (SKey (QString ("QT/"), Qt::CaseInsensitive)));
    parse (& conf, SKey (QString ("Qt/style"), Qt::CaseInsensitive));
    parse (& conf, SKey (QString ("font"), Qt::CaseInsensitive));
    parse (& conf, SKey (QString ("Zeta/x"), Qt::CaseInsensitive));
    parse (& conf, SKey (QString ("font"), Qt::CaseInsensitive));
    printf ("%d %d\n", conf.sections.size (), conf.parsed.size ());
    for (SMap::const_iterator it = conf.sections.constBegin (); it != conf.sections.constEnd (); ++ it)
        printf ("left [%s] %s\n", it.key ().toLatin1 ().constData (), it.value ().constData ());
    return 0;
}
