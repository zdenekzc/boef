/* a source of C (harfbuzz.c, qgrayraster.c): the words of C++ only are names in it and in its
   files (HB_UShort * class in harfbuzz-open.c), also in a header of its directory
   (harfbuzz-open-private.h); the files of C it includes are compiled into its object */
#include <stdio.h>
#include "c-source.h"
#include "parts/c-source-part.c"
static int get_class (const int * table, int this, int * class)
{
   int new = table [this];
   * class = new * 2;
   return new;
}
int main (void)
{
   int table [3] = { 4, 5, 6 };
   int class = 0, template = 1, private = get_class (table, 2, & class);
   printf ("%d %d %d %d\n", class, template, private, part_class (& class));
   return 0;
}
