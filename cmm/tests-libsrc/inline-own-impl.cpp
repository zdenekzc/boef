// the "library" of inline-own.cc, compiled by g++ (it does not see the header of the program)
#include <stdio.h>
#include "sys/own-base.h"

Base::Base () { }
Base::~Base () { printf ("~Base\n"); }
int Base::value () const { return -1; }

int use (Base * b)
{
   int v = b->value ();
   delete b;
   return v;
}
