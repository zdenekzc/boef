// a local anonymous union (QHashData::detach_helper of qhash.cpp) and QHash with pointers as keys
// (qHash <T> (const T *) calls the inline qHash (quintptr) of the header)
#include <QHash>
#include <stdio.h>
struct Data { int size; Data * next; int ref; };
struct Node { int h; Node * next; };
static Data * make (int n)
{
    union
    {
        Data * d;
        Node * e;
    };
    d = new Data;
    d->size = n;
    d->next = 0;
    d->ref = 1;
    e->h = e->h + 2;
    return d;
}
int main ()
{
    Data * d = make (5);
    QHash <const char *, int> h;
    static const char * keys [] = { "a", "b" };
    h.insert (keys [0], 1);
    h.insert (keys [1], 2);
    QHash <QString, int> s;
    s.insert (QString::fromLatin1 ("x"), 3);
    printf ("%d %d %d %d %d\n", d->size, d->ref, h.value (keys [1]) + h.value (keys [0]), h.contains (keys [0]) ? 1 : 0, s.value (QString::fromLatin1 ("x")));
    return 0;
}
