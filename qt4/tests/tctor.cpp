// constructors and destructors of Qt compiled by cmm (test-cmm.sh): the classes of
// qbytearraymatcher.cpp (members with constructors, copy constructor through operator=)
// and of qvalidator.cpp (a base class, virtual tables, deleting destructors)
#include <QtCore/QByteArrayMatcher>
#include <QtCore/QByteArray>
#include <QtGui/QValidator>
#include <QtCore/QString>
#include <QtCore/QObject>
#include <stdio.h>

static int destroyedCount = 0;

class Watch : public QObject
{
public:
    Watch (QObject * parent = 0) : QObject (parent) { }
    ~Watch () { destroyedCount ++; }
};

int main ()
{
    QByteArray text ("one two three two one");
    QByteArrayMatcher empty;
    printf ("empty %d\n", empty.indexIn (text));
    QByteArrayMatcher two (QByteArray ("two"));
    printf ("two %d %d\n", two.indexIn (text), two.indexIn (text, 5));
    {
        QByteArrayMatcher copy (two);
        printf ("copy %d %s\n", copy.indexIn (text, 5), copy.pattern ().constData ());
        copy.setPattern (QByteArray ("three"));
        printf ("three %d, two still %d\n", copy.indexIn (text), two.indexIn (text));
        empty = copy;
    }
    printf ("assigned %d %s\n", empty.indexIn (text), empty.pattern ().constData ());
    QByteArrayMatcher * heap = new QByteArrayMatcher (QByteArray ("one"));
    printf ("heap %d %d\n", heap->indexIn (text), heap->indexIn (text, 1));
    delete heap;

    QObject * parent = new QObject;
    QIntValidator * iv = new QIntValidator (10, 99, parent);
    QDoubleValidator * dv = new QDoubleValidator (-1.5, 1.5, 2, parent);
    QValidator * list [2] = { iv, dv };
    const char * inputs [5] = { "42", "7", "123", "0.75", "x" };
    for (int k = 0; k < 2; k ++)
    {
        printf ("%s:", list [k]->metaObject ()->className ());
        for (int i = 0; i < 5; i ++)
        {
            QString t = QString::fromLatin1 (inputs [i]);
            int pos = 0;
            printf (" %d", (int) list [k]->validate (t, pos));   // virtual, the table of the constructor
        }
        printf ("\n");
    }
    printf ("range %d %d, %.2f %.2f %d\n", iv->bottom (), iv->top (), dv->bottom (), dv->top (), dv->decimals ());
    new Watch (iv);
    QValidator * base = iv;
    delete base;   // deleting destructor of cmm through the virtual table
    printf ("destroyed %d, children %d\n", destroyedCount, (int) parent->children ().size ());
    delete parent;   // deletes dv
    printf ("destroyed %d\n", destroyedCount);
    QDoubleValidator local (0);   // an object on the stack, default range
    printf ("local %d\n", (int) (local.top () > 1e300));
    return 0;
}
