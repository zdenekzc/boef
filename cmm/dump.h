/* dump.h - vypisy vnitrniho stavu cmm (strom deklaraci, pouziti jmen, AST)

   Text ve stylu C++:  Typ jmeno @soubor:radek:sloupec { vlastnost=hodnota; ... }
   odsazeni 1 mezera na uroven (nejvys 40, hlubsi uzly s predponou [hloubka]),
   odkazy na jine uzly jmenem a polohou (nikdy adresa), poradi podle zdrojaku.
   Prepinace: cmm.bin --dump-ast, --dump-decl, --dump-system, --dump-program, --dump-out. */

#ifndef CMM_DUMP_H
#define CMM_DUMP_H

#include "comp.h"

#include <cstdio>

OPEN_NAMESPACE

/* ---------------------------------------------------------------------- */

const int dump_max_indent = 40;

class DumpOutput
{
public:
   FILE * f;
   int depth;

   DumpOutput () : f (nullptr), depth (0) { }

   void line (string text);   // radka s odsazenim podle depth
   void open (string head);   // "head {", depth ++
   void close ();             // depth --, "}"
};

class DumpOptions
{
public:
   bool decl;                 // --dump-decl
   bool uses;                 // --dump-decl=uses
   bool system;               // --dump-system: i deklarace z vestavenych hlavicek
   bool program;              // --dump-program: jen program, bez knihovnich hlavicek a lib/
   bool ast;                  // --dump-ast[=jmeno]
   Sequence <string> names;   // --dump-ast=jmeno (opakovane)
   string out_name;           // --dump-out soubor (jinak stdout)

   DumpOptions () : decl (false), uses (false), system (false), program (false), ast (false), out_name ("") { }
   bool any () { return decl || ast; }
};

/* vysledek filtru dump-filter.inc */
enum DumpFilter { dumpAll, dumpSkip, dumpSearch };

int dump_filter (CmmBasic * node, int depth);
bool dump_name_match (CmmDecl * d, Sequence <string> * names);

string dump_quote (string s);
string dump_pos (CmmBasic * b);
string dump_qual (CmmDecl * d);
string dump_ref (CmmBasic * b);
string dump_type (CmmType * t);

void dump_declarations (DumpOutput * out, CmmScope * scope, DumpOptions * opt, string sys_dir);
void dump_uses (DumpOutput * out, CmmItemSect * decl_list, DumpOptions * opt, string sys_dir);
bool dump_noise (string prop_name);
void dump_node (DumpOutput * out, string role, CmmBasic * node, DumpOptions * opt);
void dump_ast (DumpOutput * out, CmmItemSect * decl_list, DumpOptions * opt, string sys_dir);
void dump_run (CmmCompiler * parser, CmmItemSect * decl_list, DumpOptions * opt, string sys_dir);
void dump_lowered (CmmDeclSect * decl_list, string file_name, string sys_dir);   // --dump-lowered
extern Dictionary <string, bool> tpl_enum_names;   // names of enums: scalar arguments of templates
// part of a lambda expression as a text: 0 parameters, 1 type of the result, 2 body
string lambda_part_text (CmmLambdaExpr * le, int part, Dictionary <CmmBasic *, string> & prefix, Dictionary <CmmBasic *, string> & whole);
string tpl_instance_text (CmmDecl * inner, string tpl_name, string alias, Sequence <string> & params, Sequence <string> & args);

/* ---------------------------------------------------------------------- */

CLOSE_NAMESPACE

#endif /* CMM_DUMP_H */
