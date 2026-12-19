// several declarators of T * in a method of a class template of a header, T a pointer
#include <ptr-decl.h>
#include <QString>
#include <stdio.h>
int main ()
{
    int a = 3, b = 4;
    PtrBox <int *> box;
    box.add (& a);
    box.add (& b);
    printf ("%d\n", * box.pick ());
    return 0;
}
