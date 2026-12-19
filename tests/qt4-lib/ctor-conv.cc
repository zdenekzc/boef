// ctor-conv.cc - constructors of classes of the source with parameters of classes of Qt: the
// argument is converted by a constructor of the class of Qt (QLatin1String for const QString &,
// Qt::black for const QBrush &), inline T::T outside of the class, new T (other) as a copy,
// QList <T> of such a class (placement new, explicit destructor)
#include <QString>
#include <QList>
#include <QBrush>
#include <stdio.h>
struct KeyName {
    KeyName() { }
    KeyName(int q, QChar n) : qt_key(q), name(n) { }
    KeyName(int q, const QString &n) : qt_key(q), name(n) { }
    int qt_key;
    QString name;
};
class PenP {
public:
    PenP (const QBrush & brush, qreal width, Qt::PenStyle, Qt::PenCapStyle, Qt::PenJoinStyle);
    QBrush brush; qreal width; Qt::PenStyle style;
};
inline PenP::PenP (const QBrush & _brush, qreal _width, Qt::PenStyle penStyle, Qt::PenCapStyle _capStyle, Qt::PenJoinStyle _joinStyle)
    : brush (_brush), width (_width), style (penStyle) { }
class InfoP {
public:
    InfoP ();
    InfoP (const QString & name);
    ~InfoP ();
    QString name; bool isDefault; QList <int> sizes; InfoP * q;
};
InfoP::InfoP () { isDefault = false; q = 0; }
InfoP::InfoP (const QString & n) { name = n; isDefault = true; q = 0; }
InfoP::~InfoP () { }
int main ()
{
    QList <KeyName> l;
    l << KeyName (Qt::CTRL, QLatin1String ("ctrl+")) << KeyName (Qt::SHIFT, QLatin1String ("shift+"));
    l << KeyName (Qt::ALT, QChar ('a'));
    printf ("%d %s %s\n", l.size (), l.at (1).name.toLatin1 ().constData (), l.at (2).name.toLatin1 ().constData ());
    PenP * d = new PenP (Qt::black, 0, Qt::DashLine, Qt::SquareCap, Qt::BevelJoin);
    printf ("%d %d %d\n", d->brush.color ().red (), (int) d->width, (int) d->style);
    InfoP a (QLatin1String ("lp")); a.sizes << 3 << 4;
    InfoP * b = new InfoP (a);
    printf ("%s %d %d\n", b->name.toLatin1 ().constData (), (int) b->isDefault, b->sizes.size ());
    delete b; delete d;
    return 0;
}
