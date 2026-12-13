// compiled by cmm: operators << and >> of QDataStream that are function templates of a header
#include <QtCore/QtCore>
void ts_write (QDataStream & s, QList <int> & l, QVector <QString> & v) { s << l; s << v; }
void ts_read (QDataStream & s, QList <int> & l, QVector <QString> & v) { s >> l >> v; }
void ts_write2 (QDataStream & s, const QMap <QString, int> & m, const QHash <int, QString> & h, const QSet <int> & e, const QStringList & t)
{
    s << m << h;
    s << e << t;
}
void ts_read2 (QDataStream & s, QMap <QString, int> & m, QHash <int, QString> & h, QSet <int> & e, QStringList & t)
{
    s >> m >> h;
    s >> e >> t;
}
