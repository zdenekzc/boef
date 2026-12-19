/* cmm-front.cc - text programu pred parserem (z cmm_main.cc, spolecne pro cmm.bin a qview):
   for ( : ) nad tridou, vyjimky (exc_lower), --plain-classes (cls_lower), pak parser;
   sablony rozviji parser v AST (comp.cc tpl_instantiate_class, tpl_instantiate_functions). */

#include <time.h>
#include "std.h"
#include "str.h"
#include "conv.h"
#include "inf.h"
#include "cmm-classes.h"
#include "cmm-front.h"
#include "cpp-common.h"

OPEN_NAMESPACE

/* ---------------------------------------------------------------------- */

/* sablony Sequence, Dictionary: lib/cmm-containers.h vedle include/ (ne v systemovem adresari -
   c2c hlavicky z include/ jen vlozi #include, funkce cm_hash_key musi do vystupu) */
string plain_header (string sys_dir)
{
   string dir = sys_dir;
   if (dir.length () >= 8 && dir.substr (dir.length () - 8) == "/include") dir = dir.substr (0, dir.length () - 8);
   else dir = dir + "/..";
   return dir + "/lib/cmm-containers.h";
}

/* parser pro generatory (hlavicky, makra) */
CmmInitCompiler * new_parser (Sequence <string> & incl_dirs, Sequence <string> & defines, string sys_dir)
{
   CmmInitCompiler * parser = new CmmInitCompiler;
   setup_parser (parser, incl_dirs, defines, sys_dir);
   return parser;
}

