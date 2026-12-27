/* cmm-classes.h - pomocne funkce prvni faze prekladu: tridy, typy, deklarace,
   std::string, pretizeni (definice v cmm-classes.cc; pruchody
   resolve_... v comp.cc); pouzivaji vsechny generatory */

#ifndef CMM_CLASSES_H
#define CMM_CLASSES_H

#include <cstring>   // memcpy (CMM_LIB_TRY)
#include "comp.h"
#include "type-rules.h"   // pravidla typu vyrazu, vypocet celociselnych operaci

OPEN_NAMESPACE

CmmClass * base_class (CmmClass * cls);
bool has_vptr (CmmClass * cls);
CmmClass * vptr_root (CmmClass * cls);
CmmClass * intro_class (CmmClass * cls, int inx);
bool decl_has_pointer (CmmSimpleDecl * decl);
CmmClass * class_of_type (CmmType * type);
CmmClass * class_of_ptr (CmmType * type);
CmmClass * class_of_array (CmmType * type, CmmExpr * & lim);
bool c_const_int (CmmExpr * e, long long & v);   // constant expression with sizeof
CmmClass * cpp_array_class (CmmType * type, long long & count);   // T a [n] [m] of a class of C++
bool is_ctor_decl (CmmSimpleDecl * decl);
bool is_conversion_decl (CmmSimpleDecl * decl);
bool is_dtor_decl (CmmSimpleDecl * decl);
bool is_func_decl (CmmSimpleDecl * decl);
CmmClass * member_class (CmmDecl * decl);
bool in_members (CmmDecl * decl);
extern Dictionary <CmmDecl *, bool> cm_local_union_members;   // members of a local anonymous union: local variables
bool is_field (CmmDecl * decl);
bool is_static_field (CmmDecl * decl);
bool is_method (CmmDecl * decl);
/* lower-lifetime.cc: CmmDestroyStat before block ends and jumps, CmmReturnCleanStat;
   the generators keep no destructor stacks of their own (../docs/lifetime-lowering.md, 19) */
void lower_body_function (CmmSimpleDecl * f, CmmClass * cls, bool temps_ctors, bool cond_temps, bool lifetime, bool clean_returns);   // lower-lifetime.cc, the lowering of the body of one function in one walk (cmm-passes.cc)
void lower_originals_reset ();
// the statements of a body as the parser reads them (lower-lifetime.cc, docs/lifetime-lowering.md 22.7)
bool parser_stream_options (CmmSimpleDecl * f, bool cpp, CmmClass * & cls, bool & temps_ctors, bool & cond_temps,
                            bool & lifetime, bool & clean_returns);   // cmm-passes.cc
void parser_stream_head (CmmSimpleDecl * f, CmmClass * cls, bool cpp);
void parser_stream_time (bool start);
void parser_stream_done (CmmSimpleDecl * f);
void parser_lower_added (CmmSimpleDecl * f, CmmItem * st);   // cmm-passes.cc: a statement put into a body that is lowered
void lower_body_added (CmmSimpleDecl * f, CmmClass * cls, CmmItem * st, bool temps_ctors, bool cond_temps, bool lifetime,
                       bool clean_returns);   // lower-lifetime.cc
// foreign-symbols.cc: the symbols of the linked libraries with their demangled names
int foreign_symbols (string prefix, Sequence <string> & demangled, Sequence <string> & mangled, Sequence <bool> & function);
string foreign_declaration (string demangled, string mangled, bool is_static,
                            Sequence <string> & classes, Sequence <bool> & by_value, string & why,
                            bool (* value_class) (string) = nullptr);
