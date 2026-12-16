
/* comp.h */

#ifndef __PROG_COMP_H__
#define __PROG_COMP_H__

#include "cmm_parser.hpp"   // gram: CmmCompiler : CmmParser (jako cecko)

OPEN_NAMESPACE

typedef CmmBasic_kind CmmKind;
inline string kind_to_str (CmmKind kind) { return toBasic_kind (kind); }

string get_simple_name (CmmBasic * qual_name);
string get_short_name (CmmName * qual_name);
string get_name (CmmName * qual_name);

// typedef CmmItem CmmType;

typedef CmmItemSect CmmDeclSect;

/* ---------------------------------------------------------------------- */

const int intInx = 1;
const int unsignedIntInx = 2;
const int longInx = 3;
const int unsignedLongInx = 4;
const int floatInx = 5;
const int doubleInx = 6;
const int pointerInx = 7;
const int charPtrInx = 8;
const int stringInx = 9;
const int unknownInx = 10;

bool is_string (CmmType * type);
int get_type_number (CmmExpr * expr);

/* --------------------------------------------------------------------- */

class CmmCompiler;

/* odlozene telo metody ve tride (CmmCompiler::on_open_function, parse_deferred) */
struct CmmDeferredBody
{
   CmmSimpleDecl * decl;
   InputItem * pos;                  // prvni token tela ({ nebo : seznamu konstruktoru)
   Sequence <CmmClass *> chain;      // tridy od nejvnejsi (rozsahy pro telo)
   bool init;                        // = hodnota polozky (ne telo)
   Sequence <CmmScope *> scopes;     // --lib-headers, body of a header read on demand: the scopes around the function
   CmmCompiler * owner;              // parser s tokeny tela (telo metody instance sablony na pozadani)
   CmmClass * inst;                  // nejvnejsi trida (instance) - nove instance pred ni
};

class CmmCompiler : public CmmParser
{
private:
   bool remember_constructor;
   bool remember_tilda;
   CmmTemplate * pending_template;   // template <...> pred deklaraci tridy (on_template_params)
   int search_depth;                 // searchScope v bazich (cyklus)
   bool remember_destructor;
   bool remember_global;
   bool remember_leading;

   // bool using_modern_cast;
   // bool cast_import;

protected:
   bool allow_conversion;            // konverzni operator operator T () (import.bin)
   DisplayStack display;
   Dictionary <string, CmmTemplateInstance *> template_instances;
   Dictionary <string, bool> template_tpl_params;    // template <template <class> class F> - F <...> is a template name
   Dictionary <string, bool> template_type_params;   // jmena typovych parametru sablon (template <class T>) => typ

public:
   CmmNamespace * global_scope;
   CmmDeclSect  * global_declarations;

   CmmSimpleType * shortType;
   CmmSimpleType * unsignedShortType;

   CmmSimpleType * intType;
   CmmSimpleType * unsignedIntType;

   CmmSimpleType * longType;
   CmmSimpleType * unsignedLongType;

   CmmSimpleType * floatType;
   CmmSimpleType * doubleType;

   CmmSimpleType * voidType;
   CmmSimpleType * boolType;

   CmmSimpleType * charType;
   CmmSimpleType * unsignedCharType;
   CmmSimpleType * signedCharType;

   CmmPointerDeclarator * charPtrType;
   CmmSimpleName * stringType;

public:
   CmmCompiler ();
   void init_types ();
   void on_declaration_list (CmmItemSect * decl_list) override;
   void parse_global_declarations ();

   /* rename */

   StringDictionary rename_dict;
   void rename (string old_name, string new_name);

   /* editor support */

   virtual void selectColor (CmmDecl * decl, string color_table = "") { }
   virtual void selectIcon (CmmDecl * decl, string icon_name) { }

   virtual void markDefn (CmmDecl * decl) { }
   virtual void markUsage (CmmBasic * item, CmmDecl * decl);   // --uses: library declarations used by the sources
   virtual void markOutline (CmmDecl * decl) { }
   virtual void markTooltip (CmmDecl * decl, string text) { }
   virtual void markOwner (CmmDecl * decl) { }   // declaration in an owner block (item_place)

   virtual void openCompletion (CmmDecl * decl, bool outside = false) { }
   virtual void closeCompletion (CmmDecl * decl, bool outside = false) { }

   virtual void openRegion (CmmDecl * decl) { }
   virtual void closeRegion () { }

   /* scope */

   void enter (CmmDecl * item);
   void enterIntoScope (CmmScope * scope, CmmDecl * item);

   void openScope (CmmScope * scope);
   void closeScope ();

   CmmDecl * searchScope (CmmScope * scope, string name);
   CmmDecl * lookup (string name);

   void registerScope (CmmScope * scope, string name, CmmScope * item);
   void lookupItemAndOwner (string name, CmmDecl * & result, CmmScope * & owner);

