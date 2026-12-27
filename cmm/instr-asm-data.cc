/* instr-asm-data.cc - AsmModule: volani behove knihovny cminirt (split from instr-asm.cc, docs/refactoring.md R7) */

#include "instr-asm.h"
#include "conv.h"
#include "cmm_data.hpp"
#include "comp.h" // convExpr
#include "cmm-classes.h" // tridy (spolecne s c2c.cc a llvm-ir.cc)
#include <iostream>
#include <cassert>
#include <cstring> // memcpy
#include <functional>
#include <dlfcn.h> // dlsym
#include <cstdlib> // getenv, strtol, strtoll (pred pouzitim - c-mini)
#include "inf.h" // error
#include "textio.h" // recallFileName
using namespace std;

OPEN_NAMESPACE

#include "instr-asm-impl.h"

/* volani funkce behove knihovny: kazdy argument se spocita do rax a rt_arg ho ulozi
   na zasobnik; rt_finish je vyzvedne do registru parametru a zavola funkci (vysledek v rax)
   (drive rt_call se seznamem lambda funkci - cecko: samopreklad bez std::function)

      { int r = rax; gen (x, r, all); } rt_arg ();
      rt_finish ("cm_xxx", 1);
*/
void AsmModule::rt_arg ()
{
   a_push (rax); depth ++;
}

void AsmModule::rt_finish (string name, int count)
{
   for (int i = count; i > 0; i--)
   {
      a_pop (PARAM_REGS [i - 1]); depth --;
   }
   CallTarget target;
   target.kind = CALL_EXTERN;
   target.name = name;
   call_aligned (target);
}

/* the same for a function of the unit */
void AsmModule::rt_label (int label, int count)
{
   for (int i = count; i > 0; i--)
   {
      a_pop (PARAM_REGS [i - 1]); depth --;
   }
   CallTarget target;
   target.kind = CALL_LABEL;
   target.label = label;
   call_aligned (target);
}

CLOSE_NAMESPACE

// kate: indent-width 1; show-tabs true; replace-tabs true; remove-trailing-spaces all
