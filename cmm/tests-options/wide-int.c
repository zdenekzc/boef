/* wide-int.c - cmm.bin --wide-int: the intermediate results of int have 64 bits, a store to an
   int keeps 4 bytes (test-options.sh: --basic and --pasm, with the option and without it) */
#include <stdio.h>

int main ()
{
   int a = 2000000000;
   int b = 2000000000;
   long sum = a + b;              // wide: 4000000000; as in C: -294967296
   long prod = a * 3 / 3;         // wide: 2000000000; as in C: 568344234
   int stored = a + b;            // 4 bytes in both: -294967296
   int half = (a + b) / 2;        // wide: 2000000000; as in C: -147483648
   printf ("%ld\n", sum);
   printf ("%ld\n", prod);
   printf ("%d\n", stored);
   printf ("%d\n", half);
   return 0;
}
