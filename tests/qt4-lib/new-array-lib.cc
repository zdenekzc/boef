// new T [n] and delete [] with a class of a header that has a constructor and a destructor
// (QStyleOptionGraphicsItem * styleOptionArray = new QStyleOptionGraphicsItem [numItems]; ...
// delete [] styleOptionArray; of QGraphicsView::paintEvent, also with numItems 0): the objects
// are constructed, assigned and destroyed - the count is kept before the array
#include <QApplication>
#include <QStyleOptionGraphicsItem>
#include <QString>
#include <QRectF>
#include <stdio.h>
static int work (int n)
{
    QStyleOptionGraphicsItem * array = new QStyleOptionGraphicsItem [n];
    QStyleOptionGraphicsItem option;
    option.exposedRect = QRectF (1, 2, 30, 40);
    int sum = 0;
    for (int i = 0; i < n; i ++)
    {
        sum += array [i].type * 1000 + array [i].version;
        option.levelOfDetail = i + 1;
        array [i] = option;
    }
    for (int i = 0; i < n; i ++) sum += int (array [i].exposedRect.width () + array [i].levelOfDetail);
    delete [] array;
    return sum;
}
int main (int argc, char * * argv)
{
    QApplication app (argc, argv, false);
    QString * names = new QString [3];
    names [1] = QString::fromLatin1 ("abc");
    int len = names [0].length () + names [1].length ();
    delete [] names;
    printf ("%d %d %d %d\n", work (0), work (1), work (3), len);
    return 0;
}
