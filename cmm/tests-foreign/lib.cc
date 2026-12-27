/* lib.cc - a small library of C++ for test-foreign.sh (compiled by g++ to libforeign.so): its
   class is known to the programs of the test only by its name, the methods come from the
   symbols of the library (docs/basic-foreign-names.md, step 3) */
#include <cstdio>
#include <cstring>
class Counter
{
   int n;
   const char * title;
public:
   Counter ();
   void add (int k);
   void add (int k, int times);
   void name (const char * s);
   void show () const;
   int value () const;
   static void banner (const char * s);
};
Counter::Counter () : n (0), title ("counter") { }
void Counter::add (int k) { n += k; }
void Counter::add (int k, int times) { n += k * times; }
void Counter::name (const char * s) { title = s; }
void Counter::show () const { printf ("%s = %d\n", title, n); }
int Counter::value () const { return n; }
void Counter::banner (const char * s) { printf ("-- %s --\n", s); }
extern "C" Counter * make_counter () { return new Counter; }

/* a class with two bases: the methods of the bases are found through the type information of
   the class (classes with a virtual function), the second base is not at the start of the object */
class Named
{
   const char * title;
public:
   Named ();
   virtual ~Named ();
   void name (const char * s);
   void hello () const;
};
class Sized
{
   int w;
public:
   Sized ();
   virtual ~Sized ();
   void resize (int k);
   void size () const;
};
class Box : public Named, public Sized
{
   int n;
public:
   Box ();
   void fill (int k);
   void show () const;
};
Named::Named () : title ("nobody") { }
Named::~Named () { if (strcmp (title, "nobody") != 0) printf ("bye %s\n", title); }
void Named::name (const char * s) { title = s; }
void Named::hello () const { printf ("hello %s\n", title); }
Sized::Sized () : w (1) { }
Sized::~Sized () { }
void Sized::resize (int k) { w = k; }
void Sized::size () const { printf ("size %d\n", w); }
Box::Box () : n (0) { }
void Box::fill (int k) { n += k; }
void Box::show () const { hello (); size (); printf ("filled %d\n", n); }
extern "C" Box * make_box () { return new Box; }
extern "C" void report (const Sized * s) { s->size (); }

/* the factory of this library (comp-foreign.cc): it makes Box by its name, and it tells the size
   of Session and the members the symbols do not give (the constructor as a function of C, the
   result of run) */
#include <cstring>
#include <new>
class Session
{
   int count;
   const char * title;
public:
   Session (int & n, const char * t);
   ~Session ();
   void list () const;
   static int run ();
};
static int sessions = 0;
Session::Session (int & n, const char * t) : count (n), title (t) { sessions ++; n ++; }
Session::~Session () { printf ("end of %s\n", title); sessions --; }
void Session::list () const { printf ("session %s, %d\n", title, count); }
int Session::run () { return sessions * 10; }
extern "C" void cm_session_begin (void * self, int * n, const char * t) { new (self) Session (* n, t); }
extern "C" void cm_session_end (void * self) { ((Session *) self)->~Session (); }
extern "C" int cm_session_run () { return Session::run (); }

extern "C" int cm_factory_known (const char * cls) { return strcmp (cls, "Box") == 0; }
extern "C" void * cm_factory_create (const char * cls, void * parent)
{
   if (strcmp (cls, "Box") != 0) return nullptr;
   Box * b = new Box;
   if (parent != nullptr) b->name ("child");   // (the parent: only whether there is one)
   return b;
}
extern "C" long cm_factory_size (const char * cls) { return strcmp (cls, "Session") == 0 ? (long) sizeof (Session) : 0; }
extern "C" const char * cm_factory_declarations (const char * cls)
{
   if (strcmp (cls, "Session") != 0) return "";
   return "   Session (int & p1, const char * p2) [[ name = cm_session_begin ]];\n"
          "   ~Session () [[ name = cm_session_end ]];\n"
          "   static int run () [[ name = cm_session_run ]];\n";
}