   CmmScope * createLocalScope ();
   void openLocalScope (CmmItem * cond = nullptr);
   void closeLocalScope ();

   void on_expr (CmmExpr * expr) override;
   void on_declarator (CmmDeclarator * declarator); // override

   /* namespace */

   void on_namespace (CmmNamespace * ns) override;
   void on_open_namespace (CmmNamespace * ns) override;
   void on_close_namespace (CmmNamespace * ns) override;

   /* class */

   void on_class (CmmClass * cls) override;
   void on_open_class (CmmClass * cls) override;
   void on_close_class (CmmClass * cls) override;
   void on_member_initializer (CmmMemberInitializer * initializer) override;

   /* enumeration type */

   void on_enum (CmmEnum * decl) override;
   void on_open_enum (CmmEnum * decl) override;
   void on_enum_item (CmmEnumItem * decl) override;
   void on_close_enum (CmmEnum * decl) override;

   /* typedef */

   void on_typedef (CmmTypedef * decl) override;

   /* using */

   void on_using (CmmUsing * using_declaration) override;

   /* simple declaration */

   void on_simple_declaration (CmmSimpleDecl * simple_decl) override;
   void on_added_declaration (CmmDeclSect * decl_list) override;
   void on_simple_item (CmmSimpleDecl * simple_decl) override;
   void on_parameter_item (CmmSimpleDecl * simple_decl) override;
   CmmItemSect * constructor_parameters (CmmSimpleDecl * decl);
   void enter_parameter_list (CmmItemSect * parameters);
   bool parameter_item = false;  // cecko: parametr - do rozsahu az v enter_parameters
   void on_simple_declarator (CmmDeclarator * declarator) override;
   void on_open_function_params (CmmFunctionDeclarator * decl) override;
   void on_close_function_params (CmmFunctionDeclarator * decl) override;
   Sequence <bool> params_scope;   // on_open_function_params otevrel rozsah tridy
   CmmNamespace * reopened_namespace;   // on_namespace => on_open_namespace: znovu otevreny prostor jmen

   void search_original_method (CmmClass * above, CmmSimpleDecl * simple_item);

   /* function */

   void on_open_function (CmmSimpleDecl * simple_declaration) override;
   void on_close_function (CmmSimpleDecl * simple_declaration) override;

