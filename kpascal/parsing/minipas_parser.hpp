#ifndef ___KPASCAL_PARSING_MINIPAS_PARSER_HPP
#define ___KPASCAL_PARSING_MINIPAS_PARSER_HPP

#include "minipas_lexer.hpp"

OPEN_NAMESPACE

class MiniPasParser : public MiniPasLexer
{
public:
      // code
      public:
         Sequence < MiniPasBasic * > stack;
         void stack_push (CmmBasic * data) { stack.push (data); }
         void stack_pop () { stack.pop (); }

   MiniPasExpr * parse_identifier_expr ();
   MiniPasExpr * parse_number_expr ();
   MiniPasExpr * parse_float_expr ();
   MiniPasExpr * parse_string_expr ();
   MiniPasExpr * parse_boolean_expr ();
   MiniPasExpr * parse_nil_expr ();
   MiniPasExpr * parse_sub_expr ();
   MiniPasExpr * parse_primary_expr ();
   MiniPasItemSect * parse_argument_list ();
   MiniPasExpr * parse_postfix_expr ();
   MiniPasExpr * parse_not_expr ();
   MiniPasExpr * parse_plus_expr ();
   MiniPasExpr * parse_minus_expr ();
   MiniPasExpr * parse_factor ();
   MiniPasExpr * parse_term ();
   MiniPasExpr * parse_simple_expr ();
   MiniPasExpr * parse_expr ();
   MiniPasItem * parse_expression_entry ();
   MiniPasStatement * parse_simple_statement ();
   MiniPasStatement * parse_assignment_statement (MiniPasExpr * store);
   MiniPasStatement * parse_expression_statement (MiniPasExpr * store);
   MiniPasStatement * parse_compound_statement ();
   MiniPasStatement * parse_if_statement ();
   MiniPasStatement * parse_while_statement ();
   MiniPasStatement * parse_for_statement ();
   MiniPasStatement * parse_inner_statement ();
   MiniPasItem * parse_statement_entry ();
   MiniPasItemSect * parse_statement_list ();
   MiniPasName * parse_name_item ();
   MiniPasItem * parse_name_entry ();
   MiniPasItemSect * parse_name_list ();
   MiniPasUseDecl * parse_use_item ();
   MiniPasItem * parse_use_entry ();
   MiniPasItemSect * parse_uses_section ();
   MiniPasConstDecl * parse_const_decl ();
   MiniPasItem * parse_const_entry ();
   MiniPasItemSect * parse_const_section ();
   MiniPasAliasType * parse_alias_type ();
   MiniPasEnumItem * parse_enum_item ();
   MiniPasItem * parse_enum_entry ();
   MiniPasEnumType * parse_enum_type ();
   MiniPasVisibility * parse_visibility_item ();
   MiniPasItem * parse_class_member ();
   MiniPasItemSect * parse_class_member_list ();
   MiniPasClassType * parse_class_type ();
   MiniPasType * parse_type_definition ();
   MiniPasTypeDecl * parse_type_decl ();
   MiniPasItem * parse_type_entry ();
   MiniPasItemSect * parse_type_section ();
   MiniPasVarDecl * parse_var_decl ();
   MiniPasItem * parse_var_entry ();
   MiniPasItemSect * parse_var_section ();
   MiniPasParamDecl * parse_parameter_decl ();
   MiniPasItem * parse_parameter_entry ();
   MiniPasItemSect * parse_formal_parameters ();
   MiniPasQualifiedName * parse_qualified_name ();
   MiniPasFuncDecl * parse_function_head (MiniPasFuncDecl * result);
   MiniPasFuncDecl * parse_function_header ();
   MiniPasFuncDecl * parse_function_implementation ();
   MiniPasItem * parse_declaration ();
   MiniPasItemSect * parse_declaration_list ();
   MiniPasItem * parse_interface_declaration ();
   MiniPasItemSect * parse_interface_declaration_list ();
   MiniPasModule * parse_unit_decl ();
   MiniPasModule * parse_program_decl ();
   MiniPasModule * parse_library_decl ();
   MiniPasModule * parse_module_decl ();
   bool isSymbol (CmmSymbol sym);
   void checkSymbol (CmmSymbol sym);
   bool testSymbols (const unsigned char table [ ]);
};

CLOSE_NAMESPACE

#endif //___KPASCAL_PARSING_MINIPAS_PARSER_HPP
