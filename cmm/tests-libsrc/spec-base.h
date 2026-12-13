/* header of the "library" (compiled by g++: spec-base-impl.cpp) */
#include <type_traits>

/* a full specialization is the base of an instance: declared, used, then defined */
template <typename T> struct Spec { };
template <> struct Spec <int>;

template <typename T>
class List : public Spec <T>
{
public:
   int n;
   int size () const;
};

List <int> * early (List <int> * p);   // List <int> before the definition of Spec <int>

template <> struct Spec <int>
{
   int join (const char * s) const;
};

class IntList : public List <int>
{
public:
   IntList ();
   IntList (const IntList & other);
   ~IntList ();
};

/* an explicit constructor is not a conversion: take ("abc") is take (const Str &) */
class Lat
{
public:
   explicit Lat (const char * s);
   int v;
};

class Str
{
public:
   Str (const char * s);
   Str (const Str & other);
   ~Str ();
   int len;
   /* operators declared only as friends in the class (QString of Qt 5) */
   friend bool operator == (const Str & a, const Str & b);
   friend inline bool operator != (const Str & a, const Str & b) { return ! (a == b); }
};

class User
{
public:
   int take (const Str & s) const;
   int take (Lat l) const;
};

/* a parameter without a name with a type of a namespace does not hide the namespace */
namespace lib { class Thing { public: int k; }; template <bool B, class T = void> struct when { typedef T type; }; }
template <typename Q, typename lib::when <true, int>::type = 0> int probe (Q x);

template <class T>
class Box
{
public:
   T v;
   int weight () const;
};

/* an instance asked for only by a constant of a class is not compiled */
template <typename T> static constexpr bool trivial () { return std::is_trivial <T>::value; }

template <typename T>
class Info
{
public:
   enum { isComplex = ! trivial <T> () };
   T data;
};

class Holder
{
public:
   Info <int> info;
   int value () const;
};
