#include <QtGlobal>
class DS
{
public:
    DS () : sum (0) { }
    DS & operator<< (qint8 i);
    DS & operator<< (quint8 i);
    DS & operator<< (qint16 i);
    DS & operator<< (qint32 i);
    inline DS & operator<< (quint32 i);
    DS & operator<< (bool i);
    DS & operator<< (double f);
    DS & operator<< (const char * str);
    DS & operator>> (qint8 & i);
    DS & operator>> (qint32 & i);
    inline DS & operator>> (quint8 & i);
    long sum;
};
inline DS & DS::operator<< (quint8 i) { return * this << qint8 (i); }
inline DS & DS::operator<< (quint32 i) { return * this << qint32 (i); }
inline DS & DS::operator>> (quint8 & i) { return * this >> reinterpret_cast <qint8 &> (i); }
