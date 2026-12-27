/* abi-layout.cc - the layout of a class of the source (step B2 of
   docs/options-and-classes-plan.md): by the Itanium C++ ABI in --basic and --pasm (the same
   numbers as g++: abi-layout.txt), by the rules of C-- with -fno-abi-layout
   (abi-layout.plain.txt). Base is not a POD (a destructor): Derived puts its member in the
   tail padding of Base. Empty takes no place as a base. Mid has a member that is an instance
   of a template of the source (Tail <char>): it is laid out by the ABI too, so Top puts its
   member in the tail padding of Mid. */
#include <stdio.h>

struct Base
{
   long a;
   char b;
   ~Base () { }
};

struct Derived : public Base
{
   char c;
};

struct Empty
{
   void hello () { printf ("hello\n"); }
};

struct Holder : public Empty
{
   int value;
};

template <class T>
struct Tail
{
   long a;
   T b;
   ~Tail () { }
};

struct Mid
{
   Tail <char> t;
   char m;
};

struct Top : public Mid
{
   char c;
};

int main ()
{
   Derived d;
   d.a = 1; d.b = 'x'; d.c = 'y';
   Holder h;
   h.value = 7;
   h.hello ();
   printf ("%d %d\n", (int) sizeof (Base), (int) sizeof (Derived));
   printf ("%d %d\n", (int) sizeof (Empty), (int) sizeof (Holder));
   printf ("%ld %c %c %d\n", d.a, d.b, d.c, h.value);
   Top t;
   t.t.a = 2; t.t.b = 'p'; t.m = 'q'; t.c = 'r';
   printf ("%d %d %d\n", (int) sizeof (Tail <char>), (int) sizeof (Mid), (int) sizeof (Top));
   printf ("%ld %c %c %c\n", t.t.a, t.t.b, t.m, t.c);
   return 0;
}
