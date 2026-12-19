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
void lower_lifetime (CmmItemSect * list, bool clean_returns);
void lower_cond_temps (CmmItemSect * list);
CmmItem * lower_temps_stat (CmmItem * s);
CmmSimpleDecl * typed_decl (string name, CmmType * t, CmmBasic * where);   // skryta promenna typu t (comp-passes.cc)
void run_semantic_passes (CmmItemSect * list, string sys_dir);   // cmm-passes.cc (cmm.bin, IDE)
void run_lowering (CmmItemSect * list, bool cond_temps, bool lifetime, bool clean_returns);   // cmm-passes.cc
void list_semantic_passes ();   // cmm-passes.cc (--list-passes)
void cmm_time (const char * name);   // CMM_TIME=1: doba fazi (cmm-passes.cc)
void check_imported_classes (CmmItemSect * list);   // bez --import-classes: trida C++ => chyba (cpp-common.cc)
void resolve_overloads (CmmItemSect * list, string system_dir);   // comp.cc: pretizene funkce
void resolve_defaults (CmmItemSect * list);   // comp.cc: implicitni hodnoty parametru z prototypu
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
extern bool cmm_weak_instances;              // --weak-instances (cmm-classes.cc)
void cm_mark_instance (CmmDecl * d);         // instance tridy / funkce sablony
extern Dictionary <CmmDecl *, bool> cm_instance_decls;
void cm_mark_explicit (CmmDecl * d);         // explicitni instance sablony (bod 7.19)
bool cm_explicit_decl (CmmSimpleDecl * d);
bool cm_local_member (CmmClass * cls, CmmSimpleDecl * decl, CmmSimpleDecl * defn);   // metoda instance mimo tridu - v souboru
string cm_ctor_symbol (CmmClass * cls, int inx, string plain);   // --mangle=itanium: _ZN3BoxC1Ei (bod 7.24)
string cm_dtor_symbol (CmmClass * cls);                          // _ZN3BoxD1Ev
bool cm_weak_decl (CmmSimpleDecl * d);       // slaby globalni symbol (metoda / funkce instance)
bool cm_local_instance (CmmSimpleDecl * d);  // instance funkcni sablony bez --weak-instances: static
extern string cmm_ti_file;                   // --ti SOUBOR (cmm-classes.cc)
extern bool cmm_ti_emit;                     // --instances SOUBOR: zaverecny krok
extern Sequence <string> cm_ti_requests;     // radky M souboru .ti
extern Sequence <string> cm_ti_functions;    // radky F souboru .ti (instance funkcnich sablon)
extern Dictionary <string, string> cm_ti_hash;   // radky C / S: alias => druh \t hash \t jednotka (kontrola ODR)
bool cm_ti_global (CmmSimpleDecl * d);       // metoda instance - globalni symbol v zaverecnem kroku   // jmeno symbolu metody (vsechny backendy)
void parser_cpp_extern (CmmExtern * ext);   // importovane tridy C++ v parseru (comp-passes.cc, bod 7.13)
void parser_cpp_node (CmmExpr * e, CmmSimpleDecl * func, CmmClass * cls);   // for (x : s): trida se size () a operator [] (cmm-classes.cc)   // cout << x (comp-lower.cc, bod 7.9)   // operator int () (comp-lower.cc, bod 7.7)   // typ noveho uzlu z hooku parseru (comp-passes.cc)
void hoist_nested_classes (CmmItemSect * list);   /* class G { struct D {...}; } => struct G_D pred G (comp.cc) */
void lower_operators (CmmItemSect * list);   /* a + b => a.operator_add (b) - tridy C-- (comp.cc) */
void lower_streams (CmmItemSect * list);     /* cout << ... => printf (comp.cc) */
void resolve_cpp (CmmItemSect * list);
void resolve_temps (CmmItemSect * list);
bool resolve_conversions (CmmItemSect * list);   // comp.cc: f ("abc") pro f (string s) => f (string ("abc"))
bool lower_conv_operators (CmmItemSect * list);
void check_operators (CmmItemSect * list);   /* objekt tridy C-- bez operatoru => chyba (comp-lower.cc) */
void check_types (CmmItemSect * list);       /* pocet a typy argumentu, prirazeni (comp-lower.cc) */
void lower_copy_ctors (CmmItemSect * list);   // comp.cc: T w (v) => T w = v (implicitni kopirovaci konstruktor)   // comp.cc: operator int () - int k = a => int k = a.operator_conv_i ()
void lower_global_inits (CmmItemSect * list);   // comp.cc: int k = f (1); globalne => k = f (1); na zacatku main   // comp.cc: docasne objekty trid C-- => skryte promenne
void resolve_ctors (CmmItemSect * list);   // comp.cc: vyber konstruktoru trid C-- v mistech konstrukce   // comp.cc: vyber funkci a operatoru trid C++ (Qt)   // comp.cc: typy vyrazu, ktere parser neurcil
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
bool aliases_storage (CmmExpr * expr);   // l-hodnota, vysledek reference - kopie, ne presun
bool class_needs_copy (CmmClass * cls);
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
bool ov_integral (string c);
bool ov_real (string c);
bool ov_derived (CmmClass * base, CmmClass * cls);
int ov_arg_score (CmmType * param, CmmExpr * arg);
bool ov_has_dots (CmmSimpleDecl * decl);
int ov_score (CmmSimpleDecl * decl, Sequence <CmmExpr *> & args);
string ov_signature (CmmSimpleDecl * decl);
string ov_code_text (string code);   // i => int, Pc => char *, S => string (hlaseni)
string ov_params_signature (CmmItemSect * params);

