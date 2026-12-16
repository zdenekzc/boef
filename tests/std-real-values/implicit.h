// implicit.h - for implicit.cc: a class with virtual methods and without a constructor
#include <cstdio>
class Sizes
{
public:
   virtual bool size_of (int e, long long & v) = 0;
   virtual bool wide () { return false; }
};
