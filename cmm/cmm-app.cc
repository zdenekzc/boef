/* cmm-app.cc - an application compiled in one run of cmm (docs/app-dcl.md)

      cmm.bin --lib-headers ... -isystem DIR ... --dcl app.dcl [--dcl-dir DIR] a.cc b.cc c.cc

   The sources share the headers of the libraries (the headers that are not headers of the
   program itself: those of the -isystem directories and of cmm). The headers are taken for
   independent of each other and of the program: a header is read once, in the order in which
   the sources ask for it.

   Processes. The process that reads the headers (the parent) makes a copy of itself for
   every source (fork); the copy (the child) reads the source and the headers of the program,
   compiles and writes X.asm, X.o, X.lst, X.uses and X.log. Nothing is read twice and the parser
   needs no way to forget a source. The parent reads one text made by the driver:

      ;
      #pragma cmm_app scan 1      the source 1 is read only for the headers it includes
      ;                           (CmmCompiler::parse_declaration leaves the text of the program out)
      #pragma cmm_app unit 1      the copy for the source 1 is made here: it reads the source
      ;                           at this place, the parent waits and goes on
      ...
      #pragma cmm_app end         the parent writes the file of declarations and ends

   The passes over the text of a source that need the types of the program (for ( : ),
   exceptions) ask a copy of the child that reads the text and answers through a file.

   Used declarations (FILE.dcl). A top level declaration of a shared header is a unit: the
   text of its tokens is kept (CmmCompiler::raw_token), every declaration it makes knows its
   number (CmmDecl::item_unit), and the units whose declarations are found while it is read
   are the units it needs. A child marks the units whose declarations it finds by name
   (searchScope), completes (complete_class), reads the bodies of, selects by a call or names
   in the code. At the end the parent writes the marked units, what they need, and the units
   that only add to them (specializations of kept templates, members of kept classes defined
   outside, functions and forward declarations whose types are all kept) with the blocks
   around them (namespace N {, extern "C" {), then the macros of the headers.

   The next run reads FILE.dcl instead of the headers; an #include of a header the file covers
   is left out. When a source does not compile with it, asks for a header that is not
   covered, or skips other declarations of the headers of the program than the last time, it
   is compiled again with the real headers and FILE.dcl is written again with what was used
   before and now.

   The source is written in the subset of C++ the bootstrap compiler cmini reads. */

#include "std.h"
#include "str.h"
#include "conv.h"
#include "inf.h"
#include "textio.h"
#include "cmm-classes.h"
#include "cmm-front.h"
#include "cpp-common.h"
#include "cmm-app.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>

extern "C" int cm_host_fork ();                       // cminirt-host.cc
extern "C" int cm_host_wait (int pid);
extern "C" int cm_host_wait_any (int * code);
extern "C" void cm_host_exit (int code);
extern "C" int cm_host_redirect (const char * name, int keep);
extern "C" void cm_host_note (const char * text);
extern "C" double cm_host_now ();

OPEN_NAMESPACE

bool cmm_app_on = false;
bool cmm_app_track = false;
bool cmm_app_capture = false;
bool cmm_app_scan = false;
int cmm_app_cur_unit = 0;
string cmm_app_main_name = "<cmm-app>";

/* ---------------------------------------------------------------------- */

/* kinds of units: how a unit that no source marked gets into the file */
const int unitOther = 0;      // only when a kept unit needs it (class, template, typedef of another type, ...)
const int unitAdded = 1;      // when everything it needs is kept: function, variable, forward declaration, enum, using
const int unitSpec = 2;       // specialization of a template: when the template and the declarations its arguments name are kept
const int unitMember = 3;     // member defined outside of its class: when the unit of the class is kept

struct AppUnit
{
   int start;               // its text in the captured text
   int end;
   int file;                // place of its first token
   int line;
   int col;
   int context;             // the blocks around it (app_contexts)
   int kind;
   int head;                // unitSpec: the first head units of needs are those of the name
   int attach;              // unitMember: the unit of the class
   int skips;               // declarations skipped inside (errors of the tolerant reading)
   Sequence <int> needs;    // units whose declarations were found while it was read
};

const int roleParent = 0;     // reads the headers (or the file of declarations), makes the copies
const int roleChild = 1;      // compiles one source
const int roleQuery = 2;      // reads a text of the source for a pass over the text

static int app_role = 0;
static bool app_dcl_mode = false;        // the file of declarations is read, not the headers
static bool app_base = true;             // the headers of cmm before the first step: read in every run, no units
static bool app_done = false;            // the text of the driver is at its end
static CmmInitCompiler * app_parser = nullptr;
static Sequence <string> app_sources;
static Sequence <string> app_incl_dirs;
static Sequence <string> app_defines;
static string app_sys_dir = "";
static string app_dcl_name = "";
static string app_dir = "";
static string app_signature = "";
static int app_source = -1;              // child: index of its source
static string app_out_base = "";         // child: directory and name of its outputs without extension
static double app_start = 0;

static Sequence <AppUnit *> app_units;   // [0]: none
static Sequence <int> app_seen;          // by unit: the last unit that recorded it as needed
static Sequence <string> app_blocks;     // open blocks
static int app_context = -1;             // index of the current list of blocks, -1: not known
static Sequence <string> app_contexts;   // lists of blocks (lines)
static Dictionary <string, int> app_context_inx;

static char * app_text = nullptr;        // captured text of the shared headers
static int app_text_len = 0;
static int app_text_max = 0;
static int cap_file = -1;                // place after the last captured token
static int cap_line = 0;
static int cap_col = 1;

static char * app_marks = nullptr;       // by unit: used (parent: by any source; child: by its source)
static int app_marks_size = 0;

static Sequence <string> app_loaded;             // shared headers that were read, in their order
static Dictionary <string, bool> app_loaded_set;
static Sequence <string> app_late;               // child: shared headers it had to read itself

static int app_mark_phase = 0;           // child: 0 = the source is read, 1 = instances and bodies, 2 = passes and code
static int app_mark_count [3];
static long app_mark_bytes [3];
static int app_skip_count = 0;           // child: declarations of the headers of the program that were skipped
static long app_skip_hash = 0;
static Dictionary <string, bool> app_skip_keys;  // parent: declarations of the headers that were skipped ("file:line")
static Sequence <string> app_skip_list;
static string app_dcl_bad = "";         // the file of declarations is read: a declaration skipped only now

/* the file of declarations of the last run */
static bool old_valid = false;                   // written with the same options and the same headers
static Dictionary <string, bool> old_units;      // "file:line:col" of its units
static Dictionary <string, string> old_sources;  // source => "count hash" of its skipped declarations
static Sequence <string> old_source_names;
static Dictionary <string, bool> old_skip_keys;  // "file:line" of the declarations skipped with the real headers
static Sequence <string> old_skip_list;

