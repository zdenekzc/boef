/* typedef-char.c - the kind of a type is asked of its SemType (docs/sem-types-plan.md step 5):
   a name of a typedef is the type it names - uchar is an unsigned char for a cast, a
   conversion from double and a read from memory (the walk of the nodes did not go through
   the name) */
#include <stdio.h>

typedef unsigned char uchar;
typedef signed char schar;
typedef uchar byte;
typedef char * text;

int main ()
{
   int n = 300;
   double d = 200.0;
   uchar a = (uchar) n;
   schar b = (schar) 200;
   byte c = (byte) d;
   schar e = (schar) (d - 300.0);
   uchar data [2];
   data [0] = 250;
   data [1] = 5;
   int sum = data [0] + data [1];
   text t = "abc";
   printf ("%d %d %d %d %d %c\n", a, b, c, e, sum, t [1]);
   return 0;
}