bool foreign_has_members (string name);
void * foreign_deleter (char * obj, char * & whole);
int foreign_bases (string cls, Sequence <string> & names, Sequence <long> & offsets);
void foreign_symbols_print (string prefix);
// the properties of Qt read from the headers (lib_qt_annotation, comp-lib.cc)
extern Sequence <CmmClass *> cmm_qt_prop_class;
extern Sequence <string> cmm_qt_prop_name;
extern Sequence <string> cmm_qt_prop_read;
extern Sequence <string> cmm_qt_prop_write;
bool foreign_forward (CmmClass * shell);
void foreign_reset ();                    // comp-foreign.cc: before another program in the same process
bool cmm_readable_file (string name);   // comp-foreign.cc   // comp-foreign.cc: a class made there is a declaration again
void parser_plain_expr (CmmExpr * e);   // comp-lower.cc: the result of the call is not used (a statement)
void hook_stream_function (CmmSimpleDecl * f, bool cpp);
void hook_stream_off (CmmSimpleDecl * f);
void hook_statement (CmmItemSect * list, int next);
void hook_else (CmmItem * s, int next);
void hook_open_function (CmmSimpleDecl * f);
void hook_close_function (CmmSimpleDecl * f);
void hook_open_block (CmmCompoundStat * s);
void hook_close_block (CmmCompoundStat * s);
void hook_open_head (CmmItem * s, int next);
void hook_close_head (CmmItem * s);
void hook_report ();
int hook_depth ();           // the functions that are being read (before a read that can fail)
void hook_cut (int depth);   // after a read that failed
CmmItem * lower_temps_stat (CmmItem * s);
CmmSimpleDecl * typed_decl (string name, CmmType * t, CmmBasic * where);   // skryta promenna typu t (comp-passes.cc)
void run_semantic_passes (CmmItemSect * list, string sys_dir);   // cmm-passes.cc (cmm.bin, IDE)
void run_lowering (CmmItemSect * list, bool cond_temps, bool lifetime, bool clean_returns);   // cmm-passes.cc
void lowering_in_parser (bool cond_temps, bool lifetime, bool clean_returns, bool patterns);   // cmm-passes.cc: lower each function when its body is closed
void parser_lower_shared ();   // cmm-passes.cc: cmm --dcl, the parent before a copy - what the headers wrote down is lowered once
void parser_lower_body (CmmSimpleDecl * d);   // cmm-passes.cc: a body read on demand for a prototype that left the list
void parser_lower_function (CmmSimpleDecl * f, bool cpp);   // cmm-passes.cc (comp.cc on_close_function)
void parser_lower_later (CmmBasic * item, int kind);   // cmm-passes.cc: 0 a declaration, 1 a class, 2 a template - lowered after the parse
void list_semantic_passes ();   // cmm-passes.cc (--list-passes)
void cmm_time (const char * name);   // -ftime-report: doba fazi (cmm-passes.cc)
extern bool cmm_check_imported;   // cpp-common.cc: the check of check_imported_classes in the parser
void parser_check_imported (CmmBasic * b);
void resolve_types (CmmItemSect * list);
void infer_expr_type (CmmExpr * e);
void parser_operators_reset ();                 // operatory v parseru (comp-lower.cc, bod 7.3)
void parser_operator_decl (CmmSimpleDecl * d);
CmmExpr * parser_operator_expr (CmmExpr * e, CmmSimpleDecl * cur_func);
void parser_overloads_reset (string system_dir);   // pretizene funkce v parseru (comp-passes.cc, bod 7.4)
void parser_overload_decl (CmmSimpleDecl * d, bool fixed);
void parser_overload_name (CmmSimpleName * n);
void parser_overload_expr (CmmExpr * e, CmmSimpleDecl * cur_func);
void parser_overloads_finish ();
void parser_defaults_reset ();                   // implicitni hodnoty v parseru (comp-passes.cc, bod 7.5)
void parser_defaults_decl (CmmSimpleDecl * d);
void parser_defaults_call (CmmCallExpr * c);
void parser_conversion_call (CmmCallExpr * call);   // prevodni konstruktory v parseru (comp-lower.cc, bod 7.5)
void parser_conversion_decl (CmmSimpleDecl * d);
void parser_conversion_node (CmmBasic * b, CmmSimpleDecl * func);
void parser_conv_operator_node (CmmBasic * b, CmmSimpleDecl * func);
void parser_checks_reset ();                     // kontroly typu a operatoru (comp-lower.cc, bod 7.8)
void parser_check_node (CmmBasic * b, CmmSimpleDecl * func);
void parser_checks_finish ();
void parser_stream_stat (CmmSimpleStat * st);
bool range_class_ok (CmmClass * cls);
string cm_method_symbol (CmmClass * cls, CmmSimpleDecl * d);
extern Dictionary <CmmSimpleDecl *, string> cm_source_names;
string cm_source_name (CmmSimpleDecl * d);   // zdrojove jmeno funkce (hlaseni)
Sequence <CmmSimpleDecl *> * scope_decls_named (CmmScope * sc, string name, int mode);   // the functions of a scope by name (cmm-classes.cc)
extern int cm_decl_renames;   // counted where item_name of a function changes (scope_decls_named)
void cm_mark_instance (CmmDecl * d);         // instance tridy / funkce sablony
extern Dictionary <CmmDecl *, bool> cm_instance_decls;
void cm_mark_explicit (CmmDecl * d);         // explicitni instance sablony (bod 7.19)
bool cm_explicit_decl (CmmSimpleDecl * d);
string cm_ctor_symbol (CmmClass * cls, int inx, string plain);   // _ZN3BoxC1Ei (bod 7.24)
string cm_unwritten_params (CmmSimpleDecl * d);                   // u3PMi: the parameters of a function whose symbol cannot be written
string cm_dtor_symbol (CmmClass * cls);                          // _ZN3BoxD1Ev
bool cm_weak_decl (CmmSimpleDecl * d);       // slaby globalni symbol (metoda / funkce instance)
extern string cmm_ti_file;                   // --ti SOUBOR (cmm-classes.cc)
extern bool cmm_ti_emit;                     // --instances SOUBOR: zaverecny krok
extern Sequence <string> cm_ti_requests;     // radky M souboru .ti
extern Sequence <string> cm_ti_functions;    // radky F souboru .ti (instance funkcnich sablon)
extern Dictionary <string, string> cm_ti_hash;   // radky C / S: alias => druh \t hash \t jednotka (kontrola ODR)
bool cm_ti_global (CmmSimpleDecl * d);       // metoda instance - globalni symbol v zaverecnem kroku   // jmeno symbolu metody (vsechny backendy)
void parser_cpp_extern (CmmExtern * ext);   // importovane tridy C++ v parseru (comp-passes.cc, bod 7.13)
void parser_cpp_node (CmmExpr * e, CmmSimpleDecl * func, CmmClass * cls);   // for (x : s): trida se size () a operator [] (cmm-classes.cc)   // cout << x (comp-lower.cc, bod 7.9)   // operator int () (comp-lower.cc, bod 7.7)   // typ noveho uzlu z hooku parseru (comp-passes.cc)
void hoist_nested_classes (CmmItemSect * list);   /* class G { struct D {...}; } => struct G_D pred G (comp.cc) */
CmmItem * lower_temps_item (CmmItem * s);   // comp-passes.cc: the temporary objects of one statement of a list (the walk of lower_body_function)
void lower_pattern_decl (CmmBasic * decl);   // comp-passes.cc: a pattern of a template
void copy_ctor_node (CmmBasic * b);   // comp-lower.cc: T w (v) => T w = v, T (v) => v (implicit copy constructor) at one node
void lower_global_inits (CmmItemSect * list);   // comp.cc: int k = f (1); globalne => k = f (1); na zacatku main   // comp.cc: docasne objekty trid C-- => skryte promenne
void resolve_ctors_decl (CmmBasic * decl, CmmClass * cls);
void lower_ctors_decl (CmmBasic * decl, CmmClass * cls);   // comp-passes.cc: copy_ctor_node and the constructors in one walk
void lower_ctors_head (CmmSimpleDecl * f, CmmClass * cls);   // comp-passes.cc: the same for the head of a function, its body statement by statement:
void lower_ctors_stat (CmmBasic * s, CmmSimpleDecl * f, CmmClass * cls);   //   one statement without the statements inside it (the walk of lower_body_function)
void resolve_ctors_class (CmmClass * cls);   // comp.cc: vyber konstruktoru trid C-- v mistech konstrukce   // comp.cc: vyber funkci a operatoru trid C++ (Qt)   // comp.cc: typy vyrazu, ktere parser neurcil
void parser_classes_reset ();                  // comp-lower.cc: the classes for nested-classes (S6)
void parser_class_read (CmmClass * cls);
void parser_globals_reset ();                  // comp-passes.cc: main and global variables for global-inits (S6)
void parser_global_read (CmmSimpleDecl * d);
bool is_pure (CmmSimpleDecl * decl);
CmmItemSect * params_of (CmmSimpleDecl * decl);
bool is_void_param (CmmSimpleDecl * s);
int param_count (CmmSimpleDecl * decl, int & required);
void constructors (CmmClass * cls, Sequence <CmmSimpleDecl *> & result);
CmmSimpleDecl * user_destructor (CmmClass * cls);
CmmSimpleDecl * definition (CmmClass * cls, CmmSimpleDecl * decl);
bool member_needs (CmmClass * cls, bool ctor);
bool needs_ctor (CmmClass * cls);
bool needs_dtor (CmmClass * cls);
CmmSimpleDecl * user_copy_assign (CmmClass * cls);   // its own operator = (const T &)
bool class_needs_assign (CmmClass * cls);            // a = b is not a copy of bytes
void assign_fields (CmmClass * cls, Sequence <CmmSimpleDecl *> & fields);   // its members assigned by their classes
void copy_chain (CmmClass * cls, Sequence <CmmClass *> & chain, CmmClass * & whole);   // the order of the copy of an object
bool field_default_args (CmmSimpleDecl * field, Sequence <CmmExpr *> & args);   // T x = hodnota; ve tride
bool lazy_static (CmmSimpleDecl * d);   // staticka lokalni: inicializace pri prvnim pruchodu (R8)
bool global_needs_dtor (CmmType * type);   // globalni / staticky objekt: jen uzivatelsky destruktor
int virtual_dtor_index (CmmClass * cls);
bool has_dtor_function (CmmClass * cls);
int select_ctor (CmmClass * cls, int args, CmmBasic * where = nullptr, CmmClass * derived = nullptr,
                 Sequence <CmmExpr *> * values = nullptr);   // values: vyber podle typu (pretizeni)
