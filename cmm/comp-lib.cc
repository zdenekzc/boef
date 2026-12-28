
/* comp-lib.cc - library headers (--lib-headers): files of the library, usage, skipped declarations, deferred and lazy bodies, operators of library classes (split from comp.cc, docs/refactoring.md R12) */

#include "comp.h"
#include <stdlib.h>   // realpath (.ti)
#include <stdio.h>
#include <string.h>   // memcpy (lib_parse)
#include <setjmp.h>
#include "c2cpp.h"
#include "cmm-classes.h"   // pozdni pruchody: tridy, kody typu pro pretizeni
#include "cpp-common.h"    // resolve_cpp: vyber funkci trid C++ (Qt)
#include "dump.h"          // tpl_instance_text (CMM_AST_TEMPLATES)
#include "cpp-lib.h"       // cmm_lib_inline, cmm_lib_c_linkage
#include "cmm-app.h"       // cmm --dcl: shared headers of an application
#include "textio.h"        // recallFileName

#include "inf.h" // trace 
#include "str.h"

#include "conv.h"
#include "dictionary.h"
// #include "queue.h"  /* cecko: queue.h vypusten (jako v gram) */

#include <map>
#include <cstdlib>   // strtoull

#include <iostream>
using std::cout;
using std::endl;

#include "comp-impl.h"

OPEN_NAMESPACE


/* ---------------------------------------------------------------------- */

/* Library headers (-isystem DIR): C++ headers of a library (Qt 5) are read tolerantly.
   - a function body in a library header is skipped (the code is in the library),
   - each declaration (global, in a namespace, member of a class) is read under its own error
     handler; when the parser cannot read it, the declaration is skipped and reading goes on
     (-v prints every skipped declaration, otherwise only the summary),
   - declarations are read like extern "C++" { ... } (no C-- checks, names are not changed). */

Sequence <string> cmm_lib_dirs;
string cmm_lib_main = "";

/* the compiled source is a source of C: the main file of --lib-headers is x.c */
bool cmm_c_source ()
{
   if (cmm_sw.lang != "") return cmm_lib_main != "" && cmm_sw.lang == "c";   // -x c, -x c++
   return cmm_lib_main.length () > 2 && cmm_lib_main.substr (cmm_lib_main.length () - 2) == ".c";
}

Sequence <CmmClass *> cmm_lambda_classes;
string cmm_lib_uses = "";
string cmm_imacros = "";
int cmm_lib_skipped = 0;
int cmm_lib_declarations = 0;
int cmm_lib_stray = 0;
static Sequence <int> lib_file_state;        // by file index: 0 = unknown, 1 = other, 2 = library
Sequence <int> c_file_state;          // by file index: 0 = unknown, 1 = no, 2 = a file of C (x.c)
static Sequence <int> lib_own_state;         // by file index: 0 = unknown, 1 = no, 2 = own (cmm_lib_own_file)
static Sequence <string> lib_skip_messages;  // first messages for the summary
static Dictionary <string, int> lib_skip_files;
static Sequence <string> lib_skip_file_names;

/* cmm --dcl: another main file (a process made for one source of an application) */
void cmm_lib_file_reset ()
{
   lib_file_state.clear ();
   lib_own_state.clear ();
   c_file_state.clear ();
}

bool cmm_lib_file (int inx)
{
   if (cmm_lib_dirs.size () == 0 || inx < 0) return false;
   while (lib_file_state.size () <= inx) lib_file_state.add (0);
   int st = lib_file_state.get (inx);
   if (st == 0)
   {
      string name = recallFileName (inx);
      st = 1;
      // --lib-headers: the source of a library is compiled - its headers are in the same
      // directories as the source, so every file except the main one is a library header
      if (cmm_lib_main != "" && name != cmm_lib_main) st = 2;
      // (the code made by moc and included in the source - "x.moc", "moc_x.cpp" - is a part of
      // the source: g++ compiles it into the object of the source too)
      if (st == 2)
      {
         int slash = (int) name.rfind ('/');
         string base = slash >= 0 ? name.substr (slash + 1) : name;
         int n = (int) base.length ();
         if ((n > 4 && base.substr (n - 4) == ".moc") || (n > 8 && base.substr (0, 4) == "moc_" && base.substr (n - 4) == ".cpp"))
            st = 1;
         // (a part of the source kept in a file of its own: #include "instr-asm-cpp.inc")
         if (n > 4 && base.substr (n - 4) == ".inc") st = 1;
         // (a source included in the source: #include "qchar.cpp" of qstring.cpp, #include
         // "harfbuzz-gsub.c" of harfbuzz.c - its functions are compiled into the object of the
         // source; nobody else compiles them)
         if ((n > 4 && base.substr (n - 4) == ".cpp") || (n > 3 && base.substr (n - 3) == ".cc") ||
             (n > 2 && base.substr (n - 2) == ".c")) st = 1;
      }
      for (int i = 0; i < cmm_lib_dirs.size (); i ++)
      {
         string dir = cmm_lib_dirs.get (i);
         if (name.length () > dir.length () && name.substr (0, dir.length ()) == dir) st = 2;
      }
      lib_file_state.change (inx, st);
   }
   return st == 2;
}

/* --lib-headers and at least one -isystem directory: the headers of the library are in the
   -isystem directories, the other headers (not those of cmm) belong to the program - nobody
   else compiles the inline functions of their classes */
int cmm_lib_user_dirs = 0;

bool cmm_lib_own_file (int inx)
{
   if (cmm_lib_main == "" || inx < 0 || ! cmm_lib_file (inx)) return false;
   while (lib_own_state.size () <= inx) lib_own_state.add (0);
   int st = lib_own_state.get (inx);
   if (st == 0)
   {
      string name = recallFileName (inx);
      bool real_dir = false;
      st = 2;
      for (int i = 0; i < cmm_lib_dirs.size (); i ++)
      {
         string dir = cmm_lib_dirs.get (i);
         if (dir == "//") continue;
         real_dir = true;
         if (name.length () > dir.length () && name.substr (0, dir.length ()) == dir) st = 1;
      }
      if (! real_dir || cmm_lib_user_dirs == 0) st = 1;
      // headers of cmm itself: include/ (stdio.h, cxx/vector) and lib/ (cmm-string-rc.h)
      if (cmm_sys_include != "" && name.length () > cmm_sys_include.length () && name.substr (0, cmm_sys_include.length ()) == cmm_sys_include) st = 1;
      if ((int) name.find ("/cmm/lib/") >= 0 || (int) name.find ("/cminirt/") >= 0 || (int) name.find ("/cmm/include/") >= 0) st = 1;
      if ((int) name.find ("lib/cmm-") >= 0 || (int) name.find ("cminirt/") >= 0) st = 1;   // (relative names)
      if (cmm_sys_include.length () > 8)
      {
         string lib_dir = cmm_sys_include.substr (0, cmm_sys_include.length () - 8) + "lib/";   // ".../include/" => ".../lib/"
         if (name.length () > lib_dir.length () && name.substr (0, lib_dir.length ()) == lib_dir) st = 1;
      }
      lib_own_state.change (inx, st);
   }
   return st == 2;
}

/* a header whose inline functions are read on demand and compiled by cmm: a header of the
   program; with --lib-inline also a header of the library (not the headers of cmm itself) */
bool cmm_lib_inline_all = false;
Sequence <CmmSimpleDecl *> cmm_lib_lazy_functions;   // functions of namespaces read on demand
Sequence <CmmSimpleDecl *> cmm_lib_wanted;           // functions selected by calls and operators in function bodies
Sequence <CmmClass *> lib_wanted_classes;     // classes of the values of expressions in function bodies
Dictionary <CmmClass *, bool> lib_wanted_class_set;

bool cmm_lib_lazy_file (int inx)
{
   if (cmm_lib_own_file (inx)) return true;
   if (! cmm_lib_inline_all || cmm_lib_main == "" || inx < 0 || ! cmm_lib_file (inx)) return false;
   string name = recallFileName (inx);
   if (cmm_sys_include != "" && name.length () > cmm_sys_include.length () && name.substr (0, cmm_sys_include.length ()) == cmm_sys_include) return false;
   if ((int) name.find ("/cmm/lib/") >= 0 || (int) name.find ("/cminirt/") >= 0 || (int) name.find ("/cmm/include/") >= 0) return false;
   // the real libstdc++: the bodies of its headers are not compiled by cmm (rvalue references,
   // parameter packs, tag dispatch - a body that was read was compiled wrong); the code of its
   // templates is made by g++ (lib-support.py), the rest is in libstdc++.so
   if (cmm_imacros != "" && (int) name.find ("/include/c++/") >= 0) return false;
   return true;
}

void cmm_lib_report ()
{
   if (cmm_lib_dirs.size () == 0) return;
   string text = "library headers: " + IntToStr (cmm_lib_declarations) + " declarations read, " +
                 IntToStr (cmm_lib_skipped) + " skipped";
   if (cmm_lib_stray > 0) text = text + ", " + IntToStr (cmm_lib_stray) + " groups of stray tokens";
   err_putln (text);
   if (cmm_lib_skipped == 0) return;
   // files with the most skipped declarations first (at most 10 lines)
   Dictionary <string, bool> shown;
   for (int n = 0; n < 10 && n < lib_skip_file_names.size (); n ++)
   {
      string best = "";
      for (int i = 0; i < lib_skip_file_names.size (); i ++)
      {
         string name = lib_skip_file_names.get (i);
         if (! shown.contains (name) && (best == "" || lib_skip_files.get (name) > lib_skip_files.get (best))) best = name;
      }
      shown.store (best, true);
      err_putln ("   " + IntToStr (lib_skip_files.get (best)) + " in " + best);
   }
   if (lib_skip_file_names.size () > 10) err_putln ("   ... (-v prints every skipped declaration)");
}

/* __cm_qt_annotate (qt_property, QString text READ text WRITE setText NOTIFY textChanged);
   __cm_qt_annotate (qt_signal); - the functions after the next public: are signals
   (the other kinds - qt_enums, qt_interfaces - are left out) */
Sequence <CmmClass *> cmm_qt_prop_class;
Sequence <string> cmm_qt_prop_name;
Sequence <string> cmm_qt_prop_read;
Sequence <string> cmm_qt_prop_write;

void CmmCompiler::lib_qt_annotation ()
{
   Sequence <string> tokens;
   checkSymbol (symbol);   // __cm_qt_annotate
   int depth = 0;
   while (tokenKind != eofToken)
   {
      if (isSymbol (LPAREN)) { depth ++; if (depth == 1) { checkSymbol (symbol); continue; } }
      else if (isSymbol (RPAREN)) { depth --; if (depth <= 0) { checkSymbol (symbol); break; } }
      tokens.add (tokenTxt);
      checkSymbol (symbol);
   }
   if (isSymbol (SEMICOLON)) checkSymbol (symbol);
   if (tokens.size () == 0) return;
   if (cmm_sw.dbg_tpl_text) fprintf (stderr, "---- annotate %s %s (%d tokens)\n", tokens.get (0).c_str (), class_stack.size () > 0 && class_stack.last () != nullptr ? class_stack.last ()->item_name.c_str () : "-", tokens.size ());
   if (tokens.get (0) == "qt_signal") { qt_signals_pending = true; return; }
   CmmClass * cls = class_stack.size () > 0 ? class_stack.last () : nullptr;
   if (tokens.get (0) != "qt_property" || cls == nullptr) return;
   string name = "";
   string read = "";
   string write = "";
   for (int k = 3; k < tokens.size (); k ++)
   {
      string t = tokens.get (k);
      bool word = t == "READ" || t == "WRITE" || t == "MEMBER" || t == "RESET" || t == "NOTIFY" || t == "REVISION" ||
                  t == "DESIGNABLE" || t == "SCRIPTABLE" || t == "STORED" || t == "USER" || t == "CONSTANT" || t == "FINAL";
      if (word && name == "") name = tokens.get (k - 1);
      if (t == "READ" && k + 1 < tokens.size () && read == "") read = tokens.get (k + 1);
      if (t == "WRITE" && k + 1 < tokens.size () && write == "") write = tokens.get (k + 1);
   }
   if (name == "" || read == "") return;
   cmm_qt_prop_class.add (cls);
   cmm_qt_prop_name.add (name);
   cmm_qt_prop_read.add (read);
   cmm_qt_prop_write.add (write);
}

/* public:, private: ... - the signals of Qt are the functions after the public: that follows
   the mark of Q_SIGNALS, up to the next one */
void CmmCompiler::on_member_visibility (CmmMemberVisibility * item)
{
   qt_signals_on = qt_signals_pending;
   qt_signals_pending = false;
}

bool CmmCompiler::lib_guard ()
{
   if (cmm_tolerant) return true;   // --uses: also the sources of the program
   return cmm_lib_dirs.size () > 0 && func_depth == 0 && cmm_lib_file (getTokenFileInx ());
}

CmmItem * CmmCompiler::parse_declaration ()
{
   // cmm --dcl: the driver only looks for the headers a source includes - the text of the
   // program (the source and its own headers) is left out
   if (cmm_app_scan && tpl_root == nullptr && class_stack.size () == 0 && func_depth == 0)
   {
      bool app_any = false;
      while (tokenKind != eofToken && cmm_app_program_file (getTokenFileInx ())) { checkSymbol (symbol); app_any = true; }
      if (tokenKind == eofToken || app_any)
      {
         // (the caller tests the next token itself: a declaration is returned for the text left out)
         CmmEmptyStat * none = new CmmEmptyStat;
         none->kind = emptyStat;
         storeLocation (none);
         stack_push (none);   // the caller pops the result (generated parser)
         return none;
      }
   }
   if (! lib_guard ()) return CmmParser::parse_declaration ();
   return lib_parse (0);
}

CmmItem * CmmCompiler::parse_member_item ()
{
   if (! lib_guard ()) return CmmParser::parse_member_item ();
   return lib_parse (1);
}

