/* cmm-app.h - an application compiled in one run of cmm (cmm --dcl FILE, cmm-app.cc,
   docs/app-dcl.md): the headers of the libraries are read once for all the sources, the
   declarations the sources use are written to FILE and read from it the next time */

#ifndef CMM_APP_H
#define CMM_APP_H

#include "comp.h"

OPEN_NAMESPACE

extern bool cmm_app_on;        // cmm --dcl: several sources, one process for each (a copy of the one with the headers)
extern bool cmm_app_track;     // the real headers are read: declarations know their top level declaration, uses are recorded
extern bool cmm_app_capture;   // ... in the process that reads the headers: the text of the declarations is kept
extern bool cmm_app_scan;      // the headers a source includes are looked for: the text of the program is left out
extern int cmm_app_cur_unit;   // the top level declaration of a shared header that is being read (0: none)

/* hooks of the parser (comp.cc) */
void cmm_app_token (CmmCompiler * p);                 // a token of the lexer was read
int cmm_app_unit_begin (CmmCompiler * p);             // a top level declaration starts with the current token: its number
void cmm_app_unit_end (int unit, CmmCompiler * p, CmmItem * result, int skipped);   // skipped: declarations skipped inside
void cmm_app_unit_head ();                            // the declaration is a specialization of a template: its name was read
void cmm_app_unit_member (int class_unit);            // the declaration defines a member of a class declared before
void cmm_app_block_open (string text);                // namespace N {, extern "C" {
void cmm_app_block_close (CmmCompiler * p);
void cmm_app_hit (int unit);                          // a declaration of this unit was found by its name, or is needed
void cmm_app_use (int unit);                          // a declaration of this unit is used by the code (selected, called, its body read)
int cmm_app_unit_of (CmmItem * item);                 // the unit of a declaration (0: none)
bool cmm_app_program_file (int file_inx);             // text of the program (not a shared header, not the text of the driver)
string cmm_app_include (CmmCompiler * p, string from, string name);   // #include: the name, "" = already read
void cmm_app_pragma (CmmCompiler * p, string word, int number);       // #pragma cmm_app WORD NUMBER
void cmm_app_skipped (int file, int line, int col);   // a declaration of a header was skipped after an error

/* the driver (cmm_main.cc) */
extern int cmm_app_jobs;            // --dcl-jobs N: sources compiled at the same time
extern Sequence <string> cmm_app_shared_dirs;   // --dcl-shared DIR: the headers of the program in DIR are shared too
extern string cmm_app_main_name;   // the name of the text of the driver (cmm_lib_main in the process with the headers)

/* compiles the sources; returns only in the process of one source, with its declarations */
CmmDeclSect * cmm_app_parse (CmmInitCompiler * & parser, Sequence <string> & sources, string dcl_name, string out_dir,
                             Sequence <string> & incl_dirs, Sequence <string> & defines, string sys_dir,
                             string signature, bool full);
string cmm_app_source ();              // the source of this process
string cmm_app_output (string ext);    // the name of an output file of this process (ext: ".asm", ".uses", ...)
void cmm_app_finish (int err_code);    // the end of the process of one source (does not return there)

void cmm_lib_file_reset ();            // comp.cc: the kinds of the files depend on the main file

CLOSE_NAMESPACE

#endif
