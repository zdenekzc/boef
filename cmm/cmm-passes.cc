/* cmm-passes.cc - sémantické průchody nad stromem po analýze (sdílí cmm.bin i IDE qview).
   Pořadí: tabulka cmm_passes; vypis: cmm.bin --list-passes. Popis: ../docs/backend-pipeline.md, 1.1 */

#include "cmm-classes.h"
#include "inf.h"      // err_putln
#include "str.h"
#include "conv.h"
#include "textio.h"   // recallFileName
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
extern "C" long cm_host_faults ();  // cminirt-host.cc

/* -ftime-report: doba fazi prekladu na stderr (od predchoziho volani); with the page faults of
   the phase - in a copy of cmm --dcl mostly the first writes into pages of the parent
   (docs/single-pass.md) */
void cmm_time (const char * name)
{
   static double last = 0;
   static long last_faults = 0;
   if (! cmm_sw.time) return;
   double now = cm_host_now ();
   long faults = cm_host_faults ();
   if (name != nullptr && last != 0)
      fprintf (stderr, "time %-16s %8.1f ms %7ld page faults\n", name, (now - last) * 1000, faults - last_faults);
   last = now;
   last_faults = faults;
}

void run_semantic_passes (CmmItemSect * list, string sys_dir)
{
   for (int i = 0; i < (int) (sizeof (cmm_passes) / sizeof (cmm_passes [0])); i ++)
   {
      cmm_passes [i].run (list, sys_dir);
      cmm_time (cmm_passes [i].name);
   }
}

/* lowering (step 7 of docs/plan.md): after the semantics of the parser one phase before the
   generators - temporary objects, copy constructors, the choice of constructors, c ? A : B of
   classes, the lifetime of local variables. Done for one function when the parser closes its
   body, the rest after the parse from what the parser wrote down (docs/single-pass.md S1 - S3);
   for each function the order is fixed (copy-ctors and ctors after
   temps: T (v) => v would change the number of copies). cond_temps / lifetime: only for the
   generators that read the lifetime (cmm_main.cc lifetime_ok) */
static const char * cmm_lowering [] = { "(temps)", "(copy-ctors)", "ctors of the heads", "(cond-temps)", "temps, ref-conds, copy-ctors, ctors, cond-temps, lifetime" };

static double lowering_ms [5];   // -ftime-report: the time of each pass, over all the functions
static bool lowering_timing = false;
static double lowering_last = 0;

static void lowering_time (int pass)
{
   if (! lowering_timing) return;
   double now = cm_host_now ();
   lowering_ms [pass] += (now - lowering_last) * 1000;
   lowering_last = now;
}

struct LoweringOptions
{
   bool cond_temps;
   bool lifetime;
   bool clean_returns;
};

/* the lowering of one function (with a body, or a constructor): the five passes in their order;
   cls - the class the function is a member of */
static void lower_function (CmmSimpleDecl * f, CmmClass * cls, LoweringOptions * opt)
{
   if (f->body == nullptr)
   {
      lower_ctors_decl (f, cls);        // (a constructor without a body: its head)
      lowering_time (2);
      return;
   }
   lower_ctors_head (f, cls);           // the head: the parameters, the initializer list of a constructor
   lowering_time (2);
   // one walk over the body, for each statement: temporary objects => hidden variables; c ? a : b as an l-value, T w (v) => T w = v, the
   // constructors; c ? A : B of a class of C-- => hidden variable; CmmDestroyStat, CmmReturnCleanStat
   lower_body_function (f, cls, true, opt->cond_temps, opt->lifetime, opt->clean_returns);
   lowering_time (4);
}

/* the lowering in the parser (docs/single-pass.md S2 - S3): a function is lowered when the parser
   closes its body (CmmCompiler::on_close_function, parser_lower_function); the walk of
   run_lowering skips it then. Turned on by cmm_main.cc before the parse (lowering_in_parser);
   off for qview and qedit, which show the tree before the lowering */
