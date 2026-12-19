// qHash (variant.typeName ()): the instance of qHash <T> (const T *) calls qHash (quintptr), an
// inline function of the header (qtextformat.cpp)
#include <QHash>
#include <QVariant>
#include <QColor>
#include <stdio.h>
static uint variantHash (const QVariant & variant)
{
    switch (variant.type ())
    {
        case QVariant::Int: return variant.toInt ();
        case QVariant::String: return qHash (variant.toString ());
        case QVariant::Color: return qHash (qvariant_cast <QColor> (variant).rgb ());
        default: break;
    }
    return qHash (variant.typeName ());
}
int main ()
{
    QVariant a (5), b (QString::fromLatin1 ("abc")), c (2.5);
    printf ("%u %d %d\n", variantHash (a), variantHash (b) == qHash (QString::fromLatin1 ("abc")) ? 1 : 0, variantHash (c) != 0 ? 1 : 0);
    return 0;
}