int find_ctor (CmmClass * cls, int args, Sequence <CmmExpr *> * values);   // -1 = neni (bez chyby)
int item_count (CmmItemSect * list);
bool is_lvalue_expr (CmmExpr * expr);
void mark_moved_return (CmmExpr * expr);              // return s; of a local variable - this use of the name is moved
CmmSimpleDecl * moved_result_decl (CmmExpr * expr);   // the name of a hidden variable that is moved into the result
bool aliases_storage (CmmExpr * expr);   // l-hodnota, vysledek reference - kopie, ne presun
bool class_needs_copy (CmmClass * cls);
bool class_is_managed (CmmClass * cls);     // a managed object: its copy and end are code made for the class
bool decl_is_managed (CmmSimpleDecl * decl);
bool value_is_managed (CmmType * type);
CmmSimpleDecl * user_copy_ctor (CmmClass * cls);
CmmSimpleDecl * converting_ctor (CmmClass * cls);
CmmSimpleDecl * converting_ctor_for (CmmClass * cls, CmmExpr * x);   // jen s parametrem, ktery x prijme   // T (x) s jednim parametrem (ne kopirovaci)   // T (const T &) - kopie z l-hodnoty (CM_T_UOBJ)
extern Dictionary <CmmSimpleDecl *, bool> cm_static_impls;   // definice statickych metod mimo tridu
bool is_static_decl (CmmSimpleDecl * decl);
CmmType * strip_ref (CmmType * type);
CmmType * strip_cv (CmmType * type);

