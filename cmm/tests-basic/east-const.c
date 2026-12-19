/* east-const.c - const after the words of a simple type (unsigned char const t [4], char const * s);
   p - q with elements of 12, 24 and 7 bytes (no power of two) */
#include <stdio.h>
#include <stdlib.h>
typedef struct { int a; int b; int c; } Item;    /* 12 bytes */
typedef struct { long x; long y; long z; } Big;  /* 24 bytes */
typedef struct { char t [7]; } Odd;              /* 7 bytes */
static unsigned char const table [4] = { 1, 2, 3, 4 };
static long sum (char const * s, unsigned char const * const p, int const n)
{
   long r = 0; int i;
   for (i = 0; i < n; i ++) r += p [i] + (s [i] - 'a');
   return r;
}
int main ()
{
   Item items [10];
   Big bigs [10];
   Odd odds [10];
   Item * pi = & items [7];
   Big * pb = & bigs [9];
   Odd * po = & odds [5];
   unsigned int const k = 3;
   long const m = 2;
   printf ("%d %d %d %d\n", (int) (pi - items), (int) (pb - & bigs [2]), (int) (po - odds), (int) (items - pi));
   printf ("%ld %u %ld\n", sum ("abcd", table, 4), k, m);
   return 0;
}
