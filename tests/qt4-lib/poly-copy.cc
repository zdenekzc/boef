// a copy of a polymorphic class of a header made from an object of a derived class: the virtual
// methods of the copy are those of its own class
#include <poly-copy.h>
#include <stdio.h>
static int kind_of (const Shape * s) { return s->kind (); }
int main ()
{
    BigCircle big;
    Circle c (big);
    printf ("%d %d %d %d\n", kind_of (& big), kind_of (& c), c.r, c.name.length ());
    return 0;
}
