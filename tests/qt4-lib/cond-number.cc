// c ? object : number with a class that has a constructor for the number (const QFixed
// maximumHeight = pd ? pd->contentsHeight : -1; of QTextDocumentLayoutPrivate::layoutFrame: the
// number -1 was taken for the address of an object - a segmentation fault in QTextEdit)
#include <cond-number.h>
#include <QString>
#include <stdio.h>
double layoutHeight (const MFrame * pd, bool percent, double value)
{
    const MFixed maximumHeight = pd ? pd->contentsHeight : -1;
    const MFixed height = (maximumHeight != -1 || ! percent)
                            ? MFixed::fromReal (value)
                            : -1;
    int n = 3;
    MFixed other = percent ? n : maximumHeight;
    return height.toReal () * 1000 + maximumHeight.toReal () + other.toReal () / 1000;
}
int main ()
{
    MFrame frame;
    frame.contentsHeight = MFixed (40);
    printf ("%.3f %.3f %.3f %.3f\n", layoutHeight (0, true, 7.5), layoutHeight (0, false, 7.5),
            layoutHeight (& frame, true, 2.25), layoutHeight (& frame, false, 2.25));
    return 0;
}