static bool parser_lowering_on = false;
static bool parser_lowering_patterns = false;
static bool parser_lowering_stream = true;      // a body is lowered statement by statement while it is read (-fno-stream-lowering: at its close)   // the patterns of templates too (an output that shows them)
static CmmClass * list_class (CmmDecl * d);
static LoweringOptions parser_lowering_opt;
static Dictionary <CmmBasic *, bool> lowered_in_parser;   // functions, declarations, classes
static Sequence <CmmBasic *> later_items;
static Sequence <int> later_kinds;   // 0 a declaration, 1 a class, 2 a template
static int later_shared = 0;         // cmm --dcl: the items before this one were looked at by parser_lower_shared
static Dictionary <CmmBasic *, bool> later_protos;   // the prototypes it took out of later_items (true: no body yet)

void lowering_in_parser (bool cond_temps, bool lifetime, bool clean_returns, bool patterns)
{
   // (before each compilation: the IDE compiles again in one process - nothing of the trees before)
   lowered_in_parser.clear ();
   lower_originals_reset ();
   later_items.clear ();
   later_kinds.clear ();
   later_shared = 0;
   later_protos.clear ();
   parser_lowering_on = true;
   parser_lowering_patterns = patterns;
   parser_lowering_stream = ! cmm_sw.no_stream_lowering;
   parser_lowering_opt.cond_temps = cond_temps;
   parser_lowering_opt.lifetime = lifetime;
   parser_lowering_opt.clean_returns = clean_returns;
   // (-ftime-report: the passes are measured in the parser too - their times are printed with those
   //  of run_lowering)
   lowering_timing = cmm_sw.time;
}

/* a function whose body the parser has just closed (not a local function, not a pattern of a
   template); cpp: in extern "C++" (only the lifetime, as the walk does) */
void parser_lower_function (CmmSimpleDecl * f, bool cpp)
{
   if (! parser_lowering_on || f == nullptr || f->body == nullptr) return;
   if (lowered_in_parser.contains (f)) return;
   lowered_in_parser.store (f, true);
   if (cpp)
   {
      lower_body_function (f, nullptr, false, false, parser_lowering_opt.lifetime, parser_lowering_opt.clean_returns);
      return;
   }
   if (lowering_timing) lowering_last = cm_host_now ();
   lower_function (f, list_class (f), & parser_lowering_opt);
}

/* a function that is lowered while its body is read (lower-lifetime.cc, hook_*): the parts of
   the lowering it gets and the class, as parser_lower_function gives them; false: no lowering
   in the parser, or the function is lowered already */
bool parser_stream_options (CmmSimpleDecl * f, bool cpp, CmmClass * & cls, bool & temps_ctors, bool & cond_temps,
                            bool & lifetime, bool & clean_returns)
{
   if (! parser_lowering_on || ! parser_lowering_stream || f == nullptr) return false;
   if (lowered_in_parser.contains (f)) return false;
   cls = cpp ? nullptr : list_class (f);
   temps_ctors = ! cpp;
   cond_temps = ! cpp && parser_lowering_opt.cond_temps;
   lifetime = parser_lowering_opt.lifetime;
   clean_returns = parser_lowering_opt.clean_returns;
   return temps_ctors || cond_temps || lifetime;
}

/* its head (not in extern "C++", as parser_lower_function) */
void parser_stream_head (CmmSimpleDecl * f, CmmClass * cls, bool cpp)
{
   if (cpp) return;
   if (lowering_timing) lowering_last = cm_host_now ();
   lower_ctors_head (f, cls);
   lowering_time (2);
}

/* the time of the statements of its body (-ftime-report) */
void parser_stream_time (bool start)
{
   if (! lowering_timing) return;
   if (start) lowering_last = cm_host_now ();
   else lowering_time (4);
}

/* its body is lowered */
void parser_stream_done (CmmSimpleDecl * f)
{
   lowered_in_parser.store (f, true);
}

