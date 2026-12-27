// the part of tpl-qt4.cc compiled by g++
#include <stdio.h>
#include "tpl-qt4.h"
D & D::operator << (long c) { printf ("long %ld ", c); return * this; }
D & D::operator << (int i) { printf ("int %d ", i); return * this; }
D & D::operator << (unsigned long c) { printf ("ulong %lu ", c); return * this; }
D & D::operator << (unsigned int i) { printf ("uint %u ", i); return * this; }
D & D::operator << (const void * p) { printf ("ptr "); return * this; }
D & D::operator << (const char * str) { printf ("str %s ", str); return * this; }
D & D::operator << (const Str & str) { printf ("Str %s ", str.s); return * this; }
static Str g_s [2] = { Str ("a"), Str ("b") };
Lst2 * make_list () { static Lst2 l; l.a = g_s; l.n = 2; return & l; }
