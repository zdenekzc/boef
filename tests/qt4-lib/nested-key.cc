// typedef QMap <Key, T *> in a class of a header with a nested class Key (QFontCache): Key is
// the name of a parameter of the template QMap too; qMapLessThanKey <Key> with its three patterns
#include <nested-key.h>
#include <QChar>
#include <stdio.h>
static int total = 0;
KCache::KCache () : freed (0)
{
    for (int i = 0; i < 5; i ++) { KData * d = new KData; d->ref = i % 2; dataCache.insert (Key (i, 1), d); }
}
KCache::~KCache ()
{
    {
        DataCache::Iterator it = dataCache.begin (),
                           end = dataCache.end ();
        while (it != end) {
            if (it.value ()->ref == 0) { delete it.value (); total ++; }
            ++ it;
        }
    }
    printf ("freed %d\n", total);
}
int KCache::count () const
{
    int n = 0;
    DataCache::ConstIterator it = dataCache.constBegin (), end = dataCache.constEnd ();
    for (; it != end; ++ it) n += it.key ().script;
    return n;
}
static int status_of (const QString & s)
{
    const QLatin1Char zero ('0');
    QChar status (zero);
    int n = 0;
    for (int i = 0; i < s.length (); i ++) if (s.at (i) == status) n ++;
    return n;
}
int main ()
{
    { KCache c; printf ("%d\n", c.count ()); }
    printf ("%d\n", status_of (QString ("a0b00")));
    return 0;
}