/* pretizeni: kody typu a shoda argumentu */
CmmType * ov_strip (CmmType * t);
string ov_code (CmmType * t, bool with_ref);
bool ov_real_type (CmmType * t);   // float, double, long double
bool ov_derived (CmmClass * base, CmmClass * cls);
class SemType;
SemType * ov_sem (CmmType * type);   // the type for the choice of an overload (sem-types.h)
int ov_arg_score (CmmType * param, CmmExpr * arg);
bool ov_has_dots (CmmSimpleDecl * decl);
int ov_score (CmmSimpleDecl * decl, Sequence <CmmExpr *> & args);
string ov_signature (CmmSimpleDecl * decl);
string ov_type_text (CmmType * type);   // int, char *, string, Box (messages)
string ov_params_signature (CmmItemSect * params);

/* typy a deklarace */
CmmType * strip_type (CmmType * type);
CmmExpr * called_pointer (CmmExpr * fp);   // (* f) (x): f; (* p) (x) of a pointer to a pointer: * p
CmmSimpleType * simple_type (CmmType * type);
bool is_char_type (CmmType * type);
bool is_real_type (CmmType * type);
bool is_float_type (CmmType * type);
bool is_unsigned_type (CmmType * type);
bool is_void_type (CmmType * type);
bool is_array_type (CmmType * type);
bool is_pointer_type (CmmType * type);
CmmType * elem_type (CmmType * type);
bool is_ref_decl (CmmSimpleDecl * decl);
CmmExpr * simple_init (CmmSimpleDecl * decl);
CmmType * decl_result_type (CmmSimpleDecl * d);
bool returns_ref (CmmDecl * decl);
void param_list (CmmSimpleDecl * d, Sequence <CmmSimpleDecl *> & result, bool & vararg);
CmmSimpleDecl * called_decl (CmmCallExpr * call);
CmmType * spec_type (CmmType * spec);
extern Dictionary <CmmDecl *, bool> hidden_globals;   // global variables named by ::x where x alone is a local variable
CmmClass * new_class (CmmNewExpr * n);   // the class of new T, new T (args), new T [n]; not of new T *

