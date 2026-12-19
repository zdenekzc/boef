// a function template of the source declared, called and defined after the call
// (template <class Iterator> bool qt_stroke_side (Iterator * it, ...) of qstroker.cpp: the
// instances for QSubpathForwardIterator and QSubpathBackwardIterator had no code)
#include <QString>
#include <stdio.h>
struct Fw { int v; int next () { return v ++; } };
struct Bw { int v; int next () { return v --; } };
template <class Iterator> bool side (Iterator * it, int limit, int * sum);
int run ()
{
    Fw f = { 1 };
    Bw b = { 9 };
    int s1 = 0, s2 = 0;
    bool c1 = side (& f, 4, & s1);
    bool c2 = side (& b, 4, & s2);
    printf ("%d %d %d %d\n", (int) c1, s1, (int) c2, s2);
    return s1 + s2;
}
template <class Iterator> bool side (Iterator * it, int limit, int * sum)
{
    for (int i = 0; i < 3; i ++) * sum += it->next ();
    return * sum > limit;
}
int main ()
{
    printf ("%d\n", run ());
    return 0;
}