   /* odlozene parsovani tel metod a konstruktoru ve tride (jako C++: telo vidi celou tridu) -
      on_open_function si poznamena pozici a telo preskoci, on_close_class nejvnejsi tridy
      se k telum vrati (RewindInput::mark / rewind); CMM_NO_DEFER=1 vypne */
   Sequence <CmmDeferredBody *> deferred;
   Dictionary <CmmSimpleDecl *, bool> deferred_pending;   // telo zatim preskocene
   Sequence <CmmClass *> class_stack;   // otevrene tridy (on_open_class / on_close_class)
   int func_depth;                      // otevrene funkce (telo se cte)
   int defer_on;                        // -1 = nezjisteno, 0 = CMM_NO_DEFER, 1 = zapnuto
   /* sablony v AST (CMM_AST_TEMPLATES=1, docs/superpowers/specs/2026-12-05-templates-ast-design.md):
      instance tridy pri Box <int> - vzor vypsany pres product (dump.cc tpl_instance_text),
      zparsovany vnorenym parserem se stejnym globalnim rozsahem */
   CmmCompiler * tpl_root;                        // vnoreny parser: hlavni parser (seznam, registr)
   int ast_templates;                             // -1 = nezjisteno
   Dictionary <string, CmmClass *> tpl_inst;      // registr instanci (jen v tpl_root)
   Sequence <string> tpl_inst_names;              // jmena instanci v poradi vzniku
   Dictionary <string, string> tpl_inst_args;     // instance tridy => argumenty (\t) - odvozeni Box <T>
   Dictionary <string, CmmSimpleDecl *> tpl_func_inst;   // instance funkci
   Sequence <CmmSimpleDecl *> tpl_member_defs;    // metody sablon trid definovane mimo tridu (Box <T>::f)
   Sequence <CmmTemplate *> tpl_member_tpl_defs;  // sablony metod sablon trid mimo tridu (bod 7.23)
   void tpl_member_tpl_instance (CmmTemplate * outer, string inst_name);
   int tpl_depth;                                 // otevrene template <...> (vnorene sablony)
   Dictionary <string, string> tpl_inst_pattern;  // instance tridy => jmeno sablony
   Dictionary <string, CmmClass *> tpl_fwd;       // instance of a template that is only declared yet: its forward class
   Sequence <string> tpl_fwd_names;
   void tpl_complete_forward (CmmClass * pattern);
   void lib_late_defaults (CmmClass * cls);   // names of members in default values of parameters   // the template is defined: the instances used before
   Dictionary <string, long> tpl_inst_hash;       // instance => hash textu vzoru (kontrola ODR v .ti)
   void tpl_hash_add (string alias, string text);
   Sequence <string> tpl_spec_names;              // uplne specializace trid (radky S v .ti)
   Sequence <CmmSimpleDecl *> tpl_func_insts;     // instance funkcnich sablon (ne metod) - radky F v .ti
   Dictionary <CmmSimpleDecl *, CmmSimpleDecl *> tpl_func_pattern_of;
   Dictionary <CmmSimpleDecl *, string> tpl_func_args_of;   // argumenty (\t)
   Dictionary <CmmSimpleDecl *, long> tpl_func_hash;
   void tpl_member_instance (CmmSimpleDecl * def, string inst_name);
   CmmClass * tpl_member_class (CmmSimpleDecl * def);
   void tpl_template_params (CmmTemplate * t, Sequence <string> & params, Sequence <string> & defaults);
   string tpl_arg_value (CmmTemplateArg * a);
   CmmSimpleDecl * tpl_function_instance (CmmSimpleDecl * pattern, Sequence <string> & args, CmmItem * before);
   bool tpl_unify (CmmType * pt, CmmType * at, string at_text, Sequence <string> & params, Dictionary <string, string> & bind, CmmTemplateName * leaf);
   bool tpl_call (CmmCallExpr * call, CmmItem * top);
   bool tpl_exact_plain (CmmSimpleDecl * first, CmmCallExpr * call);   // bod 7.23
   Dictionary <string, string> tpl_fn_types;   // function types of template arguments => typedef names
   string tpl_call_arg_type (CmmExpr * e, CmmType * & at);   // type of an argument (also a temporary object)
   Dictionary <string, bool> tpl_func_names;      // (koren) jmena funkcnich sablon - rychly test v tpl_call
   bool tpl_deduce (CmmSimpleDecl * pattern, CmmTemplateName * tn, CmmCallExpr * call, Sequence <string> & args);
   bool tpl_deduce_decl (CmmSimpleDecl * pattern, CmmTemplateName * tn, CmmFunctionDeclarator * fd, Sequence <string> & args);
   int tpl_specificity (CmmSimpleDecl * pattern);
   CmmItemSect * parse_nested_members (string text, string file_name, CmmClass * cls);
   string tpl_spec_name;                          // jmeno sablony specializovane tridy (Info)
   CmmItem * tpl_spec_decl;                       // on_template_declaration: uplna specializace
   bool tpl_explicit_spec (CmmTemplate * t);
   bool tpl_class_specialization (CmmClass * cls);
   bool tpl_function_specialization (CmmSimpleDecl * decl, CmmDeclarator * declarator);
   void tpl_instantiate_functions (CmmDeclSect * list);
   bool use_ast_templates ();
   void tpl_instantiate_class (CmmTemplateName * tn);
   string tpl_instantiate_class_args (CmmClass * pattern, Sequence <string> & args);   // jmeno instance nebo ""
   /* castecne specializace (bod 7.21): template <class T> class Box <T *> - trida dostane jmeno
      Box__cm_partial_N, pri instanci se argumenty porovnaji s jejimi vzory (text) */
   Sequence <CmmClass *> tpl_partials;            // (koren)
   Dictionary <CmmClass *, CmmClass *> tpl_partial_primary;
   Dictionary <CmmClass *, string> tpl_partial_args;   // vzory argumentu (text, oddelene " , ")
   int tpl_partial_count;
   bool tpl_class_partial (CmmClass * cls);
   bool tpl_partial_member (CmmSimpleDecl * def, CmmTemplate * t);
   bool tpl_uses_param (string text);
   CmmClass * tpl_partial_of_member (CmmSimpleDecl * def, CmmTemplate * t, CmmClass * primary);   // bod 7.26
   void tpl_partial_member_instance (CmmSimpleDecl * def, string inst_name);
   Sequence <CmmSimpleDecl *> tpl_partial_member_defs;     // (koren) metody castecnych specializaci mimo tridu
   Dictionary <CmmSimpleDecl *, CmmClass *> tpl_partial_member_of;
   Dictionary <string, CmmClass *> tpl_inst_partial;       // (koren) instance => castecna specializace
   Dictionary <string, string> tpl_inst_partial_args;      // instance => argumenty specializace (\t)
   CmmSimpleDecl * tpl_instance_member (CmmSimpleDecl * def);   // Box <int>::get (bod 7.22)
   void tpl_member_specialization (CmmSimpleDecl * def, CmmSimpleDecl * m);
   void tpl_member_explicit (CmmSimpleDecl * m);
   void tpl_member_template_explicit (CmmSimpleDecl * def, CmmSimpleDecl * m);   // bod 7.27
   Dictionary <CmmClass *, bool> tpl_member_spec;   // (koren) instance se specializovanou metodou
   Sequence <CmmSimpleDecl *> tpl_explicit_members; // (koren) template int Box <short>::id ();
   string tpl_partial_text (CmmType * type_spec, CmmDeclarator * declarator);
   CmmClass * tpl_choose_partial (CmmClass * pattern, Sequence <string> & args, Sequence <string> & bound);
   /* explicitni instance (bod 7.19): template class Box <int>; template int sq <int> (int);
      extern template ... - jen deklarace v jednotce */
   bool tpl_extern_pending;                       // extern bez jazyka pred template (on_open_extern)
   bool tpl_extern;                               // prave ctena deklarace je extern template
   int tpl_explicit_count;                        // jmena cm_explicit_N deklaraci explicitnich instanci
   Sequence <CmmDecl *> tpl_explicit_list;        // (koren) explicitni instance - tela vsech metod
   Sequence <CmmDecl *> tpl_extern_list;          // (koren) extern template - jen deklarace
   bool tpl_explicit_inst (CmmTemplate * t);
   bool tpl_class_explicit (CmmClass * cls);
   bool tpl_function_explicit (CmmSimpleDecl * decl, CmmDeclarator * declarator);
   void tpl_explicit_mark (CmmDecl * inst);
   void tpl_explicit_bodies ();                   // po parsovani: tela metod explicitnich instanci
   void tpl_extern_finish ();                     // po parsovani: extern template => bez tel
   CmmDeclSect * parse_nested (string text, string file_name, bool lazy = false);
   Dictionary <CmmClass *, string> lib_spec_args;   // specializations of library headers: the text of their arguments
   Sequence <CmmScope *> nested_extra_scopes;   // parse_nested: scopes searched after the global one (the outermost first)
   void nested_scopes_of (CmmDecl * pattern);    // the namespaces and classes around a template of a library header
   bool defer_body (CmmSimpleDecl * decl);
   void on_pick () override;
   void track_token ();
   bool constructor_node (CmmSimpleDecl * decl);
   bool is_deferred_body (CmmSimpleDecl * decl) override;   // cmm.g: telo preskocene
   void on_initializer (CmmSimpleDecl * decl) override;     // = hodnota polozky ve tride
   void on_open_ctor_params (CmmConstructorDeclarator * decl) override { param_depth ++; }
   void on_close_ctor_params (CmmConstructorDeclarator * decl) override { param_depth --; }
   int param_depth;                     // seznam parametru (funkce i konstruktoru)
   bool is_deferred_init (CmmSimpleDecl * decl) override;   // cmm.g: hodnota preskocena
   Dictionary <CmmSimpleDecl *, bool> deferred_init;
   void skip_body ();
   void parse_deferred ();
   /* tela metod instanci sablon na pozadani (bod 7 planu, rychlost): podparser instance tridy
      obycejne metody nepreskoci jen docasne - telo se zparsuje, az na metodu ukaze nejake jmeno */
   bool lazy_bodies;                                        // podparser instance tridy
   Dictionary <CmmSimpleDecl *, CmmDeferredBody *> lazy_of; // (koren) telo zatim nezparsovane
   Sequence <CmmSimpleName *> lazy_names;                   // (koren) jmena ke kontrole
   int lazy_scanned;
   CmmClass * lazy_before;                                  // (koren) nove instance pred tuto tridu
   void parse_lazy_body (CmmDeferredBody * d);
   void tpl_parse_lazy ();                                  // po parsovani: tela pouzitych metod
   void add_global (CmmItem * item);                        // instance do seznamu deklaraci
   bool ti_eligible (string alias, string main_file);       // .ti (bod 7.17): instance z hlavicek
   Dictionary <int, bool> ti_files;                         // hlavicky pro zaverecny krok (radky H)
   void ti_finish (string main_file, string sys_dir, string lib_header);
   void ti_request (string alias, string name, string sig);
   void ti_drop_others (CmmItemSect * list);
   void ti_check_hashes ();                                 // --instances: ODR proti hlavickam
   bool ti_args_ok (string args, string main_file);         // typy argumentu z hlavicek
   long ti_full_hash (long base, string args);              // + rozlozeni trid argumentu (bod 7.28)
   void ti_function_request (string line);                  // --instances: radka F (bod 7.20)
   CmmSimpleDecl * ti_find_pattern (CmmItemSect * list, string file, int line, int col, string name, int & count);