/* --uses: a statement of a function body that cannot be read is skipped */
CmmItem * CmmCompiler::parse_stat ()
{
   // --lib-headers: extern T f (); in a block that comes from a macro (Q_INIT_RESOURCE (name) is
   // do { extern int qInitResources_name (); qInitResources_name (); } while (0) - the pass over
   // the text of the source moves only the declarations it sees): the declaration is read in
   // the global scope, the statement is empty
   // --lib-headers: static_assert (condition, "text"); in a function is not a statement with code
   // (it was read as a call of a function without a declaration)
   if (! cmm_tolerant && cmm_lib_main != "" && func_depth > 0 && symbol == IDENT && tokenTxt == "static_assert")
   {
      CmmEmptyStat * none = new CmmEmptyStat;
      none->kind = emptyStat;
      storeLocation (none);
      int depth = 0;
      while (tokenKind != eofToken && ! (depth == 0 && isSymbol (SEMICOLON)))
      {
         if (isSymbol (LPAREN)) depth ++;
         else if (isSymbol (RPAREN)) depth --;
         checkSymbol (symbol);
      }
      checkSymbol (SEMICOLON);
      stack_push (none);   // the caller pops the result (generated parser)
      return none;
   }
   if (! cmm_tolerant && cmm_lib_main != "" && func_depth > 0 && isSymbol (KEYWORD_extern))
   {
      string text = "";
      int file = getTokenFileInx ();
      bool usable = true;
      CmmEmptyStat * none = new CmmEmptyStat;
      none->kind = emptyStat;
      storeLocation (none);
      for (int guard = 0; ! isSymbol (SEMICOLON) && tokenKind != eofToken && usable; guard ++)
      {
         if (tokenKind == stringToken || isSymbol (LBRACE) || guard > 200) usable = false;
         // (token_text: :: and not ":" - extern Qt::HANDLE qt_application_thread_id; in the
         // constructor of QEventDispatcherUNIXPrivate was a definition of a variable)
         text = text + token_text () + " ";
         checkSymbol (symbol);
      }
      if (! usable || ! isSymbol (SEMICOLON)) error ("Unsupported extern declaration in a block");
      checkSymbol (symbol);
      CmmDeclSect * list = parse_nested (text + ";", recallFileName (file), true);
      while (list != nullptr && list->first != nullptr)
      {
         CmmItem * item = list->first;
         item->remove ();
         add_global (item);
      }
      stack_push (none);   // the caller pops the result (generated parser)
      return none;
   }
   if (! cmm_tolerant) return CmmParser::parse_stat ();
   return lib_parse (2);
}

/* ---------------------------------------------------------------------- */

/* --uses FILE: declarations of the library headers used by the sources of the program */

bool cmm_tolerant = false;
CmmSwitches cmm_sw;
bool cmm_far_externs = false;
bool cmm_pic = false;           // --pic: code for a shared library (the global variables of the unit through the GOT too)   // --far-externs: the address of an extern variable or function from the global offset table
int cmm_src_items = 0;
int cmm_src_skipped = 0;
static Dictionary <CmmDecl *, int> uses_count;
static Sequence <CmmDecl *> uses_list;
static Dictionary <string, int> unknown_count;   // names without a declaration
static Sequence <string> unknown_list;
static Dictionary <string, string> unknown_place;

/* --lib-headers: header functions that keep their bodies (lib_keep_body) and the names used by
   the main file and by each other: only the reachable ones are compiled */
string cmm_sys_include = "";
CmmClass * cmm_lib_qflags = nullptr;
Dictionary <CmmSimpleDecl *, bool> cmm_lib_kept;
static Dictionary <string, bool> lib_used_names;                    // used from the main file
static Dictionary <string, Sequence <string> *> lib_used_edges;     // kept function => names it uses
static Dictionary <string, bool> lib_kept_names;
static bool lib_closure_done = false;

static void lib_reach (string name, int depth)
{
   if (depth > 200 || ! lib_used_edges.contains (name)) return;
   Sequence <string> * list = lib_used_edges.get (name);
   for (int i = 0; i < list->size (); i ++)
   {
      string n = list->get (i);
      if (lib_used_names.contains (n)) continue;
      lib_used_names.store (n, true);
      lib_reach (n, depth + 1);
   }
}

Sequence <string> cmm_lib_kept_order;
static Dictionary <CmmSimpleDecl *, bool> cmm_lib_instances;   // instances of function templates of headers

/* An instance asked for by a declaration of a header outside of any function (a constant of
   an enum: isComplex = ! qIsTrivial <T> () of QTypeInfo) is not code of this unit: it is not
   compiled, unless the same instance is asked for by code later. The instances made for one
   such request (the instance and those its text asks for) form a group, forced together. */
int lib_optional_depth = 0;                              // > 0: inside such a request
static Sequence <CmmSimpleDecl *> lib_optional_list;            // instances made for the requests
static Dictionary <CmmSimpleDecl *, int> lib_optional_first;    // group of an instance: [first, last)
static Dictionary <CmmSimpleDecl *, int> lib_optional_last;

int lib_optional_begin ()
{
   lib_optional_depth ++;
   return lib_optional_list.size ();
}

void lib_optional_end (int start)
{
   lib_optional_depth --;
   for (int k = start; k < lib_optional_list.size (); k ++)
   {
      CmmSimpleDecl * d = lib_optional_list.get (k);
      if (lib_optional_first.contains (d)) continue;
      lib_optional_first.store (d, start);
      lib_optional_last.store (d, lib_optional_list.size ());
   }
}

/* the instance is asked for by code: compiled, with its group */
void lib_instance_force (CmmSimpleDecl * inst)
{
   if (inst == nullptr || lib_optional_depth > 0 || cmm_lib_instances.contains (inst)) return;
   if (! lib_optional_first.contains (inst)) return;   // not an instance of a header
   int first = lib_optional_first.get (inst);
   int last = lib_optional_last.get (inst);
   for (int k = first; k < last && k < lib_optional_list.size (); k ++)
      cmm_lib_instances.store (lib_optional_list.get (k), true);
}

/* the instance of a function template of a header made for a declaration or for a body read on
   demand (not compiled yet) with this symbol - the generator found a call of it */
CmmSimpleDecl * cmm_lib_optional_function (string symbol)
{
   static Dictionary <string, CmmSimpleDecl *> by_symbol;
   static int scanned = 0;
   while (scanned < lib_optional_list.size ())
   {
      CmmSimpleDecl * d = lib_optional_list.get (scanned ++);
      if (d == nullptr || d->body == nullptr || d->template_decl != nullptr || member_class (d) != nullptr) continue;
      string sym = cpp_lib_symbol (d);
      if (sym != "" && ! by_symbol.contains (sym)) by_symbol.store (sym, d);
   }
   return by_symbol.contains (symbol) ? by_symbol.get (symbol) : nullptr;
}

void cmm_lib_force (CmmSimpleDecl * f)
{
   if (f != nullptr && cmm_lib_kept.contains (f)) cmm_lib_instances.store (f, true);
}

/* an instance made for a request that need not be used, not asked for by code yet */
bool cmm_lib_optional (CmmSimpleDecl * f)
{
   return f != nullptr && lib_optional_first.contains (f) && ! cmm_lib_instances.contains (f);
}

bool cmm_lib_instance (CmmSimpleDecl * f)
{
   return f != nullptr && cmm_lib_instances.contains (f);
}

static int lib_lazy_reading = 0;   // > 0: lib_lazy_body reads a body (markUsage)

bool cmm_lib_needed (CmmSimpleDecl * f)
{
   if (f == nullptr || ! cmm_lib_kept.contains (f)) return false;
   if (cmm_lib_instances.contains (f)) return true;
   // an instance of an operator template made for a body that need not be used (a == b of QPair
   // <int, QCss::StyleRule> in QVector <T>::operator==, StyleRule has no operator ==): all the
   // operators have one name - compiled only when the generator finds a call of its symbol
   if (lib_optional_first.contains (f) && cpp_decl_op (f) != "" && member_class (f) == nullptr) return false;
   if (! lib_closure_done)
   {
      lib_closure_done = true;
      // closure: names used by the kept functions that are used
      // (Dictionary has no iteration: the names of the kept functions were recorded in order)
      for (int k = 0; k < cmm_lib_kept_order.size (); k ++)
         if (lib_used_names.contains (cmm_lib_kept_order.get (k))) lib_reach (cmm_lib_kept_order.get (k), 0);
   }
   return lib_used_names.contains (f->item_name);
}

void CmmCompiler::markUsage (CmmBasic * item, CmmDecl * decl)
{
   if (cmm_lib_main != "" && decl != nullptr && item != nullptr)
      if (CmmSimpleDecl * used = decl->toSimpleDecl ())
         if (used->is_function || is_func_decl (used))
         {
            // use of a function: from the main file, or from a kept header function
            CmmSimpleDecl * from = current_function ();
            if (! cmm_lib_file (item->src_file)) lib_used_names.store (used->item_name, true);
            // a body of a header read on demand (lib_lazy_body: operator== of QSizeF calls the static
            // inline qFuzzyCompare): read because it is needed - what it names is used
            else if (lib_lazy_reading > 0) lib_used_names.store (used->item_name, true);
            else if (from != nullptr && cmm_lib_kept.contains (from))
            {
               if (! lib_used_edges.contains (from->item_name)) lib_used_edges.store (from->item_name, new Sequence <string>);
               lib_used_edges.get (from->item_name)->add (used->item_name);
            }
         }
   if (! cmm_tolerant || item == nullptr || cmm_lib_file (item->src_file)) return;
   if (lib_decl_depth > 0) return;
   if (decl == nullptr)
   {
      string name = get_simple_name (item);
      if (name == "" || name == "nullptr" || name == "NULL" || name == "true" || name == "false") return;
      if (template_type_params.contains (name)) return;   // template <class T>
      if (! unknown_count.contains (name))
      {
         unknown_count.store (name, 0);
         unknown_list.add (name);
         unknown_place.store (name, recallFileName (item->src_file) + ":" + IntToStr (item->src_line));
      }
      unknown_count.store (name, unknown_count.get (name) + 1);
      return;
   }
   if (! cmm_lib_file (decl->src_file)) return;
   if (! uses_count.contains (decl))
   {
      uses_count.store (decl, 0);
      uses_list.add (decl);
   }
   uses_count.store (decl, uses_count.get (decl) + 1);
}

static string uses_kind (CmmDecl * d)
{
   if (d->toClass () != nullptr) return "class";
   if (d->toEnum () != nullptr) return "enum";
   if (d->toEnumItem () != nullptr) return "enum-item";
   if (d->toTypedef () != nullptr) return "typedef";
   if (d->toNamespace () != nullptr) return "namespace";
   if (CmmSimpleDecl * sd = d->toSimpleDecl ())
   {
      if (sd->is_constructor) return "constructor";
      if (sd->is_destructor) return "destructor";
      if (sd->is_function) return "function";
      return "variable";
   }
   return "other";
}

/* sorted lines (simple merge sort of strings) */
static void uses_sort (Sequence <string> & a)
{
   int n = a.size ();
   for (int width = 1; width < n; width = width * 2)
   {
      Sequence <string> b;
      for (int lo = 0; lo < n; lo = lo + 2 * width)
      {
         int mid = lo + width < n ? lo + width : n;
         int hi = lo + 2 * width < n ? lo + 2 * width : n;
         int i = lo;
         int j = mid;
         while (i < mid || j < hi)
         {
            if (j >= hi || (i < mid && ! (a.get (j) < a.get (i)))) { b.add (a.get (i)); i ++; }
            else { b.add (a.get (j)); j ++; }
         }
      }
      for (int k = 0; k < n; k ++) a.change (k, b.get (k));
   }
}

void cmm_uses_write (string file_name)
{
   FILE * f = fopen (file_name.c_str (), "w");
   if (f == nullptr) error ("Cannot write " + file_name);
   Sequence <string> lines;
   for (int i = 0; i < uses_list.size (); i ++)
   {
      CmmDecl * d = uses_list.get (i);
      string name = d->item_qual != "" ? d->item_qual : d->item_name;
      string file = recallFileName (d->src_file);
      int slash = (int) file.rfind ('/');
      if (slash >= 0) file = file.substr (slash + 1);
      lines.add (name + "\t" + uses_kind (d) + "\t" + IntToStr (uses_count.get (d)) + "\t" + file + ":" + IntToStr (d->src_line));
   }
   uses_sort (lines);
   string text = "# declarations of the library headers used by the sources: name, kind, number of uses, header:line\n";
   for (int i = 0; i < lines.size (); i ++) text = text + lines.get (i) + "\n";
   fputs (text.c_str (), f);
   Sequence <string> unknown;
   for (int i = 0; i < unknown_list.size (); i ++)
   {
      string name = unknown_list.get (i);
      unknown.add (name + "\t" + IntToStr (unknown_count.get (name)) + "\t" + unknown_place.get (name));
   }
   uses_sort (unknown);
   text = "# names without a declaration: name, number of uses, first place\n";
   for (int i = 0; i < unknown.size (); i ++) text = text + unknown.get (i) + "\n";
   fputs (text.c_str (), f);
   fclose (f);
   err_putln ("sources: " + IntToStr (cmm_src_items) + " declarations and statements read, " + IntToStr (cmm_src_skipped) +
              " skipped; " + IntToStr (uses_list.size ()) + " library declarations used, " +
              IntToStr (unknown_list.size ()) + " names without a declaration");
}

/* skips one declaration: to ; outside of brackets or to the } that closes its block */
void CmmCompiler::lib_skip_declaration ()
{
   bool typed = isSymbol (KEYWORD_typedef) || isSymbol (KEYWORD_class) || isSymbol (KEYWORD_struct) ||
                isSymbol (KEYWORD_union) || isSymbol (KEYWORD_enum);
   int depth = 0;
   int count = 0;
   while (tokenKind != eofToken)
   {
      if (depth == 0 && isSymbol (SEMICOLON)) { checkSymbol (symbol); break; }
      if (isSymbol (LPAREN) || isSymbol (LBRACKET) || isSymbol (LBRACE)) depth ++;
      else if (isSymbol (RPAREN) || isSymbol (RBRACKET))
      {
         if (depth > 0) depth --;
      }
      else if (isSymbol (RBRACE))
      {
         if (depth == 0)
         {
            // } of the enclosing block: the declaration ends before it
            if (count == 0) checkSymbol (symbol);   // never leave without progress
            break;
         }
         depth --;
         checkSymbol (symbol);
         count ++;
         if (depth == 0)
         {
            if (isSymbol (SEMICOLON)) { checkSymbol (symbol); break; }
            // struct { ... } x;  typedef struct { ... } T;  - continue to ;
            if (typed && ((symbol == IDENT) || isSymbol (STAR) || isSymbol (BIT_AND))) continue;
            break;
         }
         continue;
      }
      checkSymbol (symbol);
      count ++;
   }
}

/* tokens that cannot start a declaration (the generated loop of declarations would end and
   the enclosing rule would fail): skipped up to the next possible start */
