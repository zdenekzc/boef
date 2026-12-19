/* lambda.c - lambda expressions (cmm.g lambda_expr, comp.cc on_lambda_value, docs/lambda.md):
   the parser makes a class of the expression - the captured variables are its members, the
   body is its operator (). Captures by copy and by reference, this, parameters, mutable,
   the type of the result. Valid C++: the expected output is from g++. */

#include <stdio.h>

template <class F> void call (F f) { f (); }
template <class F> int call1 (F f, int x) { return f (x); }

class W
{
public:
   int n;
   enum Kind { small, big };
   void show (int a) { printf ("show %d %d\n", a, n); }
   int twice () { return 2 * n; }
   void run (int p);
};

void W::run (int p)
{
   int k = 10;
   int total = 0;
   call ([=] { show (k + p); });                       // this, k and p copied
   call ([this, k] { n = n + k; show (twice ()); });
   call ([&] { total = total + k + big; });            // total and k referenced, a constant of W
   call ([&total, p] { total += p; });
   printf ("total %d\n", total);
   printf ("%d\n", call1 ([=] (int x) { return x * k + n; }, 4));
   printf ("%d\n", call1 ([] (int x) -> int { return x + 1; }, 4));
   int m = 2;
   call ([=] () mutable { m ++; printf ("m %d\n", m); });
   printf ("m outside %d\n", m);
}

int twice (int v)
{
   int r = 0;
   call ([&r, v] { r = 2 * v; });
   return r;
}

int main ()
{
   W w;
   w.n = 7;
   w.run (5);
   printf ("%d\n", twice (21));
   const char * text = "abc";
   call ([text] { printf ("%s\n", text); });
   return 0;
}