/* results of the sources */
static Sequence <int> app_results;       // by source: 0 = not compiled, 1 = compiled, 2 = failed, 3 = again with the headers
static Dictionary <string, string> new_sources;

/* the step of the driver that is run (scan) */
static CondSymbol * scan_symbol = nullptr;
static int scan_includes = 0;

/* ---------------------------------------------------------------------- */

/* --dcl-shared DIR: the headers of the program in DIR are shared too - the sources of a library
   are compiled (Qt), its headers are read by all of them and belong to no -isystem directory.
   (A source included in a source - "moc_x.cpp", "x.moc", "qchar.cpp" - is no library header for
   cmm_lib_file and stays a part of the source.) */
Sequence <string> cmm_app_shared_dirs;
static Sequence <int> app_shared_state;   // by file index: 0 = unknown, 1 = no, 2 = in a directory of --dcl-shared

static bool app_shared_dir (int file)
{
   while (app_shared_state.size () <= file) app_shared_state.add (0);
   int st = app_shared_state.get (file);
   if (st == 0)
   {
      string name = recallFileName (file);
      st = 1;
      for (int i = 0; i < cmm_app_shared_dirs.size (); i ++)
      {
         string dir = cmm_app_shared_dirs.get (i);
         if (name.length () > dir.length () && name.substr (0, dir.length ()) == dir) st = 2;
      }
      app_shared_state.change (file, st);
   }
   return st == 2;
}

static bool app_shared (int file)
{
   if (file <= 0 || ! cmm_lib_file (file)) return false;
   if (! cmm_lib_own_file (file)) return true;
   return cmm_app_shared_dirs.size () > 0 && app_shared_dir (file);
}

bool cmm_app_program_file (int file)
{
   if (app_shared (file)) return false;
   return recallFileName (file) != cmm_app_main_name;
}

static string app_base_name (string name)
{
   int slash = (int) name.rfind ('/');
   string base = slash >= 0 ? name.substr (slash + 1) : name;
   int dot = (int) base.rfind ('.');
   if (dot > 0) base = base.substr (0, dot);
   return base;
}

/* size and check sum of a file ("-1 0": no file): has a header changed since the file of
   declarations was written (the headers are 15 MB for qedit: read in a few ms) */
static string app_stamp (string name)
{
   FILE * f = fopen (name.c_str (), "rb");
   if (f == nullptr) return "-1 0";
   long size = 0;
   unsigned long sum = 0;
   unsigned char * buf = (unsigned char *) malloc (65536);
   int n = (int) fread (buf, 1, 65536, f);
   while (n > 0)
   {
      for (int i = 0; i < n; i ++) sum = (sum * 31 + buf [i]) % 1000000007;
      size = size + n;
      n = (int) fread (buf, 1, 65536, f);
   }
   free (buf);
   fclose (f);
   return LongToStr (size) + " " + LongToStr ((long) sum);
}

/* a line for the user (the other messages of a process are in its file: X.log, FILE.dcl.log) */
static void app_note (string text)
{
   cm_host_note ((text + "\n").c_str ());
}

static void marks_room (int n)
{
   if (n <= app_marks_size) return;
   int size = n * 2 + 1024;
   char * marks = (char *) malloc (size);
   memset (marks, 0, size);
   if (app_marks != nullptr) { memcpy (marks, app_marks, app_marks_size); free (app_marks); }
   app_marks = marks;
   app_marks_size = size;
}

/* ---------------------------------------------------------------------- */

/* captured text */

static void cap_room (int n)
{
   if (app_text_len + n + 1 <= app_text_max) return;
   app_text_max = app_text_max * 2 + n + 1024 * 1024;
   app_text = (char *) realloc (app_text, app_text_max);
   if (app_text == nullptr) error ("cmm --dcl: no memory for the text of the declarations");
}

static void cap_str (string s)
{
   int n = (int) s.length ();
   cap_room (n);
   memcpy (app_text + app_text_len, s.c_str (), n);
   app_text_len = app_text_len + n;
}

static void cap_chars (char c, int n)
{
   cap_room (n);
   for (int i = 0; i < n; i ++) app_text [app_text_len ++] = c;
}

/* The tokens of the shared headers as the lexer gave them (macros are replaced), at their
   lines and columns: the text is read again with the places of the headers (#line). */
void cmm_app_token (CmmCompiler * p)
{
   TokenKind k = p->tokenKind;
   if (k != nameToken && k != numberToken && k != realToken && k != charToken && k != stringToken && k != separatorToken) return;
   if (app_base) return;
   int file = p->getTokenFileInx ();
   if (! app_shared (file)) return;
   int line = p->getTokenLine ();
   int col = p->getTokenCol ();
   if (file != cap_file || line < cap_line || line > cap_line + 4)
   {
      string dir = "\n#line " + IntToStr (line);
      if (file != cap_file) dir = dir + " \"" + recallFileName (file) + "\"";
      cap_str (dir + "\n");
      cap_file = file;
      cap_line = line;
      cap_col = 1;
   }
   else if (line > cap_line)
   {
      cap_chars ('\n', line - cap_line);
      cap_line = line;
      cap_col = 1;
   }
   // (the text of a separator is its first character: :: is : with the symbol SCOPE)
   string txt = p->tokenTxt;
   if (k == separatorToken && txt.length () == 1)
   {
      string full = p->conv (p->symbol);
      if (full.length () > 1 && full.length () <= 3 && full [0] == txt [0]) txt = full;
   }
   // (the tokens of a macro are all at the place of its name, or far to the right - a macro of
   // several lines: one space; tokens side by side that would make one token: one space)
   if (col > cap_col && col <= cap_col + 40) cap_chars (' ', col - cap_col);
   else if (col != cap_col) cap_chars (' ', 1);
   else if (app_text_len > 0 && txt.length () > 0)
   {
      char a = app_text [app_text_len - 1];
      char b = txt [0];
      bool a_word = (a >= '0' && a <= '9') || (a >= 'a' && a <= 'z') || (a >= 'A' && a <= 'Z') || a == '_' || a == '"' || a == '\'';
      bool b_word = (b >= '0' && b <= '9') || (b >= 'a' && b <= 'z') || (b >= 'A' && b <= 'Z') || b == '_' || b == '"' || b == '\'';
      bool a_space = a == ' ' || a == '\n';
      if (! a_space && a_word == b_word) cap_chars (' ', 1);
   }
   if (col > cap_col) cap_col = col;
   p->tokenTag = app_text_len;
   cap_str (txt);
   cap_col = cap_col + (int) txt.length ();
}

