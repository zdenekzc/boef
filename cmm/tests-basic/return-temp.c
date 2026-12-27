// return T (a); - the object is made in the result of the function, as in C++: no copy and
// no destructor of a temporary object (lower-lifetime.cc return_moved, the flag moved_result)
#include <stdio.h>
#include <string>
using std::string;

struct T
{
   int k;
   T (int a) { k = a; printf ("T %d\n", k); }
   ~T () { printf ("~T %d\n", k); }
   int get () { return k; }
};

struct C
{
   int k;
   C (int a) { k = a; printf ("C %d\n", k); }
   C (const C & o) { k = o.k + 1000; printf ("copy %d\n", k); }
   ~C () { printf ("~C %d\n", k); }
};

struct S
{
   string name;
   int n;
   S (string a, int b) { name = a; n = b; }
   ~S () { printf ("~S %s\n", name.c_str ()); }
};

struct V
{
   int k;
   V (int a) { k = a; }
   virtual ~V () { printf ("~V %d\n", k); }
   virtual int f () { return k; }
};

T mk (int a) { return T (a); }
T mk2 (int a) { T other (a + 50); if (a > 3) return T (a); return (T (a + 1)); }
C mc (int a) { return C (a); }
S ms (int a) { T local (70); return S ("s" + std::to_string (a), a); }
V mv (int a) { return V (a); }
T inner (int a) { return T (T (a).get () + 1); }

int main ()
{
   printf ("%d\n", mk (1).get ());
   { T x = mk (2); printf ("x %d\n", x.get ()); }
   printf ("%d\n", mk2 (5).get ());
   printf ("%d\n", mk2 (1).get ());
   { C c = mc (3); printf ("c %d\n", c.k); }
   { S s = ms (4); printf ("s %s %d\n", s.name.c_str (), s.n); }
   printf ("%d\n", mv (6).f ());
   printf ("%d\n", inner (8).get ());
   return 0;
}
