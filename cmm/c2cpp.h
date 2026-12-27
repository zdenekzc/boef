
/* c2cpp.h */

#ifndef __PROG_C2CPP_H__
#define __PROG_C2CPP_H__

#include "cmm_product.hpp"
#include "comp.h"

OPEN_NAMESPACE

typedef CmmMemberVisibility_access CmmAccessKind;  // stary gram (cecko)

/* ---------------------------------------------------------------------- */

enum OutputStyle
{
   normal_style,
   class_style,
   init_style,
   global_style
};

enum BoolResult
{
    false_result,
    true_result,
    unknown_result
};

/* ---------------------------------------------------------------------- */

class ToCpp : public CmmProduct
{
public:
    typedef CmmProduct super;

    Sequence <CmmAccessKind> visibility_stack;
    Sequence <bool> only_name_stack; // cecko: Sequence misto vector (samopreklad)
    Sequence <OutputStyle> style_stack;

    StringDictionary rename_dict;
    void rename (string old_name, string new_name);

    ToCpp ();

    virtual void markUsage (CmmDecl * decl) { }
    virtual void openSection (CmmDecl * decl) { }
    virtual void closeSection () { }

    virtual void send_program (CmmDeclSect * decl_list);
    void comment (string txt);

    void put_dot ();
    void put_arrow ();
    void put_colons ();
    void put_obj (string text, CmmBasic * obj);
    void put_name (CmmDecl * decl);

    void send_nested_stat (CmmItem * stat) override;
    void send_case_stat (CmmCaseStat * param) override;   // case low ... high: with spaces
    void send_tail_stat (CmmItem * stat) override;

    void send_word_stat (CmmWordStat * param) override;
    void send_text_stat (CmmTextStat * param) override;
    void send_eol_stat (CmmEolStat * param) override;
    void send_indent_stat (CmmIndentStat * param) override;
    void send_unindent_stat (CmmUnindentStat * param) override;
    void send_new_line_stat (CmmNewLineStat * param) override;
    void send_empty_line_stat (CmmEmplyLineStat * param) override;

    BoolResult get_bool_value (CmmExpr * expr);
    Variant get_expr_value (CmmExpr * expr);
    BoolResult get_cond_value (CmmItem * cond);

    // void send_flexible_expr (CmmItem * param) override;

    void put_owner_scope (CmmScope * scope);
    void put_owner (CmmExpr * expr);
    void send_expr (CmmExpr * expr) override;
    void send_stat (CmmItem * stat) override;
    void send_versatile_expr (CmmItem * item) override;
    void send_if_stat (CmmIfStat * stat) override;
    void send_initializer_list (CmmInitList * param) override;
    void send_for_stat (CmmForStat * stat) override;
    virtual void custom_for_stat (CmmForStat * stat, CmmDecl * target) { }
    virtual void custom_with_stat (CmmWithStat * stat) { }

    void send_declaration_list (CmmDeclSect * stat) override;
    void send_declaration (CmmItem * decl) override;
    // void send_compound_stat (CmmCompoundStat * stat) override;
    void send_simple_declaration (CmmSimpleDecl * simple_decl) override;
    virtual void custom_variable (CmmSimpleDecl * var);
    void simple_item_declarator (CmmSimpleDecl * simple_item);
    virtual void custom_function (CmmSimpleDecl * func);

    void function (CmmSimpleDecl * func);
    void function_body (CmmSimpleDecl * func);
    virtual void custom_function_start (CmmSimpleDecl * func) { }
    // virtual void custom_constructor_statements (CmmClass * cls) { }
    void send_class_declaration (CmmClass * cls) override;
    void send_enum_list (CmmEnumSect * param) override;   // cecko: generovany vypis (carka za posledni polozkou v cmm.g) vypise jen dve polozky
    void lookup_constructors (CmmClass * cls);
    void switch_visibility (CmmAccessKind visibity);
    void send_member_visibility (CmmMemberVisibility * param) override;
    virtual void custom_members (CmmClass * cls);
    virtual void custom_default_constructor (CmmClass * cls) { }
    void send_namespace_declaration (CmmNamespace * ns) override;
    void send_using_declaration (CmmUsing * using_decl) override;
};

/* ---------------------------------------------------------------------- */

class ToInitCpp : public ToCpp
{
public:
    typedef ToCpp super;

    /* pole pred konstruktoru: cmm nepozna clena, na ktery se odkazuje
       az v tele metody za jeho deklaraci (samopreklad, searchScope) */
    bool std_cpp11;
    string initialize_name;

    string special_name;
    string special_value;
    bool global_initialization;

    ToInitCpp ()
    {
        std_cpp11 = false;
        initialize_name = "initialize";
        global_initialization = false;
    }

    void send_stat (CmmItem * stat) override;
    void custom_members (CmmClass * cls) override;
    void custom_with_stat (CmmWithStat * stat) override;
    void custom_function (CmmSimpleDecl * func) override;
    void custom_variable (CmmSimpleDecl * var) override;
    void place_variable (CmmSimpleDecl * var);
    void constructor_parameters (CmmSimpleDecl * var);
    CmmClass * get_pointer_class (CmmSimpleDecl * var);
    virtual void custom_variable_create (CmmSimpleDecl * var) { }
    virtual void custom_variable_setup (CmmSimpleDecl * var) { };

    void custom_default_constructor (CmmClass * cls) override;
    void send_constructor_declaration (CmmConstructorDecl * param) override;
    void send_flexible_stat (CmmItem * param) override;
    void send_member_visibility (CmmMemberVisibility * param) override;
    void default_constructor (CmmClass * cls);
    void initialize_function (CmmClass * cls);
    void additional_statements (CmmDeclSect * block);

    void start_member_initializer (bool & any);
    void variable_init_value (CmmSimpleDecl * var);
    void constructor_initialization (CmmClass * cls, CmmSimpleDecl * func);

    void custom_function_start (CmmSimpleDecl * func) override;
    void send_program (CmmDeclSect * decl_list) override;
};

/* ---------------------------------------------------------------------- */

CLOSE_NAMESPACE

#endif // __PROG_C2CPP_H__
