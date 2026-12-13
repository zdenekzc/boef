#include <QtCore/qvector.h>
#include <QtCore/qpair.h>
#include <QtCore/qalgorithms.h>
#include <QtCore/qnamespace.h>
#include <QtCore/qstring.h>
#include <QtCore/qlist.h>
#include <QtCore/qpoint.h>
typedef QPair<QString *, int> TreePair;
struct TreeModel
{
    Qt::ItemFlags itemFlags;
    static bool itemLessThan (const TreePair & left, const TreePair & right);
    static bool itemGreaterThan (const TreePair & left, const TreePair & right);
    static int sortItems (QVector<TreePair> & sorting, Qt::SortOrder order);
    int enabled () const;
};
int tree_entries (const QString & a, const QString & b);
double tree_points (int k);
