/* tplspec.c - uplne specializace sablon (comp.cc tpl_class_specialization,
   tpl_function_specialization): trida s jinymi polozkami a metodami, specializace pro ukazatel,
   funkce s explicitnimi argumenty, specializace pouzita z funkcni sablony a ze sablony metody.
   Platne C++ - vzor g++ primo z tohoto souboru. */

#include <stdio.h>

template <class T> class Info
{
   public:
      T v;
      Info (T x) : v (x) { }
      int id () { return 10; }
      T get () { return v; }
};

template <> class Info <char>
{
   public:
      int n;
      Info (char c) : n (c - 'a') { }
      int id () { return 20; }
      int get () { return n * 100; }
};

template <> class Info <int *>
{
   public:
      int * p;
      Info (int * x) : p (x) { }
      int id () { return 30 + * p; }
};

template <class T> int code (T x) { return 1; }
template <> int code <double> (double x) { return 2; }
template <> int code <const char *> (const char * s) { return 3; }

template <class T> int ident (T x) { Info <T> i (x); return i.id (); }

class Probe
{
   public:
      template <class T> int kind (T x) { return code (x) * 10 + ident (x); }
};

int main ()
{
   int k = 4;
   Info <int> n1 (5);
   Info <char> n2 ('c');
   Info <int *> n3 (& k);
   printf ("info %d %d %d %d %d\n", n1.id (), n2.id (), n3.id (), n1.get (), n2.get ());
   printf ("code %d %d %d %d\n", code (1), code (1.0), code ("x"), code <double> (7));
   printf ("ident %d %d %d\n", ident (1), ident ('z'), ident (& k));
   Probe p;
   printf ("probe %d %d\n", p.kind (2), p.kind (2.5));
   return 0;
}
