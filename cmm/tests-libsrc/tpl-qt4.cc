// cmm-options: --lib-inline
// function templates as in Qt 4 (the three sources of Qt that cmm did not compile): an explicit
// specialization of one pattern and a pattern with more parameters (qbswap of qendian.h), explicit
// specializations without written arguments called from a specialization (eff_alpha_2 of
// qdrawhelper.cpp), operator [] of a base class as an argument of an overloaded operator <<
// (qdumper.cpp); the overloads are in tpl-qt4-impl.cpp (g++)
#include <stdio.h>
#include "tpl-qt4.h"
int main ()
{
   uchar b [4];
   u32 x = 0x11223344;
   toBig (x, b);
   printf ("%x %02x%02x%02x%02x\n", toBig (x), b [0], b [1], b [2], b [3]);
   A * pa = 0; B * pb = 0; C * pc = 0;
   printf ("%d %d %d %d %d %d\n", eff (16, pa), eff (16, pb), eff (16, pc), ieff (16, pa), ieff (16, pb), ieff (16, pc));
   D d;
   const Lst2 & list = * make_list ();
   d << "[" << 1 << "]" << list [1] << "\n";
   return 0;
}
