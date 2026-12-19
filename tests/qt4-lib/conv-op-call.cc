// a conversion operator called by its name, x.operator const QModelIndex & (), in an inline
// method of a class of a header (QAbstractItemViewPrivate::indexForIterator: its body was not
// read, the method was left to the library without a message)
#include <conv-op-call.h>
#include <QStringListModel>
#include <QStringList>
#include <stdio.h>
int ConvOpHolder::sum ()
{
    int s = 0;
    for (ConvOpIterator it = editors.begin (); it != editors.end (); ++ it)
        s += 10 * indexForIterator (it).row () + editorForIterator (it);
    return s;
}
int ConvOpHolder::constSum () const
{
    int s = 0;
    for (ConvOpConstIterator it = editors.constBegin (); it != editors.constEnd (); ++ it)
        s += indexForIterator (it).row ();
    return s;
}
int main ()
{
    QStringListModel model (QStringList () << "a" << "b" << "c" << "d");
    ConvOpHolder h;
    h.editors.append (qMakePair (QPersistentModelIndex (model.index (1, 0)), 3));
    h.editors.append (qMakePair (QPersistentModelIndex (model.index (3, 0)), 4));
    printf ("%d %d\n", h.sum (), h.constSum ());
    return 0;
}
