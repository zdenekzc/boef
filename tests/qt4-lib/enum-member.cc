// enum Mode { ... } mode; as a member of a class (QPictureHandler, QLibraryPrivate, QSpanData):
// read as enum Mode { ... }; Mode mode; (the size of the class with bit fields of an enum differs from g++)
#include <QString>
#include <stdio.h>
class Lib
{
public:
    enum { IsA, IsNot, Might } state;
    enum Mode { Plain = 0, In, InOut } mode;
    enum Other { O1, O2 } other;
    enum Kind { None, Solid, Texture } kind : 8;
    int rest : 8;
    QString name;
    Lib () : state (Might), name (QString::fromLatin1 ("lib")) { mode = In; other = O2; kind = Texture; rest = 3; }
    bool plugin () { if (state != Might) return state == IsA; state = IsNot; return false; }
};
int main ()
{
    Lib l;
    bool a = l.plugin ();
    printf ("%d %d %d %d %d %d\n", a ? 1 : 0, (int) l.state, (int) l.mode, (int) l.kind, l.rest, l.name.length ());
    return 0;
}
