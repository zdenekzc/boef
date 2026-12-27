// the part of secbase.cc compiled by g++
#include "secbase.h"
A::~A () { } long A::fa () { return a; }
I::~I () { } long I::get () { return -1; }
D::D () { a = 1; i = 2; d = 3; } long D::get () { return d * 10 + i; }