void CmmCompiler::lib_skip_strays (bool member)
{
   int count = 0;
   bool only_stars = true;
   while (tokenKind != eofToken && (cmm_tolerant || cmm_lib_file (getTokenFileInx ())))
   {
      // } ends the enclosing block; on the global level (--uses) it is a stray token
      if (isSymbol (RBRACE) && ! (cmm_tolerant && display.size () == 1 && extern_lang_depth == 0)) break;
      bool ok = tokenKind == nameToken || isSymbol (SEMICOLON) || isSymbol (LBRACE) || isSymbol (BIT_NOT) ||
                isSymbol (SCOPE);
      // keywords that start no declaration (the loop of declarations would end)
      if (isSymbol (KEYWORD_else) || isSymbol (KEYWORD_catch) || isSymbol (KEYWORD_case) || isSymbol (KEYWORD_default) ||
          isSymbol (KEYWORD_break) || isSymbol (KEYWORD_continue) || isSymbol (KEYWORD_return) || isSymbol (KEYWORD_goto) ||
          isSymbol (KEYWORD_try) || isSymbol (KEYWORD_do))
         ok = false;
      // (a declaration after template <...> or friend in a class is read by the rule for declarations)
      if (! member && get_class () == nullptr &&
          (isSymbol (KEYWORD_public) || isSymbol (KEYWORD_private) || isSymbol (KEYWORD_protected)))
         ok = false;
      if (ok) break;
      if (! isSymbol (STAR)) only_stars = false;
      checkSymbol (symbol);
      count ++;
   }
   // struct { ... } * p; - the name after the stars is a pointer (layout of the class, cpp-lib.cc)
   if (count > 0 && only_stars)
      cmm_lib_star_names.store (IntToStr (getTokenFileInx ()) + ":" + IntToStr (getTokenLine ()) + ":" + IntToStr (getTokenCol ()), true);
   if (count > 0)
   {
      cmm_lib_stray ++;
      if (cmm_sw.verbose)
         err_putln (recallFileName (getTokenFileInx ()) + ":" + IntToStr (getTokenLine ()) + ":" + IntToStr (getTokenCol ()) +
                    ": skipped " + IntToStr (count) + " tokens before this place (no declaration starts with them)");
   }
}

CmmItem * CmmCompiler::lib_parse (int rule)
{
   bool member = rule == 1;
   bool lib = cmm_lib_file (getTokenFileInx ());   // library header (not a source read with --uses)
   if (lib && rule != 2 && symbol == IDENT && tokenTxt == "__cm_qt_annotate")
   {
      // the meta data of Qt (include/cmm-qt-meta.h): a property or the start of the signals
      CmmEmptyStat * none = new CmmEmptyStat;
      none->kind = emptyStat;
      storeLocation (none);
      lib_qt_annotation ();
      stack_push (none);   // the caller pops the result (generated parser)
      return none;
   }
   if (lib && rule != 2 && symbol == IDENT && tokenTxt == "static_assert")
   {
      // library header: static_assert (...) is not a declaration, it is left out
      CmmEmptyStat * none = new CmmEmptyStat;
      none->kind = emptyStat;
      storeLocation (none);
      lib_skip_declaration ();
      stack_push (none);   // the caller pops the result (generated parser)
      return none;
   }
   if (rule == 2 && isSymbol (LBRACE)) return CmmParser::parse_stat ();   // block: its statements have handlers
   // namespace N { ... } and extern "C" { ... }: only containers, their declarations have
   // handlers of their own
   bool container = false;
   if (rule == 0)
   {
      if (isSymbol (KEYWORD_namespace)) container = true;
      else if (isSymbol (KEYWORD_extern))
      {
         InputItem * pos = mark ();
         checkSymbol (symbol);
         if (tokenKind == stringToken)
         {
            checkSymbol (symbol);
            container = isSymbol (LBRACE);
         }
         rewind (pos);
      }
   }
   if (container)
   {
      // cmm --dcl: the text that opens the block (namespace N {, extern "C" {) - written again
      // around the declarations of the block that are kept; namespace A = B; is a declaration
      bool app_block = false;
      int app_alias = 0;
      if (cmm_app_capture && lib && tpl_root == nullptr && cmm_app_cur_unit == 0)
      {
         string open_text = inline_namespace ? "inline " : "";
         InputItem * pos = mark ();
         int count = 0;
         while (tokenKind != eofToken && ! isSymbol (LBRACE) && ! isSymbol (SEMICOLON) && ! isSymbol (ASSIGN) && count < 20)
         {
            open_text = open_text + tokenTxt + " ";
            checkSymbol (symbol);
            count ++;
         }
         app_block = isSymbol (LBRACE);
         rewind (pos);
         if (app_block) cmm_app_block_open (open_text + "{");
         else app_alias = cmm_app_unit_begin (this);
      }
      if (lib) lib_decl_depth ++;
      CmmItem * inner = CmmParser::parse_declaration ();
      if (lib) lib_decl_depth --;
      if (app_block) cmm_app_block_close (this);
      if (app_alias != 0) cmm_app_unit_end (app_alias, this, inner, 0);
      return inner;
   }
   int app_unit_now = 0;
   int app_skips = cmm_lib_skipped;
   if (cmm_app_capture && lib && rule == 0 && tpl_root == nullptr && cmm_app_cur_unit == 0) app_unit_now = cmm_app_unit_begin (this);

   // state of the parser before the declaration
   int s_display = display.size ();
   int s_class = class_stack.size ();
   int s_func = func_depth;
   int s_param = param_depth;
   int s_tpl = tpl_depth;
   int s_stack = stack.size ();
   int s_params_scope = params_scope.size ();
   int s_deferred = deferred.size ();
   int s_extern_lang = extern_lang_depth;
   int s_extern_cpp = extern_cpp_depth;
   int s_extern_c = extern_c_depth;
   int s_lib = lib_decl_depth;
   int s_angle = angle_stack.size ();
   CmmTemplate * s_pending = pending_template;
   bool s_tpl_extern = tpl_extern;
   bool s_tpl_extern_pending = tpl_extern_pending;
   bool s_parameter_item = parameter_item;
   int s_file = getTokenFileInx ();
   int s_line = getTokenLine ();
   int s_col = getTokenCol ();
   InputItem * start = mark ();
   int s_mark = mark_level;
   jmp_buf s_jump;
   memcpy (s_jump, error_jump, sizeof (jmp_buf));
   int s_optional_1 = lib_optional_depth;   // (an error leaves the requests of optional instances open)
   int s_open_1 = tpl_open_size ();
   bool s_ready = error_jump_ready;
   int s_hooks = hook_depth ();

   CmmItem * result = nullptr;
   if (lib) { lib_decl_depth ++; cmm_lib_declarations ++; }
   else cmm_src_items ++;
   disable_error_messages ();
   noMessages ++;
   error_jump_ready = true;
   if (setjmp (error_jump) == 0)
   {
      if (rule == 1) result = CmmParser::parse_member_item ();
      else if (rule == 2) result = CmmParser::parse_stat ();
      else result = CmmParser::parse_declaration ();
      memcpy (error_jump, s_jump, sizeof (jmp_buf));
      lib_optional_depth = s_optional_1;
      tpl_open_cut (s_open_1, true);   // (nothing is left there after a read that ended)
      error_jump_ready = s_ready;
      noMessages --;
      enable_error_messages ();
      lib_decl_depth = s_lib;
      mark_level = s_mark - 1;   // the mark is not needed any more (skipRewind)
   }
   else
   {
      // error inside the declaration: parser state back, the declaration is skipped
      hook_cut (s_hooks);
      memcpy (error_jump, s_jump, sizeof (jmp_buf));
      lib_optional_depth = s_optional_1;
      tpl_open_cut (s_open_1, true);   // (nothing is left there after a read that ended)
      error_jump_ready = s_ready;
      noMessages --;
      enable_error_messages ();
      while (display.size () > s_display) display.pop ();
      while (class_stack.size () > s_class) class_stack.pop ();
      while (stack.size () > s_stack) stack.pop ();
      while (params_scope.size () > s_params_scope) params_scope.pop ();
      while (deferred.size () > s_deferred) deferred.pop ();
      while (angle_stack.size () > s_angle) angle_stack.pop ();
      angle_split = false;
      func_depth = s_func;
      param_depth = s_param;
      tpl_depth = s_tpl;
      extern_lang_depth = s_extern_lang;
      extern_cpp_depth = s_extern_cpp;
      extern_c_depth = s_extern_c;
      lib_decl_depth = s_lib;
      pending_template = s_pending;
      tpl_extern = s_tpl_extern;
      tpl_extern_pending = s_tpl_extern_pending;
      parameter_item = s_parameter_item;
      tpl_spec_decl = nullptr;
      class_qualifier = nullptr;
      cond_open = 0;
      nested_app_unit = 0;

      string file_name = recallFileName (s_file);
      if (lib)
      {
         cmm_lib_skipped ++;
         if (! lib_skip_files.contains (file_name))
         {
            lib_skip_files.store (file_name, 0);
            lib_skip_file_names.add (file_name);
         }
         lib_skip_files.store (file_name, lib_skip_files.get (file_name) + 1);
      }
      else cmm_src_skipped ++;
      if (cmm_app_on && lib) cmm_app_skipped (s_file, s_line, s_col);
      if (cmm_sw.verbose || ! lib)
         err_putln (file_name + ":" + IntToStr (s_line) + ":" + IntToStr (s_col) + (rule == 2 ? ": skipped statement: " : ": skipped declaration: ") +
                    last_error_msg + " (" + last_error_file_name + ":" + IntToStr (last_error_line) + ":" +
                    IntToStr (last_error_column) + ")");

      mark_level = s_mark;
      rewind (start);
      lib_skip_declaration ();

      CmmEmptyStat * empty = new CmmEmptyStat;
      empty->kind = emptyStat;
      empty->src_file = s_file;
      empty->src_line = s_line;
      empty->src_col = s_col;
      stack_push (empty);   // the caller pops the result (generated parser)
      result = empty;
   }
   if (rule != 2) lib_skip_strays (member);
   if (app_unit_now != 0) cmm_app_unit_end (app_unit_now, this, result, cmm_lib_skipped - app_skips);
   return result;
}

/* the declaration that is read is the declaration of friend ... in a class (objects made by
   the parser: ... class, friend, declaration) */
bool CmmCompiler::lib_in_friend ()
{
   for (int k = stack.size () - 1; k >= 0 && k >= stack.size () - 6; k --)
   {
      CmmBasic * b = stack.get (k);
      if (b == nullptr) continue;
      if (b->kind == friendDecl) return true;
      if (b->kind == classDecl) return false;
   }
   return false;
}

/* --lib-headers (the source of a library is compiled): a static inline function and a function
   template of a header at namespace level have no symbol in any object - their bodies are
   read and they are compiled where they are used; also the text of a template instance */
bool CmmCompiler::lib_keep_body (CmmSimpleDecl * decl)
{
   if (cmm_lib_main == "" || ! isSymbol (LBRACE)) return false;
   if (! (decl->is_function || is_func_decl (decl))) return false;
   bool keep = false;
   // a method of an instance of a class template of a header whose bodies are read on demand
   // (the text of the instance has the bodies of the pattern): skipped here, its place is kept
   if (in_instance_text () && (class_stack.size () > 0 || decl->item_origin != nullptr) && cmm_lib_lazy_file (getTokenFileInx ()))
      return false;
   if (in_instance_text ()) keep = true;   // instance of a function template (nested parser)
   else if (class_stack.size () == 0 && get_class () == nullptr && decl->item_origin == nullptr)
   {
      keep = is_static_decl (decl) || pending_template != nullptr;
      // a function template with new (p) T (x) or p->~T () in its body (v_construct and v_clear
      // of qvariant_p.h): with a scalar T (int) they cannot be read - the tokens of the body are
      // kept for the texts of the instances (dump.cc scalar_forms), as for a method of a class
      // template (lib_tpl_body_wanted)
      lib_raw_free_template = false;
      if (pending_template != nullptr && cmm_lib_lazy_file (getTokenFileInx ()) && lib_body_raw_forms ())
      {
         lib_raw_free_template = true;
         return false;
      }
   }
   // friend function defined in a class (friend inline bool operator!= (const QString & s1, const
   // QString & s2) { return ! (s1 == s2); } of Qt 5): a function of the namespace without a symbol
   else if (class_stack.size () > 0 && pending_template == nullptr && decl->item_origin == nullptr && lib_in_friend ())
      keep = true;
   // method template of a class that is not a template (template <typename T> T value () const
   // of QVariant): no symbol either - an instance is compiled for a call (v.value <QColor> ())
   else if (pending_template != nullptr && class_stack.size () > 0 && class_stack.last () != nullptr &&
            class_stack.last ()->template_decl == nullptr && decl->item_origin == nullptr)
      keep = true;
   if (! keep) return false;
   cmm_lib_kept.store (decl, true);
   if (in_instance_text ())
   {
      if (lib_optional_depth > 0) lib_optional_list.add (decl);   // asked for by a declaration of a header
      else cmm_lib_instances.store (decl, true);                   // asked for by code: always needed
   }
   if (! lib_kept_names.contains (decl->item_name))
   {
      lib_kept_names.store (decl->item_name, true);
      cmm_lib_kept_order.add (decl->item_name);
   }
   return true;
}

/* the body at the current token { has a form that only the texts of instances can express:
   new (place) T ..., p->~T (), p.~T () (the tokens are only looked at) */
bool CmmCompiler::lib_body_raw_forms ()
{
   if (! isSymbol (LBRACE)) return false;
   InputItem * pos = mark ();
   bool found = false;
   int depth = 0;
   int prev = 0;   // 1 = new, 2 = -> or .
   while (tokenKind != eofToken && ! found)
   {
      if (isSymbol (LBRACE)) depth ++;
      else if (isSymbol (RBRACE)) depth --;
      if (prev == 1 && isSymbol (LPAREN)) found = true;
      if (prev == 2 && isSymbol (BIT_NOT)) found = true;
      prev = 0;
      if (tokenTxt == "new" && ! isSymbol (IDENT) && tokenKind != separatorToken) prev = 1;
      else if (isSymbol (ARROW) || isSymbol (DOT)) prev = 2;
      checkSymbol (symbol);
      if (depth == 0) break;
   }
   rewind (pos);
   return found;
}

