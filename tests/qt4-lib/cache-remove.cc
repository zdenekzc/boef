// QCache <K, T>::remove and relink of the headers: if (typename QHash <Key, Node>::const_iterator (i)
// == hash.constEnd ()) - a functional cast with typename in a condition, not a declaration
#include <QCache>
#include <QString>
#include <stdio.h>
int main ()
{
    QCache <QString, int> cache (10);
    cache.insert (QString::fromLatin1 ("a"), new int (1));
    cache.insert (QString::fromLatin1 ("b"), new int (2));
    int * b = cache.object (QString::fromLatin1 ("b"));   // relink
    bool r1 = cache.remove (QString::fromLatin1 ("a"));
    bool r2 = cache.remove (QString::fromLatin1 ("x"));
    printf ("%d %d %d %d\n", b != 0 ? * b : -1, r1 ? 1 : 0, r2 ? 1 : 0, cache.count ());
    return 0;
}
