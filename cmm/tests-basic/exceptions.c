/* vyjimky: throw / catch podle typu, catch (...), throw; v obsluze, vnorene try, vyjimka
   pres volani a smycky, destruktory lokalnich objektu pri sireni, objekt jako vyjimka,
   return z obsluhy, vedlejsi efekty vyrazu s vyjimkou se neprovedou */
#include <stdio.h>
#include <string>
using namespace std;
class Fault
{
public:
   int code;
   Fault (int c) { code = c; }
};
class Special : public Fault
{
public:
   Special () : Fault (7) { }
};
class Guard
{
public:
   int id;
   Guard (int i) { id = i; printf ("guard %d\n", id); }
   ~Guard () { printf ("~guard %d\n", id); }
};
int depth (int n)
{
   Guard g (n);
   if (n == 0) throw Fault (42);
   return depth (n - 1) + 1;
}
int f (int x)
{
   if (x == 3) throw x * 10;
   if (x == 4) throw 2.5;
   return x;
}
int handled (int x)
{
   try { return f (x); }
   catch (int e) { return - e; }
}
void rethrow (int x)
{
   try { f (x); }
   catch (...) { printf ("rethrow\n"); throw; }
}
int main ()
{
   int s = 0;
   for (int i = 0; i < 6; i ++)
   {
      try
      {
         s += f (i);
         printf ("ok %d\n", i);
      }
      catch (int e) { printf ("int %d\n", e); }
      catch (double d) { printf ("double %g\n", d); }
   }
   printf ("s %d\n", s);
   try { depth (2); }
   catch (Fault & e) { printf ("fault %d\n", e.code); }
   printf ("handled %d %d\n", handled (1), handled (3));
   try { rethrow (3); }
   catch (int e) { printf ("outer %d\n", e); }
   try
   {
      try { f (4); }
      catch (int e) { printf ("wrong\n"); }
   }
   catch (double d) { printf ("nested %g\n", d); }
   int k = 0;
   while (k < 10)
   {
      try { if (k == 2) throw k; k ++; }
      catch (int e) { printf ("loop %d\n", e); break; }
   }
   printf ("k %d\n", k);
   try { throw string ("text"); }
   catch (string & t) { printf ("string %s\n", t.c_str ()); }
   try { throw Special (); }
   catch (Fault & f) { printf ("base %d\n", f.code); }
   int calls = 0;
   for (int j = 0; j < 3; j ++)
   {
      try { if (j == 1) throw j; calls ++; }
      catch (int e) { continue; }
      calls += 10;
   }
   printf ("calls %d\n", calls);
   return 0;
}
