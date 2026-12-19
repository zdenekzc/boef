/* uchar-text.c - unsigned char data [13] = "NETSCAPE2.0"; an array of characters of any sign from a text */
#include <stdio.h>
typedef unsigned char uchar;
static uchar g [6] = "abc";
int main ()
{
   uchar data [13] = "NETSCAPE2.0";
   signed char s [4] = "xy";
   data [11] = 1;
   printf ("%c%c %d %d %d %c %c %d\n", data [0], data [10], data [11], data [12], (int) sizeof (data), s [1], g [2], g [5]);
   return 0;
}
