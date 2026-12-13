#include <QtCore/qatomic.h>
struct Owner
{
    struct Sender { void * sender; int signal; int ref; };
    struct Connection { void * receiver; int method; uint connectionType : 3; QBasicAtomicPointer<int> argumentTypes; };
    long total;
    void add (const Sender & s);
    void addConnection (int signal, Connection * c);
    void refSender (void * sender, int signal);
    bool connect (void * r, int method_index, int type, int * types);
};
