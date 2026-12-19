// a class of a header with a constructor and a destructor, for local arrays of its objects
#include <stdio.h>
#include <QString>
struct ArrTracer
{
    ArrTracer () : v (1) { printf ("ctor\n"); }
    ~ArrTracer () { printf ("dtor %d\n", v); }
    int v;
};
