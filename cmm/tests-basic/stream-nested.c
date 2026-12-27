// the statements inside a statement lowered while they are read (lower-lifetime.cc, the hooks
// of the parser; docs/lifetime-lowering.md 22.10): blocks and statements with a head inside
// if, loops and switch, objects with destructors in each, temporaries in a condition of a loop
// with a simple statement as its body
#include <stdio.h>

struct T
{
   int k;
   T (int a) { k = a; printf ("T %d\n", k); }
   ~T () { printf ("~T %d\n", k); }
   int get () { return k; }
};

int limit (int a) { return a; }

int loops (int n)
{
   int s = 0;
   int k = 0;
   while (k < n && T (100 + k).get () > 0)
      k ++;
   for (int i = 0; i < n; i ++)
   {
      T a (i);
      if (i == 1) continue;
      else if (i == 3)
      {
         T b (30);
         break;
      }
      else
         s += a.get ();
      while (s > 100) s /= 2;
   }
   do { T d (40); s ++; } while (s < 2);
   return s + k;
}

int pick (int n)
{
   T p (50);
   switch (n)
   {
      case 0:
         {
            T q (51);
            return q.get ();
         }
      case 1:
         if (limit (n) > 0)
            for (int i = 0; i < 2; i ++)
               if (i == 1) { T r (52 + i); return r.get () + p.get (); }
         break;
      default:
         if (n > 5) return 7;
         else if (n > 3) { T u (54); n += u.get (); }
         else n = -1;
   }
   return n;
}

// do: the body is lowered while it is read, the condition at the close
int dos (int n)
{
   int s = 0;
   T outer (60);
   if (n > 0)
      do
      {
         T a (61 + s);
         s ++;
         if (s == 2) continue;
         if (s > 3) break;
      }
      while (s < n);
   else
      do s --; while (s > -2);
   do
      if (s > 100) { T b (70); return b.get (); }
   while (s > 200);   // (a temporary object in the condition of do: not lowered yet, docs/lifetime-lowering.md 22.5)
   return s;
}

// a declaration in a head: the lowering makes another statement for while (T x = e) S
int data [4] = { 4, 5, 6, 0 };
int at = 0;
int * next_item () { if (data [at] == 0) return 0; return & data [at ++]; }

int decls (int n)
{
   int s = 0;
   while (int * p = next_item ())
   {
      T a (* p);
      if (* p == 5) continue;
      s += a.get ();
   }
   if (int k = n * 2)
      while (int left = k - s)
         if (left > 0) { s += left; } else s = k;
   switch (int m = s % 3) { case 0: s += 100; break; default: s += m; }
   return s;
}

int start = limit (3) + 1;   // (an initializer that goes to the start of main)

int main ()
{
   printf ("%d\n", start);
   printf ("%d\n", decls (20));
   printf ("%d\n", dos (9));
   printf ("%d\n", dos (0));
   printf ("%d\n", loops (5));
   printf ("%d\n", pick (0));
   printf ("%d\n", pick (1));
   printf ("%d\n", pick (4));
   printf ("%d\n", pick (2));
   printf ("%d\n", pick (9));
   return 0;
}
