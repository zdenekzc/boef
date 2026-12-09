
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
#include "cmm-classes.h" /* resolve_program_late_names */
#include "instr-asm.h" /* generator x86-64 (--pasm) */
#include "dump.h" /* cecko: --dump-decl, --dump-ast (vypisy vnitrniho stavu) */

#ifdef USE_STENCILS
   #include "comp_stencils.h"  /* cecko: comp_stencils.* zatim nejsou */
#endif

OPEN_NAMESPACE

/* ---------------------------------------------------------------------- */

// global variables
string inp_name = "";
string out_name = "";

/* ---------------------------------------------------------------------- */

static void usage ()
{
   err_putln ("Usage: " + get_prog_name () + " [options]... input-file");
   err_putln ("");
   err_putln ("A program for translation of .tt files to .cpp");
   err_putln ("");
   err_putln ("Options:");
   err_putln ("  -h, --header FILENAME       header file name");
   err_putln ("  -c, --code FILENAME         code file name");
   err_putln ("  -o, --output FILENAME       output file name");
   err_putln ("  -D NAME[=VALUE]             makro preprocesoru (--pasm, ...)");
   err_putln ("  -I DIRECTORY                adresar pro #include (--pasm, ...); systemove hlavicky C-- v include vedle cmm.bin");
   err_putln ("  --c2py FILENAME             c2py.cc: preklad do Pythonu (spusteni python3, experiment)");
   err_putln ("  --pasm FILENAME.asm         instr-pasm.cc: seznam instrukci pro pasm (../asm/asmlist.h) => .asm, .o, .lst");
   err_putln ("  --plain-containers          Sequence, Dictionary jako bezne sablony (lib/cmm-containers.h)");
   err_putln ("  --plain-classes             tridy jako struktury a funkce pred generatorem (cls_lower)");
   err_putln ("  --wide-int                  mezivysledky int 64bitove (pasm;");
   err_putln ("                              ulozeni do int dal 4 bajty) - jinak preteceni jako v C");
   err_putln ("  --dump-decl[=uses]          dump.cc: strom deklaraci (=uses: i pouziti jmen a navazane deklarace)");
   err_putln ("  --dump-ast[=NAME]           dump.cc: obecny vypis AST (properties, subitems z cmm_data.cpp);");
   err_putln ("                              =NAME jen trida / funkce (opakovane), filtr dump-filter.inc");
   err_putln ("  --dump-system               dump.cc: i deklarace z vestavenych hlavicek (include vedle cmm.bin)");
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

/* --plain-containers: lib/cmm-containers.h vedle include/ (ne v systemovem adresari -
   deklarace z include/ se neprekladaji, funkce cm_hash_key musi do vystupu) */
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
   for (int k = 0; k < incl_dirs.size (); k++)
      parser->incl_directories.addInclDir (incl_dirs [k]);
   parser->incl_directories.addInclDir (sys_dir, system_incl);
   parser->opt.tolerateIncludes = true; // nenalezene hlavicky <...> se ignoruji (<string>, <cassert>, ...)
   parser->opt.tolerateOnlySystemIncludes = true; // nenalezeny "..." je chyba (jako gcc)

   // Sequence, Dictionary jsou vestavene jako v cparseru (../cmini/ownheaders/containers.h se preskoci)
   parser->symbols.defineSymbol ("__CPARSER__", "1");
   parser->symbols.defineSymbol ("__CMM__", "1");
   parser->symbols.defineSymbol ("__cplusplus", "201103L");   // C-- je podmnozina C++ (#ifdef __cplusplus v hlavickach)
   parser->symbols.defineSymbolWithParams ("__attribute__", "x", "");   // atributy GNU se vynechaji (Qt 2: qDebug (...) __attribute__ ((format ...)))
   if (cmm_wide_int) parser->symbols.defineSymbol ("__CMM_WIDE_INT__", "1");
   if (cmm_plain_containers) parser->symbols.defineSymbol ("__CMM_PLAIN_CONTAINERS__", "1");   // cmm.h bez vestavenych typu
   for (int k = 0; k < defines.size (); k++)
   {
      string d = defines.get (k);
      string::size_type eq = d.find ('=');
      if (eq == string::npos) parser->symbols.defineSymbol (d, "1");
      else parser->symbols.defineSymbol (d.substr (0, eq), d.substr (eq + 1));
   }
   return parser;
}