/* body of a function in a library header: skipped, never read */
bool CmmCompiler::lib_body_skipped (CmmSimpleDecl * decl)
{
   return lib_skipped_bodies.contains (decl) && lib_skipped_bodies.get (decl);
}

/* telo se odlozi: ve tride (ne v tele funkce), funkce nebo konstruktor s telem */
bool CmmCompiler::defer_body (CmmSimpleDecl * decl)
{
   if (func_depth > 0 || class_stack.size () == 0) return false;
   if (deferred_pending.contains (decl) && ! deferred_pending.get (decl)) return false;   // parse_deferred: telo se prave cte
   // library header: the kept body of a method template (lib_keep_body) is read at its place
   if (lib_decl_depth > 0 && cmm_lib_kept.contains (decl)) return false;
   if (! (decl->is_function || constructor_node (decl))) return false;
   if (! isSymbol (LBRACE) && ! (isSymbol (COLON) && decl->toConstructorDecl () != nullptr)) return false;
   return true;
}

/* int a = b + 1; nestaticke polozky ve tride: hodnota se odlozi (vidi celou tridu jako
   v C++); staticke hodnoty (static const int N = 5;) ne - pouzivaji je dalsi deklarace */
void CmmCompiler::on_initializer (CmmSimpleDecl * decl)
{
   if (func_depth > 0 || param_depth > 0 || class_stack.size () == 0) return;
   if (! isSymbol (ASSIGN) || decl->is_function || is_func_decl (decl) || is_static_decl (decl)) return;
   // a header whose inline functions cmm compiles (a header of the program, of Qt), a class that
   // is not a template: the value is read after the class as in a source (lib_member_value) -
   // the constructors of the class compiled here store it (CmmSimpleDecl * last = nullptr; in
   // comp.h was never stored by CmmCompiler::CmmCompiler compiled by cmm)
   bool lib_value = lib_decl_depth > 0 && ! in_instance_text () && pending_template == nullptr &&                     cmm_lib_lazy_file (getTokenFileInx ()) && ! cmm_sw.no_lib_values;
   for (int k = 0; k < class_stack.size () && lib_value; k ++)
      if (class_stack.get (k) == nullptr || class_stack.get (k)->template_decl != nullptr) lib_value = false;
   if (lib_decl_depth > 0 && ! lib_value)
   {
      // library header: the value of a member is skipped and never read
      int lib_depth = 0;
      bool lib_first = true;
      while (tokenKind != eofToken)
      {
         if (! lib_first && lib_depth == 0 && ! cmm_lib_special.contains (decl))
         {
            // f () = delete;  f () = default;  virtual f () = 0;
            if (isSymbol (KEYWORD_delete)) cmm_lib_special.store (decl, 1);
            else if (isSymbol (KEYWORD_default)) cmm_lib_special.store (decl, 2);
            else if (tokenTxt == "0") cmm_lib_special.store (decl, 3);
            else cmm_lib_special.store (decl, 0);
         }
         lib_first = false;
         if (lib_depth == 0 && (isSymbol (COMMA) || isSymbol (SEMICOLON))) break;
         if (isSymbol (LPAREN) || isSymbol (LBRACE) || isSymbol (LBRACKET)) lib_depth ++;
         else if (isSymbol (RPAREN) || isSymbol (RBRACE) || isSymbol (RBRACKET)) lib_depth --;
         checkSymbol (symbol);
      }
      return;
   }
   CmmDeferredBody * d = new CmmDeferredBody;
   d->decl = decl;
   d->init = true;
   for (int k = 0; k < class_stack.size (); k ++) d->chain.add (class_stack.get (k));
   d->pos = mark ();
   deferred.add (d);
   deferred_init.store (decl, true);
   // = hodnota az po , nebo ; v hloubce 0 (Pair <int, int> (1, 2) by se rozdelilo - neumime)
   int depth = 0;
   while (tokenKind != eofToken)
   {
      if (depth == 0 && (isSymbol (COMMA) || isSymbol (SEMICOLON))) break;
      if (isSymbol (LPAREN) || isSymbol (LBRACE) || isSymbol (LBRACKET)) depth ++;
      else if (isSymbol (RPAREN) || isSymbol (RBRACE) || isSymbol (RBRACKET)) depth --;
      checkSymbol (symbol);
   }
}

bool CmmCompiler::is_deferred_init (CmmSimpleDecl * decl)
{
   return deferred_init.contains (decl) && deferred_init.get (decl);
}

bool CmmCompiler::is_deferred_body (CmmSimpleDecl * decl)
{
   return deferred_pending.contains (decl) && deferred_pending.get (decl);
}

/* preskoci : seznam konstruktoru a { telo } - aktualni token je pak prvni za telem */
void CmmCompiler::skip_body ()
{
   if (isSymbol (COLON))
   {
      // : a (x), b {y}, Base <T> (z) { telo } - { telo } je { v hloubce 0 za ) nebo }
      int depth = 0;
      bool after_close = false;
      checkSymbol (COLON);
      while (tokenKind != eofToken)
      {
         if (depth == 0 && isSymbol (LBRACE) && after_close) break;
         if (isSymbol (LPAREN) || isSymbol (LBRACE) || isSymbol (LBRACKET)) depth ++;
         else if (isSymbol (RPAREN) || isSymbol (RBRACE) || isSymbol (RBRACKET)) depth --;
         after_close = depth == 0 && (isSymbol (RPAREN) || isSymbol (RBRACE));
         checkSymbol (symbol);
      }
   }
   int depth = 0;
   while (tokenKind != eofToken)
   {
      if (isSymbol (LBRACE)) depth ++;
      else if (isSymbol (RBRACE)) depth --;
      checkSymbol (symbol);
      if (depth == 0) break;
   }
}

/* the value of a member of a class of a header (on_initializer), the current token is = :
   read as in a source, but a value cmm cannot read is left out without a message */
void CmmCompiler::lib_member_value (CmmDeferredBody * d)
{
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   int s_display = display.size ();
   int s_class = class_stack.size ();
   int s_func = func_depth;
   int s_param = param_depth;
   int s_stack = stack.size ();
   int s_params_scope = params_scope.size ();
   int s_angle = angle_stack.size ();
   int s_names = root->lazy_names.size ();
   int s_lib_names = root->lib_names.size ();
   int s_mark = mark_level;
   jmp_buf s_jump;
   memcpy (s_jump, error_jump, sizeof (jmp_buf));
   int s_optional_2 = lib_optional_depth;
   int s_open_2 = tpl_open_size ();
   bool s_ready = error_jump_ready;
   disable_error_messages ();
   noMessages ++;
   error_jump_ready = true;
   bool ok = false;
   if (setjmp (error_jump) == 0)
   {
      d->decl->init = parse_initializer ();
      ok = true;
   }
   memcpy (error_jump, s_jump, sizeof (jmp_buf));
   lib_optional_depth = s_optional_2;
   tpl_open_cut (s_open_2, true);   // (nothing is left there after a read that ended)
   error_jump_ready = s_ready;
   noMessages --;
   enable_error_messages ();
   if (! ok)
   {
      while (display.size () > s_display) display.pop ();
      while (class_stack.size () > s_class) class_stack.pop ();
      while (stack.size () > s_stack) stack.pop ();
      while (params_scope.size () > s_params_scope) params_scope.pop ();
      while (angle_stack.size () > s_angle) angle_stack.pop ();
      while (root->lazy_names.size () > s_names) root->lazy_names.pop ();
      while (root->lib_names.size () > s_lib_names) root->lib_names.pop ();
      angle_split = false;
      func_depth = s_func;
      param_depth = s_param;
      class_qualifier = nullptr;
      cond_open = 0;
      mark_level = s_mark;
      d->decl->init = nullptr;
      if (cmm_sw.verbose)
         err_putln ("value of the member " + d->decl->item_name + " of a header not read: " + last_error_msg + " (" + last_error_file_name + ":" +
                    IntToStr (last_error_line) + ":" + IntToStr (last_error_column) + ")");
   }
}

/* odlozena tela: navrat na poznamenanou pozici, parsovani v rozsazich tridy a funkce,
   nakonec zpet na } nejvnejsi tridy */
static bool tpl_always_body (CmmSimpleDecl * d);

void CmmCompiler::parse_deferred ()
{
   InputItem * after = mark ();
   for (int i = 0; i < deferred.size (); i ++)
   {
      CmmDeferredBody * d = deferred.get (i);
      for (int k = 1; k < d->chain.size (); k ++) openScope (d->chain.get (k));
      rewind (d->pos);
      if (d->init)
      {
         deferred_init.store (d->decl, false);
         if (cmm_lib_file (d->decl->src_file)) lib_member_value (d);
         else d->decl->init = parse_initializer ();
         d->decl->a_deferred_init = false;
         for (int k = 1; k < d->chain.size (); k ++) closeScope ();
         continue;
      }
      if (lazy_bodies && ! tpl_always_body (d->decl) && d->decl->template_decl == nullptr)   // vzor sablony metody: telo potrebuje instance
      {
         // telo metody instance sablony az na pozadani (tpl_parse_lazy)
         CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
         d->owner = this;
         d->app_unit = tpl_root != nullptr ? app_unit : cmm_app_cur_unit;   // cmm --dcl
         d->inst = d->chain.size () > 0 ? d->chain.get (0) : nullptr;
         root->lazy_of.store (d->decl, d);
         for (int k = 1; k < d->chain.size (); k ++) closeScope ();
         continue;
      }
      deferred_pending.store (d->decl, false);
      on_open_function (d->decl);
      if (CmmConstructorDecl * c = d->decl->toConstructorDecl ())
         if (isSymbol (COLON))
         {
            checkSymbol (COLON);
            c->ctor_init = parse_ctor_initializer ();
         }
      d->decl->body = parse_compound_stat ();
      d->decl->a_deferred = false;   // telo je zpet (product, vypisy)
      on_close_function (d->decl);
      for (int k = 1; k < d->chain.size (); k ++) closeScope ();
   }
   deferred.clear ();
   rewind (after);
}

/* __cm_auto & cm_rN = s; (range_lower, cmm-classes.cc): typ deklarace je trida hodnoty s, ktera
   ma size () a operator [] (drive ji urcilo pomocne parsovani celeho programu) */

void CmmCompiler::range_auto_type (CmmSimpleDecl * d)
{
   CmmSimpleName * tn = d->type_spec != nullptr ? d->type_spec->toSimpleName () : nullptr;
   // (const __cm_auto x = value;)
   if (tn == nullptr && d->type_spec != nullptr)
      if (CmmConstSpecifier * cs = d->type_spec->toConstSpecifier ())
         if (cs->type_spec != nullptr) tn = cs->type_spec->toSimpleName ();
   if (tn == nullptr || (tn->id != "__cm_auto" && tn->id != "auto")) return;
   CmmExpr * value = nullptr;
   if (d->init != nullptr && d->init->value != nullptr)
      if (CmmInitSimple * is = d->init->value->toInitSimple ()) value = is->inner_expr;
   if (tn->id == "auto")
   {
      // auto show = [=] () { ... }; - a lambda expression in a variable (qview/view.cc): the
      // type is the class made for the lambda (comp-lambda.cc: the value is the construction
      // of its object). Other uses of auto stay as they are (not supported).
      CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
      CmmExpr * v = value;
      while (v != nullptr && v->kind == subexprExpr && v->toSubexprExpr ()->param != nullptr) v = v->toSubexprExpr ()->param;
      CmmClass * lc = nullptr;
      if (CmmCallExpr * oc = v != nullptr ? v->toCallExpr () : nullptr)
         if (oc->left != nullptr) lc = convClass (oc->left->item_decl);
      if (lc == nullptr && v != nullptr && v->item_type != nullptr && ! is_pointer_type (v->item_type)) lc = class_of_type (v->item_type);
      if (lc != nullptr && root->lambda_params.contains (lc->item_name))
      {
         tn->id = lc->item_name;
         tn->item_decl = lc;
         tn->item_type = lc;
         tn->type_flag = true;
      }
      return;
   }
   CmmClass * cls = value != nullptr ? complete_class (class_of_type (value->item_type)) : nullptr;
   if (cls != nullptr && is_pointer_type (value->item_type)) cls = nullptr;
   // --lib-headers (foreach of Qt): a container of the library - QList <T>, QVector <T>, QStringList
   if (cmm_lib_main != "" && value != nullptr)
   {
      CmmType * vt = value->item_type;
      for (int guard = 0; vt != nullptr && guard < 10; guard ++)
      {
         if (CmmReferenceDeclarator * r = vt->toReferenceDeclarator ()) vt = r->type_from;
         else if (CmmConstSpecifier * c = vt->toConstSpecifier ()) vt = c->type_spec;
         else if (CmmDeclSpec * ds = vt->toDeclSpec ()) vt = ds->type_spec;
         else if (CmmTypedef * td = vt->toTypedef ()) vt = td->item_type;
         else break;
      }
      // x = obj.begin (): the declared result of the method - of the const one, when there are
      // both (the object of foreach is const): a nested class (QList <T>::const_iterator) or a
      // typedef (QVector <T>::const_iterator is const T *)
      if (CmmCallExpr * vc = value->toCallExpr ())
         if (CmmAccessExpr * va = vc->left != nullptr ? vc->left->toAccessExpr () : nullptr)
            if (va->kind == fieldExpr && va->left != nullptr && va->field_name != nullptr)
            {
               CmmClass * oc = complete_class (class_of_type (va->left->item_type));
               string fname = get_simple_name (va->field_name);
               CmmSimpleDecl * chosen = nullptr;
               for (int guard = 0; oc != nullptr && oc->members != nullptr && chosen == nullptr && guard < 20; guard ++)
               {
                  for (CmmItem * item = oc->members->first; item != nullptr; item = item->next)
                     if (CmmSimpleDecl * m = item->toSimpleDecl ())
                        if (m->is_function && m->item_name == fname)
                        {
                           bool is_const = false;
                           for (CmmDeclarator * dc = m->declarator; dc != nullptr; dc = dc->inner_declarator)
                              if (CmmFunctionDeclarator * fd = dc->toFunctionDeclarator ()) { is_const = fd->a_const; break; }
                           if (chosen == nullptr || is_const) chosen = m;
                        }
                  if (chosen == nullptr) oc = complete_class (base_class (oc));
               }
               if (chosen != nullptr && chosen->declarator != nullptr && chosen->declarator->toFunctionDeclarator () != nullptr)
               {
                  CmmItem * rs = chosen->type_spec;
                  for (int guard = 0; rs != nullptr && guard < 10; guard ++)
                  {
                     if (CmmDeclSpec * ds = rs->toDeclSpec ()) rs = ds->type_spec;
                     else break;
                  }
                  CmmName * rn = rs != nullptr && rs->toExpr () != nullptr ? rs->toExpr ()->toName () : nullptr;
                  if (rn != nullptr && rn->toTemplateName () == nullptr && rn->item_decl != nullptr &&
                      (rn->item_decl->toClass () != nullptr || rn->item_decl->toTypedef () != nullptr))
                  {
                     tn->id = get_simple_name (rn);
                     tn->item_decl = rn->item_decl;
                     tn->item_type = rn->item_type != nullptr ? rn->item_type : (CmmType *) rn->item_decl;
                     return;
                  }
               }
            }
      CmmClass * lc = nullptr;
      if (vt != nullptr && vt->toClass () != nullptr) lc = complete_class (vt->toClass ());
      else if (vt != nullptr && vt->toName () != nullptr) lc = complete_class (convClass (vt->toName ()->item_decl));
      if (lc != nullptr && lc->template_decl == nullptr && lc->members != nullptr && cmm_lib_file (lc->src_file))
      {
         tn->id = lc->item_name;
         tn->item_decl = lc;
         tn->item_type = lc;
         return;
      }
      if (value->item_type == nullptr || lc == nullptr)
      {
         error_at_place ("foreach: the type of the container is not known",
                         recallFileName (d->src_file), d->src_line, d->src_col);
         return;
      }
   }
   if (cls == nullptr || ! range_class_ok (cls))
   {
      error_at_place ("Range for is supported only for a variable of type Sequence",
                      recallFileName (d->src_file), d->src_line, d->src_col);
      return;
   }
   tn->id = cls->item_name;
   tn->item_decl = cls;
   tn->item_type = cls;
}

