
/* main-cmm.cc */

// cecko: err_putln (inf.h) misto cerr - samopreklad (jako gram_main.cc)

#include "std.h"
#include "str.h"
#include "conv.h"
#include "inf.h"
// #include "ioexception.h"  /* cecko: vypusten - setjmp misto vyjimek (jako gram_main.cc) */

// #include "textio.h"
// #include "cmm_parser.hpp"
// #include "cmm_product.hpp"
#include "c2cpp.h"
#include "c2py.h"
#include "cmm-classes.h" /* tridy, prepinace (cmm_sw) */
#include "instr-asm.h" /* the generators (--pasm, --basic) */
#include "basic.h" /* cecko: interpret (--basic) */
#include "dump.h" /* cecko: --dump-decl, --dump-ast (vypisy vnitrniho stavu) */
#include "cpp-lib.h" /* --lib-symbols */
#include "cmm-front.h" /* text programu: jednotka, sablony, vyjimky (cmm_parse_source) */
// --toaru-exe: the static linker of pasm for ToaruOS (../asm/pasmlib.h, libpasm.a)
extern "C" int PasmLink (const char * out, const char * const * inputs, int count, char * msg, int msg_size);
#include "cmm-app.h"   /* cmm --dcl: several sources of an application in one run */
#include "sem-types.h" /* --check-types: semanticke typy (bod 7) */
// (the bootstrap compiler cmini has __LINE__ and __FILE__ only; --version then gives no date)
#ifndef __DATE__
#define __DATE__ "an unknown day"
#endif

OPEN_NAMESPACE

/* ---------------------------------------------------------------------- */

// global variables
string inp_name = "";
string ti_name = "";   // --instances SOUBOR.ti

/* --instances: ze souboru .ti (radky C, M, H od jednotek s --ti) zdroj SOUBOR.ti.cc - hlavicky,
   typedef pro kazdou instanci; pozadavky M do cm_ti_requests (bod 7.17 planu) */
static string ti_source (string ti)
{
   string text = read_source (ti);
   Dictionary <string, bool> seen;
   string heads = "";
   string insts = "";
   int n = 0;
   int start = 0;
   for (int k = 0; k <= (int) text.length (); k ++)
   {
      if (k < (int) text.length () && text [k] != '\n') continue;
      string line = text.substr (start, k - start);
      start = k + 1;
      if (line.length () < 3 || seen.contains (line)) continue;
      seen.store (line, true);
      string rest = line.substr (2);
      if (line [0] == 'H') heads = heads + "#include \"" + rest + "\"\n";
      else if (line [0] == 'M') cm_ti_requests.add (rest);
      else if (line [0] == 'F')
      {
         // F alias hash jednotka soubor radka sloupec argumenty... (instance funkcni sablony, bod 7.20)
         Sequence <string> f;
         int b = 0;
         for (int i = 0; i <= (int) rest.length (); i ++)
            if (i == (int) rest.length () || rest [i] == '\t') { f.add (rest.substr (b, i - b)); b = i + 1; }
         if (f.size () < 6) continue;
         // i jmeno vzoru: Holder_int::mul a Holder_double::mul maji stejne misto i alias (bod 7.29)
         string key = "F\t" + f.get (0) + "@" + f.get (3) + ":" + f.get (4) + ":" + f.get (5) + (f.size () > 6 ? "@" + f.get (6) : string (""));
         if (cm_ti_hash.contains (key))
         {
            string prev = cm_ti_hash.get (key);   // hash \t jednotka
            int p1 = (int) prev.find ('\t');
            if (prev.substr (0, p1) != f.get (1))
               error ("ODR: template instance " + f.get (0) + " differs in " + prev.substr (p1 + 1) + " and " + f.get (2) +
                      " (different template definition)");
            continue;
         }
         cm_ti_hash.store (key, f.get (1) + "\t" + f.get (2));
         cm_ti_functions.add (rest);
      }
      else if (line [0] == 'C' || line [0] == 'S')
      {
         // C alias pattern args hash unit; S alias hash unit (uplna specializace, jen kontrola ODR)
         Sequence <string> f;
         int b = 0;
         for (int i = 0; i <= (int) rest.length (); i ++)
            if (i == (int) rest.length () || rest [i] == '\t') { f.add (rest.substr (b, i - b)); b = i + 1; }
         bool spec = line [0] == 'S';
         if (f.size () < 3) continue;
         string alias = f.get (0);
         string hash = spec ? f.get (1) : (f.size () >= 5 ? f.get (3) : string ("-"));
         string unit = spec ? f.get (2) : (f.size () >= 5 ? f.get (4) : string ("?"));
         string what = (spec ? "S\t" : "C\t") + hash;
         if (cm_ti_hash.contains (alias))
         {
            string prev = cm_ti_hash.get (alias);   // druh \t hash \t jednotka
            int p2 = (int) prev.find ('\t', 2);
            if (prev.substr (0, p2) != what && hash != "-" && prev.substr (2, p2 - 2) != "-")
               error ("ODR: template instance " + alias + " differs in " + prev.substr (p2 + 1) + " and " + unit +
                      ((prev [0] == 'S') != spec ? " (explicit specialization visible in only one of them)" : " (different template definition)"));
            if (spec || prev [0] == 'C') continue;   // typedef jen jednou
         }
         cm_ti_hash.store (alias, what + "\t" + unit);
         if (spec) continue;
         n ++;
         insts = insts + "typedef " + f.get (1) + " <" + f.get (2) + " > cm_ti_" + IntToStr (n) + ";\n";
      }
   }
   cmm_ti_emit = true;
   string name = ti + ".cc";
   FILE * f = fopen (name.c_str (), "w");
   if (f == nullptr) error ("Cannot write " + name);
   string all = "/* " + name + " - instance sablon z " + ti + " (cmm --instances) */\n" + heads + insts;
   fputs (all.c_str (), f);
   fclose (f);
   return name;
}

/* ---------------------------------------------------------------------- */

/* The options of cmm: one table (docs/options-and-classes-plan.md A3 step 1,
   docs/env-options.md step 1). The help is printed from it; find_option gives the
   line of an argument and its value. What an option does is in cmm_run. */

const int opt_flag = 0;      // --name
const int opt_value = 1;     // --name VALUE, --name=VALUE; -X VALUE, -XVALUE for a capital letter
const int opt_joined = 2;    // --name=VALUE only
const int opt_optional = 3;  // --name or --name=VALUE