/* nastaveni parseru (i parser qview - CmmImportCompiler) */
void setup_parser (CmmInitCompiler * parser, Sequence <string> & incl_dirs, Sequence <string> & defines, string sys_dir)
{
   for (int k = 0; k < incl_dirs.size (); k++)
      parser->incl_directories.addInclDir (incl_dirs [k]);
   // library headers (-isystem): replacement C++ standard headers (include/cxx) before them,
   // predefined macros of the host compiler that the library headers test
   if (cmm_lib_dirs.size () > 0)
   {
      string cxx_dir = sys_dir + "/cxx/";
      bool known = false;
      for (int k = 0; k < cmm_lib_dirs.size (); k++)
         if (cmm_lib_dirs.get (k) == cxx_dir) known = true;
      if (! known) cmm_lib_dirs.add (cxx_dir);
      // the replacement headers are searched after the library directories: a real header
      // (libstdc++ given by -isystem) has priority
      for (int k = 0; k < cmm_lib_dirs.size (); k++)
         if (cmm_lib_dirs.get (k) != cxx_dir)
            parser->incl_directories.addInclDir (cmm_lib_dirs.get (k).substr (0, cmm_lib_dirs.get (k).length () - 1));
      parser->incl_directories.addInclDir (sys_dir + "/cxx", system_incl);
      if (cmm_imacros == "") {
      parser->symbols.defineSymbol ("__GNUC__", "5");
      parser->symbols.defineSymbol ("__GNUC_MINOR__", "0");
      parser->symbols.defineSymbol ("__GNUC_PATCHLEVEL__", "0");
      parser->symbols.defineSymbol ("__x86_64__", "1");
      parser->symbols.defineSymbol ("__linux__", "1");
      parser->symbols.defineSymbol ("__unix__", "1");
      parser->symbols.defineSymbol ("__ELF__", "1");
      parser->symbols.defineSymbol ("__LP64__", "1");
      parser->symbols.defineSymbol ("_LP64", "1");
      parser->symbols.defineSymbol ("__WORDSIZE", "64");
      parser->symbols.defineSymbol ("__SIZEOF_POINTER__", "8");
      parser->symbols.defineSymbol ("__CHAR_BIT__", "8");
      parser->symbols.defineSymbol ("__EXCEPTIONS", "1");   // (Qt: otherwise QT_NO_EXCEPTIONS and other classes)
      parser->symbols.defineSymbol ("__GXX_RTTI", "1");
      }
      // (the name of the function in a message - qWarning (...) of Qt, assert (...) of glibc: not
      // known to the lexer)
      {
         // __DATE__ ("Dec 19 2026") and __TIME__ ("09:07:31") of the compilation
         time_t now = time (nullptr);
         char date_text [40], time_text [40];
         strftime (date_text, sizeof (date_text), "\"%b %e %Y\"", localtime (& now));
         strftime (time_text, sizeof (time_text), "\"%H:%M:%S\"", localtime (& now));
         parser->symbols.defineSymbol ("__DATE__", date_text);
         parser->symbols.defineSymbol ("__TIME__", time_text);
      }
      parser->symbols.defineSymbol ("__PRETTY_FUNCTION__", "\"\"");
      parser->symbols.defineSymbol ("__FUNCTION__", "\"\"");
      parser->symbols.defineSymbol ("__extension__", "");
      parser->symbols.defineSymbolWithParams ("_Pragma", "x", "");   // QT_WARNING_PUSH in Q_OBJECT
      // GNU keywords and types of the C and C++ library headers (glibc, libstdc++)
      parser->symbols.defineSymbol ("__restrict", "");
      parser->symbols.defineSymbol ("__restrict__", "");
      parser->symbols.defineSymbol ("__inline", "inline");
      parser->symbols.defineSymbol ("__inline__", "inline");
      parser->symbols.defineSymbol ("__const", "const");
      parser->symbols.defineSymbol ("__signed__", "signed");
      parser->symbols.defineSymbol ("__volatile__", "volatile");
      parser->symbols.defineSymbolWithParams ("__asm__", "x", "");
      parser->symbols.defineSymbol ("__int128", "long long");
      parser->symbols.defineSymbol ("__float128", "long double");
      parser->symbols.defineSymbol ("_Float128", "long double");
      parser->symbols.defineSymbol ("_Float64x", "long double");
      parser->symbols.defineSymbol ("_Float64", "double");
      parser->symbols.defineSymbol ("_Float32x", "double");
      parser->symbols.defineSymbol ("_Float32", "float");
      parser->symbols.defineSymbol ("__builtin_va_list", "void *");
      parser->symbols.defineSymbol ("char8_t", "unsigned char");
      parser->symbols.defineSymbol ("char16_t", "unsigned short");
      parser->symbols.defineSymbol ("char32_t", "unsigned int");
   }
   parser->incl_directories.addInclDir (sys_dir, system_incl);
   parser->opt.tolerateIncludes = true; // nenalezene hlavicky <...> se ignoruji (<string>, <cassert>, ...)
   parser->opt.macroTokensAtUse = cmm_lib_main != "";   // --lib-headers: Q_GLOBAL_STATIC (T, name) in the source
   parser->opt.tolerateOnlySystemIncludes = ! cmm_tolerant; // nenalezeny "..." je chyba (jako gcc); --uses: only read

   // __CPARSER__: ../cmini/ownheaders/containers.h se preskoci (Sequence, Dictionary z lib/cmm-containers.h)
   // (--lib-headers: containers.h of the program is read - a library header, the containers of g++)
   if (cmm_lib_main == "") parser->symbols.defineSymbol ("__CPARSER__", "1");
   else parser->symbols.defineSymbol ("__CMM_LIB_CONTAINERS__", "1");
   parser->symbols.defineSymbol ("__CMM__", "1");
   parser->symbols.defineSymbol ("__cplusplus", "201103L");   // C-- je podmnozina C++ (#ifdef __cplusplus v hlavickach)
   parser->symbols.defineSymbolWithParams ("__attribute", "x", "");    // (libstdc++: _GLIBCXX_ABI_TAG_CXX11 is __attribute ((__abi_tag__ ("cxx11"))))
   parser->symbols.defineSymbolWithParams ("__attribute__", "x", "");   // atributy GNU se vynechaji (Qt 2: qDebug (...) __attribute__ ((format ...)))
   // va_start / va_arg / va_end of <stdarg.h> of gcc (library headers): the va_list is a pointer to
   // the va_list of the ABI that the function with ... keeps in its frame (gen_va of instr-asm.cc)
   if (cmm_lib_dirs.size () > 0)
   {
      parser->symbols.defineSymbol ("__builtin_va_list", "void *");
      parser->symbols.defineSymbolWithParams ("__builtin_va_start", "v,l", "((v) = __cm_va_start ())");
      parser->symbols.defineSymbolWithParams ("__builtin_c23_va_start", "v", "((v) = __cm_va_start ())");
      parser->symbols.defineSymbolWithParams ("__builtin_va_arg", "v,T", "(* (T *) __cm_va_arg_addr (v, (T *) 0))");
      parser->symbols.defineSymbolWithParams ("__builtin_va_end", "v", "((void) 0)");
      parser->symbols.defineSymbolWithParams ("__builtin_va_copy", "d,s", "((d) = (s))");   // (the same va_list: not a copy)
      // HUGE_VAL, INFINITY, NAN of <math.h> of glibc (qvalidator.cpp, qpainterpath.cpp): constants
      // (a value too large for a double is the infinity), also in the value of a global variable
      parser->symbols.defineSymbolWithParams ("__builtin_huge_val", "()", "(1e10000)");
      parser->symbols.defineSymbolWithParams ("__builtin_huge_valf", "()", "((float) 1e10000)");
      parser->symbols.defineSymbolWithParams ("__builtin_huge_vall", "()", "((long double) 1e10000)");
      parser->symbols.defineSymbolWithParams ("__builtin_inf", "()", "(1e10000)");
      parser->symbols.defineSymbolWithParams ("__builtin_inff", "()", "((float) 1e10000)");
      parser->symbols.defineSymbolWithParams ("__builtin_infl", "()", "((long double) 1e10000)");
      parser->symbols.defineSymbolWithParams ("__builtin_nan", "s", "(0.0 / 0.0)");
      parser->symbols.defineSymbolWithParams ("__builtin_nanf", "s", "((float) (0.0 / 0.0))");
      parser->symbols.defineSymbolWithParams ("__builtin_nanl", "s", "((long double) (0.0 / 0.0))");
      // offsetof of <stddef.h> of gcc; the frame of the function (rbp) and its return address
      parser->symbols.defineSymbolWithParams ("__builtin_offsetof", "T,m", "((unsigned long) & ((T *) 0)->m)");
      // (the place is never reached: no code)
      parser->symbols.defineSymbolWithParams ("__builtin_unreachable", "()", "((void) 0)");
   }
   if (cmm_wide_int) parser->symbols.defineSymbol ("__CMM_WIDE_INT__", "1");
   parser->symbols.defineSymbol ("__CMM_PLAIN_STRING__", "1");   // string je trida C-- (lib/cmm-containers.h), include/string je prazdna
   if (cmm_rc_string) parser->symbols.defineSymbol ("__CMM_RC_STRING__", "1");   // lib/cmm-string-rc.h
   // the real libstdc++ (-imacros with --lib-headers): string is the real std::string of the
   // header <string>, the only string type of the program - no class of C-- (lib/cmm-containers.h)
   if (cmm_imacros != "" && cmm_lib_main != "") parser->symbols.defineSymbol ("__CMM_REAL_STD__", "1");
   if (cmm_imacros != "") parser->symbols.defineSymbol ("__null", "0");   // NULL of the headers of gcc
   // (qconfig.h of Qt tests it before any header of glibc defines it)
   if (cmm_imacros != "") parser->symbols.defineSymbol ("__WORDSIZE", "64");
   for (int k = 0; k < defines.size (); k++)
   {
      string d = defines.get (k);
      string::size_type eq = d.find ('=');
      if (eq == string::npos) parser->symbols.defineSymbol (d, "1");
      else parser->symbols.defineSymbol (d.substr (0, eq), d.substr (eq + 1));
   }
}

