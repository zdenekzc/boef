// a method of a class of a header, defined in the source, called without its argument that has
// a default value with a constructor - LImage copy (const QRect & rect = QRect ()) const; called
// as copy () in another method of the source (* this = copy (); of QImage::detach in qimage.cpp):
// the default value is constructed (QRect () is 0, 0, -1, -1, a null rectangle - it was memory
// filled with zeros, a rectangle 1 x 1: every image that was detached became one pixel, the
// texture of a brush was garbage). And memcpy (image.bits (), bits (), n) in a const method: the
// second bits () is the const one of this (no detach), the first the one of the local object.
#include <default-arg-object.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int detached = 0;
LImage::LImage () : d (0) { }
LImage::LImage (int w, int h)
{
    d = new LImageData;
    d->ref = 1; d->width = w; d->height = h; d->nbytes = w * h; d->detach_no = 0;
    d->data = (unsigned char *) malloc (d->nbytes);
    memset (d->data, 0xee, d->nbytes);
}
int LImage::width () const { return d ? d->width : 0; }
int LImage::height () const { return d ? d->height : 0; }
unsigned char * LImage::bits () { if (! d) return 0; detach (); return d->data; }
const unsigned char * LImage::bits () const { return d ? d->data : 0; }
void LImage::detach ()
{
    if (d)
    {
        if (d->ref != 1) { detached ++; d->ref --; * this = copy (); }
        if (d) ++ d->detach_no;
    }
}
LImage LImage::copy (const QRect & r) const
{
    if (! d) return LImage ();
    if (r.isNull ())
    {
        LImage image (d->width, d->height);
        if (image.d->nbytes != d->nbytes) return LImage ();
        else memcpy (image.bits (), bits (), d->nbytes);
        return image;
    }
    LImage image (r.width (), r.height ());
    memset (image.bits (), r.x () + 10 * r.y (), image.d->nbytes);
    return image;
}
LImage LImage::part (int k, const QRect & r, int extra) const
{
    LImage image (r.width () * k, r.height () + extra);
    return image;
}
int main ()
{
    LImage a (4, 3);
    for (int i = 0; i < 12; i ++) a.d->data [i] = i * 3;
    LImage b = a.copy ();
    printf ("%d %d %d %d\n", b.width (), b.height (), b.d->data [5], b.d->data [11]);
    LImage c = a;
    c.d->ref = 2;
    unsigned char * p = c.bits ();
    printf ("%d %d %d %d %d %d\n", c.width (), c.height (), p [7], detached, int (c.d != a.d), a.d->detach_no);
    LImage e = a.copy (QRect (2, 1, 5, 6));
    printf ("%d %d %d\n", e.width (), e.height (), e.d->data [0]);
    LImage f = a.part (2);
    LImage g = a.part (3, QRect (0, 0, 2, 2));
    printf ("%d %d %d %d\n", f.width (), f.height (), g.width (), g.height ());
    return 0;
}
