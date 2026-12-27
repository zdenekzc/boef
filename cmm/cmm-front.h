/* cmm-front.h - text programu pred parserem (cmm-front.cc): spolecne pro cmm.bin a qview */

#ifndef CMM_FRONT_H
#define CMM_FRONT_H

#include "comp.h"   // CmmInitCompiler

OPEN_NAMESPACE

string plain_header (string sys_dir);   // lib/cmm-containers.h vedle include/
string read_source (string name);
CmmInitCompiler * new_parser (Sequence <string> & incl_dirs, Sequence <string> & defines, string sys_dir);
void setup_parser (CmmInitCompiler * parser, Sequence <string> & incl_dirs, Sequence <string> & defines, string sys_dir);
void parser_forced_includes (CmmInitCompiler * parser);   // -include FILE

/* text programu inp_name (jednotka, sablony, for ( : ), vyjimky) => deklarace */
CmmDeclSect * cmm_parse_source (CmmInitCompiler * parser, Sequence <string> & incl_dirs, Sequence <string> & defines,
                                string sys_dir, string inp_name, bool basic);


/* parts of cmm_parse_source (cmm --dcl, cmm-app.cc: one process for every source of an application) */
class TplParser;
string cmm_source_text (TplParser * first, string inp_name, bool basic, bool & rewritten);
void cmm_parse_finish (CmmInitCompiler * parser, CmmDeclSect * decl_list, string sys_dir, string inp_name);

CLOSE_NAMESPACE

#endif