/* ---------------------------------------------------------------------- */

/* units */

/* inline namespace N { } is said once (libstdc++: inline namespace __cxx11 __attribute__ ((...)) { }
   in c++config.h, then namespace __cxx11 { ... }): every block of N is written as the inline one */
static Dictionary <string, string> app_inline_blocks;
static Sequence <int> app_block_units;   // by open block: number of units when it was opened
static int app_glue_unit = 0;            // the last unit ended with tokens that start no declaration:
static int app_glue_context = -1;        // the next unit is kept with it (the text between them is the same)
static int app_stray_begin = 0;

void cmm_app_block_open (string text)
{
   Sequence <string> words;
   int start = 0;
   int n = (int) text.length ();
   for (int k = 0; k <= n && words.size () < 3; k ++)
   {
      if (k < n && text [k] != ' ') continue;
      if (k > start) words.add (text.substr (start, k - start));
      start = k + 1;
   }
   bool is_inline = words.size () >= 3 && words.get (0) == "inline" && words.get (1) == "namespace";
   if (is_inline || (words.size () >= 2 && words.get (0) == "namespace"))
   {
      string key = "";
      for (int i = 0; i < app_blocks.size (); i ++) key = key + app_blocks.get (i) + "\n";
      key = key + words.get (is_inline ? 2 : 1);
      if (is_inline) app_inline_blocks.store (key, text);
      else if (app_inline_blocks.contains (key)) text = app_inline_blocks.get (key);
   }
   app_blocks.add (text);
   app_block_units.add (app_units.size ());
   app_context = -1;
}

static int app_context_now ()
{
   if (app_context < 0)
   {
      string key = "";
      for (int i = 0; i < app_blocks.size (); i ++) key = key + app_blocks.get (i) + "\n";
      if (! app_context_inx.contains (key))
      {
         app_context_inx.store (key, app_contexts.size ());
         app_contexts.add (key);
      }
      app_context = app_context_inx.get (key);
   }
   return app_context;
}

static AppUnit * new_unit (CmmCompiler * p, int start)
{
   AppUnit * u = new AppUnit;
   u->start = start;
   u->end = start;
   u->file = p->getTokenFileInx ();
   u->line = p->getTokenLine ();
   u->col = p->getTokenCol ();
   u->context = app_context_now ();
   u->kind = unitOther;
   u->head = -1;
   u->attach = 0;
   u->skips = 0;
   if (app_units.size () == 0) { app_units.add (nullptr); app_seen.add (0); }
   app_units.add (u);
   app_seen.add (0);
   return u;
}

void cmm_app_block_close (CmmCompiler * p)
{
   // a block without a declaration (namespace std { namespace __debug { } }) is kept: its name
   // is used (using namespace std::__debug;)
   if (app_blocks.size () > 0 && app_block_units.size () > 0 && app_block_units.last () == app_units.size () && ! app_base && app_shared (p->getTokenFileInx ()))
   {
      AppUnit * u = new_unit (p, app_text_len);
      u->kind = unitAdded;
   }
   if (app_blocks.size () > 0) app_blocks.pop ();
   if (app_block_units.size () > 0) app_block_units.pop ();
   app_context = -1;
}

int cmm_app_unit_begin (CmmCompiler * p)
{
   if (app_base || ! cmm_app_capture || cmm_app_cur_unit != 0 || p->tokenTag < 0) return 0;
   AppUnit * u = new_unit (p, p->tokenTag);
   app_stray_begin = cmm_lib_stray;
   if (app_glue_unit != 0 && app_glue_context == u->context)
   {
      u->kind = unitMember;
      u->attach = app_glue_unit;
      u->needs.add (app_glue_unit);
      app_seen.change (app_glue_unit, app_units.size () - 1);
   }
   app_glue_unit = 0;
   cmm_app_cur_unit = app_units.size () - 1;
   return cmm_app_cur_unit;
}

void cmm_app_unit_head ()
{
   if (cmm_app_cur_unit == 0) return;
   AppUnit * u = app_units.get (cmm_app_cur_unit);
   if (u->head >= 0 || u->kind != unitOther) return;
   u->head = u->needs.size ();
   u->kind = unitSpec;
}

void cmm_app_unit_member (int class_unit)
{
   if (cmm_app_cur_unit == 0 || class_unit == cmm_app_cur_unit) return;
   AppUnit * u = app_units.get (cmm_app_cur_unit);
   if (u->kind != unitOther) return;
   u->kind = unitMember;
   u->attach = class_unit;
}

int cmm_app_unit_of (CmmItem * item)
{
   if (item == nullptr) return 0;
   CmmDecl * d = item->toDecl ();
   return d != nullptr ? d->item_unit : 0;
}

static void unit_stamp (CmmItem * item, int unit)
{
   if (item == nullptr) return;
   if (CmmDecl * d = item->toDecl ())
      if (d->item_unit == 0) d->item_unit = unit;
}

void cmm_app_unit_end (int unit, CmmCompiler * p, CmmItem * result, int skipped)
{
   if (unit == 0 || unit != cmm_app_cur_unit) return;
   AppUnit * u = app_units.get (unit);
   u->end = p->tokenTag >= 0 ? p->tokenTag : app_text_len;
   if (u->end < u->start) u->end = u->start;
   cmm_app_cur_unit = 0;
   u->skips = skipped;
   if (cmm_lib_stray != app_stray_begin) { app_glue_unit = unit; app_glue_context = u->context; }

   // the declaration itself and the declaration of a template belong to the unit, also when no
   // scope has them (a member defined outside of its class)
   CmmItem * item = result;
   unit_stamp (item, unit);
   for (int guard = 0; item != nullptr && guard < 4; guard ++)
   {
      CmmTemplate * t = item->toTemplate ();
      if (t == nullptr) break;
      item = t->inner_declaration;
      unit_stamp (item, unit);
   }
   if (item == nullptr || u->kind != unitOther) return;

   if (CmmClass * c = item->toClass ())
   {
      if (c->members == nullptr) u->kind = unitAdded;   // class X; template <class T> class X;
   }
   else if (item->toEnum () != nullptr || item->toUsing () != nullptr || item->toNamespace () != nullptr) u->kind = unitAdded;
   else if (item->toTypedef () != nullptr)
   {
      if (u->needs.size () == 0) u->kind = unitAdded;   // a name of a basic type (typedef unsigned long size_t;)
   }
   else if (CmmSimpleDecl * d = item->toSimpleDecl ())
   {
      // T C::f () { ... }, template <class T> void C <T>::f () { ... }, const int C::n = 1;
      CmmClass * cls = nullptr;
      if (d->item_origin != nullptr) cls = d->item_origin->toClass ();
      if (cls == nullptr && d->method_implementation) cls = d->outer_class;
      if (cls == nullptr && d->template_decl != nullptr) cls = p->tpl_member_class (d);
      if (cls != nullptr && cls->item_unit != 0 && cls->item_unit != unit)
      {
         u->kind = unitMember;
         u->attach = cls->item_unit;
      }
      else u->kind = unitAdded;
   }
}

