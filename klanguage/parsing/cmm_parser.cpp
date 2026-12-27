#include "cmm_parser.hpp"

OPEN_NAMESPACE

const unsigned char set_0 [15] = {2, 16, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 4, 0};
// set_0 :  IDENT & = this

const unsigned char set_1 [15] = {62, 128, 0, 0, 4, 0, 1, 0, 0, 0, 0, 4, 0, 4, 0};
// set_1 :  IDENT NUMBER REAL_NUMBER CHAR_LITERAL STRING_LITERAL ( :: [ operator this

const unsigned char set_2 [15] = {0, 0, 0, 0, 0, 0, 0, 0, 4, 2, 0, 0, 65, 0, 0};
// set_2 :  const_cast dynamic_cast reinterpret_cast static_cast

const unsigned char set_3 [15] = {0, 0, 0, 0, 0, 0, 0, 136, 0, 65, 48, 0, 12, 0, 82};
// set_3 :  bool char double float int long short signed unsigned void wchar_t

const unsigned char set_4 [15] = {2, 0, 0, 0, 4, 0, 0, 140, 10, 81, 120, 132, 44, 128, 122};
// set_4 :  IDENT :: ~ bool char const constexpr double explicit float inline int long mutable operator register short signed static typename unsigned virtual void volatile wchar_t

const unsigned char set_5 [15] = {0, 128, 16, 21, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0};
// set_5 :  ( ++ -- -> . [

const unsigned char set_6 [15] = {62, 145, 154, 1, 4, 0, 33, 188, 255, 251, 255, 135, 255, 255, 255};
// set_6 :  IDENT NUMBER REAL_NUMBER CHAR_LITERAL STRING_LITERAL ! & ( * + ++ - -- :: [ { ~ bool break case char class const const_cast constexpr continue default delete do double dynamic_cast enum explicit extern float for friend goto if inline int long mutable namespace new noexcept operator register reinterpret_cast return short signed sizeof static static_cast struct switch template this throw try typedef typeid typename union unsigned using virtual void volatile wchar_t while

const unsigned char set_7 [15] = {62, 128, 0, 0, 4, 0, 1, 140, 14, 83, 120, 132, 109, 196, 122};
// set_7 :  IDENT NUMBER REAL_NUMBER CHAR_LITERAL STRING_LITERAL ( :: [ ~ bool char const const_cast constexpr double dynamic_cast explicit float inline int long mutable operator register reinterpret_cast short signed static static_cast this typeid typename unsigned virtual void volatile wchar_t

const unsigned char set_8 [15] = {2, 0, 0, 0, 4, 0, 0, 136, 2, 65, 48, 4, 12, 128, 114};
// set_8 :  IDENT :: bool char const double float int long operator short signed typename unsigned void volatile wchar_t

const unsigned char set_9 [15] = {62, 145, 154, 1, 4, 0, 1, 140, 78, 83, 120, 135, 125, 204, 122};
// set_9 :  IDENT NUMBER REAL_NUMBER CHAR_LITERAL STRING_LITERAL ! & ( * + ++ - -- :: [ ~ bool char const const_cast constexpr delete double dynamic_cast explicit float inline int long mutable new noexcept operator register reinterpret_cast short signed sizeof static static_cast this throw typeid typename unsigned virtual void volatile wchar_t

const unsigned char set_10 [15] = {0, 0, 0, 0, 32, 25, 0, 0, 0, 0, 0, 0, 0, 0, 0};
// set_10 :  < <= > >=

const unsigned char set_11 [15] = {0, 72, 36, 2, 129, 194, 144, 0, 0, 0, 0, 0, 0, 0, 0};
// set_11 :  %= &= *= += -= /= <<= = >>= ? ^= |=

const unsigned char set_12 [15] = {62, 145, 154, 1, 20, 0, 33, 188, 255, 251, 126, 135, 255, 253, 255};
// set_12 :  IDENT NUMBER REAL_NUMBER CHAR_LITERAL STRING_LITERAL ! & ( * + ++ - -- :: ; [ { ~ bool break case char class const const_cast constexpr continue default delete do double dynamic_cast enum explicit extern float for goto if inline int long mutable new noexcept operator register reinterpret_cast return short signed sizeof static static_cast struct switch this throw try typedef typeid typename union unsigned using virtual void volatile wchar_t while

const unsigned char set_13 [15] = {62, 145, 154, 1, 4, 0, 33, 140, 78, 83, 120, 135, 125, 204, 122};
// set_13 :  IDENT NUMBER REAL_NUMBER CHAR_LITERAL STRING_LITERAL ! & ( * + ++ - -- :: [ { ~ bool char const const_cast constexpr delete double dynamic_cast explicit float inline int long mutable new noexcept operator register reinterpret_cast short signed sizeof static static_cast this throw typeid typename unsigned virtual void volatile wchar_t

const unsigned char set_14 [15] = {2, 176, 66, 0, 22, 2, 35, 0, 0, 0, 0, 4, 0, 0, 0};
// set_14 :  IDENT & && ( * , : :: ; = [ [[ { operator

const unsigned char set_15 [15] = {0, 0, 0, 0, 0, 0, 0, 0, 8, 16, 72, 128, 32, 0, 8};
// set_15 :  constexpr explicit inline mutable register static virtual

const unsigned char set_16 [15] = {0, 0, 0, 0, 0, 0, 0, 0, 8, 16, 73, 128, 32, 0, 8};
// set_16 :  constexpr explicit friend inline mutable register static virtual

const unsigned char set_17 [15] = {0, 0, 0, 0, 0, 0, 0, 128, 0, 0, 48, 0, 4, 0, 0};
// set_17 :  char int long short

const unsigned char set_18 [15] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 48, 0, 8, 0, 2};
// set_18 :  double int long signed unsigned

const unsigned char set_19 [15] = {2, 128, 0, 0, 4, 0, 1, 0, 0, 0, 0, 4, 0, 0, 0};
// set_19 :  IDENT ( :: [ operator

const unsigned char set_20 [15] = {62, 145, 154, 65, 4, 0, 1, 140, 78, 83, 120, 135, 125, 204, 122};
// set_20 :  IDENT NUMBER REAL_NUMBER CHAR_LITERAL STRING_LITERAL ! & ( * + ++ - -- ... :: [ ~ bool char const const_cast constexpr delete double dynamic_cast explicit float inline int long mutable new noexcept operator register reinterpret_cast short signed sizeof static static_cast this throw typeid typename unsigned virtual void volatile wchar_t

const unsigned char set_21 [15] = {62, 145, 154, 17, 4, 0, 33, 140, 78, 83, 120, 135, 125, 204, 122};
// set_21 :  IDENT NUMBER REAL_NUMBER CHAR_LITERAL STRING_LITERAL ! & ( * + ++ - -- . :: [ { ~ bool char const const_cast constexpr delete double dynamic_cast explicit float inline int long mutable new noexcept operator register reinterpret_cast short signed sizeof static static_cast this throw typeid typename unsigned virtual void volatile wchar_t

const unsigned char set_22 [15] = {2, 176, 2, 0, 4, 2, 3, 0, 0, 0, 0, 4, 0, 0, 0};
// set_22 :  IDENT & && ( * :: = [ [[ operator

const unsigned char set_23 [15] = {62, 145, 154, 1, 20, 0, 33, 140, 207, 251, 253, 135, 253, 239, 255};
// set_23 :  IDENT NUMBER REAL_NUMBER CHAR_LITERAL STRING_LITERAL ! & ( * + ++ - -- :: ; [ { ~ bool char class const const_cast constexpr delete do double dynamic_cast enum explicit extern float for friend if inline int long mutable namespace new noexcept operator register reinterpret_cast short signed sizeof static static_cast struct switch template this throw typedef typeid typename union unsigned using virtual void volatile wchar_t while

const unsigned char set_24 [15] = {62, 145, 154, 1, 20, 0, 33, 140, 79, 219, 125, 247, 253, 238, 255};
// set_24 :  IDENT NUMBER REAL_NUMBER CHAR_LITERAL STRING_LITERAL ! & ( * + ++ - -- :: ; [ { ~ bool char class const const_cast constexpr delete double dynamic_cast enum explicit float for friend if inline int long mutable new noexcept operator private protected public register reinterpret_cast short signed sizeof static static_cast struct template this throw typedef typeid typename union unsigned using virtual void volatile wchar_t while

const unsigned char set_25 [15] = {2, 0, 0, 0, 4, 0, 0, 136, 3, 65, 48, 4, 12, 130, 114};
// set_25 :  IDENT :: bool char class const double float int long operator short signed template typename unsigned void volatile wchar_t


CmmSimpleName * CmmParser::parse_simple_name ()
{

      CmmSimpleName * result = new CmmSimpleName;
      result->kind = simpleName;
      storeLocation (result);
      stack_push (result);
      result->id = readIdent ();
      on_simple_name (result);
      return result;
}

