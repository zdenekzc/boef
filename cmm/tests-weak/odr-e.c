/* odr-e.c: Cell <Pt> - s -D ODR_PT jina trida argumentu Pt (test-ti.sh, chyba ODR, bod 7.28) */
#include "odr.h"
int get_e () { Cell <Pt> c; c.v.x = 1; return c.get ().x; }