/* prvni pruchod sablon: parser a typy => argumenty volani funkcnich sablon */
class CmmTplParser : public TplParser
{
public:
   Sequence <string> * incl_dirs;
   Sequence <string> * defines;
   string sys_dir;
   string inp_name;
   // the last text and its tree: the passes of exc_lower often ask for the same text twice, and a
   // parse of a source with the headers of a library is its whole memory once more (nothing of a
   // tree is freed, 2026-12-14)
   string last_text;
   CmmDeclSect * last_list = nullptr;
   CmmDeclSect * parse (string text)
   {
      if (last_list != nullptr && text == last_text) return last_list;
      if (getenv ("CMM_TPL_FIRST") != nullptr)   // ladeni: text prvniho pruchodu sablon
         if (FILE * ff = fopen (getenv ("CMM_TPL_FIRST"), "w"))
         {
            fputs (text.c_str (), ff);
            fclose (ff);
         }
      CmmInitCompiler * parser = new_parser (* incl_dirs, * defines, sys_dir);
      parser->openString (text);
      parser->setFileName (inp_name);
      parser->include (plain_header (sys_dir));
      parser->include (sys_dir + "/cmm.h");
      if (cmm_imacros != "") parser->include (cmm_imacros);   // (as the parser of the program: read first)
      parser->nextToken ();
      CmmDeclSect * list = parser->parse_declaration_list ();
      parser->checkEnd ();
      resolve_types (list);
      last_text = text;
      last_list = list;
      return list;
   }
   void throw_types (string text, Sequence <string> & keys, Sequence <string> & values) override
   {
      exc_throw_types (parse (text), inp_name, keys, values);
   }
   void range_fors (string text, Sequence <string> & keys, Sequence <string> & values) override
   {
      range_for_list (parse (text), inp_name, keys, values);
   }
   /* exc_lower: local variables with destructors (cleanup blocks) and the types of values
      returned from try blocks; restored 2026-12-10 - removed by mistake in step S6b
      (2026-12-06), so exceptions skipped destructors and `return f ()` in try lost its handler */
   void cleanup_decls (string text, Sequence <string> & keys, Sequence <string> & values) override
   {
      exc_cleanup_decls (parse (text), inp_name, keys, values);
   }
   /* --plain-classes (cls_lower): tree of the first pass with overloads and types */
   CmmItemSect * tree (string text, string & main_file) override
   {
      main_file = inp_name;
      CmmDeclSect * list = parse (text);
      if (getenv ("CMM_NO_OVERLOAD") == nullptr) resolve_overloads (list, sys_dir);
      resolve_types (list);
      return list;
   }
};