   bool all_value_parameters (CmmFunctionDeclarator * func_spec);
   Sequence <CmmExpr*> value_parameters (CmmFunctionDeclarator * func_spec);
   void enter_parameters (CmmSimpleDecl * func);

   /* declarators */

   CmmDeclarator * get_basic_declarator (CmmDeclarator * declarator);
   CmmFunctionDeclarator * get_function_declarator (CmmDeclarator * declarator);

   string get_constructor_name (CmmItem * type_spec);
   CmmName * get_declarator_name (CmmDeclarator * declarator);
   CmmTemplateInstance * get_template_instance (CmmType * type_spec);

   void copy_declarator_name (CmmDecl * target, CmmDeclarator * declarator);
   void copy_declarator_location (CmmDecl * target, CmmDeclarator * declarator);
   void clear_declarator (CmmDeclarator * declarator);

   string get_type_description (CmmType * type);

   /* types */

   void on_type_name (CmmTypename * expr) override;
   void on_const_specifier (CmmConstSpecifier * expr) override;
   void on_volatile_specifier (CmmVolatileSpecifier * expr) override;
   void on_middle_decl_specifier (CmmDeclSpec * expr) override;
   void on_decl_specifier (CmmDeclSpec * expr) override;
   void on_simple_type (CmmSimpleType * expr) override;