/* metoda instance, ktera se generuje vzdy (konstruktor, destruktor, virtualni, operator - jako
   formerly TplUsed::always) */
static bool tpl_always_body (CmmSimpleDecl * d)
{
   if (d->is_constructor || d->is_destructor || is_ctor_decl (d) || is_dtor_decl (d)) return true;
   if (d->toConstructorDecl () != nullptr) return true;
   if (d->virtual_method || d->is_virtual || d->item_name == "") return true;
   return d->item_name.substr (0, 8) == "operator";
}

/* telo metody instance (parser owner, jeho tokeny) - jako parse_deferred */
void CmmCompiler::parse_lazy_body (CmmDeferredBody * d)
{
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   CmmClass * save_before = root->lazy_before;
   root->lazy_before = d->inst;
   InputItem * after = mark ();
   for (int k = 0; k < d->chain.size (); k ++) openScope (d->chain.get (k));
   rewind (d->pos);
   deferred_pending.store (d->decl, false);
   on_open_function (d->decl);
   if (CmmConstructorDecl * c = d->decl->toConstructorDecl ())
      if (isSymbol (COLON))
      {
         checkSymbol (COLON);
         c->ctor_init = parse_ctor_initializer ();
      }
   d->decl->body = parse_compound_stat ();
   d->decl->a_deferred = false;
   on_close_function (d->decl);
   for (int k = 0; k < d->chain.size (); k ++) closeScope ();
   rewind (after);
   root->lazy_before = save_before;
}

/* ---- --lib-headers: bodies of inline functions of the headers of the program, on demand ----

   A header of the program (cmm_lib_own_file) is a library header: the bodies of its functions
   are skipped. But no other compiler makes their code, so the place of a body is kept
   (lib_lazy_record) and after the unit is read the bodies that its code uses are read
   (lib_lazy_run): a function or method named by the main file or by a body read this way,
   with its overloads; of a class named there the constructors, the destructor and the virtual
   methods (they are called without a name), also of its bases and of the classes of its members.
   A body that cannot be read stays skipped. The generator compiles the functions that are
   called as weak symbols (instr-asm-cpp.inc, lib_lazy_request). */

class LibBodyItems : public TreeIfc
{
public:
   Sequence <CmmBasic *> nodes;
   void add (string name, CmmBasic * value) override
   {
      if (value != nullptr) nodes.add (value);
   }
};

/* a body read on demand can be compiled only when the members it names are known (a method that
   a replacement header of cmm does not declare: target.insert (...) of std::vector) */
static string lib_body_unknown = "";   // the name lib_body_resolved did not find

/* p->name where p is a pointer to a class that has a member of the name (or one of its bases):
   the parser did not find it (selectionModel->isRowSelected (...) with a QPointer converted to
   the pointer), the generator chooses the method */
static bool lib_member_of_pointer (CmmExpr * p, string name)
{
   if (p == nullptr || p->item_type == nullptr || ! is_pointer_type (p->item_type)) return false;
   CmmClass * cls = complete_class (class_of_ptr (p->item_type));
   for (int guard = 0; cls != nullptr && guard < 20; guard ++)
   {
      if (cls->members != nullptr)
         for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
            if (CmmSimpleDecl * d = item->toSimpleDecl ())
               if (d->item_name == name) return true;
      cls = complete_class (base_class (cls));
   }
   return false;
}

static bool lib_body_resolved (CmmBasic * b, int depth)
{
   if (b == nullptr) return true;
   if (depth > 500) return false;
   if (CmmAccessExpr * a = b->toAccessExpr ())
   {
      CmmDecl * d = a->field_name != nullptr ? a->field_name->item_decl : nullptr;
      if (d == nullptr) d = a->item_decl;
      if (d == nullptr && a->field_name != nullptr &&
          (get_simple_name (a->field_name) == "__cm_destroy" || get_simple_name (a->field_name) == "__cm_construct"))
      {
         // p->~T (), new (p) T (x) (dump.cc): the object and the arguments, not the name
         if (! lib_body_resolved (a->left, depth + 1)) return false;
         return true;
      }
      // selectionModel->isRowSelected (row, root) with a QPointer <QItemSelectionModel>: the
      // operator -> of the object, the method of the library class is chosen by the generator
      bool arrow_object = d == nullptr && a->kind == ptrFieldExpr && a->left != nullptr && a->field_name != nullptr &&
                          (cpp_has_arrow_op (a->left) || lib_member_of_pointer (a->left, get_simple_name (a->field_name)));
      // flags.testFlag (f) of QFlags <E>: an integer for cmm, the generator makes the test
      if (d == nullptr && a->kind == fieldExpr && a->field_name != nullptr && get_simple_name (a->field_name) == "testFlag" &&
          a->left != nullptr)
         return lib_body_resolved (a->left, depth + 1);
      if (d == nullptr && ! arrow_object)
      {
         lib_body_unknown = "member " + (a->field_name != nullptr ? get_simple_name (a->field_name) : string ("?")) +
                            ", line " + IntToStr (a->src_line);
         return false;
      }
   }
   // for (const T & e : other) is rewritten only in the text of the source (range_lower)
   if (CmmForStat * fs = b->toForStat ())
      if (fs->iter_expr != nullptr) { lib_body_unknown = "a range for"; return false; }
   if (CmmCallExpr * c = b->toCallExpr ())
      if (c->left != nullptr && c->left->kind == simpleName && c->left->item_decl == nullptr &&
          get_simple_name (c->left) != "alignof" &&   // (a number: the generator)
          get_simple_name (c->left) != "__alignof__" &&   // (Q_ALIGNOF of Qt 4)
          get_simple_name (c->left) != "__builtin_expect" &&   // (Q_LIKELY (x): the value of x)
          get_simple_name (c->left) != "__builtin_ctz" && get_simple_name (c->left) != "__builtin_ctzll")   // (the generator)
      {
         lib_body_unknown = "function " + get_simple_name (c->left);
         return false;
      }
   LibBodyItems sub;
   b->subitems (& sub);
   for (int i = 0; i < sub.nodes.size (); i++)
      if (CmmItemSect * sect = sub.nodes [i]->toItemSect ())
      {
         for (CmmItem * s = sect->first; s != nullptr; s = s->next)
            if (! lib_body_resolved (s, depth + 1)) return false;
      }
      else if (! lib_body_resolved (sub.nodes [i], depth + 1)) return false;
   return true;
}

/* Methods of class templates of the headers. The pattern of a template keeps the tokens of the
   bodies of its methods (defined in the class or outside of it); the text of an instance gets
   them with the arguments in place of the parameters (dump.cc TplPrinter). The parser of the
   instance skips the bodies as any body of a header and keeps their places - they are read on
   demand as the bodies of the other inline functions (lib_lazy_run). */
Dictionary <CmmSimpleDecl *, Sequence <string> *> cmm_lib_tpl_bodies;
Dictionary <CmmSimpleDecl *, bool> cmm_lib_tpl_raw_free;   // function template of a header whose body is kept as tokens
Dictionary <CmmSimpleDecl *, bool> cmm_lib_lazy_read;
Sequence <CmmClass *> cmm_lib_inst_classes;

void cmm_lib_drop_body (CmmSimpleDecl * d)
{
   d->body = nullptr;
   if (cmm_sw.verbose)
      err_putln ("body of " + d->item_name + " of a header dropped: " + last_error_msg + " (" + last_error_file_name + ":" +
                 IntToStr (last_error_line) + ":" + IntToStr (last_error_column) + ")");
}

bool CmmCompiler::lib_tpl_body_wanted (CmmSimpleDecl * decl)
{
   if (in_instance_text () || ! cmm_lib_lazy_file (getTokenFileInx ())) return false;
   if (lib_raw_free_template) { lib_raw_free_template = false; return true; }   // (lib_keep_body)
   // a method of a class template defined outside: template <class T> void QList <T>::append (...) { }
   if (decl->item_origin != nullptr)
   {
      CmmClass * oc = decl->item_origin->toClass ();
      return pending_template != nullptr && oc != nullptr && oc->template_decl != nullptr;
   }
   // a constructor or destructor of a class template defined outside (the parser does not join it
   // to its class): template <class T> QList <T>::~QList () { ... }
   if (pending_template != nullptr && class_stack.size () == 0 && decl->toConstructorDecl () != nullptr)
      return tpl_member_class (decl) != nullptr;
   // in the class template (not a method template: template <class U> void f (U x) { })
   if (pending_template != nullptr || class_stack.size () == 0) return false;
   for (int k = 0; k < class_stack.size (); k ++)
      if (class_stack.get (k) != nullptr && class_stack.get (k)->template_decl != nullptr) return true;
   return false;
}

void CmmCompiler::lib_lazy_record (CmmSimpleDecl * decl)
{
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   if (! cmm_lib_lazy_file (getTokenFileInx ())) return;
   if (pending_template != nullptr || decl->template_decl != nullptr) return;
   // inline C::C (int x) : a (x) { } and C::~C () { } outside of the class in a header: the parser
   // reads a constructor, but does not join it to its class (in a source the pass over its text does)
   if (decl->item_origin == nullptr && class_stack.size () == 0 && decl->toConstructorDecl () != nullptr && decl->type_spec != nullptr)
   {
      CmmExpr * tn = decl->type_spec->toExpr ();
      for (int guard = 0; guard < 5 && tn != nullptr && tn->toDeclSpec () != nullptr; guard ++)
         tn = tn->toDeclSpec ()->type_spec != nullptr ? tn->toDeclSpec ()->type_spec->toExpr () : nullptr;
      CmmCompoundName * cn = tn != nullptr ? tn->toCompoundName () : nullptr;
      CmmClass * oc = cn != nullptr && cn->left != nullptr ? convClass (cn->left->item_decl) : nullptr;
      if (oc == nullptr || oc->template_decl != nullptr || oc->members == nullptr) return;
      decl->item_origin = oc;
      decl->method_implementation = true;
      decl->outer_class = oc;
      oc->implementation_list.add (decl);
   }
   // (inline T C::f () { ... } outside of its class - the usual form in Qt: a class that is not a template)
   if (decl->item_origin != nullptr)
   {
      CmmClass * oc = decl->item_origin->toClass ();
      if (oc == nullptr || oc->template_decl != nullptr) return;
   }
   if (! (decl->is_function || is_func_decl (decl) || decl->toConstructorDecl () != nullptr || constructor_node (decl) ||
          is_ctor_decl (decl) || is_dtor_decl (decl))) return;
   for (int k = 0; k < class_stack.size (); k ++)
      if (class_stack.get (k) == nullptr || class_stack.get (k)->template_decl != nullptr) return;
   for (int k = 1; k < display.size (); k ++)
      if (CmmClass * c = display.get (k)->toClass ())
         if (c->template_decl != nullptr) return;
   CmmDeferredBody * d = new CmmDeferredBody;
   d->decl = decl;
   d->init = false;
   d->owner = this;
   d->app_unit = tpl_root != nullptr ? app_unit : cmm_app_cur_unit;   // cmm --dcl
   d->inst = nullptr;
   for (int k = 1; k < display.size (); k ++) d->scopes.add (display.get (k));
   d->pos = mark ();
   skipRewind ();   // (only the place; the tokens stay in the queue)
   root->lib_lazy_of.store (decl, d);
}

void CmmCompiler::lib_lazy_parse (CmmSimpleDecl * decl)
{
   if (decl == nullptr || ! lib_lazy_of.contains (decl)) return;
   CmmDeferredBody * d = lib_lazy_of.get (decl);
   if (d == nullptr) return;
   lib_lazy_of.store (decl, nullptr);
   d->owner->lib_lazy_body (d);   // (the parser with the tokens: this one, or the parser of an instance of a template)
}

