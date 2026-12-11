/* odr-a.c + odr-b.c: Cell <int> z odr.h; odr-b.c s -D ODR_BIG => jina definice (test-ti.sh, chyba ODR) */
#include <stdio.h>
#include "odr.h"
int get_b ();
int main () { Cell <int> c; c.v = 1; printf ("%d %d\n", c.get (), get_b ()); return 0; }
