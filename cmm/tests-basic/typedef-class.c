/* typedef-class.c - the class of a type is asked of its SemType (docs/sem-types-plan.md step 5):
   class_of_type, class_of_ptr, class_of_array go through a name of a typedef and const -
   a constructor, a destructor and a member are found for a type written with such a name */
#include <stdio.h>

struct Item
{
   int value;
   Item () { value = 7; printf ("ctor\n"); }
   ~Item () { printf ("dtor %d\n", value); }
   int get () const { return value; }
};

typedef Item Thing;
typedef const Item ConstThing;
typedef Item * ItemPtr;
typedef const Thing * ConstPtr;
typedef Thing Pair [2];

int read (ConstThing & t) { return t.get () + t.value; }

int main ()
{
   Thing a;
   a.value = 1;
   ConstThing b;
   ItemPtr p = & a;
   ConstPtr q = & b;
   const Thing & r = a;
   printf ("%d %d %d %d %d\n", p->value, q->get (), r.value, read (a), read (b));
   {
      Pair two;
      two [0].value = 2;
      two [1].value = 3;
      Thing more [2];
      more [1].value = 4;
      printf ("%d %d %d\n", two [0].get () + two [1].get (), more [0].value, more [1].value);
   }
   Thing * h = new Thing;
   h->value = 5;
   delete h;
   return 0;
}