/* A declaration of the unit was found by its name. The process that reads the headers: the
   unit that is being read needs it. The process of a source: the source uses it - while the
   source, the instances of templates and the bodies of functions are read; the passes over
   the whole program look up the names of all the declarations again (cmm_app_use is what
   they select for the code). */
static bool app_use_now = false;

void cmm_app_hit (int unit)
{
   if (unit <= 0) return;
   if (cmm_app_capture)
   {
      int cur = cmm_app_cur_unit;
      if (cur == 0 || unit == cur || unit >= app_seen.size ()) return;
      if (app_seen.get (unit) == cur) return;
      app_seen.change (unit, cur);
      app_units.get (cur)->needs.add (unit);
   }
   else if (unit < app_marks_size && (app_mark_phase < 2 || app_use_now))
   {
      if (! app_marks [unit]) { app_marks [unit] = 1; app_mark_count [app_mark_phase] ++; app_mark_bytes [app_mark_phase] += app_units.get (unit)->end - app_units.get (unit)->start; }
   }
}

void cmm_app_use (int unit)
{
   app_use_now = true;
   cmm_app_hit (unit);
   app_use_now = false;
}

/* A declaration of a header was skipped after an error (the headers are read tolerantly).
   With the file of declarations nothing may be skipped that was not skipped with the real
   headers - a declaration that cannot be read without a declaration that is not in the file:
     - the process that reads the file: the places of the skipped declarations of the real
       headers are in the file (//! skip),
     - the process of a source: the same declarations of the headers of the program are skipped
       as with the real headers (//! source COUNT HASH). */
void cmm_app_skipped (int file, int line, int col)
{
   string key = recallFileName (file) + ":" + IntToStr (line);
   if (app_role == roleParent)
   {
      if (! app_dcl_mode)
      {
         if (! app_skip_keys.contains (key)) { app_skip_keys.store (key, true); app_skip_list.add (key); }
      }
      else if (! old_skip_keys.contains (key))
      {
         if (app_dcl_bad == "") app_dcl_bad = key;
      }
      return;
   }
   // (a shared header: an instance of a template is made by the process that needs it first,
   // the declarations skipped in it are not the same in the two kinds of runs)
   if (app_role != roleChild || app_shared (file)) return;
   long h = 0;
   for (int i = 0; i < (int) key.length (); i ++) h = (h * 31 + (unsigned char) key [i]) % 1000000007;
   app_skip_count ++;
   app_skip_hash = (app_skip_hash + h) % 1000000007;
}

/* ---------------------------------------------------------------------- */

/* #include "name" in the file from: the name to open, "" = nothing to read */
string cmm_app_include (CmmCompiler * p, string from, string name)
{
   int inx = storeFileName (name);
   if (! app_shared (inx)) return name;                 // a header of the program: read by every source
   bool from_shared = app_shared (storeFileName (from));
   if (app_base || from_shared)
   {
      // a header included by a header: as in any compilation (include guards)
      if (! app_loaded_set.contains (name)) { app_loaded_set.store (name, true); app_loaded.add (name); }
      return name;
   }
   if (app_loaded_set.contains (name))
   {
      // read already, for this source or for another one
      incl_from_files.add (from);
      incl_to_files.add (name);
      return "";
   }
   if (app_role != roleParent)
   {
      if (app_dcl_mode)
      {
         app_note ("cmm --dcl: the header " + name + " is not in " + app_dcl_name + " (included by " + from + ")");
         cmm_app_finish (3);
      }
      app_late.add (name);   // (not found by the scan of the source: read here, for this source only)
   }
   app_loaded_set.store (name, true);
   app_loaded.add (name);
   return name;
}

/* ---------------------------------------------------------------------- */

/* small files of the processes: lines of text */

static void write_text (string name, string text)
{
   FILE * f = fopen (name.c_str (), "w");
   if (f == nullptr) error ("Cannot write " + name);
   fputs (text.c_str (), f);
   fclose (f);
}

static void split_lines (string text, Sequence <string> & lines)
{
   int start = 0;
   int n = (int) text.length ();
   for (int k = 0; k <= n; k ++)
   {
      if (k < n && text [k] != '\n') continue;
      if (k > start) lines.add (text.substr (start, k - start));
      start = k + 1;
   }
}

static int first_number (string s)
{
   int n = 0;
   bool ok = false;
   int space = (int) s.find (' ');
   StrToInt (space >= 0 ? s.substr (0, space) : s, n, ok);
   return ok ? n : 0;
}

/* a list of texts with any characters: for every text its length on a line, then the text */
static string pack_texts (Sequence <string> & list)
{
   string r = "";
   for (int i = 0; i < list.size (); i ++)
      r = r + IntToStr ((int) list.get (i).length ()) + "\n" + list.get (i) + "\n";
   return r;
}

static void unpack_texts (string text, Sequence <string> & list)
{
   int pos = 0;
   int n = (int) text.length ();
   while (pos < n)
   {
      int eol = (int) text.find ('\n', pos);
      if (eol < 0) break;
      int len = 0;
      bool ok = false;
      StrToInt (text.substr (pos, eol - pos), len, ok);
      if (! ok || eol + 1 + len > n) break;
      list.add (text.substr (eol + 1, len));
      pos = eol + 1 + len + 1;
   }
}

/* ---------------------------------------------------------------------- */

/* A pass over the text of a source needs the types of the program (for ( : ), exceptions): a
   copy of the child reads the text and writes the answer to a file. */

const int queryCleanup = 3;   // (1 the types of throw, 2 for ( : ): no longer asked)

static jmp_buf app_query_jump;
static int app_query_kind = 0;
static string app_query_text = "";     // file with the text to read
static string app_query_result = "";   // file with the answer

static void app_query (int kind, string text, Sequence <string> & keys, Sequence <string> & values)
{
   app_query_text = app_out_base + ".query.cc";
   app_query_result = app_out_base + ".query";
   write_text (app_query_text, "#line 1 \"" + app_sources.get (app_source) + "\"\n" + text);
   remove (app_query_result.c_str ());
   int pid = cm_host_fork ();
   if (pid < 0) error ("cmm --dcl: no new process");
   if (pid == 0)
   {
      app_role = roleQuery;
      app_query_kind = kind;
      longjmp (app_query_jump, 1);
   }
   int code = cm_host_wait (pid);
   if (code != 0) error ("cmm --dcl: the text of the source could not be read for a pass over the text (the messages are above)");
   Sequence <string> all;
   unpack_texts (read_source (app_query_result), all);
   for (int i = 0; i + 1 < all.size (); i = i + 2)
   {
      keys.add (all.get (i));
      values.add (all.get (i + 1));
   }
   remove (app_query_text.c_str ());
   remove (app_query_result.c_str ());
}

