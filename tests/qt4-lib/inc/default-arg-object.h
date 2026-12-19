// default-arg-object.cc: a class of a header whose methods the source defines
#include <QRect>
struct LImageData { int ref; int width, height, nbytes; unsigned char * data; int detach_no; };
class LImage
{
public:
    LImage ();
    LImage (int w, int h);
    LImage copy (const QRect & rect = QRect ()) const;
    LImage part (int k, const QRect & rect = QRect (1, 2, 3, 4), int extra = 7) const;
    void detach ();
    unsigned char * bits ();
    const unsigned char * bits () const;
    int width () const;
    int height () const;
    LImageData * d;
};
