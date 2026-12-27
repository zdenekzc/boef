// va_list between cmm and gcc (ARM64: the va_list of AAPCS64): a va_list of cmm given to vsnprintf
// of the C library, a va_list of gcc read by va_arg of cmm, ... of cmm
#include <stdio.h>
#include "abi-stdarg.h"
int cmm_fmt (char * buf, int n, const char * fmt, ...) { va_list ap; va_start (ap, fmt); int r = vsnprintf (buf, n, fmt, ap); va_end (ap); return r; }
double cmm_vsum (int n, va_list ap) { double s = 0; for (int i = 0; i < n; i++) { long k = va_arg (ap, long); double d = va_arg (ap, double); s += k * d; } return s; }
extern double gcc_sum (int n, ...);
long cmm_isum (int n, ...) { va_list ap; va_start (ap, n); long s = 0; for (int i = 0; i < n; i++) s = s * 10 + va_arg (ap, int); va_end (ap); return s; }
int main ()
{
   char b [200];
   cmm_fmt (b, 200, "%d %s %.2f %ld %d %d %d %d %d %.1f", 1, "two", 3.25, 4L, 5, 6, 7, 8, 9, 10.5);
   printf ("[%s]\n", b);
   printf ("%.2f\n", gcc_sum (5, 1L, 0.5, 2L, 0.25, 3L, 1.0, 4L, 2.0, 5L, 0.1));
   printf ("%ld\n", cmm_isum (9, 1, 2, 3, 4, 5, 6, 7, 8, 9));
   return 0;
}
