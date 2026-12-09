
/* comp.h */

#ifndef __PROG_COMP_H__
#define __PROG_COMP_H__

#include "cmm_parser.hpp"   // gram: CmmCompiler : CmmParser (jako cecko)

OPEN_NAMESPACE

#ifdef PYTHON_GRM
typedef CmmBasicKind CmmKind;
inline string kind_to_str (CmmKind kind) { return toCmmBasicKind (kind); }
#else
typedef CmmBasic_kind CmmKind;
inline string kind_to_str (CmmKind kind) { return toBasic_kind (kind); }
#endif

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
   virtual void markUsage (CmmBasic * item, CmmDecl * decl) { }
   virtual void markOutline (CmmDecl * decl) { }
   virtual void markTooltip (CmmDecl * decl, string text) { }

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
   CmmType * auto_type (CmmSimpleDecl * decl);   // auto x = expr => typ vyrazu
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
   CmmType * container_elem_type (CmmExpr * cont);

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

CLOSE_NAMESPACE

#endif // __PROG_COMP_H__