class AppTplParser : public TplParser
{
public:
   void cleanup_decls (string text, Sequence <string> & keys, Sequence <string> & values) override
   {
      app_query (queryCleanup, text, keys, values);
   }
};

/* the copy that reads a text for a pass: the text is read, its answer */
static void app_query_answer (CmmDeclSect * list)
{
   Sequence <string> keys;
   Sequence <string> values;
   string main_file = app_sources.get (app_source);   // (the types of the parser: no resolve_types)
   if (app_query_kind == queryCleanup) exc_cleanup_decls (list, main_file, keys, values);   // (with the types of throw)
   Sequence <string> all;
   for (int i = 0; i < keys.size () && i < values.size (); i ++)
   {
      all.add (keys.get (i));
      all.add (values.get (i));
   }
   write_text (app_query_result, pack_texts (all));
   cm_host_exit (0);
}

/* ---------------------------------------------------------------------- */

/* the copy of the parent for one source starts here, in the middle of the text of the driver */
static void child_start (CmmCompiler * p, int k)
{
   app_role = roleChild;
   app_source = k;
   string inp = app_sources.get (k);
   app_out_base = app_dir + "/" + app_base_name (inp);
   if (! cm_host_redirect ((app_out_base + ".log").c_str (), 0))
   {
      app_note ("cmm --dcl: cannot write " + app_out_base + ".log");
      cm_host_exit (1);
   }
   cmm_app_capture = false;
   cmm_app_scan = false;
   cmm_app_cur_unit = 0;
   app_marks = nullptr;
   app_marks_size = 0;
   marks_room (app_units.size () + 1);
   cmm_lib_main = inp;
   cmm_lib_file_reset ();
   cmm_lib_uses = app_out_base + ".uses";
   remove ((app_out_base + ".o").c_str ());
   remove ((app_out_base + ".marks").c_str ());
   cmm_time (nullptr);
   if (setjmp (app_query_jump) == 0)
   {
      AppTplParser first;
      bool rewritten = false;
      string text = cmm_source_text (&first, inp, false, rewritten);
      if (rewritten)
      {
         // the text after the passes: read from a file, with the name and the lines of the source
         string name = app_out_base + ".text.cc";
         write_text (name, "#line 1 \"" + inp + "\"\n" + text);
         p->include (name);
      }
      else p->include (inp);
   }
   else p->include (app_query_text);   // (the copy made by app_query)
}

/* the parent: the copies that run (--dcl-jobs N: at most N at a time) */
int cmm_app_jobs = 1;
static Sequence <int> run_pids;
static Sequence <int> run_sources;
static Sequence <double> run_starts;

static void unit_done (int k, int code, double t0);

static void unit_wait ()
{
   int code = 0;
   int pid = cm_host_wait_any (& code);
   if (pid < 0) { run_pids.clear (); run_sources.clear (); run_starts.clear (); return; }
   Sequence <int> pids;
   Sequence <int> sources;
   Sequence <double> starts;
   int k = -1;
   double t0 = 0;
   for (int i = 0; i < run_pids.size (); i ++)
   {
      if (run_pids.get (i) == pid) { k = run_sources.get (i); t0 = run_starts.get (i); continue; }
      pids.add (run_pids.get (i));
      sources.add (run_sources.get (i));
      starts.add (run_starts.get (i));
   }
   run_pids = pids;
   run_sources = sources;
   run_starts = starts;
   if (k >= 0) unit_done (k, code, t0);
}

/* the parent: one source is compiled by a copy */
static int app_names_compacted = 0;

static void unit_run (CmmCompiler * p, int k)
{
   while (run_pids.size () >= cmm_app_jobs && run_pids.size () > 0) unit_wait ();
   app_names_compacted = p->lazy_names_compact (app_names_compacted);   // (once for all the copies)
   parser_lower_shared ();   // (cmm-passes.cc: what the headers gave to the lowering, once for all the copies)
   double t0 = cm_host_now ();
   int pid = cm_host_fork ();
   if (pid < 0) error ("cmm --dcl: no new process");
   if (pid == 0)
   {
      run_pids.clear ();
      child_start (p, k);
      return;
   }
   run_pids.add (pid);
   run_sources.add (k);
   run_starts.add (t0);
   if (cmm_app_jobs <= 1) unit_wait ();
}

static void unit_done (int k, int code, double t0)
{
   string inp = app_sources.get (k);
   string base = app_dir + "/" + app_base_name (inp);
   string text = "";
   if (code == 0)
   {
      app_results.change (k, 1);
      text = "OK";
      // the units the source used, its skipped declarations
      Sequence <string> lines;
      split_lines (read_source (base + ".marks"), lines);
      for (int i = 0; i < lines.size (); i ++)
      {
         string line = lines.get (i);
         if (line.length () > 2 && line [0] == 's' && line [1] == ' ') new_sources.store (inp, line.substr (2));
         else if (line.length () > 2 && line [0] == 'h' && line [1] == ' ')
            app_note ("  cmm --dcl: " + inp + " reads the header " + line.substr (2) + " by itself (not found by the scan)");
         else
         {
            int n = first_number (line);
            marks_room (app_units.size () + 1);
            if (n > 0 && n < app_marks_size) app_marks [n] = 1;
         }
      }
      remove ((base + ".marks").c_str ());
   }
   else if (app_dcl_mode)
   {
      app_results.change (k, 3);
      text = code == 3 ? "the declarations are not enough: again with the headers" : "not compiled with the declarations: again with the headers";
   }
   else
   {
      app_results.change (k, 2);
      string msg = "";
      Sequence <string> lines;
      split_lines (read_source (base + ".log"), lines);
      for (int i = 0; i < lines.size () && msg == ""; i ++)
         if ((int) lines.get (i).find ("error: ") >= 0) msg = lines.get (i).substr (0, 160);
      text = "FAIL: " + msg;
   }
   string name = app_base_name (inp);
   while (name.length () < 14) name = name + " ";
   string secs = LongToStr ((long) ((cm_host_now () - t0) * 10));
   if (secs.length () < 2) secs = "0" + secs;
   app_note ("  " + name + " " + text + "  (" + secs.substr (0, secs.length () - 1) + "." + secs.substr (secs.length () - 1) + " s)");
   if (app_dcl_mode)
   {
      // (the process that waits for this one reads the results of the sources from a file)
      string all = "";
      for (int i = 0; i < app_results.size (); i ++) all = all + IntToStr (app_results.get (i)) + "\n";
      write_text (app_dcl_name + ".state", all);
   }
}

