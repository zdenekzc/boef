#include "tforeach.h"
QStringList words (const QString & text) { return text.split (QLatin1Char (' ')); }
int total (const QList <int> & l) { int s = 0; foreach (int id, l) s += id; return s; }
int lengths (const QString & text)
{
    int s = 0;
    foreach (QString w, words (text)) {
        if (w.isEmpty ()) continue;
        if (w == QLatin1String ("stop")) break;
        s = s * 10 + w.length ();
    }
    QStringList copy = words (text);
    QStringList other (copy);
    other.append (QString::fromLatin1 ("x"));
    return s * 100 + copy.size () * 10 + other.size ();
}
int nested (const QVector <QStringList> & v)
{
    int n = 0;
    Q_FOREACH (const QStringList & list, v)
        foreach (const QString & item, list)
            n += item.length ();
    return n;
}
// (the instances of at () and size () that the loops of cmm call: used here, so the object of g++ has them)
int first (const QList <int> & l, const QStringList & s, const QVector <QStringList> & v) { return l.size () + l.at (0) + s.size () + s.at (0).length () + v.size () + v.at (0).size (); }
namespace { int twice (int x) { return 2 * x; } }
int more (int n)
{
    extern int tforeach_base;
    extern int tforeach_add (int a, int b);
    int s = 0;
    for (int i = 0, last = 1; i < n; i ++) { s += i * last; last = twice (last); }
    return tforeach_add (s, tforeach_base);
}
