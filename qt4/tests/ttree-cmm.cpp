#include "ttree.h"
// qStableSort with a variable of a typedef of a pointer to a function, iterators over elements of
// 16 bytes (their difference), flags.testFlag (f) - qtreewidget.cpp
typedef bool(*LessThan)(const QPair<QString*,int>&,const QPair<QString*,int>&);
bool TreeModel::itemLessThan (const TreePair & left, const TreePair & right) { return *(left.first) < *(right.first); }
bool TreeModel::itemGreaterThan (const TreePair & left, const TreePair & right) { return *(right.first) < *(left.first); }
int TreeModel::sortItems (QVector<TreePair> & sorting, Qt::SortOrder order)
{
    LessThan compare = (order == Qt::AscendingOrder ? &itemLessThan : &itemGreaterThan);
    qStableSort(sorting.begin(), sorting.end(), compare);
    return int (sorting.end () - sorting.begin ());
}
int TreeModel::enabled () const
{
    const bool enable = itemFlags.testFlag(Qt::ItemIsEnabled);
    return (enable ? 1 : 0) + (itemFlags.testFlag (Qt::ItemIsEditable) ? 10 : 0);
}
// a structure of the source with a member of a class of C++, copied (QShortcutEntry of qshortcutmap.cpp)
struct TreeEntry
{
    TreeEntry () : id (0) { }
    TreeEntry (const QString & k, int i) : key (k), id (i) { }
    QString key;
    int id;
};
int tree_entries (const QString & a, const QString & b)
{
    QList<TreeEntry> list;
    list << TreeEntry (a, 1) << TreeEntry (b, 2);
    TreeEntry none;
    int sum = none.id + none.key.size ();
    for (int i = 0; i < list.size (); i ++) {
        TreeEntry entry = list.at (i);
        entry.key += QLatin1String ("!");
        sum += entry.key.size () * 10 + entry.id + list.at (i).key.size () * 1000;
    }
    return sum;
}
// local arrays of objects of classes of C++ without destructors (QPoint points [4]; of qmenu.cpp)
double tree_points (int k)
{
    QPoint pts [4];
    QPointF f [3];
    double sum = pts [3].x () + f [2].y ();   // the default constructors: zeros
    for (int i = 0; i < 4; i ++) pts [i] = QPoint (i, i * k);
    for (int i = 0; i < 3; i ++) f [i] = QPointF (pts [i + 1]) * 0.5;
    for (int i = 0; i < 3; i ++) sum += f [i].x () + f [i].y () * 10 + pts [i].manhattanLength () * 100;
    return sum;
}
