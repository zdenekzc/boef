// a full specialization of a function template with two different types, called with explicit
// arguments from another template (qt_memconvert (qrgb666 *, const quint32 *, int) of
// qdrawhelper_p.h, from qt_rectconvert <qrgb666, quint32>: the symbol had no definition)
#include <spec-two-args.h>
#include <stdio.h>
int main ()
{
    quint32 src [8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
    quint32 buf [8];
    C666 * dst = (C666 *) buf;   // (aligned to 4: no bytes before the loop)
    quint16 s16 [4] = { 10, 20, 30, 40 };
    quint32 d32 [4];
    quint16 d16 [4];
    m_rectconvert <C666, quint32> (dst, src, 4, 2, 4 * sizeof (C666), 4 * sizeof (quint32));
    m_rectconvert <quint32, quint16> (d32, s16, 4, 1, 0, 0);
    m_rectconvert <quint16, quint16> (d16, s16, 2, 2, 2 * sizeof (quint16), 2 * sizeof (quint16));
    for (int i = 0; i < 8; i ++) printf ("%u ", (unsigned) (quint32) dst [i]);
    printf ("\n%u %u %u %u  %u %u %u %u\n", d32 [0], d32 [1], d32 [2], d32 [3], d16 [0], d16 [1], d16 [2], d16 [3]);
    C666 two [2];
    m_memconvert <C666, quint32> (two, src, 2);
    printf ("%u %u\n", (unsigned) (quint32) two [0], (unsigned) (quint32) two [1]);
    printf ("%u %u %u %d\n", m_color <quint32, quint32> (5, 0), (unsigned) m_color <quint16, quint32> (0x1234, 0),
            m_color <quint32, quint16> (3, 0), m_color <int, quint32> (1, 0));
    printf ("%u %u %u %d\n", m_color_of <quint32, quint32> (5), (unsigned) m_color_of <quint16, quint32> (0x1234),
            m_color_of <quint32, quint16> (3), m_color_of <int, quint32> (1));
    return 0;
}