/* st was put to the start of the body of f after the parse (the initializer of a global
   variable, lower_global_inits): when the body was lowered while it was read, the statement is
   lowered now, alone */
void parser_lower_added (CmmSimpleDecl * f, CmmItem * st)
{
   if (! parser_lowering_on || f == nullptr || st == nullptr) return;
   if (! lowered_in_parser.contains (f)) return;   // (lowered after the parse, with the statement in it)
   if (lowering_timing) lowering_last = cm_host_now ();
   lower_body_added (f, list_class (f), st, true, parser_lowering_opt.cond_temps, parser_lowering_opt.lifetime,
                     parser_lowering_opt.clean_returns);
   lowering_time (4);
}

/* a declaration that is not a function with a body: a variable, a prototype, a typedef */
static void lower_other (CmmBasic * decl, CmmClass * cls)
{
   lower_ctors_decl (decl, cls);
   lowering_time (2);
}

/* the class the walk gives a declaration: the class whose list of members holds it */
static CmmClass * list_class (CmmDecl * d)
{
   CmmClass * cls = member_class (d);
   if (cls != nullptr && (cls->members == nullptr || d->up != cls->members)) cls = nullptr;
   return cls;
}

/* a declaration without a body that the lowering can change: a variable (a field, a global
   variable - its construction), a prototype with a default value of a parameter (a temporary
   object, c ? a : b); a prototype without them only fills the cache of the default constructor
   of the classes of its parameters (find_ctor), which is filled the same later */
static bool other_needs_lowering (CmmBasic * item)
{
   CmmSimpleDecl * d = item->toSimpleDecl ();
   if (d == nullptr) return false;
   if (! (d->is_function || is_func_decl (d))) return true;
   CmmItemSect * plist = params_of (d);
   if (plist != nullptr)
      for (CmmItem * p = plist->first; p != nullptr; p = p->next)
         if (CmmSimpleDecl * pd = p->toSimpleDecl ())
            if (pd->init != nullptr) return true;
   return false;
}

/* what the parser read outside of functions and is lowered after the parse, in the order it
   was read (docs/single-pass.md S2 - S3): the declarations (main, a variable, a prototype with
   default values - global-inits moves the initializers of the global variables first), the
   classes (the implicit construction) and the patterns of templates (c ? a : b, constructors) -
   only for an output that shows them (Python, --dump, --lowered): the instances are made of the
   text and the generators of code skip the patterns; not in extern "C++", not inside a pattern
   of a template */

void parser_lower_later (CmmBasic * item, int kind)
{
   if (! parser_lowering_on || item == nullptr) return;
   later_items.add (item);
   later_kinds.add (kind);
}

/* cmm --dcl (cmm-app.cc, unit_run): the parent, before it makes a copy of itself for a source.
   What the parser wrote down while the shared headers were read is finished here, once for all
   the copies - a copy went through the whole list again (143 000 items for a source of qedit,
   about 150 ms of each copy):
   * a class (the implicit construction) and a declaration that is not a function - a field, a
     variable, a typedef - are lowered now; not a variable outside of a class with a value
     (global-inits of the copy may move the value to main first);
   * a prototype leaves the list and is remembered, one with default values of parameters is
     lowered first: when its body is read on demand (lib_lazy_parse of a copy) it is written
     down again (parser_lower_body) and lowered as a function after the parse;
   * the rest stays for the end of the parse: a pattern of a template, a function with a body
     that is not lowered yet.
   The items are taken in the order they were read, as at the end of the parse. */
