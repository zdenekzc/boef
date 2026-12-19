// QMap with a key that is a nested class of a header without a declared copy constructor
// (QMap <QFontCache::Key, QFontEngineData *> of qfont.cpp): new (& node->key) Key (akey) of
// QMap <Key, T>::node_create is the implicit copy constructor - the implicit operator = was
// called with the memory of the new node as its target (QString::operator= of a QString that
// was not constructed: a segmentation fault in QFontCache::insertEngineData)
#include <map-header-key.h>
#include <stdio.h>
int * MCache::find (const Key & key) const
{
    DataCache::ConstIterator it = dataCache.find (key), end = dataCache.end ();
    if (it == end) return 0;
    return * it;
}
void MCache::insert (const Key & key, int * data)
{
    dataCache.insert (key, data);
}
int main ()
{
    static int values [3] = { 10, 20, 30 };
    MCache cache;
    MDef def;
    def.family = QString ("Sans");
    def.pixelSize = 12;
    MCache::Key k1 (def, 0, 0);
    cache.insert (k1, values);
    def.family = QString ("Serif");
    cache.insert (MCache::Key (def, 0), values + 1);
    cache.insert (MCache::Key (def, 3), values + 2);
    int * a = cache.find (k1);
    int * b = cache.find (MCache::Key (def, 3));
    int * c = cache.find (MCache::Key (def, 4));
    MCache::Key copy (k1);
    MCache::Key other;
    other = copy;
    printf ("%d %d %d %d %d %s %d\n", cache.dataCache.size (), a ? * a : -1, b ? * b : -1, c ? * c : -1,
            (int) (other == k1), other.def.family.toLatin1 ().constData (), (int) k1.def.family.isDetached ());
    return 0;
}
