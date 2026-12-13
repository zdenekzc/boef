#include "titer.h"
void Holder::run ()
{
    if (action) action->setChecked (false);
    widget->setAutoFillBackground (true);
    if (widget && widget->isVisible ()) widget->hide ();
}
int Holder::test (int final)
{
    int n = 0;
    QList <Rec>::iterator it = recs.begin ();
    for (; it != recs.end (); ++ it)
        if ((*it).r2 == final) n += 10; else n += it->name.length ();
    QList <int>::const_iterator ci = nums.constBegin ();
    while (ci != nums.constEnd ()) { n += *ci; ci ++; }
    return n;
}
int Holder::walk ()
{
    int s = 0;
    for (QList <int>::iterator i = nums.begin (), e = nums.end (); i != e; ++ i) { *i = *i + 1; s += *i; }
    return s;
}
