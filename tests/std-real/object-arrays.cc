// large local arrays of objects: the constructor and the destructor of every element
// cmm-needs: one-class
#include <stdio.h>
struct Map { inline Map () : used (0) { } unsigned char pix; unsigned char used; unsigned rgb; };
struct Tag { Tag () : n (7) { } ~ Tag () { printf ("~%d ", n); } int n; };
static int run (int k)
{
   const int size = 1021;
   Map t [size];
   int s = 0;
   for (int i = 0; i < size; i ++) { s += t [i].used; t [i].used = 3; t [i].rgb = i; }
   Tag g [300];
   int q = 0;
   for (int i = 0; i < 300; i ++) { q += g [i].n; g [i].n = 1; }
   return s + q + t [k].rgb;
}
int main () { printf ("%d\n", run (5)); printf ("%d\n", run (6)); return 0; }
