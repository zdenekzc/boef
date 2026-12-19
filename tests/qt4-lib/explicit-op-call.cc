// p->operator== (x) with a const object calls the const operator (bool QFileInfo::operator==
// (const QFileInfo & fileinfo) { return const_cast <const QFileInfo *> (this)->operator== (fileinfo); }
// called itself: a symbol _ZN9QFileInfoeqERKS__2 without a definition)
#include <explicit-op-call.h>
#include <stdio.h>
bool EInfo::operator== (const EInfo & o) { return const_cast <const EInfo *> (this)->operator== (o); }
bool EInfo::operator== (const EInfo & o) const { const_calls ++; return a == o.a; }
bool EInfo::operator!= (const EInfo & o) const { return ! this->operator== (o); }
EInfo & EInfo::operator+= (int n) { a += n; return * this; }
int main ()
{
    EInfo x (1), y (1), z (2);
    const EInfo c (2);
    bool r1 = x == y;
    bool r2 = x.operator== (z);
    bool r3 = c != z;
    x.operator+= (1);
    bool r4 = (& x)->operator== (c);
    printf ("%d %d %d %d %d %d\n", r1, r2, r3, r4, x.const_calls, c.const_calls);
    return 0;
}
