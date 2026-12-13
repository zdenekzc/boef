/* header of the program: forms of templates that mean something only for classes -
   new (p) T (x), p->~T (), a base named as an instance in the list of a constructor */
#include <stdio.h>
#include <new>
struct Str { Str (int v) : n (v) { printf ("Str %d\n", n); }  Str (const Str & o) : n (o.n + 100) { printf ("copy %d\n", n); }  ~Str () { printf ("~Str %d\n", n); }  int n; };
template <class T> struct Slot
{
   char buf [16];
   void put (const T & x) { new (buf) T (x); }
   T * get () { return reinterpret_cast <T *> (buf); }
   void drop () { reinterpret_cast <T *> (buf)->~T (); }
};
template <class T> struct Base { Base (int k) : key (k) { }  int key; };
struct Derived : Base <int> { Derived (int k) : Base <int> (k + 1) { } };
