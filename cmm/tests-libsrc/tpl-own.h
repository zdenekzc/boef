/* header of the program (not in a -isystem directory): class templates whose methods are
   defined in the class and outside of it, members of anonymous unions */
struct Data { int ref; int size; };

template <class T>
class Box
{
public:
   Box () : n (0) { }
   void put (const T & x) { v = x; n ++; }
   T get () const { return v; }
   int count () const;
   T twice () const;
   T v;
   int n;
};

template <class T> int Box <T>::count () const { return n; }
template <class T> T Box <T>::twice () const { Box b; b.put (v); return b.get () + v; }

template <class T>
class Arr
{
public:
   Arr (Data * x) : d (x) { pad = 7; }
   int size () const { return d->size + p.ref; }
   int raw () const { return pad; }
   int pad;
   union { Data * d; long bits; };
   struct { Data p; };
};

int library_value ();   /* (the "library": tpl-own-impl.cpp) */
