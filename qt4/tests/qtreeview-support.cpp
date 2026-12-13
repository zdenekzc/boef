// The fallback g++ object does not emit this const inline instance used by cmm.
#include <QtCore/QVector>
#include <QtCore/QStack>
#include <QtCore/QPersistentModelIndex>
#include <QtGui/QTreeView>
#include "qtreeview_p.h"

template const QTreeViewItem & QVector <QTreeViewItem>::operator [] (int) const;
