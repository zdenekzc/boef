// a pointer to an object given to a constructor of a class of the source whose parameter is a
// pointer to the second base of the object (QBoxLayoutItem (QLayoutItem * it, int stretch) with a
// QLayout * - QBoxLayout::addLayout: new QBoxLayoutItem (layout, stretch)): the offset of the base
// is added, also for new, for a local object and for a member initializer. (item->
// expandingDirections () was called with a pointer to the whole layout: a segmentation fault in
// QStatusBar of qedit was not this, but: the thunk of a method whose result goes through a hidden
// pointer - Qt::Orientations expandingDirections () const, a QRectF - moves this in rsi.)
#include <ctor-second-base.h>
#include <QList>
#include <stdio.h>
LObject::LObject () : objectData (1) { }
LObject::~LObject () { }
LItem::~LItem () { }
int LItem::kind () const { return 0; }
LLayout::LLayout (int d) : m_d (d) { }
int LLayout::directions () const { return m_d; }
int LLayout::kind () const { return 1; }
Qt::Orientations LLayout::expanding () const { return m_d > 3 ? Qt::Horizontal | Qt::Vertical : Qt::Orientations (Qt::Vertical); }
QRectF LLayout::area () const { return QRectF (m_d, 2 * m_d, 10, 20); }
LBox::LBox (int d) : LLayout (d) { }
int LBox::directions () const { return m_d * 10; }
struct BoxItem
{
    BoxItem (LItem * it, int stretch_ = 0) : item (it), stretch (stretch_) { }
    LItem * item;
    int stretch;
};
struct Holder
{
    Holder (LBox * box) : first (box, 5), second (box) { }
    BoxItem first;
    LItem * second;
};
static int sum (const QList <BoxItem *> & list)
{
    int s = 0;
    for (int i = 0; i < list.size (); i ++) s += list.at (i)->item->directions () * 100 + list.at (i)->item->kind () + list.at (i)->stretch;
    return s;
}
int main ()
{
    LBox * box = new LBox (3);
    LLayout * layout = new LLayout (4);
    QList <BoxItem *> list;
    BoxItem * it = new BoxItem (box, 7);
    list.append (it);
    list.append (new BoxItem (layout));
    BoxItem local (box, 2);
    Holder holder (box);
    LBox * none = 0;
    BoxItem empty (none);
    printf ("%d %d %d %d %d %d\n", sum (list), local.item->directions (), holder.first.item->directions () + holder.first.stretch,
            holder.second->directions (), (int) (empty.item == 0), it->item->kind ());
    LItem * i1 = box;
    LItem * i2 = layout;
    printf ("%d %d %.0f %.0f\n", (int) i1->expanding (), (int) i2->expanding (), i1->area ().x (), i2->area ().y ());
    return 0;
}