/* ---------------------------------------------------------------------- */

/* the file of declarations */

static string unit_key (AppUnit * u)
{
   return recallFileName (u->file) + ":" + IntToStr (u->line) + ":" + IntToStr (u->col);
}

static void keep_unit (int n, char * keep)
{
   Sequence <int> work;
   if (keep [n]) return;
   keep [n] = 1;
   work.add (n);
   while (work.size () > 0)
   {
      AppUnit * u = app_units.get (work.last ());
      work.pop ();
      for (int i = 0; i < u->needs.size (); i ++)
      {
         int d = u->needs.get (i);
         if (! keep [d]) { keep [d] = 1; work.add (d); }
      }
   }
}

static void dcl_write (CmmCompiler * p)
{
   int count = app_units.size ();
   char * keep = (char *) malloc (count + 1);
   memset (keep, 0, count + 1);
   int marked = 0;
   int before = 0;
   for (int n = 1; n < count; n ++)
   {
      bool used = n < app_marks_size && app_marks [n];
      if (used) marked ++;
      // what the file had before stays (the sources that were not compiled now need it)
      if (! used && old_valid && old_units.contains (unit_key (app_units.get (n)))) { used = true; before ++; }
      if (used) keep_unit (n, keep);
   }
   if (cmm_sw.dbg_app)
   {
      int k = 0; long b = 0;
      for (int n = 1; n < count; n ++) if (keep [n]) { k ++; b = b + app_units.get (n)->end - app_units.get (n)->start; }
      printf ("closure of the used units: %d units, %ld KB\n", k, b / 1024);
      int kinds [4]; long sizes [4];
      for (int i = 0; i < 4; i ++) { kinds [i] = 0; sizes [i] = 0; }
      for (int n = 1; n < count; n ++) { AppUnit * u = app_units.get (n); kinds [u->kind] ++; sizes [u->kind] += u->end - u->start; }
      for (int i = 0; i < 4; i ++) printf ("kind %d: %d units, %ld KB\n", i, kinds [i], sizes [i] / 1024);
      long mb = 0;
      for (int n = 1; n < count; n ++) if (n < app_marks_size && app_marks [n]) mb = mb + app_units.get (n)->end - app_units.get (n)->start;
      printf ("used units: %ld KB\n", mb / 1024);
   }
   bool changed = true;
   while (changed)
   {
      changed = false;
      for (int n = 1; n < count; n ++)
      {
         if (keep [n]) continue;
         AppUnit * u = app_units.get (n);
         bool ok = false;
         if (u->kind == unitMember) ok = u->attach > 0 && keep [u->attach];
         else if (u->kind == unitSpec || u->kind == unitAdded)
         {
            int last = u->kind == unitSpec ? u->head : u->needs.size ();
            ok = u->kind == unitAdded || last > 0;
            for (int i = 0; i < last && ok; i ++)
               if (! keep [u->needs.get (i)]) ok = false;
         }
         if (ok) { keep_unit (n, keep); changed = true; }
      }
   }

   if (cmm_sw.dbg_app)
   {
      int kinds [4]; long sizes [4];
      for (int i = 0; i < 4; i ++) { kinds [i] = 0; sizes [i] = 0; }
      for (int n = 1; n < count; n ++) if (keep [n]) { AppUnit * u = app_units.get (n); kinds [u->kind] ++; sizes [u->kind] += u->end - u->start; }
      for (int i = 0; i < 4; i ++) printf ("kept, kind %d: %d units, %ld KB\n", i, kinds [i], sizes [i] / 1024);
   }
   string tmp = app_dcl_name + ".tmp";
   FILE * f = fopen (tmp.c_str (), "w");
   if (f == nullptr) error ("Cannot write " + tmp);
   fprintf (f, "//! cmm-dcl 1\n");
   fprintf (f, "//! Declarations of the headers used by the sources of an application (cmm --dcl, docs/app-dcl.md).\n");
   fprintf (f, "//! Written by cmm; deleted or out of date: the headers are read again.\n");
   fprintf (f, "//! options %s\n", app_signature.c_str ());
   for (int i = 0; i < app_loaded.size (); i ++)
      fprintf (f, "//! file %s %s\n", app_stamp (app_loaded.get (i)).c_str (), app_loaded.get (i).c_str ());
   // the sources: the skipped declarations of their own headers
   for (int i = 0; i < old_source_names.size (); i ++)
   {
      string name = old_source_names.get (i);
      if (old_valid && ! new_sources.contains (name)) fprintf (f, "//! source %s %s\n", old_sources.get (name).c_str (), name.c_str ());
   }
   for (int i = 0; i < app_sources.size (); i ++)
      if (new_sources.contains (app_sources.get (i)))
         fprintf (f, "//! source %s %s\n", new_sources.get (app_sources.get (i)).c_str (), app_sources.get (i).c_str ());
   int kept = 0;
   long bytes = 0;
   for (int n = 1; n < count; n ++)
      if (keep [n])
      {
         AppUnit * u = app_units.get (n);
         kept ++;
         bytes = bytes + (u->end - u->start);
         fprintf (f, "//! unit %s\n", unit_key (u).c_str ());
         if (u->skips != 0 && cmm_sw.dbg_app) printf ("unit-skips %d %s\n", u->skips, unit_key (u).c_str ());
      }
   for (int i = 0; i < old_skip_list.size (); i ++)
      if (old_valid && ! app_skip_keys.contains (old_skip_list.get (i))) fprintf (f, "//! skip %s\n", old_skip_list.get (i).c_str ());
   for (int i = 0; i < app_skip_list.size (); i ++) fprintf (f, "//! skip %s\n", app_skip_list.get (i).c_str ());
   fprintf (f, "//! end\n");

   // the declarations, with the blocks around them
   Sequence <string> open;
   for (int n = 1; n < count; n ++)
   {
      if (! keep [n]) continue;
      AppUnit * u = app_units.get (n);
      Sequence <string> want;
      split_lines (app_contexts.get (u->context), want);
      int same = 0;
      while (same < open.size () && same < want.size () && open.get (same) == want.get (same)) same ++;
      while (open.size () > same) { fprintf (f, "\n}"); open.pop (); }
      for (int i = same; i < want.size (); i ++) { fprintf (f, "\n%s", want.get (i).c_str ()); open.add (want.get (i)); }
      fprintf (f, "\n#line %d \"%s\"\n", u->line, recallFileName (u->file).c_str ());
      for (int i = 1; i < u->col; i ++) fputc (' ', f);
      fwrite (app_text + u->start, 1, u->end - u->start, f);
   }
   while (open.size () > 0) { fprintf (f, "\n}"); open.pop (); }
   fprintf (f, "\n");

   // the macros of the shared headers (after the declarations: their text has no macro left)
   int macros = 0;
   for (CondSymbol * s = p->symbols.first_symbol; s != nullptr; s = s->next)
   {
      if (! app_shared (s->fileInx) || s->local_param) continue;
      string params = "";
      if (s->with_params)
      {
         params = "(";
         for (CondParam * q = s->first_param; q != nullptr; q = q->next)
         {
            if (q->multi) params = params + (q->name == "__VA_ARGS__" ? string ("...") : q->name + "...");
            else params = params + q->name;
            if (q->next != nullptr) params = params + ",";
         }
         params = params + ")";
      }
      fprintf (f, "#line %d \"%s\"\n#define %s%s %s\n", s->linePos, recallFileName (s->fileInx).c_str (), s->name.c_str (),
               params.c_str (), s->value.c_str ());
      macros ++;
   }
   fclose (f);
   remove (app_dcl_name.c_str ());
   rename (tmp.c_str (), app_dcl_name.c_str ());
   app_note ("cmm --dcl: " + app_dcl_name + ": " + IntToStr (kept) + " of " + IntToStr (count - 1) + " declarations of " +
             IntToStr (app_loaded.size ()) + " headers (" + IntToStr (marked) + " used by the sources" +
             (before > 0 ? ", " + IntToStr (before) + " kept from the last file" : string ("")) + "), " +
             LongToStr (bytes / 1024) + " of " + IntToStr (app_text_len / 1024) + " KB, " + IntToStr (macros) + " macros");
   free (keep);
}

