// foreach of Qt (a loop over a copy of the container), for with more variables, namespace { },
// extern declarations in a function: tforeach-cmm.cpp by cmm (test-cmm.sh)
#include "tforeach.h"
#include <stdio.h>
int tforeach_base = 1000;
int tforeach_add (int a, int b) { return a + b; }
int main ()
{
    QList <int> l; l << 1 << 2 << 30;
    QVector <QStringList> v; v << words (QString::fromLatin1 ("ab cde")) << words (QString::fromLatin1 ("f"));
    printf ("%d %d %d %d\n", total (l), lengths (QString::fromLatin1 ("one  three stop seven")), lengths (QString ()), nested (v));
    printf ("%d\n", more (5));
    return 0;
}