void parser_lower_shared ()
{
   if (! parser_lowering_on || later_shared >= later_items.size ()) return;
   Sequence <CmmBasic *> kept;
   Sequence <int> kept_kinds;
   if (lowering_timing) lowering_last = cm_host_now ();
   for (int i = later_shared; i < later_items.size (); i ++)
   {
      CmmBasic * item = later_items.get (i);
      int kind = later_kinds.get (i);
      bool keep = false;
      if (kind == 1)
      {
         CmmClass * c = item->toClass ();
         if (! lowered_in_parser.contains (c))
         {
            lowered_in_parser.store (c, true);
            resolve_ctors_class (c);
         }
      }
      else if (kind == 2) keep = parser_lowering_patterns;
      else if (CmmSimpleDecl * d = item->toSimpleDecl ())
      {
         if (lowered_in_parser.contains (d)) { }
         else if (d->body != nullptr || d->is_constructor || d->is_function || is_func_decl (d))
         {
            if (d->body != nullptr) keep = true;
            else
            {
               // (default values of parameters: lowered now; with a body read later the
               //  function is lowered as a whole and goes over its head once more)
               if (other_needs_lowering (d)) lower_other (d, list_class (d));
               later_protos.store (d, true);
            }
         }
         else if (d->init != nullptr && member_class (d) == nullptr) keep = true;
         else
         {
            lowered_in_parser.store (d, true);
            lower_other (d, list_class (d));
         }
      }
      if (keep)
      {
         kept.add (item);
         kept_kinds.add (kind);
      }
   }
   lowering_time (2);
   while (later_items.size () > later_shared)
   {
      later_items.pop ();
      later_kinds.pop ();
   }
   for (int i = 0; i < kept.size (); i ++)
   {
      later_items.add (kept.get (i));
      later_kinds.add (kept_kinds.get (i));
   }
   later_shared = later_items.size ();
}

/* a function got its body after the parser closed it (a body of a header read on demand,
   lib_lazy_parse): when parser_lower_shared took its prototype out of the list, it is written
   down again and lowered after the parse */
void parser_lower_body (CmmSimpleDecl * d)
{
   if (! parser_lowering_on || d == nullptr) return;
   if (! later_protos.contains (d) || ! later_protos.get (d)) return;
   later_protos.store (d, false);
   parser_lower_later (d, 0);
}

static void lower_later_items ()
{
   for (int i = 0; i < later_items.size (); i ++)
   {
      CmmBasic * item = later_items.get (i);
      int kind = later_kinds.get (i);
      if (kind == 1)
      {
         CmmClass * c = item->toClass ();
         if (lowered_in_parser.contains (c)) continue;
         lowered_in_parser.store (c, true);
         resolve_ctors_class (c);
         lowering_time (2);
      }
      else if (kind == 2)
      {
         if (! parser_lowering_patterns) continue;
         lower_pattern_decl (item);
         lowering_time (2);
      }
      else if (CmmSimpleDecl * d = item->toSimpleDecl ())
      {
         if (lowered_in_parser.contains (d)) continue;
         if (d->body != nullptr || (d->is_constructor && other_needs_lowering (d)))
         {
            lowered_in_parser.store (d, true);
            lower_function (d, list_class (d), & parser_lowering_opt);
         }
         else if (other_needs_lowering (d))
         {
            lowered_in_parser.store (d, true);
            lower_other (d, list_class (d));
         }
      }
   }
   if (lowering_timing)   // (-ftime-report: what the parser wrote down)
   {
      int n [4]; n [0] = 0; n [1] = 0; n [2] = 0; n [3] = 0;
      for (int i = 0; i < later_items.size (); i ++)
      {
         CmmSimpleDecl * d = later_items.get (i)->toSimpleDecl ();
         if (later_kinds.get (i) != 0 || d == nullptr) n [3] ++;
         else if (d->is_function || is_func_decl (d)) n [0] ++;
         else if (member_class (d) != nullptr) n [1] ++;
         else n [2] ++;
      }
      err_putln ("time lowering after the parse: functions " + IntToStr (n [0]) + " fields " + IntToStr (n [1]) + " variables " + IntToStr (n [2]) + " other " + IntToStr (n [3]));
   }
   later_items.clear ();
   later_kinds.clear ();
}

