// QFontDef and QFontCache::Key of qfont_p.h (Qt 4.4.3): a key of a QMap that is a nested class
// of a header with constructors but without a copy constructor, with a member of a class that
// has members of QString
#include <QMap>
#include <QString>
struct MDef
{
    inline MDef () : pointSize (-1.0), pixelSize (-1), weight (50), fixedPitch (false) { }
    QString family;
    QString addStyle;
    qreal pointSize;
    int pixelSize;
    uint weight     :  7;
    uint fixedPitch :  1;
    bool operator== (const MDef & other) const
    { return pixelSize == other.pixelSize && weight == other.weight && family == other.family && addStyle == other.addStyle; }
    inline bool operator< (const MDef & other) const
    {
        if (pixelSize != other.pixelSize) return pixelSize < other.pixelSize;
        if (weight != other.weight) return weight < other.weight;
        if (family != other.family) return family < other.family;
        return addStyle < other.addStyle;
    }
};
class MCache
{
public:
    struct Key {
        Key () : script (0), screen (0) { }
        Key (const MDef & d, int c, int s = 0) : def (d), script (c), screen (s) { }
        MDef def;
        int script;
        int screen;
        inline bool operator< (const Key & other) const
        {
            if (script != other.script) return script < other.script;
            if (screen != other.screen) return screen < other.screen;
            return def < other.def;
        }
        inline bool operator== (const Key & other) const
        { return def == other.def && script == other.script && screen == other.screen; }
    };
    typedef QMap <Key, int *> DataCache;
    DataCache dataCache;
    int * find (const Key & key) const;
    void insert (const Key & key, int * data);
};
