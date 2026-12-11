/* cmm-front.h - text programu pred parserem (cmm-front.cc): spolecne pro cmm.bin a qview */

#ifndef CMM_FRONT_H
#define CMM_FRONT_H

#include "comp.h"   // CmmInitCompiler

OPEN_NAMESPACE

string plain_header (string sys_dir);   // lib/cmm-containers.h vedle include/
string read_source (string name);
CmmInitCompiler * new_parser (Sequence <string> & incl_dirs, Sequence <string> & defines, string sys_dir);
void setup_parser (CmmInitCompiler * parser, Sequence <string> & incl_dirs, Sequence <string> & defines, string sys_dir);

/* text programu inp_name (jednotka, sablony, for ( : ), vyjimky, --plain-classes) => deklarace */
CmmDeclSect * cmm_parse_source (CmmInitCompiler * parser, Sequence <string> & incl_dirs, Sequence <string> & defines,
                                string sys_dir, string inp_name, bool basic);

CLOSE_NAMESPACE

#endif
