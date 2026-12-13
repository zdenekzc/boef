#include "tqbool.h"
// a QBool (QStringList::contains, QString::contains) given for a bool parameter, returned as a
// bool and stored to a bool variable
int Eff::test (const QStringList & l)
{
    setEnabled (1, l.contains (QLatin1String ("general")));
    setEnabled (2, l.contains (QLatin1String ("missing")));
    setEnabled (4, l.contains (QLatin1String ("FADEMENU"), Qt::CaseInsensitive));
    bool b = l.contains (QLatin1String ("animatemenu"));
    if (b) setEnabled (8);
    return count;
}
bool Eff::has (const QString & s, const char * part) { return s.contains (QLatin1String (part)); }
