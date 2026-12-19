// def (d) in the initializer of a constructor of a class of the source, with a member of a class
// of a header that has no declared copy constructor and is not copied as bytes (two QStrings):
// its implicit copy constructor (the bytes were copied - free(): invalid pointer at the end)
#include <map-header-key.h>
#include <stdio.h>
int * MCache::find (const Key & key) const { return 0; }
void MCache::insert (const Key & key, int * data) { }
struct SK
{
    SK (const MDef & d, const QString & n) : def (d), name (n), k (3) { }
    MDef def;
    QString name;
    int k;
};
int main ()
{
    MDef def;
    def.family = QString ("Sans");
    QString n ("name");
    {
        SK a (def, n);
        SK b (a);
        printf ("%d %d %s\n", (int) def.family.isDetached (), (int) n.isDetached (), b.def.family.toLatin1 ().constData ());
    }
    printf ("%d %d\n", (int) def.family.isDetached (), (int) n.isDetached ());
    return 0;
}
