/* tif-b.c: viz tif-a.c */
#include "tif.h"
int sum_b ()
{
   Conv c; c.k = 1; Holder <int> h; h.v = 3; Holder <double> hd; hd.v = 1.5;
   return tsq (2) + (int) ns::tmax (1.0, 3.0) + (int) tsq (2L) + pick (7) + (int) c.add (2L) + (int) h.mul (1.5) +   // 16 + 3 + 4
          (int) hd.mul (2.0);                                                  // 3
}
int oc_b ()   // sablony metod definovane mimo tridu (instance v jednotce)
{
   Pl p; p.k = 2; Hold <int> h; h.v = 1;
   return (int) p.plus (0.5) + (int) h.plus (2L) + (int) h.plus (1.5);   // 2 + 3 + 2
}
