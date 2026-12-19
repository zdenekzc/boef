#include <stdio.h>
#include <lib-operators.h>
DS & DS::operator<< (qint8 i) { sum += i; return * this; }
DS & DS::operator<< (qint16 i) { sum += 10 * i; return * this; }
DS & DS::operator<< (qint32 i) { sum += 100 * i; return * this; }
DS & DS::operator<< (bool i) { sum += 1000 * (int) i; return * this; }
DS & DS::operator<< (double f) { sum += (long) (10000 * f); return * this; }
DS & DS::operator<< (const char * str) { * this << qint32 (str [0] - 'a'); return * this; }
DS & DS::operator>> (qint8 & i) { i = (qint8) (sum % 10); return * this; }
DS & DS::operator>> (qint32 & i) { i = (qint32) sum; return * this; }
int main ()
{
    DS s; qint8 a = 1; qint16 b = 2; qint32 c = 3; quint32 d = 4;
    s << a << b << c << d << true << 2.0 << "c";
    qint8 x; qint32 y; s >> x >> y;
    quint8 z = 0; s >> z;
    printf ("%ld %d %d %d\n", s.sum, (int) x, y, (int) z);
    return 0;
}
