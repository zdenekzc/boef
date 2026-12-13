// compiled by g++: containers written and read by the functions of tstream-cmm.cpp
#include <QtCore/QtCore>
#include <stdio.h>
void ts_write (QDataStream & s, QList <int> & l, QVector <QString> & v);
void ts_read (QDataStream & s, QList <int> & l, QVector <QString> & v);
void ts_write2 (QDataStream & s, const QMap <QString, int> & m, const QHash <int, QString> & h, const QSet <int> & e, const QStringList & t);
void ts_read2 (QDataStream & s, QMap <QString, int> & m, QHash <int, QString> & h, QSet <int> & e, QStringList & t);
int main ()
{
    QList <int> l; l << 3 << 5 << 8;
    QVector <QString> v; v << QString ("abc") << QString ("de");
    QByteArray data;
    { QDataStream s (&data, QIODevice::WriteOnly); ts_write (s, l, v); }
    printf ("%d %s\n", data.size (), data.toHex ().constData ());
    QList <int> l2; QVector <QString> v2;
    { QDataStream s (data); ts_read (s, l2, v2); }
    printf ("%d %d %d %d %s %s\n", l2.size (), l2.at (2), v2.size (), l2.at (0), qPrintable (v2.at (0)), qPrintable (v2.at (1)));

    QMap <QString, int> m; m.insert ("one", 1); m.insert ("two", 2);
    QHash <int, QString> h; h.insert (7, "seven");
    QSet <int> e; e.insert (42);
    QStringList t; t << "x" << "yz";
    QByteArray data2;
    { QDataStream s (&data2, QIODevice::WriteOnly); ts_write2 (s, m, h, e, t); }
    printf ("%d %s\n", data2.size (), data2.toHex ().constData ());
    QMap <QString, int> m2; QHash <int, QString> h2; QSet <int> e2; QStringList t2;
    { QDataStream s (data2); ts_read2 (s, m2, h2, e2, t2); }
    printf ("%d %d %d %s %d %d %d %s\n", m2.size (), m2.value ("two"), h2.size (), qPrintable (h2.value (7)), e2.size (), (int) e2.contains (42), t2.size (), qPrintable (t2.join ("+")));
    return 0;
}
