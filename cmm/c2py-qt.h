
/* c2py-qt.h - Python output with Qt owner blocks (moved from qview/code-c2py.h) */

#ifndef C2PY_QT_H
#define C2PY_QT_H

#include "cmm_product.hpp"
#include "collection.h"
#include "c2py.h"

OPEN_NAMESPACE

typedef CmmStat CmmCond;

/* ---------------------------------------------------------------------- */

class ToQtPy : public ToInitPy
{
public:
    typedef ToInitPy super;

    bool use_pyside2 = false;
    bool use_pyside6 = false;
    bool use_pyqt4 = false;
    bool use_pyqt5 = true;
    bool use_pyqt6 = false;

    void custom_prefix (CmmDecl * obj) override;
    bool custom_assign (CmmAssignmentExpr * expr);
    void custom_connect (CmmItem *expr) override;
    void put_place (CmmSimpleDecl * var);
    void put_variable (CmmSimpleDecl * var);
    bool custom_variable_initialization (CmmSimpleDecl * var) override;
    void custom_variable_setup (CmmSimpleDecl * var) override;
    string get_name (CmmName * qual_name);
    string get_expr_name (CmmExpr * expr);
    string get_declarator_name (CmmDeclarator * declarator);
    string get_foreign_decl_type (CmmDecl * decl);
    string get_foreign_var_type (CmmSimpleDecl * var);
    string get_foreign_expr_type (CmmExpr * expr);
    void expr_in_parenthesis (CmmExpr * expr);
    bool shl_expr (CmmBinaryExpr * expr);
    void without_func (string func_name, CmmItem * param);
    bool connect_func (CmmExpr * expr);
    void put_param (CmmItem * param);
    // void put_params (CmmItemSect * params);
    void put_params (CmmItemSect * params);
    void put_param_in_parenthesis (CmmItem * param);
    bool call_expr (CmmCallExpr * expr);
    bool field_or_ptr_expr (CmmAccessExpr * expr);
    bool new_expr (CmmNewExpr * expr);
    bool delete_expr (CmmDeleteExpr * expr);
    bool modern_cast_expr (CmmModernCastExpr * expr);
    void send_expr (CmmExpr * expr) override;
    void send_simple_declaration (CmmSimpleDecl * simple_decl) override;
    void send_imports ();
    void send_program (CmmDeclSect * simple_decl) override;
};

/* ---------------------------------------------------------------------- */

CLOSE_NAMESPACE

#endif // C2PY_QT_H
