// the implicit copy constructor of a polymorphic class of a header (QBitmap (const QBitmap &): a
// QPixmap) with a member of a class with a copy constructor
#include <QString>
struct Shape
{
    QString name;
    Shape () : name (QString::fromLatin1 ("shape")) { }
    virtual ~Shape () { }
    virtual int kind () const { return 1; }
};
struct Circle : Shape
{
    int r;
    Circle (int x) : r (x) { }
    virtual int kind () const { return 2; }
};
struct BigCircle : Circle
{
    BigCircle () : Circle (9) { }
    virtual int kind () const { return 3; }
};
