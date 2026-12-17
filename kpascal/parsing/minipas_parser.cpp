#include "minipas_parser.hpp"

OPEN_NAMESPACE

const unsigned char set_0 [9] = {46, 41, 0, 0, 16, 0, 3, 16, 0};
// set_0 :  IDENT NUMBER REAL_NUMBER STRING_LITERAL ( + - false nil not true

const unsigned char set_1 [9] = {46, 1, 0, 0, 16, 0, 1, 16, 0};
// set_1 :  IDENT NUMBER REAL_NUMBER STRING_LITERAL ( false nil true

const unsigned char set_2 [9] = {0, 132, 0, 136, 0, 128, 0, 0, 0};
// set_2 :  * / and div mod

const unsigned char set_3 [9] = {0, 0, 248, 1, 0, 0, 0, 0, 0};
// set_3 :  < <= <> = > >=

const unsigned char set_4 [9] = {46, 41, 0, 16, 80, 2, 3, 16, 2};
// set_4 :  IDENT NUMBER REAL_NUMBER STRING_LITERAL ( + - begin false for if nil not true while

const unsigned char set_5 [9] = {0, 0, 0, 0, 0, 0, 144, 3, 0};
// set_5 :  private protected public published

const unsigned char set_6 [9] = {2, 0, 0, 0, 0, 1, 176, 3, 0};
// set_6 :  IDENT function private procedure protected public published

const unsigned char set_7 [9] = {2, 0, 0, 0, 8, 1, 176, 3, 0};
// set_7 :  IDENT end function private procedure protected public published

const unsigned char set_8 [9] = {0, 0, 0, 80, 0, 1, 32, 32, 1};
// set_8 :  begin const function procedure type var

const unsigned char set_9 [9] = {0, 0, 0, 64, 0, 1, 32, 32, 1};
// set_9 :  const function procedure type var


MiniPasExpr * MiniPasParser::parse_identifier_expr ()
{

      MiniPasExpr * result = new MiniPasExpr;
      result->kind = expressionItem;
      storeLocation (result);
      stack_push (result);
      result->name = readIdent ();
      result->expr_kind = IdentifierExpr;
      return result;
}

MiniPasExpr * MiniPasParser::parse_number_expr ()
{

      MiniPasExpr * result = new MiniPasExpr;
      result->kind = expressionItem;
      storeLocation (result);
      stack_push (result);
      result->value = readNumber ();
      result->expr_kind = NumberExpr;
      return result;
}

MiniPasExpr * MiniPasParser::parse_float_expr ()
{

      MiniPasExpr * result = new MiniPasExpr;
      result->kind = expressionItem;
      storeLocation (result);
      stack_push (result);
      result->value = readReal ();
      result->expr_kind = NumberExpr;
      return result;
}

MiniPasExpr * MiniPasParser::parse_string_expr ()
{

      MiniPasExpr * result = new MiniPasExpr;
      result->kind = expressionItem;
      storeLocation (result);
      stack_push (result);
      result->value = readQuotedString ();
      result->expr_kind = StringExpr;
      return result;
}

MiniPasExpr * MiniPasParser::parse_boolean_expr ()
{

      MiniPasExpr * result = new MiniPasExpr;
      result->kind = expressionItem;
      storeLocation (result);
      stack_push (result);
      if (isSymbol (KEYWORD_true))
      {
         checkSymbol (KEYWORD_true);
         result->op = TrueOp;
      }
      else if (isSymbol (KEYWORD_false))
      {
         checkSymbol (KEYWORD_false);
         result->op = FalseOp;
      }
      else {
         stop ("Unexpected token");
      }
      result->expr_kind = BooleanExpr;
      return result;
}

MiniPasExpr * MiniPasParser::parse_nil_expr ()
{

      MiniPasExpr * result = new MiniPasExpr;
      result->kind = expressionItem;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_nil);
      result->expr_kind = NilExpr;
      return result;
}

MiniPasExpr * MiniPasParser::parse_sub_expr ()
{

      MiniPasExpr * result = new MiniPasExpr;
      result->kind = expressionItem;
      storeLocation (result);
      stack_push (result);
      checkSymbol (LPAREN);
      result->right = parse_expr ();
      stack_pop ();
      checkSymbol (RPAREN);
      result->expr_kind = UnaryExpr;
      result->op = ParenthesesOp;
      return result;
}

