// QVector <T>::operator+= (const T &) with a class of the source (pixmaps +=
// QPixmapIconEngineEntry (pixmap, mode, state); of QPixmapIconEngine::addPixmap): not
// operator+= (const QVector <T> &) - the object was taken for a vector (a segmentation fault in
// QIcon::QIcon (const QPixmap &))
#include <QVector>
#include <QList>
#include <QString>
#include <stdio.h>
struct Entry
{
    Entry () : mode (0) { }
    Entry (const QString & n, int m) : name (n), mode (m) { }
    QString name;
    int mode;
};
int main ()
{
    QVector <Entry> entries;
    entries += Entry (QString ("one"), 1);
    Entry two (QString ("two"), 2);
    entries += two;
    QVector <Entry> more;
    more += Entry (QString ("three"), 3);
    entries += more;
    entries << Entry (QString ("four"), 4);
    QList <Entry> list;
    list += two;
    list += Entry (QString ("five"), 5);
    list << two;
    printf ("%d %d", entries.size (), list.size ());
    for (int i = 0; i < entries.size (); i ++) printf (" %s %d", entries.at (i).name.toLatin1 ().constData (), entries.at (i).mode);
    printf (" %s\n", list.at (1).name.toLatin1 ().constData ());
    return 0;
}
