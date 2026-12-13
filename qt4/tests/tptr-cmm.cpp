// compiled by cmm: calls through pointers to functions with object results, ::f (x)
#include <QtGui/QtGui>
#include "tptr.h"
static QByteArray enc1 (const QString & f) { return f.toLatin1 (); }
P1::Fn P1::encoder = enc1;
static QSize twice (const QSize & s) { return QSize (s.width () * 2, s.height () * 2); }
P1::Gn P1::sizer = twice;
QByteArray P1::encode (const QString & s) { return (*P1::encoder) (s); }
int P1::len (const QString & s) { return (*encoder) (s).size () + encoder (s).size (); }
int P1::area (const QSize & s) { QSize r = (*sizer) (s); return r.width () * r.height () + sizer (s).width (); }
static int scroll (const QRect & r, int k) { return r.width () * k; }
static int scroll (int a) { return a + 1000; }
int S1::scroll (const QRect & r) { return ::scroll (r, 3) + ::scroll (5); }
// (constructors of a library class with types of the class in the parameters, a private class of the source)
class Y1P
{
public:
    Y1P (const QString & path, const QStringList & nf, QDir::Filters filters, Y1::IFlags flags);
    ~Y1P ();
    QString path; int n; Y1 * q;
};
Y1P::Y1P (const QString & path, const QStringList & nf, QDir::Filters filters, Y1::IFlags flags) : path (path), n (int (filters) * 100 + int (flags) * 10 + nf.size ()) { }
Y1P::~Y1P () { }
Y1::Y1 (const QDir & dir, IFlags flags) : d (new Y1P (dir.path (), dir.nameFilters (), dir.filter (), flags)) { d->q = this; }
Y1::Y1 (const QString & path, QDir::Filters filters, IFlags flags) : d (new Y1P (path, QStringList (QLatin1String ("*")), filters, flags)) { d->q = this; }
Y1::~Y1 () { delete d; }
int Y1::get () { return d->n + d->path.size () * 10000; }
// (implicit copy constructors: made by cmm)
QPair <QString, int> i1_pair (const QString & s) { QPair <QString, int> p (s, s.size ()); return p; }
I1 i1_make (const QString & s) { I1 x; x.name = s; x.n = 7; x.list << s << s; x.pos = QPoint (1, 2); return x; }
int i1_use (const I1 & a) { I1 b = a; I1 c (b); c.name += "!"; return c.name.size () * 100 + b.list.size () * 10 + c.pos.y () + c.n; }
