
/* comp-impl.h - helpers shared by the parts of the parser hooks: comp.cc, comp-lib.cc,
   comp-tpl.cc, comp-token.cc, comp-lambda.cc (docs/refactoring.md R12) */

#ifndef COMP_IMPL_H
#define COMP_IMPL_H

OPEN_NAMESPACE

/* comp.cc */
extern CmmCompiler * cmm_nested_parent;   // the parser that makes a parser of the text of a template instance (init_types)
CmmType * strip_reference (CmmType * type);
bool type_spec_const (CmmItem * expr);
void error_at_place (string msg, string file_name, int line, int column);

/* comp-lib.cc */
extern Sequence <int> c_file_state;                           // by file index: 0 = unknown, 1 = no, 2 = a file of C (x.c)
extern Sequence <CmmClass *> lib_wanted_classes;              // classes of the values of expressions in function bodies
extern Dictionary <CmmClass *, bool> lib_wanted_class_set;
extern int lib_optional_depth;                                // > 0: inside a request for an optional instance
int lib_optional_begin ();
void lib_optional_end (int start);
void lib_instance_force (CmmSimpleDecl * inst);
bool lib_stream_class (CmmClass * cls, string prefix, int depth);

/* comp-tpl.cc */
string tpl_full_type_text (CmmType * t);

CLOSE_NAMESPACE

#endif