void CmmCompiler::lib_lazy_body (CmmDeferredBody * d)
{
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   CmmSimpleDecl * decl = d->decl;
   if (cmm_app_track && d->app_unit != 0) cmm_app_use (d->app_unit);   // cmm --dcl: the body is used

   int s_display = display.size ();
   int s_class = class_stack.size ();
   int s_func = func_depth;
   int s_param = param_depth;
   int s_stack = stack.size ();
   int s_params_scope = params_scope.size ();
   int s_deferred = deferred.size ();
   int s_angle = angle_stack.size ();
   int s_names = root->lazy_names.size ();
   int s_lib_names = root->lib_names.size ();
   InputItem * after = mark ();
   int s_mark = mark_level;
   jmp_buf s_jump;
   memcpy (s_jump, error_jump, sizeof (jmp_buf));
   int s_optional_3 = lib_optional_depth;
   int s_open_3 = tpl_open_size ();
   int s_reading = lib_lazy_reading;
   bool s_ready = error_jump_ready;
   disable_error_messages ();
   noMessages ++;
   error_jump_ready = true;
   bool ok = false;
   int s_hooks = hook_depth ();
   // (instances of function templates the body asks for are compiled only when its code is)
   int s_optional = lib_optional_depth;
   int ostart = lib_optional_begin ();
   if (setjmp (error_jump) == 0)
   {
      for (int k = 0; k < d->scopes.size (); k ++) openScope (d->scopes.get (k));
      mark_level ++;
      rewind (d->pos);
      deferred_pending.store (decl, false);
      lib_skipped_bodies.store (decl, false);
      on_open_function (decl);
      hook_stream_off (decl);   // (the body is given to the declaration after its close, when all its names are known)
      CmmCtorInitializer * init = nullptr;
      if (CmmConstructorDecl * c = decl->toConstructorDecl ())
         if (isSymbol (COLON))
         {
            checkSymbol (COLON);
            init = parse_ctor_initializer ();
         }
      lib_lazy_reading ++;
      CmmCompoundStat * body = parse_compound_stat ();
      lib_lazy_reading --;
      on_close_function (decl);
      if (! lib_body_resolved (body, 0)) error ("a name without a declaration in the body: " + lib_body_unknown);
      if (CmmConstructorDecl * c = decl->toConstructorDecl ()) c->ctor_init = init;
      decl->body = body;
      decl->a_deferred = false;
      ok = true;
      parser_lower_body (decl);   // (cmm --dcl: its prototype may have left the list of the lowering)
      cmm_lib_lazy_read.store (decl, true);
      if ((decl->item_context == nullptr || decl->item_context->toClass () == nullptr) && decl->item_origin == nullptr &&
          ! is_ctor_decl (decl) && ! is_dtor_decl (decl))
         cmm_lib_lazy_functions.add (decl);   // a function of a namespace (not a member defined outside of its class)
   }
   memcpy (error_jump, s_jump, sizeof (jmp_buf));
   lib_lazy_reading = s_reading;   // (also after an error in the body)
   lib_optional_depth = s_optional_3;
   tpl_open_cut (s_open_3, true);   // (nothing is left there after a read that ended)
   error_jump_ready = s_ready;
   noMessages --;
   enable_error_messages ();
   lib_optional_depth = s_optional + 1;
   lib_optional_end (ostart);
   while (display.size () > s_display) display.pop ();
   if (! ok)
   {
      // the body cannot be read: the function stays a declaration (its code must come from g++)
      hook_cut (s_hooks);
      while (class_stack.size () > s_class) class_stack.pop ();
      while (stack.size () > s_stack) stack.pop ();
      while (params_scope.size () > s_params_scope) params_scope.pop ();
      while (deferred.size () > s_deferred) deferred.pop ();
      while (angle_stack.size () > s_angle) angle_stack.pop ();
      while (root->lazy_names.size () > s_names) root->lazy_names.pop ();
      while (root->lib_names.size () > s_lib_names) root->lib_names.pop ();
      angle_split = false;
      func_depth = s_func;
      param_depth = s_param;
      class_qualifier = nullptr;
      cond_open = 0;
      decl->body = nullptr;
      if (cmm_sw.verbose)
         err_putln ("body of " + decl->item_name + " of a header not read: " + last_error_msg + " (" + last_error_file_name + ":" +
                    IntToStr (last_error_line) + ":" + IntToStr (last_error_column) + ")");
   }
   mark_level = s_mark;
   rewind (after);
}

/* the declaration of an operator (its name is not a simple name) */
bool CmmCompiler::lib_is_operator (CmmSimpleDecl * d)
{
   if (d == nullptr) return false;
   if (d->item_name.substr (0, 8) == "operator") return true;
   CmmName * name = d->declarator != nullptr ? get_declarator_name (d->declarator) : nullptr;
   if (name != nullptr)
      if (CmmCompoundName * cn = name->toCompoundName ()) name = cn->right;
   return name != nullptr && name->kind == specialName;
}

/* constructors, destructor and virtual methods of a class, of its bases and of its members */
/* a method of a class of a header that overrides a virtual method of a base without the word
   virtual (Tree * getClasses () override { return classes; } of qview/view.h): by its name - the
   virtual table of the class names it, its code is needed with the table */
static bool lib_overrides_virtual (CmmClass * cls, CmmSimpleDecl * m, int depth)
{
   if (cls == nullptr || cls->base_list == nullptr || depth > 20) return false;
   for (CmmBaseItem * b = cls->base_list->first; b != nullptr; b = b->next)
   {
      CmmClass * bc = b->from_cls != nullptr ? convClass (b->from_cls->item_decl) : nullptr;
      if (bc == nullptr || bc->members == nullptr) continue;
      for (CmmItem * item = bc->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * f = item->toSimpleDecl ())
            if (f->item_name == m->item_name && (f->is_virtual || f->virtual_method)) return true;
      if (lib_overrides_virtual (bc, m, depth + 1)) return true;
   }
   return false;
}

void CmmCompiler::lib_lazy_class (CmmClass * cls, int depth)
{
   cls = complete_class (cls);
   if (cls == nullptr || cls->members == nullptr || depth > 30 || lib_lazy_classes.contains (cls)) return;
   lib_lazy_classes.store (cls, true);
   if (! cmm_lib_lazy_file (cls->src_file)) return;
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * m = item->toSimpleDecl ())
      {
         // (operators: list [i], * it, ++ it, a conversion have no name to find them by and are
         // not all selected by the parser)
         if (lib_lazy_of.contains (m) && (is_ctor_decl (m) || is_dtor_decl (m) || m->is_virtual || m->virtual_method ||
                                          lib_is_operator (m) || lib_overrides_virtual (cls, m, 0)))
            lib_lazy_parse (m);
         else if (is_field (m))
            if (CmmClass * fc = class_of_type (m->item_type)) lib_lazy_class (fc, depth + 1);
      }
   // the same defined outside of the class in the header
   for (int k = 0; k < cls->implementation_list.size (); k ++)
   {
      CmmSimpleDecl * defn = cls->implementation_list.get (k);
      if (! lib_lazy_of.contains (defn)) continue;
      bool wanted = is_ctor_decl (defn) || is_dtor_decl (defn) || constructor_node (defn) || lib_is_operator (defn);
      for (CmmItem * item = cls->members->first; item != nullptr && ! wanted; item = item->next)
         if (CmmSimpleDecl * m = item->toSimpleDecl ())
            wanted = m->item_name == defn->item_name && (m->is_virtual || m->virtual_method || lib_overrides_virtual (cls, m, 0));
      if (wanted) lib_lazy_parse (defn);
   }
   if (cls->base_list != nullptr)
      for (CmmBaseItem * b = cls->base_list->first; b != nullptr; b = b->next)
         if (b->from_cls != nullptr) lib_lazy_class (convClass (b->from_cls->item_decl), depth + 1);
}

void CmmCompiler::lib_lazy_run ()
{
   if (cmm_lib_main == "") return;
   if (lib_lazy_live < 0) lib_lazy_live = lazy_names.size ();   // (names added from now on: of the bodies read here - all for lib_names)
   static int scanned = 0;
   static int wanted_done = 0;
   static int classes_done = 0;
   while (scanned < lib_names.size () || wanted_done < cmm_lib_wanted.size () || classes_done < lib_wanted_classes.size ())
   {
      // the functions selected by calls and operators (the exact overload; operators have no name)
      while (wanted_done < cmm_lib_wanted.size ())
      {
         CmmSimpleDecl * f = cmm_lib_wanted.get (wanted_done ++);
         if (f == nullptr || ! cmm_lib_lazy_file (f->src_file)) continue;
         lib_lazy_parse (f);
         // a declaration without a body, the definition is another declaration of the namespace
         // (operator== of QRect: friend Q_CORE_EXPORT_INLINE bool operator== (...); in the class,
         // the same again after it, then inline bool operator== (...) { ... })
         if (f->body == nullptr && f->item_origin == nullptr)
         {
            CmmScope * sc = f->item_context;
            bool in_class = false;
            while (sc != nullptr && sc->toClass () != nullptr) { sc = sc->item_context; in_class = true; }
            CmmDeclSpec * ds = f->type_spec != nullptr ? f->type_spec->toDeclSpec () : nullptr;
            bool friend_decl = cmm_lib_friend.contains (f) || (ds != nullptr && ds->a_friend);
            if (sc != nullptr && (in_class ? friend_decl : true))
            {
               Sequence <CmmSimpleDecl *> * same = scope_decls_named (sc, f->item_name, 0);
               for (int k = 0; k < same->size (); k ++)
               {
                  CmmSimpleDecl * o = same->get (k);
                  if (o != f && o->item_name == f->item_name) lib_lazy_parse (o);
               }
            }
         }
         if (CmmClass * oc = f->item_context != nullptr ? f->item_context->toClass () : nullptr)
            lib_member_demand (oc, f->item_name);   // (instances of definitions put off)
         if (CmmClass * oc = f->item_context != nullptr ? f->item_context->toClass () : nullptr)
            for (int k = 0; k < oc->implementation_list.size (); k ++)   // defined outside of the class
               if (oc->implementation_list.get (k)->item_name == f->item_name) lib_lazy_parse (oc->implementation_list.get (k));
      }
      while (classes_done < lib_wanted_classes.size ()) lib_lazy_class (lib_wanted_classes.get (classes_done ++), 0);
      if (scanned >= lib_names.size ()) continue;
      CmmSimpleName * n = lib_names.get (scanned ++);   // (a name of a header read with it: not in lib_names)
      if (n == nullptr || n->item_decl == nullptr) continue;
      if (CmmClass * cls = n->item_decl->toClass ()) { lib_lazy_class (cls, 0); continue; }
      // (a typedef of a class: Node of QHash <K, V> in new (p) Node (...))
      if (CmmTypedef * td = n->item_decl->toTypedef ())
      {
         if (td->item_type != nullptr)
            if (CmmClass * tc = class_of_type (td->item_type)) lib_lazy_class (tc, 0);
         continue;
      }
      CmmSimpleDecl * d = n->item_decl->toSimpleDecl ();
      if (d == nullptr) continue;
      if (! (d->is_function || is_func_decl (d)))
      {
         // a variable, a parameter, a member: its class (constructed and destroyed without a name)
         if (d->item_type != nullptr)
            if (CmmClass * vc = class_of_type (d->item_type)) lib_lazy_class (vc, 0);
         continue;
      }
      if (! cmm_lib_lazy_file (d->src_file)) continue;
      lib_lazy_parse (d);
      // the other functions with the same name in the same class or namespace (the overload is
      // selected by the generator)
      if (CmmScope * sc = d->item_context)
      {
         if (CmmClass * oc = sc->toClass ())
         {
            if (oc->members != nullptr)
               for (CmmItem * item = oc->members->first; item != nullptr; item = item->next)
                  if (CmmSimpleDecl * o = item->toSimpleDecl ())
                     if (o->item_name == d->item_name) lib_lazy_parse (o);
            lib_member_demand (oc, d->item_name);   // (instances of definitions put off)
            for (int k = 0; k < oc->implementation_list.size (); k ++)   // defined outside of the class
               if (oc->implementation_list.get (k)->item_name == d->item_name) lib_lazy_parse (oc->implementation_list.get (k));
         }
         else
         {
            Sequence <CmmSimpleDecl *> * same = scope_decls_named (sc, d->item_name, 0);
            for (int k = 0; k < same->size (); k ++)
            {
               CmmSimpleDecl * o = same->get (k);
               if (o->item_name == d->item_name) lib_lazy_parse (o);
            }
         }
      }
   }
}

/* cmm --dcl (cmm-app.cc unit_run): before a copy is made for a source, the names read since
   from (the shared headers) that tpl_parse_lazy cannot use are left out of lazy_names - a name of
   a class, a type, an enumerator (only a function, a variable, or a name not bound yet stays):
   every copy went through all of them again (5 % of the run of qedit). The order of the rest
   stays. Returns where the next call starts. */
int CmmCompiler::lazy_names_compact (int from)
{
   if (from < lazy_scanned) from = lazy_scanned;
   if (from >= lazy_names.size ()) return lazy_names.size ();
   Sequence <CmmSimpleName *> kept;
   for (int i = from; i < lazy_names.size (); i ++)
   {
      CmmSimpleName * n = lazy_names.get (i);
      if (n != nullptr && (n->item_decl == nullptr || n->item_decl->toSimpleDecl () != nullptr)) kept.add (n);
   }
   while (lazy_names.size () > from) lazy_names.pop ();
   for (int i = 0; i < kept.size (); i ++) lazy_names.add (kept.get (i));
   return lazy_names.size ();
}

/* po parsovani: tela metod instanci, na ktere ukazuje nektere jmeno (i z prave zparsovanych tel);
   nepouzite metody zustanou bez tela */
void CmmCompiler::tpl_parse_lazy ()
{
   while (lazy_scanned < lazy_names.size ())
   {
      CmmSimpleName * n = lazy_names.get (lazy_scanned);
      lazy_scanned ++;
      CmmSimpleDecl * d = convSimpleDecl (n->item_decl);
      if (d == nullptr || ! lazy_of.contains (d)) continue;
      CmmDeferredBody * b = lazy_of.get (d);
      if (b == nullptr) continue;
      lazy_of.store (d, nullptr);   // uz zparsovane
      b->owner->parse_lazy_body (b);
   }
}

void CmmCompiler::lib_member_param_types (CmmSimpleDecl * f, CmmClass * cls)
{
   CmmItemSect * plist = params_of (f);
   if (plist == nullptr || cls == nullptr) return;
   for (CmmItem * p = plist->first; p != nullptr; p = p->next)
   {
      CmmSimpleDecl * pd = p->toSimpleDecl ();
      if (pd == nullptr || pd->type_spec == nullptr) continue;
      CmmItem * ts = pd->type_spec;
      for (int guard = 0; ts != nullptr && guard < 10; guard ++)
      {
         if (CmmConstSpecifier * cs = ts->toConstSpecifier ()) ts = cs->type_spec;
         else if (CmmDeclSpec * ds = ts->toDeclSpec ()) ts = ds->type_spec;
         else break;
      }
      CmmSimpleName * sn = ts != nullptr && ts->toExpr () != nullptr ? ts->toExpr ()->toSimpleName () : nullptr;
      if (sn == nullptr || sn->item_decl != nullptr) continue;
      CmmDecl * found = nullptr;
      CmmClass * c = complete_class (cls);
      for (int depth = 0; c != nullptr && c->members != nullptr && found == nullptr && depth < 20; depth ++)
      {
         for (CmmItem * item = c->members->first; item != nullptr && found == nullptr; item = item->next)
            if (CmmDecl * d = item->toDecl ())
               if (d->item_name == sn->id && (d->toTypedef () != nullptr || d->toClass () != nullptr || d->toEnum () != nullptr))
                  found = d;
         c = complete_class (base_class (c));
      }
      if (found == nullptr) continue;
      sn->item_decl = found;
      sn->type_flag = true;
      sn->item_type = type_from_decl (found);
      pd->item_type = declared_type (pd->type_spec, pd->declarator);
   }
}

