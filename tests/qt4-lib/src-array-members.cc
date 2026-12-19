// implicit members of classes of the source with arrays of objects of C++: the copy constructor
// (QBrush colors [4] of QStyleSheetBorderData : QSharedData, its derived QStyleSheetOutlineData)
// and the default constructor of a class defined in a typedef (typedef struct _POINTBLOCK { QPoint
// pts [200]; ... } POINTBLOCK; of qregion.cpp)
#include <QBrush>
#include <QSize>
#include <QPoint>
#include <QSharedData>
#include <stdio.h>
typedef struct _BLOCK { QPoint pts [3]; struct _BLOCK * next; } BLOCK;
struct Border : public QSharedData
{
    Border () { for (int i = 0; i < 2; i ++) borders [i] = i; }
    int borders [2];
    QBrush colors [2];
    QSize radii [2];
};
struct Outline : public Border { Outline () { offsets [0] = 7; } int offsets [1]; };
int main ()
{
    BLOCK b;
    b.pts [1] = QPoint (2, 3); b.next = 0;
    Border x; x.radii [1] = QSize (4, 5); x.colors [0] = QBrush (Qt::red);
    Border y (x);
    Outline o; o.radii [0] = QSize (1, 1);
    Outline p (o);
    printf ("%d %d %d %d %d\n", b.pts [1].x () + b.pts [0].y (), y.radii [1].width (), y.colors [0].color () == Qt::red, p.offsets [0], p.radii [0].height () + p.borders [1]);
    return 0;
}