/* prvni pruchod sablon: parser a typy => argumenty volani funkcnich sablon */
class CmmTplParser : public TplParser
{
public:
   Sequence <string> * incl_dirs;
   Sequence <string> * defines;
   string sys_dir;
   string inp_name;
   CmmDeclSect * parse (string text)
   {
      if (getenv ("CMM_TPL_FIRST") != nullptr)   // ladeni: text prvniho pruchodu sablon
         if (FILE * ff = fopen (getenv ("CMM_TPL_FIRST"), "w"))
         {
            fputs (text.c_str (), ff);
            fclose (ff);
         }
      CmmInitCompiler * parser = new_parser (* incl_dirs, * defines, sys_dir);
      parser->openString (text);
      parser->setFileName (inp_name);
      if (cmm_plain_containers) parser->include (plain_header (sys_dir));
      parser->include (sys_dir + "/cmm.h");
      parser->nextToken ();
      CmmDeclSect * list = parser->parse_declaration_list ();
      parser->checkEnd ();
      resolve_program_late_names (list);
      resolve_types (list);
      return list;
   }
   void deduce (string text, Sequence <string> & keys, Sequence <string> & values) override
   {
      tpl_deduce_calls (parse (text), inp_name, keys, values);
   }
   void throw_types (string text, Sequence <string> & keys, Sequence <string> & values) override
   {
      exc_throw_types (parse (text), inp_name, keys, values);
   }
   void range_fors (string text, Sequence <string> & keys, Sequence <string> & values) override
   {
      range_for_list (parse (text), inp_name, keys, values);
   }
   void used_methods (string text, Sequence <string> & classes, Sequence <string> & result) override
   {
      tpl_used_methods (parse (text), classes, result);
   }
   void cleanup_decls (string text, Sequence <string> & keys, Sequence <string> & values) override
   {
      exc_cleanup_decls (parse (text), inp_name, keys, values);
   }
   CmmItemSect * tree (string text, string & main_file) override
   {
      main_file = inp_name;
      CmmDeclSect * list = parse (text);
      if (getenv ("CMM_NO_OVERLOAD") == nullptr) resolve_overloads (list, sys_dir);   // volana deklarace (prevody argumentu)
      resolve_types (list);
      return list;
   }
};


/* sablony v hlavickach projektu (Qt 2: QArray v qarray.h, QList, QDict ...): tpl_expand
   (cmm-classes.cc) vidi jen text hlavniho souboru.  Prekladova jednotka se proto
   predzpracuje do jednoho textu: tokeny po rozvinuti maker a podminek, hlavicky
   projektu (-I, "...") vlozene, #line "soubor" pro puvodni pozice (envio.cc
   lineDirective); systemove hlavicky C-- (include vedle cmm.bin) zustanou jako
   #include <...>.  header_templates - nektera vlozena hlavicka obsahuje template
   (jen pak cmm_main.cc text pouzije; jinak puvodni cesta beze zmeny). */
static string preprocess_unit (Sequence <string> & incl_dirs, Sequence <string> & defines, string sys_dir,
                               string inp_name, bool & header_templates)
{
   header_templates = false;
   CmmInitCompiler * p = new_parser (incl_dirs, defines, sys_dir);
   p->open (inp_name);
   p->nextToken ();
   string out = "";
   int cur_file = -1;
   int cur_line = 0;
   Dictionary <string, bool> sys_done;
   string sys_prefix = sys_dir + "/";
   while (! p->isEof ())
   {
      int fi = p->getTokenFileInx ();
      int ln = p->getTokenLine ();
      string fn = recallFileName (fi);
      if (fn.substr (0, sys_prefix.length ()) == sys_prefix)
      {
         // systemova hlavicka C-- - jen #include (deklarace a vestavene typy cte parser znovu)
         if (! sys_done.contains (fn))
         {
            sys_done.store (fn, true);
            out += "\n#include <" + fn.substr (sys_prefix.length ()) + ">\n";
            cur_file = -1;
         }
         p->nextToken ();
         continue;
      }
      // #line jen pri zmene souboru (tpl_expand direktivy v tele sablony nedovoli);
      // ve stejnem souboru prazdne radky, navrat (rozvinuti makra) se nevypisuje
      if (fi != cur_file)
      {
         out += "\n#line " + IntToStr (ln) + " \"" + fn + "\"\n";
         cur_file = fi;
         cur_line = ln;
      }
      else if (ln > cur_line)
      {
         while (cur_line < ln)
         {
            out += "\n";
            cur_line ++;
         }
      }
      else
         out += " ";
      if (p->tokenTxt == "template" && fn != inp_name) header_templates = true;
      // oddelovac: cely text podle tokenu (tokenTxt u "..." je jen ".")
      if (p->tokenKind == separatorToken && p->symbol > 0) out += p->conv (p->symbol);
      else out += p->tokenTxt;
      p->nextToken ();
   }
   return out + "\n";
}

