#include <stdio.h>
struct Str
{
   int n;
   Str () { n = 0; printf ("make\n"); }
   Str (int k) { n = k; printf ("make %d\n", n); }
   Str (const Str & o) { n = o.n + 1; printf ("copy %d\n", n); }
   Str & operator = (const Str & o) { n = o.n + 100; printf ("assign %d\n", n); return * this; }
   ~ Str () { printf ("end %d\n", n); }
};
struct Holder
{
   Str s;
   int x;
};
Str g (50);
Str simple (int n) { Str s; s.n = n; return s; }
Str twice (bool c)
{
   Str other (7);
   Str s (1);
   if (c) { s.n = 2; return s; }
   s.n = 3;
   return s;
}
Str loop (int n)
{
   Str r (10);
   for (int i = 0; i < n; i ++)
   {
      Str t (20 + i);
      if (i == 1) r.n = t.n;
   }
   return r;
}
Str param (Str p) { p.n += 10; return p; }
Str stat () { static Str s (30); return s; }
Str ref () { Str & r = g; return r; }
Str paren () { Str s (40); return (s); }
Holder hold (int n) { Holder h; h.s.n = n; h.x = n + 1; return h; }
int main ()
{
   Str a = simple (5);
   printf ("a %d\n", a.n);
   Str b = twice (true);
   Str c = twice (false);
   printf ("b %d c %d\n", b.n, c.n);
   Str d = loop (3);
   printf ("d %d\n", d.n);
   Str e = param (a);
   printf ("e %d\n", e.n);
   Str f = stat ();
   Str h = ref ();
   printf ("f %d h %d\n", f.n, h.n);
   Str p = paren ();
   printf ("p %d\n", p.n);
   Holder k = hold (60);
   printf ("k %d %d\n", k.s.n, k.x);
   a = simple (70);
   printf ("a %d\n", a.n);
   simple (80);
   printf ("%d\n", simple (90).n);
   return 0;
}
