/* header of the program itself (not in a -isystem directory): no other compiler makes the code
   of its inline functions - cmm reads their bodies when the unit uses them */
#include <stdio.h>
#include "own-base.h"

class Counter : public Base       /* no key function: weak tables; the methods are inline */
{
public:
   Counter (int start) : n (start) { }
   ~Counter () { printf ("~Counter %d\n", n); }
   void add (int k) { n += k; }
   int add (int a, int b) { n += a * b; return n; }
   int value () const { return n; }
   int unused () { return missing (n); }      /* never used: its body is not read */
   int n;
};

struct Pair                        /* the constructor is called without a name */
{
   Pair () : a (3), b (4) { }
   int sum () const { return a + b; }
   int a, b;
};

inline int twice (int x) { return 2 * x; }
inline int twice (int x, int y) { return 2 * x * y; }

class Point                        /* constructors and a method defined outside of the class */
{
public:
   constexpr Point ();
   Point (int a);
   Point (int a, int b);
   int sum () const;
   int x, y;
};

constexpr inline Point::Point () : x (0), y (0) { }
inline Point::Point (int a) : x (a), y (0) { }
inline Point::Point (int a, int b) { x = a; y = b; }
inline int Point::sum () const { return x + y; }

