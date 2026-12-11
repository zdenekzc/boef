/* odr-c.c: Cell <char> - s -D ODR_SPEC uplna specializace z odr.h, jinak vzor (test-ti.sh, chyba ODR) */
#include "odr.h"
char get_c () { Cell <char> c; c.v = 'a'; return c.get (); }
