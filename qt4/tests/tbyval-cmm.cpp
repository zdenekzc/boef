#include "tbyval.h"
// objects of a class with constructors passed by value: the caller makes a copy, the callee can
// change it (QETWidget::repaintDecoration (QRegion r, bool post) of qapplication_qws.cpp)
class Deco : public QObject
{
public:
    int total;
    void repaint (QString r, bool post);
    void add (QString s) { total += s.size (); }
};
void Deco::repaint (QString r, bool post)
{
    r += QLatin1String ("-x");
    if (!r.isEmpty ()) total += r.size () * (post ? 10 : 1);
}
int bv_cmm (QString s, int k)
{
    for (int i = 0; i < k; i ++) s += QLatin1String ("+");
    if (k > 2) return s.size ();
    s = s + s;
    return s.size ();
}
int bv_test (const QString & s)
{
    Deco * d = new Deco; d->total = 0;
    QString r = s;
    d->repaint (r, false);
    d->repaint (s + s, true);
    d->add (r);
    int t = d->total + r.size () * 1000;
    t += bv_gxx (r) * 10000 + r.size () * 100000;
    t += bv_cmm (r, 1) * 1000000 + r.size () * 10000000;
    delete d;
    return t;
}