/* --lib-headers: s << x, s >> x with an instance of a class template on the right (stream <<
   list): the operator can be a function template of a header (template <typename T> QDataStream &
   operator<< (QDataStream &, const QList <T> &)) - its instance is made here, the generator then
   finds it among the operators as any other function */
void CmmCompiler::lib_operator_template (CmmBinaryExpr * b)
{
   if (cmm_lib_main == "" || b == nullptr || b->left == nullptr || b->right == nullptr) return;
   if (b->kind != shlExpr && b->kind != shrExpr) return;
   if (in_template_pattern ()) return;
   CmmType * rt = b->right->item_type;
   CmmType * lt = b->left->item_type;
   if (rt == nullptr || lt == nullptr || is_pointer_type (rt) || is_pointer_type (lt)) return;
   CmmClass * rc = complete_class (class_of_type (rt));
   CmmClass * lc = complete_class (class_of_type (lt));
   if (rc == nullptr || lc == nullptr || ! cmm_lib_inst_name.contains (rc)) return;
   string op = b->kind == shlExpr ? "<<" : ">>";
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   CmmScope * sc = root->global_scope;
   if (sc == nullptr) return;
   // a call with the two operands, for the deduction of the template arguments
   CmmCallExpr * call = new CmmCallExpr;
   call->kind = callExpr;
   call->param_list = new CmmItemSect;
   CmmSubexprExpr * pl = new CmmSubexprExpr;
   pl->kind = subexprExpr;
   pl->param = b->left;
   pl->item_type = b->left->item_type;
   CmmSubexprExpr * pr = new CmmSubexprExpr;
   pr->kind = subexprExpr;
   pr->param = b->right;
   pr->item_type = b->right->item_type;
   call->param_list->add (pl);
   call->param_list->add (pr);
   call->src_file = b->src_file;
   call->src_line = b->src_line;
   call->src_col = b->src_col;
   CmmSimpleDecl * pattern = nullptr;
   Sequence <string> args;
   int best = -1;
   for (int k = 0; k < sc->item_list.size (); k ++)
      if (CmmSimpleDecl * d = convSimpleDecl (sc->item_list.get (k)))
         if (d->template_decl != nullptr && d->body != nullptr && d->item_name == "" && cpp_decl_op (d) == op)
         {
            // the second parameter must be an instance of the same template (QVector <T> & v)
            CmmItemSect * fparams = nullptr;
            for (CmmDeclarator * dd = d->declarator; dd != nullptr && fparams == nullptr; dd = dd->inner_declarator)
               if (CmmFunctionDeclarator * fd = dd->toFunctionDeclarator ()) fparams = fd->parameters;
            CmmSimpleDecl * p2 = fparams != nullptr && fparams->first != nullptr && fparams->first->next != nullptr ?
                                 fparams->first->next->toSimpleDecl () : nullptr;
            if (p2 == nullptr) continue;
            CmmItem * ps = p2->type_spec;
            for (int guard = 0; ps != nullptr && guard < 10; guard ++)
            {
               if (CmmConstSpecifier * cs = ps->toConstSpecifier ()) ps = cs->type_spec;
               else if (CmmDeclSpec * ds = ps->toDeclSpec ()) ps = ds->type_spec;
               else break;
            }
            CmmTemplateName * ptn = ps != nullptr && ps->toExpr () != nullptr ? ps->toExpr ()->toTemplateName () : nullptr;
            if (ptn == nullptr || ptn->left == nullptr) continue;
            if (! root->tpl_inst_pattern.contains (rc->item_name) ||
                root->tpl_inst_pattern.get (rc->item_name) != get_simple_name (ptn->left)) continue;
            Sequence <string> cargs;
            if (! tpl_deduce (d, nullptr, call, cargs)) continue;
            int cm = tpl_class_match (d, call);
            if (cm < 0) continue;
            int spec = 100 * tpl_specificity (d) + 10 * cm;
            if (spec > best) { best = spec; pattern = d; args = cargs; }
         }
   if (pattern == nullptr) return;
   CmmSimpleDecl * inst = tpl_function_instance (pattern, args, nullptr);
   // (made after the operators of the program were collected - for a body read on demand, in >>
   // list of operator>> (QDataStream &, QStringList &): a candidate for the generator)
   // (the operator of the expression can have been chosen before the instance was there - the
   // operator for QStringList itself, by the conversion to the base: it is chosen again)
   if (inst != nullptr && inst != pattern && inst->template_decl == nullptr && inst->body != nullptr)
   {
      if (! cpp_operators.contains (inst)) cpp_operators.add (inst);
      b->cpp_state = 0;
   }
}

/* --lib-headers: a == b, a < b, a + b with an object of a class of a header that has no such
   operator as a member or as a function - the operators of std::basic_string are function
   templates of the header, inline: no library has their code. The class has methods that do
   the same and are in the library:
      a == b   =>   a.compare (b) == 0     (also !=, <, >, <=, >=)
      a + b    =>   T (a).append (b)       (a copy of a, a temporary object; a can be a text) */
/* the class, or one of its bases, is an instance of the class template with this name for char
   (basic_ostream_char_...) */
bool lib_stream_class (CmmClass * cls, string prefix, int depth)
{
   cls = complete_class (cls);
   if (cls == nullptr || depth > 12) return false;
   if (cls->item_name.substr (0, prefix.length ()) == prefix) return true;
   if (cls->base_list != nullptr)
      for (CmmBaseItem * b = cls->base_list->first; b != nullptr; b = b->next)
         if (b->from_cls != nullptr && b->from_cls->item_decl != nullptr)
            if (CmmClass * bc = b->from_cls->item_decl->toClass ())
               if (bc != cls && lib_stream_class (bc, prefix, depth + 1)) return true;
   return false;
}

/* a call of a function of C declared in bits/cmm-streams.h (an instance of a function template of
   libstdc++ that is in libstdc++.so, under the name of its symbol); nullptr = not declared */
CmmExpr * CmmCompiler::lib_stream_function (string symbol, CmmExpr * a1, CmmExpr * a2, CmmBasic * where, CmmSimpleDecl * func)
{
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   CmmSimpleDecl * fd = root->global_scope != nullptr ? convSimpleDecl (searchScope (root->global_scope, symbol)) : nullptr;
   if (fd == nullptr) fd = convSimpleDecl (lookup (symbol));
   if (fd == nullptr) return nullptr;
   CmmSimpleName * fn = new CmmSimpleName;
   fn->kind = simpleName;
   fn->id = symbol;
   fn->item_decl = fd;
   fn->item_type = fd->item_type;
   CmmCallExpr * call = new CmmCallExpr;
   call->kind = callExpr;
   call->left = fn;
   call->param_list = new CmmItemSect;
   call->param_list->add (a1);
   if (a2 != nullptr) call->param_list->add (a2);
   copy_location (fn, where);
   copy_location (call, where);
   call->item_type = decl_result_type (fd);
   parser_cpp_node (call, func, enclosing_class ());
   if (call->item_type == nullptr) call->item_type = decl_result_type (fd);
   return call;
}

/* the name of a function std::ios_base & f (std::ios_base &) - std::hex, hex */
static bool lib_stream_manip (CmmExpr * e)
{
   CmmDecl * d = e->item_decl;
   if (d == nullptr)
      if (CmmCompoundName * cn = e->toCompoundName ())
         if (cn->right != nullptr) d = cn->right->item_decl;
   if (e->kind != simpleName && e->kind != compoundName) return false;
   CmmSimpleDecl * f = convSimpleDecl (d);
   if (f == nullptr || ! f->is_function || is_field (f)) return false;
   CmmItemSect * plist = params_of (f);
   if (plist == nullptr || plist->first == nullptr || plist->first->next != nullptr) return false;
   CmmSimpleDecl * p = plist->first->toSimpleDecl ();
   CmmClass * pc = p != nullptr && p->item_type != nullptr ? class_of_type (p->item_type) : nullptr;
   return pc != nullptr && pc->item_name == "ios_base";
}

/* the real libstdc++: stream << "text", << 'c', << string, << std::endl, stream >> string. These
   operators are function templates of the headers - not members of the stream (a member would
   be chosen for them: operator << (const void *) for a text, operator << (int) for a character) */
CmmExpr * CmmCompiler::lib_stream_operator (CmmBinaryExpr * b, CmmSimpleDecl * func)
{
   CmmType * lt = b->left->item_type;
   CmmClass * lc = lt != nullptr && ! is_pointer_type (lt) ? complete_class (class_of_type (lt)) : nullptr;
   if (lc == nullptr || ! cmm_lib_file (lc->src_file)) return b;
   CmmExpr * right = b->right;
   CmmType * rt = right->item_type;
   CmmClass * rc = rt != nullptr && ! is_pointer_type (rt) ? complete_class (class_of_type (rt)) : nullptr;
   bool r_string = rc != nullptr && rc->item_name.substr (0, 18) == "basic_string_char_";
   string symbol = "";
   bool one = false;
   if (b->kind == shlExpr && lib_stream_class (lc, "basic_ostream_char_", 0))
   {
      // the name of a manipulator: endl, std::endl, flush
      string rname = "";
      if (right->kind == simpleName) rname = get_simple_name (right);
      else if (CmmCompoundName * cn = right->toCompoundName ())
         if (cn->right != nullptr && cn->right->kind == simpleName && get_simple_name (cn->left) == "std") rname = get_simple_name (cn->right);
      CmmType * st = rt;
      while (st != nullptr && st->toReferenceDeclarator () != nullptr) st = st->toReferenceDeclarator ()->type_from;
      bool r_text = right->kind == stringValue ||
                    (st != nullptr && (is_pointer_type (st) || is_array_type (st)) && tpl_ast_arg_text (st) == "char *") ||
                    (st != nullptr && is_pointer_type (st) && tpl_ast_arg_text (st) == "const char *");
      bool r_char = right->kind == charValue || (st != nullptr && ! is_pointer_type (st) && ! is_array_type (st) && tpl_ast_arg_text (st) == "char");
      if (rname == "endl" && (right->item_decl == nullptr || right->item_decl->toSimpleDecl () == nullptr || ! is_field (right->item_decl)))
         { symbol = "_ZSt4endlIcSt11char_traitsIcEERSt13basic_ostreamIT_T0_ES6_"; one = true; }
      else if (rname == "flush" && right->item_type == nullptr)
         { symbol = "_ZSt5flushIcSt11char_traitsIcEERSt13basic_ostreamIT_T0_ES6_"; one = true; }
      else if (r_string) symbol = "_ZStlsIcSt11char_traitsIcESaIcEERSt13basic_ostreamIT_T0_ES7_RKNSt7__cxx1112basic_stringIS4_S5_T1_EE";
      else if (r_text) symbol = "_ZStlsISt11char_traitsIcEERSt13basic_ostreamIcT_ES5_PKc";
      else if (r_char) symbol = "_ZStlsISt11char_traitsIcEERSt13basic_ostreamIcT_ES5_c";
      // a manipulator without arguments (std::hex, fixed, boolalpha, left ...): the name of a
      // function ios_base & f (ios_base &) - the member operator << for such a function
      else if (lib_stream_manip (right)) symbol = "_ZNSolsEPFRSt8ios_baseS0_E";
      // a manipulator with an argument (std::setw (6)): the value of a small class of <iomanip>
      else if (rc != nullptr)
      {
         string cn = rc->item_name;
         string head = "_ZStlsIcSt11char_traitsIcEERSt13basic_ostreamIT_T0_ES6_";
         if (cn == "_Setw") symbol = head + "St5_Setw";
         else if (cn == "_Setprecision") symbol = head + "St13_Setprecision";
         else if (cn == "_Setbase") symbol = head + "St8_Setbase";
         else if (cn == "_Setiosflags") symbol = head + "St12_Setiosflags";
         else if (cn == "_Resetiosflags") symbol = head + "St14_Resetiosflags";
         else if (cn.substr (0, 13) == "_Setfill_char") symbol = head + "St8_SetfillIS3_E";
      }
   }
   else if (b->kind == shrExpr && lib_stream_class (lc, "basic_istream_char_", 0))
   {
      CmmType * st = rt;
      while (st != nullptr && st->toReferenceDeclarator () != nullptr) st = st->toReferenceDeclarator ()->type_from;
      if (r_string)
         symbol = "_ZStrsIcSt11char_traitsIcESaIcEERSt13basic_istreamIT_T0_ES7_RNSt7__cxx1112basic_stringIS4_S5_T1_EE";
      // stream >> c with a char (a function template of the header; the member operator >> for
      // a number was chosen and stored more than one byte)
      else if (st != nullptr && ! is_pointer_type (st) && ! is_array_type (st) && rc == nullptr && tpl_ast_arg_text (st) == "char")
         symbol = "_ZStrsIcSt11char_traitsIcEERSt13basic_istreamIT_T0_ES6_RS3_";
      else if (lib_stream_manip (right)) symbol = "_ZNSirsEPFRSt8ios_baseS0_E";
   }
   if (symbol == "") return b;
   CmmExpr * call = lib_stream_function (symbol, b->left, one ? nullptr : right, b, func);
   return call != nullptr ? call : b;
}

/* the class of an operand of a + b, a == b that is an object of a class of a library header:
   by its type; T (x) with the name of a class or of its typedef (string ("text"): the call has no
   type yet); (x); c ? x : y with an object in one of the branches (the other one can be a text) */
