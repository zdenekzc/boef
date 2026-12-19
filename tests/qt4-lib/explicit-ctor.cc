// explicit-ctor.cc - explicit T (int *); defined outside of the class; overloaded methods of a
// class of the source with parameters of classes of Qt
#include <QString>
#include <stdio.h>
class Writer {
public:
    explicit Writer (int *);
    ~Writer ();
    enum Disposal { Unspecified, NoDisposal };
    void setGamma (float);
    bool writeImage (const QString & img, int x, int y);
    bool writeImage (const QString & img, int quality, const QString & description, int x, int y);
    bool writeImage (const QString & img)
        { return writeImage (img, 0, 0); }
    bool writeImage (const QString & img, int quality, const QString & description)
        { return writeImage (img, quality, description, 0, 0); }
private:
    int * dev; float gamma;
};
Writer::Writer (int * d) { dev = d; gamma = 0; }
Writer::~Writer () { }
void Writer::setGamma (float g) { gamma = g; }
bool Writer::writeImage (const QString & img, int x, int y) { * dev += img.length () + x + y; return true; }
bool Writer::writeImage (const QString & img, int quality, const QString & description, int x, int y)
{ * dev += 100 * quality + description.length () + x + y + img.length (); return true; }
int main ()
{
    int n = 0; Writer w (& n);
    w.writeImage (QLatin1String ("abc")); w.writeImage (QLatin1String ("ab"), 2, QLatin1String ("d"));
    printf ("%d\n", n); return 0;
}
