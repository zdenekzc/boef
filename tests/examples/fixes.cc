/* fixes.cc - konstrukce, ktere se drive prelozily spatne (2026-12-09):
   auto (typ z inicializatoru), docasny objekt T {a, b} / T (a, b) tridy bez
   konstruktoru (i throw T {a, b}), globalni objekt inicializovany vyrazem,
   operator () */

#include <stdio.h>
#include <string>
using namespace std;

struct Err { int code; int x; };
struct In { int a; int b; };
struct Out { In in; double d; };
struct Named { string name; int n; };

Err mk () { Err e; e.code = 21; e.x = 22; return e; }

Err g1 (11, 12);
Err g2 = Err { 13, 14 };
Err g3 = mk ();
Err g4 = g1;
Named g5 = Named { "glob", 4 };

struct Add
{
   int base;
   int operator () (int a, int b) { return base + a + b; }
   int operator () () { return base; }
};

struct Less
{
   bool operator () (int a, int b) const { return a < b; }
};

int apply (Add & f, int x) { return f (x, x); }

double half (int x) { return x / 2.0; }

void show (Err e) { printf ("arg %d %d\n", e.code, e.x); }

int counter ()
{
   static Err s = Err { 1, 2 };
   s.code ++;
   return s.code;
}

int main ()
{
   /* auto */
   auto d = half (5);
   auto c = 'x';
   int n = 3;
   auto & r = n;
   r = 7;
   const auto k = n * 2.0;
   Err e0 = mk ();
   auto * pe = &e0;
   auto ce = e0;
   auto s = string ("abc");
   s = s + "d";
   printf ("auto %.1f %c %d %.1f %d %d %s\n", d, c, n, k, pe->code, ce.x, s.c_str ());
   int sum = 0;
   for (auto i = 0; i < 4; i ++) sum += i;
   printf ("auto for %d\n", sum);

   /* docasne objekty tridy bez konstruktoru */
   Err a = Err { 7, 8 };
   Err b (5, 6);
   printf ("init %d %d %d %d\n", a.code, a.x, b.code, b.x);
   show (Err { 3, 4 });
   In i0; i0.a = 1; i0.b = 2;
   Out o (i0, 2.5);
   printf ("nested %d %d %.1f\n", o.in.a, o.in.b, o.d);
   Named nm = Named { "abc", 3 };
   printf ("string %s %d\n", nm.name.c_str (), nm.n);
   try { throw Err { 5, 6 }; }
   catch (Err e) { printf ("caught %d %d\n", e.code, e.x); }
   try { throw Err (); }
   catch (Err & e) { printf ("caught ref %d\n", e.code); }
   counter ();
   printf ("static %d\n", counter ());

   /* globalni objekty */
   printf ("global %d %d %d %d %d %d %d %d %s %d\n", g1.code, g1.x, g2.code, g2.x,
           g3.code, g3.x, g4.code, g4.x, g5.name.c_str (), g5.n);

   /* operator () */
   Add f;
   f.base = 100;
   Add * pf = &f;
   Less less;
   printf ("call %d %d %d %d %d\n", f (1, 2), f (), apply (f, 4), (* pf) (5, 5), less (1, 2) ? 1 : 0);

   printf ("O.K.\n");
   return 0;
}
