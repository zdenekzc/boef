// a function of the source called through a pointer to a function, with a parameter QFlags <E>
// by value: QFlags of Qt 4 has a copy constructor, the ABI passes the address of a copy
// (converter (image.d, d, flags) of QImage::convertToFormat in qimage.cpp, typedef void
// (* Image_Converter) (QImageData *, const QImageData *, Qt::ImageConversionFlags): the value
// was put into the register and the converter read it as an address - a segmentation fault
// when qedit drew the background of its QGraphicsView with a pattern)
#include <QImage>
#include <stdio.h>
typedef int (* Conv) (int * dest, const int * src, Qt::ImageConversionFlags);
static int conv_a (int * dest, const int * src, Qt::ImageConversionFlags flags)
{
    * dest = * src + int (flags);
    return (flags & Qt::MonoOnly) ? 1 : 2;
}
static int conv_b (int * dest, const int * src, Qt::ImageConversionFlags flags)
{
    * dest = * src * 2 + int (flags);
    return (flags & Qt::OrderedDither) ? 3 : 4;
}
static const Conv table [2] [2] = { { conv_a, 0 }, { 0, conv_b } };
struct Holder { Conv fn; };
int main ()
{
    int d = 0, s = 5;
    Qt::ImageConversionFlags flags = Qt::MonoOnly | Qt::OrderedDither;
    const Conv * ptr = & table [0] [0];
    Conv c = * ptr;
    int r = 0;
    if (c) r = c (& d, & s, flags);
    printf ("%d %d\n", r, d);
    r = (* c) (& d, & s, Qt::AutoColor);
    printf ("%d %d\n", r, d);
    r = table [1] [1] (& d, & s, flags);
    printf ("%d %d\n", r, d);
    Holder h;
    h.fn = conv_b;
    r = h.fn (& d, & s, Qt::ColorOnly);
    printf ("%d %d\n", r, d);
    r = conv_a (& d, & s, flags);
    printf ("%d %d\n", r, d);
    return 0;
}
