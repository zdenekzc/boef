#include <stdio.h>
struct Str
{
   int n;
   Str () { n = 0; }
   Str (int k) { n = k; }
   Str (const Str & o) { n = o.n + 1; printf ("copy %d\n", n); }
   Str & operator = (const Str & o) { n = o.n + 100; printf ("assign %d\n", n); return * this; }
   ~ Str () { printf ("end %d\n", n); }
};
struct Shape
{
   int a;
   Shape () { a = 0; }
   virtual int area () { return a; }
};
struct Box : Shape
{
   int b;
   Box () { b = 5; }
   virtual int area () { return a * b; }
};
struct Plain { int x; char c; };
struct Holder
{
   Shape items [2];
   Str s;
   Plain p;
   char tail;
};
struct Wrap : Holder { char extra; };
Holder & pick (Holder & a, Holder & b, bool first) { return first ? a : b; }
Shape make (int a) { Shape s; s.a = a; return s; }
Str mk (int n) { return Str (n); }
void put (Holder & r, const Holder & v) { r = v; }
int main ()
{
   Holder a, b, c;
   a.items [0].a = 1; a.items [1].a = 2; a.s.n = 10; a.p.x = 3; a.p.c = 'p'; a.tail = 't';
   c = b = a;
   printf ("%d %d %d %d %c %c\n", c.items [0].area (), c.items [1].area (), c.s.n, c.p.x, c.p.c, c.tail);
   Holder d;
   pick (b, d, false) = a;
   printf ("%d %d\n", d.items [1].a, d.s.n);
   bool f = true;
   (f ? b : d) = c;
   printf ("%d\n", b.s.n);
   Shape s1, s2;
   s1.a = 4;
   printf ("%d\n", (s2 = s1).area ());
   s2 = make (9);
   printf ("%d\n", s2.area ());
   Box bx; bx.a = 3;
   Shape & r = bx;
   r = make (7);
   printf ("%d\n", r.area ());
   Shape arr [2];
   arr [1] = bx;
   printf ("%d\n", arr [1].area ());
   Wrap w; w.extra = 'e'; w.tail = 'x';
   put (w, a);
   printf ("%c %c %d\n", w.extra, w.tail, w.s.n);
   Str t;
   t = mk (5);
   printf ("%d\n", t.n);
   Str u;
   u = t = mk (6);
   printf ("%d %d\n", t.n, u.n);
   Plain p1, p2; p1.x = 1; p1.c = 'a';
   p2 = p1;
   printf ("%d %c\n", p2.x, p2.c);
   return 0;
}
