// instances of class templates of Qt in a source compiled by cmm (test-cmm.sh):
// qobjectcleanuphandler.cpp keeps its objects in a QList <QObject *> (append, indexOf,
// removeAt, isEmpty, at, operator [] - the code of the instances is from g++)
#include <QtCore/QObjectCleanupHandler>
#include <QtCore/QObject>
#include <stdio.h>

static int destroyedCount = 0;

class Item : public QObject
{
public:
    Item (QObject * parent = 0) : QObject (parent) { }
    ~Item () { destroyedCount ++; }
};

int main ()
{
    QObjectCleanupHandler * handler = new QObjectCleanupHandler;
    printf ("empty %d\n", (int) handler->isEmpty ());
    Item * a = new Item;
    Item * b = new Item;
    Item * c = new Item;
    Item * d = new Item;
    handler->add (a);
    handler->add (b);
    handler->add (c);
    handler->add (d);
    handler->remove (b);
    delete c;   // the handler is told by the signal destroyed
    printf ("empty %d, destroyed %d\n", (int) handler->isEmpty (), destroyedCount);
    handler->clear ();   // deletes a and d
    printf ("empty %d, destroyed %d\n", (int) handler->isEmpty (), destroyedCount);
    Item * e = new Item;
    handler->add (e);
    QObject * base = handler;
    printf ("class %s\n", base->metaObject ()->className ());
    delete base;   // the destructor deletes e
    printf ("destroyed %d\n", destroyedCount);
    delete b;
    printf ("destroyed %d\n", destroyedCount);
    return 0;
}