MiniPasExpr * MiniPasParser::parse_primary_expr ()
{

      MiniPasExpr * result = NULL;
      if (isSymbol (IDENT))
      {
         result = parse_identifier_expr ();
      }
      else if (isSymbol (NUMBER))
      {
         result = parse_number_expr ();
      }
      else if (isSymbol (REAL_NUMBER))
      {
         result = parse_float_expr ();
      }
      else if (isSymbol (STRING_LITERAL))
      {
         result = parse_string_expr ();
      }
      else if (isSymbol (KEYWORD_false) || isSymbol (KEYWORD_true))
      {
         result = parse_boolean_expr ();
      }
      else if (isSymbol (KEYWORD_nil))
      {
         result = parse_nil_expr ();
      }
      else if (isSymbol (LPAREN))
      {
         result = parse_sub_expr ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

MiniPasItemSect * MiniPasParser::parse_argument_list ()
{

      MiniPasItemSect * result = new MiniPasItemSect;
      result->kind = itemSect;
      storeLocation (result);
      stack_push (result);
      if (testSymbols (set_0))
      {
         result->items.add (parse_expression_entry ());
         stack_pop ();
         while (isSymbol (COMMA))
         {
            checkSymbol (COMMA);
            result->items.add (parse_expression_entry ());
            stack_pop ();
         }
      }
      return result;
}

MiniPasExpr * MiniPasParser::parse_postfix_expr ()
{

      MiniPasExpr * result = NULL;
      result = parse_primary_expr ();
      while (isSymbol (LPAREN) || isSymbol (DOT) || isSymbol (LBRACKET))
      {
         MiniPasExpr * store = result;
         MiniPasExpr * result0 = new MiniPasExpr;
         storeLocation (result0);
         result0->left = store;
         stack_pop ();
         stack_push (result0);
         result = result0;
         if (isSymbol (LPAREN))
         {
            checkSymbol (LPAREN);
            result0->expr_kind = CallExpr;
            result0->arguments = parse_argument_list ();
            stack_pop ();
            checkSymbol (RPAREN);
         }
         else if (isSymbol (DOT))
         {
            checkSymbol (DOT);
            result0->expr_kind = FieldExpr;
            result0->name = readIdent ();
         }
         else if (isSymbol (LBRACKET))
         {
            checkSymbol (LBRACKET);
            result0->expr_kind = IndexExpr;
            result0->arguments = parse_argument_list ();
            stack_pop ();
            checkSymbol (RBRACKET);
         }
         else {
            stop ("Unexpected token");
         }
      }
      return result;
}

MiniPasExpr * MiniPasParser::parse_not_expr ()
{

      MiniPasExpr * result = new MiniPasExpr;
      result->kind = expressionItem;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_not);
      result->right = parse_factor ();
      stack_pop ();
      result->expr_kind = UnaryExpr;
      result->op = NotOp;
      return result;
}

MiniPasExpr * MiniPasParser::parse_plus_expr ()
{

      MiniPasExpr * result = new MiniPasExpr;
      result->kind = expressionItem;
      storeLocation (result);
      stack_push (result);
      checkSymbol (PLUS);
      result->right = parse_factor ();
      stack_pop ();
      result->expr_kind = UnaryExpr;
      result->op = PlusOp;
      return result;
}

MiniPasExpr * MiniPasParser::parse_minus_expr ()
{

      MiniPasExpr * result = new MiniPasExpr;
      result->kind = expressionItem;
      storeLocation (result);
      stack_push (result);
      checkSymbol (MINUS);
      result->right = parse_factor ();
      stack_pop ();
      result->expr_kind = UnaryExpr;
      result->op = MinusOp;
      return result;
}

MiniPasExpr * MiniPasParser::parse_factor ()
{

      MiniPasExpr * result = NULL;
      if (isSymbol (KEYWORD_not))
      {
         result = parse_not_expr ();
      }
      else if (isSymbol (PLUS))
      {
         result = parse_plus_expr ();
      }
      else if (isSymbol (MINUS))
      {
         result = parse_minus_expr ();
      }
      else if (testSymbols (set_1))
      {
         result = parse_postfix_expr ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

MiniPasExpr * MiniPasParser::parse_term ()
{

      MiniPasExpr * result = NULL;
      result = parse_factor ();
      while (isSymbol (STAR) || isSymbol (SLASH) || isSymbol (KEYWORD_div) || isSymbol (KEYWORD_mod) || isSymbol (KEYWORD_and))
      {
         MiniPasExpr * store = result;
         MiniPasExpr * result0 = new MiniPasExpr;
         storeLocation (result0);
         result0->left = store;
         stack_pop ();
         stack_push (result0);
         result = result0;
         result0->expr_kind = BinaryExpr;
         if (isSymbol (STAR))
         {
            checkSymbol (STAR);
            result0->op = MulOp;
         }
         else if (isSymbol (SLASH))
         {
            checkSymbol (SLASH);
            result0->op = DivOp;
         }
         else if (isSymbol (KEYWORD_div))
         {
            checkSymbol (KEYWORD_div);
            result0->op = IntDivOp;
         }
         else if (isSymbol (KEYWORD_mod))
         {
            checkSymbol (KEYWORD_mod);
            result0->op = ModOp;
         }
         else if (isSymbol (KEYWORD_and))
         {
            checkSymbol (KEYWORD_and);
            result0->op = AndOp;
         }
         else {
            stop ("Unexpected token");
         }
         result0->right = parse_factor ();
         stack_pop ();
      }
      return result;
}

MiniPasExpr * MiniPasParser::parse_simple_expr ()
{

      MiniPasExpr * result = NULL;
      result = parse_term ();
      while (isSymbol (PLUS) || isSymbol (MINUS) || isSymbol (KEYWORD_or))
      {
         MiniPasExpr * store = result;
         MiniPasExpr * result0 = new MiniPasExpr;
         storeLocation (result0);
         result0->left = store;
         stack_pop ();
         stack_push (result0);
         result = result0;
         result0->expr_kind = BinaryExpr;
         if (isSymbol (PLUS))
         {
            checkSymbol (PLUS);
            result0->op = AddOp;
         }
         else if (isSymbol (MINUS))
         {
            checkSymbol (MINUS);
            result0->op = SubOp;
         }
         else if (isSymbol (KEYWORD_or))
         {
            checkSymbol (KEYWORD_or);
            result0->op = OrOp;
         }
         else {
            stop ("Unexpected token");
         }
         result0->right = parse_term ();
         stack_pop ();
      }
      return result;
}

MiniPasExpr * MiniPasParser::parse_expr ()
{

      MiniPasExpr * result = NULL;
      result = parse_simple_expr ();
      if (isSymbol (EQUAL) || isSymbol (UNEQUAL) || isSymbol (LESS) || isSymbol (GREATER) || isSymbol (LESS_OR_EQUAL) || isSymbol (GREATER_OR_EQUAL))
      {
         MiniPasExpr * store = result;
         MiniPasExpr * result0 = new MiniPasExpr;
         storeLocation (result0);
         result0->left = store;
         stack_pop ();
         stack_push (result0);
         result = result0;
         result0->expr_kind = BinaryExpr;
         if (isSymbol (EQUAL))
         {
            checkSymbol (EQUAL);
            result0->op = EqOp;
         }
         else if (isSymbol (UNEQUAL))
         {
            checkSymbol (UNEQUAL);
            result0->op = NeOp;
         }
         else if (isSymbol (LESS))
         {
            checkSymbol (LESS);
            result0->op = LtOp;
         }
         else if (isSymbol (GREATER))
         {
            checkSymbol (GREATER);
            result0->op = GtOp;
         }
         else if (isSymbol (LESS_OR_EQUAL))
         {
            checkSymbol (LESS_OR_EQUAL);
            result0->op = LeOp;
         }
         else if (isSymbol (GREATER_OR_EQUAL))
         {
            checkSymbol (GREATER_OR_EQUAL);
            result0->op = GeOp;
         }
         else {
            stop ("Unexpected token");
         }
         result0->right = parse_simple_expr ();
         stack_pop ();
      }
      return result;
}

MiniPasItem * MiniPasParser::parse_expression_entry ()
{

      MiniPasItem * result = NULL;
      result = parse_expr ();
      return result;
}

MiniPasStatement * MiniPasParser::parse_simple_statement ()
{

      MiniPasStatement * result = NULL;
      MiniPasExpr * result0 = parse_expr ();
      if (isSymbol (ASSIGN))
      {
         result = parse_assignment_statement (result0);
      }
      else
      {
         result = parse_expression_statement (result0);
      }
      return result;
}

MiniPasStatement * MiniPasParser::parse_assignment_statement (MiniPasExpr * store)
{

      MiniPasStatement * result = new MiniPasStatement;
      result->kind = statementItem;
      storeLocation (result);
      result->expression = store;
      stack_pop ();
      stack_push (result);
      checkSymbol (ASSIGN);
      result->second = parse_expr ();
      stack_pop ();
      result->stat_kind = AssignStat;
      return result;
}

MiniPasStatement * MiniPasParser::parse_expression_statement (MiniPasExpr * store)
{

      MiniPasStatement * result = new MiniPasStatement;
      result->kind = statementItem;
      storeLocation (result);
      result->expression = store;
      stack_pop ();
      stack_push (result);
      result->stat_kind = ExpressionStat;
      return result;
}

MiniPasStatement * MiniPasParser::parse_compound_statement ()
{

      MiniPasStatement * result = new MiniPasStatement;
      result->kind = statementItem;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_begin);
      result->body = parse_statement_list ();
      stack_pop ();
      checkSymbol (KEYWORD_end);
      result->stat_kind = CompoundStat;
      return result;
}

MiniPasStatement * MiniPasParser::parse_if_statement ()
{

      MiniPasStatement * result = new MiniPasStatement;
      result->kind = statementItem;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_if);
      result->expression = parse_expr ();
      stack_pop ();
      checkSymbol (KEYWORD_then);
      result->statement = parse_inner_statement ();
      stack_pop ();
      if (isSymbol (KEYWORD_else))
      {
         checkSymbol (KEYWORD_else);
         result->else_statement = parse_inner_statement ();
         stack_pop ();
      }
      result->stat_kind = IfStat;
      return result;
}

MiniPasStatement * MiniPasParser::parse_while_statement ()
{

      MiniPasStatement * result = new MiniPasStatement;
      result->kind = statementItem;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_while);
      result->expression = parse_expr ();
      stack_pop ();
      checkSymbol (KEYWORD_do);
      result->statement = parse_inner_statement ();
      stack_pop ();
      result->stat_kind = WhileStat;
      return result;
}

