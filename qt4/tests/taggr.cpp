// a local structure with a list of values that are not constants (Sender s = { sender, signal, 1 };
// of qobject.cpp), a bit field and an atomic pointer in the list; taggr-cmm.cpp by cmm (test-cmm.sh)
#include "taggr.h"
#include <stdio.h>
long local_sum (int a, int b);
void Owner::add (const Sender & s) { total += (long) s.sender + s.signal * 10 + s.ref * 1000; }
void Owner::addConnection (int signal, Connection * c)
{
    int * t = c->argumentTypes;
    total += signal + (long) c->receiver + c->method * 100 + c->connectionType * 10000 + (t ? * t : 0) * 100000;
}
int main ()
{
    Owner o; o.total = 0;
    o.refSender ((void *) 7, 3); printf ("%ld\n", o.total);
    int types = 4; o.total = 0;
    o.connect ((void *) 5, 6, 2, & types); printf ("%ld\n", o.total);
    printf ("%ld\n", local_sum (3, 4));
    return 0;
}