/* cely zdrojovy soubor (textove pruchody: for ( : ), vyjimky, --plain-classes) */
string read_source (string name)
{
   string result = "";
   FILE * f = fopen (name.c_str (), "rb");
   if (f == nullptr) return result;
   // po blocich do retezce (drive result = result + radka - kvadraticky u velkych zdroju)
   // (no string::append (buf, n): the bootstrap compiler cmini does not have it)
   char buf [65536 + 1];
   size_t n;
   while ((n = fread (buf, 1, 65536, f)) > 0)
   {
      buf [n] = 0;
      result += buf;
   }
   fclose (f);
   return result;
}

/* The text of the source inp_name after the passes over the text (for ( : ), exceptions,
   --plain-classes); rewritten: the text differs from the file. first: the parser that the
   passes ask about the types of the program. (A part of cmm_parse_source until 2026-12-16;
   cmm --dcl, cmm-app.cc, reads the text of a source in a process that already has the headers.) */
string cmm_source_text (TplParser * first, string inp_name, bool basic, bool & rewritten)
{
   string source = read_source (inp_name);
   rewritten = false;   // text upraven (for ( : ), vyjimky) => parser cte source
   // sablony: v AST (comp.cc tpl_instantiate_class), textove rozvinuti tpl_expand smazano 2026-12-06
   // for (x : s) nad tridou se size () a operator [] (i Sequence z lib/cmm-containers.h)
   if (! cmm_tolerant && range_check (source))
   {
      string r_err = "";
      int r_line = 0;
      int r_col = 0;
      source = range_lower (source, first, r_err, r_line, r_col);
      if (r_err != "") error (r_err, inp_name, r_line, r_col);
      rewritten = true;
      cmm_time ("range-for");
   }
   // --lib-headers: no exceptions in the code of a library (exc_strip)
   if (! cmm_tolerant && cmm_lib_main != "" && exc_check (source))
   {
      string stripped = exc_strip (source);
      if (stripped != source) { source = stripped; rewritten = true; }
   }
   // try / catch / throw => setjmp / longjmp (cmm-classes.cc exc_lower, cminirt.c)
   if (! cmm_tolerant && exc_check (source))
   {
      string exc_err = "";
      int exc_line = 0;
      int exc_col = 0;
      source = exc_lower (source, first, exc_err, exc_line, exc_col);
      if (exc_err != "") error (exc_err, inp_name, exc_line, exc_col);
      rewritten = true;
      cmm_time ("exceptions");
   }
   // tridy => struktury a funkce (cmm-classes.cc cls_lower, --plain-classes)
   if (cmm_plain_classes && cls_check (source))
   {
      string c_err = "";
      int c_line = 0;
      int c_col = 0;
      string lowered = cls_lower (source, first, c_err, c_line, c_col);
      if (c_err != "") error (c_err, inp_name, c_line, c_col);
      if (lowered != source) { source = lowered; rewritten = true; }
   }
   if (rewritten && getenv ("CMM_TEMPLATE_TEXT") != nullptr) printf ("%s", source.c_str ());
   return source;
}

/* the declarations are read: instances of templates, bodies read on demand, the checks of the
   parser (the end of cmm_parse_source; cmm --dcl: in the process of one source) */
