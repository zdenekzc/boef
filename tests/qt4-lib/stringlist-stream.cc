// QDataStream << QStringList, >> QStringList: the inline operators of qstringlist.h call the
// operator templates of QList <T> by name - return operator>> (in, static_cast <QList <QString> &>
// (list)); (operator>> (QDataStream &, QStringList &) of qmetatype.cpp was left to the library:
// "Not an lvalue: shrExpr")
#include <QStringList>
#include <QDataStream>
#include <QByteArray>
#include <stdio.h>
int main ()
{
    QStringList a;
    a << QString ("one") << QString ("two") << QString ("three");
    QByteArray bytes;
    {
        QDataStream out (& bytes, QIODevice::WriteOnly);
        out << a;
    }
    QStringList b;
    {
        QDataStream in (& bytes, QIODevice::ReadOnly);
        in >> b;
    }
    printf ("%d %d %s %s\n", bytes.size (), b.size (), b.join (",").toLatin1 ().constData (), a == b ? "same" : "different");
    return 0;
}
