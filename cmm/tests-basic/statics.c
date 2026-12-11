#include <stdio.h>
#include <string>
using namespace std;
int calls = 0;
int f () { calls ++; return 40 + calls; }
struct Res { int id; Res () { id = 7; printf ("ctor\n"); } Res (int k) { id = k; printf ("ctor %d\n", k); } ~Res () { printf ("dtor %d\n", id); } };
int g ()
{
   static int n = f ();
   static string s = string ("a") + "b";
   static Res r (n);
   n ++;
   r.id ++;
   printf ("%d %s %d\n", n, s.c_str (), r.id);
   return n;
}
int main () { g (); g (); g (); printf ("calls %d\n", calls); return 0; }
