// local arrays of objects of classes of headers with destructors (QString ampm [2]; of
// qdatetime.cpp): constructors, destructors at the end of the block and at return
#include <arr-obj.h>
static int find (const QString & str, int size)
{
    enum { amindex = 0, pmindex = 1 };
    QString ampm [2];
    ampm [amindex] = QString::fromLatin1 ("AM");
    ampm [pmindex] = QString::fromLatin1 ("PM");
    for (int i = 0; i < 2; ++ i) ampm [i].truncate (size);
    for (int i = 0; i < 2; ++ i)
        if (str.startsWith (ampm [i])) return i;
    return -1;
}
static void trace (int n)
{
    ArrTracer t [3];
    t [1].v = n;
    if (n > 5) return;
    printf ("end %d\n", t [0].v + t [1].v + t [2].v);
}
int main ()
{
    printf ("%d %d %d\n", find (QString::fromLatin1 ("PM 3"), 2), find (QString::fromLatin1 ("Axx"), 1), find (QString::fromLatin1 ("x"), 2));
    trace (2);
    trace (7);
    for (int k = 0; k < 2; k ++) { ArrTracer u [2]; u [k].v = 10 + k; }
    return 0;
}
