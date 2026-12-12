#ifndef EASY_CMM_IDE_PARSER_H
#define EASY_CMM_IDE_PARSER_H

/* Parser C-- pro klanguage (KDevelop).
   Vychazi z cmm/cmm.g (grm) a doplnuje syntakticke predikaty a minimalni
   semantiku jmen (obaly, tridy, typedef, enum, parametry sablon), kterou
   zakladni CmmParser nema - bez ni nelze rozlisit deklaraci od prikazu
   (napr. "T * p;" vs. "a * b;").

   Odpovidajici casti dnesniho cmm/comp.cc:
   - searchScope / lookup / lookupItemAndOwner / isTypeObject
        -> search_scope (), lookup_name (), resolve_name (), is_type_object ()
   - on_base_name (type_flag podle deklarace jmena) -> on_base_name ()
   - on_simple_type / on_decl_specifier / on_subexpr_expr (type_flag)
        -> odpovidajici hooky nize
   - is_expression / is_binary_expression / is_postfix_expression / ...
        -> syntakticke predikaty nize (stavaji na type_flag)
   - on_open_template_args + getToken (rozdeleni >>) -> angle logika nize
   - zakresy deklaraci (enter / openScope / on_simple_declaration)
        -> m_display, on_open_* / on_close_* a on_simple_item () */

#include "cmm_parser.hpp"

namespace Easy {

/* --------------------------------------------------------------------- */

class EasyCmmParser : public CmmParser
{
   public:
      EasyCmmParser ();
      virtual ~ EasyCmmParser ();

      /* syntakticke predikaty (v CmmParser vychazeji jako false) */
      virtual bool is_expression (CmmItem * item);
      virtual bool is_binary_expression (CmmExpr * item);
      virtual bool is_postfix_expression (CmmExpr * item);
      virtual bool is_cast_expression (CmmExpr * item);
      virtual bool is_constructor (CmmItem * item);
      virtual bool is_template_name (CmmName * item);
      virtual bool is_simple_stat (CmmItem * item);
      virtual bool is_label_stat (CmmItem * item);
      virtual bool is_with_stat (CmmItem * item);

      /* typy: nastaveni type_flag (jako CmmCompiler) */
      virtual void on_type_name (CmmTypename * item);
      virtual void on_const_specifier (CmmConstSpecifier * item);
      virtual void on_volatile_specifier (CmmVolatileSpecifier * item);
      virtual void on_decl_specifier (CmmDeclSpec * item);
      virtual void on_simple_type (CmmSimpleType * item);
      virtual void on_subexpr_expr (CmmSubexprExpr * item);

      /* jmena a rozsahy (minimalni semantika) */
      virtual void on_base_name (CmmName * item);
      virtual void on_ident_expr (CmmName * item);

      virtual void on_namespace (CmmNamespace * item);
      virtual void on_open_namespace (CmmNamespace * item);
      virtual void on_close_namespace (CmmNamespace * item);

      virtual void on_class_name (CmmClass * item);
      virtual void on_class_qualifier (CmmClass * item);
      virtual void on_class (CmmClass * item);
      virtual void on_open_class (CmmClass * item);
      virtual void on_close_class (CmmClass * item);

      virtual void on_enum (CmmEnum * item);
      virtual void on_open_enum (CmmEnum * item);
      virtual void on_close_enum (CmmEnum * item);
      virtual void on_enum_item (CmmEnumItem * item);

      virtual void on_typedef (CmmTypedef * item);
      virtual void on_using (CmmUsing * item);

      virtual void on_simple_item (CmmSimpleDecl * item);
      virtual void on_simple_declaration (CmmSimpleDecl * item);
      virtual void on_parameter_item (CmmSimpleDecl * item);
      virtual void on_open_function_params (CmmFunctionDeclarator * item);
      virtual void on_open_ctor_params (CmmConstructorDeclarator * item);
      virtual void on_open_function (CmmSimpleDecl * item);
      virtual void on_close_function (CmmSimpleDecl * item);

      /* sablony: parametry jako typy/value a rozdeleni >> */
      virtual CmmTemplateParam * parse_template_param ();
      virtual void on_open_template_list (CmmTemplate * item);
      virtual void on_close_template_list (CmmTemplate * item);
      virtual void on_template_params (CmmTemplate * item);
      virtual void on_template_declaration (CmmTemplate * item);
      virtual void on_open_template_args (CmmTemplateArgSect * item);
      virtual void on_close_template_args (CmmTemplateArgSect * item);

      /* rozliseni >> uvnitr argumentu sablon */
      virtual void getToken ();

      /* prikazy v tele funkce vs. deklarace clena tridy */
      virtual CmmItem * parse_member_item ();
      virtual CmmItem * parse_stat ();

      /* T { a, b } - brace init jako vyraz (C++11) */
      virtual CmmExpr * parse_postfix_expr ();

   private:
      CmmScope * current_scope ();

      void open_scope (CmmScope * scope);
      void close_scope ();

      CmmDecl * search_scope (CmmScope * scope, const string & name, int depth = 0);
      CmmDecl * lookup_name (const string & name);
      CmmDecl * resolve_name (CmmName * name);
      CmmScope * scope_of (CmmDecl * decl);
      CmmScope * scope_of_type (CmmExpr * expr);
      CmmScope * scope_of_expr (CmmExpr * expr);
      bool is_type_object (CmmDecl * decl);

      void register_decl (CmmScope * scope, CmmDecl * decl, const string & name);

      /* parametry sablony: true = typ, false = hodnota */
      bool template_param (const string & name, bool & is_type);
      bool builtin_type (const string & name);

      bool name_matches_current_class (CmmItem * item);
      string item_name (CmmItem * item);

      void track_angle ();

   private:
      CmmScope * m_global_scope;
      Sequence < CmmScope * > m_display;
      Sequence < Dictionary < string, bool > > m_template_params;
      Sequence < CmmSimpleDecl * > m_pending_params;
      Sequence < CmmClass * > m_class_stack;
      Dictionary < string, bool > m_known_classes;
      Dictionary < string, bool > m_builtin_types;

      Dictionary < CmmClass *, CmmScope * > m_class_outer;
      Dictionary < CmmClass *, bool > m_class_outer_pushed;

      CmmClass * m_class_being_named;
      CmmScope * m_class_qualifier;
      CmmTemplate * m_pending_template;

      Sequence < int > m_angle_stack;
      bool m_angle_split;
      bool m_in_member_decl;
};

/* --------------------------------------------------------------------- */

} // end of namespace

#endif