/* celociselne konstanty; sizeof pocita generator (velikosti typu) */
class ConstSizes
{
public:
   virtual bool size_of (CmmSizeofExpr * e, long long & v) = 0;
   virtual bool wide () { return false; }   // --wide-int: konstanty bez orezani na int
};
long long int_literal (string text);
long long char_literal (string text);   // jako v C: char se znamenkem
bool is_const_spec (CmmExpr * type);
bool enum_item_value (CmmEnumItem * item, long long & v, ConstSizes * sizes);
bool const_int_value (CmmExpr * expr, long long & v, ConstSizes * sizes);

/* A part of a managed object (class_is_managed): a member that is a managed object, an element
   of a member that is an array of them, or a base with its own copy constructor as a whole.
   One list for all generators (docs/options-and-classes-plan.md B4); a generator adds only
   where the part lies - an offset, or the names of the members in C. */
struct ObjPart
{
   CmmClass * cls;          // the class of the part
   CmmClass * owner;        // the class that declares the member
   CmmSimpleDecl * field;   // the member; nullptr: a base as a whole or the object itself (the same place)
   long long index;         // the element of the array; -1: the member itself
   ObjPart * outer;         // class_dtor_parts: the part this one lies in; nullptr: the object
};
void class_parts (CmmClass * cls, Sequence <ObjPart *> & parts, ConstSizes * sizes);   // in the order of the copy
void class_dtor_parts (CmmClass * cls, bool old, Sequence <ObjPart *> & parts, ConstSizes * sizes);   // the destructors that end an object
// c_int_op, c_int_unary, c_int_fit: type-rules.h

/* rozlozeni dat jako v C (x86-64) */
extern bool cmm_wide_int;   // --wide-int: mezivysledky int 64bitove (asm, basic)
string string_literal_bytes (CmmStringValue * sv);
long c_type_size (CmmType * type);
long c_type_align (CmmType * type);
long c_decl_size (CmmSimpleDecl * decl);
long c_decl_align (CmmSimpleDecl * decl);
void c_class_layout (CmmClass * cls);
long c_class_size (CmmClass * cls);
long c_class_data_end (CmmClass * cls);
bool c_bit_field (CmmSimpleDecl * field, long & unit_offset, long & unit_size, long & shift, long & width);   // a member kept as bits: the unit it is read and written through
long c_field_offset (CmmSimpleDecl * field);
long c_vptr_offset (CmmClass * cls);
bool c_sizeof (CmmSizeofExpr * e, long long & v);

/* retezce s pocitanim referenci: vyraz nebo prikaz muze vytvorit docasny retezec */
CmmExpr * copy_init (CmmClass * c, CmmItemSect * params);   // a (x) v inicializaci = kopie objektu

