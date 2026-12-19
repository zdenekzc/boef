// new T [n] and delete [] of objects with constructors and destructors (qdir.cpp), a temporary
// object in the arguments of new (qregexp.cpp), a qualified base class in a constructor (qprintengine_pdf.cpp)
#include <QString>
#include <QFileInfo>
#include <stdio.h>
static int live = 0;
struct Counted { int v; Counted () : v (7) { live ++; } ~Counted () { live --; } };
struct SortItem { QString name; QString suffix; QFileInfo item; };
struct Key
{
    QString pattern; int kind;
    Key (const QString & p, int k) : pattern (p), kind (k) { }
};
struct Priv
{
    int eng; Key key;
    Priv (const Key & k) : eng (0), key (k) { }
};
namespace Ns { struct Base { int * p; Base (int * q) : p (q) { } }; }
struct Page : public Ns::Base
{
    int data;
    Page ();
};
Page::Page () : Ns::Base (& data) { data = 5; }
int main ()
{
    int n = 3;
    Counted * c = new Counted [n];
    int sum = c [0].v + c [1].v + c [2].v;
    int during = live;
    delete [] c;
    SortItem * si = new SortItem [n];
    for (int i = 0; i < n; i ++) si [i].name = QString::number (i * 11);
    int len = si [2].name.length () + si [1].suffix.length ();
    delete [] si;
    Priv * p = new Priv (Key (QString::fromLatin1 ("abc"), 4));
    Page page;
    printf ("%d %d %d %d %d %d %d\n", sum, during, live, len, p->key.pattern.length (), p->key.kind, * page.p);
    delete p;
    return 0;
}
