/* cmm-passes.cc - sémantické průchody nad stromem po analýze (sdílí cmm.bin i IDE qview).
   Pořadí: tabulka cmm_passes; vypis: cmm.bin --list-passes. Popis: ../docs/backend-pipeline.md, 1.1 */

#include "cmm-classes.h"
#include "inf.h"      // err_putln
#include "str.h"
#include "conv.h"
#include <stdio.h>

OPEN_NAMESPACE

/* ---------------------------------------------------------------------- */

/* Semantic passes over the parsed program, run in this order. Each pass
   rewrites the declaration list in place. The order is documented in
   ../docs/backend-pipeline.md (section 1). Some passes return a flag that
   asks for a second pass; the wrappers below keep that logic in one place.
   Only one generator runs after this (see main). */

static void pass_nested_classes (CmmItemSect * list, string sys_dir) { hoist_nested_classes (list); }
static void pass_global_inits (CmmItemSect * list, string sys_dir) { lower_global_inits (list); }
static void pass_temps (CmmItemSect * list, string sys_dir) { resolve_temps (list); }



static void pass_copy_ctors (CmmItemSect * list, string sys_dir) { lower_copy_ctors (list); }
static void pass_ctors (CmmItemSect * list, string sys_dir) { resolve_ctors (list); }

struct CmmPass
{
   const char * name;
   void (* run) (CmmItemSect * list, string sys_dir);
};

static const CmmPass cmm_passes [] =
{
   { "nested-classes", pass_nested_classes },  // G::D => G_D
   { "global-inits",   pass_global_inits },    // global initializers => start of main
};

extern "C" double cm_host_now ();   // cminirt-host.cc (monotonni cas)

/* CMM_TIME=1: doba fazi prekladu na stderr (od predchoziho volani) */
void cmm_time (const char * name)
{
   static int on = -1;
   static double last = 0;
   if (on < 0) on = getenv ("CMM_TIME") != nullptr;
   if (! on) return;
   double now = cm_host_now ();
   if (name != nullptr && last != 0) fprintf (stderr, "time %-16s %8.1f ms\n", name, (now - last) * 1000);
   last = now;
}

void run_semantic_passes (CmmItemSect * list, string sys_dir)
{
   for (int i = 0; i < (int) (sizeof (cmm_passes) / sizeof (cmm_passes [0])); i ++)
   {
      cmm_passes [i].run (list, sys_dir);
      cmm_time (cmm_passes [i].name);
   }
}

/* lowering (bod 7 planu): po semantice v parseru jedna faze pred generatory - docasne objekty,
   kopirovaci konstruktory, vyber konstruktoru, c ? A : B tridy, zivotnost lokalnich promennych.
   Poradi je pevne (copy-ctors a ctors az po temps: T (v) => v by jinak zmenilo pocet kopii);
   cond_temps / lifetime: jen generatory, ktere zivotnost ctou (cmm_main.cc lifetime_ok) */
static const CmmPass cmm_lowering [] =
{
   { "temps",          pass_temps },           // temporary objects => hidden variables
   { "copy-ctors",     pass_copy_ctors },      // T w (v) => T w = v
   { "ctors",          pass_ctors },           // constructor selection
};

void run_lowering (CmmItemSect * list, bool cond_temps, bool lifetime, bool clean_returns)
{
   for (int i = 0; i < (int) (sizeof (cmm_lowering) / sizeof (cmm_lowering [0])); i ++)
   {
      cmm_lowering [i].run (list, "");
      cmm_time (cmm_lowering [i].name);
   }
   if (cond_temps) lower_cond_temps (list);   // c ? A : B tridy C-- => skryta promenna (lower-lifetime.cc)
   cmm_time ("cond-temps");
   if (lifetime) lower_lifetime (list, clean_returns);   // CmmDestroyStat, CmmReturnCleanStat
   cmm_time ("lifetime");
}

void list_semantic_passes ()
{
   for (int i = 0; i < (int) (sizeof (cmm_passes) / sizeof (cmm_passes [0])); i ++)
      err_putln (string (cmm_passes [i].name));
   err_putln ("lowering:");
   for (int i = 0; i < (int) (sizeof (cmm_lowering) / sizeof (cmm_lowering [0])); i ++)
      err_putln ("  " + string (cmm_lowering [i].name));
   err_putln ("  cond-temps");
   err_putln ("  lifetime");
}


CLOSE_NAMESPACE

// kate: indent-width 3; show-tabs true; replace-tabs true; remove-trailing-spaces all
