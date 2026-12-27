// pointer to a pointer to a function: (* f) () reads the pointer, (* g) () and (** g) () call
// g (the static widgets of the panel of ToaruOS: for (T (** w) (void) = list; * w; w ++) (* w) ();)
#include <stdio.h>
typedef struct W { int v; } W;
static int s = 0;
static W wa, wb;
static W * a (void) { s = s * 10 + 1; return &wa; }
static W * b (void) { s = s * 10 + 2; return &wb; }
int main ()
{
   W * (* list [3]) (void);
   list [0] = a; list [1] = b; list [2] = NULL;
   for (W * (** f) (void) = list; * f; f ++) (* f) ();
   W * (* g) (void) = b;
   (* g) ();
   (** g) ();
   printf ("%d\n", s);
   return 0;
}