/* pozice v predzpracovanem textu (preprocess_unit) => puvodni soubor a radek podle
   posledniho #line pred radkem line (chyby tpl_expand, range_lower) */
static void unit_position (string & text, string & file, int & line)
{
   int cur = 1;
   int mark_line = 0;
   int mark_value = 0;
   string mark_file = "";
   size_t pos = 0;
   while (pos < text.length () && cur < line)
   {
      size_t eol = text.find ('\n', pos);
      if (eol == string::npos) break;
      if (text.substr (pos, 6) == "#line ")
      {
         size_t sp = text.find (' ', pos + 6);
         size_t q1 = text.find ('"', pos + 6);
         size_t q2 = q1 != string::npos ? text.find ('"', q1 + 1) : string::npos;
         if (sp != string::npos && q2 != string::npos && q2 < eol)
         {
            mark_line = cur;
            mark_value = atoi (text.substr (pos + 6, sp - pos - 6).c_str ());
            mark_file = text.substr (q1 + 1, q2 - q1 - 1);
         }
      }
      pos = eol + 1;
      cur ++;
   }
   if (mark_file == "") return;
   file = mark_file;
   line = mark_value + (line - mark_line - 1);
}

/* cely zdrojovy soubor (sablony - cmm-classes.cc tpl_expand) */
string read_source (string name)
{
   string result = "";
   FILE * f = fopen (name.c_str (), "rb");
   if (f == nullptr) return result;
   char buf [4096];
   while (fgets (buf, sizeof (buf), f) != nullptr)
      result = result + buf;
   fclose (f);
   return result;
}

CLOSE_NAMESPACE

USING_NAMESPACE