   void check_type (CmmBasic * basic);
   CmmType * type_from_decl (CmmDecl * decl);
   CmmType * type_from_expr (CmmItem * expr);
   CmmType * declared_type (CmmItem * type_spec, CmmDeclarator * declarator);
   CmmType * get_declarator_type (CmmType * init_type, CmmDeclarator * declarator);

   /* statements */

   bool is_simple_stat (CmmItem * expr) override;
   bool is_label_stat (CmmItem * expr) override;
   void on_stop_class (CmmClass * cls) override;
   bool is_with_stat (CmmItem * expr) override;

   void on_open_with_stat (CmmWithStat * stat) override;
   void on_close_with_stat (CmmWithStat * stat) override;

   void on_simple_statement (CmmSimpleStat * stat) override;

   void on_open_compound_statement (CmmCompoundStat * stat) override;
   void on_close_compound_statement (CmmCompoundStat * stat) override;

   void on_open_if_statement (CmmIfStat * stat) override;
   void on_close_if_statement (CmmIfStat * stat) override;

   void on_open_while_statement (CmmWhileStat * stat) override;
   void on_close_while_statement (CmmWhileStat * stat) override;

   void on_open_for_statement (CmmForStat * stat) override;
   void on_close_for_statement (CmmForStat * stat) override;

   void on_open_switch_statement (CmmSwitchStat * stat) override;
   void on_close_switch_statement (CmmSwitchStat * stat) override;

   /* declarations */

   bool isScope (CmmDecl * obj);
   bool isClass (CmmDecl * obj);
   bool isNamespaceOrClass (CmmBasic * obj);
   bool isTypeObject (CmmDecl * obj);

   /* names - identifiers */

   void on_simple_name (CmmSimpleName * simple_name) override;
   void on_base_name (CmmName * qual_name) override;

   /* template */

   bool is_template_name (CmmName * qual_name) override;
   void on_template_declaration (CmmTemplate * decl) override;
   void on_template_params (CmmTemplate * decl) override;
   void on_template_name (CmmTemplateName * qual_name) override;
   void on_cont_name (CmmCompoundName * qual_name) override;
   void on_start_member_item (CmmDeclSect * param) override;

   /* expression */

   bool is_expression (CmmItem * expr) override;
   bool is_binary_expression (CmmExpr * expr) override;
   // bool is_value_parameter (CmmItem * expr) override;
   void on_middle_bit_not_expr (CmmBitNotExpr * expr) override;
   void on_bit_not_expr (CmmBitNotExpr * expr) override;
   bool is_postfix_expression (CmmExpr * expr) override;
   void convert_conversion_decl (CmmSimpleDecl * d);
   CmmDeclarator * fix_member_pointer (CmmDeclarator * top);   // int (T::*mf) (int) => int (*mf) (T *, int)   // operator T () => T operator_conv_<kod> ()
   void getToken () override;                  // cecko: posledni tokeny (functional_cast_context)
   Sequence <string> tok_hist;                 // kruhovy zasobnik 16 tokenu
   Sequence <int> tok_syms;                    // symbols of the same tokens (<< and < have the same text)
   int recent_symbol (int back);               // 0 = current token
   int tok_pos;
   Sequence <int> tok_cond;                    // 1 => ':' uzavira '?' (tok_hist stejny index)
   int cond_open;                              // pocet otevrenych '?' v prikazu
   string recent_token (int back);             // 0 = aktualni token
   bool functional_cast_context ();            // int (x) - pretypovani, ne deklarace
   bool is_cast_expression (CmmExpr * expr) override;
   bool is_constructor (CmmItem * expr) override;
   CmmClass * get_class ();
   CmmClass * enclosing_class ();
   CmmSimpleDecl * last_simple_decl = nullptr;
   void on_open_simple_declaration (CmmSimpleDecl * item) override;
   void on_continue_declaration (CmmSimpleDecl * item) override;

   /* names - identifiers */

   void copy_location (CmmBasic * target, CmmBasic * source);
   void clear_declaration (CmmName * qual_name);
   void copy_name_location (CmmBasic * target, CmmName * qual_name);
   void copy_style (CmmDecl * target, CmmDecl * source);

   /* identifier */

   void on_ident_expr (CmmName * expr) override;

   /* field */

   void field (CmmAccessExpr * expr, bool ptr);
   void on_field_expr (CmmFieldExpr * expr) override;
   void on_ptr_field_expr (CmmPtrFieldExpr * expr) override;

