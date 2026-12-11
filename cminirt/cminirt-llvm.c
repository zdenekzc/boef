/* cminirt-llvm.c - doplnek behove knihovny pro LLVM IR z cmm.bin --llvm-ll
   (pri spusteni pres JIT tyto funkce poskytuje primo llvm-ir.cc)

     cmm.bin --llvm-ll x.ll program.c
     clang x.ll cminirt.c cminirt-llvm.c -I . -o x.bin */

#include "cminirt.h"
#include <stdio.h>
#include <stdlib.h>

/* destruktory globalnich a statickych objektu */
int cm_atexit (void (* f) (void))
{
   return atexit (f);
}

/* kopie kontejneru (cm_seq_copy vraci strukturu) */
void cm_llvm_seq_copy (cm_Seq * dst, cm_Seq * src) { * dst = cm_seq_copy (src); }
void cm_llvm_dict_copy (cm_Dict * dst, cm_Dict * src) { * dst = cm_dict_copy (src); }

/* assert (cond) - v C makro, v C-- funkce */
void assert (bool cond)
{
   if (! cond)
   {
      fflush (stdout);
      fprintf (stderr, "Assertion failed\n");
      abort ();
   }
}