/* prvni pruchod textovych pruchodu (for ( : ), vyjimky): parser nad textem */
class TplParser
{
public:
   virtual void cleanup_decls (string text, Sequence <string> & keys, Sequence <string> & values) { }
   virtual ~TplParser () { }
};
string tpl_ast_mangle (string name, Sequence <string> & args);   // sablony v AST: Box_int
string tpl_ast_arg_text (CmmType * t);                           // text argumentu sablony
string tpl_ast_expr_type (CmmExpr * e, CmmType * & type);         // typ argumentu (odvozeni)
/* library headers (-isystem DIR, comp.cc): C++ headers of a library (Qt) read tolerantly -
   function bodies are skipped, a declaration the parser cannot read is skipped with a warning */
extern Sequence <string> cmm_lib_dirs;
extern Sequence <CmmClass *> cmm_lambda_classes;   // classes made of lambda expressions (comp.cc on_lambda_value)
extern string cmm_lib_main;             // --lib-headers: every file except this one is a library header
bool cmm_c_source ();                   // the compiled source is a source of C (the main file is x.c)
extern string cmm_lib_uses;            // --lib-uses FILE: what the unit needs from g++ (instr-pasm.cc lib_uses_write)
extern string cmm_imacros;             // -imacros FILE: predefined macros of the host compiler (g++ -dM -E)
extern int cmm_lib_skipped;            // number of skipped declarations
extern int cmm_lib_declarations;       // number of declarations read from the library headers
extern int cmm_lib_stray;              // groups of tokens between declarations that start no declaration
extern int cmm_lib_user_dirs;          // number of -isystem directories given by the user
bool cmm_lib_own_file (int file_inx);  // --lib-headers with -isystem: a header of the program itself (not of a -isystem directory)
/* The switches of the command line that are read at many places (cmm_main.cc fills them from
   cmm_options; docs/env-options.md). They were environment variables before 2026-12-23. */
struct CmmSwitches
{
   bool time = false;          // -ftime-report: the time of each phase on stderr (cmm_time)
   bool verbose = false;       // -v: every skipped declaration and every function that is not compiled
   string lang = "";           // -x c, -x c++: the language of the source (default: by its suffix)
   bool nostdinc = false;      // -nostdinc: the directory include beside cmm.bin is not searched
   Sequence <string> includes; // -include FILE: read before the first line of the source, in this order
   string load = "";           // --load LIB (list divided by ':'): libraries for --basic, --llvm (dlopen)
   bool pasm_text = false;     // --pasm-text: pasm reads the printed text (phase 1), not the nodes
   bool qt4_connect = false;   // --qt4-connect: connect with a lambda the way of Qt 4, with Qt 5 too
   bool lib_vtables = false;   // --lib-vtables: --lib-classes writes the virtual tables too (lines V)
   bool dcl_only = false;      // --dcl-only: --dcl stops after the declarations are written (tests)
   bool check_lowering = false; // --check-lowering: count the functions the lowering left
   bool check_types = false;   // --check-types: the types of the parser against resolve_types (sem-types.cc)
   string tpl_first = "";      // --dump-tpl-first FILE: the text of the first pass of the templates
   bool tpl_text = false;      // --dump-tpl-text: the source after the rewriting of the text, on stdout
   // parts switched off (to find a fault)
   string classes = "";           // --classes=headers|plugin|clang: the source of the declarations of a library
   bool no_lazy_bodies = false;   // -fno-lazy-bodies: every body of an instance of a class template at once
   bool no_lazy_members = false;  // -fno-lazy-members: every member of an instance at once (library headers)
   bool no_lib_values = false;    // -fno-lib-values: the default values of members in library headers as before
   bool no_array_arg = false;
   string list_symbols = "";          // --list-symbols PREFIX (foreign-symbols.cc)
   bool foreign_symbols = false;      // --basic: a member that is not declared is looked for among the linked symbols (comp-foreign.cc)
   bool no_foreign_symbols = false;   // -fno-foreign-symbols
   bool no_stream_lowering = false;   // -fno-stream-lowering: a body is lowered at its close, not statement by statement     // -fno-array-arg: an array argument is not a pointer to its first element
   // --debug=NAME,...: traces on stderr
   bool dbg_lambda = false;         // lambda: connect with a lambda
   bool dbg_lambda_text = false;    // lambda-text: the text made for a lambda and for a connect
   bool dbg_app = false;            // app: the units of --dcl
   bool dbg_tpl_text = false;       // tpl-text: the text of each instance of a template
   bool dbg_tpl_call = false;       // tpl-call: the deduction for a call of a function template
   bool abi_layout = false;         // the classes of the source are laid out by the Itanium C++ ABI (c_abi_layout)
   bool no_abi_layout = false;      // -fno-abi-layout
   bool no_one_class = false;       // -fno-one-class
   bool one_class = false;          // -fone-class: with --lib-headers a class of the compiled source is a class of C++ as one of a header (B5)
   bool abi_bits = false;           // with abi_layout: a class with bit fields too - the generator reads and writes them as bits (c_bit_field)
   bool named_cpp_return = false;   // --lib-headers with pasm: return s; of a local object of a class of C++ is marked (return_named) - the generator makes s in the place of the result
   bool dbg_layout = false;         // layout: the layout of a class of the source against the one of the ABI
   bool dbg_typeinfo = false;       // typeinfo: QTypeInfo that is not known
   bool dbg_overload = false;       // overload: the function chosen for each call
   bool dbg_hooks = false;          // hooks: the statements of a body by the hooks of the parser against its tree
};
extern CmmSwitches cmm_sw;     // comp-lib.cc