CmmName * CmmParser::parse_global_variant ()
{

      CmmName * result = NULL;
      if (isSymbol (IDENT))
      {
         result = parse_simple_name ();
      }
      else if (isSymbol (KEYWORD_operator))
      {
         result = parse_special_function ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

CmmGlobalName * CmmParser::parse_global_name ()
{

      CmmGlobalName * result = new CmmGlobalName;
      result->kind = globalName;
      storeLocation (result);
      stack_push (result);
      checkSymbol (SCOPE);
      result->inner_name = parse_global_variant ();
      stack_pop ();
      return result;
}

CmmName * CmmParser::parse_base_variant ()
{

      CmmName * result = NULL;
      if (isSymbol (SCOPE))
      {
         result = parse_global_name ();
      }
      else if (isSymbol (IDENT))
      {
         result = parse_simple_name ();
      }
      else if (isSymbol (KEYWORD_operator))
      {
         result = parse_special_function ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

CmmName * CmmParser::parse_base_name ()
{

      CmmName * result = NULL;
      result = parse_base_variant ();
      on_base_name (result);
      return result;
}

CmmDestructorName * CmmParser::parse_destructor_name ()
{

      CmmDestructorName * result = new CmmDestructorName;
      result->kind = destructorName;
      storeLocation (result);
      stack_push (result);
      checkSymbol (BIT_NOT);
      result->inner_name = parse_simple_name ();
      stack_pop ();
      return result;
}

CmmName * CmmParser::parse_cont_variant ()
{

      CmmName * result = NULL;
      if (isSymbol (IDENT))
      {
         result = parse_simple_name ();
      }
      else if (isSymbol (KEYWORD_operator))
      {
         result = parse_special_function ();
      }
      else if (isSymbol (BIT_NOT))
      {
         result = parse_destructor_name ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

CmmCompoundName * CmmParser::parse_cont_name (CmmName * store)
{

      CmmCompoundName * result = new CmmCompoundName;
      result->kind = compoundName;
      storeLocation (result);
      result->left = store;
      stack_pop ();
      stack_push (result);
      checkSymbol (SCOPE);
      result->right = parse_cont_variant ();
      stack_pop ();
      on_cont_name (result);
      return result;
}

CmmTemplateName * CmmParser::parse_template_name (CmmName * store)
{

      CmmTemplateName * result = new CmmTemplateName;
      result->kind = templateName;
      storeLocation (result);
      result->left = store;
      stack_pop ();
      stack_push (result);
      result->template_args = parse_template_arg_list ();
      stack_pop ();
      on_template_name (result);
      return result;
}

CmmName * CmmParser::parse_field_name ()
{

      CmmName * result = NULL;
      result = parse_field_scoped_name ();
      while (isSymbol (LESS) && is_template_name (result))
      {
         result = parse_template_name (result);
         on_base_name (result);
      }
      return result;
}

CmmName * CmmParser::parse_field_scoped_name ()
{

      CmmName * result = NULL;
      result = parse_field_start ();
      while (isSymbol (SCOPE))
      {
         result = parse_cont_name (result);
         on_base_name (result);
      }
      return result;
}

CmmName * CmmParser::parse_field_start ()
{

      CmmName * result = NULL;
      if (isSymbol (IDENT))
      {
         result = parse_simple_name ();
      }
      else if (isSymbol (KEYWORD_operator))
      {
         result = parse_special_function ();
      }
      else if (isSymbol (BIT_NOT))
      {
         result = parse_destructor_name ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

CmmName * CmmParser::parse_qualified_name ()
{

      CmmName * result = NULL;
      result = parse_base_name ();
      while (isSymbol (SCOPE) || isSymbol (LESS) && is_template_name (result))
      {
         if (isSymbol (SCOPE))
         {
            result = parse_cont_name (result);
            on_base_name (result);
         }
         else if (isSymbol (LESS) && is_template_name (result))
         {
            result = parse_template_name (result);
            on_base_name (result);
         }
         else {
            stop ("Unexpected token");
         }
      }
      return result;
}

CmmExpr * CmmParser::parse_primary_expr ()
{

      CmmExpr * result = NULL;
      if (isSymbol (IDENT) || isSymbol (SCOPE) || isSymbol (KEYWORD_operator))
      {
         result = parse_ident_expr ();
      }
      else if (isSymbol (NUMBER))
      {
         result = parse_int_value ();
      }
      else if (isSymbol (REAL_NUMBER))
      {
         result = parse_real_value ();
      }
      else if (isSymbol (CHAR_LITERAL))
      {
         result = parse_char_value ();
      }
      else if (isSymbol (STRING_LITERAL))
      {
         result = parse_string_value ();
      }
      else if (isSymbol (KEYWORD_this))
      {
         result = parse_this_expr ();
      }
      else if (isSymbol (LBRACKET))
      {
         result = parse_lambda_value ();
      }
      else if (isSymbol (LPAREN))
      {
         result = parse_subexpr_expr ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

CmmName * CmmParser::parse_ident_expr ()
{

      CmmName * result = NULL;
      result = parse_qualified_name ();
      on_ident_expr (result);
      return result;
}

CmmIntValue * CmmParser::parse_int_value ()
{

      CmmIntValue * result = new CmmIntValue;
      result->kind = intValue;
      storeLocation (result);
      stack_push (result);
      result->value = readNumber ();
      on_int_value (result);
      return result;
}

CmmRealValue * CmmParser::parse_real_value ()
{

      CmmRealValue * result = new CmmRealValue;
      result->kind = realValue;
      storeLocation (result);
      stack_push (result);
      result->value = readReal ();
      on_real_value (result);
      return result;
}

CmmCharValue * CmmParser::parse_char_value ()
{

      CmmCharValue * result = new CmmCharValue;
      result->kind = charValue;
      storeLocation (result);
      stack_push (result);
      result->value = readQuotedCharAsString ();
      on_char_value (result);
      return result;
}

CmmStringValue * CmmParser::parse_string_value ()
{

      CmmStringValue * result = new CmmStringValue;
      result->kind = stringValue;
      storeLocation (result);
      stack_push (result);
      result->value = readQuotedString ();
      result->cont = parse_string_cont ();
      stack_pop ();
      on_string_value (result);
      return result;
}

CmmStringCont * CmmParser::parse_string_cont ()
{

      CmmStringCont * result = new CmmStringCont;
      result->kind = stringCont;
      storeLocation (result);
      stack_push (result);
      while (isSymbol (STRING_LITERAL))
      {
         result->add (parse_string_item ());
         stack_pop ();
      }
      return result;
}

CmmStringItem * CmmParser::parse_string_item ()
{

      CmmStringItem * result = new CmmStringItem;
      result->kind = stringItem;
      storeLocation (result);
      stack_push (result);
      result->value = readQuotedString ();
      return result;
}

CmmThisExpr * CmmParser::parse_this_expr ()
{

      CmmThisExpr * result = new CmmThisExpr;
      result->kind = thisExpr;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_this);
      on_this_expr (result);
      return result;
}

CmmExpr * CmmParser::parse_lambda_value ()
{

      CmmExpr * result = NULL;
      result = parse_lambda_expr ();
      on_lambda_value (result);
      return result;
}

CmmLambdaExpr * CmmParser::parse_lambda_expr ()
{

      CmmLambdaExpr * result = new CmmLambdaExpr;
      result->kind = lambdaExpr;
      storeLocation (result);
      stack_push (result);
      checkSymbol (LBRACKET);
      result->captures = parse_lambda_capture_list ();
      stack_pop ();
      checkSymbol (RBRACKET);
      on_open_lambda (result);
      if (isSymbol (LPAREN))
      {
         checkSymbol (LPAREN);
         result->has_parameters = true;
         result->parameters = parse_parameter_declaration_list ();
         stack_pop ();
         checkSymbol (RPAREN);
      }
      on_lambda_parameters (result);
      if (isSymbol (KEYWORD_mutable))
      {
         checkSymbol (KEYWORD_mutable);
         result->a_mutable = true;
      }
      if (isSymbol (ARROW))
      {
         checkSymbol (ARROW);
         result->result_type = parse_type_id ();
         stack_pop ();
      }
      result->body = parse_compound_stat ();
      stack_pop ();
      on_close_lambda (result);
      return result;
}

CmmLambdaCaptures * CmmParser::parse_lambda_capture_list ()
{

      CmmLambdaCaptures * result = new CmmLambdaCaptures;
      result->kind = lambdaCaptures;
      storeLocation (result);
      stack_push (result);
      if (testSymbols (set_0))
      {
         result->add (parse_lambda_capture ());
         stack_pop ();
         while (isSymbol (COMMA))
         {
            checkSymbol (COMMA);
            result->add (parse_lambda_capture ());
            stack_pop ();
         }
      }
      return result;
}

CmmLambdaCapture * CmmParser::parse_lambda_capture ()
{

      CmmLambdaCapture * result = new CmmLambdaCapture;
      result->kind = lambdaCapture;
      storeLocation (result);
      stack_push (result);
      if (isSymbol (ASSIGN))
      {
         checkSymbol (ASSIGN);
         result->by_copy = true;
      }
      else if (isSymbol (BIT_AND))
      {
         checkSymbol (BIT_AND);
         result->by_reference = true;
         if (isSymbol (IDENT))
         {
            result->name = readIdent ();
         }
      }
      else if (isSymbol (KEYWORD_this))
      {
         checkSymbol (KEYWORD_this);
         result->a_this = true;
      }
      else if (isSymbol (IDENT))
      {
         result->name = readIdent ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

CmmSubexprExpr * CmmParser::parse_subexpr_expr ()
{

      CmmSubexprExpr * result = new CmmSubexprExpr;
      result->kind = subexprExpr;
      storeLocation (result);
      stack_push (result);
      checkSymbol (LPAREN);
      result->param = parse_expr ();
      stack_pop ();
      result->ptr = parse_ptr_specifier_list ();
      stack_pop ();
      checkSymbol (RPAREN);
      on_subexpr_expr (result);
      return result;
}

CmmExpr * CmmParser::parse_postfix_start ()
{

      CmmExpr * result = NULL;
      if (testSymbols (set_1))
      {
         result = parse_primary_expr ();
      }
      else if (testSymbols (set_2))
      {
         result = parse_modern_cast_expr ();
      }
      else if (isSymbol (KEYWORD_typeid))
      {
         result = parse_typeid_expr ();
      }
      else if (isSymbol (KEYWORD_typename))
      {
         result = parse_type_name ();
      }
      else if (testSymbols (set_3))
      {
         result = parse_simple_type ();
      }
      else if (isSymbol (KEYWORD_const))
      {
         result = parse_const_specifier ();
      }
      else if (isSymbol (KEYWORD_volatile))
      {
         result = parse_volatile_specifier ();
      }
      else if (testSymbols (set_4))
      {
         result = parse_decl_specifier ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

CmmModernCastExpr * CmmParser::parse_modern_cast_expr ()
{

      CmmModernCastExpr * result = new CmmModernCastExpr;
      result->kind = modernCastExpr;
      storeLocation (result);
      stack_push (result);
      if (isSymbol (KEYWORD_dynamic_cast))
      {
         checkSymbol (KEYWORD_dynamic_cast);
         result->cast_kind = dynamicCast;
      }
      else if (isSymbol (KEYWORD_static_cast))
      {
         checkSymbol (KEYWORD_static_cast);
         result->cast_kind = staticCast;
      }
      else if (isSymbol (KEYWORD_const_cast))
      {
         checkSymbol (KEYWORD_const_cast);
         result->cast_kind = constCast;
      }
      else if (isSymbol (KEYWORD_reinterpret_cast))
      {
         checkSymbol (KEYWORD_reinterpret_cast);
         result->cast_kind = reinterpreterCast;
      }
      else {
         stop ("Unexpected token");
      }
      checkSymbol (LESS);
      result->type = parse_type_id ();
      stack_pop ();
      checkSymbol (GREATER);
      checkSymbol (LPAREN);
      result->param = parse_expr ();
      stack_pop ();
      checkSymbol (RPAREN);
      on_modern_cast_expr (result);
      return result;
}

CmmTypeidExpr * CmmParser::parse_typeid_expr ()
{

      CmmTypeidExpr * result = new CmmTypeidExpr;
      result->kind = typeidExpr;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_typeid);
      checkSymbol (LPAREN);
      result->value = parse_expr ();
      stack_pop ();
      checkSymbol (RPAREN);
      on_typeid_expr (result);
      return result;
}

CmmExpr * CmmParser::parse_postfix_expr ()
{

      CmmExpr * result = NULL;
      result = parse_postfix_start ();
      if (is_postfix_expression (result))
      {
         while (isSymbol (LBRACKET) || isSymbol (LPAREN) || isSymbol (DOT) || isSymbol (ARROW) || isSymbol (INC) || isSymbol (DEC))
         {
            if (isSymbol (LBRACKET))
            {
               result = parse_index_expr (result);
               on_new_expr (result);
            }
            else if (isSymbol (LPAREN))
            {
               result = parse_call_expr (result);
               on_new_expr (result);
            }
            else if (isSymbol (DOT))
            {
               result = parse_field_expr (result);
               on_new_expr (result);
            }
            else if (isSymbol (ARROW))
            {
               result = parse_ptr_field_expr (result);
               on_new_expr (result);
            }
            else if (isSymbol (INC))
            {
               result = parse_post_inc_expr (result);
               on_new_expr (result);
            }
            else if (isSymbol (DEC))
            {
               result = parse_post_dec_expr (result);
               on_new_expr (result);
            }
            else {
               stop ("Unexpected token");
            }
         }
      }
      return result;
}

CmmIndexExpr * CmmParser::parse_index_expr (CmmExpr * store)
{

      CmmIndexExpr * result = new CmmIndexExpr;
      result->kind = indexExpr;
      storeLocation (result);
      result->left = store;
      stack_pop ();
      stack_push (result);
      checkSymbol (LBRACKET);
      result->param_list = parse_expr_list ();
      stack_pop ();
      checkSymbol (RBRACKET);
      on_index_expr (result);
      return result;
}

CmmCallExpr * CmmParser::parse_call_expr (CmmExpr * store)
{

      CmmCallExpr * result = new CmmCallExpr;
      result->kind = callExpr;
      storeLocation (result);
      result->left = store;
      stack_pop ();
      stack_push (result);
      checkSymbol (LPAREN);
      result->param_list = parse_expr_list ();
      stack_pop ();
      checkSymbol (RPAREN);
      on_call_expr (result);
      return result;
}

CmmGroupExpr * CmmParser::parse_group_expr (CmmExpr * store)
{

      CmmGroupExpr * result = new CmmGroupExpr;
      result->kind = groupExpr;
      storeLocation (result);
      result->left = store;
      stack_pop ();
      stack_push (result);
      checkSymbol (LBRACE);
      result->param_list = parse_statement_list ();
      stack_pop ();
      checkSymbol (RBRACE);
      return result;
}

CmmFieldExpr * CmmParser::parse_field_expr (CmmExpr * store)
{

      CmmFieldExpr * result = new CmmFieldExpr;
      result->kind = fieldExpr;
      storeLocation (result);
      result->left = store;
      stack_pop ();
      stack_push (result);
      checkSymbol (DOT);
      result->field_name = parse_field_name ();
      stack_pop ();
      on_field_expr (result);
      return result;
}

CmmPtrFieldExpr * CmmParser::parse_ptr_field_expr (CmmExpr * store)
{

      CmmPtrFieldExpr * result = new CmmPtrFieldExpr;
      result->kind = ptrFieldExpr;
      storeLocation (result);
      result->left = store;
      stack_pop ();
      stack_push (result);
      checkSymbol (ARROW);
      result->field_name = parse_field_name ();
      stack_pop ();
      on_ptr_field_expr (result);
      return result;
}

CmmPostIncExpr * CmmParser::parse_post_inc_expr (CmmExpr * store)
{

      CmmPostIncExpr * result = new CmmPostIncExpr;
      result->kind = postIncExpr;
      storeLocation (result);
      result->left = store;
      stack_pop ();
      stack_push (result);
      checkSymbol (INC);
      on_post_inc_expr (result);
      return result;
}

CmmPostDecExpr * CmmParser::parse_post_dec_expr (CmmExpr * store)
{

      CmmPostDecExpr * result = new CmmPostDecExpr;
      result->kind = postDecExpr;
      storeLocation (result);
      result->left = store;
      stack_pop ();
      stack_push (result);
      checkSymbol (DEC);
      on_post_dec_expr (result);
      return result;
}

CmmItemSect * CmmParser::parse_expr_list ()
{

      CmmItemSect * result = new CmmItemSect;
      result->kind = itemSect;
      storeLocation (result);
      stack_push (result);
      if (testSymbols (set_6))
      {
         result->add (parse_versatile_expr ());
         stack_pop ();
         while (isSymbol (COMMA))
         {
            checkSymbol (COMMA);
            result->add (parse_versatile_expr ());
            stack_pop ();
         }
      }
      return result;
}

CmmExpr * CmmParser::parse_unary_expr ()
{

      CmmExpr * result = NULL;
      if (isSymbol (INC))
      {
         result = parse_inc_expr ();
         on_new_expr (result);
      }
      else if (isSymbol (DEC))
      {
         result = parse_dec_expr ();
         on_new_expr (result);
      }
      else if (isSymbol (STAR))
      {
         result = parse_deref_expr ();
         on_new_expr (result);
      }
      else if (isSymbol (BIT_AND))
      {
         result = parse_addr_expr ();
         on_new_expr (result);
      }
      else if (isSymbol (PLUS))
      {
         result = parse_plus_expr ();
         on_new_expr (result);
      }
      else if (isSymbol (MINUS))
      {
         result = parse_minus_expr ();
         on_new_expr (result);
      }
      else if (isSymbol (BIT_NOT))
      {
         result = parse_bit_not_expr ();
         on_new_expr (result);
      }
      else if (isSymbol (LOG_NOT))
      {
         result = parse_log_not_expr ();
         on_new_expr (result);
      }
      else if (isSymbol (KEYWORD_sizeof))
      {
         result = parse_sizeof_expr ();
         on_new_expr (result);
      }
      else if (isSymbol (KEYWORD_noexcept))
      {
         result = parse_noexcept_expr ();
         on_new_expr (result);
      }
      else if (isSymbol (KEYWORD_new))
      {
         result = parse_allocation_expr ();
         on_new_expr (result);
      }
      else if (isSymbol (KEYWORD_delete))
      {
         result = parse_deallocation_expr ();
         on_new_expr (result);
      }
      else if (isSymbol (KEYWORD_throw))
      {
         result = parse_throw_expr ();
         on_new_expr (result);
      }
      else if (testSymbols (set_7))
      {
         result = parse_postfix_expr ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

CmmIncExpr * CmmParser::parse_inc_expr ()
{

      CmmIncExpr * result = new CmmIncExpr;
      result->kind = incExpr;
      storeLocation (result);
      stack_push (result);
      checkSymbol (INC);
      result->param = parse_cast_expr ();
      stack_pop ();
      on_inc_expr (result);
      return result;
}

CmmDecExpr * CmmParser::parse_dec_expr ()
{

      CmmDecExpr * result = new CmmDecExpr;
      result->kind = decExpr;
      storeLocation (result);
      stack_push (result);
      checkSymbol (DEC);
      result->param = parse_cast_expr ();
      stack_pop ();
      on_dec_expr (result);
      return result;
}

CmmDerefExpr * CmmParser::parse_deref_expr ()
{

      CmmDerefExpr * result = new CmmDerefExpr;
      result->kind = derefExpr;
      storeLocation (result);
      stack_push (result);
      checkSymbol (STAR);
      result->param = parse_cast_expr ();
      stack_pop ();
      on_deref_expr (result);
      return result;
}

CmmAddrExpr * CmmParser::parse_addr_expr ()
{

      CmmAddrExpr * result = new CmmAddrExpr;
      result->kind = addrExpr;
      storeLocation (result);
      stack_push (result);
      checkSymbol (BIT_AND);
      result->param = parse_cast_expr ();
      stack_pop ();
      on_addr_expr (result);
      return result;
}

CmmPlusExpr * CmmParser::parse_plus_expr ()
{

      CmmPlusExpr * result = new CmmPlusExpr;
      result->kind = plusExpr;
      storeLocation (result);
      stack_push (result);
      checkSymbol (PLUS);
      result->param = parse_cast_expr ();
      stack_pop ();
      on_plus_expr (result);
      return result;
}

CmmMinusExpr * CmmParser::parse_minus_expr ()
{

      CmmMinusExpr * result = new CmmMinusExpr;
      result->kind = minusExpr;
      storeLocation (result);
      stack_push (result);
      checkSymbol (MINUS);
      result->param = parse_cast_expr ();
      stack_pop ();
      on_minus_expr (result);
      return result;
}

CmmBitNotExpr * CmmParser::parse_bit_not_expr ()
{

      CmmBitNotExpr * result = new CmmBitNotExpr;
      result->kind = bitNotExpr;
      storeLocation (result);
      stack_push (result);
      checkSymbol (BIT_NOT);
      on_middle_bit_not_expr (result);
      result->param = parse_cast_expr ();
      stack_pop ();
      on_bit_not_expr (result);
      return result;
}

CmmLogNotExpr * CmmParser::parse_log_not_expr ()
{

      CmmLogNotExpr * result = new CmmLogNotExpr;
      result->kind = logNotExpr;
      storeLocation (result);
      stack_push (result);
      checkSymbol (LOG_NOT);
      result->param = parse_cast_expr ();
      stack_pop ();
      on_log_not_expr (result);
      return result;
}

CmmSizeofExpr * CmmParser::parse_sizeof_expr ()
{

      CmmSizeofExpr * result = new CmmSizeofExpr;
      result->kind = sizeofExpr;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_sizeof);
      if (isSymbol (DOTS))
      {
         checkSymbol (DOTS);
         result->a_pack = true;
      }
      result->value = parse_unary_expr ();
      stack_pop ();
      on_sizeof_expr (result);
      return result;
}

CmmNoexceptExpr * CmmParser::parse_noexcept_expr ()
{

      CmmNoexceptExpr * result = new CmmNoexceptExpr;
      result->kind = noexceptExpr;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_noexcept);
      checkSymbol (LPAREN);
      result->param = parse_expr ();
      stack_pop ();
      checkSymbol (RPAREN);
      return result;
}

CmmNewExpr * CmmParser::parse_allocation_expr ()
{

      CmmNewExpr * result = new CmmNewExpr;
      result->kind = newExpr;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_new);
      if (isSymbol (LPAREN))
      {
         result->place = parse_subexpr_expr ();
         stack_pop ();
         if (testSymbols (set_8))
         {
            result->type1 = parse_new_type_id ();
            stack_pop ();
         }
      }
      else if (testSymbols (set_8))
      {
         result->type1 = parse_new_type_id ();
         stack_pop ();
      }
      else {
         stop ("Unexpected token");
      }
      if (isSymbol (LPAREN))
      {
         checkSymbol (LPAREN);
         result->init_list = parse_expr_list ();
         stack_pop ();
         checkSymbol (RPAREN);
      }
      on_allocation_expr (result);
      return result;
}

CmmNewTypeId * CmmParser::parse_new_type_id ()
{

      CmmNewTypeId * result = new CmmNewTypeId;
      result->kind = newTypeId;
      storeLocation (result);
      stack_push (result);
      result->type_spec = parse_type_specifiers ();
      stack_pop ();
      result->ptr = parse_ptr_specifier_list ();
      stack_pop ();
      while (isSymbol (LBRACKET))
      {
         result->add (parse_allocation_array_limit ());
         stack_pop ();
      }
      return result;
}

CmmNewArrayLimit * CmmParser::parse_allocation_array_limit ()
{

      CmmNewArrayLimit * result = new CmmNewArrayLimit;
      result->kind = newArrayLimit;
      storeLocation (result);
      stack_push (result);
      checkSymbol (LBRACKET);
      result->value = parse_expr ();
      stack_pop ();
      checkSymbol (RBRACKET);
      return result;
}

CmmDeleteExpr * CmmParser::parse_deallocation_expr ()
{

      CmmDeleteExpr * result = new CmmDeleteExpr;
      result->kind = deleteExpr;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_delete);
      if (isSymbol (LBRACKET))
      {
         checkSymbol (LBRACKET);
         checkSymbol (RBRACKET);
         result->a_array = true;
      }
      result->param = parse_cast_expr ();
      stack_pop ();
      on_deallocation_expr (result);
      return result;
}

CmmExpr * CmmParser::parse_cast_expr ()
{

      CmmExpr * result = NULL;
      result = parse_unary_expr ();
      if (is_cast_expression (result))
      {
         if (testSymbols (set_9))
         {
            CmmExpr * store = result;
            CmmCastExpr * result0 = new CmmCastExpr;
            storeLocation (result0);
            result0->left = store;
            stack_pop ();
            stack_push (result0);
            result = result0;
            result0->kind = castExpr;
            result0->right = parse_cast_expr ();
            stack_pop ();
            on_new_expr (result);
         }
      }
      return result;
}

CmmExpr * CmmParser::parse_pm_expr ()
{

      CmmExpr * result = NULL;
      result = parse_cast_expr ();
      if (is_binary_expression (result))
      {
         while (isSymbol (DOT_STAR) || isSymbol (ARROW_STAR))
         {
            CmmExpr * store = result;
            CmmBinaryExpr * result0 = new CmmBinaryExpr;
            storeLocation (result0);
            result0->left = store;
            stack_pop ();
            stack_push (result0);
            result = result0;
            if (isSymbol (DOT_STAR))
            {
               checkSymbol (DOT_STAR);
               result0->kind = dotMemberExpr;
            }
            else if (isSymbol (ARROW_STAR))
            {
               checkSymbol (ARROW_STAR);
               result0->kind = arrowMemberExpr;
            }
            else {
               stop ("Unexpected token");
            }
            result0->right = parse_cast_expr ();
            stack_pop ();
            on_binary_expr (result);
            on_new_expr (result);
         }
         on_binary_expr (result);
      }
      return result;
}

CmmExpr * CmmParser::parse_multiplicative_expr ()
{

      CmmExpr * result = NULL;
      result = parse_pm_expr ();
      if (is_binary_expression (result))
      {
         while (isSymbol (STAR) || isSymbol (SLASH) || isSymbol (MOD))
         {
            CmmExpr * store = result;
            CmmBinaryExpr * result0 = new CmmBinaryExpr;
            storeLocation (result0);
            result0->left = store;
            stack_pop ();
            stack_push (result0);
            result = result0;
            if (isSymbol (STAR))
            {
               checkSymbol (STAR);
               result0->kind = mulExpr;
            }
            else if (isSymbol (SLASH))
            {
               checkSymbol (SLASH);
               result0->kind = divExpr;
            }
            else if (isSymbol (MOD))
            {
               checkSymbol (MOD);
               result0->kind = modExpr;
            }
            else {
               stop ("Unexpected token");
            }
            result0->right = parse_pm_expr ();
            stack_pop ();
            on_binary_expr (result);
            on_new_expr (result);
         }
         on_binary_expr (result);
      }
      return result;
}

CmmExpr * CmmParser::parse_additive_expr ()
{

      CmmExpr * result = NULL;
      result = parse_multiplicative_expr ();
      if (is_binary_expression (result))
      {
         while (isSymbol (PLUS) || isSymbol (MINUS))
         {
            CmmExpr * store = result;
            CmmBinaryExpr * result0 = new CmmBinaryExpr;
            storeLocation (result0);
            result0->left = store;
            stack_pop ();
            stack_push (result0);
            result = result0;
            if (isSymbol (PLUS))
            {
               checkSymbol (PLUS);
               result0->kind = addExpr;
            }
            else if (isSymbol (MINUS))
            {
               checkSymbol (MINUS);
               result0->kind = subExpr;
            }
            else {
               stop ("Unexpected token");
            }
            result0->right = parse_multiplicative_expr ();
            stack_pop ();
            on_binary_expr (result);
            on_new_expr (result);
         }
         on_binary_expr (result);
      }
      return result;
}

CmmExpr * CmmParser::parse_shift_expr ()
{

      CmmExpr * result = NULL;
      result = parse_additive_expr ();
      if (is_binary_expression (result))
      {
         while (isSymbol (SHL) || isSymbol (SHR))
         {
            CmmExpr * store = result;
            CmmBinaryExpr * result0 = new CmmBinaryExpr;
            storeLocation (result0);
            result0->left = store;
            stack_pop ();
            stack_push (result0);
            result = result0;
            if (isSymbol (SHL))
            {
               checkSymbol (SHL);
               result0->kind = shlExpr;
            }
            else if (isSymbol (SHR))
            {
               checkSymbol (SHR);
               result0->kind = shrExpr;
            }
            else {
               stop ("Unexpected token");
            }
            result0->right = parse_additive_expr ();
            stack_pop ();
            on_binary_expr (result);
            on_new_expr (result);
         }
         on_binary_expr (result);
      }
      return result;
}

CmmExpr * CmmParser::parse_relational_expr ()
{

      CmmExpr * result = NULL;
      result = parse_shift_expr ();
      if (is_binary_expression (result))
      {
         while (isSymbol (LESS) || isSymbol (GREATER) || isSymbol (LESS_OR_EQUAL) || isSymbol (GREATER_OR_EQUAL))
         {
            CmmExpr * store = result;
            CmmBinaryExpr * result0 = new CmmBinaryExpr;
            storeLocation (result0);
            result0->left = store;
            stack_pop ();
            stack_push (result0);
            result = result0;
            if (isSymbol (LESS))
            {
               checkSymbol (LESS);
               result0->kind = ltExpr;
            }
            else if (isSymbol (GREATER))
            {
               checkSymbol (GREATER);
               result0->kind = gtExpr;
            }
            else if (isSymbol (LESS_OR_EQUAL))
            {
               checkSymbol (LESS_OR_EQUAL);
               result0->kind = leExpr;
            }
            else if (isSymbol (GREATER_OR_EQUAL))
            {
               checkSymbol (GREATER_OR_EQUAL);
               result0->kind = geExpr;
            }
            else {
               stop ("Unexpected token");
            }
            result0->right = parse_shift_expr ();
            stack_pop ();
            on_binary_expr (result);
            on_new_expr (result);
         }
         on_binary_expr (result);
      }
      return result;
}

CmmExpr * CmmParser::parse_equality_expr ()
{

      CmmExpr * result = NULL;
      result = parse_relational_expr ();
      if (is_binary_expression (result))
      {
         while (isSymbol (EQUAL) || isSymbol (UNEQUAL))
         {
            CmmExpr * store = result;
            CmmBinaryExpr * result0 = new CmmBinaryExpr;
            storeLocation (result0);
            result0->left = store;
            stack_pop ();
            stack_push (result0);
            result = result0;
            if (isSymbol (EQUAL))
            {
               checkSymbol (EQUAL);
               result0->kind = eqExpr;
            }
            else if (isSymbol (UNEQUAL))
            {
               checkSymbol (UNEQUAL);
               result0->kind = neExpr;
            }
            else {
               stop ("Unexpected token");
            }
            result0->right = parse_relational_expr ();
            stack_pop ();
            on_binary_expr (result);
            on_new_expr (result);
         }
         on_binary_expr (result);
      }
      return result;
}

CmmExpr * CmmParser::parse_and_expr ()
{

      CmmExpr * result = NULL;
      result = parse_equality_expr ();
      if (is_binary_expression (result))
      {
         while (isSymbol (BIT_AND))
         {
            CmmExpr * store = result;
            CmmBinaryExpr * result0 = new CmmBinaryExpr;
            storeLocation (result0);
            result0->left = store;
            stack_pop ();
            stack_push (result0);
            result = result0;
            checkSymbol (BIT_AND);
            result0->kind = bitAndExpr;
            on_binary_expr (result);
            result0->right = parse_equality_expr ();
            stack_pop ();
            on_binary_expr (result);
            on_new_expr (result);
         }
         on_binary_expr (result);
      }
      return result;
}

CmmExpr * CmmParser::parse_exclusive_or_expr ()
{

      CmmExpr * result = NULL;
      result = parse_and_expr ();
      if (is_binary_expression (result))
      {
         while (isSymbol (BIT_XOR))
         {
            CmmExpr * store = result;
            CmmBinaryExpr * result0 = new CmmBinaryExpr;
            storeLocation (result0);
            result0->left = store;
            stack_pop ();
            stack_push (result0);
            result = result0;
            checkSymbol (BIT_XOR);
            result0->kind = bitXorExpr;
            on_binary_expr (result);
            result0->right = parse_and_expr ();
            stack_pop ();
            on_binary_expr (result);
            on_new_expr (result);
         }
         on_binary_expr (result);
      }
      return result;
}

CmmExpr * CmmParser::parse_inclusive_or_expr ()
{

      CmmExpr * result = NULL;
      result = parse_exclusive_or_expr ();
      if (is_binary_expression (result))
      {
         while (isSymbol (BIT_OR))
         {
            CmmExpr * store = result;
            CmmBinaryExpr * result0 = new CmmBinaryExpr;
            storeLocation (result0);
            result0->left = store;
            stack_pop ();
            stack_push (result0);
            result = result0;
            checkSymbol (BIT_OR);
            result0->kind = bitOrExpr;
            on_binary_expr (result);
            result0->right = parse_exclusive_or_expr ();
            stack_pop ();
            on_binary_expr (result);
            on_new_expr (result);
         }
         on_binary_expr (result);
      }
      return result;
}

CmmExpr * CmmParser::parse_logical_and_expr ()
{

      CmmExpr * result = NULL;
      result = parse_inclusive_or_expr ();
      if (is_binary_expression (result))
      {
         while (isSymbol (LOG_AND))
         {
            CmmExpr * store = result;
            CmmBinaryExpr * result0 = new CmmBinaryExpr;
            storeLocation (result0);
            result0->left = store;
            stack_pop ();
            stack_push (result0);
            result = result0;
            checkSymbol (LOG_AND);
            result0->kind = logAndExpr;
            on_binary_expr (result);
            result0->right = parse_inclusive_or_expr ();
            stack_pop ();
            on_binary_expr (result);
            on_new_expr (result);
         }
         on_binary_expr (result);
      }
      return result;
}

CmmExpr * CmmParser::parse_logical_or_expr ()
{

      CmmExpr * result = NULL;
      result = parse_logical_and_expr ();
      if (is_binary_expression (result))
      {
         while (isSymbol (LOG_OR))
         {
            CmmExpr * store = result;
            CmmBinaryExpr * result0 = new CmmBinaryExpr;
            storeLocation (result0);
            result0->left = store;
            stack_pop ();
            stack_push (result0);
            result = result0;
            checkSymbol (LOG_OR);
            result0->kind = logOrExpr;
            on_binary_expr (result);
            result0->right = parse_logical_and_expr ();
            stack_pop ();
            on_binary_expr (result);
            on_new_expr (result);
         }
         on_binary_expr (result);
      }
      return result;
}

CmmExpr * CmmParser::parse_assignment_expr ()
{

      CmmExpr * result = NULL;
      result = parse_logical_or_expr ();
      if (is_binary_expression (result))
      {
         if (isSymbol (ASSIGN) || isSymbol (PLUS_ASSIGN) || isSymbol (MINUS_ASSIGN) || isSymbol (MUL_ASSIGN) || isSymbol (DIV_ASSIGN) || isSymbol (MOD_ASSIGN) || isSymbol (SHL_ASSIGN) || isSymbol (SHR_ASSIGN) || isSymbol (BIT_AND_ASSIGN) || isSymbol (BIT_XOR_ASSIGN) || isSymbol (BIT_OR_ASSIGN) || isSymbol (QUESTION))
         {
            CmmExpr * store = result;
            CmmAssignmentExpr * result0 = new CmmAssignmentExpr;
            storeLocation (result0);
            result0->left = store;
            stack_pop ();
            stack_push (result0);
            result = result0;
            result0->kind = assignmentExpr;
            if (isSymbol (ASSIGN))
            {
               checkSymbol (ASSIGN);
               result0->kind = assignExpr;
            }
            else if (isSymbol (PLUS_ASSIGN))
            {
               checkSymbol (PLUS_ASSIGN);
               result0->kind = addAssignExpr;
            }
            else if (isSymbol (MINUS_ASSIGN))
            {
               checkSymbol (MINUS_ASSIGN);
               result0->kind = subAssignExpr;
            }
            else if (isSymbol (MUL_ASSIGN))
            {
               checkSymbol (MUL_ASSIGN);
               result0->kind = mulAssignExpr;
            }
            else if (isSymbol (DIV_ASSIGN))
            {
               checkSymbol (DIV_ASSIGN);
               result0->kind = divAssignExpr;
            }
            else if (isSymbol (MOD_ASSIGN))
            {
               checkSymbol (MOD_ASSIGN);
               result0->kind = modAssignExpr;
            }
            else if (isSymbol (SHL_ASSIGN))
            {
               checkSymbol (SHL_ASSIGN);
               result0->kind = shlAssignExpr;
            }
            else if (isSymbol (SHR_ASSIGN))
            {
               checkSymbol (SHR_ASSIGN);
               result0->kind = shrAssignExpr;
            }
            else if (isSymbol (BIT_AND_ASSIGN))
            {
               checkSymbol (BIT_AND_ASSIGN);
               result0->kind = andAssignExpr;
            }
            else if (isSymbol (BIT_XOR_ASSIGN))
            {
               checkSymbol (BIT_XOR_ASSIGN);
               result0->kind = xorAssignExpr;
            }
            else if (isSymbol (BIT_OR_ASSIGN))
            {
               checkSymbol (BIT_OR_ASSIGN);
               result0->kind = orAssignExpr;
            }
            else if (isSymbol (QUESTION))
            {
               checkSymbol (QUESTION);
               result0->kind = condExpr;
               if (testSymbols (set_9))
               {
                  result0->middle = parse_assignment_expr ();
                  stack_pop ();
               }
               on_cond_middle (result0);
               checkSymbol (COLON);
            }
            else {
               stop ("Unexpected token");
            }
            result0->right = parse_assignment_expr ();
            stack_pop ();
            on_binary_expr (result);
            on_new_expr (result);
         }
         on_binary_expr (result);
      }
      return result;
}

CmmExpr * CmmParser::parse_comma_expr ()
{

      CmmExpr * result = NULL;
      result = parse_assignment_expr ();
      if (is_binary_expression (result))
      {
         while (isSymbol (COMMA))
         {
            CmmExpr * store = result;
            CmmCommaExpr * result0 = new CmmCommaExpr;
            storeLocation (result0);
            result0->left = store;
            stack_pop ();
            stack_push (result0);
            result = result0;
            checkSymbol (COMMA);
            result0->kind = commaExpr;
            on_binary_expr (result);
            result0->right = parse_assignment_expr ();
            stack_pop ();
            on_binary_expr (result);
            on_new_expr (result);
         }
         on_binary_expr (result);
      }
      return result;
}

CmmExpr * CmmParser::parse_expr ()
{

      CmmExpr * result = NULL;
      result = parse_comma_expr ();
      on_expr (result);
      return result;
}

CmmExpr * CmmParser::parse_const_expr ()
{

      CmmExpr * result = NULL;
      result = parse_assignment_expr ();
      return result;
}

CmmItem * CmmParser::parse_stat ()
{

      CmmItem * result = NULL;
      if (testSymbols (set_9))
      {
         result = parse_flexible_stat ();
      }
      else if (isSymbol (SEMICOLON))
      {
         result = parse_empty_stat ();
      }
      else if (isSymbol (LBRACE))
      {
         result = parse_compound_stat ();
      }
      else if (isSymbol (KEYWORD_if))
      {
         result = parse_if_stat ();
      }
      else if (isSymbol (KEYWORD_while))
      {
         result = parse_while_stat ();
      }
      else if (isSymbol (KEYWORD_do))
      {
         result = parse_do_stat ();
      }
      else if (isSymbol (KEYWORD_for))
      {
         result = parse_for_stat ();
      }
      else if (isSymbol (KEYWORD_switch))
      {
         result = parse_switch_stat ();
      }
      else if (isSymbol (KEYWORD_case))
      {
         result = parse_case_stat ();
      }
      else if (isSymbol (KEYWORD_default))
      {
         result = parse_default_stat ();
      }
      else if (isSymbol (KEYWORD_break))
      {
         result = parse_break_stat ();
      }
      else if (isSymbol (KEYWORD_continue))
      {
         result = parse_continue_stat ();
      }
      else if (isSymbol (KEYWORD_return))
      {
         result = parse_return_stat ();
      }
      else if (isSymbol (KEYWORD_goto))
      {
         result = parse_goto_stat ();
      }
      else if (isSymbol (KEYWORD_try))
      {
         result = parse_try_stat ();
      }
      else if (isSymbol (KEYWORD_class) || isSymbol (KEYWORD_struct) || isSymbol (KEYWORD_union))
      {
         result = parse_class_declaration ();
      }
      else if (isSymbol (KEYWORD_enum))
      {
         result = parse_enum_declaration ();
      }
      else if (isSymbol (KEYWORD_typedef))
      {
         result = parse_typedef_declaration ();
      }
      else if (isSymbol (KEYWORD_extern))
      {
         result = parse_extern_declaration ();
      }
      else if (isSymbol (KEYWORD_using))
      {
         result = parse_using_declaration ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

CmmItem * CmmParser::parse_nested_stat ()
{

      CmmItem * result = NULL;
      result = parse_stat ();
      return result;
}

CmmItem * CmmParser::parse_tail_stat ()
{

      CmmItem * result = NULL;
      result = parse_stat ();
      return result;
}

CmmEmptyStat * CmmParser::parse_empty_stat ()
{

      CmmEmptyStat * result = new CmmEmptyStat;
      result->kind = emptyStat;
      storeLocation (result);
      stack_push (result);
      checkSymbol (SEMICOLON);
      return result;
}

CmmCompoundStat * CmmParser::parse_compound_stat ()
{

      CmmCompoundStat * result = new CmmCompoundStat;
      result->kind = compoundStat;
      storeLocation (result);
      stack_push (result);
      checkSymbol (LBRACE);
      on_open_compound_statement (result);
      result->body = parse_statement_list ();
      stack_pop ();
      on_close_compound_statement (result);
      checkSymbol (RBRACE);
      return result;
}

CmmItemSect * CmmParser::parse_statement_list ()
{

      CmmItemSect * result = new CmmItemSect;
      result->kind = itemSect;
      storeLocation (result);
      stack_push (result);
      while (testSymbols (set_12))
      {
         on_declaration (result);
         result->add (parse_stat ());
         stack_pop ();
      }
      return result;
}

CmmIfStat * CmmParser::parse_if_stat ()
{

      CmmIfStat * result = new CmmIfStat;
      result->kind = ifStat;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_if);
      checkSymbol (LPAREN);
      result->cond = parse_condition ();
      stack_pop ();
      checkSymbol (RPAREN);
      on_open_if_statement (result);
      result->then_stat = parse_nested_stat ();
      stack_pop ();
      if (isSymbol (KEYWORD_else))
      {
         checkSymbol (KEYWORD_else);
         on_else_statement (result);
         result->else_stat = parse_tail_stat ();
         stack_pop ();
      }
      on_close_if_statement (result);
      return result;
}

CmmWhileStat * CmmParser::parse_while_stat ()
{

      CmmWhileStat * result = new CmmWhileStat;
      result->kind = whileStat;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_while);
      checkSymbol (LPAREN);
      result->cond = parse_condition ();
      stack_pop ();
      checkSymbol (RPAREN);
      on_open_while_statement (result);
      result->body = parse_nested_stat ();
      stack_pop ();
      on_close_while_statement (result);
      return result;
}

CmmDoStat * CmmParser::parse_do_stat ()
{

      CmmDoStat * result = new CmmDoStat;
      result->kind = doStat;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_do);
      on_open_do_statement (result);
      result->body = parse_nested_stat ();
      stack_pop ();
      checkSymbol (KEYWORD_while);
      checkSymbol (LPAREN);
      result->cond_expr = parse_expr ();
      stack_pop ();
      checkSymbol (RPAREN);
      checkSymbol (SEMICOLON);
      on_do_stat (result);
      return result;
}

CmmForStat * CmmParser::parse_for_stat ()
{

      CmmForStat * result = new CmmForStat;
      result->kind = forStat;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_for);
      checkSymbol (LPAREN);
      if (testSymbols (set_9))
      {
         result->from_expr = parse_condition ();
         stack_pop ();
      }
      if (isSymbol (COLON))
      {
         checkSymbol (COLON);
         result->iter_expr = parse_expr ();
         stack_pop ();
      }
      else if (isSymbol (SEMICOLON))
      {
         checkSymbol (SEMICOLON);
         if (testSymbols (set_9))
         {
            result->cond_expr = parse_expr ();
            stack_pop ();
         }
         checkSymbol (SEMICOLON);
         if (testSymbols (set_9))
         {
            result->step_expr = parse_expr ();
            stack_pop ();
         }
      }
      else {
         stop ("Unexpected token");
      }
      checkSymbol (RPAREN);
      on_open_for_statement (result);
      result->body = parse_nested_stat ();
      stack_pop ();
      on_close_for_statement (result);
      return result;
}

CmmSwitchStat * CmmParser::parse_switch_stat ()
{

      CmmSwitchStat * result = new CmmSwitchStat;
      result->kind = switchStat;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_switch);
      checkSymbol (LPAREN);
      result->cond = parse_condition ();
      stack_pop ();
      checkSymbol (RPAREN);
      on_open_switch_statement (result);
      result->body = parse_nested_stat ();
      stack_pop ();
      on_close_switch_statement (result);
      return result;
}

CmmCaseStat * CmmParser::parse_case_stat ()
{

      CmmCaseStat * result = new CmmCaseStat;
      result->kind = caseStat;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_case);
      result->case_expr = parse_expr ();
      stack_pop ();
      if (isSymbol (DOTS))
      {
         checkSymbol (DOTS);
         result->case_high = parse_expr ();
         stack_pop ();
      }
      checkSymbol (COLON);
      return result;
}

CmmDefaultStat * CmmParser::parse_default_stat ()
{

      CmmDefaultStat * result = new CmmDefaultStat;
      result->kind = defaultStat;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_default);
      checkSymbol (COLON);
      return result;
}

CmmBreakStat * CmmParser::parse_break_stat ()
{

      CmmBreakStat * result = new CmmBreakStat;
      result->kind = breakStat;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_break);
      checkSymbol (SEMICOLON);
      return result;
}

CmmContinueStat * CmmParser::parse_continue_stat ()
{

      CmmContinueStat * result = new CmmContinueStat;
      result->kind = continueStat;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_continue);
      checkSymbol (SEMICOLON);
      return result;
}

CmmReturnStat * CmmParser::parse_return_stat ()
{

      CmmReturnStat * result = new CmmReturnStat;
      result->kind = returnStat;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_return);
      if (testSymbols (set_9) || isSymbol (LBRACE))
      {
         if (testSymbols (set_9))
         {
            result->return_expr = parse_expr ();
            stack_pop ();
         }
         else if (isSymbol (LBRACE))
         {
            result->return_list = parse_initializer_list ();
            stack_pop ();
         }
         else {
            stop ("Unexpected token");
         }
      }
      checkSymbol (SEMICOLON);
      on_return_stat (result);
      return result;
}

CmmGotoStat * CmmParser::parse_goto_stat ()
{

      CmmGotoStat * result = new CmmGotoStat;
      result->kind = gotoStat;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_goto);
      result->goto_lab = readIdent ();
      checkSymbol (SEMICOLON);
      return result;
}

CmmItem * CmmParser::parse_flexible_stat ()
{

      CmmItem * result = NULL;
      CmmExpr * result0 = parse_expr ();
      if (isSymbol (COLON) && is_label_stat (result0))
      {
         result = parse_label_stat (result0);
      }
      else if (isSymbol (SEMICOLON) && is_simple_stat (result0))
      {
         result = parse_simple_stat (result0);
      }
      else if (isSymbol (LBRACE) && is_with_stat (result0))
      {
         result = parse_with_stat (result0);
      }
      else if (isSymbol (LPAREN) && is_constructor (result0))
      {
         result = parse_constructor_declaration (result0);
      }
      else
      {
         result = parse_simple_declaration (result0);
      }
      return result;
}

CmmSimpleStat * CmmParser::parse_simple_stat (CmmExpr * store)
{

      CmmSimpleStat * result = new CmmSimpleStat;
      result->kind = simpleStat;
      storeLocation (result);
      result->inner_expr = store;
      stack_pop ();
      stack_push (result);
      on_open_simple_stat (result);
      checkSymbol (SEMICOLON);
      on_simple_statement (result);
      return result;
}

CmmLabelStat * CmmParser::parse_label_stat (CmmExpr * store)
{

      CmmLabelStat * result = new CmmLabelStat;
      result->kind = labelStat;
      storeLocation (result);
      result->inner_expr = store;
      stack_pop ();
      stack_push (result);
      checkSymbol (COLON);
      return result;
}

CmmWithStat * CmmParser::parse_with_stat (CmmExpr * store)
{

      CmmWithStat * result = new CmmWithStat;
      result->kind = withStat;
      storeLocation (result);
      result->inner_expr = store;
      stack_pop ();
      stack_push (result);
      on_open_with_stat (result);
      result->body = parse_compound_stat ();
      stack_pop ();
      on_close_with_stat (result);
      return result;
}

CmmItem * CmmParser::parse_versatile_expr ()
{

      CmmItem * result = NULL;
      if (testSymbols (set_9))
      {
         result = parse_assignment_expr ();
      }
      else if (isSymbol (LBRACE))
      {
         result = parse_compound_stat ();
      }
      else if (isSymbol (KEYWORD_if))
      {
         result = parse_if_stat ();
      }
      else if (isSymbol (KEYWORD_while))
      {
         result = parse_while_stat ();
      }
      else if (isSymbol (KEYWORD_do))
      {
         result = parse_do_stat ();
      }
      else if (isSymbol (KEYWORD_for))
      {
         result = parse_for_stat ();
      }
      else if (isSymbol (KEYWORD_switch))
      {
         result = parse_switch_stat ();
      }
      else if (isSymbol (KEYWORD_class) || isSymbol (KEYWORD_struct) || isSymbol (KEYWORD_union))
      {
         result = parse_class_declaration ();
      }
      else if (isSymbol (KEYWORD_enum))
      {
         result = parse_enum_declaration ();
      }
      else if (isSymbol (KEYWORD_case))
      {
         result = parse_case_stat ();
      }
      else if (isSymbol (KEYWORD_default))
      {
         result = parse_default_stat ();
      }
      else if (isSymbol (KEYWORD_break))
      {
         result = parse_break_stat ();
      }
      else if (isSymbol (KEYWORD_continue))
      {
         result = parse_continue_stat ();
      }
      else if (isSymbol (KEYWORD_return))
      {
         result = parse_return_stat ();
      }
      else if (isSymbol (KEYWORD_goto))
      {
         result = parse_goto_stat ();
      }
      else if (isSymbol (KEYWORD_try))
      {
         result = parse_try_stat ();
      }
      else if (isSymbol (KEYWORD_typedef))
      {
         result = parse_typedef_declaration ();
      }
      else if (isSymbol (KEYWORD_friend))
      {
         result = parse_friend_declaration ();
      }
      else if (isSymbol (KEYWORD_namespace))
      {
         result = parse_namespace_declaration ();
      }
      else if (isSymbol (KEYWORD_using))
      {
         result = parse_using_declaration ();
      }
      else if (isSymbol (KEYWORD_extern))
      {
         result = parse_extern_declaration ();
      }
      else if (isSymbol (KEYWORD_template))
      {
         result = parse_template_declaration ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

CmmDeclSpec * CmmParser::parse_decl_specifier ()
{

      CmmDeclSpec * result = new CmmDeclSpec;
      result->kind = declSpec;
      storeLocation (result);
      stack_push (result);
      if (testSymbols (set_15))
      {
         if (isSymbol (KEYWORD_inline))
         {
            checkSymbol (KEYWORD_inline);
            result->a_inline = true;
         }
         else if (isSymbol (KEYWORD_virtual))
         {
            checkSymbol (KEYWORD_virtual);
            result->a_virtual = true;
         }
         else if (isSymbol (KEYWORD_explicit))
         {
            checkSymbol (KEYWORD_explicit);
            result->a_explicit = true;
         }
         else if (isSymbol (KEYWORD_constexpr))
         {
            checkSymbol (KEYWORD_constexpr);
            result->a_constexpr = true;
         }
         else if (isSymbol (KEYWORD_mutable))
         {
            checkSymbol (KEYWORD_mutable);
            result->a_mutable = true;
         }
         else if (isSymbol (KEYWORD_static))
         {
            checkSymbol (KEYWORD_static);
            result->a_static = true;
         }
         else if (isSymbol (KEYWORD_register))
         {
            checkSymbol (KEYWORD_register);
            result->a_register = true;
         }
         else {
            stop ("Unexpected token");
         }
         while (isSymbol (KEYWORD_inline) || isSymbol (KEYWORD_virtual) || isSymbol (KEYWORD_explicit) || isSymbol (KEYWORD_constexpr) || isSymbol (KEYWORD_friend) || isSymbol (KEYWORD_mutable) || isSymbol (KEYWORD_static) || isSymbol (KEYWORD_register))
         {
            if (isSymbol (KEYWORD_inline))
            {
               checkSymbol (KEYWORD_inline);
               result->a_inline = true;
            }
            else if (isSymbol (KEYWORD_virtual))
            {
               checkSymbol (KEYWORD_virtual);
               result->a_virtual = true;
            }
            else if (isSymbol (KEYWORD_explicit))
            {
               checkSymbol (KEYWORD_explicit);
               result->a_explicit = true;
            }
            else if (isSymbol (KEYWORD_constexpr))
            {
               checkSymbol (KEYWORD_constexpr);
               result->a_constexpr = true;
            }
            else if (isSymbol (KEYWORD_friend))
            {
               checkSymbol (KEYWORD_friend);
               result->a_friend = true;
            }
            else if (isSymbol (KEYWORD_mutable))
            {
               checkSymbol (KEYWORD_mutable);
               result->a_mutable = true;
            }
            else if (isSymbol (KEYWORD_static))
            {
               checkSymbol (KEYWORD_static);
               result->a_static = true;
            }
            else if (isSymbol (KEYWORD_register))
            {
               checkSymbol (KEYWORD_register);
               result->a_register = true;
            }
            else {
               stop ("Unexpected token");
            }
         }
      }
      if (isSymbol (BIT_NOT))
      {
         checkSymbol (BIT_NOT);
         result->a_destructor = true;
         on_middle_decl_specifier (result);
      }
      on_decl_class (result);
      result->type_spec = parse_type_specifiers ();
      stack_pop ();
      on_decl_specifier (result);
      return result;
}

CmmConstSpecifier * CmmParser::parse_const_specifier ()
{

      CmmConstSpecifier * result = new CmmConstSpecifier;
      result->kind = constSpec;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_const);
      on_const_class (result);
      result->type_spec = parse_type_specifiers ();
      stack_pop ();
      on_const_specifier (result);
      return result;
}

CmmVolatileSpecifier * CmmParser::parse_volatile_specifier ()
{

      CmmVolatileSpecifier * result = new CmmVolatileSpecifier;
      result->kind = volatileSpec;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_volatile);
      result->type_spec = parse_type_specifiers ();
      stack_pop ();
      on_volatile_specifier (result);
      return result;
}

CmmSimpleType * CmmParser::parse_simple_type ()
{

      CmmSimpleType * result = new CmmSimpleType;
      result->kind = simpleType;
      storeLocation (result);
      stack_push (result);
      if (isSymbol (KEYWORD_signed))
      {
         checkSymbol (KEYWORD_signed);
         result->a_signed = true;
         if (isSymbol (KEYWORD_short) || isSymbol (KEYWORD_long) || isSymbol (KEYWORD_char) || isSymbol (KEYWORD_int))
         {
            if (isSymbol (KEYWORD_short))
            {
               checkSymbol (KEYWORD_short);
               result->a_short = true;
               if (isSymbol (KEYWORD_int))
               {
                  checkSymbol (KEYWORD_int);
                  result->a_int = true;
               }
            }
            else if (isSymbol (KEYWORD_long))
            {
               checkSymbol (KEYWORD_long);
               result->a_long = true;
               if (isSymbol (KEYWORD_long) || isSymbol (KEYWORD_int))
               {
                  if (isSymbol (KEYWORD_long))
                  {
                     checkSymbol (KEYWORD_long);
                     result->a_long_long = true;
                     if (isSymbol (KEYWORD_int))
                     {
                        checkSymbol (KEYWORD_int);
                        result->a_int = true;
                     }
                  }
                  else if (isSymbol (KEYWORD_int))
                  {
                     checkSymbol (KEYWORD_int);
                     result->a_int = true;
                  }
                  else {
                     stop ("Unexpected token");
                  }
               }
            }
            else if (isSymbol (KEYWORD_char))
            {
               checkSymbol (KEYWORD_char);
               result->a_char = true;
            }
            else if (isSymbol (KEYWORD_int))
            {
               checkSymbol (KEYWORD_int);
               result->a_int = true;
            }
            else {
               stop ("Unexpected token");
            }
         }
      }
      else if (isSymbol (KEYWORD_unsigned))
      {
         checkSymbol (KEYWORD_unsigned);
         result->a_unsigned = true;
         if (isSymbol (KEYWORD_short) || isSymbol (KEYWORD_long) || isSymbol (KEYWORD_char) || isSymbol (KEYWORD_int))
         {
            if (isSymbol (KEYWORD_short))
            {
               checkSymbol (KEYWORD_short);
               result->a_short = true;
               if (isSymbol (KEYWORD_int))
               {
                  checkSymbol (KEYWORD_int);
                  result->a_int = true;
               }
            }
            else if (isSymbol (KEYWORD_long))
            {
               checkSymbol (KEYWORD_long);
               result->a_long = true;
               if (isSymbol (KEYWORD_long) || isSymbol (KEYWORD_int))
               {
                  if (isSymbol (KEYWORD_long))
                  {
                     checkSymbol (KEYWORD_long);
                     result->a_long_long = true;
                     if (isSymbol (KEYWORD_int))
                     {
                        checkSymbol (KEYWORD_int);
                        result->a_int = true;
                     }
                  }
                  else if (isSymbol (KEYWORD_int))
                  {
                     checkSymbol (KEYWORD_int);
                     result->a_int = true;
                  }
                  else {
                     stop ("Unexpected token");
                  }
               }
            }
            else if (isSymbol (KEYWORD_char))
            {
               checkSymbol (KEYWORD_char);
               result->a_char = true;
            }
            else if (isSymbol (KEYWORD_int))
            {
               checkSymbol (KEYWORD_int);
               result->a_int = true;
            }
            else {
               stop ("Unexpected token");
            }
         }
      }
      else if (isSymbol (KEYWORD_short))
      {
         checkSymbol (KEYWORD_short);
         result->a_short = true;
         if (isSymbol (KEYWORD_int) || isSymbol (KEYWORD_unsigned) || isSymbol (KEYWORD_signed))
         {
            if (isSymbol (KEYWORD_int))
            {
               checkSymbol (KEYWORD_int);
               result->a_int = true;
            }
            else if (isSymbol (KEYWORD_unsigned))
            {
               checkSymbol (KEYWORD_unsigned);
               result->a_unsigned = true;
            }
            else if (isSymbol (KEYWORD_signed))
            {
               checkSymbol (KEYWORD_signed);
               result->a_signed = true;
            }
            else {
               stop ("Unexpected token");
            }
         }
      }
      else if (isSymbol (KEYWORD_long))
      {
         checkSymbol (KEYWORD_long);
         result->a_long = true;
         if (isSymbol (KEYWORD_long) || isSymbol (KEYWORD_double) || isSymbol (KEYWORD_int) || isSymbol (KEYWORD_unsigned) || isSymbol (KEYWORD_signed))
         {
            if (isSymbol (KEYWORD_long))
            {
               checkSymbol (KEYWORD_long);
               result->a_long_long = true;
               if (isSymbol (KEYWORD_int))
               {
                  checkSymbol (KEYWORD_int);
                  result->a_int = true;
               }
            }
            else if (isSymbol (KEYWORD_double))
            {
               checkSymbol (KEYWORD_double);
               result->a_long_double = true;
            }
            else if (isSymbol (KEYWORD_int))
            {
               checkSymbol (KEYWORD_int);
               result->a_int = true;
            }
            else if (isSymbol (KEYWORD_unsigned))
            {
               checkSymbol (KEYWORD_unsigned);
               result->a_unsigned = true;
               if (isSymbol (KEYWORD_int))
               {
                  checkSymbol (KEYWORD_int);
                  result->a_int = true;
               }
            }
            else if (isSymbol (KEYWORD_signed))
            {
               checkSymbol (KEYWORD_signed);
               result->a_signed = true;
               if (isSymbol (KEYWORD_int))
               {
                  checkSymbol (KEYWORD_int);
                  result->a_int = true;
               }
            }
            else {
               stop ("Unexpected token");
            }
         }
      }
      else if (isSymbol (KEYWORD_bool))
      {
         checkSymbol (KEYWORD_bool);
         result->a_bool = true;
      }
      else if (isSymbol (KEYWORD_char))
      {
         checkSymbol (KEYWORD_char);
         result->a_char = true;
      }
      else if (isSymbol (KEYWORD_wchar_t))
      {
         checkSymbol (KEYWORD_wchar_t);
         result->a_wchar = true;
      }
      else if (isSymbol (KEYWORD_int))
      {
         checkSymbol (KEYWORD_int);
         result->a_int = true;
      }
      else if (isSymbol (KEYWORD_float))
      {
         checkSymbol (KEYWORD_float);
         result->a_float = true;
      }
      else if (isSymbol (KEYWORD_double))
      {
         checkSymbol (KEYWORD_double);
         result->a_double = true;
      }
      else if (isSymbol (KEYWORD_void))
      {
         checkSymbol (KEYWORD_void);
         result->a_void = true;
      }
      else {
         stop ("Unexpected token");
      }
      on_simple_type (result);
      return result;
}

CmmTypename * CmmParser::parse_type_name ()
{

      CmmTypename * result = new CmmTypename;
      result->kind = typeName;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_typename);
      result->qual_name = parse_qualified_name ();
      stack_pop ();
      on_type_name (result);
      return result;
}

