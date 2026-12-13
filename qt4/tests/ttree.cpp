// ttree-cmm.cpp by cmm (test-cmm.sh)
#include "ttree.h"
#include <stdio.h>
int main ()
{
    QString names [5]; const char * t [5] = { "pear", "apple", "fig", "apple", "kiwi" };
    QVector<TreePair> v;
    for (int i = 0; i < 5; i ++) { names [i] = QLatin1String (t [i]); v << TreePair (& names [i], i); }
    int n = TreeModel::sortItems (v, Qt::AscendingOrder);
    printf ("%d:", n); for (int i = 0; i < v.size (); i ++) printf (" %s%d", v.at (i).first->toLatin1 ().constData (), v.at (i).second); printf ("\n");
    TreeModel::sortItems (v, Qt::DescendingOrder);
    for (int i = 0; i < v.size (); i ++) printf (" %s%d", v.at (i).first->toLatin1 ().constData (), v.at (i).second); printf ("\n");
    TreeModel m; m.itemFlags = Qt::ItemIsEnabled | Qt::ItemIsSelectable; printf ("%d ", m.enabled ());
    m.itemFlags = Qt::ItemIsEditable; printf ("%d\n", m.enabled ());
    printf ("%d\n", tree_entries (QLatin1String ("abc"), QLatin1String ("defgh")));
    printf ("%g\n", tree_points (3));
    return 0;
}