struct CmmOption
{
   const char * name;
   const char * alias;    // second spelling or nullptr
   int kind;
   const char * arg;      // the value in the help
   bool debug;            // printed by --help=debug only
   const char * help;     // lines divided by \n
};

static CmmOption cmm_options [] =
{
   { "--help", nullptr, opt_optional, "debug", false, "this text; --help=debug: the options for the work on the compiler" },
   { "--version", nullptr, opt_flag, nullptr, false, "the name of the compiler and the day it was built" },
   { "-c", nullptr, opt_flag, nullptr, false, "an object file (x86-64, ELF): FILE of -o, or the name of the source with .o" },
   { "-S", nullptr, opt_flag, nullptr, false, "the text of the assembler: FILE of -o, or the name of the source with .s" },
   { "-o", nullptr, opt_value, "FILE", false, "the output of -c or -S (-oFILE too); linking is not done by cmm" },
   { "--listing", nullptr, opt_value, "FILE", false, "with -c: the listing of the assembler" },
   { "-MD", nullptr, opt_flag, nullptr, false, "the files the source was read from are written as a rule of make:\nthe file of -MF, or the name of the output with .d" },
   { "-MMD", nullptr, opt_flag, nullptr, false, "the same without the headers of include beside cmm.bin and of -isystem" },
   { "-MF", nullptr, opt_value, "FILE", false, "the file of the rule" },
   { "-MT", "-MQ", opt_value, "TARGET", false, "the target of the rule (default: the output; may repeat)" },
   { "-MP", nullptr, opt_flag, nullptr, false, "an empty rule for every header (a removed header is no error of make)" },
   { "-D", nullptr, opt_value, "NAME[=VALUE]", false, "macro of the preprocessor" },
   { "-U", nullptr, opt_value, "NAME", false, "the macro is not defined (in the order of the options -D and -U)" },
   { "-I", nullptr, opt_value, "DIRECTORY", false, "directory for #include; the system headers of C-- are in include beside cmm.bin" },
   { "-iquote", nullptr, opt_value, "DIRECTORY", false, "as -I (searched for #include <...> too)" },
   { "-include", nullptr, opt_value, "FILENAME", false, "the file is read before the first line of the source (may repeat)" },
   { "-nostdinc", nullptr, opt_flag, nullptr, false, "the directory include beside cmm.bin is not searched for #include" },
   { "-x", nullptr, opt_value, "c|c++", false, "the language of the source (default: a file .c read with --lib-headers is C)" },
   { "-O..., -g..., -W..., -w, -std=..., -pipe, -pthread, -f..., -m...", nullptr, opt_flag, nullptr, false, "options of gcc: read and ignored (-v: each is named);\n-fPIC, -fpic: as --pic" },
   { "-isystem", nullptr, opt_value, "DIRECTORY", false, "directory of C++ library headers (Qt): bodies are skipped, a declaration\nthat cannot be read is skipped (summary at the end, -v: each)" },
   { "-v", "--verbose", opt_flag, nullptr, false, "library headers: every skipped declaration and every function that is not compiled,\nwith the reason" },
   { "--lib-headers", nullptr, opt_flag, nullptr, false, "every included file is a library header (the main file is a source of\nthe library itself: its headers are in the same directories)" },
   { "-imacros", nullptr, opt_value, "FILENAME", false, "file with #define lines read before the program: predefined macros of the\nhost compiler (g++ -std=c++11 -dM -E -x c++ /dev/null), for the real libstdc++" },
   { "--lib-inline", nullptr, opt_flag, nullptr, false, "with --lib-headers and --pasm: also the inline functions of the library headers (not only of\nthe headers of the program) are compiled by cmm when it can, others stay calls of the library" },
   { "--dcl", nullptr, opt_value, "FILENAME SOURCES...", false, "an application: the headers of the libraries are read once for all the sources,\nthe used declarations are kept in FILENAME for the next run (docs/app-dcl.md)" },
   { "--dcl-dir", nullptr, opt_value, "DIR", false, "... directory of the outputs X.asm, X.uses, X.log (default .)" },
   { "--dcl-jobs", nullptr, opt_value, "N", false, "... N sources are compiled at the same time (default 1)" },
   { "--dcl-full", nullptr, opt_flag, nullptr, false, "... the headers are read, FILENAME is written again" },
   { "--dcl-only", nullptr, opt_flag, nullptr, true, "... stop after the declarations are written (the logs of the sources are kept)" },
   { "--dcl-shared", nullptr, opt_value, "DIR", false, "... the headers of the program in DIR are read once too (the sources of a library)" },
   { "--lib-vtables", nullptr, opt_flag, nullptr, false, "with --lib-classes: the virtual tables too (lines V)" },
   { "--lib-uses", nullptr, opt_value, "FILENAME", false, "with --lib-headers and --pasm: what the unit needs from g++ - files, called functions\nof C++; lib-support.py makes one file of support code for g++ from the files of all\nunits (inline functions of the headers, instances of templates)" },
   { "--lib-symbols", nullptr, opt_value, "FILENAME", false, "symbols (Itanium C++ ABI) of the functions declared in the library headers:\nsymbol, name, flags (inline virtual static), header:line" },
   { "--lib-classes", nullptr, opt_value, "FILENAME", false, "layout of the classes of the library headers (Itanium C++ ABI):\nname, size, alignment, flags, bases with offsets" },
   { "--uses", nullptr, opt_value, "FILENAME", false, "only read the program (a declaration or statement that cannot be read is skipped)\nand write the declarations of the library headers (-isystem) it uses" },
   { "--ti", nullptr, opt_value, "FILENAME", false, "the instances of templates the unit needs from the headers are written to FILENAME (.ti)" },
   { "--instances", nullptr, opt_value, "FILENAME", false, "the last step: compile the instances of the file .ti" },
   { "--cpp", nullptr, opt_value, "FILENAME", false, "c2cpp.cc: the program written as C++ (no header is read)" },
   { "--c2py", nullptr, opt_value, "FILENAME", false, "c2py.cc: translation to Python (run by python3, an experiment)" },
   { "--pasm", nullptr, opt_value, "FILENAME.asm", false, "instr-pasm.cc: list of instructions for pasm (../asm/asmlist.h) => .asm, .o, .lst" },
   { "--pasm-text", nullptr, opt_flag, nullptr, true, "pasm reads the printed text of the instructions (phase 1), not the nodes;\nthe same .o and .lst are expected" },
   { "--pic", nullptr, opt_flag, nullptr, false, "an object for a shared library (global variables through the global offset table);\nimplies --far-externs" },
   { "--far-externs", nullptr, opt_flag, nullptr, false, "the address of an extern variable or function from the global offset table" },
   { "--toaru-exe", nullptr, opt_value, "FILENAME", false, "a program for ToaruOS, linked by the static linker of pasm with crt0.o, crti.o,\nlibc.a, crtn.o of --toaru-lib" },
   { "--toaru-lib", nullptr, opt_value, "DIR", false, "... the directory of the library of ToaruOS (default /lib)" },
   { "--toaru-rt", nullptr, opt_value, "FILENAME", false, "... the runtime of C-- compiled for ToaruOS (default toaru/cminirt.o beside cmm)" },
   { "--basic", nullptr, opt_flag, nullptr, false, "basic.cc: interpreter (the tree of the program), runs main" },
   { "--load", nullptr, opt_value, "LIBRARY", false, "with --basic: a shared library the program calls (may repeat)" },
   { "--qt4-connect", nullptr, opt_flag, nullptr, false, "connect with a lambda the way of Qt 4 (no QObject::connectImpl), with Qt 5 too" },
   { "-ftime-report", nullptr, opt_flag, nullptr, false, "the time of each phase of the compiler on stderr" },
   { "--import-classes", nullptr, opt_flag, nullptr, false, "imported C++ classes (Qt, g++ - declarations from the gcc plugin, .t);\ndefault: plain C-- only" },
   { "--wide-int", nullptr, opt_flag, nullptr, false, "64-bit intermediate results of int (pasm, basic; a store to int\nkeeps 4 bytes) - otherwise overflow as in C" },
   { "--lower-lifetime", nullptr, opt_flag, nullptr, false, "lower-lifetime.cc: CmmDestroyStat nodes (shown by --dump-ast)" },
   { "--list-passes", nullptr, opt_flag, nullptr, false, "names of the semantic passes (cmm_passes) and exit" },
   { "--dump-decl", nullptr, opt_optional, "uses", false, "dump.cc: tree of the declarations (=uses: also the uses of names and the bound declarations)" },
   { "--dump-ast", nullptr, opt_optional, "NAME", false, "dump.cc: general dump of the AST (properties, subitems of cmm_data.cpp);\n=NAME only a class / function (may repeat), filter dump-filter.inc" },
   { "--dump-system", nullptr, opt_flag, nullptr, false, "dump.cc: also the declarations of the built-in headers (include beside cmm.bin)" },
   { "--dump-program", nullptr, opt_flag, nullptr, false, "dump.cc: only the program, without the library headers (-isystem, --lib-headers) and lib beside cmm.bin" },
   { "--dump-lowered", nullptr, opt_value, "FILENAME", false, "dump.cc: program before the backends (after the passes and lowering) as C--" },
   { "--dump-out", nullptr, opt_value, "FILENAME", false, "dump.cc: the dump goes to the file (default: standard output)" },
   { "--check-lowering", nullptr, opt_flag, nullptr, true, "count the functions the lowering left as they were" },
   { "--check-types", nullptr, opt_flag, nullptr, true, "compare the types of the parser with resolve_types (sem-types.cc)" },
   { "--dump-tpl-first", nullptr, opt_value, "FILENAME", true, "the text of the first pass of the templates" },
   { "--list-symbols", nullptr, opt_value, "PREFIX", true, "the symbols of the linked libraries (--load) whose demangled name\nstarts with PREFIX; no input file" },
   { "--dump-tpl-text", nullptr, opt_flag, nullptr, true, "the source after the rewriting of its text, on the standard output" },
   { "-fno-lazy-bodies", nullptr, opt_flag, nullptr, true, "every body of an instance of a class template is read at once" },
   { "-fno-lazy-members", nullptr, opt_flag, nullptr, true, "library headers: every member of an instance at once" },
   { "-fno-lib-values", nullptr, opt_flag, nullptr, true, "library headers: the default values of members are not read after the class" },
   { "-fno-array-arg", nullptr, opt_flag, nullptr, true, "library headers: an array argument is not taken as a pointer to its first element" },
   { "-fno-guard-skip", nullptr, opt_flag, nullptr, true, "a header whose guard is defined is opened and read again (utils/envio.cc)" },
   { "-fno-one-class", nullptr, opt_flag, nullptr, true, "with --lib-headers: a class of the compiled source of C++ is lowered as a class of C-- (the way\nbefore 2026-12-27), not coded as a class of a header" },
   { "-fone-class", nullptr, opt_flag, nullptr, true, "with --lib-headers and --pasm: a class of the compiled source is a class of C++ as one of a\nlibrary header (an experiment, docs/options-and-classes-plan.md B5)" },
   { "-fno-abi-layout", nullptr, opt_flag, nullptr, true, "the classes of the source keep the layout of C-- (base, vptr, members with natural alignment)\nalso in the outputs that place the members themselves (--pasm, --basic)" },
   { "-fno-foreign-symbols", nullptr, opt_flag, nullptr, false, "--basic: the members of a class declared only by its name are not looked for\namong the symbols of the linked libraries" },
   { "-fno-stream-lowering", nullptr, opt_flag, nullptr, true, "the body of a function is lowered at its close, not statement by statement while it is read" },
   { "--debug", nullptr, opt_joined, "NAME[,NAME...]", true, "traces on stderr: lambda, lambda-text, app, tpl-text, tpl-call, typeinfo,\noverload, hooks, layout" },
   { nullptr, nullptr, opt_flag, nullptr, false, nullptr }   // the end
};

