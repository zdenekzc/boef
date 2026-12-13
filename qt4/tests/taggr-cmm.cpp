#include "taggr.h"
void Owner::refSender (void * sender, int signal)
{
    Sender s = { sender, signal, 1 };
    add (s);
}
bool Owner::connect (void * r, int method_index, int type, int * types)
{
    Connection c = { r, method_index, type, Q_BASIC_ATOMIC_INITIALIZER(types) };
    addConnection (method_index + 1, &c);
    return true;
}
long local_sum (int a, int b)
{
    Owner::Sender s = { 0, a + 1, b * 2 };
    int v [3] = { a, b, a + b };
    return s.signal * 100 + s.ref + v [0] + v [1] * 10 + v [2] * 1000;
}