CmmType * CmmParser::parse_type_specifiers ()
{

      CmmType * result = NULL;
      if (testSymbols (set_3))
      {
         result = parse_simple_type ();
      }
      else if (isSymbol (IDENT) || isSymbol (SCOPE) || isSymbol (KEYWORD_operator))
      {
         result = parse_ident_expr ();
      }
      else if (isSymbol (KEYWORD_typename))
      {
         result = parse_type_name ();
      }
      else if (isSymbol (KEYWORD_const))
      {
         result = parse_const_specifier ();
      }
      else if (isSymbol (KEYWORD_volatile))
      {
         result = parse_volatile_specifier ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

CmmPointerDeclarator * CmmParser::parse_pointer_declarator ()
{

      CmmPointerDeclarator * result = new CmmPointerDeclarator;
      result->kind = pointerDeclarator;
      storeLocation (result);
      stack_push (result);
      checkSymbol (STAR);
      result->cv_spec = parse_cv_specifier_list ();
      stack_pop ();
      if (isSymbol (DOTS))
      {
         checkSymbol (DOTS);
         result->a_pack = true;
      }
      result->inner_declarator = parse_declarator ();
      stack_pop ();
      return result;
}

CmmReferenceDeclarator * CmmParser::parse_reference_declarator ()
{

      CmmReferenceDeclarator * result = new CmmReferenceDeclarator;
      result->kind = referenceDeclarator;
      storeLocation (result);
      stack_push (result);
      if (isSymbol (BIT_AND))
      {
         checkSymbol (BIT_AND);
         result->a_rvalue = true;
      }
      else if (isSymbol (LOG_AND))
      {
         checkSymbol (LOG_AND);
         result->a_rrvalue = true;
      }
      else {
         stop ("Unexpected token");
      }
      result->cv_spec = parse_cv_specifier_list ();
      stack_pop ();
      if (isSymbol (DOTS))
      {
         checkSymbol (DOTS);
         result->a_pack = true;
      }
      result->inner_declarator = parse_declarator ();
      stack_pop ();
      return result;
}

CmmCvSpecifier * CmmParser::parse_cv_specifier_list ()
{

      CmmCvSpecifier * result = new CmmCvSpecifier;
      result->kind = cvSpecifier;
      storeLocation (result);
      stack_push (result);
      while (isSymbol (KEYWORD_const) || isSymbol (KEYWORD_volatile))
      {
         if (isSymbol (KEYWORD_const))
         {
            checkSymbol (KEYWORD_const);
            result->cv_const = true;
         }
         else if (isSymbol (KEYWORD_volatile))
         {
            checkSymbol (KEYWORD_volatile);
            result->cv_volatile = true;
         }
         else {
            stop ("Unexpected token");
         }
      }
      return result;
}

CmmBasicDeclarator * CmmParser::parse_basic_declarator ()
{

      CmmBasicDeclarator * result = new CmmBasicDeclarator;
      result->kind = basicDeclarator;
      storeLocation (result);
      stack_push (result);
      result->qual_name = parse_qualified_name ();
      stack_pop ();
      if (isSymbol (SCOPE_STAR))
      {
         checkSymbol (SCOPE_STAR);
         result->member_pointer = true;
         result->cv_spec = parse_cv_specifier_list ();
         stack_pop ();
         result->inner_declarator = parse_declarator ();
         stack_pop ();
      }
      return result;
}

CmmEmptyDeclarator * CmmParser::parse_empty_declarator ()
{

      CmmEmptyDeclarator * result = new CmmEmptyDeclarator;
      result->kind = emptyDeclarator;
      storeLocation (result);
      stack_push (result);
      return result;
}

CmmNestedDeclarator * CmmParser::parse_nested_declarator ()
{

      CmmNestedDeclarator * result = new CmmNestedDeclarator;
      result->kind = nestedDeclarator;
      storeLocation (result);
      stack_push (result);
      checkSymbol (LPAREN);
      result->inner_declarator = parse_declarator ();
      stack_pop ();
      checkSymbol (RPAREN);
      return result;
}

CmmArrayDeclarator * CmmParser::parse_array_declarator (CmmDeclarator * store)
{

      CmmArrayDeclarator * result = new CmmArrayDeclarator;
      result->kind = arrayDeclarator;
      storeLocation (result);
      result->inner_declarator = store;
      stack_pop ();
      stack_push (result);
      checkSymbol (LBRACKET);
      if (testSymbols (set_9))
      {
         result->lim = parse_expr ();
         stack_pop ();
      }
      checkSymbol (RBRACKET);
      return result;
}

CmmFunctionDeclarator * CmmParser::parse_function_declarator (CmmDeclarator * store)
{

      CmmFunctionDeclarator * result = new CmmFunctionDeclarator;
      result->kind = functionDeclarator;
      storeLocation (result);
      result->inner_declarator = store;
      stack_pop ();
      stack_push (result);
      checkSymbol (LPAREN);
      on_open_function_params (result);
      result->parameters = parse_parameter_declaration_list ();
      stack_pop ();
      on_close_function_params (result);
      checkSymbol (RPAREN);
      if (isSymbol (KEYWORD_const))
      {
         checkSymbol (KEYWORD_const);
         result->a_const = true;
      }
      if (isSymbol (KEYWORD_volatile))
      {
         checkSymbol (KEYWORD_volatile);
         result->a_volatile = true;
      }
      if (isSymbol (BIT_AND) || isSymbol (LOG_AND))
      {
         if (isSymbol (BIT_AND))
         {
            checkSymbol (BIT_AND);
            result->a_lvalue_this = true;
         }
         else if (isSymbol (LOG_AND))
         {
            checkSymbol (LOG_AND);
            result->a_rvalue_this = true;
         }
         else {
            stop ("Unexpected token");
         }
      }
      if (isSymbol (KEYWORD_override))
      {
         checkSymbol (KEYWORD_override);
         result->a_override = true;
      }
      if (isSymbol (KEYWORD_noexcept))
      {
         checkSymbol (KEYWORD_noexcept);
         result->a_noexcept = true;
         if (isSymbol (LPAREN))
         {
            checkSymbol (LPAREN);
            result->noexcept_expr = parse_expr ();
            stack_pop ();
            checkSymbol (RPAREN);
         }
      }
      if (isSymbol (KEYWORD_override))
      {
         checkSymbol (KEYWORD_override);
         result->a_override2 = true;
      }
      if (isSymbol (KEYWORD_throw))
      {
         result->exception_spec = parse_exception_specification ();
         stack_pop ();
      }
      return result;
}

CmmDeclarator * CmmParser::parse_entry_declarator ()
{

      CmmDeclarator * result = NULL;
      if (isSymbol (IDENT) || isSymbol (SCOPE) || isSymbol (KEYWORD_operator))
      {
         result = parse_basic_declarator ();
      }
      else if (isSymbol (LPAREN))
      {
         result = parse_nested_declarator ();
      }
      else
      {
         result = parse_empty_declarator ();
      }
      return result;
}

CmmDeclarator * CmmParser::parse_continue_declarator ()
{

      CmmDeclarator * result = NULL;
      result = parse_entry_declarator ();
      while (isSymbol (LBRACKET) || isSymbol (LPAREN))
      {
         if (isSymbol (LBRACKET))
         {
            result = parse_array_declarator (result);
         }
         else if (isSymbol (LPAREN))
         {
            result = parse_function_declarator (result);
         }
         else {
            stop ("Unexpected token");
         }
      }
      return result;
}

CmmDeclarator * CmmParser::parse_declarator ()
{

      CmmDeclarator * result = NULL;
      if (isSymbol (STAR))
      {
         result = parse_pointer_declarator ();
      }
      else if (isSymbol (BIT_AND) || isSymbol (LOG_AND))
      {
         result = parse_reference_declarator ();
      }
      else
      {
         result = parse_continue_declarator ();
      }
      return result;
}

CmmDeclarator * CmmParser::parse_simple_declarator ()
{

      CmmDeclarator * result = NULL;
      result = parse_declarator ();
      on_simple_declarator (result);
      return result;
}

CmmDeclarator * CmmParser::parse_common_declarator ()
{

      CmmDeclarator * result = NULL;
      result = parse_declarator ();
      return result;
}

CmmDeclarator * CmmParser::parse_constructor_declarator ()
{

      CmmDeclarator * result = NULL;
      result = parse_constructor_declarator_detail ();
      return result;
}

CmmConstructorDeclarator * CmmParser::parse_constructor_declarator_detail ()
{

      CmmConstructorDeclarator * result = new CmmConstructorDeclarator;
      result->kind = constructorDeclarator;
      storeLocation (result);
      stack_push (result);
      checkSymbol (LPAREN);
      on_open_ctor_params (result);
      result->parameters = parse_parameter_declaration_list ();
      stack_pop ();
      on_close_ctor_params (result);
      checkSymbol (RPAREN);
      if (isSymbol (KEYWORD_const))
      {
         checkSymbol (KEYWORD_const);
         result->a_const = true;
      }
      if (isSymbol (KEYWORD_noexcept))
      {
         checkSymbol (KEYWORD_noexcept);
         result->a_noexcept = true;
         if (isSymbol (LPAREN))
         {
            checkSymbol (LPAREN);
            result->noexcept_expr = parse_expr ();
            stack_pop ();
            checkSymbol (RPAREN);
         }
      }
      if (isSymbol (KEYWORD_override))
      {
         checkSymbol (KEYWORD_override);
         result->a_override = true;
      }
      if (isSymbol (KEYWORD_throw))
      {
         result->exception_spec = parse_exception_specification ();
         stack_pop ();
      }
      return result;
}

CmmPtrSpecifier * CmmParser::parse_ptr_specifier ()
{

      CmmPtrSpecifier * result = new CmmPtrSpecifier;
      result->kind = ptrSpecifier;
      storeLocation (result);
      stack_push (result);
      if (isSymbol (BIT_AND))
      {
         checkSymbol (BIT_AND);
         result->ref_sprc = true;
      }
      else if (isSymbol (STAR))
      {
         checkSymbol (STAR);
      }
      else {
         stop ("Unexpected token");
      }
      result->cv_spec = parse_cv_specifier_list ();
      stack_pop ();
      return result;
}

CmmPtrSpecifierSect * CmmParser::parse_ptr_specifier_list ()
{

      CmmPtrSpecifierSect * result = new CmmPtrSpecifierSect;
      result->kind = ptrSpecifierSect;
      storeLocation (result);
      stack_push (result);
      while (isSymbol (BIT_AND) || isSymbol (STAR))
      {
         result->add (parse_ptr_specifier ());
         stack_pop ();
      }
      return result;
}

CmmItemSect * CmmParser::parse_parameter_declaration_list ()
{

      CmmItemSect * result = new CmmItemSect;
      result->kind = itemSect;
      storeLocation (result);
      stack_push (result);
      if (testSymbols (set_20))
      {
         result->add (parse_parameter_declaration ());
         stack_pop ();
         while (isSymbol (COMMA))
         {
            checkSymbol (COMMA);
            result->add (parse_parameter_declaration ());
            stack_pop ();
         }
      }
      return result;
}

CmmItem * CmmParser::parse_parameter_declaration ()
{

      CmmItem * result = NULL;
      if (testSymbols (set_9))
      {
         result = parse_plain_parameter ();
      }
      else if (isSymbol (DOTS))
      {
         result = parse_dots_parameter ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

CmmSimpleDecl * CmmParser::parse_plain_parameter ()
{

      CmmSimpleDecl * result = new CmmSimpleDecl;
      result->kind = simpleDecl;
      storeLocation (result);
      stack_push (result);
      result->type_spec = parse_expr ();
      stack_pop ();
      if (isSymbol (DOTS))
      {
         checkSymbol (DOTS);
         result->a_pack = true;
      }
      result->declarator = parse_common_declarator ();
      stack_pop ();
      on_initializer (result);
      if (isSymbol (ASSIGN))
      {
         result->init = parse_initializer ();
         stack_pop ();
      }
      result->attr = parse_attr_list ();
      stack_pop ();
      on_parameter_item (result);
      return result;
}

CmmDotsParam * CmmParser::parse_dots_parameter ()
{

      CmmDotsParam * result = new CmmDotsParam;
      result->kind = dotsParam;
      storeLocation (result);
      stack_push (result);
      checkSymbol (DOTS);
      return result;
}

CmmTypeid * CmmParser::parse_type_id ()
{

      CmmTypeid * result = new CmmTypeid;
      storeLocation (result);
      stack_push (result);
      result->type_spec = parse_type_specifiers ();
      stack_pop ();
      result->declarator = parse_common_declarator ();
      stack_pop ();
      return result;
}

CmmInitializer * CmmParser::parse_initializer ()
{

      CmmInitializer * result = new CmmInitializer;
      result->kind = initializerKind;
      storeLocation (result);
      stack_push (result);
      checkSymbol (ASSIGN);
      if (isSymbol (KEYWORD_default))
      {
         checkSymbol (KEYWORD_default);
         result->a_default = true;
      }
      else if (isSymbol (KEYWORD_delete))
      {
         checkSymbol (KEYWORD_delete);
         result->a_delete = true;
      }
      else if (testSymbols (set_21))
      {
         result->value = parse_initializer_item ();
         stack_pop ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

CmmInitItem * CmmParser::parse_initializer_item ()
{

      CmmInitItem * result = NULL;
      if (isSymbol (DOT))
      {
         result = parse_designated_initializer ();
      }
      else if (testSymbols (set_9))
      {
         result = parse_simple_initializer ();
      }
      else if (isSymbol (LBRACE))
      {
         result = parse_initializer_list ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

CmmInitDesignated * CmmParser::parse_designated_initializer ()
{

      CmmInitDesignated * result = new CmmInitDesignated;
      result->kind = initDesignated;
      storeLocation (result);
      stack_push (result);
      checkSymbol (DOT);
      result->name = readIdent ();
      if (isSymbol (LPAREN))
      {
         checkSymbol (LPAREN);
         result->index = parse_const_expr ();
         stack_pop ();
         checkSymbol (RPAREN);
      }
      if (isSymbol (DOT))
      {
         checkSymbol (DOT);
         result->sub_name = readIdent ();
      }
      checkSymbol (ASSIGN);
      result->value = parse_initializer_item ();
      stack_pop ();
      return result;
}

CmmInitSimple * CmmParser::parse_simple_initializer ()
{

      CmmInitSimple * result = new CmmInitSimple;
      result->kind = initSimple;
      storeLocation (result);
      stack_push (result);
      result->inner_expr = parse_assignment_expr ();
      stack_pop ();
      return result;
}

CmmInitList * CmmParser::parse_initializer_list ()
{

      CmmInitList * result = new CmmInitList;
      result->kind = initList;
      storeLocation (result);
      stack_push (result);
      checkSymbol (LBRACE);
      if (testSymbols (set_21))
      {
         result->add (parse_initializer_item ());
         stack_pop ();
         while (isSymbol (COMMA))
         {
            checkSymbol (COMMA);
            if (testSymbols (set_21))
            {
               result->add (parse_initializer_item ());
               stack_pop ();
            }
         }
      }
      on_init_list (result);
      checkSymbol (RBRACE);
      return result;
}

CmmAttr * CmmParser::parse_attr_item ()
{

      CmmAttr * result = new CmmAttr;
      result->kind = attrKind;
      storeLocation (result);
      stack_push (result);
      result->attr_expr = parse_assignment_expr ();
      stack_pop ();
      return result;
}

CmmAttrGroup * CmmParser::parse_attr_group ()
{

      CmmAttrGroup * result = new CmmAttrGroup;
      result->kind = attrGroup;
      storeLocation (result);
      stack_push (result);
      checkSymbol (ATTR_OPEN);
      result->add (parse_attr_item ());
      stack_pop ();
      while (isSymbol (COMMA))
      {
         checkSymbol (COMMA);
         result->add (parse_attr_item ());
         stack_pop ();
      }
      checkSymbol (RBRACKET);
      checkSymbol (RBRACKET);
      return result;
}

CmmAttrSect * CmmParser::parse_attr_list ()
{

      CmmAttrSect * result = new CmmAttrSect;
      result->kind = attrSect;
      storeLocation (result);
      stack_push (result);
      while (isSymbol (ATTR_OPEN))
      {
         result->add (parse_attr_group ());
         stack_pop ();
      }
      return result;
}

CmmSimpleDecl * CmmParser::parse_simple_declaration (CmmExpr * store)
{

      CmmSimpleDecl * result = new CmmSimpleDecl;
      result->kind = simpleDecl;
      storeLocation (result);
      result->type_spec = store;
      stack_pop ();
      stack_push (result);
      on_open_simple_declaration (result);
      result->declarator = parse_simple_declarator ();
      stack_pop ();
      if (isSymbol (COLON))
      {
         checkSymbol (COLON);
         result->width = parse_logical_or_expr ();
         stack_pop ();
      }
      on_initializer (result);
      if (is_deferred_init (result))
      {
         result->a_deferred_init = true;
      }
      else
      {
         if (isSymbol (ASSIGN))
         {
            result->init = parse_initializer ();
            stack_pop ();
         }
      }
      result->attr = parse_attr_list ();
      stack_pop ();
      on_simple_item (result);
      result->continue_block = parse_continue_list ();
      stack_pop ();
      if (isSymbol (SEMICOLON))
      {
         checkSymbol (SEMICOLON);
      }
      else
      {
         on_open_function (result);
         if (is_deferred_body (result))
         {
            result->a_deferred = true;
         }
         else if (isSymbol (LBRACE))
         {
            result->body = parse_compound_stat ();
            stack_pop ();
         }
         on_close_function (result);
      }
      on_simple_declaration (result);
      return result;
}

CmmItemSect * CmmParser::parse_continue_list ()
{

      CmmItemSect * result = new CmmItemSect;
      result->kind = itemSect;
      storeLocation (result);
      stack_push (result);
      while (isSymbol (COMMA))
      {
         checkSymbol (COMMA);
         result->add (parse_continue_item ());
         stack_pop ();
      }
      return result;
}

CmmItem * CmmParser::parse_continue_item ()
{

      CmmItem * result = NULL;
      result = parse_continue_declaration ();
      return result;
}

CmmSimpleDecl * CmmParser::parse_continue_declaration ()
{

      CmmSimpleDecl * result = new CmmSimpleDecl;
      result->kind = simpleDecl;
      storeLocation (result);
      stack_push (result);
      result->declarator = parse_simple_declarator ();
      stack_pop ();
      if (isSymbol (COLON))
      {
         checkSymbol (COLON);
         result->width = parse_logical_or_expr ();
         stack_pop ();
      }
      if (isSymbol (ASSIGN))
      {
         result->init = parse_initializer ();
         stack_pop ();
      }
      result->attr = parse_attr_list ();
      stack_pop ();
      on_continue_declaration (result);
      return result;
}

CmmConstructorDecl * CmmParser::parse_constructor_declaration (CmmExpr * store)
{

      CmmConstructorDecl * result = new CmmConstructorDecl;
      result->kind = constructorDecl;
      storeLocation (result);
      result->type_spec = store;
      stack_pop ();
      stack_push (result);
      on_open_constructor_declaration (result);
      result->declarator = parse_constructor_declarator ();
      stack_pop ();
      result->attr = parse_attr_list ();
      stack_pop ();
      on_simple_item (result);
      if (isSymbol (SEMICOLON) || isSymbol (ASSIGN))
      {
         if (isSymbol (ASSIGN))
         {
            checkSymbol (ASSIGN);
            result->a_assign = true;
            if (isSymbol (NUMBER))
            {
               result->pure_value = readNumber ();
               result->a_pure = true;
            }
            else if (isSymbol (KEYWORD_delete))
            {
               checkSymbol (KEYWORD_delete);
               result->a_delete = true;
            }
            else if (isSymbol (KEYWORD_default))
            {
               checkSymbol (KEYWORD_default);
               result->a_default = true;
            }
            else {
               stop ("Unexpected token");
            }
         }
         checkSymbol (SEMICOLON);
      }
      else
      {
         on_open_function (result);
         if (is_deferred_body (result))
         {
            result->a_deferred = true;
         }
         else if (isSymbol (COLON) || isSymbol (LBRACE))
         {
            if (isSymbol (COLON))
            {
               checkSymbol (COLON);
               result->ctor_init = parse_ctor_initializer ();
               stack_pop ();
            }
            result->body = parse_compound_stat ();
            stack_pop ();
         }
         on_close_function (result);
      }
      on_simple_declaration (result);
      return result;
}

CmmItem * CmmParser::parse_condition ()
{

      CmmItem * result = NULL;
      CmmExpr * result0 = parse_expr ();
      if (is_expression (result0))
      {
         result = parse_condition_value (result0);
      }
      else
      {
         result = parse_condition_declaration (result0);
      }
      return result;
}

CmmSimpleDecl * CmmParser::parse_condition_declaration (CmmExpr * store)
{

      CmmSimpleDecl * result = new CmmSimpleDecl;
      result->kind = simpleDecl;
      storeLocation (result);
      result->type_spec = store;
      stack_pop ();
      stack_push (result);
      result->declarator = parse_simple_declarator ();
      stack_pop ();
      if (isSymbol (ASSIGN))
      {
         result->init = parse_initializer ();
         stack_pop ();
      }
      result->attr = parse_attr_list ();
      stack_pop ();
      on_simple_item (result);
      return result;
}

CmmSimpleStat * CmmParser::parse_condition_value (CmmExpr * store)
{

      CmmSimpleStat * result = new CmmSimpleStat;
      result->kind = simpleStat;
      storeLocation (result);
      result->inner_expr = store;
      stack_pop ();
      stack_push (result);
      return result;
}

CmmItemSect * CmmParser::parse_declaration_list ()
{

      CmmItemSect * result = new CmmItemSect;
      result->kind = itemSect;
      storeLocation (result);
      stack_push (result);
      on_declaration_list (result);
      while (testSymbols (set_23))
      {
         on_declaration (result);
         result->add (parse_declaration ());
         stack_pop ();
         on_added_declaration (result);
      }
      return result;
}

CmmItem * CmmParser::parse_declaration ()
{

      CmmItem * result = NULL;
      if (testSymbols (set_9))
      {
         result = parse_flexible_stat ();
      }
      else if (isSymbol (SEMICOLON))
      {
         result = parse_empty_stat ();
      }
      else if (isSymbol (LBRACE))
      {
         result = parse_compound_stat ();
      }
      else if (isSymbol (KEYWORD_if))
      {
         result = parse_if_stat ();
      }
      else if (isSymbol (KEYWORD_while))
      {
         result = parse_while_stat ();
      }
      else if (isSymbol (KEYWORD_do))
      {
         result = parse_do_stat ();
      }
      else if (isSymbol (KEYWORD_for))
      {
         result = parse_for_stat ();
      }
      else if (isSymbol (KEYWORD_switch))
      {
         result = parse_switch_stat ();
      }
      else if (isSymbol (KEYWORD_class) || isSymbol (KEYWORD_struct) || isSymbol (KEYWORD_union))
      {
         result = parse_class_declaration ();
      }
      else if (isSymbol (KEYWORD_enum))
      {
         result = parse_enum_declaration ();
      }
      else if (isSymbol (KEYWORD_typedef))
      {
         result = parse_typedef_declaration ();
      }
      else if (isSymbol (KEYWORD_friend))
      {
         result = parse_friend_declaration ();
      }
      else if (isSymbol (KEYWORD_namespace))
      {
         result = parse_namespace_declaration ();
      }
      else if (isSymbol (KEYWORD_using))
      {
         result = parse_using_declaration ();
      }
      else if (isSymbol (KEYWORD_extern))
      {
         result = parse_extern_declaration ();
      }
      else if (isSymbol (KEYWORD_template))
      {
         result = parse_template_declaration ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

CmmNamespace * CmmParser::parse_namespace_declaration ()
{

      CmmNamespace * result = new CmmNamespace;
      result->kind = namespaceDecl;
      storeLocation (result);
      stack_push (result);
      on_start_namespace (result);
      checkSymbol (KEYWORD_namespace);
      result->name = readIdent ();
      result->attr = parse_attr_list ();
      stack_pop ();
      on_namespace (result);
      checkSymbol (LBRACE);
      on_open_namespace (result);
      result->members = parse_declaration_list ();
      stack_pop ();
      on_close_namespace (result);
      checkSymbol (RBRACE);
      on_stop_namespace (result);
      return result;
}

CmmUsing * CmmParser::parse_using_declaration ()
{

      CmmUsing * result = new CmmUsing;
      result->kind = usingDecl;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_using);
      if (isSymbol (KEYWORD_namespace) || isSymbol (KEYWORD_typename))
      {
         if (isSymbol (KEYWORD_namespace))
         {
            checkSymbol (KEYWORD_namespace);
            result->a_namespace = true;
         }
         else if (isSymbol (KEYWORD_typename))
         {
            checkSymbol (KEYWORD_typename);
            result->a_typename = true;
         }
         else {
            stop ("Unexpected token");
         }
      }
      result->qual_name = parse_qualified_name ();
      stack_pop ();
      if (isSymbol (ASSIGN))
      {
         checkSymbol (ASSIGN);
         result->alias_type = parse_type_id ();
         stack_pop ();
      }
      on_using (result);
      checkSymbol (SEMICOLON);
      return result;
}

CmmExtern * CmmParser::parse_extern_declaration ()
{

      CmmExtern * result = new CmmExtern;
      result->kind = externDecl;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_extern);
      if (isSymbol (STRING_LITERAL))
      {
         result->language = readQuotedString ();
      }
      on_open_extern (result);
      if (isSymbol (LBRACE))
      {
         checkSymbol (LBRACE);
         result->members = parse_declaration_list ();
         stack_pop ();
         checkSymbol (RBRACE);
      }
      else if (testSymbols (set_23))
      {
         result->inner_declaration = parse_declaration ();
         stack_pop ();
      }
      else {
         stop ("Unexpected token");
      }
      on_close_extern (result);
      return result;
}

CmmTypedef * CmmParser::parse_typedef_declaration ()
{

      CmmTypedef * result = new CmmTypedef;
      result->kind = typedefDecl;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_typedef);
      on_open_typedef (result);
      result->type_spec = parse_typedef_type ();
      stack_pop ();
      result->declarator = parse_simple_declarator ();
      stack_pop ();
      on_typedef (result);
      checkSymbol (SEMICOLON);
      return result;
}

CmmType * CmmParser::parse_typedef_type ()
{

      CmmType * result = NULL;
      if (testSymbols (set_8))
      {
         result = parse_type_specifiers ();
      }
      else if (isSymbol (KEYWORD_class) || isSymbol (KEYWORD_struct) || isSymbol (KEYWORD_union))
      {
         result = parse_class_declaration ();
      }
      else if (isSymbol (KEYWORD_enum))
      {
         result = parse_enum_declaration ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

CmmFriend * CmmParser::parse_friend_declaration ()
{

      CmmFriend * result = new CmmFriend;
      result->kind = friendDecl;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_friend);
      result->inner_declaration = parse_declaration ();
      stack_pop ();
      return result;
}

CmmEnum * CmmParser::parse_enum_declaration ()
{

      CmmEnum * result = new CmmEnum;
      result->kind = enumDecl;
      storeLocation (result);
      stack_push (result);
      on_start_enum (result);
      checkSymbol (KEYWORD_enum);
      if (isSymbol (KEYWORD_class) || isSymbol (KEYWORD_struct))
      {
         if (isSymbol (KEYWORD_class))
         {
            checkSymbol (KEYWORD_class);
            result->a_scoped = true;
         }
         else if (isSymbol (KEYWORD_struct))
         {
            checkSymbol (KEYWORD_struct);
            result->a_scoped = true;
         }
         else {
            stop ("Unexpected token");
         }
      }
      if (isSymbol (IDENT))
      {
         result->name = readIdent ();
      }
      if (isSymbol (COLON))
      {
         checkSymbol (COLON);
         result->base_type = parse_type_specifiers ();
         stack_pop ();
      }
      on_enum (result);
      if (isSymbol (LBRACE))
      {
         checkSymbol (LBRACE);
         on_open_enum (result);
         result->enum_items = parse_enum_list ();
         stack_pop ();
         on_close_enum (result);
         checkSymbol (RBRACE);
      }
      if (isSymbol (SEMICOLON))
      {
         checkSymbol (SEMICOLON);
      }
      on_stop_enum (result);
      return result;
}

CmmEnumSect * CmmParser::parse_enum_list ()
{

      CmmEnumSect * result = new CmmEnumSect;
      result->kind = enumSect;
      storeLocation (result);
      stack_push (result);
      if (isSymbol (IDENT))
      {
         result->add (parse_enumerator ());
         stack_pop ();
         while (isSymbol (COMMA))
         {
            checkSymbol (COMMA);
            if (isSymbol (IDENT))
            {
               result->add (parse_enumerator ());
               stack_pop ();
            }
         }
      }
      return result;
}

CmmEnumItem * CmmParser::parse_enumerator ()
{

      CmmEnumItem * result = new CmmEnumItem;
      result->kind = enumItem;
      storeLocation (result);
      stack_push (result);
      result->name = readIdent ();
      on_enum_item (result);
      if (isSymbol (ASSIGN))
      {
         checkSymbol (ASSIGN);
         result->init_value = parse_const_expr ();
         stack_pop ();
      }
      return result;
}

CmmClass * CmmParser::parse_class_declaration ()
{

      CmmClass * result = new CmmClass;
      result->kind = classDecl;
      storeLocation (result);
      stack_push (result);
      on_start_class (result);
      if (isSymbol (KEYWORD_class))
      {
         checkSymbol (KEYWORD_class);
         result->style = classStyle;
      }
      else if (isSymbol (KEYWORD_struct))
      {
         checkSymbol (KEYWORD_struct);
         result->style = structStyle;
      }
      else if (isSymbol (KEYWORD_union))
      {
         checkSymbol (KEYWORD_union);
         result->style = unionStyle;
      }
      else {
         stop ("Unexpected token");
      }
      if (isSymbol (IDENT))
      {
         result->name = readIdent ();
         while (isSymbol (SCOPE))
         {
            checkSymbol (SCOPE);
            on_class_qualifier (result);
            result->name = readIdent ();
         }
      }
      on_class_name (result);
      if (is_skipped_spec (result))
      {
         result->a_skipped_spec = true;
      }
      else
      {
         if (isSymbol (LESS))
         {
            checkSymbol (LESS);
            result->template_params = parse_template_param_list ();
            stack_pop ();
            checkSymbol (GREATER);
         }
      }
      result->attr = parse_attr_list ();
      stack_pop ();
      on_class (result);
      if (isSymbol (COLON) || isSymbol (LBRACE))
      {
         if (isSymbol (COLON))
         {
            checkSymbol (COLON);
            result->base_list = parse_base_specifier_list ();
            stack_pop ();
         }
         checkSymbol (LBRACE);
         on_open_class (result);
         result->members = parse_member_list ();
         stack_pop ();
         on_close_class (result);
         checkSymbol (RBRACE);
      }
      if (isSymbol (SEMICOLON))
      {
         checkSymbol (SEMICOLON);
      }
      on_stop_class (result);
      return result;
}

CmmMemberVisibility * CmmParser::parse_member_visibility ()
{

      CmmMemberVisibility * result = new CmmMemberVisibility;
      result->kind = visibilityKind;
      storeLocation (result);
      stack_push (result);
      if (isSymbol (KEYWORD_private))
      {
         checkSymbol (KEYWORD_private);
         result->access = privateAccess;
      }
      else if (isSymbol (KEYWORD_protected))
      {
         checkSymbol (KEYWORD_protected);
         result->access = protectedAccess;
      }
      else if (isSymbol (KEYWORD_public))
      {
         checkSymbol (KEYWORD_public);
         result->access = publicAccess;
      }
      else {
         stop ("Unexpected token");
      }
      on_member_visibility (result);
      checkSymbol (COLON);
      return result;
}

CmmItem * CmmParser::parse_member_item ()
{

      CmmItem * result = NULL;
      if (isSymbol (KEYWORD_private) || isSymbol (KEYWORD_protected) || isSymbol (KEYWORD_public))
      {
         result = parse_member_visibility ();
      }
      else if (testSymbols (set_9))
      {
         result = parse_flexible_stat ();
      }
      else if (isSymbol (SEMICOLON))
      {
         result = parse_empty_stat ();
      }
      else if (isSymbol (LBRACE))
      {
         result = parse_compound_stat ();
      }
      else if (isSymbol (KEYWORD_if))
      {
         result = parse_if_stat ();
      }
      else if (isSymbol (KEYWORD_while))
      {
         result = parse_while_stat ();
      }
      else if (isSymbol (KEYWORD_for))
      {
         result = parse_for_stat ();
      }
      else if (isSymbol (KEYWORD_class) || isSymbol (KEYWORD_struct) || isSymbol (KEYWORD_union))
      {
         result = parse_class_declaration ();
      }
      else if (isSymbol (KEYWORD_enum))
      {
         result = parse_enum_declaration ();
      }
      else if (isSymbol (KEYWORD_typedef))
      {
         result = parse_typedef_declaration ();
      }
      else if (isSymbol (KEYWORD_friend))
      {
         result = parse_friend_declaration ();
      }
      else if (isSymbol (KEYWORD_using))
      {
         result = parse_using_declaration ();
      }
      else if (isSymbol (KEYWORD_template))
      {
         result = parse_template_declaration ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

CmmItemSect * CmmParser::parse_member_list ()
{

      CmmItemSect * result = new CmmItemSect;
      result->kind = itemSect;
      storeLocation (result);
      stack_push (result);
      while (testSymbols (set_24))
      {
         on_declaration (result);
         on_start_member_item (result);
         result->add (parse_member_item ());
         stack_pop ();
         on_added_declaration (result);
      }
      return result;
}

CmmBaseSect * CmmParser::parse_base_specifier_list ()
{

      CmmBaseSect * result = new CmmBaseSect;
      result->kind = baseSect;
      storeLocation (result);
      stack_push (result);
      result->add (parse_base_specifier ());
      stack_pop ();
      while (isSymbol (COMMA))
      {
         checkSymbol (COMMA);
         result->add (parse_base_specifier ());
         stack_pop ();
      }
      return result;
}

CmmBaseItem * CmmParser::parse_base_specifier ()
{

      CmmBaseItem * result = new CmmBaseItem;
      result->kind = baseItem;
      storeLocation (result);
      stack_push (result);
      if (isSymbol (KEYWORD_virtual))
      {
         checkSymbol (KEYWORD_virtual);
         result->a_virtual = true;
      }
      if (isSymbol (KEYWORD_private))
      {
         checkSymbol (KEYWORD_private);
         result->access = privateBase;
      }
      else if (isSymbol (KEYWORD_protected))
      {
         checkSymbol (KEYWORD_protected);
         result->access = protectedBase;
      }
      else if (isSymbol (KEYWORD_public))
      {
         checkSymbol (KEYWORD_public);
         result->access = publicBase;
      }
      else
      {
         result->access = unknownBase;
      }
      result->from_cls = parse_qualified_name ();
      stack_pop ();
      return result;
}

CmmCtorInitializer * CmmParser::parse_ctor_initializer ()
{

      CmmCtorInitializer * result = new CmmCtorInitializer;
      result->kind = ctorInitializer;
      storeLocation (result);
      stack_push (result);
      result->add (parse_member_initializer ());
      stack_pop ();
      while (isSymbol (COMMA))
      {
         checkSymbol (COMMA);
         result->add (parse_member_initializer ());
         stack_pop ();
      }
      return result;
}

CmmMemberInitializer * CmmParser::parse_member_initializer ()
{

      CmmMemberInitializer * result = new CmmMemberInitializer;
      result->kind = memberInitializer;
      storeLocation (result);
      stack_push (result);
      result->simp_name = parse_simple_name ();
      stack_pop ();
      on_member_initializer (result);
      if (isSymbol (LESS))
      {
         result->targs = parse_template_arg_list ();
         stack_pop ();
      }
      if (isSymbol (LBRACE))
      {
         checkSymbol (LBRACE);
         result->a_brace = true;
         result->params = parse_expr_list ();
         stack_pop ();
         checkSymbol (RBRACE);
      }
      else if (isSymbol (LPAREN))
      {
         checkSymbol (LPAREN);
         result->params = parse_expr_list ();
         stack_pop ();
         checkSymbol (RPAREN);
      }
      else {
         stop ("Unexpected token");
      }
      on_member_initializer_end (result);
      return result;
}

CmmConvSpec * CmmParser::parse_conversion_specifiers ()
{

      CmmConvSpec * result = new CmmConvSpec;
      result->kind = convSpec;
      storeLocation (result);
      stack_push (result);
      result->type_spec = parse_type_specifiers ();
      stack_pop ();
      result->ptr_spec = parse_ptr_specifier_list ();
      stack_pop ();
      return result;
}

CmmSpecialFuction * CmmParser::parse_special_function ()
{

      CmmSpecialFuction * result = new CmmSpecialFuction;
      result->kind = specialName;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_operator);
      if (testSymbols (set_8))
      {
         result->conv = parse_conversion_specifiers ();
         stack_pop ();
      }
      else if (isSymbol (KEYWORD_new))
      {
         checkSymbol (KEYWORD_new);
         result->spec_new = true;
         if (isSymbol (LBRACKET))
         {
            checkSymbol (LBRACKET);
            checkSymbol (RBRACKET);
            result->spec_new_array = true;
         }
      }
      else if (isSymbol (KEYWORD_delete))
      {
         checkSymbol (KEYWORD_delete);
         result->spec_delete = true;
         if (isSymbol (LBRACKET))
         {
            checkSymbol (LBRACKET);
            checkSymbol (RBRACKET);
            result->spec_delete_array = true;
         }
      }
      else if (isSymbol (PLUS))
      {
         checkSymbol (PLUS);
         result->spec_add = true;
      }
      else if (isSymbol (MINUS))
      {
         checkSymbol (MINUS);
         result->spec_sub = true;
      }
      else if (isSymbol (STAR))
      {
         checkSymbol (STAR);
         result->spec_mul = true;
      }
      else if (isSymbol (SLASH))
      {
         checkSymbol (SLASH);
         result->spec_div = true;
      }
      else if (isSymbol (MOD))
      {
         checkSymbol (MOD);
         result->spec_mod = true;
      }
      else if (isSymbol (BIT_XOR))
      {
         checkSymbol (BIT_XOR);
         result->spec_xor = true;
      }
      else if (isSymbol (BIT_AND))
      {
         checkSymbol (BIT_AND);
         result->spec_and = true;
      }
      else if (isSymbol (BIT_OR))
      {
         checkSymbol (BIT_OR);
         result->spec_or = true;
      }
      else if (isSymbol (BIT_NOT))
      {
         checkSymbol (BIT_NOT);
         result->spec_not = true;
      }
      else if (isSymbol (LOG_NOT))
      {
         checkSymbol (LOG_NOT);
         result->spec_log_not = true;
      }
      else if (isSymbol (ASSIGN))
      {
         checkSymbol (ASSIGN);
         result->spec_assign = true;
      }
      else if (isSymbol (LESS))
      {
         checkSymbol (LESS);
         result->spec_lt = true;
      }
      else if (isSymbol (GREATER))
      {
         checkSymbol (GREATER);
         result->spec_gt = true;
      }
      else if (isSymbol (PLUS_ASSIGN))
      {
         checkSymbol (PLUS_ASSIGN);
         result->spec_add_assign = true;
      }
      else if (isSymbol (MINUS_ASSIGN))
      {
         checkSymbol (MINUS_ASSIGN);
         result->spec_sub_assign = true;
      }
      else if (isSymbol (MUL_ASSIGN))
      {
         checkSymbol (MUL_ASSIGN);
         result->spec_mul_assign = true;
      }
      else if (isSymbol (DIV_ASSIGN))
      {
         checkSymbol (DIV_ASSIGN);
         result->spec_div_assign = true;
      }
      else if (isSymbol (MOD_ASSIGN))
      {
         checkSymbol (MOD_ASSIGN);
         result->spec_mod_assign = true;
      }
      else if (isSymbol (BIT_XOR_ASSIGN))
      {
         checkSymbol (BIT_XOR_ASSIGN);
         result->spec_xor_assign = true;
      }
      else if (isSymbol (BIT_AND_ASSIGN))
      {
         checkSymbol (BIT_AND_ASSIGN);
         result->spec_and_assign = true;
      }
      else if (isSymbol (BIT_OR_ASSIGN))
      {
         checkSymbol (BIT_OR_ASSIGN);
         result->spec_or_assign = true;
      }
      else if (isSymbol (SHL))
      {
         checkSymbol (SHL);
         result->spec_shl = true;
      }
      else if (isSymbol (SHR))
      {
         checkSymbol (SHR);
         result->spec_shr = true;
      }
      else if (isSymbol (SHR_ASSIGN))
      {
         checkSymbol (SHR_ASSIGN);
         result->spec_shr_assign = true;
      }
      else if (isSymbol (SHL_ASSIGN))
      {
         checkSymbol (SHL_ASSIGN);
         result->spec_shl_assign = true;
      }
      else if (isSymbol (EQUAL))
      {
         checkSymbol (EQUAL);
         result->spec_eq = true;
      }
      else if (isSymbol (UNEQUAL))
      {
         checkSymbol (UNEQUAL);
         result->spec_ne = true;
      }
      else if (isSymbol (LESS_OR_EQUAL))
      {
         checkSymbol (LESS_OR_EQUAL);
         result->spec_le = true;
      }
      else if (isSymbol (GREATER_OR_EQUAL))
      {
         checkSymbol (GREATER_OR_EQUAL);
         result->spec_ge = true;
      }
      else if (isSymbol (LOG_AND))
      {
         checkSymbol (LOG_AND);
         result->spec_log_and = true;
      }
      else if (isSymbol (LOG_OR))
      {
         checkSymbol (LOG_OR);
         result->spec_log_or = true;
      }
      else if (isSymbol (INC))
      {
         checkSymbol (INC);
         result->spec_inc = true;
      }
      else if (isSymbol (DEC))
      {
         checkSymbol (DEC);
         result->spec_dec = true;
      }
      else if (isSymbol (COMMA))
      {
         checkSymbol (COMMA);
         result->spec_comma = true;
      }
      else if (isSymbol (ARROW_STAR))
      {
         checkSymbol (ARROW_STAR);
         result->spec_member_deref = true;
      }
      else if (isSymbol (ARROW))
      {
         checkSymbol (ARROW);
         result->spec_deref = true;
      }
      else if (isSymbol (LPAREN))
      {
         checkSymbol (LPAREN);
         checkSymbol (RPAREN);
         result->spec_call = true;
      }
      else if (isSymbol (LBRACKET))
      {
         checkSymbol (LBRACKET);
         checkSymbol (RBRACKET);
         result->spec_index = true;
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

CmmTemplate * CmmParser::parse_template_declaration ()
{

      CmmTemplate * result = new CmmTemplate;
      result->kind = templateDecl;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_template);
      if (isSymbol (LESS))
      {
         checkSymbol (LESS);
         on_open_template_list (result);
         result->params = parse_template_param_list ();
         stack_pop ();
         on_close_template_list (result);
         checkSymbol (GREATER);
      }
      on_template_params (result);
      result->inner_declaration = parse_declaration ();
      stack_pop ();
      on_template_declaration (result);
      return result;
}

CmmTemplateParamSect * CmmParser::parse_template_param_list ()
{

      CmmTemplateParamSect * result = new CmmTemplateParamSect;
      result->kind = templateParamSect;
      storeLocation (result);
      stack_push (result);
      if (testSymbols (set_25))
      {
         result->add (parse_template_param ());
         stack_pop ();
         while (isSymbol (COMMA))
         {
            checkSymbol (COMMA);
            result->add (parse_template_param ());
            stack_pop ();
         }
      }
      return result;
}

CmmTemplateParam * CmmParser::parse_template_param ()
{

      CmmTemplateParam * result = NULL;
      if (isSymbol (KEYWORD_class) || isSymbol (KEYWORD_template) || isSymbol (KEYWORD_typename))
      {
         result = parse_template_type_param ();
      }
      else if (testSymbols (set_8))
      {
         result = parse_template_normal_param ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

CmmTemplateTypeParam * CmmParser::parse_template_type_param ()
{

      CmmTemplateTypeParam * result = new CmmTemplateTypeParam;
      result->kind = templateTypeParam;
      storeLocation (result);
      stack_push (result);
      if (isSymbol (KEYWORD_template))
      {
         checkSymbol (KEYWORD_template);
         checkSymbol (LESS);
         result->params = parse_template_param_list ();
         stack_pop ();
         checkSymbol (GREATER);
      }
      if (isSymbol (KEYWORD_class))
      {
         checkSymbol (KEYWORD_class);
         result->a_class = true;
      }
      else if (isSymbol (KEYWORD_typename))
      {
         checkSymbol (KEYWORD_typename);
         result->a_typename = true;
      }
      else {
         stop ("Unexpected token");
      }
      if (isSymbol (DOTS))
      {
         checkSymbol (DOTS);
         result->a_variadic = true;
      }
      if (isSymbol (IDENT))
      {
         result->simp_name = parse_simple_name ();
         stack_pop ();
      }
      if (isSymbol (ASSIGN))
      {
         checkSymbol (ASSIGN);
         result->default_type = parse_type_id ();
         stack_pop ();
      }
      return result;
}

CmmTemplateNormalParam * CmmParser::parse_template_normal_param ()
{

      CmmTemplateNormalParam * result = new CmmTemplateNormalParam;
      result->kind = templateNormalParam;
      storeLocation (result);
      stack_push (result);
      result->type_spec = parse_type_specifiers ();
      stack_pop ();
      if (isSymbol (DOTS))
      {
         checkSymbol (DOTS);
         result->a_pack = true;
      }
      result->declarator = parse_common_declarator ();
      stack_pop ();
      if (isSymbol (ASSIGN))
      {
         checkSymbol (ASSIGN);
         result->init = parse_shift_expr ();
         stack_pop ();
      }
      return result;
}

CmmTemplateArgSect * CmmParser::parse_template_arg_list ()
{

      CmmTemplateArgSect * result = new CmmTemplateArgSect;
      result->kind = templateArgSect;
      storeLocation (result);
      stack_push (result);
      checkSymbol (LESS);
      on_open_template_args (result);
      if (testSymbols (set_20))
      {
         result->add (parse_template_arg ());
         stack_pop ();
         while (isSymbol (COMMA))
         {
            checkSymbol (COMMA);
            result->add (parse_template_arg ());
            stack_pop ();
         }
      }
      on_close_template_args (result);
      checkSymbol (GREATER);
      return result;
}

CmmTemplateArg * CmmParser::parse_template_arg ()
{

      CmmTemplateArg * result = new CmmTemplateArg;
      result->kind = templateArg;
      storeLocation (result);
      stack_push (result);
      if (isSymbol (NUMBER))
      {
         result->const_value = parse_int_value ();
         stack_pop ();
      }
      else if (testSymbols (set_20))
      {
         result->value = parse_parameter_declaration ();
         stack_pop ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

CmmTryStat * CmmParser::parse_try_stat ()
{

      CmmTryStat * result = new CmmTryStat;
      result->kind = tryStat;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_try);
      result->body = parse_compound_stat ();
      stack_pop ();
      result->handlers = parse_handler_list ();
      stack_pop ();
      return result;
}

CmmHandlerSect * CmmParser::parse_handler_list ()
{

      CmmHandlerSect * result = new CmmHandlerSect;
      result->kind = handlerSect;
      storeLocation (result);
      stack_push (result);
      result->add (parse_handler ());
      stack_pop ();
      while (isSymbol (KEYWORD_catch))
      {
         result->add (parse_handler ());
         stack_pop ();
      }
      return result;
}

CmmHandlerItem * CmmParser::parse_handler ()
{

      CmmHandlerItem * result = new CmmHandlerItem;
      result->kind = handlerItem;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_catch);
      checkSymbol (LPAREN);
      if (testSymbols (set_8))
      {
         result->type_spec = parse_type_specifiers ();
         stack_pop ();
         result->declarator = parse_common_declarator ();
         stack_pop ();
      }
      else if (isSymbol (DOTS))
      {
         checkSymbol (DOTS);
         result->dots = true;
      }
      else {
         stop ("Unexpected token");
      }
      checkSymbol (RPAREN);
      result->body = parse_compound_stat ();
      stack_pop ();
      return result;
}

CmmThrowExpr * CmmParser::parse_throw_expr ()
{

      CmmThrowExpr * result = new CmmThrowExpr;
      result->kind = throwExpr;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_throw);
      if (testSymbols (set_9))
      {
         result->inner_expr = parse_assignment_expr ();
         stack_pop ();
      }
      on_throw_expr (result);
      return result;
}

CmmExceptionSect * CmmParser::parse_exception_specification ()
{

      CmmExceptionSect * result = new CmmExceptionSect;
      result->kind = exceptionSect;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_throw);
      checkSymbol (LPAREN);
      if (testSymbols (set_8))
      {
         result->add (parse_exception_specification_item ());
         stack_pop ();
         while (isSymbol (COMMA))
         {
            checkSymbol (COMMA);
            result->add (parse_exception_specification_item ());
            stack_pop ();
         }
      }
      checkSymbol (RPAREN);
      return result;
}

CmmExceptionItem * CmmParser::parse_exception_specification_item ()
{

      CmmExceptionItem * result = new CmmExceptionItem;
      result->kind = exceptionItem;
      storeLocation (result);
      stack_push (result);
      result->type = parse_type_id ();
      stack_pop ();
      return result;
}

bool CmmParser::isSymbol (CmmSymbol sym)
{

      return symbol == sym;
}

void CmmParser::checkSymbol (CmmSymbol sym)
{
      if (symbol != sym)
      {
         stop (conv (sym) + " expected");
      }
      advance ();
}

bool CmmParser::testSymbols (const unsigned char table [ ])
{
      int pos = symbol / 8;
      int bit = symbol % 8;
      return table [pos]  &  (1 << bit);
}

void CmmParser::on_binary_expr (CmmExpr * item)
{
}

void CmmParser::on_new_expr (CmmExpr * & item)
{
}

void CmmParser::on_lambda_value (CmmExpr * & item)
{
}

bool CmmParser::is_binary_expression (CmmExpr * item)
{
      return false;
}

bool CmmParser::is_postfix_expression (CmmExpr * item)
{
      return false;
}

bool CmmParser::is_cast_expression (CmmExpr * item)
{
      return false;
}

void CmmParser::on_ident_expr (CmmName * item)
{
}

void CmmParser::on_int_value (CmmIntValue * item)
{
}

void CmmParser::on_real_value (CmmRealValue * item)
{
}

void CmmParser::on_char_value (CmmCharValue * item)
{
}

void CmmParser::on_string_value (CmmStringValue * item)
{
}

void CmmParser::on_this_expr (CmmThisExpr * item)
{
}

void CmmParser::on_subexpr_expr (CmmSubexprExpr * item)
{
}

void CmmParser::on_modern_cast_expr (CmmModernCastExpr * item)
{
}

void CmmParser::on_typeid_expr (CmmTypeidExpr * item)
{
}

void CmmParser::on_type_name (CmmTypename * item)
{
}

void CmmParser::on_simple_type (CmmSimpleType * item)
{
}

void CmmParser::on_const_specifier (CmmConstSpecifier * item)
{
}

void CmmParser::on_volatile_specifier (CmmVolatileSpecifier * item)
{
}

void CmmParser::on_decl_specifier (CmmDeclSpec * item)
{
}

void CmmParser::on_index_expr (CmmIndexExpr * item)
{
}

void CmmParser::on_call_expr (CmmCallExpr * item)
{
}

void CmmParser::on_field_expr (CmmFieldExpr * item)
{
}

void CmmParser::on_ptr_field_expr (CmmPtrFieldExpr * item)
{
}

void CmmParser::on_post_inc_expr (CmmPostIncExpr * item)
{
}

void CmmParser::on_post_dec_expr (CmmPostDecExpr * item)
{
}

void CmmParser::on_bit_not_expr (CmmBitNotExpr * item)
{
}

void CmmParser::on_inc_expr (CmmIncExpr * item)
{
}

void CmmParser::on_dec_expr (CmmDecExpr * item)
{
}

void CmmParser::on_deref_expr (CmmDerefExpr * item)
{
}

void CmmParser::on_addr_expr (CmmAddrExpr * item)
{
}

void CmmParser::on_plus_expr (CmmPlusExpr * item)
{
}

void CmmParser::on_minus_expr (CmmMinusExpr * item)
{
}

void CmmParser::on_log_not_expr (CmmLogNotExpr * item)
{
}

void CmmParser::on_sizeof_expr (CmmSizeofExpr * item)
{
}

void CmmParser::on_allocation_expr (CmmNewExpr * item)
{
}

void CmmParser::on_deallocation_expr (CmmDeleteExpr * item)
{
}

void CmmParser::on_throw_expr (CmmThrowExpr * item)
{
}

void CmmParser::on_return_stat (CmmReturnStat * item)
{
}

void CmmParser::on_do_stat (CmmDoStat * item)
{
}

void CmmParser::on_close_extern (CmmExtern * item)
{
}

void CmmParser::on_member_initializer_end (CmmMemberInitializer * item)
{
}

void CmmParser::on_simple_name (CmmSimpleName * item)
{
}

void CmmParser::on_base_name (CmmName * item)
{
}

void CmmParser::on_cont_name (CmmCompoundName * item)
{
}

void CmmParser::on_template_name (CmmTemplateName * item)
{
}

bool CmmParser::is_template_name (CmmName * item)
{
      return false;
}

void CmmParser::on_open_lambda (CmmLambdaExpr * item)
{
}

void CmmParser::on_lambda_parameters (CmmLambdaExpr * item)
{
}

void CmmParser::on_close_lambda (CmmLambdaExpr * item)
{
}

void CmmParser::on_middle_bit_not_expr (CmmBitNotExpr * item)
{
}

void CmmParser::on_cond_middle (CmmAssignmentExpr * item)
{
}

void CmmParser::on_expr (CmmExpr * item)
{
}

void CmmParser::on_open_compound_statement (CmmCompoundStat * item)
{
}

void CmmParser::on_close_compound_statement (CmmCompoundStat * item)
{
}

void CmmParser::on_declaration (CmmItemSect * item)
{
}

void CmmParser::on_open_if_statement (CmmIfStat * item)
{
}

void CmmParser::on_else_statement (CmmIfStat * item)
{
}

void CmmParser::on_close_if_statement (CmmIfStat * item)
{
}

void CmmParser::on_open_while_statement (CmmWhileStat * item)
{
}

void CmmParser::on_close_while_statement (CmmWhileStat * item)
{
}

void CmmParser::on_open_do_statement (CmmDoStat * item)
{
}

void CmmParser::on_open_for_statement (CmmForStat * item)
{
}

void CmmParser::on_close_for_statement (CmmForStat * item)
{
}

void CmmParser::on_open_switch_statement (CmmSwitchStat * item)
{
}

void CmmParser::on_close_switch_statement (CmmSwitchStat * item)
{
}

bool CmmParser::is_label_stat (CmmItem * item)
{
      return false;
}

bool CmmParser::is_simple_stat (CmmItem * item)
{
      return false;
}

bool CmmParser::is_with_stat (CmmItem * item)
{
      return false;
}

bool CmmParser::is_constructor (CmmItem * item)
{
      return false;
}

void CmmParser::on_open_simple_stat (CmmSimpleStat * item)
{
}

void CmmParser::on_simple_statement (CmmSimpleStat * item)
{
}

void CmmParser::on_open_with_stat (CmmWithStat * item)
{
}

void CmmParser::on_close_with_stat (CmmWithStat * item)
{
}

void CmmParser::on_middle_decl_specifier (CmmDeclSpec * item)
{
}

void CmmParser::on_decl_class (CmmDeclSpec * item)
{
}

void CmmParser::on_const_class (CmmConstSpecifier * item)
{
}

void CmmParser::on_open_function_params (CmmFunctionDeclarator * item)
{
}

void CmmParser::on_close_function_params (CmmFunctionDeclarator * item)
{
}

void CmmParser::on_simple_declarator (CmmDeclarator * item)
{
}

void CmmParser::on_open_ctor_params (CmmConstructorDeclarator * item)
{
}

void CmmParser::on_close_ctor_params (CmmConstructorDeclarator * item)
{
}

void CmmParser::on_initializer (CmmSimpleDecl * item)
{
}

void CmmParser::on_parameter_item (CmmSimpleDecl * item)
{
}

void CmmParser::on_init_list (CmmInitList * item)
{
}

void CmmParser::on_open_simple_declaration (CmmSimpleDecl * item)
{
}

bool CmmParser::is_deferred_init (CmmSimpleDecl * item)
{
      return false;
}

void CmmParser::on_simple_item (CmmSimpleDecl * item)
{
}

void CmmParser::on_open_function (CmmSimpleDecl * item)
{
}

bool CmmParser::is_deferred_body (CmmSimpleDecl * item)
{
      return false;
}

void CmmParser::on_close_function (CmmSimpleDecl * item)
{
}

void CmmParser::on_simple_declaration (CmmSimpleDecl * item)
{
}

void CmmParser::on_continue_declaration (CmmSimpleDecl * item)
{
}

void CmmParser::on_open_constructor_declaration (CmmConstructorDecl * item)
{
}

bool CmmParser::is_expression (CmmItem * item)
{
      return false;
}

void CmmParser::on_declaration_list (CmmItemSect * item)
{
}

void CmmParser::on_added_declaration (CmmItemSect * item)
{
}

void CmmParser::on_start_namespace (CmmNamespace * item)
{
}

void CmmParser::on_namespace (CmmNamespace * item)
{
}

void CmmParser::on_open_namespace (CmmNamespace * item)
{
}

void CmmParser::on_close_namespace (CmmNamespace * item)
{
}

void CmmParser::on_stop_namespace (CmmNamespace * item)
{
}

void CmmParser::on_using (CmmUsing * item)
{
}

void CmmParser::on_open_extern (CmmExtern * item)
{
}

void CmmParser::on_open_typedef (CmmTypedef * item)
{
}

void CmmParser::on_typedef (CmmTypedef * item)
{
}

void CmmParser::on_start_enum (CmmEnum * item)
{
}

void CmmParser::on_enum (CmmEnum * item)
{
}

void CmmParser::on_open_enum (CmmEnum * item)
{
}

void CmmParser::on_close_enum (CmmEnum * item)
{
}

void CmmParser::on_stop_enum (CmmEnum * item)
{
}

void CmmParser::on_enum_item (CmmEnumItem * item)
{
}

void CmmParser::on_start_class (CmmClass * item)
{
}

void CmmParser::on_class_qualifier (CmmClass * item)
{
}

void CmmParser::on_class_name (CmmClass * item)
{
}

bool CmmParser::is_skipped_spec (CmmClass * item)
{
      return false;
}

void CmmParser::on_class (CmmClass * item)
{
}

void CmmParser::on_open_class (CmmClass * item)
{
}

void CmmParser::on_close_class (CmmClass * item)
{
}

void CmmParser::on_stop_class (CmmClass * item)
{
}

void CmmParser::on_member_visibility (CmmMemberVisibility * item)
{
}

void CmmParser::on_start_member_item (CmmItemSect * item)
{
}

void CmmParser::on_member_initializer (CmmMemberInitializer * item)
{
}

void CmmParser::on_open_template_list (CmmTemplate * item)
{
}

void CmmParser::on_close_template_list (CmmTemplate * item)
{
}

void CmmParser::on_template_params (CmmTemplate * item)
{
}

void CmmParser::on_template_declaration (CmmTemplate * item)
{
}

void CmmParser::on_open_template_args (CmmTemplateArgSect * item)
{
}

void CmmParser::on_close_template_args (CmmTemplateArgSect * item)
{
}

CLOSE_NAMESPACE