/* the line of the table for the argument txt, or -1; has_val: the value was in the argument */
static int find_option (string txt, string & val, bool & has_val)
{
   val = "";
   has_val = false;
   for (int k = 0; cmm_options [k].name != nullptr; k ++)
   {
      CmmOption * o = & cmm_options [k];
      if (txt == o->name || (o->alias != nullptr && txt == o->alias)) return k;
   }
   int eq = (int) txt.find ('=');
   if (eq > 0)
   {
      string head = txt.substr (0, eq);
      for (int k = 0; cmm_options [k].name != nullptr; k ++)
      {
         CmmOption * o = & cmm_options [k];
         if (o->kind != opt_flag && head.length () > 2 && (head == o->name || (o->alias != nullptr && head == o->alias)))
         {
            val = txt.substr (eq + 1);
            has_val = true;
            return k;
         }
      }
   }
   if (txt.length () > 2 && ((txt [1] >= 'A' && txt [1] <= 'Z') || txt [1] == 'o'))   // -DNAME, -Idir, -oFILE
   {
      string head = txt.substr (0, 2);
      for (int k = 0; cmm_options [k].name != nullptr; k ++)
         if (cmm_options [k].kind == opt_value && head == cmm_options [k].name)
         {
            val = txt.substr (2);
            has_val = true;
            return k;
         }
   }
   return -1;
}

