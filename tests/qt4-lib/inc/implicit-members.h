// implicit members of classes of a header: operator = of a polymorphic class (QMouseEvent::operator=,
// a QEvent), the copy constructor, operator = and destructor of a class with an array of objects
// (QDockAreaLayout: QDockAreaLayoutInfo docks [4])
#include <QString>
#include <QList>
struct Ev
{
    int type;
    Ev (int t) : type (t) { }
    virtual ~Ev () { }
    virtual int kind () const { return 1; }
};
struct MouseEv : Ev
{
    int x;
    QString name;
    MouseEv (int t, int a) : Ev (t), x (a), name (QString::fromLatin1 ("m")) { }
    virtual int kind () const { return 2; }
};
struct WheelEv : MouseEv
{
    WheelEv () : MouseEv (5, 6) { }
    virtual int kind () const { return 3; }
};
struct Info
{
    QList <int> items;
    QString title;
};
struct Area
{
    int sep;
    Info docks [3];
    QString label;
};
