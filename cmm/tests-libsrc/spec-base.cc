// source compiled by cmm --lib-headers: a full specialization of a class template of a header
// as the base of an instance, no conversion by an explicit constructor, an argument of a
// template with a namespace, an instance of a function template used only by a constant,
// operators declared as friends in a class
#include "spec-base.h"

int test (IntList & list, User & user, Holder & h)
{
   Box <lib::Thing> b;
   b.v.k = 5;
   Str s1 ("ab");
   Str s2 ("cd");
   Str s3 ("xyz");
   int eq = 0;
   if (s1 == s2) eq += 100000;    // the same length
   if (s1 != s3) eq += 200000;
   if (s1 == s3) eq += 400000;
   return eq + list.join ("-") + list.size () + user.take ("abc") + b.weight () + h.value ();
}