/* an option of gcc that cmm reads and ignores, so that the command of a Makefile written for
   gcc does not fail: optimization, debugging information, warnings, the standard, and the
   -f... and -m... that are not in the table */
static bool gcc_ignored_option (string txt)
{
   if (txt.length () < 2 || txt [0] != '-') return false;
   if (txt == "-w" || txt == "-pipe" || txt == "-pthread" || txt == "-ansi" || txt == "-rdynamic") return true;
   if (txt.substr (0, 5) == "-std=" || txt.substr (0, 9) == "-pedantic") return true;
   char c = txt [1];
   return c == 'O' || c == 'g' || c == 'W' || c == 'f' || c == 'm';
}

/* -MD, -MMD, -MF, -MT, -MP: the files that were read (the table of the file names of the
   reader, utils/textio.cc) as a rule of make - the target, the source, the headers. Only the
   names that are files (the table holds also the names of the texts made by the compiler).
   user_only (-MMD): without the headers of the compiler (sys_dir) and of the directories -isystem */
static void write_dependencies (string dep_file, string targets, string output, string source,
                                bool user_only, bool phony, string sys_dir)
{
   if (output == "")
   {
      // (no -c or -S: the name of the source with .o, as gcc -M does)
      output = source;
      string::size_type slash = output.rfind ('/');
      if (slash != string::npos) output = output.substr (slash + 1);
      string::size_type dot = output.rfind ('.');
      if (dot != string::npos && dot > 0) output = output.substr (0, dot);
      output = output + ".o";
   }
   if (dep_file == "")
   {
      string::size_type dot = output.rfind ('.');
      string::size_type slash = output.rfind ('/');
      bool suffix = dot != string::npos && dot > 0 && (slash == string::npos || dot > slash + 1);
      dep_file = (suffix ? output.substr (0, dot) : output) + ".d";
   }
   if (targets == "") targets = output;
   Sequence <string> files;
   Dictionary <string, bool> seen;
   seen.store (source, true);
   for (int i = 1; i <= fileNameCount (); i ++)
   {
      string name = recallFileName (i);
      if (name == "" || seen.contains (name)) continue;
      seen.store (name, true);
      if (user_only)
      {
         // (the directories include and lib beside cmm.bin: sys_dir ends with include/)
         string lib_dir = sys_dir.length () > 8 ? sys_dir.substr (0, sys_dir.length () - 8) + "lib/" : string ("lib/");
         bool system = name.substr (0, sys_dir.length ()) == sys_dir || name.substr (0, lib_dir.length ()) == lib_dir;
         for (int k = 0; k < cmm_lib_user_dirs && k < cmm_lib_dirs.size (); k ++)
            if (name.substr (0, cmm_lib_dirs.get (k).length ()) == cmm_lib_dirs.get (k)) system = true;
         if (system) continue;
      }
      FILE * t = fopen (name.c_str (), "r");
      if (t == nullptr) continue;
      fclose (t);
      files.add (name);
   }
   FILE * f = fopen (dep_file.c_str (), "w");
   if (f == nullptr) error ("Cannot write " + dep_file);
   fprintf (f, "%s: %s", targets.c_str (), source.c_str ());
   for (int i = 0; i < files.size (); i ++) fprintf (f, " \\\n %s", files.get (i).c_str ());
   fprintf (f, "\n");
   if (phony)
      for (int i = 0; i < files.size (); i ++) fprintf (f, "%s:\n", files.get (i).c_str ());
   fclose (f);
}

static void usage (FILE * f, bool debug)
{
   fprintf (f, "Usage: %s [options]... input-file\n\n%s\n", get_prog_name ().c_str (), debug ? "Options for the work on the compiler:" : "Options:");
   for (int k = 0; cmm_options [k].name != nullptr; k ++)
   {
      CmmOption * o = & cmm_options [k];
      if (o->debug != debug) continue;
      string head = "  " + string (o->name);
      if (o->alias != nullptr) head = head + ", " + o->alias;
      if (o->kind == opt_value) head = head + " " + o->arg;
      if (o->kind == opt_joined) head = head + "=" + o->arg;
      if (o->kind == opt_optional) head = head + "[=" + o->arg + "]";
      string text = o->help;
      while (true)
      {
         int nl = (int) text.find ('\n');
         string line = nl < 0 ? text : text.substr (0, nl);
         if ((int) head.length () > 28) { fprintf (f, "%s\n", head.c_str ()); head = ""; }
         fprintf (f, "%-30s%s\n", head.c_str (), line.c_str ());
         head = "";
         if (nl < 0) break;
         text = text.substr (nl + 1);
      }
   }
   fprintf (f, "\n");
}

/* ---------------------------------------------------------------------- */

static string next_option (int & i, // current argument index
                           int argc, // totat number of arguments
                           char ** argv, // list of arguments
                           bool inl = false) // extract value from current argument
{
   string result = "";
   string inp = argv [i];

   if (inl)
   {
      // read text from this argument
      result = inp.substr (2); // skip two characters
   }
   else
   {
      bool ok = false;
      string txt = "";

      // read text from next argument
      if (i+1 < argc)
      {
         i ++;
         txt = argv [i];
         ok = (txt == "" || txt [0] != '-');
      }

      if (ok)
      {
         result = txt;
      }
      else
      {
         error ("Missing argument for " + inp + " option");
      }
   }

   return result;
}

/* ---------------------------------------------------------------------- */


CLOSE_NAMESPACE

USING_NAMESPACE

