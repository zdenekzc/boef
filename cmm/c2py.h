
/* c2py.h */

#ifndef __PROG_C2PY_H__
#define __PROG_C2PY_H__

#include "cmm_product.hpp"
#include "comp.h"
#include "collection.h"

OPEN_NAMESPACE

typedef CmmStat CmmCond;

/* ---------------------------------------------------------------------- */

class ToPy : public CmmProduct
{
public:
    bool python = true;
    bool ignore_skip = false; // !?
    bool use_py2_qt4 = false;

    Sequence <bool> empty_stack;
    Sequence <CmmClass *> class_stack;
    bool declarator_name = false; // send_declarator: the declared name, without self. prefix

    virtual void markUsage (CmmDecl * decl) { }
    virtual void openSection (CmmDecl * decl) { }
    virtual void closeSection () { }

    ToPy ();

    void openBlock ();
    void addBlockItem ();
    void closeBlock ();

    void put_dot ();
    virtual void custom_prefix (CmmDecl * obj);
    void put_name (CmmDecl * obj);

    void put_owner_scope (CmmScope * scope);
    void put_expr_owner (CmmExpr * expr);
    void put_dot_name (CmmExpr * above_expr, CmmName * expr);

    void send_simple_name (CmmSimpleName * expr);
    void send_qualified_name (CmmExpr * expr);

    void send_expr_list (CmmItemSect * param) override;
    void send_nested_stat (CmmItem * stat) override;
    void send_empty_stat (CmmEmptyStat * stat) override;
    void send_compound_stat (CmmCompoundStat * stat) override;
    void send_compound_statements (CmmCompoundStat * stat);
    void send_if_stat (CmmIfStat * stat) override;
    void send_while_stat (CmmWhileStat * stat) override;
    void send_for_stat (CmmForStat * stat) override;
    void send_switch_stat (CmmSwitchStat * stat) override;
    void send_return_stat (CmmReturnStat * stat) override;

    bool stream_io (CmmSimpleStat * stat);
    void send_simple_stat (CmmSimpleStat * stat) override;
    void send_with_stat (CmmWithStat * stat) override;
    virtual void custom_with_statement (CmmWithStat * stat);

    void send_simple_declaration (CmmSimpleDecl * simple_decl) override;
    void send_simple_item (CmmSimpleDecl * simple_item);
    void variable_initialization (CmmSimpleDecl * var);
    virtual bool custom_variable_initialization (CmmSimpleDecl * var);
    virtual void custom_variable_setup (CmmSimpleDecl * var);
    virtual void custom_variable_block (CmmSimpleDecl * var);

    virtual void custom_connect (CmmItem *expr) { }
    void send_condition (CmmItem * cond, bool no_init=false, bool extra_init=false);

    void variable_declarator (CmmDeclarator * decl);
    void send_declarator (CmmDeclarator * decl) override;

    void send_func_specifier_list (CmmDeclarator * decl);
    void send_function_specifier (CmmFunctionDeclarator * param);
    void send_parameter_declaration_list (CmmDeclSect * param) override;
    void send_parameter_declaration (CmmItem * param) override;

    void send_initializer (CmmInitializer * param, bool extra_assign = false);
    void send_initializer_item (CmmInitItem * param) override;
    void send_initializer_list (CmmInitList * param) override;
    void initialize_variable_with_value (CmmSimpleDecl * var);
    void put_value_list (Sequence < CmmExpr * > value_list);
    void initialize_variable_with_value_list (CmmSimpleDecl * var, Sequence <CmmExpr*> value_list, bool allow_pointer = false);

    void comment (string txt);
    void initialize_base (CmmClass * cls, CmmMemberInitializer * item, bool add_parent=false);
    void initialize_member (CmmSimpleDecl * var, CmmMemberInitializer * item);
    void constructor_initializers (CmmClass * cls, CmmConstructorDecl * func);
    virtual void custom_constructor_statements (CmmDeclSect * block, StringCollection & init_vars);
    virtual void custom_construction (CmmClass * cls);
    virtual void custom_default_constructor (CmmClass * cls);

    void send_class_declaration (CmmClass * cls) override;
    void send_base_specifier_list (CmmBaseSect * param) override;
    void send_base_specifier (CmmBaseItem * param) override;
    void send_ctor_initializer (CmmCtorInitializer * param) override;
    void send_member_initializer (CmmMemberInitializer * param) override;

    void send_empty_declaration (CmmEmptyDeclarator * param);
    void send_enum_declaration (CmmEnum * param) override;
    void send_namespace_declaration (CmmNamespace * ns) override;

    void send_type_specifiers (CmmSimpleType * param);
    void send_type_id (CmmTypeid * param) override;

    void send_expr (CmmExpr * expr) override;

    void send_stat (CmmItem * stat) override;
    void put_stat (CmmItem * stat);

    void send_declaration (CmmItem * decl) override;
    void send_declaration_list (CmmDeclSect * param) override;
    virtual void send_program (CmmDeclSect * param);
};

/* ---------------------------------------------------------------------- */

class ToInitPy : public ToPy
{
public:
    typedef ToPy super;

    bool use_qt6 = false;

    void custom_with_statement (CmmWithStat * stat) override;
    void custom_variable_block (CmmSimpleDecl * var) override;
    void custom_default_constructor (CmmClass * cls) override;

    void default_constructor (CmmClass * cls, bool add_parent=false);
    void custom_constructor_statements (CmmDeclSect * block, StringCollection & init_vars) override;
};

/* ---------------------------------------------------------------------- */

CLOSE_NAMESPACE

#endif // __PROG_C2CPY_H__
