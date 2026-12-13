#include <stdio.h>
#include <string.h>
#include <type_traits>
#include "spec-base.h"
int Spec <int>::join (const char * s) const { return 1000 * (int) strlen (s); }
template <> int List <int>::size () const { return n; }
IntList::IntList () { n = 7; }
IntList::IntList (const IntList & other) { n = other.n; }
IntList::~IntList () { }
Lat::Lat (const char * s) { v = 1; }
Str::Str (const char * s) { len = (int) strlen (s); }
Str::Str (const Str & other) { len = other.len; }
Str::~Str () { }
bool operator == (const Str & a, const Str & b) { return a.len == b.len; }
int User::take (const Str & s) const { return 100 * s.len; }
int User::take (Lat l) const { return -1; }
template <> int Box <lib::Thing>::weight () const { return 10 * v.k; }
int Holder::value () const { return 20000; }
int test (IntList & list, User & user, Holder & h);
int main () { IntList l; User u; Holder h; printf ("%d\n", test (l, u, h)); return 0; }
