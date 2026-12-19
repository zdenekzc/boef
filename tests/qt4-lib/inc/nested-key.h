// a class of a header with a nested key class and maps of it (as QFontCache of qfont_p.h)
#include <QMap>
#include <QString>
struct KData { int ref; };
class KCache
{
public:
    KCache ();
    ~KCache ();
    struct Key {
        Key () : script (0), screen (0) { }
        Key (int a, int b) : script (a), screen (b) { }
        int script; int screen;
        inline bool operator< (const Key & other) const
        { if (script != other.script) return script < other.script; return screen < other.screen; }
    };
    typedef QMap <Key, KData *> DataCache;
    DataCache dataCache;
    int freed;
    int count () const;
};