/* typy a deklarace */
CmmType * strip_type (CmmType * type);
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
long c_field_offset (CmmSimpleDecl * field);
long c_vptr_offset (CmmClass * cls);
bool c_sizeof (CmmSizeofExpr * e, long long & v);

/* retezce s pocitanim referenci: vyraz nebo prikaz muze vytvorit docasny retezec */
CmmExpr * copy_init (CmmClass * c, CmmItemSect * params);   // a (x) v inicializaci = kopie objektu

/* prvni pruchod textovych pruchodu (for ( : ), vyjimky, --plain-classes): parser nad textem */
class TplParser
{
public:
   virtual void throw_types (string text, Sequence <string> & keys, Sequence <string> & values) { }
   virtual void cleanup_decls (string text, Sequence <string> & keys, Sequence <string> & values) { }
   virtual void range_fors (string text, Sequence <string> & keys, Sequence <string> & values) { }
   virtual CmmItemSect * tree (string text, string & main_file) { return nullptr; }   // --plain-classes
   virtual ~TplParser () { }
};
string tpl_ast_mangle (string name, Sequence <string> & args);   // sablony v AST: Box_int
string tpl_ast_arg_text (CmmType * t);                           // text argumentu sablony
void tpl_ast_drop_unused (CmmItemSect * list, Sequence <string> & classes);   // tela nepouzitych metod
string tpl_ast_expr_type (CmmExpr * e, CmmType * & type);         // typ argumentu (odvozeni)
void tpl_used_methods (CmmItemSect * list, Sequence <string> & classes, Sequence <string> & result);
extern bool cmm_mangle_itanium;   // --mangle=itanium (cmm-classes.cc)
/* library headers (-isystem DIR, comp.cc): C++ headers of a library (Qt) read tolerantly -
   function bodies are skipped, a declaration the parser cannot read is skipped with a warning */
extern Sequence <string> cmm_lib_dirs;
extern Sequence <CmmClass *> cmm_lambda_classes;   // classes made of lambda expressions (comp.cc on_lambda_value)
extern string cmm_lib_main;             // --lib-headers: every file except this one is a library header
extern string cmm_lib_uses;            // --lib-uses FILE: what the unit needs from g++ (instr-pasm.cc lib_uses_write)
extern string cmm_imacros;             // -imacros FILE: predefined macros of the host compiler (g++ -dM -E)
extern int cmm_lib_skipped;            // number of skipped declarations
extern int cmm_lib_declarations;       // number of declarations read from the library headers
extern int cmm_lib_stray;              // groups of tokens between declarations that start no declaration
extern int cmm_lib_user_dirs;          // number of -isystem directories given by the user
bool cmm_lib_own_file (int file_inx);  // --lib-headers with -isystem: a header of the program itself (not of a -isystem directory)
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
extern bool cmm_rc_string;      // --rc-string: trida nad cm_string (lib/cmm-string-rc.h)

/* vyjimky (cmm-classes.cc): try / catch / throw => setjmp / longjmp (cminirt.c) */
bool exc_check (string text);
string exc_strip (string text);   // --lib-headers: try / catch as with -fno-exceptions
void range_for_list (CmmItemSect * list, string main_file, Sequence <string> & keys, Sequence <string> & values);
bool range_check (string text);
string range_lower (string text, TplParser * parser, string & err, int & err_line, int & err_col);
void exc_throw_types (CmmItemSect * list, string main_file, Sequence <string> & keys, Sequence <string> & values);
void exc_cleanup_decls (CmmItemSect * list, string main_file, Sequence <string> & keys, Sequence <string> & values);
string exc_lower (string text, TplParser * parser, string & err, int & err_line, int & err_col);

/* tridy jako struktury a funkce (cmm-classes.cc, --plain-classes): v textu za vyjimkami */
extern bool cmm_plain_classes;
bool cls_check (string text);
string cls_lower (string text, TplParser * parser, string & err, int & err_line, int & err_col);

CLOSE_NAMESPACE

#endif // CMM_CLASSES_H