/* the lines //! of a file of declarations: is it usable, what it has */
static void dcl_read_head (string name)
{
   FILE * f = fopen (name.c_str (), "r");
   if (f == nullptr) return;
   old_valid = true;
   bool head = false;
   bool ended = false;
   char * buf = (char *) malloc (65536);
   while (fgets (buf, 65536, f) != nullptr)
   {
      string line = buf;
      while (line.length () > 0 && (line [line.length () - 1] == '\n' || line [line.length () - 1] == '\r')) line = line.substr (0, line.length () - 1);
      if (line.length () < 4 || line.substr (0, 4) != "//! ") break;
      line = line.substr (4);
      if (line == "cmm-dcl 1") head = true;
      else if (line == "end") { ended = true; break; }
      else if (line.substr (0, 8) == "options ")
      {
         if (line.substr (8) != app_signature) old_valid = false;
      }
      else if (line.substr (0, 5) == "file ")
      {
         // size sum name
         int s1 = (int) line.find (' ', 5);
         int s2 = s1 > 0 ? (int) line.find (' ', s1 + 1) : -1;
         if (s2 < 0) { old_valid = false; continue; }
         string file = line.substr (s2 + 1);
         if (app_stamp (file) != line.substr (5, s2 - 5)) old_valid = false;
         if (! app_loaded_set.contains (file)) { app_loaded_set.store (file, true); app_loaded.add (file); }
      }
      else if (line.substr (0, 7) == "source ")
      {
         // count hash name
         int s1 = (int) line.find (' ', 7);
         int s2 = s1 > 0 ? (int) line.find (' ', s1 + 1) : -1;
         if (s2 < 0) continue;
         string src = line.substr (s2 + 1);
         if (! old_sources.contains (src)) old_source_names.add (src);
         old_sources.store (src, line.substr (7, s2 - 7));
      }
      else if (line.substr (0, 5) == "unit ") old_units.store (line.substr (5), true);
      else if (line.substr (0, 5) == "skip ")
      {
         if (! old_skip_keys.contains (line.substr (5))) old_skip_list.add (line.substr (5));
         old_skip_keys.store (line.substr (5), true);
      }
   }
   free (buf);
   fclose (f);
   if (! head || ! ended) old_valid = false;
}

/* ---------------------------------------------------------------------- */

/* the steps of the text of the driver */

static void scan_begin (CmmCompiler * p, int k)
{
   cmm_app_scan = true;
   scan_symbol = p->symbols.last_symbol;
   scan_includes = incl_from_files.size ();
   p->include (app_sources.get (k));
}

/* the source was read for its headers: the macros of the program are forgotten */
static void scan_end (CmmCompiler * p)
{
   if (! cmm_app_scan) return;
   cmm_app_scan = false;
   Sequence <string> names;
   for (CondSymbol * s = scan_symbol != nullptr ? scan_symbol->next : p->symbols.first_symbol; s != nullptr; s = s->next)
      if (! app_shared (s->fileInx)) names.add (s->name);
   for (int i = 0; i < names.size (); i ++) p->symbols.undefineSymbol (names.get (i));
   while (incl_from_files.size () > scan_includes) { incl_from_files.pop (); incl_to_files.pop (); }
}

static void parent_end (CmmCompiler * p)
{
   app_done = true;
   while (run_pids.size () > 0) unit_wait ();
   int failed = 0;
   int again = 0;
   for (int i = 0; i < app_results.size (); i ++)
   {
      if (app_results.get (i) == 2) failed ++;
      if (app_results.get (i) == 3) again ++;
   }
   if (! app_dcl_mode) dcl_write (p);
   if (cmm_sw.time)
      app_note ("time cmm --dcl " + LongToStr ((long) ((cm_host_now () - app_start) * 1000)) + " ms");
   if (again > 0) cm_host_exit (4);
   cm_host_exit (failed > 0 ? 1 : 0);
}

void cmm_app_pragma (CmmCompiler * p, string word, int number)
{
   if (app_role != roleParent || app_done) return;   // (a copy reads the rest of the text: only its ; )
   int k = number - 1;
   if (word == "dcl")
   {
      app_base = false;
      p->include (app_dcl_name);
   }
   else if (word == "scan" && k >= 0 && k < app_sources.size ())
   {
      app_base = false;
      cmm_app_capture = true;
      scan_begin (p, k);
   }
   else if (word == "unit" && k >= 0 && k < app_sources.size ())
   {
      scan_end (p);
      if (app_dcl_mode && app_dcl_bad != "")
      {
         app_note ("cmm --dcl: " + app_dcl_name + " is not complete (the declaration at " + app_dcl_bad +
                   " is read only with a declaration that is not in the file): the headers are read");
         cm_host_exit (5);
      }
      unit_run (p, k);
   }
   else if (word == "end") parent_end (p);
}

/* ---------------------------------------------------------------------- */