   /* postfix expression */

   void mark_lvalue (CmmExpr * expr);
   void inc_dec_value (CmmExpr * result, CmmExpr * expr, bool pre, bool inc);

   void on_post_inc_expr (CmmPostIncExpr * expr) override;
   void on_post_dec_expr (CmmPostDecExpr * expr) override;
   void on_int_value (CmmIntValue * expr) override;
   void on_real_value (CmmRealValue * expr) override;
   void on_char_value (CmmCharValue * expr) override;
   void on_string_value (CmmStringValue * expr) override;
   void on_this_expr (CmmThisExpr * expr) override;
   void on_subexpr_expr (CmmSubexprExpr * expr) override;
   void on_index_expr (CmmIndexExpr * expr) override;
   void on_call_expr (CmmCallExpr * expr) override;
   void on_modern_cast_expr (CmmModernCastExpr * expr) override;
   void on_typeid_expr (CmmTypeidExpr * expr) override;

   /* unary expression */

   void on_inc_expr (CmmIncExpr * expr) override;
   void on_dec_expr (CmmDecExpr * expr) override;
   void on_deref_expr (CmmDerefExpr * expr) override;
   void on_addr_expr (CmmAddrExpr * expr) override;
   void on_plus_expr (CmmPlusExpr * expr) override;
   void on_minus_expr (CmmMinusExpr * expr) override;
   void on_log_not_expr (CmmLogNotExpr * expr) override;
   void on_sizeof_expr (CmmSizeofExpr * expr) override;
   void on_allocation_expr (CmmNewExpr * expr) override;
   void on_deallocation_expr (CmmDeleteExpr * expr) override;
   void on_throw_expr (CmmThrowExpr * expr) override;

   #if 0
   void on_cast_formula (CmmCastExpr * expr) override;
   #endif

   /* binary expression */

