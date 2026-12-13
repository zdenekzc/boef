/* header of the "library" (compiled by g++: method-tpl-impl.cpp) */
class Col
{
public:
   int r;
   Col ();
   Col (const Col & c);
   Col (int v);
   ~Col ();
   Col & operator = (const Col & c);
   int red () const;
};

class Var
{
public:
   static const unsigned long bufSize = 2 * 8;
   int k;
   unsigned char buf [bufSize];   // dimension: a constant with a value
   int tail;
   template <typename T> inline T value () const { return T (k); }
   Col plain () const;
};

int scale (int a, int b = 3, int c = 10);   // values of the prototype for the definition in the source
