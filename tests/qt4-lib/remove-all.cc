// QList <T>::removeAll ((n = reinterpret_cast <Node *> (p.at (i)))->t (): member of an assignment in
// parentheses) and QHash with pointer keys (qHash called in findNode after other qHash were renamed)
#include <QList>
#include <QHash>
#include <QString>
#include <QModelIndex>
#include <stdio.h>
struct Item { int v; };
int main ()
{
    Item a, b, c;
    a.v = 1; b.v = 2; c.v = 3;
    QList <Item *> list;
    list.append (&a); list.append (&b); list.append (&a); list.append (&c);
    int n = list.removeAll (&a);
    QList <QString> names;
    names.append (QString::fromLatin1 ("x")); names.append (QString::fromLatin1 ("y")); names.append (QString::fromLatin1 ("x"));
    int m = names.removeAll (QString::fromLatin1 ("x"));
    QHash <Item *, int> h;
    h.insert (&b, 20); h.insert (&c, 30);
    printf ("%d %d %d %d %d %d\n", n, list.size (), list.at (0)->v, m, names.size (), h.value (&b) + h.value (&c) + h.value (&a));
    return 0;
}