MiniPasStatement * MiniPasParser::parse_for_statement ()
{

      MiniPasStatement * result = new MiniPasStatement;
      result->kind = statementItem;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_for);
      result->expression = parse_expr ();
      stack_pop ();
      checkSymbol (ASSIGN);
      result->second = parse_expr ();
      stack_pop ();
      if (isSymbol (KEYWORD_to))
      {
         checkSymbol (KEYWORD_to);
         result->downto = false;
      }
      else if (isSymbol (KEYWORD_downto))
      {
         checkSymbol (KEYWORD_downto);
         result->downto = true;
      }
      else {
         stop ("Unexpected token");
      }
      result->third = parse_expr ();
      stack_pop ();
      checkSymbol (KEYWORD_do);
      result->statement = parse_inner_statement ();
      stack_pop ();
      result->stat_kind = ForStat;
      return result;
}

MiniPasStatement * MiniPasParser::parse_inner_statement ()
{

      MiniPasStatement * result = NULL;
      if (isSymbol (KEYWORD_begin))
      {
         result = parse_compound_statement ();
      }
      else if (isSymbol (KEYWORD_if))
      {
         result = parse_if_statement ();
      }
      else if (isSymbol (KEYWORD_while))
      {
         result = parse_while_statement ();
      }
      else if (isSymbol (KEYWORD_for))
      {
         result = parse_for_statement ();
      }
      else if (testSymbols (set_0))
      {
         result = parse_simple_statement ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

MiniPasItem * MiniPasParser::parse_statement_entry ()
{

      MiniPasItem * result = NULL;
      result = parse_inner_statement ();
      return result;
}

MiniPasItemSect * MiniPasParser::parse_statement_list ()
{

      MiniPasItemSect * result = new MiniPasItemSect;
      result->kind = itemSect;
      storeLocation (result);
      stack_push (result);
      if (testSymbols (set_4))
      {
         result->items.add (parse_statement_entry ());
         stack_pop ();
         while (isSymbol (SEMICOLON))
         {
            checkSymbol (SEMICOLON);
            if (testSymbols (set_4))
            {
               result->items.add (parse_statement_entry ());
               stack_pop ();
            }
         }
      }
      return result;
}

MiniPasName * MiniPasParser::parse_name_item ()
{

      MiniPasName * result = new MiniPasName;
      result->kind = nameItem;
      storeLocation (result);
      stack_push (result);
      result->name = readIdent ();
      return result;
}

MiniPasItem * MiniPasParser::parse_name_entry ()
{

      MiniPasItem * result = NULL;
      result = parse_name_item ();
      return result;
}

MiniPasItemSect * MiniPasParser::parse_name_list ()
{

      MiniPasItemSect * result = new MiniPasItemSect;
      result->kind = itemSect;
      storeLocation (result);
      stack_push (result);
      result->items.add (parse_name_entry ());
      stack_pop ();
      while (isSymbol (COMMA))
      {
         checkSymbol (COMMA);
         result->items.add (parse_name_entry ());
         stack_pop ();
      }
      return result;
}

MiniPasUseDecl * MiniPasParser::parse_use_item ()
{

      MiniPasUseDecl * result = new MiniPasUseDecl;
      result->kind = useDecl;
      storeLocation (result);
      stack_push (result);
      result->name = readIdent ();
      if (isSymbol (KEYWORD_in))
      {
         checkSymbol (KEYWORD_in);
         result->path = readQuotedString ();
      }
      return result;
}

MiniPasItem * MiniPasParser::parse_use_entry ()
{

      MiniPasItem * result = NULL;
      result = parse_use_item ();
      return result;
}

MiniPasItemSect * MiniPasParser::parse_uses_section ()
{

      MiniPasItemSect * result = new MiniPasItemSect;
      result->kind = itemSect;
      storeLocation (result);
      stack_push (result);
      if (isSymbol (KEYWORD_uses))
      {
         checkSymbol (KEYWORD_uses);
         result->items.add (parse_use_entry ());
         stack_pop ();
         while (isSymbol (COMMA))
         {
            checkSymbol (COMMA);
            result->items.add (parse_use_entry ());
            stack_pop ();
         }
         checkSymbol (SEMICOLON);
      }
      return result;
}

MiniPasConstDecl * MiniPasParser::parse_const_decl ()
{

      MiniPasConstDecl * result = new MiniPasConstDecl;
      result->kind = constDecl;
      storeLocation (result);
      stack_push (result);
      result->name = readIdent ();
      if (isSymbol (COLON))
      {
         checkSymbol (COLON);
         result->type_id = readIdent ();
      }
      checkSymbol (EQUAL);
      result->value = parse_expr ();
      stack_pop ();
      checkSymbol (SEMICOLON);
      return result;
}

MiniPasItem * MiniPasParser::parse_const_entry ()
{

      MiniPasItem * result = NULL;
      result = parse_const_decl ();
      return result;
}

MiniPasItemSect * MiniPasParser::parse_const_section ()
{

      MiniPasItemSect * result = new MiniPasItemSect;
      result->kind = itemSect;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_const);
      result->items.add (parse_const_entry ());
      stack_pop ();
      while (isSymbol (IDENT))
      {
         result->items.add (parse_const_entry ());
         stack_pop ();
      }
      return result;
}

MiniPasAliasType * MiniPasParser::parse_alias_type ()
{

      MiniPasAliasType * result = new MiniPasAliasType;
      result->kind = aliasType;
      storeLocation (result);
      stack_push (result);
      result->name = readIdent ();
      return result;
}

MiniPasEnumItem * MiniPasParser::parse_enum_item ()
{

      MiniPasEnumItem * result = new MiniPasEnumItem;
      result->kind = enumItem;
      storeLocation (result);
      stack_push (result);
      result->name = readIdent ();
      return result;
}

MiniPasItem * MiniPasParser::parse_enum_entry ()
{

      MiniPasItem * result = NULL;
      result = parse_enum_item ();
      return result;
}

MiniPasEnumType * MiniPasParser::parse_enum_type ()
{

      MiniPasEnumType * result = new MiniPasEnumType;
      result->kind = enumType;
      storeLocation (result);
      stack_push (result);
      checkSymbol (LPAREN);
      result->items.add (parse_enum_entry ());
      stack_pop ();
      while (isSymbol (COMMA))
      {
         checkSymbol (COMMA);
         result->items.add (parse_enum_entry ());
         stack_pop ();
      }
      checkSymbol (RPAREN);
      return result;
}

MiniPasVisibility * MiniPasParser::parse_visibility_item ()
{

      MiniPasVisibility * result = new MiniPasVisibility;
      result->kind = visibilityKind;
      storeLocation (result);
      stack_push (result);
      if (isSymbol (KEYWORD_private))
      {
         checkSymbol (KEYWORD_private);
         result->access = PrivateAccess;
      }
      else if (isSymbol (KEYWORD_protected))
      {
         checkSymbol (KEYWORD_protected);
         result->access = ProtectedAccess;
      }
      else if (isSymbol (KEYWORD_public))
      {
         checkSymbol (KEYWORD_public);
         result->access = PublicAccess;
      }
      else if (isSymbol (KEYWORD_published))
      {
         checkSymbol (KEYWORD_published);
         result->access = PublishedAccess;
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

MiniPasItem * MiniPasParser::parse_class_member ()
{

      MiniPasItem * result = NULL;
      if (testSymbols (set_5))
      {
         result = parse_visibility_item ();
      }
      else if (isSymbol (IDENT))
      {
         result = parse_var_decl ();
      }
      else if (isSymbol (KEYWORD_function) || isSymbol (KEYWORD_procedure))
      {
         result = parse_function_header ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

MiniPasItemSect * MiniPasParser::parse_class_member_list ()
{

      MiniPasItemSect * result = new MiniPasItemSect;
      result->kind = itemSect;
      storeLocation (result);
      stack_push (result);
      while (testSymbols (set_6))
      {
         result->items.add (parse_class_member ());
         stack_pop ();
      }
      return result;
}

MiniPasClassType * MiniPasParser::parse_class_type ()
{

      MiniPasClassType * result = new MiniPasClassType;
      result->kind = classType;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_class);
      if (isSymbol (LPAREN))
      {
         checkSymbol (LPAREN);
         result->parent = readIdent ();
         checkSymbol (RPAREN);
      }
      if (testSymbols (set_7))
      {
         result->members = parse_class_member_list ();
         stack_pop ();
         checkSymbol (KEYWORD_end);
         result->with_body = true;
      }
      return result;
}

MiniPasType * MiniPasParser::parse_type_definition ()
{

      MiniPasType * result = NULL;
      if (isSymbol (KEYWORD_class))
      {
         result = parse_class_type ();
      }
      else if (isSymbol (LPAREN))
      {
         result = parse_enum_type ();
      }
      else if (isSymbol (IDENT))
      {
         result = parse_alias_type ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

MiniPasTypeDecl * MiniPasParser::parse_type_decl ()
{

      MiniPasTypeDecl * result = new MiniPasTypeDecl;
      result->kind = typeDecl;
      storeLocation (result);
      stack_push (result);
      result->name = readIdent ();
      checkSymbol (EQUAL);
      result->definition = parse_type_definition ();
      stack_pop ();
      checkSymbol (SEMICOLON);
      return result;
}

MiniPasItem * MiniPasParser::parse_type_entry ()
{

      MiniPasItem * result = NULL;
      result = parse_type_decl ();
      return result;
}

MiniPasItemSect * MiniPasParser::parse_type_section ()
{

      MiniPasItemSect * result = new MiniPasItemSect;
      result->kind = itemSect;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_type);
      result->items.add (parse_type_entry ());
      stack_pop ();
      while (isSymbol (IDENT))
      {
         result->items.add (parse_type_entry ());
         stack_pop ();
      }
      return result;
}

MiniPasVarDecl * MiniPasParser::parse_var_decl ()
{

      MiniPasVarDecl * result = new MiniPasVarDecl;
      result->kind = varDecl;
      storeLocation (result);
      stack_push (result);
      result->names = parse_name_list ();
      stack_pop ();
      checkSymbol (COLON);
      result->type_id = readIdent ();
      if (isSymbol (EQUAL))
      {
         checkSymbol (EQUAL);
         result->init = parse_expr ();
         stack_pop ();
      }
      checkSymbol (SEMICOLON);
      return result;
}

MiniPasItem * MiniPasParser::parse_var_entry ()
{

      MiniPasItem * result = NULL;
      result = parse_var_decl ();
      return result;
}

MiniPasItemSect * MiniPasParser::parse_var_section ()
{

      MiniPasItemSect * result = new MiniPasItemSect;
      result->kind = itemSect;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_var);
      result->items.add (parse_var_entry ());
      stack_pop ();
      while (isSymbol (IDENT))
      {
         result->items.add (parse_var_entry ());
         stack_pop ();
      }
      return result;
}

MiniPasParamDecl * MiniPasParser::parse_parameter_decl ()
{

      MiniPasParamDecl * result = new MiniPasParamDecl;
      result->kind = paramDecl;
      storeLocation (result);
      stack_push (result);
      if (isSymbol (KEYWORD_var))
      {
         checkSymbol (KEYWORD_var);
         result->mode = VarParam;
      }
      else if (isSymbol (KEYWORD_const))
      {
         checkSymbol (KEYWORD_const);
         result->mode = ConstParam;
      }
      else if (isSymbol (KEYWORD_out))
      {
         checkSymbol (KEYWORD_out);
         result->mode = OutParam;
      }
      else
      {
         result->mode = ValueParam;
      }
      result->names = parse_name_list ();
      stack_pop ();
      checkSymbol (COLON);
      result->type_id = readIdent ();
      if (isSymbol (EQUAL))
      {
         checkSymbol (EQUAL);
         result->init = parse_expr ();
         stack_pop ();
      }
      return result;
}

MiniPasItem * MiniPasParser::parse_parameter_entry ()
{

      MiniPasItem * result = NULL;
      result = parse_parameter_decl ();
      return result;
}

MiniPasItemSect * MiniPasParser::parse_formal_parameters ()
{

      MiniPasItemSect * result = new MiniPasItemSect;
      result->kind = itemSect;
      storeLocation (result);
      stack_push (result);
      if (isSymbol (LPAREN))
      {
         checkSymbol (LPAREN);
         result->items.add (parse_parameter_entry ());
         stack_pop ();
         while (isSymbol (SEMICOLON))
         {
            checkSymbol (SEMICOLON);
            result->items.add (parse_parameter_entry ());
            stack_pop ();
         }
         checkSymbol (RPAREN);
      }
      return result;
}

MiniPasQualifiedName * MiniPasParser::parse_qualified_name ()
{

      MiniPasQualifiedName * result = new MiniPasQualifiedName;
      result->kind = qualifiedName;
      storeLocation (result);
      stack_push (result);
      result->first = readIdent ();
      if (isSymbol (DOT))
      {
         checkSymbol (DOT);
         result->second = readIdent ();
      }
      return result;
}

MiniPasFuncDecl * MiniPasParser::parse_function_head (MiniPasFuncDecl * result)
{

      if (isSymbol (KEYWORD_function))
      {
         checkSymbol (KEYWORD_function);
         result->is_function = true;
      }
      else if (isSymbol (KEYWORD_procedure))
      {
         checkSymbol (KEYWORD_procedure);
         result->is_function = false;
      }
      else {
         stop ("Unexpected token");
      }
      result->function_name = parse_qualified_name ();
      stack_pop ();
      result->params = parse_formal_parameters ();
      stack_pop ();
      if (isSymbol (COLON))
      {
         checkSymbol (COLON);
         result->result_type = readIdent ();
      }
      checkSymbol (SEMICOLON);
      return result;
}

MiniPasFuncDecl * MiniPasParser::parse_function_header ()
{

      MiniPasFuncDecl * result = new MiniPasFuncDecl;
      result->kind = funcDecl;
      storeLocation (result);
      stack_push (result);
      parse_function_head (result);
      if (isSymbol (KEYWORD_forward))
      {
         checkSymbol (KEYWORD_forward);
         checkSymbol (SEMICOLON);
         result->forward = true;
      }
      return result;
}

MiniPasFuncDecl * MiniPasParser::parse_function_implementation ()
{

      MiniPasFuncDecl * result = new MiniPasFuncDecl;
      result->kind = funcDecl;
      storeLocation (result);
      stack_push (result);
      parse_function_head (result);
      if (isSymbol (KEYWORD_forward))
      {
         checkSymbol (KEYWORD_forward);
         checkSymbol (SEMICOLON);
         result->forward = true;
      }
      else if (testSymbols (set_8))
      {
         result->local = parse_declaration_list ();
         stack_pop ();
         checkSymbol (KEYWORD_begin);
         result->body = parse_statement_list ();
         stack_pop ();
         checkSymbol (KEYWORD_end);
         checkSymbol (SEMICOLON);
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

MiniPasItem * MiniPasParser::parse_declaration ()
{

      MiniPasItem * result = NULL;
      if (isSymbol (KEYWORD_const))
      {
         result = parse_const_section ();
      }
      else if (isSymbol (KEYWORD_type))
      {
         result = parse_type_section ();
      }
      else if (isSymbol (KEYWORD_var))
      {
         result = parse_var_section ();
      }
      else if (isSymbol (KEYWORD_function) || isSymbol (KEYWORD_procedure))
      {
         result = parse_function_implementation ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

MiniPasItemSect * MiniPasParser::parse_declaration_list ()
{

      MiniPasItemSect * result = new MiniPasItemSect;
      result->kind = itemSect;
      storeLocation (result);
      stack_push (result);
      while (testSymbols (set_9))
      {
         result->items.add (parse_declaration ());
         stack_pop ();
      }
      return result;
}

MiniPasItem * MiniPasParser::parse_interface_declaration ()
{

      MiniPasItem * result = NULL;
      if (isSymbol (KEYWORD_const))
      {
         result = parse_const_section ();
      }
      else if (isSymbol (KEYWORD_type))
      {
         result = parse_type_section ();
      }
      else if (isSymbol (KEYWORD_var))
      {
         result = parse_var_section ();
      }
      else if (isSymbol (KEYWORD_function) || isSymbol (KEYWORD_procedure))
      {
         result = parse_function_header ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

MiniPasItemSect * MiniPasParser::parse_interface_declaration_list ()
{

      MiniPasItemSect * result = new MiniPasItemSect;
      result->kind = itemSect;
      storeLocation (result);
      stack_push (result);
      while (testSymbols (set_9))
      {
         result->items.add (parse_interface_declaration ());
         stack_pop ();
      }
      return result;
}

MiniPasModule * MiniPasParser::parse_unit_decl ()
{

      MiniPasModule * result = new MiniPasModule;
      result->kind = moduleDecl;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_unit);
      result->name = readIdent ();
      result->module_kind = UnitModule;
      checkSymbol (SEMICOLON);
      checkSymbol (KEYWORD_interface);
      result->interface_uses = parse_uses_section ();
      stack_pop ();
      result->interface_decl = parse_interface_declaration_list ();
      stack_pop ();
      checkSymbol (KEYWORD_implementation);
      result->implementation_uses = parse_uses_section ();
      stack_pop ();
      result->implementation_decl = parse_declaration_list ();
      stack_pop ();
      if (isSymbol (KEYWORD_initialization))
      {
         checkSymbol (KEYWORD_initialization);
         result->init = parse_statement_list ();
         stack_pop ();
      }
      if (isSymbol (KEYWORD_finalization) || isSymbol (KEYWORD_begin))
      {
         if (isSymbol (KEYWORD_finalization))
         {
            checkSymbol (KEYWORD_finalization);
            result->finish = parse_statement_list ();
            stack_pop ();
         }
         else if (isSymbol (KEYWORD_begin))
         {
            checkSymbol (KEYWORD_begin);
            result->init = parse_statement_list ();
            stack_pop ();
         }
         else {
            stop ("Unexpected token");
         }
      }
      checkSymbol (KEYWORD_end);
      checkSymbol (DOT);
      return result;
}

MiniPasModule * MiniPasParser::parse_program_decl ()
{

      MiniPasModule * result = new MiniPasModule;
      result->kind = moduleDecl;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_program);
      result->name = readIdent ();
      result->module_kind = ProgramModule;
      checkSymbol (SEMICOLON);
      result->implementation_uses = parse_uses_section ();
      stack_pop ();
      result->implementation_decl = parse_declaration_list ();
      stack_pop ();
      checkSymbol (KEYWORD_begin);
      result->init = parse_statement_list ();
      stack_pop ();
      checkSymbol (KEYWORD_end);
      checkSymbol (DOT);
      return result;
}

MiniPasModule * MiniPasParser::parse_library_decl ()
{

      MiniPasModule * result = new MiniPasModule;
      result->kind = moduleDecl;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_library);
      result->name = readIdent ();
      result->module_kind = LibraryModule;
      checkSymbol (SEMICOLON);
      result->implementation_uses = parse_uses_section ();
      stack_pop ();
      result->implementation_decl = parse_declaration_list ();
      stack_pop ();
      checkSymbol (KEYWORD_begin);
      result->init = parse_statement_list ();
      stack_pop ();
      checkSymbol (KEYWORD_end);
      checkSymbol (DOT);
      return result;
}

MiniPasModule * MiniPasParser::parse_module_decl ()
{

      MiniPasModule * result = NULL;
      if (isSymbol (KEYWORD_unit))
      {
         result = parse_unit_decl ();
      }
      else if (isSymbol (KEYWORD_program))
      {
         result = parse_program_decl ();
      }
      else if (isSymbol (KEYWORD_library))
      {
         result = parse_library_decl ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

bool MiniPasParser::isSymbol (CmmSymbol sym)
{

      return symbol == sym;
}

void MiniPasParser::checkSymbol (CmmSymbol sym)
{
      if (symbol != sym)
      {
         stop (conv (sym) + " expected");
      }
      advance ();
}

bool MiniPasParser::testSymbols (const unsigned char table [ ])
{
      int pos = symbol / 8;
      int bit = symbol % 8;
      return table [pos]  &  (1 << bit);
}

CLOSE_NAMESPACE
