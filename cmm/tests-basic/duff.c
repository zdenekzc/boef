/* duff.c - case labels inside a loop of a switch (Duff's device, qt_memfill of Qt 4;
   instr-asm-stat.cc switch_labels) */
#include <stdio.h>
void fill (int * dest, int value, int count)
{
   int n = (count + 7) / 8;
   switch (count & 0x07)
   {
   case 0: do { *dest++ = value;
   case 7:      *dest++ = value;
   case 6:      *dest++ = value;
   case 5:      *dest++ = value;
   case 4:      *dest++ = value;
   case 3:      *dest++ = value;
   case 2:      *dest++ = value;
   case 1:      *dest++ = value;
   } while (--n > 0);
   }
}
int main ()
{
   int a [40];
   for (int k = 1; k < 30; k += 7)
   {
      for (int i = 0; i < 40; i ++) a [i] = 0;
      fill (a, 3, k);
      int sum = 0;
      for (int i = 0; i < 40; i ++) sum += a [i];
      printf ("%d ", sum);
   }
   printf ("\n");
   return 0;
}
