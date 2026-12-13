// compiled by cmm: tables declared with their structure, T (x) in a for header, qobject_cast after
// a call of its explicit specialization
#include <QtGui/QtGui>
#include <stdio.h>
static const struct { const char * typeName; int type; } types [] = { { "void", 0 }, { "bool", 1 }, { "int", 2 }, { 0, 0 } };
static const struct RGBData { uint value; const char * name; } rgbTbl [] = { { 10, "red" }, { 20, "green" } };
const struct QUCC { quint32 character; quint32 type; } qtab [3] = { { 1, 2 }, { 3, 4 }, { 5, 6 } };
static const int rgbTblSize = sizeof (rgbTbl) / sizeof (RGBData);
int s1_find (const char * n) { for (int i = 0; types [i].typeName; i ++) if (qstrcmp (types [i].typeName, n) == 0) return types [i].type; return -1; }
int s1_sum ()
{
    static const struct { quint16 u; quint16 index; } map [3] = { { 1, 10 }, { 2, 20 }, { 3, 30 } };
    int n = 0;
    for (int i = 0; i < 3; i ++) n += map [i].u * map [i].index;
    for (int i = 0; i < rgbTblSize; i ++) n += rgbTbl [i].value + qstrlen (rgbTbl [i].name);
    return n + qtab [2].type + (int) sizeof (qtab);
}
int c1 (int a, int b) { int n = 0; for ( ; int (a) != b; -- a) n ++; for (int i = 0; int (i) < 3; i ++) n += 10; for (int i = 0; i < 2; i += int (1)) n += 100; return n; }
int w1 (QObject * o)
{
    int n = 0;
    if (QWidget * w = qobject_cast<QWidget *>(o)) n += w->width ();
    if (QProgressBar *bar = qobject_cast<QProgressBar *>(o)) { n += 1000 * bar->value (); }
    if (qobject_cast<QTextEdit*>(o)) n += 5;
    if (qobject_cast<QWidget*>(o)) n += 100000;
    QString a ("x"), b ("yy"); qSwap (a, b); int i = 1, j = 2; qSwap (i, j);
    return n + a.size () * 1000000 + i * 10000000;
}
// (delete of an object with a conversion to a pointer, an object as a condition in an expression)
#include "ttable.h"
D3::D3 () { map = new QByteArray ("abcd"); obj = new QObject; }
D3::~D3 () { delete map; delete obj; }
int D3::get () { QByteArray * m = map; int k = 3; return m->size () + (obj ? 10 : 0) + k * (obj && m ? 100 : 1) + k * (! obj ? 7 : 1000); }
// (qFindChild with a default value of its declaration, qFindChildren, local types with variables)
int k1_child (QObject * w) { QTimer * e = qFindChild<QTimer *>(w); QThread * b = qFindChild<QThread *>(w, "ok"); QThread * c = qFindChild<QThread *>(w, "no"); return (e ? 1 : 0) + (b ? 10 : 0) + (c ? 100 : 0); }
int k1_children (QObject * q) { QList<QThread*> list = qFindChildren<QThread*>(q); return list.size (); }
int k1_local (int a)
{
    enum { None, Px, Ex } unit = None;
    union { double d; quint64 u; } v;
    struct Pt { int x; int y; } p, * q;
    if (a > 1) unit = Ex;
    v.u = 0; v.d = 1.0;
    p.x = a; p.y = 2; q = & p;
    return int (unit) + (v.u != 0 ? 10 : 0) + q->x * 100 + (int) sizeof (v);
}
// (default arguments and member initializers with temporaries, bases without virtual methods, (int) obj)
static int len (const QString & s = QString ("xyz"), int k = 1) { return s.size () * k; }
struct K { K () : name (QLatin1String ("abc")), n (len (QString ("ab")) + len ()) { } QString name; int n; };
int e1 () { K k; return k.name.size () * 100 + k.n * 10 + len (); }
class N1Data : public QSharedData { public: N1Data () : n (5) { } N1Data (const N1Data & o) : QSharedData (o), n (o.n), name (o.name) { } int n; QString name; };
class N1Key : public QString { public: N1Key () : QString (), pos (-1) { } N1Key (const QString & s, int p = 7) : QString (s), pos (p) { } int pos; };
class N1List : public QList <QObject *> { public: int extra; N1List () : extra (3) { } ~N1List () { extra = 0; } };
int n1 ()
{
    N1Data * d = new N1Data; d->name = "abc"; d->ref.ref (); N1Data * e = new N1Data (*d);
    N1Key k (QString ("hello")), z; N1List l; l.append (0); l.append (0);
    printf ("%d %d %d %d | %d %d %d | %d %d | %d %d %d\n", d->n, e->name.size (), (int) d->ref, (int) e->ref, k.size (), k.pos, z.pos, l.size (), l.extra, (int) sizeof (N1Data), (int) sizeof (N1Key), (int) sizeof (N1List));
    int r = 0;
    delete d; delete e;
    return r;
}