string cmm_app_source ()
{
   return app_source >= 0 ? app_sources.get (app_source) : string ("");
}

string cmm_app_output (string ext)
{
   return app_out_base + ext;
}

/* the end of the process of one source: what it used, for the parent */
void cmm_app_finish (int err_code)
{
   if (! cmm_app_on) return;
   if (app_role == roleQuery) cm_host_exit (err_code != 0 ? 1 : 0);
   if (app_role == roleParent)
   {
      if (err_code == 0) return;
      app_note ("cmm --dcl: error while the " + string (app_dcl_mode ? "declarations" : "headers") + " were read: " + last_error_msg +
                " (" + app_dcl_name + (app_dcl_mode ? ".read.log)" : ".log)"));
      cm_host_exit (app_dcl_mode ? 5 : err_code);   // (an error of the headers or of the driver)
   }
   if (cmm_sw.dbg_app)
      for (int i = 0; i < 3; i ++) printf ("used units, phase %d: %d units, %ld KB\n", i, app_mark_count [i], app_mark_bytes [i] / 1024);
   string sig = IntToStr (app_skip_count) + " " + LongToStr (app_skip_hash);
   string inp = app_sources.get (app_source);
   if (err_code == 0 && app_dcl_mode)
   {
      if (! old_sources.contains (inp) || old_sources.get (inp) != sig)
      {
         app_note ("cmm --dcl: other declarations of the headers of the program are skipped than with the real headers (" + sig +
                   ", before " + (old_sources.contains (inp) ? old_sources.get (inp) : string ("nothing")) + ")");
         err_code = 3;
      }
   }
   if (err_code != 0)
   {
      remove ((app_out_base + ".o").c_str ());
      cm_host_exit (err_code);
   }
   if (! app_dcl_mode)
   {
      string text = "s " + sig + "\n";
      for (int i = 0; i < app_late.size (); i ++) text = text + "h " + app_late.get (i) + "\n";
      FILE * f = fopen ((app_out_base + ".marks").c_str (), "w");
      if (f == nullptr) error ("Cannot write " + app_out_base + ".marks");
      fputs (text.c_str (), f);
      for (int n = 1; n < app_marks_size; n ++)
         if (app_marks [n]) fprintf (f, "%d\n", n);
      fclose (f);
   }
   cm_host_exit (0);
}

/* The sources are compiled, each by a copy of this process: the function returns in a copy,
   with the declarations of its source (and of everything the process read before). */
CmmDeclSect * cmm_app_parse (CmmInitCompiler * & parser, Sequence <string> & sources, string dcl_name, string out_dir,
                             Sequence <string> & incl_dirs, Sequence <string> & defines, string sys_dir,
                             string signature, bool full)
{
   cmm_app_on = true;
   app_start = cm_host_now ();
   app_dcl_name = dcl_name;
   app_dir = out_dir;
   app_sys_dir = sys_dir;
   app_signature = signature;
   for (int i = 0; i < sources.size (); i ++) { app_sources.add (sources.get (i)); app_results.add (0); }
   for (int i = 0; i < incl_dirs.size (); i ++) app_incl_dirs.add (incl_dirs.get (i));
   for (int i = 0; i < defines.size (); i ++) app_defines.add (defines.get (i));

   if (! full) dcl_read_head (dcl_name);   // (--dcl-full: nothing is kept from the file)
   if (old_valid && ! full)
   {
      // A copy of this process reads the file of declarations and compiles the sources; the
      // sources it could not compile are compiled here, with the real headers.
      remove ((dcl_name + ".state").c_str ());
      int pid = cm_host_fork ();
      if (pid < 0) error ("cmm --dcl: no new process");
      if (pid == 0) app_dcl_mode = true;
      else
      {
         int code = cm_host_wait (pid);
         Sequence <string> lines;
         split_lines (read_source (dcl_name + ".state"), lines);
         remove ((dcl_name + ".state").c_str ());
         Sequence <string> rest;
         for (int i = 0; i < app_sources.size (); i ++)
            if (i >= lines.size () || first_number (lines.get (i)) != 1) rest.add (app_sources.get (i));
         if (rest.size () == 0) cm_host_exit (0);
         if (cmm_sw.dcl_only) cm_host_exit (1);   // (tests: the logs of the sources are kept)
         app_note ("cmm --dcl: " + IntToStr (rest.size ()) + " of " + IntToStr (app_sources.size ()) + " sources with the real headers");
         app_sources.clear ();
         app_results.clear ();
         for (int i = 0; i < rest.size (); i ++) { app_sources.add (rest.get (i)); app_results.add (0); }
      }
   }
   if (! app_dcl_mode)
   {
      // the headers are read: the list of the headers of the last file is not used
      app_loaded.clear ();
      app_loaded_set.clear ();
      cmm_app_track = true;
   }

   // the text of the driver
   string text = ";\n";
   if (app_dcl_mode) text = text + "#pragma cmm_app dcl\n;\n";
   for (int i = 0; i < app_sources.size (); i ++)
   {
      if (! app_dcl_mode) text = text + "#pragma cmm_app scan " + IntToStr (i + 1) + "\n;\n";
      text = text + "#pragma cmm_app unit " + IntToStr (i + 1) + "\n;\n";
   }
   text = text + "#pragma cmm_app end\n;\n";

   // the messages of this process (the headers: skipped declarations, ...)
   if (! cm_host_redirect ((dcl_name + (app_dcl_mode ? ".read.log" : ".log")).c_str (), 1))
      error ("Cannot write " + dcl_name + ".log");
   parser = new_parser (incl_dirs, defines, sys_dir);
   app_parser = parser;
   parser->openString (text);
   parser->setFileName (cmm_app_main_name);
   parser_forced_includes (parser);   // (-include: before the shared headers)
   parser->include (plain_header (sys_dir));
   parser->include (sys_dir + "/cmm.h");
   if (cmm_imacros != "") parser->include (cmm_imacros);
   parser_operators_reset ();
   parser_overloads_reset (sys_dir);
   parser_defaults_reset ();
   parser_checks_reset ();
   parser_classes_reset ();    // the classes and globals the parser writes for nested-classes, global-inits
   parser_globals_reset ();
   parser->nextToken ();
   CmmDeclSect * decl_list = parser->parse_declaration_list ();
   if (app_role == roleQuery) app_query_answer (decl_list);
   if (app_role != roleChild) error ("cmm --dcl: the text of the driver ended in the process that reads the headers");
   app_mark_phase = 1;
   cmm_parse_finish (parser, decl_list, sys_dir, app_sources.get (app_source));
   app_mark_phase = 2;
   return decl_list;
}

CLOSE_NAMESPACE
