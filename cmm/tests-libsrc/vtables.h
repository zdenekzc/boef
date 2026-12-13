/* header of the "library" (vtables-impl.cpp is compiled by g++, vtables.cc by cmm) */

class Shape              /* key function: the destructor (g++) */
{
public:
   Shape ();
   virtual ~Shape ();
   virtual int area () const;
   virtual const char * name () const = 0;
   int w;
};

class Named              /* the second base with virtual methods (g++) */
{
public:
   virtual ~Named ();
   virtual int id () const;
   int n;
};

class Marker             /* no key function: weak tables in every unit that needs them */
{
public:
   virtual int mark () const = 0;
};

class Text               /* a member with a destructor (g++) */
{
public:
   Text (const char * s);
   ~Text ();
   const char * s;
};

class Rect : public Shape, public Named, public Marker   /* key function area (): cmm */
{
public:
   Rect (int a, int b);
   ~Rect ();
   int area () const;
   const char * name () const;
   int id () const;
   int mark () const;
   int h;
};

class Label : public Rect   /* no declared destructor: the implicit one is in its tables (cmm) */
{
public:
   Label ();
   int area () const;
   Text text;
};

int run (Shape * s);   /* g++: calls through the bases, dynamic_cast, delete through Named * */