   void on_binary_expr (CmmExpr * e) override;
   void on_new_expr (CmmExpr * & e) override;   // novy uzel vyrazu jednou (gram execute_on_new)
   bool in_template_pattern ();
   CmmSimpleDecl * current_function ();
   bool in_cpp_extern ();
   bool in_extern_language ();
   int extern_lang_depth;   // extern "C" / "C++" { ... } (on_open_extern)
   int extern_cpp_depth;    // extern "C++" { ... }
   int extern_c_depth;      // extern "C" { ... } (cpp-lib.cc: the symbol is the plain name)
   void on_open_extern (CmmExtern * ext) override;
   void on_close_extern (CmmExtern * ext) override;
   /* library headers (-isystem, cmm_lib_dirs): each declaration is read under its own error
      handler (cmm.g virtual_parse); after an error the declaration is skipped */
   int lib_decl_depth;      // open declarations of the library headers
   int lib_spec_count;      // names of skipped specializations (X__cm_lib_spec_N)
   /* class Outer::Inner { ... } - definition of a nested class outside of the outer class */
   void on_class_qualifier (CmmClass * cls) override;
   Dictionary <CmmClass *, CmmScope *> class_outer;   // class => scope given by the qualifier
   CmmScope * class_qualifier;                        // scope of the qualifier read so far
   bool lib_in_friend ();
   Dictionary <CmmClass *, bool> lib_skipped_spec;
   Dictionary <CmmClass *, string> lib_spec_name;   // specialization => name of the template
   Dictionary <string, CmmClass *> lib_full_specs;  // "X<A,B>" (no spaces) => full specialization template <> class X <A, B>
   void on_class_name (CmmClass * cls) override;
   bool is_skipped_spec (CmmClass * cls) override;
   /* template arguments X < a, b >: for each open list the number of open brackets inside it;
      at level 0 the tokens > and , end an argument and >> is read as > > */
   Sequence <int> angle_stack;
   bool angle_split;        // the second > of >> is the next token
   int lib_tpl_params = 0;  // library header: depth of < > of template <class A, class B> (class is a keyword there)
   /* library header: inline namespace N { ... } - the token after inline is read ahead; when it
      is not namespace, it is returned by the next getToken */
   Sequence <int> pq_symbol;     // tokens read ahead (queue), delivered by the next getToken calls
   Sequence <int> pq_kind;
   Sequence <string> pq_txt;
   Sequence <string> pq_val;
   Sequence <int> pq_sym;
   Sequence <int> pq_file;
   Sequence <int> pq_line;
   Sequence <int> pq_col;
   int pq_pos;                   // next token of the queue
   void pq_push ();              // current token to the end of the queue
   void pq_load (int inx);       // token of the queue becomes current
   int last_symbol;         // symbol of the previous token (track_token)
   bool alignas_pending;    // alignas right after { of a class that is not open yet (on_open_class)
   bool template_keyword;   // X::template rebind <T> - the keyword was left out, the next name is a template
   bool inline_namespace;   // the namespace that is being read is inline: its names belong to the parent
   string inline_ns_pending = "";            // its name, until the block is opened
   Sequence <string> inline_ns_open;          // one item for every open namespace block: the name of an inline one, or ""
   bool angle_level ();     // the current token is directly in a template argument list
   void on_open_template_list (CmmTemplate * decl) override;
   void on_close_template_list (CmmTemplate * decl) override;
   bool lib_declarator_ahead ();   // T (* f) (...), T (C::* m) (...) after a type name
   void on_open_template_args (CmmTemplateArgSect * args) override;
   void on_close_template_args (CmmTemplateArgSect * args) override;
   bool lib_guard ();
   CmmItem * lib_parse (int rule);   // 0 = declaration, 1 = member of a class, 2 = statement
   void lib_skip_declaration ();
   void lib_skip_strays (bool member);
   CmmItem * parse_stat () override;
   bool lib_body_skipped (CmmSimpleDecl * decl);
   /* --lib-headers: bodies of the inline functions of the headers of the program (not of the
      -isystem directories) are read when code of the unit uses them (lib_lazy_run) */
   Dictionary <CmmSimpleDecl *, CmmDeferredBody *> lib_lazy_of;
   Dictionary <CmmClass *, bool> lib_lazy_classes;        // classes whose constructors, destructor and virtual methods were asked for
   Dictionary <CmmClass *, bool> lib_spec_used;            // (root) full specializations that are instances already
   bool lib_kept_program_body = false;                     // in the body of a static function of a header of the program
   Dictionary <int, bool> lib_kept_name_inx;               // lazy_names at these indexes: names of such bodies
   int lib_lazy_live = -1;                                 // lazy_names from this index: names of the bodies read on demand
   void lib_member_value (CmmDeferredBody * d);            // T * p = nullptr; in a class of a header
   void lib_lazy_record (CmmSimpleDecl * decl);
   void lib_lazy_parse (CmmSimpleDecl * decl);
   void lib_lazy_body (CmmDeferredBody * d);
   bool lib_tpl_body_wanted (CmmSimpleDecl * decl);
   bool lib_is_operator (CmmSimpleDecl * d);
   // methods of class templates defined outside of the class: their instances on demand (comp.cc)
   Sequence <CmmSimpleDecl *> lib_pend_defs;              // (root) the definition (pattern), nullptr: done
   Sequence <string> lib_pend_insts;                      // (root) ... and the instance of the class
   Dictionary <string, bool> lib_pend_keys;               // (root) "instance\tname" of the pending ones
   bool lib_member_deferred (CmmSimpleDecl * def, string inst_name);
   void lib_member_demand (CmmClass * inst, string name);
   void lib_lazy_class (CmmClass * cls, int depth);
   void lib_lazy_run ();
   bool lib_keep_body (CmmSimpleDecl * decl);
   int tpl_const_match (CmmSimpleDecl * pattern, CmmCallExpr * call);   // tie of overloaded templates: T * / const T *   // static inline function or function template of a header
   int tpl_class_match (CmmSimpleDecl * pattern, CmmCallExpr * call);   // parameters of class types against the arguments
   Dictionary <CmmSimpleDecl *, bool> lib_skipped_bodies;
   CmmItem * parse_declaration () override;
   CmmItem * parse_member_item () override;
   void sema_call_args (CmmCallExpr * call);
   void range_auto_type (CmmSimpleDecl * d);
   void lib_operator_template (CmmBinaryExpr * b);
   CmmExpr * lib_stream_function (string symbol, CmmExpr * a1, CmmExpr * a2, CmmBasic * where, CmmSimpleDecl * func);
   CmmExpr * lib_stream_operator (CmmBinaryExpr * b, CmmSimpleDecl * func);
   void lib_cond_object (CmmExpr * e, CmmSimpleDecl * func);          // c ? "text" : object => c ? T ("text") : object
   CmmExpr * lib_member_operator (CmmExpr * e, CmmSimpleDecl * func);   // a == b => a.compare (b) == 0 (std::string)   // s << list: instance of an operator template
   void lib_member_param_types (CmmSimpleDecl * f, CmmClass * cls);   // T::f (Mode m): types of the class
   void lib_member_statements (CmmClass * cls);   // library header: struct { ... } x; as a member
   void sema_conv_node (CmmBasic * b);
   void on_do_stat (CmmDoStat * stat) override;
   void on_return_stat (CmmReturnStat * stat) override;
   void on_member_initializer_end (CmmMemberInitializer * initializer) override;
   void binary_expr_value (CmmBinaryExpr * expr);

   /* custom modifications */

   virtual void custom_namespace (CmmNamespace * ns) { }

   virtual void custom_class (CmmClass * cls) { }
   virtual void custom_open_class (CmmClass * cls) { }
   virtual void custom_stop_class (CmmClass * cls) { }

   virtual void custom_simple_item (CmmSimpleDecl * simple_item) { }
   virtual void custom_attributes (CmmBasic * decl) { }

