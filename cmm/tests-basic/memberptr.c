/* ukazatel na metodu (&T::f): .* a ->*, argumenty, virtualni metoda, staticka metoda,
   pole ukazatelu na metody (docs/backend-pipeline.md 8 bod 6, basic 2026-12-10) */
#include <stdio.h>
class Shape
{
public:
   int k;
   Shape () { k = 1; }
   virtual int area () { return 0; }
   int scale (int a, int b) { return (a + b) * k; }
   static int twice (int x) { return 2 * x; }
};
class Square : public Shape
{
public:
   int s;
   Square (int v) { s = v; k = 3; }
   int area () override { return s * s; }
};
int main ()
{
   Square q (4);
   Shape b;
   int (Shape::* m) () = & Shape::area;
   int (Shape::* sc) (int, int) = & Shape::scale;
   int (* st) (int) = & Shape::twice;
   Shape * p = & q;
   printf ("%d %d %d\n", (b.*m) (), (p->*m) (), (q.*sc) (1, 2));
   printf ("%d\n", st (21));
   int (Shape::* all [2]) () = { & Shape::area, & Shape::area };
   int sum = 0;
   for (int i = 0; i < 2; i ++) sum += (p->*all [i]) ();
   printf ("%d\n", sum);
   return 0;
}
