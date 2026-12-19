/* placement.c - new (p) T (args) and p->~T () of a class of the source and of a number */
#include <stdio.h>
class Point
{
public:
   int x, y;
   Point (int a, int b) { x = a; y = b; printf ("Point %d %d\n", x, y); }
   ~Point () { printf ("~Point %d %d\n", x, y); }
};
class Plain
{
public:
   int v;
};
class Mark
{
public:
   int m;
   Mark (int a) { m = a; }
   Mark (const char * s) { m = 0; }
   ~Mark () { printf ("~Mark %d\n", m); }
};
/* in the text of the instance: p->~Mark () of a class whose constructors take arguments (the name
   Mark after ~ is not a call of a constructor) */
template <class T> void destroy_at (T * p) { p->~T (); }
int main ()
{
   long buf [4];
   Point * p = new (buf) Point (1, 2);
   printf ("%d %d %d\n", p->x, p->y, (int) ((void *) p == (void *) buf));
   p->~Point ();
   Point * q = new (buf + 2) Point (3, 4);
   q->~Point ();
   long nb [1];
   int * n = new (nb) int (7);
   printf ("%d\n", * n);
   Plain * c = new (buf) Plain;
   c->v = 5;
   printf ("%d\n", c->v);
   Mark * k = new (buf) Mark (8);
   destroy_at (k);
   return 0;
}