extern "C" int main (int argc, char * argv [])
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

      // CmmProduct cmm;
      ToCpp cmm;

      string header_name;
      string code_name;
      string pasm_name;
      string py_name;
      Sequence <string> incl_dirs;
      Sequence <string> defines;
      DumpOptions dump;

      // cmm.line_numbers = false;
      // cmm.comments = false;

      for (int i = 1; i < argc; i++)
      {
         string txt = argv [i];

         if (txt == "-o" || txt == "--output")
         {
            if (out_name != "")
               error ("Output file name already defined");
            out_name = next_option (i, argc, argv); // read next option
         }

         else if (txt == "-h" || txt == "--header")
         {
            if (header_name != "")
               error ("Header filename already defined");
            header_name = next_option (i, argc, argv); // read next option
         }

         else if (txt == "-I")
            incl_dirs.add (next_option (i, argc, argv));

         else if (txt == "-D")
            defines.add (next_option (i, argc, argv));   // -D JMENO nebo -D JMENO=hodnota

         else if (txt == "--c2py")
            py_name = next_option (i, argc, argv);

         else if (txt == "--pasm")
            pasm_name = next_option (i, argc, argv);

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

         else if (txt == "--dump-out")
            dump.out_name = next_option (i, argc, argv);

         else if (txt == "--plain-containers")
            cmm_plain_containers = true;   // Sequence, Dictionary jako bezne sablony (lib/cmm-containers.h)
         else if (txt == "--plain-classes")
            cmm_plain_classes = true;   // tridy jako struktury a funkce (cmm-classes.cc cls_lower)
         else if (txt == "--wide-int")
            cmm_wide_int = true;   // mezivysledky int 64bitove (pasm)

         else if (txt == "-c" || txt == "--code")
         {
            if (code_name != "")
               error ("Code filename already defined");
            code_name = next_option (i, argc, argv);
         }

         #if 0
         else if (txt == "-l" || txt == "--line-numbers")
            cmm.line_numbers = true;

         else if (txt == "--no-line-numbers")
            cmm.line_numbers = false;

         else if (txt == "-c" || txt == "--comments")
            cmm.comments = true;

         else if (txt == "--no-comments")
            cmm.comments = false;
         #endif

         else
         {
            if (txt[0] == '-')
               error ("Unknown option");
            if (inp_name != "")
               error ("Input file name already defined");
            inp_name = txt;
         }
      }

      if (inp_name == "") error ("Missing input file name");

      bool instr = pasm_name != "" || py_name != "" || dump.any ();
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

         // sablony v hlavnim souboru: rozvinuti v textu (cmm-classes.cc), funkcni sablony
         // potrebuji typy argumentu volani z prvniho pruchodu (CmmTplParser)
         string source = read_source (inp_name);
         bool rewritten = false;   // text upraven (sablony, vyjimky) => parser cte source
         CmmTplParser first;
         first.incl_dirs = &incl_dirs;
         first.defines = &defines;
         first.sys_dir = sys_dir;
         first.inp_name = inp_name;
         if (getenv ("CMM_PLAIN_CONTAINERS") != nullptr) cmm_plain_containers = true;
         string prelude = "";   // --plain-containers: sablony Sequence, Dictionary z hlavicky
         if (cmm_plain_containers && (source.find ("Sequence") != string::npos || source.find ("Dictionary") != string::npos))
            prelude = read_source (plain_header (sys_dir));
         // sablony z hlavicek projektu => cela prekladova jednotka jako jeden text (#line)
         if (getenv ("CMM_NO_TEMPLATES") == nullptr && getenv ("CMM_NO_UNIT") == nullptr)
         {
            bool header_templates = false;
            string unit = preprocess_unit (incl_dirs, defines, sys_dir, inp_name, header_templates);
            if (header_templates) source = unit;
            if (header_templates && getenv ("CMM_UNIT_OUT") != nullptr)   // ladeni: predzpracovany text
               if (FILE * uf = fopen (getenv ("CMM_UNIT_OUT"), "w"))
               {
                  fputs (unit.c_str (), uf);
                  fclose (uf);
               }
         }
         if (getenv ("CMM_NO_TEMPLATES") == nullptr && (tpl_check (source) || prelude != ""))
         {
            string tpl_err = "";
            int tpl_line = 0;
            int tpl_col = 0;
            string unit_text = source;
            source = tpl_expand (source, &first, tpl_err, tpl_line, tpl_col, prelude);
            if (tpl_err != "")
            {
               string tpl_file = inp_name;
               unit_position (unit_text, tpl_file, tpl_line);   // predzpracovany text (#line)
               error (tpl_err, tpl_file, tpl_line, tpl_col);
            }
            if (getenv ("CMM_TPL_OUT") != nullptr)   // ladeni: text po rozvinuti sablon
               if (FILE * tf = fopen (getenv ("CMM_TPL_OUT"), "w"))
               {
                  fputs (source.c_str (), tf);
                  fclose (tf);
               }
            rewritten = true;
         }
         // for (x : s) nad tridou se size () a operator [] (Sequence pri --plain-containers)
         if (rewritten && range_check (source))
         {
            string r_err = "";
            int r_line = 0;
            int r_col = 0;
            source = range_lower (source, &first, r_err, r_line, r_col);
            if (r_err != "") error (r_err, inp_name, r_line, r_col);
         }
         // try / catch / throw => setjmp / longjmp (cmm-classes.cc exc_lower, cminirt.c)
         if (exc_check (source))
         {
            string exc_err = "";
            int exc_line = 0;
            int exc_col = 0;
            source = exc_lower (source, &first, exc_err, exc_line, exc_col);
            if (exc_err != "") error (exc_err, inp_name, exc_line, exc_col);
            rewritten = true;
         }
         // tridy => struktury a funkce (cmm-classes.cc cls_lower, --plain-classes)
         if (getenv ("CMM_PLAIN_CLASSES") != nullptr) cmm_plain_classes = true;
         if (cmm_plain_classes && cls_check (source))
         {
            string c_err = "";
            int c_line = 0;
            int c_col = 0;
            string lowered = cls_lower (source, &first, c_err, c_line, c_col);
            if (c_err != "") error (c_err, inp_name, c_line, c_col);
            if (lowered != source) { source = lowered; rewritten = true; }
         }
         if (rewritten && getenv ("CMM_TEMPLATE_TEXT") != nullptr) printf ("%s", source.c_str ());

         // generatory: prekladaji deklarace (bez textIO, compileTimeIO)
         CmmInitCompiler * parser = new_parser (incl_dirs, defines, sys_dir);
         if (rewritten)
         {
            parser->openString (source);
            parser->setFileName (inp_name);
         }
         else
            parser->open (inp_name);
         if (cmm_plain_containers) parser->include (plain_header (sys_dir));   // hash, sablony (neprekladaji se)
         parser->include (sys_dir + "/cmm.h"); // vestavene typy Sequence, Dictionary
         parser->nextToken ();
         CmmDeclSect * decl_list = parser->parse_declaration_list ();
         parser->checkEnd ();
         resolve_program_late_names (decl_list);   // tela metod ve tride pred deklaraci polozek
         hoist_nested_classes (decl_list);   // vnorene tridy G::D => G_D na urovni vnejsi tridy
         lower_operators (decl_list);   // tridy C--: a + b => a.operator_add (b), operator_add (a, b)
         lower_global_inits (decl_list);   // int k = f (21); globalne => prirazeni na zacatku main
         resolve_temps (decl_list);   // tridy C--: docasne objekty T (args) => skryte promenne
         if (getenv ("CMM_NO_OVERLOAD") == nullptr) resolve_overloads (decl_list, sys_dir);    // pretizene funkce: jmena podle typu, vyber u volani
         resolve_defaults (decl_list);   // implicitni hodnoty parametru z prototypu do definice
         if (resolve_conversions (decl_list))   // prevodni konstruktor: f ("abc") pro f (string s) => docasny objekt
            resolve_temps (decl_list);
         resolve_types (decl_list);   // typy vyrazu, ktere parser neurcil ((T) x, -x, ?:, ...), polozky vyctu a o.f
         if (lower_conv_operators (decl_list))   // konverzni operatory: int k = a => a.operator_conv_i ()
            resolve_types (decl_list);
         lower_streams (decl_list);   // cout << x << endl;  => printf / dprintf (comp.cc)
         resolve_types (decl_list);   // typy novych uzlu (printf ...)
         resolve_cpp (decl_list);     // tridy C++ (Qt): vyber pretizene funkce a operatoru, typ vysledku
         lower_copy_ctors (decl_list);   // T w (v) => T w = v (trida bez vlastniho kopirovaciho konstruktoru)
         resolve_ctors (decl_list);   // tridy C--: vyber konstruktoru v mistech konstrukce
         if (dump.any ()) dump_run (parser, decl_list, &dump, sys_dir);   // vypisy vnitrniho stavu (dump.cc)

         if (py_name != "")
         {
            ToPy product;
            product.open (py_name);
            product.send_program (decl_list);
            product.close ();
            product.store ();
         }
         if (pasm_name != "") pasm_compile (decl_list, pasm_name, sys_dir);
      }
      else
      {
      // if (out_name == "") error ("Missing output file name");
      if (header_name == "") error ("Missing header file name");
      if (code_name == "") error ("Missing code file name");

      // std::cerr << get_prog_name () << ": " << inp_name << " -> " << out_name << std::endl;
      err_putln (string ("") + get_prog_name () + ": " + inp_name + " -> " + header_name + " " + code_name);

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

      // add generated methods
      #ifdef USE_STENCILS
         textIO (decl_list);
         compileTimeIO (decl_list);
      #endif

      /*
      for (CmmDecl * decl = decl_list->first; decl != nullptr; decl = decl->next)
      {
          cout << "DECL " << decl->item_name << endl;
          CmmSimpleDecl * simple_decl = decl->toSimpleDecl ();
          if (simple_decl != nullptr)
          {
             cout << "SIMPLE DECL " << simple_decl->item_name << endl;
             CmmCompoundStat * body = simple_decl->body;
             if (body != nullptr)
             {
                cout << "FUNCTION BODY " << body << endl;
                // for (CmmDecl * stat = body->body->first; stat != nullptr; stat = stat->next)
                //   cout << "STATEMENT " <<  stat  << endl;
             }
          }
      }
      */

      // open output file
      // cmm.open (out_name);
      cmm.open (header_name);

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

   clearFileNames (); // to prevent strange errors during cleanup

   return err_code;
}