void cmm_parse_finish (CmmInitCompiler * parser, CmmDeclSect * decl_list, string sys_dir, string inp_name)
{
   if (parser->use_ast_templates ())   // sablony v AST
   {
      if (cmm_ti_emit)   // --instances: tela metod z pozadavku jednotek (.ti, bod 7.17)
         for (int k = 0; k < cm_ti_requests.size (); k ++)
         {
            string r = cm_ti_requests.get (k);
            int t1 = (int) r.find ('\t');
            int t2 = (int) r.find ('\t', t1 + 1);
            if (t1 > 0 && t2 > t1)
               parser->ti_request (r.substr (0, t1), r.substr (t1 + 1, t2 - t1 - 1), r.substr (t2 + 1));
         }
      if (cmm_ti_emit) parser->ti_check_hashes ();   // --instances: kontrola ODR (bod 7.18)
      if (cmm_ti_emit)   // --instances: instance funkcnich sablon (radky F, bod 7.20)
         for (int k = 0; k < cm_ti_functions.size (); k ++)
            parser->ti_function_request (cm_ti_functions.get (k));
      parser->tpl_late_definitions ();   // template <class T> bool f (T *); ... f (& x) ... template <class T> bool f (T *) { }
      parser->tpl_explicit_bodies ();   // template class Box <int>; - vsechny metody (bod 7.19)
      parser->tpl_parse_lazy ();   // tela pouzitych metod instanci
      parser->tpl_instantiate_functions (decl_list);
      parser->tpl_parse_lazy ();
      parser->lib_lazy_run ();        // --lib-headers: bodies of inline functions of the headers of the program
      parser->tpl_parse_lazy ();      // (methods of instances their code uses)
      if (cmm_lib_main != "") parser->tpl_bind_values (decl_list);   // (f <T> as a value in those bodies)
      parser->tpl_extern_finish ();   // extern template - jen deklarace (bod 7.19)
      if (! cmm_ti_emit) tpl_ast_drop_unused (decl_list, parser->tpl_inst_names);   // --instances: tela z pozadavku
   }
   parser_checks_finish ();      // kontroly typu a operatoru (bod 7.8) - hlaseni se zdrojovymi jmeny funkci
   parser->ti_finish (inp_name, sys_dir, plain_header (sys_dir));   // --ti: instance do .ti, jen deklarace
   parser_overloads_finish ();   // jmena f__i / _Z1fi, id jmen (bod 7.4)
   if (cmm_ti_emit) parser->ti_drop_others (decl_list);   // --instances: objekt jen s instancemi
   cmm_time ("parse");
}

/* text programu inp_name => deklarace (parser je pripraveny: new_parser nebo setup_parser);
   basic: interpret neumi vyjimky */
CmmDeclSect * cmm_parse_source (CmmInitCompiler * parser, Sequence <string> & incl_dirs, Sequence <string> & defines,
                                string sys_dir, string inp_name, bool basic)
{
   // sablony v hlavnim souboru: rozvinuti v textu (cmm-classes.cc), funkcni sablony
   // potrebuji typy argumentu volani z prvniho pruchodu (CmmTplParser)
   cmm_time (nullptr);
   CmmTplParser first;
   first.incl_dirs = &incl_dirs;
   first.defines = &defines;
   first.sys_dir = sys_dir;
   first.inp_name = inp_name;
   bool rewritten = false;
   string source = cmm_source_text (&first, inp_name, basic, rewritten);

   if (rewritten)
   {
      parser->openString (source);
      parser->setFileName (inp_name);
   }
   else
      parser->open (inp_name);
   parser->include (plain_header (sys_dir));   // hash, sablony (neprekladaji se)
   parser->include (sys_dir + "/cmm.h"); // deklarace behove knihovny
   if (cmm_imacros != "") parser->include (cmm_imacros);   // read first: macros of the host compiler
   parser_operators_reset ();   // operatory v parseru (bod 7.3); ne z pomocneho parsovani range-for / vyjimek
   parser_overloads_reset (sys_dir);   // pretizene funkce v parseru (bod 7.4)
   parser_defaults_reset ();   // implicitni hodnoty v parseru (bod 7.5)
   parser_checks_reset ();     // kontroly typu a operatoru (bod 7.8)
   if (rewritten) cpp_collect_reset ();   // classes of C++ collected by the auxiliary parsing
   parser->nextToken ();
   CmmDeclSect * decl_list = parser->parse_declaration_list ();
   parser->checkEnd ();
   if (cmm_tolerant) return decl_list;   // --uses: the sources are only read
   cmm_parse_finish (parser, decl_list, sys_dir, inp_name);
   return decl_list;
}

CLOSE_NAMESPACE
