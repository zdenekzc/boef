// a source of C included in the source (harfbuzz.c includes harfbuzz-gsub.c, harfbuzz-shaper-all.cpp
// includes harfbuzz-tibetan.c): its functions are compiled into the object of the source
#include <stdio.h>
#include "parts/include-c-part.c"
extern int part_add (int a);
int main ()
{
    int (* f) (int) = part_add;
    printf ("%d %d\n", f (4), part_both (3));
    return 0;
}
