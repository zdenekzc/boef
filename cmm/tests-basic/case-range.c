/* case-range.c - case low ... high: of GNU in every generator (the LLVM back end took only
   the first value of the range until 2026-12-26), with default in the middle and a fall through */
#include <stdio.h>

int kind (int c)
{
   int r = 0;
   switch (c)
   {
      case 'a' ... 'f': r = 1; break;
      default: r = 9; break;
      case '0' ... '9': r = 2;
      case -3 ... -1: r += 10; break;
      case 200: r = 3;
   }
   return r;
}

int main ()
{
   printf ("%d %d %d %d %d %d %d %d\n", kind ('a'), kind ('f'), kind ('g'), kind ('0'), kind ('9'), kind (-2), kind (200), kind (-4));
   return 0;
}