extern bool cmm_pic;                   // --pic: an object for a shared library (implies --far-externs)
extern bool cmm_far_externs;           // --far-externs: addresses of extern symbols through the GOT (a module of a kernel, loaded far from it)
extern bool cmm_lib_inline_all;        // --lib-inline: also the inline functions of the library headers are compiled by cmm
bool cmm_lib_lazy_file (int file_inx); // a header whose inline functions are read on demand
bool cmm_lib_file (int file_inx);
/* A check of the whole program that finds an error in the body of a function of a header read
   on demand: the body is dropped (the function stays a call of the library), no error.
   CMM_LIB_TRY (d, statement): statement visits the body of d */
extern Dictionary <CmmSimpleDecl *, bool> cmm_lib_lazy_read;   // functions with bodies read on demand (comp.cc)
void cmm_lib_drop_body (CmmSimpleDecl * d);
#define CMM_LIB_TRY(d, statement) \
   if (cmm_lib_lazy_read.contains (d)) \
   { \
      jmp_buf cm_try_jump; \
      memcpy (cm_try_jump, error_jump, sizeof (jmp_buf)); \
      bool cm_try_ready = error_jump_ready; \
      disable_error_messages (); \
      error_jump_ready = true; \
      bool cm_try_ok = false; \
      if (setjmp (error_jump) == 0) { statement; cm_try_ok = true; } \
      memcpy (error_jump, cm_try_jump, sizeof (jmp_buf)); \
      error_jump_ready = cm_try_ready; \
      enable_error_messages (); \
      if (! cm_try_ok) cmm_lib_drop_body (d); \
   } \
   else { statement; }      // the file is in one of cmm_lib_dirs
void cmm_lib_report ();                // summary of the skipped declarations
/* --uses FILE (comp.cc): the sources of a program are only read, tolerantly like the library
   headers (a declaration or a statement that cannot be read is skipped), and the declarations
   of the library headers used by the sources are written to FILE */
extern bool cmm_tolerant;
extern int cmm_src_items;              // declarations and statements read from the sources
extern int cmm_src_skipped;            // ... and skipped
void cmm_uses_write (string file_name);
extern bool cmm_import_classes;   // --import-classes: importovane tridy C++ (Qt, g++ - plugin gcc)

/* vyjimky (cmm-classes.cc): try / catch / throw => setjmp / longjmp (cminirt.c) */
bool exc_check (string text);
string exc_strip (string text);   // --lib-headers: try / catch as with -fno-exceptions
bool range_check (string text);
string range_lower (string text, TplParser * parser, string & err, int & err_line, int & err_col);
void exc_throw_types (CmmItemSect * list, string main_file, Sequence <string> & keys, Sequence <string> & values);
void exc_cleanup_decls (CmmItemSect * list, string main_file, Sequence <string> & keys, Sequence <string> & values);
string exc_lower (string text, TplParser * parser, string & err, int & err_line, int & err_col);

CLOSE_NAMESPACE

#endif // CMM_CLASSES_H
