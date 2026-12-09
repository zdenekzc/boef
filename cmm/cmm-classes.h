/* cmm-classes.h - pomocne funkce prvni faze prekladu: tridy, typy, deklarace,
   std::string a kontejnery, pretizeni (definice v cmm-classes.cc; pruchody
   resolve_... v comp.cc); pouzivaji vsechny generatory */

#ifndef CMM_CLASSES_H
#define CMM_CLASSES_H

#include "comp.h"

OPEN_NAMESPACE

CmmClass * base_class (CmmClass * cls);
bool has_vptr (CmmClass * cls);
CmmClass * vptr_root (CmmClass * cls);
CmmClass * intro_class (CmmClass * cls, int inx);
bool is_string_class (CmmClass * cls);
bool is_string_type (CmmType * type);
bool is_container_name (string name);
bool is_container_class (CmmClass * cls);
CmmTemplateName * cont_of_typespec (CmmItem * type);
bool decl_has_pointer (CmmSimpleDecl * decl);
CmmTemplateName * cont_of_decl (CmmDecl * decl, bool & ptr);
bool is_seq (CmmTemplateName * tn);
CmmTemplateArg * template_arg (CmmTemplateName * tn, int inx);
bool arg_is_string (CmmTemplateName * tn, int inx);
CmmTemplateName * cont_of_expr (CmmExpr * expr, bool & ptr);
bool is_string_elem (CmmExpr * expr);
bool is_string_temp (CmmExpr * expr);
bool is_str_expr (CmmExpr * expr);
string to_string_runtime (CmmCallExpr * call);
CmmClass * class_of_type (CmmType * type);
CmmClass * class_of_ptr (CmmType * type);
CmmClass * class_of_array (CmmType * type, CmmExpr * & lim);
bool is_ctor_decl (CmmSimpleDecl * decl);
bool is_conversion_decl (CmmSimpleDecl * decl);
bool is_dtor_decl (CmmSimpleDecl * decl);
bool is_func_decl (CmmSimpleDecl * decl);
CmmClass * member_class (CmmDecl * decl);
bool in_members (CmmDecl * decl);
bool is_field (CmmDecl * decl);
bool is_static_field (CmmDecl * decl);
bool is_method (CmmDecl * decl);
void resolve_program_late_names (CmmItemSect * list);   // comp.cc: jmena v telech metod ve tride
void resolve_late_names (CmmBasic * item, CmmClass * cls);   // comp.cc: jedno telo
void resolve_overloads (CmmItemSect * list, string system_dir);   // comp.cc: pretizene funkce
void resolve_defaults (CmmItemSect * list);   // comp.cc: implicitni hodnoty parametru z prototypu
void resolve_types (CmmItemSect * list);
void hoist_nested_classes (CmmItemSect * list);   /* class G { struct D {...}; } => struct G_D pred G (comp.cc) */
void lower_operators (CmmItemSect * list);   /* a + b => a.operator_add (b) - tridy C-- (comp.cc) */
void lower_streams (CmmItemSect * list);     /* cout << ... => printf (comp.cc) */
void resolve_cpp (CmmItemSect * list);
void resolve_temps (CmmItemSect * list);
bool resolve_conversions (CmmItemSect * list);   // comp.cc: f ("abc") pro f (string s) => f (string ("abc"))
bool lower_conv_operators (CmmItemSect * list);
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
bool field_owns_value (CmmSimpleDecl * field);
bool member_needs (CmmClass * cls, bool ctor);
bool needs_ctor (CmmClass * cls);
bool needs_dtor (CmmClass * cls);
bool global_needs_dtor (CmmType * type);   // globalni / staticky objekt: jen uzivatelsky destruktor
int virtual_dtor_index (CmmClass * cls);
bool has_dtor_function (CmmClass * cls);
int select_ctor (CmmClass * cls, int args, CmmBasic * where = nullptr, CmmClass * derived = nullptr,
                 Sequence <CmmExpr *> * values = nullptr);   // values: vyber podle typu (pretizeni)
int find_ctor (CmmClass * cls, int args, Sequence <CmmExpr *> * values);   // -1 = neni (bez chyby)
bool is_lvalue_expr (CmmExpr * expr);
bool aliases_storage (CmmExpr * expr);   // l-hodnota, prvek kontejneru (get, last) - kopie, ne presun
bool owned_place (CmmExpr * e);   // polozka, prvek kontejneru, *p - retezec vlastni hodnotu (cm_assign)
bool class_needs_copy (CmmClass * cls);
CmmSimpleDecl * user_copy_ctor (CmmClass * cls);
CmmSimpleDecl * converting_ctor (CmmClass * cls);   // T (x) s jednim parametrem (ne kopirovaci)   // T (const T &) - kopie z l-hodnoty (CM_T_UOBJ)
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
bool c_int_op (CmmKind kind, long long a, long long c, CmmType * ltype, CmmType * rtype, CmmType * result,
               bool wide, long long & v);
long long c_int_unary (CmmKind kind, long long a, CmmType * type, bool wide);
long long c_int_fit (long long v, CmmType * type);

/* rozlozeni dat jako v C (x86-64) */
extern bool cmm_wide_int;   // --wide-int: mezivysledky int 64bitove (pasm)
string string_literal_bytes (CmmStringValue * sv);
string c_cont_kind (CmmType * t);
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
bool str_temps (CmmBasic * node);
CmmExpr * copy_init (CmmClass * c, CmmItemSect * params);   // a (x) v inicializaci = kopie objektu

/* sablony (cmm-classes.cc): rozvinuti v textu hlavniho souboru pred prekladem */
class TplParser   // prvni pruchod (cmm_main.cc): typy argumentu volani funkcnich sablon
{
public:
   virtual void deduce (string text, Sequence <string> & keys, Sequence <string> & values) { }
   virtual void throw_types (string text, Sequence <string> & keys, Sequence <string> & values) { }
   virtual void cleanup_decls (string text, Sequence <string> & keys, Sequence <string> & values) { }
   virtual void used_methods (string text, Sequence <string> & classes, Sequence <string> & result) { }
   virtual void range_fors (string text, Sequence <string> & keys, Sequence <string> & values) { }
   virtual CmmItemSect * tree (string text, string & main_file) { return nullptr; }   // --plain-classes
   virtual ~TplParser () { }
};
bool tpl_check (string text);
void tpl_used_methods (CmmItemSect * list, Sequence <string> & classes, Sequence <string> & result);
void tpl_deduce_calls (CmmItemSect * list, string main_file, Sequence <string> & keys, Sequence <string> & values);
string tpl_expand (string text, TplParser * parser, string & err, int & err_line, int & err_col, string prelude = "");
extern bool cmm_plain_containers;   // --plain-containers: Sequence, Dictionary jako bezne sablony (lib/cmm-containers.h)

/* vyjimky (cmm-classes.cc): try / catch / throw => setjmp / longjmp (cminirt.c) */
bool exc_check (string text);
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
