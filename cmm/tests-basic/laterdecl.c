/* ve tride: pouziti deklarace, ktera nasleduje az za telem metody (C++: telo metody vidi
   celou tridu) - odlozene parsovani tel metod a konstruktoru (comp.cc on_open_function) */
#include <stdio.h>

class A
{
public:
   int get () { return x + twice (y); }           // pozdejsi polozky a metoda
   int f () { return g (1) + g (1.5); }           // pozdejsi pretizeni
   int item () { Item it; it.v = 5; return it.v; }   // pozdejsi vnoreny typ
   int temp () { return Item (3).v + Pair (4, 5).sum (); }   // pozdejsi typ jako docasny objekt
   int num () { Num n = 4; return n; }            // pozdejsi typedef
   int lim () { return N + limit (); }            // pozdejsi vycet a staticka metoda
   int w = limit () * 10 + N;                     // = hodnota polozky: pozdejsi metoda a vycet
   A () : x (1), y (2) { Item i; i.v = 10; x = x + i.v - 10; }   // konstruktor: pozdejsi typ v tele
   int twice (int v) { return 2 * v; }
   int g (int v) { return 10; }
   int g (double v) { return 20; }
   static int limit () { return 3; }
   struct Item { int v; Item () { v = 0; } Item (int a) { v = a; } };
   struct Pair { int a; int b; Pair (int p, int q) { a = p; b = q; } int sum () { return a + b; } };
   typedef int Num;
   enum { N = 7 };
   int x, y;
};

class Outer
{
public:
   int f () { return in.g () + K; }               // vnorena trida s vlastni pozdejsi polozkou
   class Inner
   {
   public:
      int g () { return w * 2; }
      int w = 21;
   };
   Inner in;
   enum { K = 100 };
};

int main ()
{
   A a;
   printf ("%d %d %d %d %d %d %d\n", a.get (), a.f (), a.item (), a.temp (), a.num (), a.lim (), a.w);
   Outer o;
   printf ("%d\n", o.f ());
   return 0;
}
