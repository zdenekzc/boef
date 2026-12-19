// QObject, QLayoutItem and QLayout / QBoxLayout: a class with two bases with virtual methods;
// the methods of the second base are overridden in the derived classes
#include <QtCore/qnamespace.h>
#include <QRectF>
class LObject { public: LObject (); virtual ~LObject (); int objectData; };
class LItem
{
public:
    virtual ~LItem ();
    virtual int directions () const = 0;
    virtual int kind () const;
    // (results through a hidden pointer: this is the second argument - the thunks of the
    // derived classes move that one)
    virtual Qt::Orientations expanding () const = 0;
    virtual QRectF area () const = 0;
};
class LLayout : public LObject, public LItem
{
public:
    LLayout (int d);
    virtual int directions () const;
    virtual int kind () const;
    virtual Qt::Orientations expanding () const;
    virtual QRectF area () const;
    int m_d;
};
class LBox : public LLayout
{
public:
    LBox (int d);
    virtual int directions () const;
};
