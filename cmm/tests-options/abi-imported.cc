// abi-imported.cc - a class of the source with a base or a member that is an imported class of
// C++ (the attribute size: its declaration does not say how large it is) keeps the layout of
// C-- - the members of the derived class come after the whole base (test-options.sh,
// --import-classes; docs/options-and-classes-plan.md B2)

#include <stdio.h>
#include <stddef.h>

extern "C++"
{
class Blob [[ size = 48, align = 8 ]]
{
public:
};
}

struct Derived : public Blob
{
   int count;
   char tag;
};

struct Holder
{
   char tag;
   Blob blob;
   int count;
};

struct Plain
{
   long x;
   int a;
};

struct Tail : Plain
{
   char c;
};

int main ()
{
   printf ("Blob %d\n", (int) sizeof (Blob));
   printf ("Derived %d count %d tag %d\n", (int) sizeof (Derived), (int) offsetof (Derived, count), (int) offsetof (Derived, tag));
   printf ("Holder %d blob %d count %d\n", (int) sizeof (Holder), (int) offsetof (Holder, blob), (int) offsetof (Holder, count));
   printf ("Tail %d c %d\n", (int) sizeof (Tail), (int) offsetof (Tail, c));
   return 0;
}
