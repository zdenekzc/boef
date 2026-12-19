// QAbstractItemViewPrivate::indexForIterator of qabstractitemview_p.h (Qt 4.4.3): a conversion
// operator called by its name in an inline method - (* it).first.operator const QModelIndex & ()
#include <QList>
#include <QPair>
#include <QPersistentModelIndex>
typedef QList <QPair <QPersistentModelIndex, int> > ConvOpContainer;
typedef ConvOpContainer::const_iterator ConvOpConstIterator;
typedef ConvOpContainer::iterator ConvOpIterator;
class ConvOpHolder
{
public:
    ConvOpContainer editors;
    inline QModelIndex indexForIterator (const ConvOpIterator & it) const {
        return (* it).first.operator const QModelIndex & ();
    }
    inline int editorForIterator (const ConvOpIterator & it) const {
        return (* it).second;
    }
    inline QModelIndex indexForIterator (const ConvOpConstIterator & it) const {
        return (* it).first.operator const QModelIndex & ();
    }
    int sum ();
    int constSum () const;
};
