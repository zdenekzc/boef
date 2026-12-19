// qt_memconvert of qdrawhelper_p.h (Qt 4.4.3): a function template with two parameters, full
// specializations for one type (template <> f (T *, const T *, int), from a macro) and one for
// two different types (template <> f (C666 *, const quint32 *, int)), called with explicit
// arguments from another template (qt_rectconvert <DST, SRC>)
#include <QtGlobal>
#include <string.h>
class C666
{
public:
    inline C666 () { }
    inline C666 (quint32 v) { data [0] = v & 0xff; data [1] = (v >> 8) & 0xff; data [2] = (v >> 16) & 0xff; }
    inline operator quint32 () const { return data [0] | (data [1] << 8) | (data [2] << 16); }
private:
    quint8 data [3];
} Q_PACKED;
template <class DST, class SRC>
inline void m_memconvert (DST * dest, const SRC * src, int count)
{
    while (count --) * dest ++ = DST (* src ++ + 1);   // (the general one adds 1)
}
#define M_TRIVIAL_MEMCONVERT_IMPL(T) \
    template <> \
    inline void m_memconvert (T * dest, const T * src, int count) \
    { \
        memcpy (dest, src, count * sizeof (T)); \
    }
M_TRIVIAL_MEMCONVERT_IMPL (quint32)
M_TRIVIAL_MEMCONVERT_IMPL (C666)
M_TRIVIAL_MEMCONVERT_IMPL (quint16)
#undef M_TRIVIAL_MEMCONVERT_IMPL
template <>
inline void m_memconvert (C666 * dest, const quint32 * src, int count)
{
    if (count < 3) {
        switch (count) {
        case 2: * dest ++ = C666 (* src ++);
        case 1: * dest = C666 (* src);
        }
        return;
    }
    const int align = (long (dest) & 3);
    switch (align) {
    case 1: * dest ++ = C666 (* src ++); -- count;
    case 2: * dest ++ = C666 (* src ++); -- count;
    case 3: * dest ++ = C666 (* src ++); -- count;
    }
    while (count --) * dest ++ = C666 (* src ++ + 0x100);   // (this one adds 0x100 after the aligned start)
}
template <class DST, class SRC>
inline void m_rectconvert (DST * dest, const SRC * src, int width, int height, int dstStride, int srcStride)
{
    char * d = (char *) (dest);
    const char * s = (char *) (src);
    for (int i = 0; i < height; ++ i) {
        m_memconvert <DST, SRC> ((DST *) d, (const SRC *) s, width);
        d += dstStride;
        s += srcStride;
    }
}
// qt_colorConvert: specializations that differ by the types of parameters given by value
template <class DST, class SRC> inline DST m_color (SRC color, DST dummy) { return DST (color + 1000); }
template <> inline quint32 m_color (quint32 color, quint32 dummy) { return color; }
template <> inline quint16 m_color (quint32 color, quint16 dummy) { return color & 0xff; }
template <> inline quint32 m_color (quint16 color, quint32 dummy) { return color + 7; }
template <class DST, class SRC> inline DST m_color_of (SRC color) { return m_color <DST, SRC> (color, 0); }