/* --check-lowering: the walk of the declarations, which the lowering in the parser replaced,
   only reports what it would lower and the parser did not */
static int lower_check_count = 0;

static void lower_check_report (CmmBasic * item, string what)
{
   lower_check_count ++;
   string name = "";
   if (CmmDecl * d = item->toDecl ()) name = d->item_name;
   err_putln ("lower-check: not lowered: " + what + " " + name + " (" + recallFileName (item->src_file) + ":" +
              IntToStr (item->src_line) + ")");
}

static void lower_check_items (CmmItemSect * list, bool cpp);

static void lower_check_item (CmmItem * item, bool cpp)
{
   if (CmmNamespace * ns = item->toNamespace ())
      lower_check_items (ns->members, cpp);
   else if (CmmExtern * ext = item->toExtern ())
   {
      bool c = cpp || ext->language == "C++" || ext->language == "\"C++\"";
      lower_check_items (ext->members, c);
      if (ext->inner_declaration != nullptr) lower_check_item (ext->inner_declaration, c);
   }
   else if (CmmClass * c = item->toClass ())
   {
      // (class X; - no members: nothing to construct, the class of its definition is checked)
      if (! cpp && c->members != nullptr && ! lowered_in_parser.contains (c)) lower_check_report (c, "class");
      lower_check_items (c->members, cpp);
   }
   else if (CmmSimpleDecl * d = item->toSimpleDecl ())
   {
      if (lowered_in_parser.contains (d)) return;
      if (d->body != nullptr) lower_check_report (d, cpp ? "function (extern C++)" : "function");
      else if (! cpp && other_needs_lowering (d) && ! later_protos.contains (d)) lower_check_report (d, "declaration");   // (later_protos: lowered by parser_lower_shared)
   }
}

static void lower_check_items (CmmItemSect * list, bool cpp)
{
   if (list == nullptr) return;
   for (CmmItem * item = list->first; item != nullptr; item = item->next)
      lower_check_item (item, cpp);
}


void run_lowering (CmmItemSect * list, bool cond_temps, bool lifetime, bool clean_returns)
{
   if (list == nullptr) return;
   lowering_timing = cmm_sw.time;
   lowering_last = lowering_timing ? cm_host_now () : 0;
   double lowering_last_start = lowering_last;
   // (cond_temps, lifetime, clean_returns: given to lowering_in_parser before the parse; the
   //  times of the passes are summed from the start of the parse)
   // the functions were lowered when the parser closed them; the rest it wrote down (the walk
   // over the declarations, lower_items, is removed - cmm.bin, qview and qedit call
   // lowering_in_parser before the parse; without it nothing is lowered)
   lower_later_items ();
   // (the passes below are sums from the start of the process - in a copy of cmm --dcl with
   //  what its parent lowered; this line is the part after the parse alone)
   if (lowering_timing) fprintf (stderr, "time %-16s %8.1f ms\n", "lowering-later", (cm_host_now () - lowering_last_start) * 1000);
   if (cmm_sw.check_lowering)
   {
      lower_check_items (list, false);
      err_putln ("lower-check: " + IntToStr (lower_check_count) + " not lowered");
   }
   if (lowering_timing)
      for (int i = 0; i < 5; i ++) fprintf (stderr, "time %-16s %8.1f ms\n", cmm_lowering [i], lowering_ms [i]);
   cmm_time (nullptr);   // (the next phase is measured from here)
}

void list_semantic_passes ()
{
   for (int i = 0; i < (int) (sizeof (cmm_passes) / sizeof (cmm_passes [0])); i ++)
      err_putln (string (cmm_passes [i].name));
   err_putln ("lowering (for each function):");
   for (int i = 0; i < 5; i ++)
      err_putln ("  " + string (cmm_lowering [i]));
}


CLOSE_NAMESPACE

// kate: indent-width 3; show-tabs true; replace-tabs true; remove-trailing-spaces all
