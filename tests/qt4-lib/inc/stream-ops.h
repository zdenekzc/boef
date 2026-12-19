// structs of a header written to a QDataStream by operators defined in the source (qbmphandler_p.h)
#include <QDataStream>
struct SHdr { char type [2]; qint32 size; qint16 r1; };
class SPriv { public: struct Span { int size; int count; Span () : size (0), count (0) { } Span (int a, int b) : size (a), count (b) { } }; };
