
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
#include "c2py.h"       /* --c2py: preklad do Pythonu */
#include "cmm-classes.h" /* cecko: --c (jako qview Run / C-- to C) */
#include "instr-asm.h" /* pasm_compile (--pasm) */
#include "basic.h"     /* --basic: interpret stromu programu */
#include "dump.h" /* cecko: --dump-decl, --dump-ast (vypisy vnitrniho stavu) */
#include "cpp-lib.h" /* --lib-symbols */
#include "cmm-front.h" /* text programu: jednotka, sablony, vyjimky (cmm_parse_source) */
// --toaru-exe: the static linker of pasm for ToaruOS (../asm/pasmlib.h, libpasm.a)
extern "C" int PasmLink (const char * out, const char * const * inputs, int count, char * msg, int msg_size);
#include "cmm-app.h"   /* cmm --dcl: several sources of an application in one run */
#include "sem-types.h" /* CMM_CHECK_TYPES: semanticke typy (bod 7) */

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
string out_name = "";

/* ---------------------------------------------------------------------- */

static void usage ()
{
   err_putln ("Usage: " + get_prog_name () + " [options]... input-file");
   err_putln ("");
   err_putln ("Options:");
   err_putln ("  -D NAME[=VALUE]             makro preprocesoru");
   err_putln ("  -I DIRECTORY                adresar pro #include; systemove hlavicky C-- v include vedle cmm.bin");
   err_putln ("  -isystem DIRECTORY          directory of C++ library headers (Qt): bodies are skipped, a declaration");
   err_putln ("                              that cannot be read is skipped (summary at the end, CMM_LIB_VERBOSE=1: each)");
   err_putln ("  --lib-headers               every included file is a library header (the main file is a source of");
   err_putln ("                              the library itself: its headers are in the same directories)");
   err_putln ("  -imacros FILENAME           file with #define lines read before the program: predefined macros of the");
   err_putln ("                              host compiler (g++ -std=c++11 -dM -E -x c++ /dev/null), for the real libstdc++");
   err_putln ("  --lib-inline                with --lib-headers and --pasm: also the inline functions of the library headers (not only of");
   err_putln ("                              the headers of the program) are compiled by cmm when it can, others stay calls of the library");
   err_putln ("  --dcl FILENAME SOURCES...   an application: the headers of the libraries are read once for all the sources,");
   err_putln ("                              the used declarations are kept in FILENAME for the next run (docs/app-dcl.md)");
   err_putln ("  --dcl-dir DIR               ... directory of the outputs X.asm, X.uses, X.log (default .)");
   err_putln ("  --dcl-jobs N                ... N sources are compiled at the same time (default 1)");
   err_putln ("  --dcl-full                  ... the headers are read, FILENAME is written again");
   err_putln ("  --lib-uses FILENAME         with --lib-headers and --pasm: what the unit needs from g++ - files, called functions");
   err_putln ("                              of C++; lib-support.py makes one file of support code for g++ from the files of all");
   err_putln ("                              units (inline functions of the headers, instances of templates)");
   err_putln ("  --lib-symbols FILENAME      symbols (Itanium C++ ABI) of the functions declared in the library headers:");
   err_putln ("                              symbol, name, flags (inline virtual static), header:line");
   err_putln ("  --lib-classes FILENAME      layout of the classes of the library headers (Itanium C++ ABI):");
   err_putln ("                              name, size, alignment, flags, bases with offsets");
   err_putln ("  --uses FILENAME             only read the program (a declaration or statement that cannot be read is skipped)");
   err_putln ("                              and write the declarations of the library headers (-isystem) it uses");
   err_putln ("  --c2py FILENAME             c2py.cc: preklad do Pythonu (experiment)");
   err_putln ("  --pasm FILENAME.asm         instr-pasm.cc: seznam instrukci pro pasm (../asm/asmlist.h) => .asm, .o, .lst");
   err_putln ("  --toaru-exe FILENAME        --pasm and the link for ToaruOS (crt0.o, crti.o, libc.a, crtn.o of --toaru-lib DIR,");
   err_putln ("                              default /lib; a source that is not .c also --toaru-rt FILE, default toaru/cminirt.o)");
   err_putln ("  --basic                     basic.cc: interpret (strom programu), spusti main");
   err_putln ("  --rc-string                 std::string jako trida C-- nad cm_string (lib/cmm-string-rc.h, vychozi)");
   err_putln ("  --plain-string              std::string jako trida s vlastnim polem znaku (lib/cmm-string.h)");
   err_putln ("  --weak-instances            template instance methods and functions as weak symbols (one copy after linking)");
   err_putln ("  --mangle=itanium            function and method names by the Itanium C++ ABI (nm -C, c++filt); --mangle=simple: f, f__d");
   err_putln ("  --import-classes            imported C++ classes (Qt, g++ - declarations from the gcc plugin, .t);");
   err_putln ("                              CMM_IMPORT_CLASSES=1 (default: plain C-- only)");
   err_putln ("  --plain-classes             tridy jako struktury a funkce pred generatorem (cls_lower)");
   err_putln ("  --wide-int                  mezivysledky int 64bitove (ulozeni do int dal 4 bajty) - jinak preteceni jako v C");
   err_putln ("  --lower-lifetime            lower-lifetime.cc: CmmDestroyStat nodes (vypis: --dump-ast)");
   err_putln ("  --list-passes               names of the semantic passes (cmm_passes) and exit");
   err_putln ("  --dump-decl[=uses]          dump.cc: strom deklaraci (=uses: i pouziti jmen a navazane deklarace)");
   err_putln ("  --dump-ast[=NAME]           dump.cc: obecny vypis AST (properties, subitems z cmm_data.cpp);");
   err_putln ("                              =NAME jen trida / funkce (opakovane), filtr dump-filter.inc");
   err_putln ("  --dump-system               dump.cc: i deklarace z vestavenych hlavicek (include vedle cmm.bin)");
   err_putln ("  --dump-lowered FILENAME     dump.cc: program before the backend (after the passes and lowering) as C--");
   err_putln ("  --dump-out FILENAME         dump.cc: vypis do souboru (jinak standardni vystup)");
   // cerr << "  -l, --line-numbers, --no-line-numbers   generate #line directives" << endl;
   // cerr << "  -c, --comments, --no-comments           copy source comments" << endl;
   err_putln ("");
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
         usage ();
         error_jump_ready = false;
         return 1; // !?
      }

      string pasm_name;
      string dcl_name = "";              // --dcl FILE (cmm-app.cc)
      string dcl_dir = ".";
      bool dcl_full = false;
      Sequence <string> app_sources;
      string py_name;       // --c2py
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
      bool basic = false;   // --basic
      DumpOptions dump;
      bool want_list_passes = false;
      bool want_lower_lifetime = false;   // --lower-lifetime: CmmDestroyStat nodes (step 2a, dump only)

      for (int i = 1; i < argc; i++)
      {
         string txt = argv [i];

         if (txt == "-I")
            incl_dirs.add (next_option (i, argc, argv));

         else if (txt == "-isystem")
         {
            // library headers (Qt): read tolerantly (comp.cc lib_parse), also an include directory
            string dir = next_option (i, argc, argv);
            if (dir.length () > 0 && dir [dir.length () - 1] != '/') dir = dir + "/";
            cmm_lib_dirs.add (dir);
            cmm_lib_user_dirs ++;
            cmm_import_classes = true;   // the classes of the library headers are C++ classes
         }

         else if (txt == "--lib-headers")
            lib_headers = true;

         else if (txt == "-imacros")
            cmm_imacros = next_option (i, argc, argv);   // macros of the host compiler (real libstdc++)

         else if (txt == "--pic")
         {
            // an object for a shared library: also the global variables this unit defines are read
            // and written through the global offset table (a program linked before has its own
            // copy of optind, environ - R_X86_64_COPY), a weak function is called by its symbol
            cmm_pic = true;
            cmm_far_externs = true;
         }

         else if (txt == "--far-externs")
            cmm_far_externs = true;   // (a module of the kernel of ToaruOS: R_X86_64_GOTPCREL, not PC32)

         else if (txt == "--lib-inline")
            cmm_lib_inline_all = true;

         else if (txt == "--lib-uses")
            cmm_lib_uses = next_option (i, argc, argv);
         else if (txt == "--dcl")
            dcl_name = next_option (i, argc, argv);   // an application: several sources, used declarations of the headers
         else if (txt == "--dcl-dir")
            dcl_dir = next_option (i, argc, argv);    // ... directory of X.asm, X.uses, X.log of the sources
         else if (txt == "--dcl-jobs")
            cmm_app_jobs = atoi (next_option (i, argc, argv).c_str ());   // ... sources compiled at the same time
         else if (txt == "--dcl-full")
            dcl_full = true;                          // ... the headers are read (the file is written again)

         else if (txt == "--lib-symbols")
            lib_symbols_name = next_option (i, argc, argv);

         else if (txt == "--lib-classes")
            lib_classes_name = next_option (i, argc, argv);

         else if (txt == "--uses")
         {
            // only read the sources (tolerantly), write the used library declarations
            uses_name = next_option (i, argc, argv);
            cmm_tolerant = true;
         }

         else if (txt == "-D")
            defines.add (next_option (i, argc, argv));   // -D JMENO nebo -D JMENO=hodnota

         else if (txt == "--c2py")
            py_name = next_option (i, argc, argv);

         else if (txt == "--pasm")
            pasm_name = next_option (i, argc, argv);

         // --toaru-exe OUT: a source of C compiled for ToaruOS and linked by the static linker
         // of pasm (PasmLink) with crt0.o, crti.o, libc.a, crtn.o of --toaru-lib DIR (/lib)
         else if (txt == "--toaru-exe")
            toaru_exe = next_option (i, argc, argv);

         else if (txt == "--toaru-lib")
            toaru_lib = next_option (i, argc, argv);

         // --toaru-rt FILE: the runtime of C-- (cminirt.o compiled for ToaruOS), linked to a
         // program that is not a source of C (default: toaru/cminirt.o beside cmm)
         else if (txt == "--toaru-rt")
            toaru_rt = next_option (i, argc, argv);

         else if (txt == "--lower-lifetime")
            want_lower_lifetime = true;

         else if (txt == "--list-passes")
            want_list_passes = true;   // print the names of the semantic passes and exit

         else if (txt == "--dump-decl")
            dump.decl = true;

         else if (txt == "--dump-decl=uses")
         {
            dump.decl = true;
            dump.uses = true;
         }

         else if (txt == "--dump-ast")
            dump.ast = true;

         else if (txt.length () > 11 && txt.substr (0, 11) == "--dump-ast=")
         {
            dump.ast = true;
            dump.names.add (txt.substr (11));   // opakovane: vice jmen
         }

         else if (txt == "--dump-system")
            dump.system = true;

         else if (txt == "--dump-lowered")
            lowered_name = next_option (i, argc, argv);
         else if (txt == "--dump-out")
            dump.out_name = next_option (i, argc, argv);

         else if (txt == "--plain-containers")
            ;   // drivejsi prepinac: Sequence, Dictionary jsou vzdy sablony (lib/cmm-containers.h)
         else if (txt == "--plain-string")
         {
            cmm_rc_string = false;   // string jako trida s vlastnim polem znaku (lib/cmm-string.h)
         }
         else if (txt == "--rc-string")
            cmm_rc_string = true;   // vychozi: trida nad cm_string (lib/cmm-string-rc.h)
         else if (txt == "--mangle=itanium")
            cmm_mangle_itanium = true;   // jmena funkci a metod podle Itanium ABI (nm -C, c++filt)
         else if (txt == "--ti")
            cmm_ti_file = next_option (i, argc, argv);   // instance sablon z hlavicek do souboru .ti (bod 7.17)
         else if (txt == "--instances")
            ti_name = next_option (i, argc, argv);       // zaverecny krok: instance ze souboru .ti
         else if (txt == "--weak-instances")
            cmm_weak_instances = true;   // instance sablon jako slabe symboly (jedna kopie po linkovani)
         else if (txt == "--mangle=simple")
            cmm_mangle_itanium = false;   // vychozi: f, f__d (prvni signatura si jmeno necha)
         else if (txt == "--import-classes")
            cmm_import_classes = true;   // importovane tridy C++ (deklarace z pluginu gcc)
         else if (txt == "--plain-classes")
            cmm_plain_classes = true;   // tridy jako struktury a funkce (cmm-classes.cc cls_lower)
         else if (txt == "--wide-int")
            cmm_wide_int = true;   // mezivysledky int 64bitove (pasm, basic)
         else if (txt == "--basic")
            basic = true;

         else
         {
            if (txt[0] == '-')
               error ("Unknown option");
            if (inp_name != "" && dcl_name == "")
               error ("Input file name already defined");
            inp_name = txt;
            app_sources.add (txt);   // (--dcl: before the sources)
         }
      }

      if (want_list_passes)
      {
         list_semantic_passes ();
         return 0;
      }

      if (ti_name != "") inp_name = ti_source (ti_name);   // --instances: zdroj z hlavicek a instanci
      bool toaru_c = false;       // --toaru-exe: the source is a source of C
      if (toaru_exe != "")
      {
         toaru_c = inp_name.length () > 2 && inp_name.substr (inp_name.length () - 2) == ".c";
         if (toaru_c) lib_headers = true;   // (another source is C--: its own headers, the runtime cminirt)
         if (pasm_name == "") pasm_name = toaru_exe + ".asm";
      }
      if (lib_headers)
      {
         // every included file is a library header (the source of a library is compiled)
         cmm_lib_main = dcl_name != "" ? cmm_app_main_name : inp_name;
         // the alternative tokens of C++ (if (a >= 1 and a <= n)): keywords there, names in C--
         defines.add ("and=&&"); defines.add ("or=||"); defines.add ("not=!"); defines.add ("not_eq=!=");
         defines.add ("bitand=&"); defines.add ("bitor=|"); defines.add ("xor=^"); defines.add ("compl=~");
         defines.add ("and_eq=&="); defines.add ("or_eq=|="); defines.add ("xor_eq=^=");
         if (cmm_lib_dirs.size () == 0) cmm_lib_dirs.add ("//");   // (library mode on; no directory matches)
         cmm_import_classes = true;
      }
      if (inp_name == "") error ("Missing input file name");

      if (want_lower_lifetime && ! dump.any ())
         error ("--lower-lifetime is only for --dump-ast / --dump-decl (step 2a: no backend reads CmmDestroyStat yet)");
      if (dcl_name == "" && pasm_name == "" && py_name == "" && ! basic && ! dump.any () && lowered_name == "" && uses_name == "" && lib_symbols_name == "" && lib_classes_name == "")
         error ("Missing output: --c2py FILENAME, --pasm FILENAME.asm, --toaru-exe FILENAME, --basic (or --dump-decl, --dump-ast, --dump-lowered)");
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

         // text programu (jednotka, sablony, for ( : ), vyjimky, --plain-classes) a parser
         // (cmm-front.cc, totez qview)
         if (getenv ("CMM_PLAIN_STRING") != nullptr) cmm_rc_string = false;
         if (getenv ("CMM_RC_STRING") != nullptr) cmm_rc_string = true;
         if (getenv ("CMM_PLAIN_CLASSES") != nullptr) cmm_plain_classes = true;
         if (getenv ("CMM_IMPORT_CLASSES") != nullptr) cmm_import_classes = true;
         if (getenv ("CMM_WEAK") != nullptr) cmm_weak_instances = true;
         if (getenv ("CMM_MANGLE") != nullptr) cmm_mangle_itanium = string (getenv ("CMM_MANGLE")) == "itanium";
         cmm_sys_include = sys_dir + "/";
         CmmInitCompiler * parser = nullptr;
         CmmDeclSect * decl_list = nullptr;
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
         if (! cmm_import_classes) check_imported_classes (decl_list);   // jen jasny C--
         if (getenv ("CMM_CHECK_TYPES") != nullptr) check_parser_types (decl_list);   // typy z parseru proti resolve_types (sem-types.cc)
         run_semantic_passes (decl_list, sys_dir);   // semantic passes, order: see cmm-passes.cc
         // lifetime lowering (lower-lifetime.cc): the pasm generator and the basic interpreter
         // run CmmDestroyStat / CmmReturnCleanStat (c2py leaves lifetime management to Python)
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
         if (pasm_name != "") { pasm_compile (decl_list, pasm_name, sys_dir); cmm_time ("gen-pasm"); }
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
         if (basic) err_code = (int) basic_run (decl_list, sys_dir);   // navratovy kod = vysledek main
      }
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