/* vlastni beh prekladace (main ho spusti ve vlakne s velkym zasobnikem) */
static int cmm_run (int argc, char * argv [])
{
   int err_code = 0;

   set_prog_name ("cmm");

   set_error_handlers ();

   enable_debug_messages ();
   enable_warnings ();

   enable_error_trace ();
   enable_abort_trace ();

   // misto try / catch: chyba (raise_error v inf.cc) skoci sem pres longjmp
   error_jump_ready = true;
   if (setjmp (error_jump) == 0)
   {
      if (argc == 1)
      {
         usage (stderr, false);
         error_jump_ready = false;
         return 1; // !?
      }

      // CmmProduct cmm;
      ToCpp cmm;

      string cpp_name;      // --cpp
      bool gcc_c = false;       // -c
      bool gcc_s = false;       // -S
      string out_name;          // -o FILE
      string listing_name;      // --listing FILE
      string gcc_asm, gcc_obj;  // the outputs of -c, -S (pasm_compile_files)
      bool dep_all = false;     // -MD
      bool dep_user = false;    // -MMD
      bool dep_phony = false;   // -MP
      string dep_file;          // -MF FILE
      string dep_targets;       // -MT TARGET ...
      string gcc_output;        // the name of the output of -c, -S (the default target)
      string pasm_name;
      string dcl_name = "";              // --dcl FILE (cmm-app.cc)
      string dcl_dir = ".";
      bool dcl_full = false;
      Sequence <string> app_sources;
      string py_name;
      string lowered_name;  // --dump-lowered
      string uses_name;     // --uses
      string toaru_exe;           // --toaru-exe
      string toaru_lib = "/lib";  // --toaru-lib
      string toaru_rt;            // --toaru-rt
      bool lib_headers = false;   // --lib-headers
      string lib_symbols_name;   // --lib-symbols
      string lib_classes_name;   // --lib-classes
      Sequence <string> incl_dirs;
      Sequence <string> defines;
      bool basic = false;
      DumpOptions dump;
      bool want_list_passes = false;
      bool want_lower_lifetime = false;   // --lower-lifetime: CmmDestroyStat nodes (step 2a, dump only)

      Sequence <string> ignored_options;
      for (int i = 1; i < argc; i++)
      {
         string txt = argv [i];
         string opt = "";      // the name of the option in cmm_options
         string val = "";      // its value
         bool has_val = false; // the value was written in the same argument
         if (txt.length () > 1 && txt [0] == '-')
         {
            int oi = find_option (txt, val, has_val);
            if (oi < 0 && gcc_ignored_option (txt))
            {
               // an option of gcc with no meaning here (a Makefile of another project): -fPIC is --pic
               if (txt == "-fPIC" || txt == "-fpic") { cmm_pic = true; cmm_far_externs = true; }
               else ignored_options.add (txt);
               continue;
            }
            if (oi < 0) error ("Unknown option " + txt);
            opt = cmm_options [oi].name;
            int kind = cmm_options [oi].kind;
            if (kind == opt_flag && has_val) error ("Option " + opt + " has no value");
            if (kind == opt_joined && ! has_val) error ("Missing value: " + opt + "=" + cmm_options [oi].arg);
            if (kind == opt_value && ! has_val) val = next_option (i, argc, argv);
         }

         if (opt == "--help")
         {
            if (has_val && val != "debug") error ("Unknown value: --help=" + val);
            usage (stdout, has_val);
            error_jump_ready = false;
            return 0;
         }

         else if (opt == "--version")
         {
            printf ("cmm (C-- and C++ compiler), built %s\n", __DATE__);
            error_jump_ready = false;
            return 0;
         }

         else if (opt == "--cpp")
            cpp_name = val;
         else if (opt == "-c")
            gcc_c = true;
         else if (opt == "-S")
            gcc_s = true;
         else if (opt == "-o")
         {
            if (out_name != "") error ("Output file name already defined");
            out_name = val;
         }
         else if (opt == "--listing")
            listing_name = val;
         else if (opt == "-MD")
            dep_all = true;
         else if (opt == "-MMD")
            dep_user = true;
         else if (opt == "-MP")
            dep_phony = true;
         else if (opt == "-MF")
            dep_file = val;
         else if (opt == "-MT")
            dep_targets = dep_targets == "" ? val : dep_targets + " " + val;

         else if (opt == "-I" || opt == "-iquote")
            incl_dirs.add (val);
         else if (opt == "-include")
            cmm_sw.includes.add (val);
         else if (opt == "-x")
         {
            if (val != "c" && val != "c++") error ("Unknown language: -x " + val);
            cmm_sw.lang = val;
         }
         else if (opt == "-nostdinc")
            cmm_sw.nostdinc = true;
         else if (opt == "-U")
            defines.add ("-U" + val);   // (in the list of -D: the order of the options decides)

         else if (opt == "-isystem")
         {
            // library headers (Qt): read tolerantly (comp.cc lib_parse), also an include directory
            string dir = val;
            if (dir.length () > 0 && dir [dir.length () - 1] != '/') dir = dir + "/";
            cmm_lib_dirs.add (dir);
            cmm_lib_user_dirs ++;
            cmm_import_classes = true;   // the classes of the library headers are C++ classes
         }

         else if (opt == "-v")
            cmm_sw.verbose = true;
         else if (opt == "-ftime-report")
            cmm_sw.time = true;
         else if (opt == "--load")
            cmm_sw.load = cmm_sw.load == "" ? val : cmm_sw.load + ":" + val;
         else if (opt == "--pasm-text")
            cmm_sw.pasm_text = true;
         else if (opt == "--qt4-connect")
            cmm_sw.qt4_connect = true;
         else if (opt == "--lib-vtables")
            cmm_sw.lib_vtables = true;
         else if (opt == "--dcl-only")
            cmm_sw.dcl_only = true;

         else if (opt == "--check-lowering")
            cmm_sw.check_lowering = true;
         else if (opt == "--check-types")
            cmm_sw.check_types = true;
         else if (opt == "--dump-tpl-first")
            cmm_sw.tpl_first = val;
         else if (opt == "--list-symbols")
            cmm_sw.list_symbols = val;
         else if (opt == "--dump-tpl-text")
            cmm_sw.tpl_text = true;
         else if (opt == "-fno-lazy-bodies")
            cmm_sw.no_lazy_bodies = true;
         else if (opt == "-fno-lazy-members")
            cmm_sw.no_lazy_members = true;
         else if (opt == "-fno-lib-values")
            cmm_sw.no_lib_values = true;
         else if (opt == "-fno-array-arg")
            cmm_sw.no_array_arg = true;
         else if (opt == "-fno-stream-lowering")
            cmm_sw.no_stream_lowering = true;
         else if (opt == "-fno-foreign-symbols")
            cmm_sw.no_foreign_symbols = true;
         else if (opt == "-fno-guard-skip")
            guard_skip = false;
         else if (opt == "--debug")
         {
            string rest = val + ",";
            while (rest != "")
            {
               int comma = (int) rest.find (',');
               string name = rest.substr (0, comma);
               rest = rest.substr (comma + 1);
               if (name == "lambda") cmm_sw.dbg_lambda = true;
               else if (name == "lambda-text") cmm_sw.dbg_lambda_text = true;
               else if (name == "app") cmm_sw.dbg_app = true;
               else if (name == "tpl-text") cmm_sw.dbg_tpl_text = true;
               else if (name == "tpl-call") cmm_sw.dbg_tpl_call = true;
               else if (name == "typeinfo") cmm_sw.dbg_typeinfo = true;
               else if (name == "layout") cmm_sw.dbg_layout = true;
               else if (name == "overload") cmm_sw.dbg_overload = true;
               else if (name == "hooks") cmm_sw.dbg_hooks = true;
               else error ("Unknown name: --debug=" + name + " (--help=debug)");
            }
         }

         else if (opt == "--lib-headers")
            lib_headers = true;

         else if (opt == "-imacros")
            cmm_imacros = val;   // macros of the host compiler (real libstdc++)

         else if (opt == "--pic")
         {
            // an object for a shared library: also the global variables this unit defines are read
            // and written through the global offset table (a program linked before has its own
            // copy of optind, environ - R_X86_64_COPY), a weak function is called by its symbol
            cmm_pic = true;
            cmm_far_externs = true;
         }

         else if (opt == "--far-externs")
            cmm_far_externs = true;   // (a module of the kernel of ToaruOS: R_X86_64_GOTPCREL, not PC32)

         else if (opt == "--lib-inline")
            cmm_lib_inline_all = true;

         else if (opt == "--lib-uses")
            cmm_lib_uses = val;
         else if (opt == "--dcl")
            dcl_name = val;   // an application: several sources, used declarations of the headers
         else if (opt == "--dcl-dir")
            dcl_dir = val;    // ... directory of X.asm, X.uses, X.log of the sources
         else if (opt == "--dcl-jobs")
            cmm_app_jobs = atoi (val.c_str ());   // ... sources compiled at the same time
         else if (opt == "--dcl-shared")
            cmm_app_shared_dirs.add (val);   // ... headers of the program that are shared too
         else if (opt == "--dcl-full")
            dcl_full = true;                          // ... the headers are read (the file is written again)

         else if (opt == "--lib-symbols")
            lib_symbols_name = val;

         else if (opt == "--lib-classes")
            lib_classes_name = val;

         else if (opt == "--uses")
         {
            // only read the sources (tolerantly), write the used library declarations
            uses_name = val;
            cmm_tolerant = true;
         }

         else if (opt == "-D")
            defines.add (val);   // -D JMENO nebo -D JMENO=hodnota

         else if (opt == "--c2py")
            py_name = val;

         else if (opt == "--pasm")
            pasm_name = val;

         // --toaru-exe OUT: a source of C compiled for ToaruOS and linked by the static linker
         // of pasm (PasmLink) with crt0.o, crti.o, libc.a, crtn.o of --toaru-lib DIR (/lib)
         else if (opt == "--toaru-exe")
            toaru_exe = val;

         else if (opt == "--toaru-lib")
            toaru_lib = val;

         // --toaru-rt FILE: the runtime of C-- (cminirt.o compiled for ToaruOS), linked to a
         // program that is not a source of C (default: toaru/cminirt.o beside cmm)
         else if (opt == "--toaru-rt")
            toaru_rt = val;

         else if (opt == "--lower-lifetime")
            want_lower_lifetime = true;

         else if (opt == "--list-passes")
            want_list_passes = true;   // print the names of the semantic passes and exit

         else if (opt == "--dump-decl")
         {
            dump.decl = true;
            if (has_val && val != "uses") error ("Unknown value: --dump-decl=" + val);
            if (has_val) dump.uses = true;
         }

         else if (opt == "--dump-ast")
         {
            dump.ast = true;
            if (has_val) dump.names.add (val);   // may repeat: several names
         }

         else if (opt == "--dump-system")
            dump.system = true;

         else if (opt == "--dump-program")
            dump.program = true;

         else if (opt == "--dump-lowered")
            lowered_name = val;
         else if (opt == "--dump-out")
            dump.out_name = val;

         else if (opt == "--ti")
            cmm_ti_file = val;   // instance sablon z hlavicek do souboru .ti (bod 7.17)
         else if (opt == "--instances")
            ti_name = val;       // zaverecny krok: instance ze souboru .ti
         else if (opt == "--import-classes")
            cmm_import_classes = true;   // importovane tridy C++ (deklarace z pluginu gcc)
         else if (opt == "--wide-int")
            cmm_wide_int = true;   // mezivysledky int 64bitove (nasm, pasm, asm64, asmjit, basic)
         else if (opt == "--basic")
            basic = true;

         else if (opt == "-fno-abi-layout")
            cmm_sw.no_abi_layout = true;
         else if (opt == "-fone-class")
            cmm_sw.one_class = true;
         else if (opt == "-fno-one-class")
            cmm_sw.no_one_class = true;


         else
         {
            if (opt != "")
               error ("Option " + opt + " is in the table (cmm_options) and has no code");
            if (inp_name != "" && dcl_name == "")
               error ("Input file name already defined");
            inp_name = txt;
            app_sources.add (txt);   // (--dcl: before the sources)
         }
      }

      if (cmm_sw.verbose)
         for (int k = 0; k < ignored_options.size (); k ++)
            fprintf (stderr, "cmm: the option %s is ignored\n", ignored_options.get (k).c_str ());

      if (want_list_passes)
      {
         list_semantic_passes ();
         return 0;
      }

      if (ti_name != "") inp_name = ti_source (ti_name);   // --instances: zdroj z hlavicek a instanci

      // -c, -S, -o in the style of gcc: one output, with the name given or made from the source
      // (in the current directory, as gcc does)
      if (gcc_c || gcc_s || out_name != "" || listing_name != "")
      {
         if (gcc_c && gcc_s) error ("-c and -S: only one of them");
         if (! gcc_c && ! gcc_s) error (out_name != "" ? "-o " + out_name + ": linking is not done by cmm (-c or -S is needed)" :
                                                         string ("--listing: -c or -S is needed"));
         if (pasm_name != "" || dcl_name != "") error ("-c, -S: not with --pasm or --dcl");
         if (listing_name != "" && ! gcc_c) error ("--listing: only with -c");
         string name = out_name;
         if (name == "")
         {
            name = inp_name;
            string::size_type slash = name.rfind ('/');
            if (slash != string::npos) name = name.substr (slash + 1);
            string::size_type dot = name.rfind ('.');
            if (dot != string::npos && dot > 0) name = name.substr (0, dot);
            name = name + (gcc_c ? ".o" : ".s");
         }
         gcc_output = name;
         if (gcc_c) gcc_obj = name; else gcc_asm = name;
         pasm_name = name;   // (the generator of x86-64 is chosen; the names are gcc_obj, gcc_asm)
      }
      bool toaru_c = false;       // --toaru-exe: the source is a source of C
      if (toaru_exe != "")
      {
         toaru_c = inp_name.length () > 2 && inp_name.substr (inp_name.length () - 2) == ".c";
         if (toaru_c) lib_headers = true;   // (another source is C--: its own headers, the runtime cminirt)
         if (pasm_name == "") pasm_name = toaru_exe + ".asm";
      }
      // --basic with directories of library headers: the header named as a class is read when
      // the program names the class (comp-foreign.cc), so the classes are those of the headers
      if (basic && cmm_lib_user_dirs > 0 && ! cmm_sw.no_foreign_symbols) lib_headers = true;
      if (lib_headers)
      {
         // every included file is a library header (the source of a library is compiled)
         cmm_lib_main = dcl_name != "" ? cmm_app_main_name : inp_name;
         // the alternative tokens of C++ (if (a >= 1 and a <= n)): keywords there, names in C--
         // and in C (a source of C: BINOPTRIO (or) of Kuroko)
         bool c_main = cmm_c_source ();
         if (! c_main) {
         defines.add ("and=&&"); defines.add ("or=||"); defines.add ("not=!"); defines.add ("not_eq=!=");
         defines.add ("bitand=&"); defines.add ("bitor=|"); defines.add ("xor=^"); defines.add ("compl=~");
         defines.add ("and_eq=&="); defines.add ("or_eq=|="); defines.add ("xor_eq=^=");
         }
         if (cmm_lib_dirs.size () == 0) cmm_lib_dirs.add ("//");   // (library mode on; no directory matches)
         cmm_import_classes = true;
      }
      if (cmm_sw.list_symbols != "")
      {
         foreign_symbols_print (cmm_sw.list_symbols);
         error_jump_ready = false;
         return 0;
      }
      if (inp_name == "") error ("Missing input file name");
      // the interpreter: a member of a class declared only by its name comes from the linked symbols
      cmm_sw.foreign_symbols = basic && ! cmm_sw.no_foreign_symbols;
      // B2: the layout of the Itanium C++ ABI for the classes of the source, where the generator
      // places the members itself 
      cmm_sw.abi_layout = (basic || pasm_name != "") &&
                          cpp_name == "" && py_name == "" && ! cmm_sw.no_abi_layout;
      // (bit fields: these generators read and write them as bits)
      cmm_sw.abi_bits = cmm_sw.abi_layout;
      // B5 of docs/options-and-classes-plan.md: with --lib-headers a class of a compiled source of
      // C++ is a class of C++ as one of a header - the default for the generators of machine
      // code (--pasm); a source of C keeps its structures as they were
      if (lib_headers && (pasm_name != "" || dcl_name != "") && ! cmm_c_source ()) cmm_sw.one_class = true;
      if (cmm_sw.no_one_class) cmm_sw.one_class = false;

      // (the generators of assembler make such a variable in the place of the result, nrvo_decl)
      cmm_sw.named_cpp_return = lib_headers && (dcl_name != "" || pasm_name != "");

      bool instr = dcl_name != "" || pasm_name != "" || basic || py_name != "" || dump.any () || lowered_name != ""
                   || uses_name != "" || lib_symbols_name != "" || lib_classes_name != "";
      if (want_lower_lifetime && ! dump.any ())
         error ("--lower-lifetime is only for --dump-ast / --dump-decl (step 2a: no backend reads CmmDestroyStat yet)");
      if (instr)
      {
         // nahradni hlavicky C-- (adresar include vedle cmm.bin) - systemove
         string self = argv [0];
         #ifdef _WIN32
            // cecko (win/build.ps1): na Windows obsahuje argv[0] backslash
            string::size_type slash = self.find_last_of ("/\\");
         #else
            string::size_type slash = self.rfind ('/');
         #endif
         string sys_dir = (slash == string::npos ? string (".") : self.substr (0, slash)) + "/include";

         // text programu (jednotka, sablony, for ( : ), vyjimky) a parser
         // (cmm-front.cc, totez qview)
         cmm_sys_include = sys_dir + "/";
         CmmInitCompiler * parser = nullptr;
         CmmDeclSect * decl_list = nullptr;
         cmm_check_imported = true;   // jen jasny C-- (parser_check_imported)
         // the lowering of each function when the parser closes its body (cmm-passes.cc,
         // docs/single-pass.md S2 - S3), with the options of run_lowering below (--dcl: pasm);
         // not for --uses (no lowering at all)
         if (uses_name == "")
         {
            bool early_lifetime_ok = basic || pasm_name != "" || dcl_name != "" || lowered_name != "";
            lowering_in_parser (early_lifetime_ok, want_lower_lifetime || early_lifetime_ok, early_lifetime_ok,
                                py_name != "" || dump.any () || lowered_name != "");
         }
         if (dcl_name != "")
         {
            // an application (cmm-app.cc): this process reads the headers, a copy of it is made
            // for every source - the call returns in the copies, the code below is run for one source
            if (! lib_headers || pasm_name != "") error ("--dcl: with --lib-headers, without --pasm (X.asm for every source, --dcl-dir)");
            string signature = "";
            for (int k = 1; k < argc; k ++)
            {
               string a = argv [k];
               if (a == "--dcl-full" || app_sources.contains (a)) continue;
               if (a == "--dcl" || a == "--dcl-dir" || a == "--dcl-jobs") { k ++; continue; }
               if (a.substr (0, 6) == "--dcl=" || a.substr (0, 10) == "--dcl-dir=" || a.substr (0, 11) == "--dcl-jobs=") continue;
               // (the options that only print or stop do not make another program of it)
               if (a == "-ftime-report" || a == "-v" || a == "--verbose" || a == "--dcl-only" || a.substr (0, 8) == "--debug=") continue;
               signature = signature + a + " ";
            }
            decl_list = cmm_app_parse (parser, app_sources, dcl_name, dcl_dir, incl_dirs, defines, sys_dir, signature, dcl_full);
            inp_name = cmm_app_source ();
            pasm_name = cmm_app_output (".asm");
         }
         else
         {
            parser = new_parser (incl_dirs, defines, sys_dir);
            decl_list = cmm_parse_source (parser, incl_dirs, defines, sys_dir, inp_name, basic);
         }
         cmm_lib_report ();   // -isystem: summary of the library headers
         if (lib_symbols_name != "") cpp_lib_symbols_write (decl_list, lib_symbols_name);
         if (lib_classes_name != "") cpp_lib_classes_write (decl_list, lib_classes_name);
         if (uses_name != "")
         {
            // --uses: no semantic passes, no code (the sources are C++ with a library, not C--)
            cmm_uses_write (uses_name);
            error_jump_ready = false;
            show_info ("O.K.");
            clearFileNames ();
            return 0;
         }
         // (without --import-classes only C--: checked by the parser, cmm_check_imported)
         if (cmm_sw.check_types) check_parser_types (decl_list);   // typy z parseru proti resolve_types (sem-types.cc)
         run_semantic_passes (decl_list, sys_dir);   // semantic passes, order: see cmm-passes.cc
         // lifetime lowering (lower-lifetime.cc): the generators --basic and --pasm
         // have no destructor stacks of their own, they run CmmDestroyStat / CmmReturnCleanStat
         // (c2py ignores CmmDestroyStat; Python frees the values itself)
         bool lifetime_ok = basic || pasm_name != "" || lowered_name != "";
         run_lowering (decl_list, lifetime_ok, want_lower_lifetime || lifetime_ok, lifetime_ok);   // cmm-passes.cc
         if (dump.any ()) dump_run (parser, decl_list, &dump, sys_dir);   // vypisy vnitrniho stavu (dump.cc)
         if (lowered_name != "") dump_lowered (decl_list, lowered_name, sys_dir);   // dump.cc ToLowered

         if (py_name != "")
         {
            ToPy product;
            product.open (py_name);
            product.send_program (decl_list);
            product.close ();
            product.store ();
         }
         if (gcc_obj != "" || gcc_asm != "") { pasm_compile_files (decl_list, sys_dir, gcc_asm, gcc_obj, listing_name); cmm_time ("gen-pasm"); }
         else if (pasm_name != "") { pasm_compile (decl_list, pasm_name, sys_dir); cmm_time ("gen-pasm"); }
         if (toaru_exe != "")
         {
            string obj = pasm_name;
            if (obj.length () > 4 && obj.substr (obj.length () - 4) == ".asm") obj = obj.substr (0, obj.length () - 4);
            obj = obj + ".o";
            string f0 = toaru_lib + "/crt0.o", f1 = toaru_lib + "/crti.o", f3 = toaru_lib + "/libc.a", f4 = toaru_lib + "/crtn.o";
            string rt = toaru_rt;
            if (rt == "")
            {
               string self = argv [0];
               string::size_type slash = self.rfind ('/');
               rt = (slash == string::npos ? string (".") : self.substr (0, slash)) + "/toaru/cminirt.o";
            }
            const char * inputs [6] = { f0.c_str (), f1.c_str (), obj.c_str (), f3.c_str (), f4.c_str (), nullptr };
            int count = 5;
            if (! toaru_c) { inputs [3] = rt.c_str (); inputs [4] = f3.c_str (); inputs [5] = f4.c_str (); count = 6; }
            char link_msg [512];
            link_msg [0] = 0;
            if (PasmLink (toaru_exe.c_str (), inputs, count, link_msg, sizeof (link_msg)) != 0)
               error (string (link_msg [0] != 0 ? link_msg : "link: failed"));
            cmm_time ("link-toaru");
         }
         if (basic) err_code = (int) basic_run (decl_list, sys_dir); // navratovy kod = vysledek main
         if (dep_all || dep_user || dep_file != "")
            write_dependencies (dep_file, dep_targets, gcc_output, inp_name, dep_user, dep_phony, sys_dir + "/");
      }
      else
      {
      // --cpp FILE: the program as it was read, written as C++ (ToCpp; the parser of this
      // mode reads no #include - the source stands alone)
      if (cpp_name == "") error ("No output is chosen (--pasm, --c2py, --basic, ...: see --help)");
      err_putln (string ("") + get_prog_name () + ": " + inp_name + " -> " + cpp_name);

      // open input file
      CmmInitCompiler * parser = new CmmInitCompiler;
      parser->open (inp_name);

      // NO parser->opt.HashDirectives = false;
      parser->opt.reportIncludes = true;

      // parser->opt.ShowTokens = true;

      parser->nextToken(); // read first token

      // parse input file
      CmmDeclSect * decl_list = parser->parse_declaration_list ();

      // check end of source
      parser->checkEnd ();

      // open output file
      cmm.open (cpp_name);

      // write output
      cmm.send_declaration_list (decl_list);

      if (err_code == 0) cmm.store ();
      } // ! instr
   }
   else
   {
      if (! last_error_shown)
         show_error (last_error_msg, last_error_file_name, last_error_line, last_error_column);
      err_code = 1;
   }
   error_jump_ready = false;

   if (err_code == 0)
      show_info ("O.K.");
   cmm_app_finish (err_code);   // --dcl: the process of one source ends here

   clearFileNames (); // to prevent strange errors during cleanup

   return err_code;
}

extern "C" int cm_host_big_stack (int (* func) (int, char * *), int argc, char * * argv, long size);   // cminirt-host.cc

extern "C" int main (int argc, char * argv [])
{
   return cm_host_big_stack (cmm_run, argc, argv, 1024L * 1024 * 1024);   // 1 GB (rezervace, ne pamet)
}
