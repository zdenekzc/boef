/* preproc.c - the options of the preprocessor in the style of gcc (test-options.sh):
   -DGONE -UGONE -DKEPT=5 -include inc/first.h -include inc/second.h -iquote inc */
#include <stdio.h>
#include "quoted.h"
int main ()
{
#ifdef GONE
   printf ("GONE is defined\n");
#else
   printf ("GONE is not defined\n");
#endif
   printf ("%d %d %d %d\n", helper_a (), FROM_B, from_q (), KEPT);
   return 0;
}