   virtual void custom_open_function (CmmSimpleDecl * simple_item) { }
   virtual void custom_close_function (CmmSimpleDecl * simple_item) { }

   virtual void custom_open_with_stat (CmmWithStat * stat) { }
   virtual void custom_close_with_stat (CmmWithStat * stat) { }

   virtual void custom_unknown_name (CmmSimpleName * simple_name, CmmDecl * & result_decl) { }
   virtual void custom_base_name (CmmName * qual_name) { }

   virtual void custom_binary (CmmExpr * expr, int inx) { }
   virtual void custom_relation (CmmExpr * expr) { }

   virtual void custom_assign (CmmBinaryExpr * expr) { }
   virtual void custom_call (CmmExpr * expr) { }
   virtual void custom_field (CmmFieldExpr * expr) { }
   virtual void custom_ptr_field (CmmPtrFieldExpr * expr) { }

   // virtual void custom_type_specifiers (type_spec, result type) { }

   virtual void custom_simple_statement (CmmSimpleStat * stat) { }
   virtual void custom_statement (CmmDecl * target, CmmStat * stat) { }
};

/* ---------------------------------------------------------------------- */

class CmmInitCompiler : public CmmCompiler
{
public:
   CmmScope * openSearchOnlyScope (CmmDecl * decl);
   CmmClass * openAccessScope (CmmSimpleDecl * access_var, CmmExpr * access_expr);

   void custom_simple_item (CmmSimpleDecl * simple_item) override;
   void variable_initialization (CmmSimpleDecl * simple_item);

   void custom_open_function (CmmSimpleDecl * simple_item) override;
   void custom_close_function (CmmSimpleDecl * simple_item) override;

   void open_variable_init_block (CmmSimpleDecl * simple_item);
   void close_variable_init_block (CmmSimpleDecl * simple_item);
   virtual void place_variable (CmmSimpleDecl * var);

   void custom_open_with_stat (CmmWithStat *stat) override;
   void custom_close_with_stat (CmmWithStat * stat) override;
};

/* --------------------------------------------------------------------- */

inline CmmScope * convScope (CmmBasic * basic)
{
    return (basic == nullptr) ? nullptr : basic->toScope ();
}

inline CmmDecl * convDecl (CmmBasic * basic)
{
    return (basic == nullptr) ? nullptr : basic->toDecl ();
}

inline CmmExpr * convExpr (CmmBasic * basic)
{
    return (basic == nullptr) ? nullptr : basic->toExpr ();
}

inline CmmNamespace * convNamespace (CmmBasic * basic)
{
    return (basic == nullptr) ? nullptr : basic->toNamespace ();
}

CmmClass * complete_class (CmmClass * cls); // cecko: dopredna deklarace => definice tridy

inline CmmClass * convClass (CmmBasic * basic)
{
    return (basic == nullptr) ? nullptr : basic->toClass ();
}

inline CmmSimpleDecl * convSimpleDecl (CmmBasic * basic)
{
    return (basic == nullptr) ? nullptr : basic->toSimpleDecl ();
}

inline CmmSimpleType * convSimpleType (CmmBasic * basic)
{
    return (basic == nullptr) ? nullptr : basic->toSimpleType ();
}

inline CmmSimpleStat * convSimpleStat (CmmBasic * basic)
{
    return (basic == nullptr) ? nullptr : basic->toSimpleStat ();
}

inline CmmSimpleName * convSimpleName (CmmBasic * basic)
{
    return (basic == nullptr) ? nullptr : basic->toSimpleName ();
}

inline CmmPointerDeclarator * convPointerDeclarator (CmmBasic * basic)
{
    return (basic == nullptr) ? nullptr : basic->toPointerDeclarator ();
}

inline CmmReferenceDeclarator * convReferenceDeclarator (CmmBasic * basic)
{
    return (basic == nullptr) ? nullptr : basic->toReferenceDeclarator ();
}

inline CmmArrayDeclarator * convArrayDeclarator (CmmBasic * basic)
{
    return (basic == nullptr) ? nullptr : basic->toArrayDeclarator ();
}

inline CmmFunctionDeclarator * convFunctionDeclarator (CmmBasic * basic)
{
    return (basic == nullptr) ? nullptr : basic->toFunctionDeclarator ();
}

/*
inline CmmExpr * valueParameter (CmmItem * param)
{
    CmmExpr * result = nullptr;
    if (param != nullptr)
    {
        CmmSimpleStat * simple_stat = param->toSimpleStat ();
        if (simple_stat != nullptr)
           result = simple_stat->inner_expr;
    }
    return result;
}
*/

/* ---------------------------------------------------------------------- */

/* helpers shared by comp-passes.cc and comp-lower.cc (comp.cc split, docs/refactoring.md R7) */
CmmSimpleDecl * field_by_name (CmmClass * cls, string name);
CmmType * int_literal_type (string text);

CLOSE_NAMESPACE

#endif // __PROG_COMP_H__
