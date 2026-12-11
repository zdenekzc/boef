/* tif-a.c + tif-b.c: instance funkcnich sablon z tif.h v .ti (test-ti.sh) */
#include <stdio.h>
#include "tif.h"
int sum_b ();
int oc_b ();
int main ()
{
   Conv c; c.k = 1; Holder <int> h; h.v = 3; Pl p; p.k = 2; Hold <int> ho; ho.v = 1;
   printf ("a %d %g %d %d %ld %g %g %ld b %d %d\n", tsq (3), ns::tmax (1.5, 2.5), pick (4), pick (4, 5), c.add (2L), h.mul (1.5),
           p.plus (0.5), ho.plus (2L), sum_b (), oc_b ());
   return 0;
}