static CmmClass * lib_operand_class (CmmExpr * e, int depth)
{
   if (e == nullptr || depth > 8) return nullptr;
   CmmType * t = e->item_type;
   if (t != nullptr && ! is_pointer_type (t))
      if (CmmClass * tc = complete_class (class_of_type (t))) return tc;
   if (t != nullptr && e->kind != condExpr && e->toSubexprExpr () == nullptr) return nullptr;
   if (CmmSubexprExpr * se = e->toSubexprExpr ()) return lib_operand_class (se->param, depth + 1);
   if (e->kind == condExpr)
      if (CmmAssignmentExpr * ce = e->toAssignmentExpr ())
      {
         CmmClass * mc = lib_operand_class (ce->middle, depth + 1);
         return mc != nullptr ? mc : lib_operand_class (ce->right, depth + 1);
      }
   if (CmmCallExpr * call = e->toCallExpr ())
      if (call->left != nullptr)
      {
         CmmDecl * d = call->left->item_decl;
         if (d == nullptr)
            if (CmmCompoundName * cn = call->left->toCompoundName ())
               if (cn->right != nullptr) d = cn->right->item_decl;
         if (d == nullptr) return nullptr;
         if (CmmClass * c = d->toClass ()) return complete_class (c);
         if (CmmTypedef * td = d->toTypedef ())
            if (td->item_type != nullptr && ! is_pointer_type (td->item_type)) return complete_class (class_of_type (td->item_type));
      }
   return nullptr;
}

/* c ? x : y with an object of a class of a library header in one branch and a text in the other
   (c ? "" : "_" + IntToStr (i), c ? string ("K") : ""): the text becomes T (text), the expression
   has the class as its type. Done here, before the frames of the functions are counted. */
void CmmCompiler::lib_cond_object (CmmExpr * e, CmmSimpleDecl * func)
{
   if (cmm_lib_main == "" || e == nullptr || e->kind != condExpr || in_template_pattern ()) return;
   CmmAssignmentExpr * ce = e->toAssignmentExpr ();
   if (ce == nullptr || ce->middle == nullptr || ce->right == nullptr) return;
   CmmClass * mc = lib_operand_class (ce->middle, 0);
   CmmClass * rc = lib_operand_class (ce->right, 0);
   CmmClass * cls = mc != nullptr ? mc : rc;
   if (cls == nullptr || ! cmm_lib_file (cls->src_file) || ! is_cpp_class (cls) || cls->members == nullptr) return;
   if (mc != nullptr && rc != nullptr)
   {
      if (mc == rc) e->item_type = cls;
      return;
   }
   CmmExpr * text = mc == nullptr ? ce->middle : ce->right;
   CmmExpr * inner = text;
   while (inner != nullptr && inner->toSubexprExpr () != nullptr) inner = inner->toSubexprExpr ()->param;
   if (inner == nullptr) return;
   CmmType * tt = inner->item_type;
   if (inner->kind != stringValue && ! (tt != nullptr && (is_pointer_type (tt) || is_array_type (tt))))
   {
      // a number for a class that has a constructor for it and no conversion to a number (const
      // QFixed maximumHeight = pd ? pd->contentsHeight : -1; of qtextdocumentlayout.cpp: the
      // number was taken for the address of an object)
      if (tt == nullptr || class_of_type (tt) != nullptr || cpp_classes.size () == 0) return;
      CppArg na = cpp_arg (inner);
      if (na.kind == A_OBJ || na.kind == A_PTR || na.kind == A_STR) return;
      if (cpp_conversion (cls, na) == nullptr || cpp_truth_operator (cls) != nullptr) return;
   }
   CmmSimpleName * cn = new CmmSimpleName;
   cn->kind = simpleName;
   cn->id = cls->item_name;
   cn->item_decl = cls;
   cn->item_type = cls;
   cn->type_flag = true;
   CmmCallExpr * ctor = new CmmCallExpr;
   ctor->kind = callExpr;
   ctor->left = cn;
   ctor->param_list = new CmmItemSect;
   ctor->param_list->add (text);
   ctor->item_type = cls;
   copy_location (cn, text);
   copy_location (ctor, text);
   parser_cpp_node (ctor, func, enclosing_class ());
   ctor->item_type = cls;
   if (mc == nullptr) ce->middle = ctor; else ce->right = ctor;
   e->item_type = cls;
}

/* a == b, a < b with two objects of one instance of a class template of a header that has no
   such operator: an operator template of the scope of the headers - template <class T1, class T2>
   bool operator< (const QPair <T1, T2> & p1, const QPair <T1, T2> & p2) of qpair.h (key1 < key2 in
   qMapLessThanKey <QPair <int, int> >, QVector <QPair <qreal, QColor> >::operator==). The
   instance of the operator is made (tpl_call) and found as an operator that is not a member. */
CmmExpr * CmmCompiler::lib_template_operator (CmmExpr * e, CmmSimpleDecl * func)
{
   CmmBinaryExpr * b = e != nullptr ? e->toBinaryExpr () : nullptr;
   if (cmm_lib_main == "" || b == nullptr || b->left == nullptr || b->right == nullptr || in_template_pattern ()) return e;
   string op = b->kind == eqExpr ? "==" : b->kind == neExpr ? "!=" : b->kind == ltExpr ? "<" : b->kind == gtExpr ? ">" :
               b->kind == leExpr ? "<=" : b->kind == geExpr ? ">=" : "";
   if (op == "" || ! use_ast_templates ()) return e;
   CmmClass * lc = lib_operand_class (b->left, 0);
   CmmClass * rc = lib_operand_class (b->right, 0);
   if (lc == nullptr || lc != rc || ! cmm_lib_file (lc->src_file) || ! is_cpp_class (lc) || ! cmm_lib_inst_name.contains (lc)) return e;
   bool member = false;
   CmmClass * save = cpp_current_class;
   cpp_current_class = enclosing_class ();
   CmmSimpleDecl * have = cpp_resolve_op_common (b, member);
   cpp_current_class = save;
   if (have != nullptr) return e;   // the class has the operator, or a function that is not a template
   // (a class with a conversion operator - QPointer <T>: operator T * () - is compared by its
   // values as before; the body of its operator template is p1.operator-> () == p2.operator-> ())
   if (lc->members != nullptr)
      for (CmmItem * item = lc->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * m = item->toSimpleDecl ())
            if (m->is_function && m->item_name.substr (0, 14) == "operator_conv_") return e;
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   CmmSimpleDecl * pattern = nullptr;
   if (CmmScope * sc = root->global_scope)
      for (int k = 0; k < sc->item_list.size () && pattern == nullptr; k ++)
         if (CmmSimpleDecl * d = convSimpleDecl (sc->item_list.get (k)))
            if (d->template_decl != nullptr && d->body != nullptr && (d->is_function || is_func_decl (d)) &&
                ! tpl_explicit_spec (d->template_decl) && cpp_decl_op (d) == op)
            {
               // (two parameters of the class template of the operands: const QPair <T1, T2> &)
               CmmItemSect * ps = params_of (d);
               int n = 0;
               bool fits = true;
               for (CmmItem * pi = ps != nullptr ? ps->first : nullptr; pi != nullptr; pi = pi->next)
                  if (CmmSimpleDecl * pd = pi->toSimpleDecl ())
                  {
                     n ++;
                     CmmItem * ts = pd->type_spec;
                     if (ts != nullptr && ts->toConstSpecifier () != nullptr) ts = ts->toConstSpecifier ()->type_spec;
                     CmmTemplateName * ptn = ts != nullptr && ts->toExpr () != nullptr ? ts->toExpr ()->toTemplateName () : nullptr;
                     CmmTemplateName * itn = cmm_lib_inst_name.get (lc);
                     if (ptn == nullptr || ptn->left == nullptr || itn == nullptr || itn->left == nullptr ||
                         get_simple_name (ptn->left) != get_simple_name (itn->left))
                        fits = false;
                  }
               if (fits && n == 2) pattern = d;
            }
   if (pattern == nullptr) return e;
   CmmSimpleName * fn = new CmmSimpleName;
   fn->kind = simpleName;
   fn->id = pattern->item_name;
   fn->item_decl = pattern;
   fn->item_type = pattern->item_type;
   copy_location (fn, b);
   CmmCallExpr * call = new CmmCallExpr;
   call->kind = callExpr;
   call->left = fn;
   call->param_list = new CmmItemSect;
   CmmExpr * l = b->left;
   CmmExpr * r = b->right;
   call->param_list->add (l);
   call->param_list->add (r);
   copy_location (call, b);
   // (compiled only when its code is called: the body that names it need not be used - a == b of
   // QPair <int, QCss::StyleRule> in a method of a container, StyleRule has no operator ==)
   int ostart = lib_optional_begin ();
   CmmSimpleDecl * s_only = tpl_only_pattern;
   tpl_only_pattern = pattern;
   tpl_call (call, nullptr);
   tpl_only_pattern = s_only;
   lib_optional_end (ostart);
   CmmSimpleDecl * inst = convSimpleDecl (call->left->item_decl);
   // the expression stays as it was: the instance is a function operator== of the unit now, found
   // as the other operators that are not members (cpp_operators) - the operators have no name
   // that a call could tell them apart by
   l->remove ();
   r->remove ();
   b->left = l;
   b->right = r;
   if (inst != nullptr && inst != pattern && inst->template_decl == nullptr)
   {
      if (! cpp_operators.contains (inst)) cpp_operators.add (inst);
      b->cpp_state = 0;   // (asked again: the instance is there)
   }
   return e;
}

CmmExpr * CmmCompiler::lib_member_operator (CmmExpr * e, CmmSimpleDecl * func)
{
   CmmBinaryExpr * b = e != nullptr ? e->toBinaryExpr () : nullptr;
   if (cmm_lib_main == "" || b == nullptr || b->left == nullptr || b->right == nullptr || in_template_pattern ()) return e;
   CmmKind kind = b->kind;
   if (cmm_imacros != "" && (kind == shlExpr || kind == shrExpr)) return lib_stream_operator (b, func);
   bool compare = kind == eqExpr || kind == neExpr || kind == ltExpr || kind == gtExpr || kind == leExpr || kind == geExpr;
   if (! compare && kind != addExpr) return e;
   CmmType * lt = b->left->item_type;
   CmmType * rt = b->right->item_type;
   CmmClass * lc = lib_operand_class (b->left, 0);
   CmmClass * rc = lib_operand_class (b->right, 0);
   CmmClass * cls = lc != nullptr ? lc : rc;
   if (cls == nullptr || ! cmm_lib_file (cls->src_file) || ! is_cpp_class (cls) || cls->members == nullptr) return e;
   if (compare && lc == nullptr)
   {
      // "text" == s, p < s with the object on the right: the same as s == "text", s > p - the
      // operands change places and < > <= >= turn round
      bool text = b->left->kind == stringValue || (lt != nullptr && (is_pointer_type (lt) || is_array_type (lt)));
      if (! text || rc == nullptr) return e;
      {
         // (an operator of the library for the operands as they are - operator== (const char *,
         //  const QString &): nothing changes)
         bool as_member = false;
         CmmClass * s_class = cpp_current_class;
         cpp_current_class = enclosing_class ();
         CmmSimpleDecl * own = cpp_resolve_op_common (b, as_member);
         cpp_current_class = s_class;
         if (own != nullptr) return e;
      }
      CmmExpr * l = b->left;
      b->left = b->right;
      b->right = l;
      if (kind == ltExpr) b->kind = gtExpr;
      else if (kind == gtExpr) b->kind = ltExpr;
      else if (kind == leExpr) b->kind = geExpr;
      else if (kind == geExpr) b->kind = leExpr;
      kind = b->kind;
      lt = b->left->item_type;
      rt = b->right->item_type;
      lc = rc;
      rc = nullptr;
   }
   string method = compare ? "compare" : "append";
   CmmDecl * md = searchScope (cls, method);
   if (md == nullptr || convSimpleDecl (md) == nullptr) return e;
   bool member = false;
   CmmClass * save = cpp_current_class;
   cpp_current_class = enclosing_class ();
   CmmSimpleDecl * op = cpp_resolve_op_common (b, member);
   cpp_current_class = save;
   if (op != nullptr) return e;   // the class has the operator

   CmmExpr * object = b->left;
   if (! compare)
   {
      // T (a): a temporary copy of the left operand
      CmmSimpleName * cn = new CmmSimpleName;
      cn->kind = simpleName;
      cn->id = cls->item_name;
      cn->item_decl = cls;
      cn->item_type = cls;
      cn->type_flag = true;
      CmmCallExpr * ctor = new CmmCallExpr;
      ctor->kind = callExpr;
      ctor->left = cn;
      ctor->param_list = new CmmItemSect;
      // ('c' + s: T (1, c) - a text of one character)
      if (lc == nullptr && lt != nullptr && ! is_pointer_type (lt) && ! is_array_type (lt) && c_type_size (lt) == 1)
      {
         CmmIntValue * one = new CmmIntValue;
         one->kind = intValue;
         one->value = "1";
         copy_location (one, b);
         infer_expr_type (one);
         ctor->param_list->add (one);
      }
      ctor->param_list->add (b->left);
      ctor->item_type = cls;
      copy_location (cn, b);
      copy_location (ctor, b);
      parser_cpp_node (ctor, func, enclosing_class ());
      ctor->item_type = cls;
      object = ctor;
   }
   CmmSimpleName * fn = new CmmSimpleName;
   fn->kind = simpleName;
   fn->id = method;
   fn->item_decl = md;
   CmmFieldExpr * acc = new CmmFieldExpr;
   acc->kind = fieldExpr;
   acc->left = object;
   acc->field_name = fn;
   acc->item_decl = md;
   CmmCallExpr * call = new CmmCallExpr;
   call->kind = callExpr;
   call->left = acc;
   call->param_list = new CmmItemSect;
   // (s + 'c': append (1, c) - there is no append (char))
   if (! compare && rc == nullptr && rt != nullptr && ! is_pointer_type (rt) && ! is_array_type (rt) && c_type_size (rt) == 1)
   {
      CmmIntValue * one = new CmmIntValue;
      one->kind = intValue;
      one->value = "1";
      copy_location (one, b);
      infer_expr_type (one);
      call->param_list->add (one);
   }
   call->param_list->add (b->right);
   copy_location (fn, b);
   copy_location (acc, b);
   copy_location (call, b);
   parser_cpp_node (call, func, enclosing_class ());
   if (! compare)
   {
      if (call->item_type == nullptr) call->item_type = cls;
      return call;
   }
   CmmIntValue * zero = new CmmIntValue;
   zero->kind = intValue;
   zero->value = "0";
   copy_location (zero, b);
   infer_expr_type (zero);
   b->left = call;
   b->right = zero;
   return b;
}

CLOSE_NAMESPACE
