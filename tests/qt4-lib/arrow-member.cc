// a method called through the operator -> of a QPointer in an inline method of a header
#include <arrow-member.h>
#include <stdio.h>
int main ()
{
    QObject o;
    o.setObjectName (QString::fromLatin1 ("abcd"));
    Holder h, e;
    h.object = & o;
    printf ("%d %d\n", h.name_length (), e.name_length ());
    return 0;
}
