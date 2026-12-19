// operators defined in the source for objects of classes of headers, with no declaration in a
// header (operator<< (QDataStream &, const BMP_FILEHDR &) of qbmphandler.cpp, of qheaderview.cpp)
#include <stream-ops.h>
#include <QVector>
#include <QByteArray>
#include <stdio.h>
QDataStream & operator<< (QDataStream & s, const SHdr & h)
{
    s.writeRawData (h.type, 2);
    s << h.size << h.r1;
    return s;
}
QDataStream & operator>> (QDataStream & s, SHdr & h)
{
    s.readRawData (h.type, 2);
    s >> h.size >> h.r1;
    return s;
}
QDataStream & operator<< (QDataStream & out, const SPriv::Span & span)
{
    out << span.size << span.count;
    return out;
}
QDataStream & operator>> (QDataStream & in, SPriv::Span & span)
{
    in >> span.size >> span.count;
    return in;
}
int main ()
{
    QByteArray data;
    {
        QDataStream s (& data, QIODevice::WriteOnly);
        SHdr h; h.type [0] = 'B'; h.type [1] = 'M'; h.size = 1234; h.r1 = 7;
        s << h;
        QVector <SPriv::Span> v;
        v.append (SPriv::Span (1, 2)); v.append (SPriv::Span (3, 4));
        s << v;
    }
    printf ("%d\n", data.size ());
    QDataStream r (& data, QIODevice::ReadOnly);
    SHdr h2;
    r >> h2;
    QVector <SPriv::Span> w;
    r >> w;
    printf ("%c%c %d %d %d %d\n", h2.type [0], h2.type [1], h2.size, (int) h2.r1, w.size (), w [1].size + w [1].count);
    return 0;
}
