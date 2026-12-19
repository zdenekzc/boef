// the virtual table of a class of a header whose first virtual methods are defined inline after
// the class (QDashStroker: begin, end inline in qstroker_p.h, processCurrentSubpath in
// qstroker.cpp - "undefined reference to vtable for QDashStroker")
#include <key-inline.h>
#include <QString>
#include <stdio.h>
KOps::KOps () : total (0) { }
KOps::~KOps () { }
void KOps::begin (int data) { total = data; }
void KOps::end () { process (); }
KDash::KDash (int step) : m_step (step) { }
void KDash::process () { total *= 2; }
int main ()
{
    KDash d (5);
    KOps * p = & d;
    p->begin (10);
    p->end ();
    printf ("%d\n", p->total);
    return 0;
}
