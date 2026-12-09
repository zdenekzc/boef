#include "cmm_parser.hpp"

OPEN_NAMESPACE

const unsigned char set_0 [15] = {62, 128, 0, 0, 4, 0, 1, 0, 0, 0, 0, 4, 0, 4, 0};
// set_0 :  IDENT NUMBER REAL_NUMBER CHAR_LITERAL STRING_LITERAL ( :: [ operator this

const unsigned char set_1 [15] = {0, 0, 0, 0, 0, 0, 0, 0, 4, 2, 0, 0, 65, 0, 0};
// set_1 :  const_cast dynamic_cast reinterpret_cast static_cast

const unsigned char set_2 [15] = {0, 0, 0, 0, 0, 0, 0, 136, 0, 65, 48, 0, 12, 0, 82};
// set_2 :  bool char double float int long short signed unsigned void wchar_t

const unsigned char set_3 [15] = {2, 0, 0, 0, 4, 0, 0, 140, 10, 81, 120, 132, 44, 128, 122};
// set_3 :  IDENT :: ~ bool char const constexpr double explicit float inline int long mutable operator register short signed static typename unsigned virtual void volatile wchar_t

const unsigned char set_4 [15] = {0, 128, 16, 21, 0, 0, 33, 0, 0, 0, 0, 0, 0, 0, 0};
// set_4 :  ( ++ -- -> . [ {

const unsigned char set_5 [15] = {62, 145, 154, 1, 4, 0, 33, 188, 255, 251, 255, 135, 255, 255, 255};
// set_5 :  IDENT NUMBER REAL_NUMBER CHAR_LITERAL STRING_LITERAL ! & ( * + ++ - -- :: [ { ~ bool break case char class const const_cast constexpr continue default delete do double dynamic_cast enum explicit extern float for friend goto if inline int long mutable namespace new noexcept operator register reinterpret_cast return short signed sizeof static static_cast struct switch template this throw try typedef typeid typename union unsigned using virtual void volatile wchar_t while

const unsigned char set_6 [15] = {62, 128, 0, 0, 4, 0, 1, 140, 14, 83, 120, 132, 109, 196, 122};
// set_6 :  IDENT NUMBER REAL_NUMBER CHAR_LITERAL STRING_LITERAL ( :: [ ~ bool char const const_cast constexpr double dynamic_cast explicit float inline int long mutable operator register reinterpret_cast short signed static static_cast this typeid typename unsigned virtual void volatile wchar_t

const unsigned char set_7 [15] = {2, 0, 0, 0, 4, 0, 0, 136, 2, 65, 48, 4, 12, 128, 114};
// set_7 :  IDENT :: bool char const double float int long operator short signed typename unsigned void volatile wchar_t

const unsigned char set_8 [15] = {62, 145, 154, 1, 4, 0, 1, 140, 78, 83, 120, 135, 125, 204, 122};
// set_8 :  IDENT NUMBER REAL_NUMBER CHAR_LITERAL STRING_LITERAL ! & ( * + ++ - -- :: [ ~ bool char const const_cast constexpr delete double dynamic_cast explicit float inline int long mutable new noexcept operator register reinterpret_cast short signed sizeof static static_cast this throw typeid typename unsigned virtual void volatile wchar_t

const unsigned char set_9 [15] = {0, 0, 0, 0, 32, 25, 0, 0, 0, 0, 0, 0, 0, 0, 0};
// set_9 :  < <= > >=

const unsigned char set_10 [15] = {0, 72, 36, 2, 129, 194, 144, 0, 0, 0, 0, 0, 0, 0, 0};
// set_10 :  %= &= *= += -= /= <<= = >>= ? ^= |=

const unsigned char set_11 [15] = {62, 145, 154, 1, 20, 0, 33, 188, 254, 219, 126, 135, 127, 253, 254};
// set_11 :  IDENT NUMBER REAL_NUMBER CHAR_LITERAL STRING_LITERAL ! & ( * + ++ - -- :: ; [ { ~ bool break case char const const_cast constexpr continue default delete do double dynamic_cast enum explicit float for goto if inline int long mutable new noexcept operator register reinterpret_cast return short signed sizeof static static_cast switch this throw try typedef typeid typename unsigned using virtual void volatile wchar_t while

const unsigned char set_12 [15] = {62, 145, 154, 1, 4, 0, 33, 140, 78, 83, 120, 135, 125, 204, 122};
// set_12 :  IDENT NUMBER REAL_NUMBER CHAR_LITERAL STRING_LITERAL ! & ( * + ++ - -- :: [ { ~ bool char const const_cast constexpr delete double dynamic_cast explicit float inline int long mutable new noexcept operator register reinterpret_cast short signed sizeof static static_cast this throw typeid typename unsigned virtual void volatile wchar_t

const unsigned char set_13 [15] = {2, 176, 66, 0, 22, 2, 35, 0, 0, 0, 0, 4, 0, 0, 0};
// set_13 :  IDENT & && ( * , : :: ; = [ [[ { operator

const unsigned char set_14 [15] = {0, 0, 0, 0, 0, 0, 0, 0, 8, 16, 72, 128, 32, 0, 8};
// set_14 :  constexpr explicit inline mutable register static virtual

const unsigned char set_15 [15] = {0, 0, 0, 0, 0, 0, 0, 128, 0, 0, 48, 0, 4, 0, 0};
// set_15 :  char int long short

const unsigned char set_16 [15] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 48, 0, 8, 0, 2};
// set_16 :  double int long signed unsigned

const unsigned char set_17 [15] = {2, 128, 0, 0, 4, 0, 1, 0, 0, 0, 0, 4, 0, 0, 0};
// set_17 :  IDENT ( :: [ operator

const unsigned char set_18 [15] = {62, 145, 154, 65, 4, 0, 1, 140, 78, 83, 120, 135, 125, 204, 122};
// set_18 :  IDENT NUMBER REAL_NUMBER CHAR_LITERAL STRING_LITERAL ! & ( * + ++ - -- ... :: [ ~ bool char const const_cast constexpr delete double dynamic_cast explicit float inline int long mutable new noexcept operator register reinterpret_cast short signed sizeof static static_cast this throw typeid typename unsigned virtual void volatile wchar_t

const unsigned char set_19 [15] = {2, 176, 2, 0, 4, 2, 3, 0, 0, 0, 0, 4, 0, 0, 0};
// set_19 :  IDENT & && ( * :: = [ [[ operator

const unsigned char set_20 [15] = {62, 145, 154, 1, 20, 0, 33, 140, 207, 251, 253, 135, 253, 239, 255};
// set_20 :  IDENT NUMBER REAL_NUMBER CHAR_LITERAL STRING_LITERAL ! & ( * + ++ - -- :: ; [ { ~ bool char class const const_cast constexpr delete do double dynamic_cast enum explicit extern float for friend if inline int long mutable namespace new noexcept operator register reinterpret_cast short signed sizeof static static_cast struct switch template this throw typedef typeid typename union unsigned using virtual void volatile wchar_t while

const unsigned char set_21 [15] = {62, 145, 154, 1, 20, 0, 33, 140, 79, 219, 125, 247, 253, 238, 255};
// set_21 :  IDENT NUMBER REAL_NUMBER CHAR_LITERAL STRING_LITERAL ! & ( * + ++ - -- :: ; [ { ~ bool char class const const_cast constexpr delete double dynamic_cast enum explicit float for friend if inline int long mutable new noexcept operator private protected public register reinterpret_cast short signed sizeof static static_cast struct template this throw typedef typeid typename union unsigned using virtual void volatile wchar_t while

const unsigned char set_22 [15] = {2, 0, 0, 0, 4, 0, 0, 136, 3, 65, 48, 4, 12, 130, 114};
// set_22 :  IDENT :: bool char class const double float int long operator short signed template typename unsigned void volatile wchar_t


CmmSimpleName * CmmParser::parse_simple_name ()
{

      CmmSimpleName * result = new CmmSimpleName;
      result->kind = simpleName;
      storeLocation (result);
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
      checkSymbol (SCOPE);
      result->inner_name = parse_global_variant ();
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
      checkSymbol (BIT_NOT);
      result->inner_name = parse_simple_name ();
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
      checkSymbol (SCOPE);
      result->right = parse_cont_variant ();
      on_cont_name (result);
      return result;
}

CmmTemplateName * CmmParser::parse_template_name (CmmName * store)
{

      CmmTemplateName * result = new CmmTemplateName;
      result->kind = templateName;
      storeLocation (result);
      result->left = store;
      result->template_args = parse_template_arg_list ();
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
         result = parse_lambda_expr ();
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
      result->value = readNumber ();
      on_int_value (result);
      return result;
}

CmmRealValue * CmmParser::parse_real_value ()
{

      CmmRealValue * result = new CmmRealValue;
      result->kind = realValue;
      storeLocation (result);
      result->value = readReal ();
      on_real_value (result);
      return result;
}

CmmCharValue * CmmParser::parse_char_value ()
{

      CmmCharValue * result = new CmmCharValue;
      result->kind = charValue;
      storeLocation (result);
      result->value = readQuotedCharAsString ();
      on_char_value (result);
      return result;
}

CmmStringValue * CmmParser::parse_string_value ()
{

      CmmStringValue * result = new CmmStringValue;
      result->kind = stringValue;
      storeLocation (result);
      result->value = readQuotedString ();
      result->cont = parse_string_cont ();
      on_string_value (result);
      return result;
}

CmmStringCont * CmmParser::parse_string_cont ()
{

      CmmStringCont * result = new CmmStringCont;
      result->kind = stringCont;
      storeLocation (result);
      while (isSymbol (STRING_LITERAL))
      {
         result->add (parse_string_item ());
      }
      return result;
}

CmmStringItem * CmmParser::parse_string_item ()
{

      CmmStringItem * result = new CmmStringItem;
      result->kind = stringItem;
      storeLocation (result);
      result->value = readQuotedString ();
      return result;
}

CmmThisExpr * CmmParser::parse_this_expr ()
{

      CmmThisExpr * result = new CmmThisExpr;
      result->kind = thisExpr;
      storeLocation (result);
      checkSymbol (KEYWORD_this);
      on_this_expr (result);
      return result;
}

CmmLambdaExpr * CmmParser::parse_lambda_expr ()
{

      CmmLambdaExpr * result = new CmmLambdaExpr;
      result->kind = lambdaExpr;
      storeLocation (result);
      checkSymbol (LBRACKET);
      if (isSymbol (BIT_AND))
      {
         checkSymbol (BIT_AND);
         result->by_reference = true;
      }
      checkSymbol (RBRACKET);
      result->body = parse_compound_stat ();
      return result;
}

CmmSubexprExpr * CmmParser::parse_subexpr_expr ()
{

      CmmSubexprExpr * result = new CmmSubexprExpr;
      result->kind = subexprExpr;
      storeLocation (result);
      checkSymbol (LPAREN);
      result->param = parse_expr ();
      result->ptr = parse_ptr_specifier_list ();
      checkSymbol (RPAREN);
      on_subexpr_expr (result);
      return result;
}

CmmExpr * CmmParser::parse_postfix_start ()
{

      CmmExpr * result = NULL;
      if (testSymbols (set_0))
      {
         result = parse_primary_expr ();
      }
      else if (testSymbols (set_1))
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
      else if (testSymbols (set_2))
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
      else if (testSymbols (set_3))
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
      checkSymbol (GREATER);
      checkSymbol (LPAREN);
      result->param = parse_expr ();
      checkSymbol (RPAREN);
      on_modern_cast_expr (result);
      return result;
}

CmmTypeidExpr * CmmParser::parse_typeid_expr ()
{

      CmmTypeidExpr * result = new CmmTypeidExpr;
      result->kind = typeidExpr;
      storeLocation (result);
      checkSymbol (KEYWORD_typeid);
      checkSymbol (LPAREN);
      result->value = parse_expr ();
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
         while (isSymbol (LBRACKET) || isSymbol (LPAREN) || isSymbol (LBRACE) || isSymbol (DOT) || isSymbol (ARROW) || isSymbol (INC) || isSymbol (DEC))
         {
            if (isSymbol (LBRACKET))
            {
               result = parse_index_expr (result);
            }
            else if (isSymbol (LPAREN))
            {
               result = parse_call_expr (result);
            }
            else if (isSymbol (LBRACE))
            {
               result = parse_brace_call_expr (result);
            }
            else if (isSymbol (DOT))
            {
               result = parse_field_expr (result);
            }
            else if (isSymbol (ARROW))
            {
               result = parse_ptr_field_expr (result);
            }
            else if (isSymbol (INC))
            {
               result = parse_post_inc_expr (result);
            }
            else if (isSymbol (DEC))
            {
               result = parse_post_dec_expr (result);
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
      checkSymbol (LBRACKET);
      result->param_list = parse_expr_list ();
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
      checkSymbol (LPAREN);
      result->param_list = parse_expr_list ();
      checkSymbol (RPAREN);
      on_call_expr (result);
      return result;
}

CmmCallExpr * CmmParser::parse_brace_call_expr (CmmExpr * store)
{

      CmmCallExpr * result = new CmmCallExpr;
      result->kind = callExpr;
      storeLocation (result);
      result->left = store;
      checkSymbol (LBRACE);
      result->param_list = parse_expr_list ();
      checkSymbol (RBRACE);
      result->a_brace = true;
      on_call_expr (result);
      return result;
}

CmmGroupExpr * CmmParser::parse_group_expr (CmmExpr * store)
{

      CmmGroupExpr * result = new CmmGroupExpr;
      result->kind = groupExpr;
      storeLocation (result);
      result->left = store;
      checkSymbol (LBRACE);
      result->param_list = parse_statement_list ();
      checkSymbol (RBRACE);
      return result;
}

CmmFieldExpr * CmmParser::parse_field_expr (CmmExpr * store)
{

      CmmFieldExpr * result = new CmmFieldExpr;
      result->kind = fieldExpr;
      storeLocation (result);
      result->left = store;
      checkSymbol (DOT);
      result->field_name = parse_field_name ();
      on_field_expr (result);
      return result;
}

CmmPtrFieldExpr * CmmParser::parse_ptr_field_expr (CmmExpr * store)
{

      CmmPtrFieldExpr * result = new CmmPtrFieldExpr;
      result->kind = ptrFieldExpr;
      storeLocation (result);
      result->left = store;
      checkSymbol (ARROW);
      result->field_name = parse_field_name ();
      on_ptr_field_expr (result);
      return result;
}

CmmPostIncExpr * CmmParser::parse_post_inc_expr (CmmExpr * store)
{

      CmmPostIncExpr * result = new CmmPostIncExpr;
      result->kind = postIncExpr;
      storeLocation (result);
      result->left = store;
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
      checkSymbol (DEC);
      on_post_dec_expr (result);
      return result;
}

CmmItemSect * CmmParser::parse_expr_list ()
{

      CmmItemSect * result = new CmmItemSect;
      result->kind = itemSect;
      storeLocation (result);
      if (testSymbols (set_5))
      {
         result->add (parse_versatile_expr ());
         while (isSymbol (COMMA))
         {
            checkSymbol (COMMA);
            result->add (parse_versatile_expr ());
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
      }
      else if (isSymbol (DEC))
      {
         result = parse_dec_expr ();
      }
      else if (isSymbol (STAR))
      {
         result = parse_deref_expr ();
      }
      else if (isSymbol (BIT_AND))
      {
         result = parse_addr_expr ();
      }
      else if (isSymbol (PLUS))
      {
         result = parse_plus_expr ();
      }
      else if (isSymbol (MINUS))
      {
         result = parse_minus_expr ();
      }
      else if (isSymbol (BIT_NOT))
      {
         result = parse_bit_not_expr ();
      }
      else if (isSymbol (LOG_NOT))
      {
         result = parse_log_not_expr ();
      }
      else if (isSymbol (KEYWORD_sizeof))
      {
         result = parse_sizeof_expr ();
      }
      else if (isSymbol (KEYWORD_noexcept))
      {
         result = parse_noexcept_expr ();
      }
      else if (isSymbol (KEYWORD_new))
      {
         result = parse_allocation_expr ();
      }
      else if (isSymbol (KEYWORD_delete))
      {
         result = parse_deallocation_expr ();
      }
      else if (isSymbol (KEYWORD_throw))
      {
         result = parse_throw_expr ();
      }
      else if (testSymbols (set_6))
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
      checkSymbol (INC);
      result->param = parse_cast_expr ();
      on_inc_expr (result);
      return result;
}

CmmDecExpr * CmmParser::parse_dec_expr ()
{

      CmmDecExpr * result = new CmmDecExpr;
      result->kind = decExpr;
      storeLocation (result);
      checkSymbol (DEC);
      result->param = parse_cast_expr ();
      on_dec_expr (result);
      return result;
}

CmmDerefExpr * CmmParser::parse_deref_expr ()
{

      CmmDerefExpr * result = new CmmDerefExpr;
      result->kind = derefExpr;
      storeLocation (result);
      checkSymbol (STAR);
      result->param = parse_cast_expr ();
      on_deref_expr (result);
      return result;
}

CmmAddrExpr * CmmParser::parse_addr_expr ()
{

      CmmAddrExpr * result = new CmmAddrExpr;
      result->kind = addrExpr;
      storeLocation (result);
      checkSymbol (BIT_AND);
      result->param = parse_cast_expr ();
      on_addr_expr (result);
      return result;
}

CmmPlusExpr * CmmParser::parse_plus_expr ()
{

      CmmPlusExpr * result = new CmmPlusExpr;
      result->kind = plusExpr;
      storeLocation (result);
      checkSymbol (PLUS);
      result->param = parse_cast_expr ();
      on_plus_expr (result);
      return result;
}

CmmMinusExpr * CmmParser::parse_minus_expr ()
{

      CmmMinusExpr * result = new CmmMinusExpr;
      result->kind = minusExpr;
      storeLocation (result);
      checkSymbol (MINUS);
      result->param = parse_cast_expr ();
      on_minus_expr (result);
      return result;
}

CmmBitNotExpr * CmmParser::parse_bit_not_expr ()
{

      CmmBitNotExpr * result = new CmmBitNotExpr;
      result->kind = bitNotExpr;
      storeLocation (result);
      checkSymbol (BIT_NOT);
      on_middle_bit_not_expr (result);
      result->param = parse_cast_expr ();
      on_bit_not_expr (result);
      return result;
}

CmmLogNotExpr * CmmParser::parse_log_not_expr ()
{

      CmmLogNotExpr * result = new CmmLogNotExpr;
      result->kind = logNotExpr;
      storeLocation (result);
      checkSymbol (LOG_NOT);
      result->param = parse_cast_expr ();
      on_log_not_expr (result);
      return result;
}

CmmSizeofExpr * CmmParser::parse_sizeof_expr ()
{

      CmmSizeofExpr * result = new CmmSizeofExpr;
      result->kind = sizeofExpr;
      storeLocation (result);
      checkSymbol (KEYWORD_sizeof);
      result->value = parse_unary_expr ();
      on_sizeof_expr (result);
      return result;
}

CmmNoexceptExpr * CmmParser::parse_noexcept_expr ()
{

      CmmNoexceptExpr * result = new CmmNoexceptExpr;
      result->kind = noexceptExpr;
      storeLocation (result);
      checkSymbol (KEYWORD_noexcept);
      checkSymbol (LPAREN);
      result->param = parse_expr ();
      checkSymbol (RPAREN);
      return result;
}

CmmNewExpr * CmmParser::parse_allocation_expr ()
{

      CmmNewExpr * result = new CmmNewExpr;
      result->kind = newExpr;
      storeLocation (result);
      checkSymbol (KEYWORD_new);
      if (testSymbols (set_7))
      {
         result->type1 = parse_new_type_id ();
      }
      else if (isSymbol (LPAREN))
      {
         checkSymbol (LPAREN);
         result->type2 = parse_type_id ();
         checkSymbol (RPAREN);
      }
      else {
         stop ("Unexpected token");
      }
      if (isSymbol (LPAREN))
      {
         checkSymbol (LPAREN);
         result->init_list = parse_expr_list ();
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
      result->type_spec = parse_type_specifiers ();
      result->ptr = parse_ptr_specifier_list ();
      while (isSymbol (LBRACKET))
      {
         result->add (parse_allocation_array_limit ());
      }
      return result;
}

CmmNewArrayLimit * CmmParser::parse_allocation_array_limit ()
{

      CmmNewArrayLimit * result = new CmmNewArrayLimit;
      result->kind = newArrayLimit;
      storeLocation (result);
      checkSymbol (LBRACKET);
      result->value = parse_expr ();
      checkSymbol (RBRACKET);
      return result;
}

CmmDeleteExpr * CmmParser::parse_deallocation_expr ()
{

      CmmDeleteExpr * result = new CmmDeleteExpr;
      result->kind = deleteExpr;
      storeLocation (result);
      checkSymbol (KEYWORD_delete);
      if (isSymbol (LBRACKET))
      {
         checkSymbol (LBRACKET);
         checkSymbol (RBRACKET);
         result->a_array = true;
      }
      result->param = parse_cast_expr ();
      on_deallocation_expr (result);
      return result;
}

CmmExpr * CmmParser::parse_cast_expr ()
{

      CmmExpr * result = NULL;
      result = parse_unary_expr ();
      if (is_cast_expression (result))
      {
         if (testSymbols (set_8))
         {
            CmmExpr * store = result;
            CmmCastExpr * result0 = new CmmCastExpr;
            storeLocation (result0);
            result0->left = store;
            result = result0;
            result0->kind = castExpr;
            result0->right = parse_cast_expr ();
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
            on_binary_expr (result);
         }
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
            on_binary_expr (result);
         }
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
            on_binary_expr (result);
         }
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
            on_binary_expr (result);
         }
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
            on_binary_expr (result);
         }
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
            on_binary_expr (result);
         }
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
            result = result0;
            checkSymbol (BIT_AND);
            result0->kind = bitAndExpr;
            result0->right = parse_equality_expr ();
            on_binary_expr (result);
         }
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
            result = result0;
            checkSymbol (BIT_XOR);
            result0->kind = bitXorExpr;
            result0->right = parse_and_expr ();
            on_binary_expr (result);
         }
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
            result = result0;
            checkSymbol (BIT_OR);
            result0->kind = bitOrExpr;
            result0->right = parse_exclusive_or_expr ();
            on_binary_expr (result);
         }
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
            result = result0;
            checkSymbol (LOG_AND);
            result0->kind = logAndExpr;
            result0->right = parse_inclusive_or_expr ();
            on_binary_expr (result);
         }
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
            result = result0;
            checkSymbol (LOG_OR);
            result0->kind = logOrExpr;
            result0->right = parse_logical_and_expr ();
            on_binary_expr (result);
         }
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
               result0->middle = parse_assignment_expr ();
               checkSymbol (COLON);
            }
            else {
               stop ("Unexpected token");
            }
            result0->right = parse_assignment_expr ();
            on_binary_expr (result);
         }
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
            result = result0;
            checkSymbol (COMMA);
            result0->kind = commaExpr;
            result0->right = parse_assignment_expr ();
            on_binary_expr (result);
         }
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
      if (testSymbols (set_8))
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
      else if (isSymbol (KEYWORD_enum))
      {
         result = parse_enum_declaration ();
      }
      else if (isSymbol (KEYWORD_typedef))
      {
         result = parse_typedef_declaration ();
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
      checkSymbol (SEMICOLON);
      return result;
}

CmmCompoundStat * CmmParser::parse_compound_stat ()
{

      CmmCompoundStat * result = new CmmCompoundStat;
      result->kind = compoundStat;
      storeLocation (result);
      checkSymbol (LBRACE);
      on_open_compound_statement (result);
      result->body = parse_statement_list ();
      on_close_compound_statement (result);
      checkSymbol (RBRACE);
      return result;
}

CmmItemSect * CmmParser::parse_statement_list ()
{

      CmmItemSect * result = new CmmItemSect;
      result->kind = itemSect;
      storeLocation (result);
      while (testSymbols (set_11))
      {
         on_declaration (result);
         result->add (parse_stat ());
      }
      return result;
}

CmmIfStat * CmmParser::parse_if_stat ()
{

      CmmIfStat * result = new CmmIfStat;
      result->kind = ifStat;
      storeLocation (result);
      checkSymbol (KEYWORD_if);
      checkSymbol (LPAREN);
      result->cond = parse_condition ();
      checkSymbol (RPAREN);
      on_open_if_statement (result);
      result->then_stat = parse_nested_stat ();
      if (isSymbol (KEYWORD_else))
      {
         checkSymbol (KEYWORD_else);
         result->else_stat = parse_tail_stat ();
      }
      on_close_if_statement (result);
      return result;
}

CmmWhileStat * CmmParser::parse_while_stat ()
{

      CmmWhileStat * result = new CmmWhileStat;
      result->kind = whileStat;
      storeLocation (result);
      checkSymbol (KEYWORD_while);
      checkSymbol (LPAREN);
      result->cond = parse_condition ();
      checkSymbol (RPAREN);
      on_open_while_statement (result);
      result->body = parse_nested_stat ();
      on_close_while_statement (result);
      return result;
}

CmmDoStat * CmmParser::parse_do_stat ()
{

      CmmDoStat * result = new CmmDoStat;
      result->kind = doStat;
      storeLocation (result);
      checkSymbol (KEYWORD_do);
      result->body = parse_nested_stat ();
      checkSymbol (KEYWORD_while);
      checkSymbol (LPAREN);
      result->cond_expr = parse_expr ();
      checkSymbol (RPAREN);
      checkSymbol (SEMICOLON);
      return result;
}

CmmForStat * CmmParser::parse_for_stat ()
{

      CmmForStat * result = new CmmForStat;
      result->kind = forStat;
      storeLocation (result);
      checkSymbol (KEYWORD_for);
      checkSymbol (LPAREN);
      if (testSymbols (set_8))
      {
         result->from_expr = parse_condition ();
      }
      if (isSymbol (COLON))
      {
         checkSymbol (COLON);
         result->iter_expr = parse_expr ();
      }
      else if (isSymbol (SEMICOLON))
      {
         checkSymbol (SEMICOLON);
         if (testSymbols (set_8))
         {
            result->cond_expr = parse_expr ();
         }
         checkSymbol (SEMICOLON);
         if (testSymbols (set_8))
         {
            result->step_expr = parse_expr ();
         }
      }
      else {
         stop ("Unexpected token");
      }
      checkSymbol (RPAREN);
      on_open_for_statement (result);
      result->body = parse_nested_stat ();
      on_close_for_statement (result);
      return result;
}

CmmSwitchStat * CmmParser::parse_switch_stat ()
{

      CmmSwitchStat * result = new CmmSwitchStat;
      result->kind = switchStat;
      storeLocation (result);
      checkSymbol (KEYWORD_switch);
      checkSymbol (LPAREN);
      result->cond = parse_condition ();
      checkSymbol (RPAREN);
      on_open_switch_statement (result);
      result->body = parse_nested_stat ();
      on_close_switch_statement (result);
      return result;
}

CmmCaseStat * CmmParser::parse_case_stat ()
{

      CmmCaseStat * result = new CmmCaseStat;
      result->kind = caseStat;
      storeLocation (result);
      checkSymbol (KEYWORD_case);
      result->case_expr = parse_expr ();
      checkSymbol (COLON);
      return result;
}

CmmDefaultStat * CmmParser::parse_default_stat ()
{

      CmmDefaultStat * result = new CmmDefaultStat;
      result->kind = defaultStat;
      storeLocation (result);
      checkSymbol (KEYWORD_default);
      checkSymbol (COLON);
      return result;
}

CmmBreakStat * CmmParser::parse_break_stat ()
{

      CmmBreakStat * result = new CmmBreakStat;
      result->kind = breakStat;
      storeLocation (result);
      checkSymbol (KEYWORD_break);
      checkSymbol (SEMICOLON);
      return result;
}

CmmContinueStat * CmmParser::parse_continue_stat ()
{

      CmmContinueStat * result = new CmmContinueStat;
      result->kind = continueStat;
      storeLocation (result);
      checkSymbol (KEYWORD_continue);
      checkSymbol (SEMICOLON);
      return result;
}

CmmReturnStat * CmmParser::parse_return_stat ()
{

      CmmReturnStat * result = new CmmReturnStat;
      result->kind = returnStat;
      storeLocation (result);
      checkSymbol (KEYWORD_return);
      if (testSymbols (set_8) || isSymbol (LBRACE))
      {
         if (testSymbols (set_8))
         {
            result->return_expr = parse_expr ();
         }
         else if (isSymbol (LBRACE))
         {
            result->return_list = parse_initializer_list ();
         }
         else {
            stop ("Unexpected token");
         }
      }
      checkSymbol (SEMICOLON);
      return result;
}

CmmGotoStat * CmmParser::parse_goto_stat ()
{

      CmmGotoStat * result = new CmmGotoStat;
      result->kind = gotoStat;
      storeLocation (result);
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
      else if (testSymbols (set_13))
      {
         result = parse_simple_declaration (result0);
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

CmmSimpleStat * CmmParser::parse_simple_stat (CmmExpr * store)
{

      CmmSimpleStat * result = new CmmSimpleStat;
      result->kind = simpleStat;
      storeLocation (result);
      result->inner_expr = store;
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
      checkSymbol (COLON);
      return result;
}

CmmWithStat * CmmParser::parse_with_stat (CmmExpr * store)
{

      CmmWithStat * result = new CmmWithStat;
      result->kind = withStat;
      storeLocation (result);
      result->inner_expr = store;
      on_open_with_stat (result);
      result->body = parse_compound_stat ();
      on_close_with_stat (result);
      return result;
}

CmmItem * CmmParser::parse_versatile_expr ()
{

      CmmItem * result = NULL;
      if (testSymbols (set_8))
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
      while (isSymbol (KEYWORD_inline) || isSymbol (KEYWORD_virtual) || isSymbol (KEYWORD_explicit) || isSymbol (KEYWORD_constexpr) || isSymbol (KEYWORD_mutable) || isSymbol (KEYWORD_static) || isSymbol (KEYWORD_register))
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
      }
      if (isSymbol (BIT_NOT))
      {
         checkSymbol (BIT_NOT);
         result->a_destructor = true;
         on_middle_decl_specifier (result);
      }
      result->type_spec = parse_type_specifiers ();
      on_decl_specifier (result);
      return result;
}

CmmConstSpecifier * CmmParser::parse_const_specifier ()
{

      CmmConstSpecifier * result = new CmmConstSpecifier;
      result->kind = constSpec;
      storeLocation (result);
      checkSymbol (KEYWORD_const);
      result->type_spec = parse_type_specifiers ();
      on_const_specifier (result);
      return result;
}

CmmVolatileSpecifier * CmmParser::parse_volatile_specifier ()
{

      CmmVolatileSpecifier * result = new CmmVolatileSpecifier;
      result->kind = volatileSpec;
      storeLocation (result);
      checkSymbol (KEYWORD_volatile);
      result->type_spec = parse_type_specifiers ();
      on_volatile_specifier (result);
      return result;
}

CmmSimpleType * CmmParser::parse_simple_type ()
{

      CmmSimpleType * result = new CmmSimpleType;
      result->kind = simpleType;
      storeLocation (result);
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
            }
            else if (isSymbol (KEYWORD_long))
            {
               checkSymbol (KEYWORD_long);
               result->a_long = true;
               if (isSymbol (KEYWORD_long))
               {
                  checkSymbol (KEYWORD_long);
                  result->a_long_long = true;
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
            }
            else if (isSymbol (KEYWORD_long))
            {
               checkSymbol (KEYWORD_long);
               result->a_long = true;
               if (isSymbol (KEYWORD_long))
               {
                  checkSymbol (KEYWORD_long);
                  result->a_long_long = true;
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
      checkSymbol (KEYWORD_typename);
      result->qual_name = parse_qualified_name ();
      on_type_name (result);
      return result;
}

CmmType * CmmParser::parse_type_specifiers ()
{

      CmmType * result = NULL;
      if (testSymbols (set_2))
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
      checkSymbol (STAR);
      result->cv_spec = parse_cv_specifier_list ();
      result->inner_declarator = parse_declarator ();
      return result;
}

CmmReferenceDeclarator * CmmParser::parse_reference_declarator ()
{

      CmmReferenceDeclarator * result = new CmmReferenceDeclarator;
      result->kind = referenceDeclarator;
      storeLocation (result);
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
      result->inner_declarator = parse_declarator ();
      return result;
}

CmmCvSpecifier * CmmParser::parse_cv_specifier_list ()
{

      CmmCvSpecifier * result = new CmmCvSpecifier;
      result->kind = cvSpecifier;
      storeLocation (result);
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
      result->qual_name = parse_qualified_name ();
      if (isSymbol (SCOPE_STAR))
      {
         checkSymbol (SCOPE_STAR);
         result->member_pointer = true;
         result->cv_spec = parse_cv_specifier_list ();
         result->inner_declarator = parse_declarator ();
      }
      return result;
}

CmmEmptyDeclarator * CmmParser::parse_empty_declarator ()
{

      CmmEmptyDeclarator * result = new CmmEmptyDeclarator;
      result->kind = emptyDeclarator;
      storeLocation (result);
      return result;
}

CmmNestedDeclarator * CmmParser::parse_nested_declarator ()
{

      CmmNestedDeclarator * result = new CmmNestedDeclarator;
      result->kind = nestedDeclarator;
      storeLocation (result);
      checkSymbol (LPAREN);
      result->inner_declarator = parse_declarator ();
      checkSymbol (RPAREN);
      return result;
}

CmmArrayDeclarator * CmmParser::parse_array_declarator (CmmDeclarator * store)
{

      CmmArrayDeclarator * result = new CmmArrayDeclarator;
      result->kind = arrayDeclarator;
      storeLocation (result);
      result->inner_declarator = store;
      checkSymbol (LBRACKET);
      if (testSymbols (set_8))
      {
         result->lim = parse_expr ();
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
      checkSymbol (LPAREN);
      on_open_function_params (result);
      result->parameters = parse_parameter_declaration_list ();
      on_close_function_params (result);
      checkSymbol (RPAREN);
      if (isSymbol (KEYWORD_const))
      {
         checkSymbol (KEYWORD_const);
         result->a_const = true;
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
      checkSymbol (LPAREN);
      result->parameters = parse_parameter_declaration_list ();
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
            checkSymbol (RPAREN);
         }
      }
      if (isSymbol (KEYWORD_throw))
      {
         result->exception_spec = parse_exception_specification ();
      }
      return result;
}

CmmPtrSpecifier * CmmParser::parse_ptr_specifier ()
{

      CmmPtrSpecifier * result = new CmmPtrSpecifier;
      result->kind = ptrSpecifier;
      storeLocation (result);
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
      return result;
}

CmmPtrSpecifierSect * CmmParser::parse_ptr_specifier_list ()
{

      CmmPtrSpecifierSect * result = new CmmPtrSpecifierSect;
      result->kind = ptrSpecifierSect;
      storeLocation (result);
      while (isSymbol (BIT_AND) || isSymbol (STAR))
      {
         result->add (parse_ptr_specifier ());
      }
      return result;
}

CmmItemSect * CmmParser::parse_parameter_declaration_list ()
{

      CmmItemSect * result = new CmmItemSect;
      result->kind = itemSect;
      storeLocation (result);
      if (testSymbols (set_18))
      {
         result->add (parse_parameter_declaration ());
         while (isSymbol (COMMA))
         {
            checkSymbol (COMMA);
            result->add (parse_parameter_declaration ());
         }
      }
      return result;
}

CmmItem * CmmParser::parse_parameter_declaration ()
{

      CmmItem * result = NULL;
      if (testSymbols (set_8))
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
      result->type_spec = parse_expr ();
      if (isSymbol (DOTS))
      {
         checkSymbol (DOTS);
         result->a_pack = true;
      }
      result->declarator = parse_common_declarator ();
      on_initializer (result);
      if (isSymbol (ASSIGN))
      {
         result->init = parse_initializer ();
      }
      result->attr = parse_attr_list ();
      on_parameter_item (result);
      return result;
}

CmmDotsParam * CmmParser::parse_dots_parameter ()
{

      CmmDotsParam * result = new CmmDotsParam;
      result->kind = dotsParam;
      storeLocation (result);
      checkSymbol (DOTS);
      return result;
}

CmmTypeid * CmmParser::parse_type_id ()
{

      CmmTypeid * result = new CmmTypeid;
      storeLocation (result);
      result->type_spec = parse_type_specifiers ();
      result->declarator = parse_common_declarator ();
      return result;
}

CmmInitializer * CmmParser::parse_initializer ()
{

      CmmInitializer * result = new CmmInitializer;
      result->kind = initializerKind;
      storeLocation (result);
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
      else if (testSymbols (set_12))
      {
         result->value = parse_initializer_item ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

CmmInitItem * CmmParser::parse_initializer_item ()
{

      CmmInitItem * result = NULL;
      if (testSymbols (set_8))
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

CmmInitSimple * CmmParser::parse_simple_initializer ()
{

      CmmInitSimple * result = new CmmInitSimple;
      result->kind = initSimple;
      storeLocation (result);
      result->inner_expr = parse_assignment_expr ();
      return result;
}

CmmInitList * CmmParser::parse_initializer_list ()
{

      CmmInitList * result = new CmmInitList;
      result->kind = initList;
      storeLocation (result);
      checkSymbol (LBRACE);
      if (testSymbols (set_12))
      {
         result->add (parse_initializer_item ());
         while (isSymbol (COMMA))
         {
            checkSymbol (COMMA);
            if (testSymbols (set_12))
            {
               result->add (parse_initializer_item ());
            }
         }
      }
      checkSymbol (RBRACE);
      return result;
}

CmmAttr * CmmParser::parse_attr_item ()
{

      CmmAttr * result = new CmmAttr;
      result->kind = attrKind;
      storeLocation (result);
      result->attr_expr = parse_assignment_expr ();
      return result;
}

CmmAttrGroup * CmmParser::parse_attr_group ()
{

      CmmAttrGroup * result = new CmmAttrGroup;
      result->kind = attrGroup;
      storeLocation (result);
      checkSymbol (LITERAL_1);
      result->add (parse_attr_item ());
      while (isSymbol (COMMA))
      {
         checkSymbol (COMMA);
         result->add (parse_attr_item ());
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
      while (isSymbol (LITERAL_1))
      {
         result->add (parse_attr_group ());
      }
      return result;
}

CmmSimpleDecl * CmmParser::parse_simple_declaration (CmmExpr * store)
{

      CmmSimpleDecl * result = new CmmSimpleDecl;
      result->kind = simpleDecl;
      storeLocation (result);
      result->type_spec = store;
      on_open_simple_declaration (result);
      result->declarator = parse_simple_declarator ();
      if (isSymbol (COLON))
      {
         checkSymbol (COLON);
         result->width = parse_logical_or_expr ();
      }
      on_initializer (result);
      if (isSymbol (ASSIGN))
      {
         result->init = parse_initializer ();
      }
      result->attr = parse_attr_list ();
      on_simple_item (result);
      result->continue_block = parse_continue_list ();
      if (isSymbol (LBRACE))
      {
         on_open_function (result);
         result->body = parse_compound_stat ();
         on_close_function (result);
      }
      else if (isSymbol (SEMICOLON))
      {
         checkSymbol (SEMICOLON);
      }
      else {
         stop ("Unexpected token");
      }
      on_simple_declaration (result);
      return result;
}

CmmItemSect * CmmParser::parse_continue_list ()
{

      CmmItemSect * result = new CmmItemSect;
      result->kind = itemSect;
      storeLocation (result);
      while (isSymbol (COMMA))
      {
         checkSymbol (COMMA);
         result->add (parse_continue_item ());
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
      result->declarator = parse_simple_declarator ();
      if (isSymbol (COLON))
      {
         checkSymbol (COLON);
         result->width = parse_logical_or_expr ();
      }
      if (isSymbol (ASSIGN))
      {
         result->init = parse_initializer ();
      }
      result->attr = parse_attr_list ();
      on_continue_declaration (result);
      return result;
}

CmmConstructorDecl * CmmParser::parse_constructor_declaration (CmmExpr * store)
{

      CmmConstructorDecl * result = new CmmConstructorDecl;
      result->kind = constructorDecl;
      storeLocation (result);
      result->type_spec = store;
      on_open_constructor_declaration (result);
      result->declarator = parse_constructor_declarator ();
      result->attr = parse_attr_list ();
      on_simple_item (result);
      if (isSymbol (COLON) || isSymbol (LBRACE))
      {
         on_open_function (result);
         if (isSymbol (COLON))
         {
            checkSymbol (COLON);
            result->ctor_init = parse_ctor_initializer ();
         }
         result->body = parse_compound_stat ();
         on_close_function (result);
      }
      else if (isSymbol (SEMICOLON) || isSymbol (ASSIGN))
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
      else {
         stop ("Unexpected token");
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
      result->declarator = parse_simple_declarator ();
      if (isSymbol (ASSIGN))
      {
         result->init = parse_initializer ();
      }
      result->attr = parse_attr_list ();
      on_simple_item (result);
      return result;
}

CmmSimpleStat * CmmParser::parse_condition_value (CmmExpr * store)
{

      CmmSimpleStat * result = new CmmSimpleStat;
      result->kind = simpleStat;
      storeLocation (result);
      result->inner_expr = store;
      return result;
}

CmmItemSect * CmmParser::parse_declaration_list ()
{

      CmmItemSect * result = new CmmItemSect;
      result->kind = itemSect;
      storeLocation (result);
      on_declaration_list (result);
      while (testSymbols (set_20))
      {
         on_declaration (result);
         result->add (parse_declaration ());
         on_added_declaration (result);
      }
      return result;
}

CmmItem * CmmParser::parse_declaration ()
{

      CmmItem * result = NULL;
      if (testSymbols (set_8))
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
      on_start_namespace (result);
      checkSymbol (KEYWORD_namespace);
      result->name = readIdent ();
      result->attr = parse_attr_list ();
      on_namespace (result);
      checkSymbol (LBRACE);
      on_open_namespace (result);
      result->members = parse_declaration_list ();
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
      checkSymbol (KEYWORD_using);
      if (isSymbol (KEYWORD_namespace))
      {
         checkSymbol (KEYWORD_namespace);
         result->a_namespace = true;
      }
      result->qual_name = parse_qualified_name ();
      if (isSymbol (ASSIGN))
      {
         checkSymbol (ASSIGN);
         result->alias_type = parse_type_id ();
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
      checkSymbol (KEYWORD_extern);
      if (isSymbol (STRING_LITERAL))
      {
         result->language = readQuotedString ();
      }
      if (isSymbol (LBRACE))
      {
         checkSymbol (LBRACE);
         result->members = parse_declaration_list ();
         checkSymbol (RBRACE);
      }
      else if (testSymbols (set_20))
      {
         result->inner_declaration = parse_declaration ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

CmmTypedef * CmmParser::parse_typedef_declaration ()
{

      CmmTypedef * result = new CmmTypedef;
      result->kind = typedefDecl;
      storeLocation (result);
      checkSymbol (KEYWORD_typedef);
      result->type_spec = parse_typedef_type ();
      result->declarator = parse_simple_declarator ();
      on_typedef (result);
      checkSymbol (SEMICOLON);
      return result;
}

CmmType * CmmParser::parse_typedef_type ()
{

      CmmType * result = NULL;
      if (testSymbols (set_7))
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
      checkSymbol (KEYWORD_friend);
      result->inner_declaration = parse_declaration ();
      return result;
}

CmmEnum * CmmParser::parse_enum_declaration ()
{

      CmmEnum * result = new CmmEnum;
      result->kind = enumDecl;
      storeLocation (result);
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
      }
      on_enum (result);
      if (isSymbol (LBRACE))
      {
         checkSymbol (LBRACE);
         on_open_enum (result);
         result->enum_items = parse_enum_list ();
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
      if (isSymbol (IDENT))
      {
         result->add (parse_enumerator ());
         while (isSymbol (COMMA))
         {
            checkSymbol (COMMA);
            if (isSymbol (IDENT))
            {
               result->add (parse_enumerator ());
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
      result->name = readIdent ();
      on_enum_item (result);
      if (isSymbol (ASSIGN))
      {
         checkSymbol (ASSIGN);
         result->init_value = parse_const_expr ();
      }
      return result;
}

CmmClass * CmmParser::parse_class_declaration ()
{

      CmmClass * result = new CmmClass;
      result->kind = classDecl;
      storeLocation (result);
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
      }
      if (isSymbol (LESS))
      {
         checkSymbol (LESS);
         result->template_params = parse_template_param_list ();
         checkSymbol (GREATER);
      }
      result->attr = parse_attr_list ();
      on_class (result);
      if (isSymbol (COLON) || isSymbol (LBRACE))
      {
         if (isSymbol (COLON))
         {
            checkSymbol (COLON);
            result->base_list = parse_base_specifier_list ();
         }
         checkSymbol (LBRACE);
         on_open_class (result);
         result->members = parse_member_list ();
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
      else if (testSymbols (set_8))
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
      while (testSymbols (set_21))
      {
         on_declaration (result);
         on_start_member_item (result);
         result->add (parse_member_item ());
         on_added_declaration (result);
      }
      return result;
}

CmmBaseSect * CmmParser::parse_base_specifier_list ()
{

      CmmBaseSect * result = new CmmBaseSect;
      result->kind = baseSect;
      storeLocation (result);
      result->add (parse_base_specifier ());
      while (isSymbol (COMMA))
      {
         checkSymbol (COMMA);
         result->add (parse_base_specifier ());
      }
      return result;
}

CmmBaseItem * CmmParser::parse_base_specifier ()
{

      CmmBaseItem * result = new CmmBaseItem;
      result->kind = baseItem;
      storeLocation (result);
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
      return result;
}

CmmCtorInitializer * CmmParser::parse_ctor_initializer ()
{

      CmmCtorInitializer * result = new CmmCtorInitializer;
      result->kind = ctorInitializer;
      storeLocation (result);
      result->add (parse_member_initializer ());
      while (isSymbol (COMMA))
      {
         checkSymbol (COMMA);
         result->add (parse_member_initializer ());
      }
      return result;
}

CmmMemberInitializer * CmmParser::parse_member_initializer ()
{

      CmmMemberInitializer * result = new CmmMemberInitializer;
      result->kind = memberInitializer;
      storeLocation (result);
      result->simp_name = parse_simple_name ();
      on_member_initializer (result);
      if (isSymbol (LESS))
      {
         result->targs = parse_template_arg_list ();
      }
      if (isSymbol (LBRACE))
      {
         checkSymbol (LBRACE);
         result->a_brace = true;
         result->params = parse_expr_list ();
         checkSymbol (RBRACE);
      }
      else if (isSymbol (LPAREN))
      {
         checkSymbol (LPAREN);
         result->params = parse_expr_list ();
         checkSymbol (RPAREN);
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

CmmConvSpec * CmmParser::parse_conversion_specifiers ()
{

      CmmConvSpec * result = new CmmConvSpec;
      result->kind = convSpec;
      storeLocation (result);
      result->type_spec = parse_type_specifiers ();
      result->ptr_spec = parse_ptr_specifier_list ();
      return result;
}

CmmSpecialFuction * CmmParser::parse_special_function ()
{

      CmmSpecialFuction * result = new CmmSpecialFuction;
      result->kind = specialName;
      storeLocation (result);
      checkSymbol (KEYWORD_operator);
      if (testSymbols (set_7))
      {
         result->conv = parse_conversion_specifiers ();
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
         result->spec_shl_assign = true;
      }
      else if (isSymbol (SHL_ASSIGN))
      {
         checkSymbol (SHL_ASSIGN);
         result->spec_shr_assign = true;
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
      checkSymbol (KEYWORD_template);
      if (isSymbol (LESS))
      {
         checkSymbol (LESS);
         result->params = parse_template_param_list ();
         checkSymbol (GREATER);
      }
      on_template_params (result);
      result->inner_declaration = parse_declaration ();
      on_template_declaration (result);
      return result;
}

CmmTemplateParamSect * CmmParser::parse_template_param_list ()
{

      CmmTemplateParamSect * result = new CmmTemplateParamSect;
      result->kind = templateParamSect;
      storeLocation (result);
      if (testSymbols (set_22))
      {
         result->add (parse_template_param ());
         while (isSymbol (COMMA))
         {
            checkSymbol (COMMA);
            result->add (parse_template_param ());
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
      else if (testSymbols (set_7))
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
      if (isSymbol (KEYWORD_template))
      {
         checkSymbol (KEYWORD_template);
         checkSymbol (LESS);
         result->params = parse_template_param_list ();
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
      }
      if (isSymbol (ASSIGN))
      {
         checkSymbol (ASSIGN);
         result->default_type = parse_type_id ();
      }
      return result;
}

CmmTemplateNormalParam * CmmParser::parse_template_normal_param ()
{

      CmmTemplateNormalParam * result = new CmmTemplateNormalParam;
      result->kind = templateNormalParam;
      storeLocation (result);
      result->type_spec = parse_type_specifiers ();
      result->declarator = parse_common_declarator ();
      if (isSymbol (ASSIGN))
      {
         checkSymbol (ASSIGN);
         result->init = parse_shift_expr ();
      }
      return result;
}

CmmTemplateArgSect * CmmParser::parse_template_arg_list ()
{

      CmmTemplateArgSect * result = new CmmTemplateArgSect;
      result->kind = templateArgSect;
      storeLocation (result);
      checkSymbol (LESS);
      if (testSymbols (set_18))
      {
         result->add (parse_template_arg ());
         while (isSymbol (COMMA))
         {
            checkSymbol (COMMA);
            result->add (parse_template_arg ());
         }
      }
      checkSymbol (GREATER);
      return result;
}

CmmTemplateArg * CmmParser::parse_template_arg ()
{

      CmmTemplateArg * result = new CmmTemplateArg;
      result->kind = templateArg;
      storeLocation (result);
      result->value = parse_parameter_declaration ();
      return result;
}

CmmTryStat * CmmParser::parse_try_stat ()
{

      CmmTryStat * result = new CmmTryStat;
      result->kind = tryStat;
      storeLocation (result);
      checkSymbol (KEYWORD_try);
      result->body = parse_compound_stat ();
      result->handlers = parse_handler_list ();
      return result;
}

CmmHandlerSect * CmmParser::parse_handler_list ()
{

      CmmHandlerSect * result = new CmmHandlerSect;
      result->kind = handlerSect;
      storeLocation (result);
      result->add (parse_handler ());
      while (isSymbol (KEYWORD_catch))
      {
         result->add (parse_handler ());
      }
      return result;
}

CmmHandlerItem * CmmParser::parse_handler ()
{

      CmmHandlerItem * result = new CmmHandlerItem;
      result->kind = handlerItem;
      storeLocation (result);
      checkSymbol (KEYWORD_catch);
      checkSymbol (LPAREN);
      if (testSymbols (set_7))
      {
         result->type_spec = parse_type_specifiers ();
         result->declarator = parse_common_declarator ();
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
      return result;
}

CmmThrowExpr * CmmParser::parse_throw_expr ()
{

      CmmThrowExpr * result = new CmmThrowExpr;
      result->kind = throwExpr;
      storeLocation (result);
      checkSymbol (KEYWORD_throw);
      if (testSymbols (set_8))
      {
         result->inner_expr = parse_assignment_expr ();
      }
      on_throw_expr (result);
      return result;
}

CmmExceptionSect * CmmParser::parse_exception_specification ()
{

      CmmExceptionSect * result = new CmmExceptionSect;
      result->kind = exceptionSect;
      storeLocation (result);
      checkSymbol (KEYWORD_throw);
      checkSymbol (LPAREN);
      if (testSymbols (set_7))
      {
         result->add (parse_exception_specification_item ());
         while (isSymbol (COMMA))
         {
            checkSymbol (COMMA);
            result->add (parse_exception_specification_item ());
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
      result->type = parse_type_id ();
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
         stop (tokenToString (sym) + " expected");
      }
      nextToken ();
}

bool CmmParser::testSymbols (const unsigned char table [ ])
{
      int pos = symbol / 8;
      int bit = symbol % 8;
      return table [pos]  &  (1 << bit);
}

void CmmParser::stop (string msg)
{
      error (msg);
}

void CmmParser::stop_str ()
{
      stop ("Unexpected " + tokenToString (symbol));
}

void CmmParser::lookupKeyword ()
{
      if (keyword_dict.contains (tokenTxt))
         symbol = keyword_dict.get (tokenTxt);
}

void CmmParser::processSeparator ()
{
      if (tokenTxt == "!")
      {
         symbol = LOG_NOT;
         if (inpCh == '=')
         {
            symbol = UNEQUAL;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
      }
      if (tokenTxt == "%")
      {
         symbol = MOD;
         if (inpCh == '=')
         {
            symbol = MOD_ASSIGN;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
      }
      if (tokenTxt == "&")
      {
         symbol = BIT_AND;
         if (inpCh == '&')
         {
            symbol = LOG_AND;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
         if (inpCh == '=')
         {
            symbol = BIT_AND_ASSIGN;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
      }
      if (tokenTxt == "(")
      {
         symbol = LPAREN;
      }
      if (tokenTxt == ")")
      {
         symbol = RPAREN;
      }
      if (tokenTxt == "*")
      {
         symbol = STAR;
         if (inpCh == '=')
         {
            symbol = MUL_ASSIGN;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
      }
      if (tokenTxt == "+")
      {
         symbol = PLUS;
         if (inpCh == '+')
         {
            symbol = INC;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
         if (inpCh == '=')
         {
            symbol = PLUS_ASSIGN;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
      }
      if (tokenTxt == ",")
      {
         symbol = COMMA;
      }
      if (tokenTxt == "-")
      {
         symbol = MINUS;
         if (inpCh == '-')
         {
            symbol = DEC;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
         if (inpCh == '=')
         {
            symbol = MINUS_ASSIGN;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
         if (inpCh == '>')
         {
            symbol = ARROW;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
            if (inpCh == '*')
            {
               symbol = ARROW_STAR;
               tokenTxt = tokenTxt + inpCh;
               nextCh ();
            }
         }
      }
      if (tokenTxt == ".")
      {
         symbol = DOT;
         if (inpCh == '*')
         {
            symbol = DOT_STAR;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
         if (inpCh == '.')
         {
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
            if (inpCh == '.')
            {
               symbol = DOTS;
               tokenTxt = tokenTxt + inpCh;
               nextCh ();
            }
         }
      }
      if (tokenTxt == "/")
      {
         symbol = SLASH;
         if (inpCh == '=')
         {
            symbol = DIV_ASSIGN;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
      }
      if (tokenTxt == ":")
      {
         symbol = COLON;
         if (inpCh == ':')
         {
            symbol = SCOPE;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
            if (inpCh == '*')
            {
               symbol = SCOPE_STAR;
               tokenTxt = tokenTxt + inpCh;
               nextCh ();
            }
         }
      }
      if (tokenTxt == ";")
      {
         symbol = SEMICOLON;
      }
      if (tokenTxt == "<")
      {
         symbol = LESS;
         if (inpCh == '<')
         {
            symbol = SHL;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
            if (inpCh == '=')
            {
               symbol = SHL_ASSIGN;
               tokenTxt = tokenTxt + inpCh;
               nextCh ();
            }
         }
         if (inpCh == '=')
         {
            symbol = LESS_OR_EQUAL;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
      }
      if (tokenTxt == "=")
      {
         symbol = ASSIGN;
         if (inpCh == '=')
         {
            symbol = EQUAL;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
      }
      if (tokenTxt == ">")
      {
         symbol = GREATER;
         if (inpCh == '=')
         {
            symbol = GREATER_OR_EQUAL;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
         if (inpCh == '>')
         {
            symbol = SHR;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
            if (inpCh == '=')
            {
               symbol = SHR_ASSIGN;
               tokenTxt = tokenTxt + inpCh;
               nextCh ();
            }
         }
      }
      if (tokenTxt == "?")
      {
         symbol = QUESTION;
      }
      if (tokenTxt == "[")
      {
         symbol = LBRACKET;
         if (inpCh == '[')
         {
            symbol = LITERAL_1;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
      }
      if (tokenTxt == "]")
      {
         symbol = RBRACKET;
      }
      if (tokenTxt == "^")
      {
         symbol = BIT_XOR;
         if (inpCh == '=')
         {
            symbol = BIT_XOR_ASSIGN;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
      }
      if (tokenTxt == "{")
      {
         symbol = LBRACE;
      }
      if (tokenTxt == "|")
      {
         symbol = BIT_OR;
         if (inpCh == '=')
         {
            symbol = BIT_OR_ASSIGN;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
         if (inpCh == '|')
         {
            symbol = LOG_OR;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
      }
      if (tokenTxt == "}")
      {
         symbol = RBRACE;
      }
      if (tokenTxt == "~")
      {
         symbol = BIT_NOT;
      }
      if (symbol == separator)
      {
         stop ("Unknown separator");
      }
}

string CmmParser::tokenToString (CmmSymbol value)
{
      if (value  ==  0)
         return "<end of source text>";
      if (value  ==  1)
         return "<identifier>";
      if (value  ==  2)
         return "<number>";
      if (value  ==  3)
         return "<real_number>";
      if (value  ==  4)
         return "<character_literal>";
      if (value  ==  5)
         return "<string_literal>";
      if (value  ==  6)
         return "<unknown separator>";
      if (value  ==  7)
         return "<end of line>";
      if (value  ==  8)
         return "!";
      if (value  ==  9)
         return "!=";
      if (value  ==  10)
         return "%";
      if (value  ==  11)
         return "%=";
      if (value  ==  12)
         return "&";
      if (value  ==  13)
         return "&&";
      if (value  ==  14)
         return "&=";
      if (value  ==  15)
         return "(";
      if (value  ==  16)
         return ")";
      if (value  ==  17)
         return "*";
      if (value  ==  18)
         return "*=";
      if (value  ==  19)
         return "+";
      if (value  ==  20)
         return "++";
      if (value  ==  21)
         return "+=";
      if (value  ==  22)
         return ",";
      if (value  ==  23)
         return "-";
      if (value  ==  24)
         return "--";
      if (value  ==  25)
         return "-=";
      if (value  ==  26)
         return "->";
      if (value  ==  27)
         return "->*";
      if (value  ==  28)
         return ".";
      if (value  ==  29)
         return ".*";
      if (value  ==  30)
         return "...";
      if (value  ==  31)
         return "/";
      if (value  ==  32)
         return "/=";
      if (value  ==  33)
         return ":";
      if (value  ==  34)
         return "::";
      if (value  ==  35)
         return "::*";
      if (value  ==  36)
         return ";";
      if (value  ==  37)
         return "<";
      if (value  ==  38)
         return "<<";
      if (value  ==  39)
         return "<<=";
      if (value  ==  40)
         return "<=";
      if (value  ==  41)
         return "=";
      if (value  ==  42)
         return "==";
      if (value  ==  43)
         return ">";
      if (value  ==  44)
         return ">=";
      if (value  ==  45)
         return ">>";
      if (value  ==  46)
         return ">>=";
      if (value  ==  47)
         return "?";
      if (value  ==  48)
         return "[";
      if (value  ==  49)
         return "[[";
      if (value  ==  50)
         return "]";
      if (value  ==  51)
         return "^";
      if (value  ==  52)
         return "^=";
      if (value  ==  53)
         return "{";
      if (value  ==  54)
         return "|";
      if (value  ==  55)
         return "|=";
      if (value  ==  56)
         return "||";
      if (value  ==  57)
         return "}";
      if (value  ==  58)
         return "~";
      if (value  ==  59)
         return "bool";
      if (value  ==  60)
         return "break";
      if (value  ==  61)
         return "case";
      if (value  ==  62)
         return "catch";
      if (value  ==  63)
         return "char";
      if (value  ==  64)
         return "class";
      if (value  ==  65)
         return "const";
      if (value  ==  66)
         return "const_cast";
      if (value  ==  67)
         return "constexpr";
      if (value  ==  68)
         return "continue";
      if (value  ==  69)
         return "default";
      if (value  ==  70)
         return "delete";
      if (value  ==  71)
         return "do";
      if (value  ==  72)
         return "double";
      if (value  ==  73)
         return "dynamic_cast";
      if (value  ==  74)
         return "else";
      if (value  ==  75)
         return "enum";
      if (value  ==  76)
         return "explicit";
      if (value  ==  77)
         return "extern";
      if (value  ==  78)
         return "float";
      if (value  ==  79)
         return "for";
      if (value  ==  80)
         return "friend";
      if (value  ==  81)
         return "goto";
      if (value  ==  82)
         return "if";
      if (value  ==  83)
         return "inline";
      if (value  ==  84)
         return "int";
      if (value  ==  85)
         return "long";
      if (value  ==  86)
         return "mutable";
      if (value  ==  87)
         return "namespace";
      if (value  ==  88)
         return "new";
      if (value  ==  89)
         return "noexcept";
      if (value  ==  90)
         return "operator";
      if (value  ==  91)
         return "override";
      if (value  ==  92)
         return "private";
      if (value  ==  93)
         return "protected";
      if (value  ==  94)
         return "public";
      if (value  ==  95)
         return "register";
      if (value  ==  96)
         return "reinterpret_cast";
      if (value  ==  97)
         return "return";
      if (value  ==  98)
         return "short";
      if (value  ==  99)
         return "signed";
      if (value  ==  100)
         return "sizeof";
      if (value  ==  101)
         return "static";
      if (value  ==  102)
         return "static_cast";
      if (value  ==  103)
         return "struct";
      if (value  ==  104)
         return "switch";
      if (value  ==  105)
         return "template";
      if (value  ==  106)
         return "this";
      if (value  ==  107)
         return "throw";
      if (value  ==  108)
         return "try";
      if (value  ==  109)
         return "typedef";
      if (value  ==  110)
         return "typeid";
      if (value  ==  111)
         return "typename";
      if (value  ==  112)
         return "union";
      if (value  ==  113)
         return "unsigned";
      if (value  ==  114)
         return "using";
      if (value  ==  115)
         return "virtual";
      if (value  ==  116)
         return "void";
      if (value  ==  117)
         return "volatile";
      if (value  ==  118)
         return "wchar_t";
      if (value  ==  119)
         return "while";
      return "<unknown symbol>";
}

void CmmParser::translate ()
{
      if (tokenKind == nameToken)
      {
         symbol = IDENT;
         lookupKeyword ();
      }
      else if (tokenKind == numberToken)
      {
         symbol = NUMBER;
      }
      else if (tokenKind == realToken)
      {
         symbol = REAL_NUMBER;
      }
      else if (tokenKind == charToken)
      {
         symbol = CHAR_LITERAL;
      }
      else if (tokenKind == stringToken)
      {
         symbol = STRING_LITERAL;
      }
      else if (tokenKind == eofToken)
      {
         symbol = NONE;
      }
      else
      {
         symbol = separator;
         processSeparator ();
      }
}

void CmmParser::storeLocation (CmmBasic * item)
{
      item->src_file = getTokenFileInx ();
      item->src_line = getTokenLine ();
      item->src_col = getTokenCol ();
}

void CmmParser::on_binary_expr (CmmExpr * item)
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

void CmmParser::on_middle_bit_not_expr (CmmBitNotExpr * item)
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

void CmmParser::on_close_if_statement (CmmIfStat * item)
{
}

void CmmParser::on_open_while_statement (CmmWhileStat * item)
{
}

void CmmParser::on_close_while_statement (CmmWhileStat * item)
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

void CmmParser::on_open_function_params (CmmFunctionDeclarator * item)
{
}

void CmmParser::on_close_function_params (CmmFunctionDeclarator * item)
{
}

void CmmParser::on_simple_declarator (CmmDeclarator * item)
{
}

void CmmParser::on_initializer (CmmSimpleDecl * item)
{
}

void CmmParser::on_parameter_item (CmmSimpleDecl * item)
{
}

void CmmParser::on_open_simple_declaration (CmmSimpleDecl * item)
{
}

void CmmParser::on_simple_item (CmmSimpleDecl * item)
{
}

void CmmParser::on_open_function (CmmSimpleDecl * item)
{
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

void CmmParser::on_template_params (CmmTemplate * item)
{
}

void CmmParser::on_template_declaration (CmmTemplate * item)
{
}

CmmParser::CmmParser ()
{
      keyword_dict.store ("bool", KEYWORD_bool);
      keyword_dict.store ("break", KEYWORD_break);
      keyword_dict.store ("case", KEYWORD_case);
      keyword_dict.store ("catch", KEYWORD_catch);
      keyword_dict.store ("char", KEYWORD_char);
      keyword_dict.store ("class", KEYWORD_class);
      keyword_dict.store ("const", KEYWORD_const);
      keyword_dict.store ("const_cast", KEYWORD_const_cast);
      keyword_dict.store ("constexpr", KEYWORD_constexpr);
      keyword_dict.store ("continue", KEYWORD_continue);
      keyword_dict.store ("default", KEYWORD_default);
      keyword_dict.store ("delete", KEYWORD_delete);
      keyword_dict.store ("do", KEYWORD_do);
      keyword_dict.store ("double", KEYWORD_double);
      keyword_dict.store ("dynamic_cast", KEYWORD_dynamic_cast);
      keyword_dict.store ("else", KEYWORD_else);
      keyword_dict.store ("enum", KEYWORD_enum);
      keyword_dict.store ("explicit", KEYWORD_explicit);
      keyword_dict.store ("extern", KEYWORD_extern);
      keyword_dict.store ("float", KEYWORD_float);
      keyword_dict.store ("for", KEYWORD_for);
      keyword_dict.store ("friend", KEYWORD_friend);
      keyword_dict.store ("goto", KEYWORD_goto);
      keyword_dict.store ("if", KEYWORD_if);
      keyword_dict.store ("inline", KEYWORD_inline);
      keyword_dict.store ("int", KEYWORD_int);
      keyword_dict.store ("long", KEYWORD_long);
      keyword_dict.store ("mutable", KEYWORD_mutable);
      keyword_dict.store ("namespace", KEYWORD_namespace);
      keyword_dict.store ("new", KEYWORD_new);
      keyword_dict.store ("noexcept", KEYWORD_noexcept);
      keyword_dict.store ("operator", KEYWORD_operator);
      keyword_dict.store ("override", KEYWORD_override);
      keyword_dict.store ("private", KEYWORD_private);
      keyword_dict.store ("protected", KEYWORD_protected);
      keyword_dict.store ("public", KEYWORD_public);
      keyword_dict.store ("register", KEYWORD_register);
      keyword_dict.store ("reinterpret_cast", KEYWORD_reinterpret_cast);
      keyword_dict.store ("return", KEYWORD_return);
      keyword_dict.store ("short", KEYWORD_short);
      keyword_dict.store ("signed", KEYWORD_signed);
      keyword_dict.store ("sizeof", KEYWORD_sizeof);
      keyword_dict.store ("static", KEYWORD_static);
      keyword_dict.store ("static_cast", KEYWORD_static_cast);
      keyword_dict.store ("struct", KEYWORD_struct);
      keyword_dict.store ("switch", KEYWORD_switch);
      keyword_dict.store ("template", KEYWORD_template);
      keyword_dict.store ("this", KEYWORD_this);
      keyword_dict.store ("throw", KEYWORD_throw);
      keyword_dict.store ("try", KEYWORD_try);
      keyword_dict.store ("typedef", KEYWORD_typedef);
      keyword_dict.store ("typeid", KEYWORD_typeid);
      keyword_dict.store ("typename", KEYWORD_typename);
      keyword_dict.store ("union", KEYWORD_union);
      keyword_dict.store ("unsigned", KEYWORD_unsigned);
      keyword_dict.store ("using", KEYWORD_using);
      keyword_dict.store ("virtual", KEYWORD_virtual);
      keyword_dict.store ("void", KEYWORD_void);
      keyword_dict.store ("volatile", KEYWORD_volatile);
      keyword_dict.store ("wchar_t", KEYWORD_wchar_t);
      keyword_dict.store ("while", KEYWORD_while);
}

CmmBasic::CmmBasic () :
   src_file (0),
   src_line (0),
   src_col (0)
{
      kind = basicKind;
}

CmmItem * CmmBasic::conv_CmmItem ()
{
      return NULL;
}

CmmItem * CmmBasic::toItem ()
{
      return NULL;
}

CmmItemSect * CmmBasic::conv_CmmItemSect ()
{
      return NULL;
}

CmmItemSect * CmmBasic::toItemSect ()
{
      return NULL;
}

CmmType * CmmBasic::conv_CmmType ()
{
      return NULL;
}

CmmType * CmmBasic::toType ()
{
      return NULL;
}

CmmDecl * CmmBasic::conv_CmmDecl ()
{
      return NULL;
}

CmmDecl * CmmBasic::toDecl ()
{
      return NULL;
}

CmmScope * CmmBasic::conv_CmmScope ()
{
      return NULL;
}

CmmScope * CmmBasic::toScope ()
{
      return NULL;
}

CmmClass * CmmBasic::conv_CmmClass ()
{
      return NULL;
}

CmmClass * CmmBasic::toClass ()
{
      return NULL;
}

CmmSimpleDecl * CmmBasic::conv_CmmSimpleDecl ()
{
      return NULL;
}

CmmSimpleDecl * CmmBasic::toSimpleDecl ()
{
      return NULL;
}

CmmDeclarator * CmmBasic::conv_CmmDeclarator ()
{
      return NULL;
}

CmmDeclarator * CmmBasic::toDeclarator ()
{
      return NULL;
}

CmmFunctionDeclarator * CmmBasic::conv_CmmFunctionDeclarator ()
{
      return NULL;
}

CmmFunctionDeclarator * CmmBasic::toFunctionDeclarator ()
{
      return NULL;
}

CmmStat * CmmBasic::conv_CmmStat ()
{
      return NULL;
}

CmmStat * CmmBasic::toStat ()
{
      return NULL;
}

CmmWithStat * CmmBasic::conv_CmmWithStat ()
{
      return NULL;
}

CmmWithStat * CmmBasic::toWithStat ()
{
      return NULL;
}

CmmExpr * CmmBasic::conv_CmmExpr ()
{
      return NULL;
}

CmmExpr * CmmBasic::toExpr ()
{
      return NULL;
}

CmmName * CmmBasic::conv_CmmName ()
{
      return NULL;
}

CmmName * CmmBasic::toName ()
{
      return NULL;
}

CmmTemplateInstance * CmmBasic::conv_CmmTemplateInstance ()
{
      return NULL;
}

CmmTemplateInstance * CmmBasic::toTemplateInstance ()
{
      return NULL;
}

CmmPostfixExpr * CmmBasic::conv_CmmPostfixExpr ()
{
      return NULL;
}

CmmPostfixExpr * CmmBasic::toPostfixExpr ()
{
      return NULL;
}

CmmCallExpr * CmmBasic::conv_CmmCallExpr ()
{
      return NULL;
}

CmmCallExpr * CmmBasic::toCallExpr ()
{
      return NULL;
}

CmmAccessExpr * CmmBasic::conv_CmmAccessExpr ()
{
      return NULL;
}

CmmAccessExpr * CmmBasic::toAccessExpr ()
{
      return NULL;
}

CmmUnaryExpr * CmmBasic::conv_CmmUnaryExpr ()
{
      return NULL;
}

CmmUnaryExpr * CmmBasic::toUnaryExpr ()
{
      return NULL;
}

CmmBinaryExpr * CmmBasic::conv_CmmBinaryExpr ()
{
      return NULL;
}

CmmBinaryExpr * CmmBasic::toBinaryExpr ()
{
      return NULL;
}

CmmArtificialStat * CmmBasic::conv_CmmArtificialStat ()
{
      return NULL;
}

CmmArtificialStat * CmmBasic::toArtificialStat ()
{
      return NULL;
}

CmmWordStat * CmmBasic::conv_CmmWordStat ()
{
      return NULL;
}

CmmWordStat * CmmBasic::toWordStat ()
{
      return NULL;
}

CmmTextStat * CmmBasic::conv_CmmTextStat ()
{
      return NULL;
}

CmmTextStat * CmmBasic::toTextStat ()
{
      return NULL;
}

CmmEolStat * CmmBasic::conv_CmmEolStat ()
{
      return NULL;
}

CmmEolStat * CmmBasic::toEolStat ()
{
      return NULL;
}

CmmIndentStat * CmmBasic::conv_CmmIndentStat ()
{
      return NULL;
}

CmmIndentStat * CmmBasic::toIndentStat ()
{
      return NULL;
}

CmmUnindentStat * CmmBasic::conv_CmmUnindentStat ()
{
      return NULL;
}

CmmUnindentStat * CmmBasic::toUnindentStat ()
{
      return NULL;
}

CmmNewLineStat * CmmBasic::conv_CmmNewLineStat ()
{
      return NULL;
}

CmmNewLineStat * CmmBasic::toNewLineStat ()
{
      return NULL;
}

CmmEmplyLineStat * CmmBasic::conv_CmmEmplyLineStat ()
{
      return NULL;
}

CmmEmplyLineStat * CmmBasic::toEmplyLineStat ()
{
      return NULL;
}

CmmAssignmentExpr * CmmBasic::conv_CmmAssignmentExpr ()
{
      return NULL;
}

CmmAssignmentExpr * CmmBasic::toAssignmentExpr ()
{
      return NULL;
}

CmmTemplateParam * CmmBasic::conv_CmmTemplateParam ()
{
      return NULL;
}

CmmTemplateParam * CmmBasic::toTemplateParam ()
{
      return NULL;
}

CmmSimpleName * CmmBasic::conv_CmmSimpleName ()
{
      return NULL;
}

CmmSimpleName * CmmBasic::toSimpleName ()
{
      return NULL;
}

CmmGlobalName * CmmBasic::conv_CmmGlobalName ()
{
      return NULL;
}

CmmGlobalName * CmmBasic::toGlobalName ()
{
      return NULL;
}

CmmDestructorName * CmmBasic::conv_CmmDestructorName ()
{
      return NULL;
}

CmmDestructorName * CmmBasic::toDestructorName ()
{
      return NULL;
}

CmmCompoundName * CmmBasic::conv_CmmCompoundName ()
{
      return NULL;
}

CmmCompoundName * CmmBasic::toCompoundName ()
{
      return NULL;
}

CmmTemplateName * CmmBasic::conv_CmmTemplateName ()
{
      return NULL;
}

CmmTemplateName * CmmBasic::toTemplateName ()
{
      return NULL;
}

CmmIntValue * CmmBasic::conv_CmmIntValue ()
{
      return NULL;
}

CmmIntValue * CmmBasic::toIntValue ()
{
      return NULL;
}

CmmRealValue * CmmBasic::conv_CmmRealValue ()
{
      return NULL;
}

CmmRealValue * CmmBasic::toRealValue ()
{
      return NULL;
}

CmmCharValue * CmmBasic::conv_CmmCharValue ()
{
      return NULL;
}

CmmCharValue * CmmBasic::toCharValue ()
{
      return NULL;
}

CmmStringValue * CmmBasic::conv_CmmStringValue ()
{
      return NULL;
}

CmmStringValue * CmmBasic::toStringValue ()
{
      return NULL;
}

CmmStringCont * CmmBasic::conv_CmmStringCont ()
{
      return NULL;
}

CmmStringCont * CmmBasic::toStringCont ()
{
      return NULL;
}

CmmStringItem * CmmBasic::conv_CmmStringItem ()
{
      return NULL;
}

CmmStringItem * CmmBasic::toStringItem ()
{
      return NULL;
}

CmmThisExpr * CmmBasic::conv_CmmThisExpr ()
{
      return NULL;
}

CmmThisExpr * CmmBasic::toThisExpr ()
{
      return NULL;
}

CmmLambdaExpr * CmmBasic::conv_CmmLambdaExpr ()
{
      return NULL;
}

CmmLambdaExpr * CmmBasic::toLambdaExpr ()
{
      return NULL;
}

CmmSubexprExpr * CmmBasic::conv_CmmSubexprExpr ()
{
      return NULL;
}

CmmSubexprExpr * CmmBasic::toSubexprExpr ()
{
      return NULL;
}

CmmModernCastExpr * CmmBasic::conv_CmmModernCastExpr ()
{
      return NULL;
}

CmmModernCastExpr * CmmBasic::toModernCastExpr ()
{
      return NULL;
}

CmmTypeidExpr * CmmBasic::conv_CmmTypeidExpr ()
{
      return NULL;
}

CmmTypeidExpr * CmmBasic::toTypeidExpr ()
{
      return NULL;
}

CmmIndexExpr * CmmBasic::conv_CmmIndexExpr ()
{
      return NULL;
}

CmmIndexExpr * CmmBasic::toIndexExpr ()
{
      return NULL;
}

CmmGroupExpr * CmmBasic::conv_CmmGroupExpr ()
{
      return NULL;
}

CmmGroupExpr * CmmBasic::toGroupExpr ()
{
      return NULL;
}

CmmFieldExpr * CmmBasic::conv_CmmFieldExpr ()
{
      return NULL;
}

CmmFieldExpr * CmmBasic::toFieldExpr ()
{
      return NULL;
}

CmmPtrFieldExpr * CmmBasic::conv_CmmPtrFieldExpr ()
{
      return NULL;
}

CmmPtrFieldExpr * CmmBasic::toPtrFieldExpr ()
{
      return NULL;
}

CmmPostIncExpr * CmmBasic::conv_CmmPostIncExpr ()
{
      return NULL;
}

CmmPostIncExpr * CmmBasic::toPostIncExpr ()
{
      return NULL;
}

CmmPostDecExpr * CmmBasic::conv_CmmPostDecExpr ()
{
      return NULL;
}

CmmPostDecExpr * CmmBasic::toPostDecExpr ()
{
      return NULL;
}

CmmIncExpr * CmmBasic::conv_CmmIncExpr ()
{
      return NULL;
}

CmmIncExpr * CmmBasic::toIncExpr ()
{
      return NULL;
}

CmmDecExpr * CmmBasic::conv_CmmDecExpr ()
{
      return NULL;
}

CmmDecExpr * CmmBasic::toDecExpr ()
{
      return NULL;
}

CmmDerefExpr * CmmBasic::conv_CmmDerefExpr ()
{
      return NULL;
}

CmmDerefExpr * CmmBasic::toDerefExpr ()
{
      return NULL;
}

CmmAddrExpr * CmmBasic::conv_CmmAddrExpr ()
{
      return NULL;
}

CmmAddrExpr * CmmBasic::toAddrExpr ()
{
      return NULL;
}

CmmPlusExpr * CmmBasic::conv_CmmPlusExpr ()
{
      return NULL;
}

CmmPlusExpr * CmmBasic::toPlusExpr ()
{
      return NULL;
}

CmmMinusExpr * CmmBasic::conv_CmmMinusExpr ()
{
      return NULL;
}

CmmMinusExpr * CmmBasic::toMinusExpr ()
{
      return NULL;
}

CmmBitNotExpr * CmmBasic::conv_CmmBitNotExpr ()
{
      return NULL;
}

CmmBitNotExpr * CmmBasic::toBitNotExpr ()
{
      return NULL;
}

CmmLogNotExpr * CmmBasic::conv_CmmLogNotExpr ()
{
      return NULL;
}

CmmLogNotExpr * CmmBasic::toLogNotExpr ()
{
      return NULL;
}

CmmSizeofExpr * CmmBasic::conv_CmmSizeofExpr ()
{
      return NULL;
}

CmmSizeofExpr * CmmBasic::toSizeofExpr ()
{
      return NULL;
}

CmmNoexceptExpr * CmmBasic::conv_CmmNoexceptExpr ()
{
      return NULL;
}

CmmNoexceptExpr * CmmBasic::toNoexceptExpr ()
{
      return NULL;
}

CmmNewExpr * CmmBasic::conv_CmmNewExpr ()
{
      return NULL;
}

CmmNewExpr * CmmBasic::toNewExpr ()
{
      return NULL;
}

CmmNewTypeId * CmmBasic::conv_CmmNewTypeId ()
{
      return NULL;
}

CmmNewTypeId * CmmBasic::toNewTypeId ()
{
      return NULL;
}

CmmNewArrayLimit * CmmBasic::conv_CmmNewArrayLimit ()
{
      return NULL;
}

CmmNewArrayLimit * CmmBasic::toNewArrayLimit ()
{
      return NULL;
}

CmmDeleteExpr * CmmBasic::conv_CmmDeleteExpr ()
{
      return NULL;
}

CmmDeleteExpr * CmmBasic::toDeleteExpr ()
{
      return NULL;
}

CmmEmptyStat * CmmBasic::conv_CmmEmptyStat ()
{
      return NULL;
}

CmmEmptyStat * CmmBasic::toEmptyStat ()
{
      return NULL;
}

CmmCompoundStat * CmmBasic::conv_CmmCompoundStat ()
{
      return NULL;
}

CmmCompoundStat * CmmBasic::toCompoundStat ()
{
      return NULL;
}

CmmIfStat * CmmBasic::conv_CmmIfStat ()
{
      return NULL;
}

CmmIfStat * CmmBasic::toIfStat ()
{
      return NULL;
}

CmmWhileStat * CmmBasic::conv_CmmWhileStat ()
{
      return NULL;
}

CmmWhileStat * CmmBasic::toWhileStat ()
{
      return NULL;
}

CmmDoStat * CmmBasic::conv_CmmDoStat ()
{
      return NULL;
}

CmmDoStat * CmmBasic::toDoStat ()
{
      return NULL;
}

CmmForStat * CmmBasic::conv_CmmForStat ()
{
      return NULL;
}

CmmForStat * CmmBasic::toForStat ()
{
      return NULL;
}

CmmSwitchStat * CmmBasic::conv_CmmSwitchStat ()
{
      return NULL;
}

CmmSwitchStat * CmmBasic::toSwitchStat ()
{
      return NULL;
}

CmmCaseStat * CmmBasic::conv_CmmCaseStat ()
{
      return NULL;
}

CmmCaseStat * CmmBasic::toCaseStat ()
{
      return NULL;
}

CmmDefaultStat * CmmBasic::conv_CmmDefaultStat ()
{
      return NULL;
}

CmmDefaultStat * CmmBasic::toDefaultStat ()
{
      return NULL;
}

CmmBreakStat * CmmBasic::conv_CmmBreakStat ()
{
      return NULL;
}

CmmBreakStat * CmmBasic::toBreakStat ()
{
      return NULL;
}

CmmContinueStat * CmmBasic::conv_CmmContinueStat ()
{
      return NULL;
}

CmmContinueStat * CmmBasic::toContinueStat ()
{
      return NULL;
}

CmmReturnStat * CmmBasic::conv_CmmReturnStat ()
{
      return NULL;
}

CmmReturnStat * CmmBasic::toReturnStat ()
{
      return NULL;
}

CmmGotoStat * CmmBasic::conv_CmmGotoStat ()
{
      return NULL;
}

CmmGotoStat * CmmBasic::toGotoStat ()
{
      return NULL;
}

CmmSimpleStat * CmmBasic::conv_CmmSimpleStat ()
{
      return NULL;
}

CmmSimpleStat * CmmBasic::toSimpleStat ()
{
      return NULL;
}

CmmLabelStat * CmmBasic::conv_CmmLabelStat ()
{
      return NULL;
}

CmmLabelStat * CmmBasic::toLabelStat ()
{
      return NULL;
}

CmmDeclSpec * CmmBasic::conv_CmmDeclSpec ()
{
      return NULL;
}

CmmDeclSpec * CmmBasic::toDeclSpec ()
{
      return NULL;
}

CmmConstSpecifier * CmmBasic::conv_CmmConstSpecifier ()
{
      return NULL;
}

CmmConstSpecifier * CmmBasic::toConstSpecifier ()
{
      return NULL;
}

CmmVolatileSpecifier * CmmBasic::conv_CmmVolatileSpecifier ()
{
      return NULL;
}

CmmVolatileSpecifier * CmmBasic::toVolatileSpecifier ()
{
      return NULL;
}

CmmSimpleType * CmmBasic::conv_CmmSimpleType ()
{
      return NULL;
}

CmmSimpleType * CmmBasic::toSimpleType ()
{
      return NULL;
}

CmmTypename * CmmBasic::conv_CmmTypename ()
{
      return NULL;
}

CmmTypename * CmmBasic::toTypename ()
{
      return NULL;
}

CmmPointerDeclarator * CmmBasic::conv_CmmPointerDeclarator ()
{
      return NULL;
}

CmmPointerDeclarator * CmmBasic::toPointerDeclarator ()
{
      return NULL;
}

CmmReferenceDeclarator * CmmBasic::conv_CmmReferenceDeclarator ()
{
      return NULL;
}

CmmReferenceDeclarator * CmmBasic::toReferenceDeclarator ()
{
      return NULL;
}

CmmCvSpecifier * CmmBasic::conv_CmmCvSpecifier ()
{
      return NULL;
}

CmmCvSpecifier * CmmBasic::toCvSpecifier ()
{
      return NULL;
}

CmmBasicDeclarator * CmmBasic::conv_CmmBasicDeclarator ()
{
      return NULL;
}

CmmBasicDeclarator * CmmBasic::toBasicDeclarator ()
{
      return NULL;
}

CmmEmptyDeclarator * CmmBasic::conv_CmmEmptyDeclarator ()
{
      return NULL;
}

CmmEmptyDeclarator * CmmBasic::toEmptyDeclarator ()
{
      return NULL;
}

CmmNestedDeclarator * CmmBasic::conv_CmmNestedDeclarator ()
{
      return NULL;
}

CmmNestedDeclarator * CmmBasic::toNestedDeclarator ()
{
      return NULL;
}

CmmArrayDeclarator * CmmBasic::conv_CmmArrayDeclarator ()
{
      return NULL;
}

CmmArrayDeclarator * CmmBasic::toArrayDeclarator ()
{
      return NULL;
}

CmmConstructorDeclarator * CmmBasic::conv_CmmConstructorDeclarator ()
{
      return NULL;
}

CmmConstructorDeclarator * CmmBasic::toConstructorDeclarator ()
{
      return NULL;
}

CmmPtrSpecifier * CmmBasic::conv_CmmPtrSpecifier ()
{
      return NULL;
}

CmmPtrSpecifier * CmmBasic::toPtrSpecifier ()
{
      return NULL;
}

CmmPtrSpecifierSect * CmmBasic::conv_CmmPtrSpecifierSect ()
{
      return NULL;
}

CmmPtrSpecifierSect * CmmBasic::toPtrSpecifierSect ()
{
      return NULL;
}

CmmDotsParam * CmmBasic::conv_CmmDotsParam ()
{
      return NULL;
}

CmmDotsParam * CmmBasic::toDotsParam ()
{
      return NULL;
}

CmmTypeid * CmmBasic::conv_CmmTypeid ()
{
      return NULL;
}

CmmTypeid * CmmBasic::toTypeid ()
{
      return NULL;
}

CmmInitializer * CmmBasic::conv_CmmInitializer ()
{
      return NULL;
}

CmmInitializer * CmmBasic::toInitializer ()
{
      return NULL;
}

CmmInitItem * CmmBasic::conv_CmmInitItem ()
{
      return NULL;
}

CmmInitItem * CmmBasic::toInitItem ()
{
      return NULL;
}

CmmInitSimple * CmmBasic::conv_CmmInitSimple ()
{
      return NULL;
}

CmmInitSimple * CmmBasic::toInitSimple ()
{
      return NULL;
}

CmmInitList * CmmBasic::conv_CmmInitList ()
{
      return NULL;
}

CmmInitList * CmmBasic::toInitList ()
{
      return NULL;
}

CmmAttr * CmmBasic::conv_CmmAttr ()
{
      return NULL;
}

CmmAttr * CmmBasic::toAttr ()
{
      return NULL;
}

CmmAttrGroup * CmmBasic::conv_CmmAttrGroup ()
{
      return NULL;
}

CmmAttrGroup * CmmBasic::toAttrGroup ()
{
      return NULL;
}

CmmAttrSect * CmmBasic::conv_CmmAttrSect ()
{
      return NULL;
}

CmmAttrSect * CmmBasic::toAttrSect ()
{
      return NULL;
}

CmmConstructorDecl * CmmBasic::conv_CmmConstructorDecl ()
{
      return NULL;
}

CmmConstructorDecl * CmmBasic::toConstructorDecl ()
{
      return NULL;
}

CmmNamespace * CmmBasic::conv_CmmNamespace ()
{
      return NULL;
}

CmmNamespace * CmmBasic::toNamespace ()
{
      return NULL;
}

CmmUsing * CmmBasic::conv_CmmUsing ()
{
      return NULL;
}

CmmUsing * CmmBasic::toUsing ()
{
      return NULL;
}

CmmExtern * CmmBasic::conv_CmmExtern ()
{
      return NULL;
}

CmmExtern * CmmBasic::toExtern ()
{
      return NULL;
}

CmmTypedef * CmmBasic::conv_CmmTypedef ()
{
      return NULL;
}

CmmTypedef * CmmBasic::toTypedef ()
{
      return NULL;
}

CmmFriend * CmmBasic::conv_CmmFriend ()
{
      return NULL;
}

CmmFriend * CmmBasic::toFriend ()
{
      return NULL;
}

CmmEnum * CmmBasic::conv_CmmEnum ()
{
      return NULL;
}

CmmEnum * CmmBasic::toEnum ()
{
      return NULL;
}

CmmEnumSect * CmmBasic::conv_CmmEnumSect ()
{
      return NULL;
}

CmmEnumSect * CmmBasic::toEnumSect ()
{
      return NULL;
}

CmmEnumItem * CmmBasic::conv_CmmEnumItem ()
{
      return NULL;
}

CmmEnumItem * CmmBasic::toEnumItem ()
{
      return NULL;
}

CmmMemberVisibility * CmmBasic::conv_CmmMemberVisibility ()
{
      return NULL;
}

CmmMemberVisibility * CmmBasic::toMemberVisibility ()
{
      return NULL;
}

CmmBaseSect * CmmBasic::conv_CmmBaseSect ()
{
      return NULL;
}

CmmBaseSect * CmmBasic::toBaseSect ()
{
      return NULL;
}

CmmBaseItem * CmmBasic::conv_CmmBaseItem ()
{
      return NULL;
}

CmmBaseItem * CmmBasic::toBaseItem ()
{
      return NULL;
}

CmmCtorInitializer * CmmBasic::conv_CmmCtorInitializer ()
{
      return NULL;
}

CmmCtorInitializer * CmmBasic::toCtorInitializer ()
{
      return NULL;
}

CmmMemberInitializer * CmmBasic::conv_CmmMemberInitializer ()
{
      return NULL;
}

CmmMemberInitializer * CmmBasic::toMemberInitializer ()
{
      return NULL;
}

CmmConvSpec * CmmBasic::conv_CmmConvSpec ()
{
      return NULL;
}

CmmConvSpec * CmmBasic::toConvSpec ()
{
      return NULL;
}

CmmSpecialFuction * CmmBasic::conv_CmmSpecialFuction ()
{
      return NULL;
}

CmmSpecialFuction * CmmBasic::toSpecialFuction ()
{
      return NULL;
}

CmmTemplate * CmmBasic::conv_CmmTemplate ()
{
      return NULL;
}

CmmTemplate * CmmBasic::toTemplate ()
{
      return NULL;
}

CmmTemplateParamSect * CmmBasic::conv_CmmTemplateParamSect ()
{
      return NULL;
}

CmmTemplateParamSect * CmmBasic::toTemplateParamSect ()
{
      return NULL;
}

CmmTemplateTypeParam * CmmBasic::conv_CmmTemplateTypeParam ()
{
      return NULL;
}

CmmTemplateTypeParam * CmmBasic::toTemplateTypeParam ()
{
      return NULL;
}

CmmTemplateNormalParam * CmmBasic::conv_CmmTemplateNormalParam ()
{
      return NULL;
}

CmmTemplateNormalParam * CmmBasic::toTemplateNormalParam ()
{
      return NULL;
}

CmmTemplateArgSect * CmmBasic::conv_CmmTemplateArgSect ()
{
      return NULL;
}

CmmTemplateArgSect * CmmBasic::toTemplateArgSect ()
{
      return NULL;
}

CmmTemplateArg * CmmBasic::conv_CmmTemplateArg ()
{
      return NULL;
}

CmmTemplateArg * CmmBasic::toTemplateArg ()
{
      return NULL;
}

CmmTryStat * CmmBasic::conv_CmmTryStat ()
{
      return NULL;
}

CmmTryStat * CmmBasic::toTryStat ()
{
      return NULL;
}

CmmHandlerSect * CmmBasic::conv_CmmHandlerSect ()
{
      return NULL;
}

CmmHandlerSect * CmmBasic::toHandlerSect ()
{
      return NULL;
}

CmmHandlerItem * CmmBasic::conv_CmmHandlerItem ()
{
      return NULL;
}

CmmHandlerItem * CmmBasic::toHandlerItem ()
{
      return NULL;
}

CmmThrowExpr * CmmBasic::conv_CmmThrowExpr ()
{
      return NULL;
}

CmmThrowExpr * CmmBasic::toThrowExpr ()
{
      return NULL;
}

CmmExceptionSect * CmmBasic::conv_CmmExceptionSect ()
{
      return NULL;
}

CmmExceptionSect * CmmBasic::toExceptionSect ()
{
      return NULL;
}

CmmExceptionItem * CmmBasic::conv_CmmExceptionItem ()
{
      return NULL;
}

CmmExceptionItem * CmmBasic::toExceptionItem ()
{
      return NULL;
}

CmmCastExpr * CmmBasic::conv_CmmCastExpr ()
{
      return NULL;
}

CmmCastExpr * CmmBasic::toCastExpr ()
{
      return NULL;
}

CmmCommaExpr * CmmBasic::conv_CmmCommaExpr ()
{
      return NULL;
}

CmmCommaExpr * CmmBasic::toCommaExpr ()
{
      return NULL;
}

CmmBasic * CmmBasic::conv_CmmBasic ()
{
      return this;
}

CmmBasic * CmmBasic::toBasic ()
{
      return this;
}

CmmItem::CmmItem () :
   template_decl (NULL),
   template_instance (NULL),
   item_name (""),
   item_type (NULL),
   item_decl (NULL),
   expr_alias (""),
   constructor_flag (false),
   destructor_flag (false),
   type_flag (false),
   move_statement (false),
   skip_code (false),
   move_variable (false),
   alt_assign (""),
   alt_assign_param (""),
   alt_assign_index (0),
   alt_display (""),
   alt_read (""),
   alt_store (""),
   alt_read_json (""),
   alt_write_json (""),
   alt_read_xml (""),
   alt_write_xml (""),
   alt_connect_expr (NULL),
   alt_connect_owner (false),
   alt_connect_from (""),
   alt_connect_signal (""),
   alt_connect_cls (""),
   alt_connect (""),
   extra_assign (false)
{
      kind = itemKind;
}

CmmItem * CmmItem::conv_CmmItem ()
{
      return this;
}

CmmItem * CmmItem::toItem ()
{
      return this;
}

CmmItemSect::CmmItemSect () :
   items ()
{
      kind = itemSect;
}

CmmItemSect * CmmItemSect::conv_CmmItemSect ()
{
      return this;
}

CmmItemSect * CmmItemSect::toItemSect ()
{
      return this;
}

CmmType::CmmType ()
{
      kind = typeKind;
}

CmmType * CmmType::conv_CmmType ()
{
      return this;
}

CmmType * CmmType::toType ()
{
      return this;
}

CmmDecl::CmmDecl () :
   item_qual (""),
   item_context (NULL),
   item_place (NULL),
   item_ink (0),
   item_icon (0),
   last_usage (NULL),
   usage_list (),
   exported (false),
   lldb_info (NULL),
   qt_info (NULL),
   mod_rename ("")
{
      kind = declKind;
}

CmmDecl * CmmDecl::conv_CmmDecl ()
{
      return this;
}

CmmDecl * CmmDecl::toDecl ()
{
      return this;
}

CmmScope::CmmScope () :
   item_list (),
   using_list (),
   registered_list (),
   registered_count (0),
   hidden_scope (false),
   search_only (false),
   independent_scope (false),
   owner_var (NULL),
   owner_expr (NULL),
   owner_arrow (false),
   owner_parenthesis (false),
   owner_cls (NULL)
{
      kind = scopeKind;
}

CmmScope * CmmScope::conv_CmmScope ()
{
      return this;
}

CmmScope * CmmScope::toScope ()
{
      return this;
}

CmmClass::CmmClass () :
   implementation_list (),
   init_list (),
   additional_methods (),
   virtual_methods (),
   constructor_count (0),
   virtual_count (0),
   full_class (NULL),
   needs_ctor_flag (0),
   needs_dtor_flag (0),
   needs_copy_flag (0),
   default_ctor_state (0),
   default_ctor_index (0),
   layout_state (0),
   layout_size (0),
   layout_align (0),
   layout_vptr (0),
   style (CmmClassStyle (0)),
   name (""),
   template_params (NULL),
   attr (NULL),
   base_list (NULL),
   members (NULL)
{
      kind = classDecl;
}

CmmClass * CmmClass::conv_CmmClass ()
{
      return this;
}

CmmClass * CmmClass::toClass ()
{
      return this;
}

CmmSimpleDecl::CmmSimpleDecl () :
   layout_offset (0),
   is_function (false),
   is_constructor (false),
   is_destructor (false),
   is_virtual (false),
   continue_item (false),
   func_spec (NULL),
   func_result (NULL),
   func_params (NULL),
   func_alias (""),
   construction_list (),
   item_origin (NULL),
   item_label (""),
   method_implementation (false),
   outer_class (NULL),
   virtual_method (false),
   virtual_index (0),
   addr (NULL),
   alt_init (""),
   alt_create (""),
   alt_create_place (false),
   alt_create_owner (false),
   alt_setup (""),
   alt_setup_param (""),
   with_decl (NULL),
   no_init (false),
   cont_line (false),
   is_signal (false),
   is_slot (false),
   prop_read (""),
   prop_write (""),
   prop_index (""),
   prop_param (""),
   type_spec (NULL),
   a_pack (false),
   declarator (NULL),
   init (NULL),
   attr (NULL),
   width (NULL),
   continue_block (NULL),
   body (NULL)
{
      kind = simpleDecl;
}

CmmSimpleDecl * CmmSimpleDecl::conv_CmmSimpleDecl ()
{
      return this;
}

CmmSimpleDecl * CmmSimpleDecl::toSimpleDecl ()
{
      return this;
}

CmmDeclarator::CmmDeclarator () :
   inner_declarator (NULL),
   type_from (NULL)
{
      kind = declaratorKind;
}

CmmDeclarator * CmmDeclarator::conv_CmmDeclarator ()
{
      return this;
}

CmmDeclarator * CmmDeclarator::toDeclarator ()
{
      return this;
}

CmmFunctionDeclarator::CmmFunctionDeclarator () :
   all_values (false),
   parameters (NULL),
   a_const (false),
   a_lvalue_this (false),
   a_rvalue_this (false),
   a_override (false),
   a_noexcept (false),
   noexcept_expr (NULL),
   a_override2 (false),
   exception_spec (NULL)
{
      kind = functionDeclarator;
}

CmmFunctionDeclarator * CmmFunctionDeclarator::conv_CmmFunctionDeclarator ()
{
      return this;
}

CmmFunctionDeclarator * CmmFunctionDeclarator::toFunctionDeclarator ()
{
      return this;
}

CmmStat::CmmStat ()
{
      kind = statKind;
}

CmmStat * CmmStat::conv_CmmStat ()
{
      return this;
}

CmmStat * CmmStat::toStat ()
{
      return this;
}

CmmWithStat::CmmWithStat () :
   with_decl (NULL),
   remember_method (NULL),
   inner_expr (NULL),
   body (NULL)
{
      kind = withStat;
}

CmmWithStat * CmmWithStat::conv_CmmWithStat ()
{
      return this;
}

CmmWithStat * CmmWithStat::toWithStat ()
{
      return this;
}

CmmExpr::CmmExpr () :
   item_owner (NULL),
   item_value (NULL),
   prev_param (NULL),
   next_param (NULL),
   param_inx (0),
   imm_value (0),
   used_regs (0),
   reg_count (0),
   reg (0),
   xmm_reg (0),
   on_stack (false),
   is_reg (false),
   is_xmm (false),
   is_imm (false),
   is_mem (false),
   is_lvalue (false),
   reorder (false),
   not_propagated (false),
   allocated_text (false),
   in_postfix (false),
   cpp_state (0),
   cpp_func (NULL),
   cpp_member (false),
   ctor_class (NULL),
   ctor_count (0),
   ctor_index (0)
{
      kind = exprKind;
}

CmmExpr * CmmExpr::conv_CmmExpr ()
{
      return this;
}

CmmExpr * CmmExpr::toExpr ()
{
      return this;
}

CmmName::CmmName ()
{
      kind = nameExpr;
}

CmmName * CmmName::conv_CmmName ()
{
      return this;
}

CmmName * CmmName::toName ()
{
      return this;
}

CmmTemplateInstance::CmmTemplateInstance () :
   key (""),
   template_alias (""),
   orig_name (NULL)
{
      kind = templateInstance;
}

CmmTemplateInstance * CmmTemplateInstance::conv_CmmTemplateInstance ()
{
      return this;
}

CmmTemplateInstance * CmmTemplateInstance::toTemplateInstance ()
{
      return this;
}

CmmPostfixExpr::CmmPostfixExpr () :
   left (NULL)
{
      kind = postfixExpr;
}

CmmPostfixExpr * CmmPostfixExpr::conv_CmmPostfixExpr ()
{
      return this;
}

CmmPostfixExpr * CmmPostfixExpr::toPostfixExpr ()
{
      return this;
}

CmmCallExpr::CmmCallExpr () :
   first_param (NULL),
   last_param (NULL),
   param_list (NULL),
   a_brace (false)
{
      kind = callExpr;
}

CmmCallExpr * CmmCallExpr::conv_CmmCallExpr ()
{
      return this;
}

CmmCallExpr * CmmCallExpr::toCallExpr ()
{
      return this;
}

CmmAccessExpr::CmmAccessExpr () :
   field_name (NULL)
{
      kind = accessExpr;
}

CmmAccessExpr * CmmAccessExpr::conv_CmmAccessExpr ()
{
      return this;
}

CmmAccessExpr * CmmAccessExpr::toAccessExpr ()
{
      return this;
}

CmmUnaryExpr::CmmUnaryExpr () :
   param (NULL)
{
      kind = unaryExpr;
}

CmmUnaryExpr * CmmUnaryExpr::conv_CmmUnaryExpr ()
{
      return this;
}

CmmUnaryExpr * CmmUnaryExpr::toUnaryExpr ()
{
      return this;
}

CmmBinaryExpr::CmmBinaryExpr () :
   left (NULL),
   right (NULL)
{
      kind = binaryExpr;
}

CmmBinaryExpr * CmmBinaryExpr::conv_CmmBinaryExpr ()
{
      return this;
}

CmmBinaryExpr * CmmBinaryExpr::toBinaryExpr ()
{
      return this;
}

CmmArtificialStat::CmmArtificialStat ()
{
}

CmmArtificialStat * CmmArtificialStat::conv_CmmArtificialStat ()
{
      return this;
}

CmmArtificialStat * CmmArtificialStat::toArtificialStat ()
{
      return this;
}

CmmWordStat::CmmWordStat () :
   text ("")
{
      kind = wordStat;
}

CmmWordStat * CmmWordStat::conv_CmmWordStat ()
{
      return this;
}

CmmWordStat * CmmWordStat::toWordStat ()
{
      return this;
}

CmmTextStat::CmmTextStat () :
   text ("")
{
      kind = textStat;
}

CmmTextStat * CmmTextStat::conv_CmmTextStat ()
{
      return this;
}

CmmTextStat * CmmTextStat::toTextStat ()
{
      return this;
}

CmmEolStat::CmmEolStat ()
{
      kind = eolStat;
}

CmmEolStat * CmmEolStat::conv_CmmEolStat ()
{
      return this;
}

CmmEolStat * CmmEolStat::toEolStat ()
{
      return this;
}

CmmIndentStat::CmmIndentStat ()
{
      kind = indentStat;
}

CmmIndentStat * CmmIndentStat::conv_CmmIndentStat ()
{
      return this;
}

CmmIndentStat * CmmIndentStat::toIndentStat ()
{
      return this;
}

CmmUnindentStat::CmmUnindentStat ()
{
      kind = unindentStat;
}

CmmUnindentStat * CmmUnindentStat::conv_CmmUnindentStat ()
{
      return this;
}

CmmUnindentStat * CmmUnindentStat::toUnindentStat ()
{
      return this;
}

CmmNewLineStat::CmmNewLineStat ()
{
      kind = newLineStat;
}

CmmNewLineStat * CmmNewLineStat::conv_CmmNewLineStat ()
{
      return this;
}

CmmNewLineStat * CmmNewLineStat::toNewLineStat ()
{
      return this;
}

CmmEmplyLineStat::CmmEmplyLineStat ()
{
      kind = emptyLineStat;
}

CmmEmplyLineStat * CmmEmplyLineStat::conv_CmmEmplyLineStat ()
{
      return this;
}

CmmEmplyLineStat * CmmEmplyLineStat::toEmplyLineStat ()
{
      return this;
}

CmmAssignmentExpr::CmmAssignmentExpr () :
   middle (NULL)
{
      kind = assignmentExpr;
}

CmmAssignmentExpr * CmmAssignmentExpr::conv_CmmAssignmentExpr ()
{
      return this;
}

CmmAssignmentExpr * CmmAssignmentExpr::toAssignmentExpr ()
{
      return this;
}

CmmTemplateParam::CmmTemplateParam ()
{
      kind = templateParam;
}

CmmTemplateParam * CmmTemplateParam::conv_CmmTemplateParam ()
{
      return this;
}

CmmTemplateParam * CmmTemplateParam::toTemplateParam ()
{
      return this;
}

CmmSimpleName::CmmSimpleName () :
   id ("")
{
      kind = simpleName;
}

CmmSimpleName * CmmSimpleName::conv_CmmSimpleName ()
{
      return this;
}

CmmSimpleName * CmmSimpleName::toSimpleName ()
{
      return this;
}

CmmGlobalName::CmmGlobalName () :
   inner_name (NULL)
{
      kind = globalName;
}

CmmGlobalName * CmmGlobalName::conv_CmmGlobalName ()
{
      return this;
}

CmmGlobalName * CmmGlobalName::toGlobalName ()
{
      return this;
}

CmmDestructorName::CmmDestructorName () :
   inner_name (NULL)
{
      kind = destructorName;
}

CmmDestructorName * CmmDestructorName::conv_CmmDestructorName ()
{
      return this;
}

CmmDestructorName * CmmDestructorName::toDestructorName ()
{
      return this;
}

CmmCompoundName::CmmCompoundName () :
   left (NULL),
   right (NULL)
{
      kind = compoundName;
}

CmmCompoundName * CmmCompoundName::conv_CmmCompoundName ()
{
      return this;
}

CmmCompoundName * CmmCompoundName::toCompoundName ()
{
      return this;
}

CmmTemplateName::CmmTemplateName () :
   left (NULL),
   template_args (NULL)
{
      kind = templateName;
}

CmmTemplateName * CmmTemplateName::conv_CmmTemplateName ()
{
      return this;
}

CmmTemplateName * CmmTemplateName::toTemplateName ()
{
      return this;
}

CmmIntValue::CmmIntValue () :
   value ("")
{
      kind = intValue;
}

CmmIntValue * CmmIntValue::conv_CmmIntValue ()
{
      return this;
}

CmmIntValue * CmmIntValue::toIntValue ()
{
      return this;
}

CmmRealValue::CmmRealValue () :
   value ("")
{
      kind = realValue;
}

CmmRealValue * CmmRealValue::conv_CmmRealValue ()
{
      return this;
}

CmmRealValue * CmmRealValue::toRealValue ()
{
      return this;
}

CmmCharValue::CmmCharValue () :
   value ("")
{
      kind = charValue;
}

CmmCharValue * CmmCharValue::conv_CmmCharValue ()
{
      return this;
}

CmmCharValue * CmmCharValue::toCharValue ()
{
      return this;
}

CmmStringValue::CmmStringValue () :
   value (""),
   cont (NULL)
{
      kind = stringValue;
}

CmmStringValue * CmmStringValue::conv_CmmStringValue ()
{
      return this;
}

CmmStringValue * CmmStringValue::toStringValue ()
{
      return this;
}

CmmStringCont::CmmStringCont () :
   items ()
{
      kind = stringCont;
}

CmmStringCont * CmmStringCont::conv_CmmStringCont ()
{
      return this;
}

CmmStringCont * CmmStringCont::toStringCont ()
{
      return this;
}

CmmStringItem::CmmStringItem () :
   value ("")
{
      kind = stringItem;
}

CmmStringItem * CmmStringItem::conv_CmmStringItem ()
{
      return this;
}

CmmStringItem * CmmStringItem::toStringItem ()
{
      return this;
}

CmmThisExpr::CmmThisExpr ()
{
      kind = thisExpr;
}

CmmThisExpr * CmmThisExpr::conv_CmmThisExpr ()
{
      return this;
}

CmmThisExpr * CmmThisExpr::toThisExpr ()
{
      return this;
}

CmmLambdaExpr::CmmLambdaExpr () :
   by_reference (false),
   body (NULL)
{
      kind = lambdaExpr;
}

CmmLambdaExpr * CmmLambdaExpr::conv_CmmLambdaExpr ()
{
      return this;
}

CmmLambdaExpr * CmmLambdaExpr::toLambdaExpr ()
{
      return this;
}

CmmSubexprExpr::CmmSubexprExpr () :
   param (NULL),
   ptr (NULL)
{
      kind = subexprExpr;
}

CmmSubexprExpr * CmmSubexprExpr::conv_CmmSubexprExpr ()
{
      return this;
}

CmmSubexprExpr * CmmSubexprExpr::toSubexprExpr ()
{
      return this;
}

CmmModernCastExpr::CmmModernCastExpr () :
   cast_kind (CmmModernCastExprCast_kind (0)),
   type (NULL),
   param (NULL)
{
      kind = modernCastExpr;
}

CmmModernCastExpr * CmmModernCastExpr::conv_CmmModernCastExpr ()
{
      return this;
}

CmmModernCastExpr * CmmModernCastExpr::toModernCastExpr ()
{
      return this;
}

CmmTypeidExpr::CmmTypeidExpr () :
   value (NULL)
{
      kind = typeidExpr;
}

CmmTypeidExpr * CmmTypeidExpr::conv_CmmTypeidExpr ()
{
      return this;
}

CmmTypeidExpr * CmmTypeidExpr::toTypeidExpr ()
{
      return this;
}

CmmIndexExpr::CmmIndexExpr () :
   param_list (NULL)
{
      kind = indexExpr;
}

CmmIndexExpr * CmmIndexExpr::conv_CmmIndexExpr ()
{
      return this;
}

CmmIndexExpr * CmmIndexExpr::toIndexExpr ()
{
      return this;
}

CmmGroupExpr::CmmGroupExpr () :
   param_list (NULL)
{
      kind = groupExpr;
}

CmmGroupExpr * CmmGroupExpr::conv_CmmGroupExpr ()
{
      return this;
}

CmmGroupExpr * CmmGroupExpr::toGroupExpr ()
{
      return this;
}

CmmFieldExpr::CmmFieldExpr ()
{
      kind = fieldExpr;
}

CmmFieldExpr * CmmFieldExpr::conv_CmmFieldExpr ()
{
      return this;
}

CmmFieldExpr * CmmFieldExpr::toFieldExpr ()
{
      return this;
}

CmmPtrFieldExpr::CmmPtrFieldExpr ()
{
      kind = ptrFieldExpr;
}

CmmPtrFieldExpr * CmmPtrFieldExpr::conv_CmmPtrFieldExpr ()
{
      return this;
}

CmmPtrFieldExpr * CmmPtrFieldExpr::toPtrFieldExpr ()
{
      return this;
}

CmmPostIncExpr::CmmPostIncExpr ()
{
      kind = postIncExpr;
}

CmmPostIncExpr * CmmPostIncExpr::conv_CmmPostIncExpr ()
{
      return this;
}

CmmPostIncExpr * CmmPostIncExpr::toPostIncExpr ()
{
      return this;
}

CmmPostDecExpr::CmmPostDecExpr ()
{
      kind = postDecExpr;
}

CmmPostDecExpr * CmmPostDecExpr::conv_CmmPostDecExpr ()
{
      return this;
}

CmmPostDecExpr * CmmPostDecExpr::toPostDecExpr ()
{
      return this;
}

CmmIncExpr::CmmIncExpr ()
{
      kind = incExpr;
}

CmmIncExpr * CmmIncExpr::conv_CmmIncExpr ()
{
      return this;
}

CmmIncExpr * CmmIncExpr::toIncExpr ()
{
      return this;
}

CmmDecExpr::CmmDecExpr ()
{
      kind = decExpr;
}

CmmDecExpr * CmmDecExpr::conv_CmmDecExpr ()
{
      return this;
}

CmmDecExpr * CmmDecExpr::toDecExpr ()
{
      return this;
}

CmmDerefExpr::CmmDerefExpr ()
{
      kind = derefExpr;
}

CmmDerefExpr * CmmDerefExpr::conv_CmmDerefExpr ()
{
      return this;
}

CmmDerefExpr * CmmDerefExpr::toDerefExpr ()
{
      return this;
}

CmmAddrExpr::CmmAddrExpr ()
{
      kind = addrExpr;
}

CmmAddrExpr * CmmAddrExpr::conv_CmmAddrExpr ()
{
      return this;
}

CmmAddrExpr * CmmAddrExpr::toAddrExpr ()
{
      return this;
}

CmmPlusExpr::CmmPlusExpr ()
{
      kind = plusExpr;
}

CmmPlusExpr * CmmPlusExpr::conv_CmmPlusExpr ()
{
      return this;
}

CmmPlusExpr * CmmPlusExpr::toPlusExpr ()
{
      return this;
}

CmmMinusExpr::CmmMinusExpr ()
{
      kind = minusExpr;
}

CmmMinusExpr * CmmMinusExpr::conv_CmmMinusExpr ()
{
      return this;
}

CmmMinusExpr * CmmMinusExpr::toMinusExpr ()
{
      return this;
}

CmmBitNotExpr::CmmBitNotExpr ()
{
      kind = bitNotExpr;
}

CmmBitNotExpr * CmmBitNotExpr::conv_CmmBitNotExpr ()
{
      return this;
}

CmmBitNotExpr * CmmBitNotExpr::toBitNotExpr ()
{
      return this;
}

CmmLogNotExpr::CmmLogNotExpr ()
{
      kind = logNotExpr;
}

CmmLogNotExpr * CmmLogNotExpr::conv_CmmLogNotExpr ()
{
      return this;
}

CmmLogNotExpr * CmmLogNotExpr::toLogNotExpr ()
{
      return this;
}

CmmSizeofExpr::CmmSizeofExpr () :
   value (NULL)
{
      kind = sizeofExpr;
}

CmmSizeofExpr * CmmSizeofExpr::conv_CmmSizeofExpr ()
{
      return this;
}

CmmSizeofExpr * CmmSizeofExpr::toSizeofExpr ()
{
      return this;
}

CmmNoexceptExpr::CmmNoexceptExpr ()
{
      kind = noexceptExpr;
}

CmmNoexceptExpr * CmmNoexceptExpr::conv_CmmNoexceptExpr ()
{
      return this;
}

CmmNoexceptExpr * CmmNoexceptExpr::toNoexceptExpr ()
{
      return this;
}

CmmNewExpr::CmmNewExpr () :
   type1 (NULL),
   type2 (NULL),
   init_list (NULL)
{
      kind = newExpr;
}

CmmNewExpr * CmmNewExpr::conv_CmmNewExpr ()
{
      return this;
}

CmmNewExpr * CmmNewExpr::toNewExpr ()
{
      return this;
}

CmmNewTypeId::CmmNewTypeId () :
   type_spec (NULL),
   ptr (NULL),
   items ()
{
      kind = newTypeId;
}

CmmNewTypeId * CmmNewTypeId::conv_CmmNewTypeId ()
{
      return this;
}

CmmNewTypeId * CmmNewTypeId::toNewTypeId ()
{
      return this;
}

CmmNewArrayLimit::CmmNewArrayLimit () :
   value (NULL)
{
      kind = newArrayLimit;
}

CmmNewArrayLimit * CmmNewArrayLimit::conv_CmmNewArrayLimit ()
{
      return this;
}

CmmNewArrayLimit * CmmNewArrayLimit::toNewArrayLimit ()
{
      return this;
}

CmmDeleteExpr::CmmDeleteExpr () :
   a_array (false)
{
      kind = deleteExpr;
}

CmmDeleteExpr * CmmDeleteExpr::conv_CmmDeleteExpr ()
{
      return this;
}

CmmDeleteExpr * CmmDeleteExpr::toDeleteExpr ()
{
      return this;
}

CmmEmptyStat::CmmEmptyStat ()
{
      kind = emptyStat;
}

CmmEmptyStat * CmmEmptyStat::conv_CmmEmptyStat ()
{
      return this;
}

CmmEmptyStat * CmmEmptyStat::toEmptyStat ()
{
      return this;
}

CmmCompoundStat::CmmCompoundStat () :
   body (NULL)
{
      kind = compoundStat;
}

CmmCompoundStat * CmmCompoundStat::conv_CmmCompoundStat ()
{
      return this;
}

CmmCompoundStat * CmmCompoundStat::toCompoundStat ()
{
      return this;
}

CmmIfStat::CmmIfStat () :
   cond (NULL),
   then_stat (NULL),
   else_stat (NULL)
{
      kind = ifStat;
}

CmmIfStat * CmmIfStat::conv_CmmIfStat ()
{
      return this;
}

CmmIfStat * CmmIfStat::toIfStat ()
{
      return this;
}

CmmWhileStat::CmmWhileStat () :
   cond (NULL),
   body (NULL)
{
      kind = whileStat;
}

CmmWhileStat * CmmWhileStat::conv_CmmWhileStat ()
{
      return this;
}

CmmWhileStat * CmmWhileStat::toWhileStat ()
{
      return this;
}

CmmDoStat::CmmDoStat () :
   body (NULL),
   cond_expr (NULL)
{
      kind = doStat;
}

CmmDoStat * CmmDoStat::conv_CmmDoStat ()
{
      return this;
}

CmmDoStat * CmmDoStat::toDoStat ()
{
      return this;
}

CmmForStat::CmmForStat () :
   from_expr (NULL),
   iter_expr (NULL),
   cond_expr (NULL),
   step_expr (NULL),
   body (NULL)
{
      kind = forStat;
}

CmmForStat * CmmForStat::conv_CmmForStat ()
{
      return this;
}

CmmForStat * CmmForStat::toForStat ()
{
      return this;
}

CmmSwitchStat::CmmSwitchStat () :
   cond (NULL),
   body (NULL)
{
      kind = switchStat;
}

CmmSwitchStat * CmmSwitchStat::conv_CmmSwitchStat ()
{
      return this;
}

CmmSwitchStat * CmmSwitchStat::toSwitchStat ()
{
      return this;
}

CmmCaseStat::CmmCaseStat () :
   case_expr (NULL)
{
      kind = caseStat;
}

CmmCaseStat * CmmCaseStat::conv_CmmCaseStat ()
{
      return this;
}

CmmCaseStat * CmmCaseStat::toCaseStat ()
{
      return this;
}

CmmDefaultStat::CmmDefaultStat ()
{
      kind = defaultStat;
}

CmmDefaultStat * CmmDefaultStat::conv_CmmDefaultStat ()
{
      return this;
}

CmmDefaultStat * CmmDefaultStat::toDefaultStat ()
{
      return this;
}

CmmBreakStat::CmmBreakStat ()
{
      kind = breakStat;
}

CmmBreakStat * CmmBreakStat::conv_CmmBreakStat ()
{
      return this;
}

CmmBreakStat * CmmBreakStat::toBreakStat ()
{
      return this;
}

CmmContinueStat::CmmContinueStat ()
{
      kind = continueStat;
}

CmmContinueStat * CmmContinueStat::conv_CmmContinueStat ()
{
      return this;
}

CmmContinueStat * CmmContinueStat::toContinueStat ()
{
      return this;
}

CmmReturnStat::CmmReturnStat () :
   return_expr (NULL),
   return_list (NULL)
{
      kind = returnStat;
}

CmmReturnStat * CmmReturnStat::conv_CmmReturnStat ()
{
      return this;
}

CmmReturnStat * CmmReturnStat::toReturnStat ()
{
      return this;
}

CmmGotoStat::CmmGotoStat () :
   goto_lab ("")
{
      kind = gotoStat;
}

CmmGotoStat * CmmGotoStat::conv_CmmGotoStat ()
{
      return this;
}

CmmGotoStat * CmmGotoStat::toGotoStat ()
{
      return this;
}

CmmSimpleStat::CmmSimpleStat () :
   inner_expr (NULL)
{
      kind = simpleStat;
}

CmmSimpleStat * CmmSimpleStat::conv_CmmSimpleStat ()
{
      return this;
}

CmmSimpleStat * CmmSimpleStat::toSimpleStat ()
{
      return this;
}

CmmLabelStat::CmmLabelStat () :
   inner_expr (NULL)
{
      kind = labelStat;
}

CmmLabelStat * CmmLabelStat::conv_CmmLabelStat ()
{
      return this;
}

CmmLabelStat * CmmLabelStat::toLabelStat ()
{
      return this;
}

CmmDeclSpec::CmmDeclSpec () :
   a_inline (false),
   a_virtual (false),
   a_explicit (false),
   a_constexpr (false),
   a_mutable (false),
   a_static (false),
   a_register (false),
   a_destructor (false),
   type_spec (NULL)
{
      kind = declSpec;
}

CmmDeclSpec * CmmDeclSpec::conv_CmmDeclSpec ()
{
      return this;
}

CmmDeclSpec * CmmDeclSpec::toDeclSpec ()
{
      return this;
}

CmmConstSpecifier::CmmConstSpecifier () :
   type_spec (NULL)
{
      kind = constSpec;
}

CmmConstSpecifier * CmmConstSpecifier::conv_CmmConstSpecifier ()
{
      return this;
}

CmmConstSpecifier * CmmConstSpecifier::toConstSpecifier ()
{
      return this;
}

CmmVolatileSpecifier::CmmVolatileSpecifier () :
   type_spec (NULL)
{
      kind = volatileSpec;
}

CmmVolatileSpecifier * CmmVolatileSpecifier::conv_CmmVolatileSpecifier ()
{
      return this;
}

CmmVolatileSpecifier * CmmVolatileSpecifier::toVolatileSpecifier ()
{
      return this;
}

CmmSimpleType::CmmSimpleType () :
   a_signed (false),
   a_short (false),
   a_long (false),
   a_long_long (false),
   a_char (false),
   a_int (false),
   a_unsigned (false),
   a_long_double (false),
   a_bool (false),
   a_wchar (false),
   a_float (false),
   a_double (false),
   a_void (false)
{
      kind = simpleType;
}

CmmSimpleType * CmmSimpleType::conv_CmmSimpleType ()
{
      return this;
}

CmmSimpleType * CmmSimpleType::toSimpleType ()
{
      return this;
}

CmmTypename::CmmTypename () :
   qual_name (NULL)
{
      kind = typeName;
}

CmmTypename * CmmTypename::conv_CmmTypename ()
{
      return this;
}

CmmTypename * CmmTypename::toTypename ()
{
      return this;
}

CmmPointerDeclarator::CmmPointerDeclarator () :
   cv_spec (NULL)
{
      kind = pointerDeclarator;
}

CmmPointerDeclarator * CmmPointerDeclarator::conv_CmmPointerDeclarator ()
{
      return this;
}

CmmPointerDeclarator * CmmPointerDeclarator::toPointerDeclarator ()
{
      return this;
}

CmmReferenceDeclarator::CmmReferenceDeclarator () :
   a_rvalue (false),
   a_rrvalue (false),
   cv_spec (NULL)
{
      kind = referenceDeclarator;
}

CmmReferenceDeclarator * CmmReferenceDeclarator::conv_CmmReferenceDeclarator ()
{
      return this;
}

CmmReferenceDeclarator * CmmReferenceDeclarator::toReferenceDeclarator ()
{
      return this;
}

CmmCvSpecifier::CmmCvSpecifier () :
   cv_const (false),
   cv_volatile (false)
{
      kind = cvSpecifier;
}

CmmCvSpecifier * CmmCvSpecifier::conv_CmmCvSpecifier ()
{
      return this;
}

CmmCvSpecifier * CmmCvSpecifier::toCvSpecifier ()
{
      return this;
}

CmmBasicDeclarator::CmmBasicDeclarator () :
   qual_name (NULL),
   member_pointer (false),
   cv_spec (NULL)
{
      kind = basicDeclarator;
}

CmmBasicDeclarator * CmmBasicDeclarator::conv_CmmBasicDeclarator ()
{
      return this;
}

CmmBasicDeclarator * CmmBasicDeclarator::toBasicDeclarator ()
{
      return this;
}

CmmEmptyDeclarator::CmmEmptyDeclarator ()
{
      kind = emptyDeclarator;
}

CmmEmptyDeclarator * CmmEmptyDeclarator::conv_CmmEmptyDeclarator ()
{
      return this;
}

CmmEmptyDeclarator * CmmEmptyDeclarator::toEmptyDeclarator ()
{
      return this;
}

CmmNestedDeclarator::CmmNestedDeclarator ()
{
      kind = nestedDeclarator;
}

CmmNestedDeclarator * CmmNestedDeclarator::conv_CmmNestedDeclarator ()
{
      return this;
}

CmmNestedDeclarator * CmmNestedDeclarator::toNestedDeclarator ()
{
      return this;
}

CmmArrayDeclarator::CmmArrayDeclarator () :
   lim (NULL)
{
      kind = arrayDeclarator;
}

CmmArrayDeclarator * CmmArrayDeclarator::conv_CmmArrayDeclarator ()
{
      return this;
}

CmmArrayDeclarator * CmmArrayDeclarator::toArrayDeclarator ()
{
      return this;
}

CmmConstructorDeclarator::CmmConstructorDeclarator () :
   parameters (NULL),
   a_const (false),
   a_noexcept (false),
   noexcept_expr (NULL),
   exception_spec (NULL)
{
      kind = constructorDeclarator;
}

CmmConstructorDeclarator * CmmConstructorDeclarator::conv_CmmConstructorDeclarator ()
{
      return this;
}

CmmConstructorDeclarator * CmmConstructorDeclarator::toConstructorDeclarator ()
{
      return this;
}

CmmPtrSpecifier::CmmPtrSpecifier () :
   ref_sprc (false),
   cv_spec (NULL)
{
      kind = ptrSpecifier;
}

CmmPtrSpecifier * CmmPtrSpecifier::conv_CmmPtrSpecifier ()
{
      return this;
}

CmmPtrSpecifier * CmmPtrSpecifier::toPtrSpecifier ()
{
      return this;
}

CmmPtrSpecifierSect::CmmPtrSpecifierSect () :
   items ()
{
      kind = ptrSpecifierSect;
}

CmmPtrSpecifierSect * CmmPtrSpecifierSect::conv_CmmPtrSpecifierSect ()
{
      return this;
}

CmmPtrSpecifierSect * CmmPtrSpecifierSect::toPtrSpecifierSect ()
{
      return this;
}

CmmDotsParam::CmmDotsParam ()
{
      kind = dotsParam;
}

CmmDotsParam * CmmDotsParam::conv_CmmDotsParam ()
{
      return this;
}

CmmDotsParam * CmmDotsParam::toDotsParam ()
{
      return this;
}

CmmTypeid::CmmTypeid () :
   type_spec (NULL),
   declarator (NULL)
{
}

CmmTypeid * CmmTypeid::conv_CmmTypeid ()
{
      return this;
}

CmmTypeid * CmmTypeid::toTypeid ()
{
      return this;
}

CmmInitializer::CmmInitializer () :
   a_default (false),
   a_delete (false),
   value (NULL)
{
      kind = initializerKind;
}

CmmInitializer * CmmInitializer::conv_CmmInitializer ()
{
      return this;
}

CmmInitializer * CmmInitializer::toInitializer ()
{
      return this;
}

CmmInitItem::CmmInitItem ()
{
}

CmmInitItem * CmmInitItem::conv_CmmInitItem ()
{
      return this;
}

CmmInitItem * CmmInitItem::toInitItem ()
{
      return this;
}

CmmInitSimple::CmmInitSimple () :
   inner_expr (NULL)
{
      kind = initSimple;
}

CmmInitSimple * CmmInitSimple::conv_CmmInitSimple ()
{
      return this;
}

CmmInitSimple * CmmInitSimple::toInitSimple ()
{
      return this;
}

CmmInitList::CmmInitList () :
   items ()
{
      kind = initList;
}

CmmInitList * CmmInitList::conv_CmmInitList ()
{
      return this;
}

CmmInitList * CmmInitList::toInitList ()
{
      return this;
}

CmmAttr::CmmAttr () :
   attr_expr (NULL)
{
      kind = attrKind;
}

CmmAttr * CmmAttr::conv_CmmAttr ()
{
      return this;
}

CmmAttr * CmmAttr::toAttr ()
{
      return this;
}

CmmAttrGroup::CmmAttrGroup () :
   items ()
{
      kind = attrGroup;
}

CmmAttrGroup * CmmAttrGroup::conv_CmmAttrGroup ()
{
      return this;
}

CmmAttrGroup * CmmAttrGroup::toAttrGroup ()
{
      return this;
}

CmmAttrSect::CmmAttrSect () :
   items ()
{
      kind = attrSect;
}

CmmAttrSect * CmmAttrSect::conv_CmmAttrSect ()
{
      return this;
}

CmmAttrSect * CmmAttrSect::toAttrSect ()
{
      return this;
}

CmmConstructorDecl::CmmConstructorDecl () :
   ctor_init (NULL),
   a_assign (false),
   pure_value (""),
   a_pure (false),
   a_delete (false),
   a_default (false)
{
      kind = constructorDecl;
}

CmmConstructorDecl * CmmConstructorDecl::conv_CmmConstructorDecl ()
{
      return this;
}

CmmConstructorDecl * CmmConstructorDecl::toConstructorDecl ()
{
      return this;
}

CmmNamespace::CmmNamespace () :
   name (""),
   attr (NULL),
   members (NULL)
{
      kind = namespaceDecl;
}

CmmNamespace * CmmNamespace::conv_CmmNamespace ()
{
      return this;
}

CmmNamespace * CmmNamespace::toNamespace ()
{
      return this;
}

CmmUsing::CmmUsing () :
   a_namespace (false),
   qual_name (NULL),
   alias_type (NULL)
{
      kind = usingDecl;
}

CmmUsing * CmmUsing::conv_CmmUsing ()
{
      return this;
}

CmmUsing * CmmUsing::toUsing ()
{
      return this;
}

CmmExtern::CmmExtern () :
   language (""),
   members (NULL),
   inner_declaration (NULL)
{
      kind = externDecl;
}

CmmExtern * CmmExtern::conv_CmmExtern ()
{
      return this;
}

CmmExtern * CmmExtern::toExtern ()
{
      return this;
}

CmmTypedef::CmmTypedef () :
   type_spec (NULL),
   declarator (NULL)
{
      kind = typedefDecl;
}

CmmTypedef * CmmTypedef::conv_CmmTypedef ()
{
      return this;
}

CmmTypedef * CmmTypedef::toTypedef ()
{
      return this;
}

CmmFriend::CmmFriend () :
   inner_declaration (NULL)
{
      kind = friendDecl;
}

CmmFriend * CmmFriend::conv_CmmFriend ()
{
      return this;
}

CmmFriend * CmmFriend::toFriend ()
{
      return this;
}

CmmEnum::CmmEnum () :
   a_scoped (false),
   name (""),
   base_type (NULL),
   enum_items (NULL)
{
      kind = enumDecl;
}

CmmEnum * CmmEnum::conv_CmmEnum ()
{
      return this;
}

CmmEnum * CmmEnum::toEnum ()
{
      return this;
}

CmmEnumSect::CmmEnumSect () :
   items ()
{
      kind = enumSect;
}

CmmEnumSect * CmmEnumSect::conv_CmmEnumSect ()
{
      return this;
}

CmmEnumSect * CmmEnumSect::toEnumSect ()
{
      return this;
}

CmmEnumItem::CmmEnumItem () :
   name (""),
   init_value (NULL)
{
      kind = enumItem;
}

CmmEnumItem * CmmEnumItem::conv_CmmEnumItem ()
{
      return this;
}

CmmEnumItem * CmmEnumItem::toEnumItem ()
{
      return this;
}

CmmMemberVisibility::CmmMemberVisibility () :
   access (CmmMemberVisibilityAccess (0))
{
      kind = visibilityKind;
}

CmmMemberVisibility * CmmMemberVisibility::conv_CmmMemberVisibility ()
{
      return this;
}

CmmMemberVisibility * CmmMemberVisibility::toMemberVisibility ()
{
      return this;
}

CmmBaseSect::CmmBaseSect () :
   items ()
{
      kind = baseSect;
}

CmmBaseSect * CmmBaseSect::conv_CmmBaseSect ()
{
      return this;
}

CmmBaseSect * CmmBaseSect::toBaseSect ()
{
      return this;
}

CmmBaseItem::CmmBaseItem () :
   a_virtual (false),
   access (CmmBaseItemAccess (0)),
   from_cls (NULL)
{
      kind = baseItem;
}

CmmBaseItem * CmmBaseItem::conv_CmmBaseItem ()
{
      return this;
}

CmmBaseItem * CmmBaseItem::toBaseItem ()
{
      return this;
}

CmmCtorInitializer::CmmCtorInitializer () :
   items ()
{
      kind = ctorInitializer;
}

CmmCtorInitializer * CmmCtorInitializer::conv_CmmCtorInitializer ()
{
      return this;
}

CmmCtorInitializer * CmmCtorInitializer::toCtorInitializer ()
{
      return this;
}

CmmMemberInitializer::CmmMemberInitializer () :
   simp_name (NULL),
   targs (NULL),
   a_brace (false),
   params (NULL)
{
      kind = memberInitializer;
}

CmmMemberInitializer * CmmMemberInitializer::conv_CmmMemberInitializer ()
{
      return this;
}

CmmMemberInitializer * CmmMemberInitializer::toMemberInitializer ()
{
      return this;
}

CmmConvSpec::CmmConvSpec () :
   type_spec (NULL),
   ptr_spec (NULL)
{
      kind = convSpec;
}

CmmConvSpec * CmmConvSpec::conv_CmmConvSpec ()
{
      return this;
}

CmmConvSpec * CmmConvSpec::toConvSpec ()
{
      return this;
}

CmmSpecialFuction::CmmSpecialFuction () :
   conv (NULL),
   spec_new (false),
   spec_new_array (false),
   spec_delete (false),
   spec_delete_array (false),
   spec_add (false),
   spec_sub (false),
   spec_mul (false),
   spec_div (false),
   spec_mod (false),
   spec_xor (false),
   spec_and (false),
   spec_or (false),
   spec_not (false),
   spec_log_not (false),
   spec_assign (false),
   spec_lt (false),
   spec_gt (false),
   spec_add_assign (false),
   spec_sub_assign (false),
   spec_mul_assign (false),
   spec_div_assign (false),
   spec_mod_assign (false),
   spec_xor_assign (false),
   spec_and_assign (false),
   spec_or_assign (false),
   spec_shl (false),
   spec_shr (false),
   spec_shl_assign (false),
   spec_shr_assign (false),
   spec_eq (false),
   spec_ne (false),
   spec_le (false),
   spec_ge (false),
   spec_log_and (false),
   spec_log_or (false),
   spec_inc (false),
   spec_dec (false),
   spec_comma (false),
   spec_member_deref (false),
   spec_deref (false),
   spec_call (false),
   spec_index (false)
{
      kind = specialName;
}

CmmSpecialFuction * CmmSpecialFuction::conv_CmmSpecialFuction ()
{
      return this;
}

CmmSpecialFuction * CmmSpecialFuction::toSpecialFuction ()
{
      return this;
}

CmmTemplate::CmmTemplate () :
   params (NULL),
   inner_declaration (NULL)
{
      kind = templateDecl;
}

CmmTemplate * CmmTemplate::conv_CmmTemplate ()
{
      return this;
}

CmmTemplate * CmmTemplate::toTemplate ()
{
      return this;
}

CmmTemplateParamSect::CmmTemplateParamSect () :
   items ()
{
      kind = templateParamSect;
}

CmmTemplateParamSect * CmmTemplateParamSect::conv_CmmTemplateParamSect ()
{
      return this;
}

CmmTemplateParamSect * CmmTemplateParamSect::toTemplateParamSect ()
{
      return this;
}

CmmTemplateTypeParam::CmmTemplateTypeParam () :
   params (NULL),
   a_class (false),
   a_typename (false),
   a_variadic (false),
   simp_name (NULL),
   default_type (NULL)
{
      kind = templateTypeParam;
}

CmmTemplateTypeParam * CmmTemplateTypeParam::conv_CmmTemplateTypeParam ()
{
      return this;
}

CmmTemplateTypeParam * CmmTemplateTypeParam::toTemplateTypeParam ()
{
      return this;
}

CmmTemplateNormalParam::CmmTemplateNormalParam () :
   type_spec (NULL),
   declarator (NULL),
   init (NULL)
{
      kind = templateNormalParam;
}

CmmTemplateNormalParam * CmmTemplateNormalParam::conv_CmmTemplateNormalParam ()
{
      return this;
}

CmmTemplateNormalParam * CmmTemplateNormalParam::toTemplateNormalParam ()
{
      return this;
}

CmmTemplateArgSect::CmmTemplateArgSect () :
   items ()
{
      kind = templateArgSect;
}

CmmTemplateArgSect * CmmTemplateArgSect::conv_CmmTemplateArgSect ()
{
      return this;
}

CmmTemplateArgSect * CmmTemplateArgSect::toTemplateArgSect ()
{
      return this;
}

CmmTemplateArg::CmmTemplateArg () :
   value (NULL)
{
      kind = templateArg;
}

CmmTemplateArg * CmmTemplateArg::conv_CmmTemplateArg ()
{
      return this;
}

CmmTemplateArg * CmmTemplateArg::toTemplateArg ()
{
      return this;
}

CmmTryStat::CmmTryStat () :
   body (NULL),
   handlers (NULL)
{
      kind = tryStat;
}

CmmTryStat * CmmTryStat::conv_CmmTryStat ()
{
      return this;
}

CmmTryStat * CmmTryStat::toTryStat ()
{
      return this;
}

CmmHandlerSect::CmmHandlerSect () :
   items ()
{
      kind = handlerSect;
}

CmmHandlerSect * CmmHandlerSect::conv_CmmHandlerSect ()
{
      return this;
}

CmmHandlerSect * CmmHandlerSect::toHandlerSect ()
{
      return this;
}

CmmHandlerItem::CmmHandlerItem () :
   type_spec (NULL),
   declarator (NULL),
   dots (false),
   body (NULL)
{
      kind = handlerItem;
}

CmmHandlerItem * CmmHandlerItem::conv_CmmHandlerItem ()
{
      return this;
}

CmmHandlerItem * CmmHandlerItem::toHandlerItem ()
{
      return this;
}

CmmThrowExpr::CmmThrowExpr () :
   inner_expr (NULL)
{
      kind = throwExpr;
}

CmmThrowExpr * CmmThrowExpr::conv_CmmThrowExpr ()
{
      return this;
}

CmmThrowExpr * CmmThrowExpr::toThrowExpr ()
{
      return this;
}

CmmExceptionSect::CmmExceptionSect () :
   items ()
{
      kind = exceptionSect;
}

CmmExceptionSect * CmmExceptionSect::conv_CmmExceptionSect ()
{
      return this;
}

CmmExceptionSect * CmmExceptionSect::toExceptionSect ()
{
      return this;
}

CmmExceptionItem::CmmExceptionItem () :
   type (NULL)
{
      kind = exceptionItem;
}

CmmExceptionItem * CmmExceptionItem::conv_CmmExceptionItem ()
{
      return this;
}

CmmExceptionItem * CmmExceptionItem::toExceptionItem ()
{
      return this;
}

CmmCastExpr::CmmCastExpr () :
   left (NULL),
   right (NULL)
{
      kind = castExpr;
}

CmmCastExpr * CmmCastExpr::conv_CmmCastExpr ()
{
      return this;
}

CmmCastExpr * CmmCastExpr::toCastExpr ()
{
      return this;
}

CmmCommaExpr::CmmCommaExpr ()
{
}

CmmCommaExpr * CmmCommaExpr::conv_CmmCommaExpr ()
{
      return this;
}

CmmCommaExpr * CmmCommaExpr::toCommaExpr ()
{
      return this;
}

void CmmBasic::properties (PropertyIfc * prop)
{
   prop->add_string ("kind", toCmmBasicKind (this->kind));
   prop->add_int ("src_file", this->src_file);
   prop->add_int ("src_line", this->src_line);
   prop->add_int ("src_col", this->src_col);
}

void CmmBasic::subitems (TreeIfc * tree)
{
}

string CmmBasic::type_name ()
{
   return "CmmBasic";
}

void CmmItem::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_pointer ("template_decl", this->template_decl);
   prop->add_pointer ("template_instance", this->template_instance);
   prop->add_string ("item_name", this->item_name);
   prop->add_pointer ("item_type", this->item_type);
   prop->add_pointer ("item_decl", this->item_decl);
   prop->add_string ("expr_alias", this->expr_alias);
   prop->add_bool ("constructor_flag", this->constructor_flag);
   prop->add_bool ("destructor_flag", this->destructor_flag);
   prop->add_bool ("type_flag", this->type_flag);
   prop->add_bool ("move_statement", this->move_statement);
   prop->add_bool ("skip_code", this->skip_code);
   prop->add_bool ("move_variable", this->move_variable);
   prop->add_string ("alt_assign", this->alt_assign);
   prop->add_string ("alt_assign_param", this->alt_assign_param);
   prop->add_int ("alt_assign_index", this->alt_assign_index);
   prop->add_string ("alt_display", this->alt_display);
   prop->add_string ("alt_read", this->alt_read);
   prop->add_string ("alt_store", this->alt_store);
   prop->add_string ("alt_read_json", this->alt_read_json);
   prop->add_string ("alt_write_json", this->alt_write_json);
   prop->add_string ("alt_read_xml", this->alt_read_xml);
   prop->add_string ("alt_write_xml", this->alt_write_xml);
   prop->add_pointer ("alt_connect_expr", this->alt_connect_expr);
   prop->add_bool ("alt_connect_owner", this->alt_connect_owner);
   prop->add_string ("alt_connect_from", this->alt_connect_from);
   prop->add_string ("alt_connect_signal", this->alt_connect_signal);
   prop->add_string ("alt_connect_cls", this->alt_connect_cls);
   prop->add_string ("alt_connect", this->alt_connect);
   prop->add_bool ("extra_assign", this->extra_assign);
}

void CmmItem::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
}

string CmmItem::type_name ()
{
   return "CmmItem";
}

void CmmItemSect::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
}

void CmmItemSect::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   for (CmmItem * subitem = first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string CmmItemSect::type_name ()
{
   return "CmmItemSect";
}

void CmmType::properties (PropertyIfc * prop)
{
   CmmItem::properties (prop);
}

void CmmType::subitems (TreeIfc * tree)
{
   CmmItem::subitems (tree);
}

string CmmType::type_name ()
{
   return "CmmType";
}

void CmmDecl::properties (PropertyIfc * prop)
{
   CmmType::properties (prop);
   prop->add_string ("item_qual", this->item_qual);
   prop->add_pointer ("item_context", this->item_context);
   prop->add_pointer ("item_place", this->item_place);
   prop->add_int ("item_ink", this->item_ink);
   prop->add_int ("item_icon", this->item_icon);
   prop->add_pointer ("last_usage", this->last_usage);
   prop->add_unknown ("usage_list");
   prop->add_bool ("exported", this->exported);
   prop->add_unknown ("lldb_info");
   prop->add_unknown ("qt_info");
   prop->add_string ("mod_rename", this->mod_rename);
}

void CmmDecl::subitems (TreeIfc * tree)
{
   CmmType::subitems (tree);
}

string CmmDecl::type_name ()
{
   return "CmmDecl";
}

void CmmScope::properties (PropertyIfc * prop)
{
   CmmDecl::properties (prop);
   prop->add_unknown ("item_list");
   prop->add_unknown ("using_list");
   prop->add_unknown ("registered_list");
   prop->add_int ("registered_count", this->registered_count);
   prop->add_bool ("hidden_scope", this->hidden_scope);
   prop->add_bool ("search_only", this->search_only);
   prop->add_bool ("independent_scope", this->independent_scope);
   prop->add_pointer ("owner_var", this->owner_var);
   prop->add_pointer ("owner_expr", this->owner_expr);
   prop->add_bool ("owner_arrow", this->owner_arrow);
   prop->add_bool ("owner_parenthesis", this->owner_parenthesis);
   prop->add_pointer ("owner_cls", this->owner_cls);
}

void CmmScope::subitems (TreeIfc * tree)
{
   CmmDecl::subitems (tree);
}

string CmmScope::type_name ()
{
   return "CmmScope";
}

void CmmClass::properties (PropertyIfc * prop)
{
   CmmScope::properties (prop);
   prop->add_unknown ("implementation_list");
   prop->add_unknown ("init_list");
   prop->add_unknown ("additional_methods");
   prop->add_unknown ("virtual_methods");
   prop->add_int ("constructor_count", this->constructor_count);
   prop->add_int ("virtual_count", this->virtual_count);
   prop->add_pointer ("full_class", this->full_class);
   prop->add_int ("needs_ctor_flag", this->needs_ctor_flag);
   prop->add_int ("needs_dtor_flag", this->needs_dtor_flag);
   prop->add_int ("needs_copy_flag", this->needs_copy_flag);
   prop->add_int ("default_ctor_state", this->default_ctor_state);
   prop->add_int ("default_ctor_index", this->default_ctor_index);
   prop->add_int ("layout_state", this->layout_state);
   prop->add_long_long ("layout_size", this->layout_size);
   prop->add_long_long ("layout_align", this->layout_align);
   prop->add_long_long ("layout_vptr", this->layout_vptr);
   prop->add_string ("style", toCmmClassStyle (this->style));
   prop->add_string ("name", this->name);
   prop->add_pointer ("template_params", this->template_params);
   prop->add_pointer ("attr", this->attr);
   prop->add_pointer ("base_list", this->base_list);
   prop->add_pointer ("members", this->members);
}

void CmmClass::subitems (TreeIfc * tree)
{
   CmmScope::subitems (tree);
   if (template_params != nullptr)
      tree->add ("template_params", template_params);
   if (attr != nullptr)
      tree->add ("attr", attr);
   if (base_list != nullptr)
      tree->add ("base_list", base_list);
   if (members != nullptr)
      tree->add ("members", members);
}

string CmmClass::type_name ()
{
   return "CmmClass";
}

void CmmSimpleDecl::properties (PropertyIfc * prop)
{
   CmmScope::properties (prop);
   prop->add_long_long ("layout_offset", this->layout_offset);
   prop->add_bool ("is_function", this->is_function);
   prop->add_bool ("is_constructor", this->is_constructor);
   prop->add_bool ("is_destructor", this->is_destructor);
   prop->add_bool ("is_virtual", this->is_virtual);
   prop->add_bool ("continue_item", this->continue_item);
   prop->add_pointer ("func_spec", this->func_spec);
   prop->add_pointer ("func_result", this->func_result);
   prop->add_pointer ("func_params", this->func_params);
   prop->add_string ("func_alias", this->func_alias);
   prop->add_unknown ("construction_list");
   prop->add_pointer ("item_origin", this->item_origin);
   prop->add_string ("item_label", this->item_label);
   prop->add_bool ("method_implementation", this->method_implementation);
   prop->add_pointer ("outer_class", this->outer_class);
   prop->add_bool ("virtual_method", this->virtual_method);
   prop->add_int ("virtual_index", this->virtual_index);
   prop->add_unknown ("addr");
   prop->add_string ("alt_init", this->alt_init);
   prop->add_string ("alt_create", this->alt_create);
   prop->add_bool ("alt_create_place", this->alt_create_place);
   prop->add_bool ("alt_create_owner", this->alt_create_owner);
   prop->add_string ("alt_setup", this->alt_setup);
   prop->add_string ("alt_setup_param", this->alt_setup_param);
   prop->add_pointer ("with_decl", this->with_decl);
   prop->add_bool ("no_init", this->no_init);
   prop->add_bool ("cont_line", this->cont_line);
   prop->add_bool ("is_signal", this->is_signal);
   prop->add_bool ("is_slot", this->is_slot);
   prop->add_string ("prop_read", this->prop_read);
   prop->add_string ("prop_write", this->prop_write);
   prop->add_string ("prop_index", this->prop_index);
   prop->add_string ("prop_param", this->prop_param);
   prop->add_pointer ("type_spec", this->type_spec);
   prop->add_bool ("a_pack", this->a_pack);
   prop->add_pointer ("declarator", this->declarator);
   prop->add_pointer ("init", this->init);
   prop->add_pointer ("attr", this->attr);
   prop->add_pointer ("width", this->width);
   prop->add_pointer ("continue_block", this->continue_block);
   prop->add_pointer ("body", this->body);
}

void CmmSimpleDecl::subitems (TreeIfc * tree)
{
   CmmScope::subitems (tree);
   if (type_spec != nullptr)
      tree->add ("type_spec", type_spec);
   if (declarator != nullptr)
      tree->add ("declarator", declarator);
   if (init != nullptr)
      tree->add ("init", init);
   if (attr != nullptr)
      tree->add ("attr", attr);
   if (width != nullptr)
      tree->add ("width", width);
   if (continue_block != nullptr)
      tree->add ("continue_block", continue_block);
   if (body != nullptr)
      tree->add ("body", body);
}

string CmmSimpleDecl::type_name ()
{
   return "CmmSimpleDecl";
}

void CmmDeclarator::properties (PropertyIfc * prop)
{
   CmmType::properties (prop);
   prop->add_pointer ("inner_declarator", this->inner_declarator);
   prop->add_pointer ("type_from", this->type_from);
}

void CmmDeclarator::subitems (TreeIfc * tree)
{
   CmmType::subitems (tree);
   if (inner_declarator != nullptr)
      tree->add ("inner_declarator", inner_declarator);
}

string CmmDeclarator::type_name ()
{
   return "CmmDeclarator";
}

void CmmFunctionDeclarator::properties (PropertyIfc * prop)
{
   CmmDeclarator::properties (prop);
   prop->add_bool ("all_values", this->all_values);
   prop->add_pointer ("parameters", this->parameters);
   prop->add_bool ("a_const", this->a_const);
   prop->add_bool ("a_lvalue_this", this->a_lvalue_this);
   prop->add_bool ("a_rvalue_this", this->a_rvalue_this);
   prop->add_bool ("a_override", this->a_override);
   prop->add_bool ("a_noexcept", this->a_noexcept);
   prop->add_pointer ("noexcept_expr", this->noexcept_expr);
   prop->add_bool ("a_override2", this->a_override2);
   prop->add_pointer ("exception_spec", this->exception_spec);
}

void CmmFunctionDeclarator::subitems (TreeIfc * tree)
{
   CmmDeclarator::subitems (tree);
   if (parameters != nullptr)
      tree->add ("parameters", parameters);
   if (noexcept_expr != nullptr)
      tree->add ("noexcept_expr", noexcept_expr);
   if (exception_spec != nullptr)
      tree->add ("exception_spec", exception_spec);
}

string CmmFunctionDeclarator::type_name ()
{
   return "CmmFunctionDeclarator";
}

void CmmStat::properties (PropertyIfc * prop)
{
   CmmItem::properties (prop);
}

void CmmStat::subitems (TreeIfc * tree)
{
   CmmItem::subitems (tree);
}

string CmmStat::type_name ()
{
   return "CmmStat";
}

void CmmWithStat::properties (PropertyIfc * prop)
{
   CmmStat::properties (prop);
   prop->add_pointer ("with_decl", this->with_decl);
   prop->add_pointer ("remember_method", this->remember_method);
   prop->add_pointer ("inner_expr", this->inner_expr);
   prop->add_pointer ("body", this->body);
}

void CmmWithStat::subitems (TreeIfc * tree)
{
   CmmStat::subitems (tree);
   if (inner_expr != nullptr)
      tree->add ("inner_expr", inner_expr);
   if (body != nullptr)
      tree->add ("body", body);
}

string CmmWithStat::type_name ()
{
   return "CmmWithStat";
}

void CmmExpr::properties (PropertyIfc * prop)
{
   CmmType::properties (prop);
   prop->add_pointer ("item_owner", this->item_owner);
   prop->add_unknown ("item_value");
   prop->add_pointer ("prev_param", this->prev_param);
   prop->add_pointer ("next_param", this->next_param);
   prop->add_int ("param_inx", this->param_inx);
   prop->add_long_long ("imm_value", this->imm_value);
   prop->add_unknown ("mem");
   prop->add_unsigned_short ("used_regs", this->used_regs);
   prop->add_unsigned_char ("reg_count", this->reg_count);
   prop->add_unsigned_char ("reg", this->reg);
   prop->add_unsigned_char ("xmm_reg", this->xmm_reg);
   prop->add_bool ("on_stack", this->on_stack);
   prop->add_bool ("is_reg", this->is_reg);
   prop->add_bool ("is_xmm", this->is_xmm);
   prop->add_bool ("is_imm", this->is_imm);
   prop->add_bool ("is_mem", this->is_mem);
   prop->add_bool ("is_lvalue", this->is_lvalue);
   prop->add_bool ("reorder", this->reorder);
   prop->add_bool ("not_propagated", this->not_propagated);
   prop->add_bool ("allocated_text", this->allocated_text);
   prop->add_bool ("in_postfix", this->in_postfix);
   prop->add_int ("cpp_state", this->cpp_state);
   prop->add_pointer ("cpp_func", this->cpp_func);
   prop->add_bool ("cpp_member", this->cpp_member);
   prop->add_pointer ("ctor_class", this->ctor_class);
   prop->add_int ("ctor_count", this->ctor_count);
   prop->add_int ("ctor_index", this->ctor_index);
}

void CmmExpr::subitems (TreeIfc * tree)
{
   CmmType::subitems (tree);
}

string CmmExpr::type_name ()
{
   return "CmmExpr";
}

void CmmName::properties (PropertyIfc * prop)
{
   CmmExpr::properties (prop);
}

void CmmName::subitems (TreeIfc * tree)
{
   CmmExpr::subitems (tree);
}

string CmmName::type_name ()
{
   return "CmmName";
}

void CmmTemplateInstance::properties (PropertyIfc * prop)
{
   CmmScope::properties (prop);
   prop->add_string ("key", this->key);
   prop->add_string ("template_alias", this->template_alias);
   prop->add_pointer ("orig_name", this->orig_name);
}

void CmmTemplateInstance::subitems (TreeIfc * tree)
{
   CmmScope::subitems (tree);
}

string CmmTemplateInstance::type_name ()
{
   return "CmmTemplateInstance";
}

void CmmPostfixExpr::properties (PropertyIfc * prop)
{
   CmmExpr::properties (prop);
   prop->add_pointer ("left", this->left);
}

void CmmPostfixExpr::subitems (TreeIfc * tree)
{
   CmmExpr::subitems (tree);
   if (left != nullptr)
      tree->add ("left", left);
}

string CmmPostfixExpr::type_name ()
{
   return "CmmPostfixExpr";
}

void CmmCallExpr::properties (PropertyIfc * prop)
{
   CmmPostfixExpr::properties (prop);
   prop->add_pointer ("first_param", this->first_param);
   prop->add_pointer ("last_param", this->last_param);
   prop->add_pointer ("param_list", this->param_list);
   prop->add_bool ("a_brace", this->a_brace);
}

void CmmCallExpr::subitems (TreeIfc * tree)
{
   CmmPostfixExpr::subitems (tree);
   if (param_list != nullptr)
      tree->add ("param_list", param_list);
}

string CmmCallExpr::type_name ()
{
   return "CmmCallExpr";
}

void CmmAccessExpr::properties (PropertyIfc * prop)
{
   CmmPostfixExpr::properties (prop);
   prop->add_pointer ("field_name", this->field_name);
}

void CmmAccessExpr::subitems (TreeIfc * tree)
{
   CmmPostfixExpr::subitems (tree);
   if (field_name != nullptr)
      tree->add ("field_name", field_name);
}

string CmmAccessExpr::type_name ()
{
   return "CmmAccessExpr";
}

void CmmUnaryExpr::properties (PropertyIfc * prop)
{
   CmmExpr::properties (prop);
   prop->add_pointer ("param", this->param);
}

void CmmUnaryExpr::subitems (TreeIfc * tree)
{
   CmmExpr::subitems (tree);
   if (param != nullptr)
      tree->add ("param", param);
}

string CmmUnaryExpr::type_name ()
{
   return "CmmUnaryExpr";
}

void CmmBinaryExpr::properties (PropertyIfc * prop)
{
   CmmExpr::properties (prop);
   prop->add_pointer ("left", this->left);
   prop->add_pointer ("right", this->right);
}

void CmmBinaryExpr::subitems (TreeIfc * tree)
{
   CmmExpr::subitems (tree);
   if (left != nullptr)
      tree->add ("left", left);
   if (right != nullptr)
      tree->add ("right", right);
}

string CmmBinaryExpr::type_name ()
{
   return "CmmBinaryExpr";
}

void CmmArtificialStat::properties (PropertyIfc * prop)
{
   CmmStat::properties (prop);
}

void CmmArtificialStat::subitems (TreeIfc * tree)
{
   CmmStat::subitems (tree);
}

string CmmArtificialStat::type_name ()
{
   return "CmmArtificialStat";
}

void CmmWordStat::properties (PropertyIfc * prop)
{
   CmmArtificialStat::properties (prop);
   prop->add_string ("text", this->text);
}

void CmmWordStat::subitems (TreeIfc * tree)
{
   CmmArtificialStat::subitems (tree);
}

string CmmWordStat::type_name ()
{
   return "CmmWordStat";
}

void CmmTextStat::properties (PropertyIfc * prop)
{
   CmmArtificialStat::properties (prop);
   prop->add_string ("text", this->text);
}

void CmmTextStat::subitems (TreeIfc * tree)
{
   CmmArtificialStat::subitems (tree);
}

string CmmTextStat::type_name ()
{
   return "CmmTextStat";
}

void CmmEolStat::properties (PropertyIfc * prop)
{
   CmmArtificialStat::properties (prop);
}

void CmmEolStat::subitems (TreeIfc * tree)
{
   CmmArtificialStat::subitems (tree);
}

string CmmEolStat::type_name ()
{
   return "CmmEolStat";
}

void CmmIndentStat::properties (PropertyIfc * prop)
{
   CmmArtificialStat::properties (prop);
}

void CmmIndentStat::subitems (TreeIfc * tree)
{
   CmmArtificialStat::subitems (tree);
}

string CmmIndentStat::type_name ()
{
   return "CmmIndentStat";
}

void CmmUnindentStat::properties (PropertyIfc * prop)
{
   CmmArtificialStat::properties (prop);
}

void CmmUnindentStat::subitems (TreeIfc * tree)
{
   CmmArtificialStat::subitems (tree);
}

string CmmUnindentStat::type_name ()
{
   return "CmmUnindentStat";
}

void CmmNewLineStat::properties (PropertyIfc * prop)
{
   CmmArtificialStat::properties (prop);
}

void CmmNewLineStat::subitems (TreeIfc * tree)
{
   CmmArtificialStat::subitems (tree);
}

string CmmNewLineStat::type_name ()
{
   return "CmmNewLineStat";
}

void CmmEmplyLineStat::properties (PropertyIfc * prop)
{
   CmmArtificialStat::properties (prop);
}

void CmmEmplyLineStat::subitems (TreeIfc * tree)
{
   CmmArtificialStat::subitems (tree);
}

string CmmEmplyLineStat::type_name ()
{
   return "CmmEmplyLineStat";
}

void CmmAssignmentExpr::properties (PropertyIfc * prop)
{
   CmmBinaryExpr::properties (prop);
   prop->add_pointer ("middle", this->middle);
}

void CmmAssignmentExpr::subitems (TreeIfc * tree)
{
   CmmBinaryExpr::subitems (tree);
   if (middle != nullptr)
      tree->add ("middle", middle);
}

string CmmAssignmentExpr::type_name ()
{
   return "CmmAssignmentExpr";
}

void CmmTemplateParam::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
}

void CmmTemplateParam::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
}

string CmmTemplateParam::type_name ()
{
   return "CmmTemplateParam";
}

void CmmSimpleName::properties (PropertyIfc * prop)
{
   CmmName::properties (prop);
   prop->add_string ("id", this->id);
}

void CmmSimpleName::subitems (TreeIfc * tree)
{
   CmmName::subitems (tree);
}

string CmmSimpleName::type_name ()
{
   return "CmmSimpleName";
}

void CmmGlobalName::properties (PropertyIfc * prop)
{
   CmmName::properties (prop);
   prop->add_pointer ("inner_name", this->inner_name);
}

void CmmGlobalName::subitems (TreeIfc * tree)
{
   CmmName::subitems (tree);
   if (inner_name != nullptr)
      tree->add ("inner_name", inner_name);
}

string CmmGlobalName::type_name ()
{
   return "CmmGlobalName";
}

void CmmDestructorName::properties (PropertyIfc * prop)
{
   CmmName::properties (prop);
   prop->add_pointer ("inner_name", this->inner_name);
}

void CmmDestructorName::subitems (TreeIfc * tree)
{
   CmmName::subitems (tree);
   if (inner_name != nullptr)
      tree->add ("inner_name", inner_name);
}

string CmmDestructorName::type_name ()
{
   return "CmmDestructorName";
}

void CmmCompoundName::properties (PropertyIfc * prop)
{
   CmmName::properties (prop);
   prop->add_pointer ("left", this->left);
   prop->add_pointer ("right", this->right);
}

void CmmCompoundName::subitems (TreeIfc * tree)
{
   CmmName::subitems (tree);
   if (left != nullptr)
      tree->add ("left", left);
   if (right != nullptr)
      tree->add ("right", right);
}

string CmmCompoundName::type_name ()
{
   return "CmmCompoundName";
}

void CmmTemplateName::properties (PropertyIfc * prop)
{
   CmmName::properties (prop);
   prop->add_pointer ("left", this->left);
   prop->add_pointer ("template_args", this->template_args);
}

void CmmTemplateName::subitems (TreeIfc * tree)
{
   CmmName::subitems (tree);
   if (left != nullptr)
      tree->add ("left", left);
   if (template_args != nullptr)
      tree->add ("template_args", template_args);
}

string CmmTemplateName::type_name ()
{
   return "CmmTemplateName";
}

void CmmIntValue::properties (PropertyIfc * prop)
{
   CmmExpr::properties (prop);
   prop->add_string ("value", this->value);
}

void CmmIntValue::subitems (TreeIfc * tree)
{
   CmmExpr::subitems (tree);
}

string CmmIntValue::type_name ()
{
   return "CmmIntValue";
}

void CmmRealValue::properties (PropertyIfc * prop)
{
   CmmExpr::properties (prop);
   prop->add_string ("value", this->value);
}

void CmmRealValue::subitems (TreeIfc * tree)
{
   CmmExpr::subitems (tree);
}

string CmmRealValue::type_name ()
{
   return "CmmRealValue";
}

void CmmCharValue::properties (PropertyIfc * prop)
{
   CmmExpr::properties (prop);
   prop->add_string ("value", this->value);
}

void CmmCharValue::subitems (TreeIfc * tree)
{
   CmmExpr::subitems (tree);
}

string CmmCharValue::type_name ()
{
   return "CmmCharValue";
}

void CmmStringValue::properties (PropertyIfc * prop)
{
   CmmExpr::properties (prop);
   prop->add_string ("value", this->value);
   prop->add_pointer ("cont", this->cont);
}

void CmmStringValue::subitems (TreeIfc * tree)
{
   CmmExpr::subitems (tree);
   if (cont != nullptr)
      tree->add ("cont", cont);
}

string CmmStringValue::type_name ()
{
   return "CmmStringValue";
}

void CmmStringCont::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
}

void CmmStringCont::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   for (CmmStringItem * subitem = first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string CmmStringCont::type_name ()
{
   return "CmmStringCont";
}

void CmmStringItem::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_string ("value", this->value);
}

void CmmStringItem::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
}

string CmmStringItem::type_name ()
{
   return "CmmStringItem";
}

void CmmThisExpr::properties (PropertyIfc * prop)
{
   CmmExpr::properties (prop);
}

void CmmThisExpr::subitems (TreeIfc * tree)
{
   CmmExpr::subitems (tree);
}

string CmmThisExpr::type_name ()
{
   return "CmmThisExpr";
}

void CmmLambdaExpr::properties (PropertyIfc * prop)
{
   CmmExpr::properties (prop);
   prop->add_bool ("by_reference", this->by_reference);
   prop->add_pointer ("body", this->body);
}

void CmmLambdaExpr::subitems (TreeIfc * tree)
{
   CmmExpr::subitems (tree);
   if (body != nullptr)
      tree->add ("body", body);
}

string CmmLambdaExpr::type_name ()
{
   return "CmmLambdaExpr";
}

void CmmSubexprExpr::properties (PropertyIfc * prop)
{
   CmmExpr::properties (prop);
   prop->add_pointer ("param", this->param);
   prop->add_pointer ("ptr", this->ptr);
}

void CmmSubexprExpr::subitems (TreeIfc * tree)
{
   CmmExpr::subitems (tree);
   if (param != nullptr)
      tree->add ("param", param);
   if (ptr != nullptr)
      tree->add ("ptr", ptr);
}

string CmmSubexprExpr::type_name ()
{
   return "CmmSubexprExpr";
}

void CmmModernCastExpr::properties (PropertyIfc * prop)
{
   CmmExpr::properties (prop);
   prop->add_string ("cast_kind", toCmmModernCastExprCast_kind (this->cast_kind));
   prop->add_pointer ("type", this->type);
   prop->add_pointer ("param", this->param);
}

void CmmModernCastExpr::subitems (TreeIfc * tree)
{
   CmmExpr::subitems (tree);
   if (type != nullptr)
      tree->add ("type", type);
   if (param != nullptr)
      tree->add ("param", param);
}

string CmmModernCastExpr::type_name ()
{
   return "CmmModernCastExpr";
}

void CmmTypeidExpr::properties (PropertyIfc * prop)
{
   CmmExpr::properties (prop);
   prop->add_pointer ("value", this->value);
}

void CmmTypeidExpr::subitems (TreeIfc * tree)
{
   CmmExpr::subitems (tree);
   if (value != nullptr)
      tree->add ("value", value);
}

string CmmTypeidExpr::type_name ()
{
   return "CmmTypeidExpr";
}

void CmmIndexExpr::properties (PropertyIfc * prop)
{
   CmmPostfixExpr::properties (prop);
   prop->add_pointer ("param_list", this->param_list);
}

void CmmIndexExpr::subitems (TreeIfc * tree)
{
   CmmPostfixExpr::subitems (tree);
   if (param_list != nullptr)
      tree->add ("param_list", param_list);
}

string CmmIndexExpr::type_name ()
{
   return "CmmIndexExpr";
}

void CmmGroupExpr::properties (PropertyIfc * prop)
{
   CmmPostfixExpr::properties (prop);
   prop->add_pointer ("param_list", this->param_list);
}

void CmmGroupExpr::subitems (TreeIfc * tree)
{
   CmmPostfixExpr::subitems (tree);
   if (param_list != nullptr)
      tree->add ("param_list", param_list);
}

string CmmGroupExpr::type_name ()
{
   return "CmmGroupExpr";
}

void CmmFieldExpr::properties (PropertyIfc * prop)
{
   CmmAccessExpr::properties (prop);
}

void CmmFieldExpr::subitems (TreeIfc * tree)
{
   CmmAccessExpr::subitems (tree);
}

string CmmFieldExpr::type_name ()
{
   return "CmmFieldExpr";
}

void CmmPtrFieldExpr::properties (PropertyIfc * prop)
{
   CmmAccessExpr::properties (prop);
}

void CmmPtrFieldExpr::subitems (TreeIfc * tree)
{
   CmmAccessExpr::subitems (tree);
}

string CmmPtrFieldExpr::type_name ()
{
   return "CmmPtrFieldExpr";
}

void CmmPostIncExpr::properties (PropertyIfc * prop)
{
   CmmPostfixExpr::properties (prop);
}

void CmmPostIncExpr::subitems (TreeIfc * tree)
{
   CmmPostfixExpr::subitems (tree);
}

string CmmPostIncExpr::type_name ()
{
   return "CmmPostIncExpr";
}

void CmmPostDecExpr::properties (PropertyIfc * prop)
{
   CmmPostfixExpr::properties (prop);
}

void CmmPostDecExpr::subitems (TreeIfc * tree)
{
   CmmPostfixExpr::subitems (tree);
}

string CmmPostDecExpr::type_name ()
{
   return "CmmPostDecExpr";
}

void CmmIncExpr::properties (PropertyIfc * prop)
{
   CmmUnaryExpr::properties (prop);
}

void CmmIncExpr::subitems (TreeIfc * tree)
{
   CmmUnaryExpr::subitems (tree);
}

string CmmIncExpr::type_name ()
{
   return "CmmIncExpr";
}

void CmmDecExpr::properties (PropertyIfc * prop)
{
   CmmUnaryExpr::properties (prop);
}

void CmmDecExpr::subitems (TreeIfc * tree)
{
   CmmUnaryExpr::subitems (tree);
}

string CmmDecExpr::type_name ()
{
   return "CmmDecExpr";
}

void CmmDerefExpr::properties (PropertyIfc * prop)
{
   CmmUnaryExpr::properties (prop);
}

void CmmDerefExpr::subitems (TreeIfc * tree)
{
   CmmUnaryExpr::subitems (tree);
}

string CmmDerefExpr::type_name ()
{
   return "CmmDerefExpr";
}

void CmmAddrExpr::properties (PropertyIfc * prop)
{
   CmmUnaryExpr::properties (prop);
}

void CmmAddrExpr::subitems (TreeIfc * tree)
{
   CmmUnaryExpr::subitems (tree);
}

string CmmAddrExpr::type_name ()
{
   return "CmmAddrExpr";
}

void CmmPlusExpr::properties (PropertyIfc * prop)
{
   CmmUnaryExpr::properties (prop);
}

void CmmPlusExpr::subitems (TreeIfc * tree)
{
   CmmUnaryExpr::subitems (tree);
}

string CmmPlusExpr::type_name ()
{
   return "CmmPlusExpr";
}

void CmmMinusExpr::properties (PropertyIfc * prop)
{
   CmmUnaryExpr::properties (prop);
}

void CmmMinusExpr::subitems (TreeIfc * tree)
{
   CmmUnaryExpr::subitems (tree);
}

string CmmMinusExpr::type_name ()
{
   return "CmmMinusExpr";
}

void CmmBitNotExpr::properties (PropertyIfc * prop)
{
   CmmUnaryExpr::properties (prop);
}

void CmmBitNotExpr::subitems (TreeIfc * tree)
{
   CmmUnaryExpr::subitems (tree);
}

string CmmBitNotExpr::type_name ()
{
   return "CmmBitNotExpr";
}

void CmmLogNotExpr::properties (PropertyIfc * prop)
{
   CmmUnaryExpr::properties (prop);
}

void CmmLogNotExpr::subitems (TreeIfc * tree)
{
   CmmUnaryExpr::subitems (tree);
}

string CmmLogNotExpr::type_name ()
{
   return "CmmLogNotExpr";
}

void CmmSizeofExpr::properties (PropertyIfc * prop)
{
   CmmUnaryExpr::properties (prop);
   prop->add_pointer ("value", this->value);
}

void CmmSizeofExpr::subitems (TreeIfc * tree)
{
   CmmUnaryExpr::subitems (tree);
   if (value != nullptr)
      tree->add ("value", value);
}

string CmmSizeofExpr::type_name ()
{
   return "CmmSizeofExpr";
}

void CmmNoexceptExpr::properties (PropertyIfc * prop)
{
   CmmUnaryExpr::properties (prop);
}

void CmmNoexceptExpr::subitems (TreeIfc * tree)
{
   CmmUnaryExpr::subitems (tree);
}

string CmmNoexceptExpr::type_name ()
{
   return "CmmNoexceptExpr";
}

void CmmNewExpr::properties (PropertyIfc * prop)
{
   CmmUnaryExpr::properties (prop);
   prop->add_pointer ("type1", this->type1);
   prop->add_pointer ("type2", this->type2);
   prop->add_pointer ("init_list", this->init_list);
}

void CmmNewExpr::subitems (TreeIfc * tree)
{
   CmmUnaryExpr::subitems (tree);
   if (type1 != nullptr)
      tree->add ("type1", type1);
   if (type2 != nullptr)
      tree->add ("type2", type2);
   if (init_list != nullptr)
      tree->add ("init_list", init_list);
}

string CmmNewExpr::type_name ()
{
   return "CmmNewExpr";
}

void CmmNewTypeId::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_pointer ("type_spec", this->type_spec);
   prop->add_pointer ("ptr", this->ptr);
}

void CmmNewTypeId::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   if (type_spec != nullptr)
      tree->add ("type_spec", type_spec);
   if (ptr != nullptr)
      tree->add ("ptr", ptr);
   for (CmmNewArrayLimit * subitem = first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string CmmNewTypeId::type_name ()
{
   return "CmmNewTypeId";
}

void CmmNewArrayLimit::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_pointer ("value", this->value);
}

void CmmNewArrayLimit::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   if (value != nullptr)
      tree->add ("value", value);
}

string CmmNewArrayLimit::type_name ()
{
   return "CmmNewArrayLimit";
}

void CmmDeleteExpr::properties (PropertyIfc * prop)
{
   CmmUnaryExpr::properties (prop);
   prop->add_bool ("a_array", this->a_array);
}

void CmmDeleteExpr::subitems (TreeIfc * tree)
{
   CmmUnaryExpr::subitems (tree);
}

string CmmDeleteExpr::type_name ()
{
   return "CmmDeleteExpr";
}

void CmmEmptyStat::properties (PropertyIfc * prop)
{
   CmmStat::properties (prop);
}

void CmmEmptyStat::subitems (TreeIfc * tree)
{
   CmmStat::subitems (tree);
}

string CmmEmptyStat::type_name ()
{
   return "CmmEmptyStat";
}

void CmmCompoundStat::properties (PropertyIfc * prop)
{
   CmmStat::properties (prop);
   prop->add_pointer ("body", this->body);
}

void CmmCompoundStat::subitems (TreeIfc * tree)
{
   CmmStat::subitems (tree);
   if (body != nullptr)
      tree->add ("body", body);
}

string CmmCompoundStat::type_name ()
{
   return "CmmCompoundStat";
}

void CmmIfStat::properties (PropertyIfc * prop)
{
   CmmStat::properties (prop);
   prop->add_pointer ("cond", this->cond);
   prop->add_pointer ("then_stat", this->then_stat);
   prop->add_pointer ("else_stat", this->else_stat);
}

void CmmIfStat::subitems (TreeIfc * tree)
{
   CmmStat::subitems (tree);
   if (cond != nullptr)
      tree->add ("cond", cond);
   if (then_stat != nullptr)
      tree->add ("then_stat", then_stat);
   if (else_stat != nullptr)
      tree->add ("else_stat", else_stat);
}

string CmmIfStat::type_name ()
{
   return "CmmIfStat";
}

void CmmWhileStat::properties (PropertyIfc * prop)
{
   CmmStat::properties (prop);
   prop->add_pointer ("cond", this->cond);
   prop->add_pointer ("body", this->body);
}

void CmmWhileStat::subitems (TreeIfc * tree)
{
   CmmStat::subitems (tree);
   if (cond != nullptr)
      tree->add ("cond", cond);
   if (body != nullptr)
      tree->add ("body", body);
}

string CmmWhileStat::type_name ()
{
   return "CmmWhileStat";
}

void CmmDoStat::properties (PropertyIfc * prop)
{
   CmmStat::properties (prop);
   prop->add_pointer ("body", this->body);
   prop->add_pointer ("cond_expr", this->cond_expr);
}

void CmmDoStat::subitems (TreeIfc * tree)
{
   CmmStat::subitems (tree);
   if (body != nullptr)
      tree->add ("body", body);
   if (cond_expr != nullptr)
      tree->add ("cond_expr", cond_expr);
}

string CmmDoStat::type_name ()
{
   return "CmmDoStat";
}

void CmmForStat::properties (PropertyIfc * prop)
{
   CmmStat::properties (prop);
   prop->add_pointer ("from_expr", this->from_expr);
   prop->add_pointer ("iter_expr", this->iter_expr);
   prop->add_pointer ("cond_expr", this->cond_expr);
   prop->add_pointer ("step_expr", this->step_expr);
   prop->add_pointer ("body", this->body);
}

void CmmForStat::subitems (TreeIfc * tree)
{
   CmmStat::subitems (tree);
   if (from_expr != nullptr)
      tree->add ("from_expr", from_expr);
   if (iter_expr != nullptr)
      tree->add ("iter_expr", iter_expr);
   if (cond_expr != nullptr)
      tree->add ("cond_expr", cond_expr);
   if (step_expr != nullptr)
      tree->add ("step_expr", step_expr);
   if (body != nullptr)
      tree->add ("body", body);
}

string CmmForStat::type_name ()
{
   return "CmmForStat";
}

void CmmSwitchStat::properties (PropertyIfc * prop)
{
   CmmStat::properties (prop);
   prop->add_pointer ("cond", this->cond);
   prop->add_pointer ("body", this->body);
}

void CmmSwitchStat::subitems (TreeIfc * tree)
{
   CmmStat::subitems (tree);
   if (cond != nullptr)
      tree->add ("cond", cond);
   if (body != nullptr)
      tree->add ("body", body);
}

string CmmSwitchStat::type_name ()
{
   return "CmmSwitchStat";
}

void CmmCaseStat::properties (PropertyIfc * prop)
{
   CmmStat::properties (prop);
   prop->add_pointer ("case_expr", this->case_expr);
}

void CmmCaseStat::subitems (TreeIfc * tree)
{
   CmmStat::subitems (tree);
   if (case_expr != nullptr)
      tree->add ("case_expr", case_expr);
}

string CmmCaseStat::type_name ()
{
   return "CmmCaseStat";
}

void CmmDefaultStat::properties (PropertyIfc * prop)
{
   CmmStat::properties (prop);
}

void CmmDefaultStat::subitems (TreeIfc * tree)
{
   CmmStat::subitems (tree);
}

string CmmDefaultStat::type_name ()
{
   return "CmmDefaultStat";
}

void CmmBreakStat::properties (PropertyIfc * prop)
{
   CmmStat::properties (prop);
}

void CmmBreakStat::subitems (TreeIfc * tree)
{
   CmmStat::subitems (tree);
}

string CmmBreakStat::type_name ()
{
   return "CmmBreakStat";
}

void CmmContinueStat::properties (PropertyIfc * prop)
{
   CmmStat::properties (prop);
}

void CmmContinueStat::subitems (TreeIfc * tree)
{
   CmmStat::subitems (tree);
}

string CmmContinueStat::type_name ()
{
   return "CmmContinueStat";
}

void CmmReturnStat::properties (PropertyIfc * prop)
{
   CmmStat::properties (prop);
   prop->add_pointer ("return_expr", this->return_expr);
   prop->add_pointer ("return_list", this->return_list);
}

void CmmReturnStat::subitems (TreeIfc * tree)
{
   CmmStat::subitems (tree);
   if (return_expr != nullptr)
      tree->add ("return_expr", return_expr);
   if (return_list != nullptr)
      tree->add ("return_list", return_list);
}

string CmmReturnStat::type_name ()
{
   return "CmmReturnStat";
}

void CmmGotoStat::properties (PropertyIfc * prop)
{
   CmmStat::properties (prop);
   prop->add_string ("goto_lab", this->goto_lab);
}

void CmmGotoStat::subitems (TreeIfc * tree)
{
   CmmStat::subitems (tree);
}

string CmmGotoStat::type_name ()
{
   return "CmmGotoStat";
}

void CmmSimpleStat::properties (PropertyIfc * prop)
{
   CmmStat::properties (prop);
   prop->add_pointer ("inner_expr", this->inner_expr);
}

void CmmSimpleStat::subitems (TreeIfc * tree)
{
   CmmStat::subitems (tree);
   if (inner_expr != nullptr)
      tree->add ("inner_expr", inner_expr);
}

string CmmSimpleStat::type_name ()
{
   return "CmmSimpleStat";
}

void CmmLabelStat::properties (PropertyIfc * prop)
{
   CmmStat::properties (prop);
   prop->add_pointer ("inner_expr", this->inner_expr);
}

void CmmLabelStat::subitems (TreeIfc * tree)
{
   CmmStat::subitems (tree);
   if (inner_expr != nullptr)
      tree->add ("inner_expr", inner_expr);
}

string CmmLabelStat::type_name ()
{
   return "CmmLabelStat";
}

void CmmDeclSpec::properties (PropertyIfc * prop)
{
   CmmExpr::properties (prop);
   prop->add_bool ("a_inline", this->a_inline);
   prop->add_bool ("a_virtual", this->a_virtual);
   prop->add_bool ("a_explicit", this->a_explicit);
   prop->add_bool ("a_constexpr", this->a_constexpr);
   prop->add_bool ("a_mutable", this->a_mutable);
   prop->add_bool ("a_static", this->a_static);
   prop->add_bool ("a_register", this->a_register);
   prop->add_bool ("a_destructor", this->a_destructor);
   prop->add_pointer ("type_spec", this->type_spec);
}

void CmmDeclSpec::subitems (TreeIfc * tree)
{
   CmmExpr::subitems (tree);
   if (type_spec != nullptr)
      tree->add ("type_spec", type_spec);
}

string CmmDeclSpec::type_name ()
{
   return "CmmDeclSpec";
}

void CmmConstSpecifier::properties (PropertyIfc * prop)
{
   CmmExpr::properties (prop);
   prop->add_pointer ("type_spec", this->type_spec);
}

void CmmConstSpecifier::subitems (TreeIfc * tree)
{
   CmmExpr::subitems (tree);
   if (type_spec != nullptr)
      tree->add ("type_spec", type_spec);
}

string CmmConstSpecifier::type_name ()
{
   return "CmmConstSpecifier";
}

void CmmVolatileSpecifier::properties (PropertyIfc * prop)
{
   CmmExpr::properties (prop);
   prop->add_pointer ("type_spec", this->type_spec);
}

void CmmVolatileSpecifier::subitems (TreeIfc * tree)
{
   CmmExpr::subitems (tree);
   if (type_spec != nullptr)
      tree->add ("type_spec", type_spec);
}

string CmmVolatileSpecifier::type_name ()
{
   return "CmmVolatileSpecifier";
}

void CmmSimpleType::properties (PropertyIfc * prop)
{
   CmmExpr::properties (prop);
   prop->add_bool ("a_signed", this->a_signed);
   prop->add_bool ("a_short", this->a_short);
   prop->add_bool ("a_long", this->a_long);
   prop->add_bool ("a_long_long", this->a_long_long);
   prop->add_bool ("a_char", this->a_char);
   prop->add_bool ("a_int", this->a_int);
   prop->add_bool ("a_unsigned", this->a_unsigned);
   prop->add_bool ("a_long_double", this->a_long_double);
   prop->add_bool ("a_bool", this->a_bool);
   prop->add_bool ("a_wchar", this->a_wchar);
   prop->add_bool ("a_float", this->a_float);
   prop->add_bool ("a_double", this->a_double);
   prop->add_bool ("a_void", this->a_void);
}

void CmmSimpleType::subitems (TreeIfc * tree)
{
   CmmExpr::subitems (tree);
}

string CmmSimpleType::type_name ()
{
   return "CmmSimpleType";
}

void CmmTypename::properties (PropertyIfc * prop)
{
   CmmExpr::properties (prop);
   prop->add_pointer ("qual_name", this->qual_name);
}

void CmmTypename::subitems (TreeIfc * tree)
{
   CmmExpr::subitems (tree);
   if (qual_name != nullptr)
      tree->add ("qual_name", qual_name);
}

string CmmTypename::type_name ()
{
   return "CmmTypename";
}

void CmmPointerDeclarator::properties (PropertyIfc * prop)
{
   CmmDeclarator::properties (prop);
   prop->add_pointer ("cv_spec", this->cv_spec);
}

void CmmPointerDeclarator::subitems (TreeIfc * tree)
{
   CmmDeclarator::subitems (tree);
   if (cv_spec != nullptr)
      tree->add ("cv_spec", cv_spec);
}

string CmmPointerDeclarator::type_name ()
{
   return "CmmPointerDeclarator";
}

void CmmReferenceDeclarator::properties (PropertyIfc * prop)
{
   CmmDeclarator::properties (prop);
   prop->add_bool ("a_rvalue", this->a_rvalue);
   prop->add_bool ("a_rrvalue", this->a_rrvalue);
   prop->add_pointer ("cv_spec", this->cv_spec);
}

void CmmReferenceDeclarator::subitems (TreeIfc * tree)
{
   CmmDeclarator::subitems (tree);
   if (cv_spec != nullptr)
      tree->add ("cv_spec", cv_spec);
}

string CmmReferenceDeclarator::type_name ()
{
   return "CmmReferenceDeclarator";
}

void CmmCvSpecifier::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_bool ("cv_const", this->cv_const);
   prop->add_bool ("cv_volatile", this->cv_volatile);
}

void CmmCvSpecifier::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
}

string CmmCvSpecifier::type_name ()
{
   return "CmmCvSpecifier";
}

void CmmBasicDeclarator::properties (PropertyIfc * prop)
{
   CmmDeclarator::properties (prop);
   prop->add_pointer ("qual_name", this->qual_name);
   prop->add_bool ("member_pointer", this->member_pointer);
   prop->add_pointer ("cv_spec", this->cv_spec);
}

void CmmBasicDeclarator::subitems (TreeIfc * tree)
{
   CmmDeclarator::subitems (tree);
   if (qual_name != nullptr)
      tree->add ("qual_name", qual_name);
   if (cv_spec != nullptr)
      tree->add ("cv_spec", cv_spec);
}

string CmmBasicDeclarator::type_name ()
{
   return "CmmBasicDeclarator";
}

void CmmEmptyDeclarator::properties (PropertyIfc * prop)
{
   CmmDeclarator::properties (prop);
}

void CmmEmptyDeclarator::subitems (TreeIfc * tree)
{
   CmmDeclarator::subitems (tree);
}

string CmmEmptyDeclarator::type_name ()
{
   return "CmmEmptyDeclarator";
}

void CmmNestedDeclarator::properties (PropertyIfc * prop)
{
   CmmDeclarator::properties (prop);
}

void CmmNestedDeclarator::subitems (TreeIfc * tree)
{
   CmmDeclarator::subitems (tree);
}

string CmmNestedDeclarator::type_name ()
{
   return "CmmNestedDeclarator";
}

void CmmArrayDeclarator::properties (PropertyIfc * prop)
{
   CmmDeclarator::properties (prop);
   prop->add_pointer ("lim", this->lim);
}

void CmmArrayDeclarator::subitems (TreeIfc * tree)
{
   CmmDeclarator::subitems (tree);
   if (lim != nullptr)
      tree->add ("lim", lim);
}

string CmmArrayDeclarator::type_name ()
{
   return "CmmArrayDeclarator";
}

void CmmConstructorDeclarator::properties (PropertyIfc * prop)
{
   CmmDeclarator::properties (prop);
   prop->add_pointer ("parameters", this->parameters);
   prop->add_bool ("a_const", this->a_const);
   prop->add_bool ("a_noexcept", this->a_noexcept);
   prop->add_pointer ("noexcept_expr", this->noexcept_expr);
   prop->add_pointer ("exception_spec", this->exception_spec);
}

void CmmConstructorDeclarator::subitems (TreeIfc * tree)
{
   CmmDeclarator::subitems (tree);
   if (parameters != nullptr)
      tree->add ("parameters", parameters);
   if (noexcept_expr != nullptr)
      tree->add ("noexcept_expr", noexcept_expr);
   if (exception_spec != nullptr)
      tree->add ("exception_spec", exception_spec);
}

string CmmConstructorDeclarator::type_name ()
{
   return "CmmConstructorDeclarator";
}

void CmmPtrSpecifier::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_bool ("ref_sprc", this->ref_sprc);
   prop->add_pointer ("cv_spec", this->cv_spec);
}

void CmmPtrSpecifier::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   if (cv_spec != nullptr)
      tree->add ("cv_spec", cv_spec);
}

string CmmPtrSpecifier::type_name ()
{
   return "CmmPtrSpecifier";
}

void CmmPtrSpecifierSect::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
}

void CmmPtrSpecifierSect::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   for (CmmPtrSpecifier * subitem = first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string CmmPtrSpecifierSect::type_name ()
{
   return "CmmPtrSpecifierSect";
}

void CmmDotsParam::properties (PropertyIfc * prop)
{
   CmmItem::properties (prop);
}

void CmmDotsParam::subitems (TreeIfc * tree)
{
   CmmItem::subitems (tree);
}

string CmmDotsParam::type_name ()
{
   return "CmmDotsParam";
}

void CmmTypeid::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_pointer ("type_spec", this->type_spec);
   prop->add_pointer ("declarator", this->declarator);
}

void CmmTypeid::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   if (type_spec != nullptr)
      tree->add ("type_spec", type_spec);
   if (declarator != nullptr)
      tree->add ("declarator", declarator);
}

string CmmTypeid::type_name ()
{
   return "CmmTypeid";
}

void CmmInitializer::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_bool ("a_default", this->a_default);
   prop->add_bool ("a_delete", this->a_delete);
   prop->add_pointer ("value", this->value);
}

void CmmInitializer::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   if (value != nullptr)
      tree->add ("value", value);
}

string CmmInitializer::type_name ()
{
   return "CmmInitializer";
}

void CmmInitItem::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
}

void CmmInitItem::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
}

string CmmInitItem::type_name ()
{
   return "CmmInitItem";
}

void CmmInitSimple::properties (PropertyIfc * prop)
{
   CmmInitItem::properties (prop);
   prop->add_pointer ("inner_expr", this->inner_expr);
}

void CmmInitSimple::subitems (TreeIfc * tree)
{
   CmmInitItem::subitems (tree);
   if (inner_expr != nullptr)
      tree->add ("inner_expr", inner_expr);
}

string CmmInitSimple::type_name ()
{
   return "CmmInitSimple";
}

void CmmInitList::properties (PropertyIfc * prop)
{
   CmmInitItem::properties (prop);
}

void CmmInitList::subitems (TreeIfc * tree)
{
   CmmInitItem::subitems (tree);
   for (CmmInitItem * subitem = first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string CmmInitList::type_name ()
{
   return "CmmInitList";
}

void CmmAttr::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_pointer ("attr_expr", this->attr_expr);
}

void CmmAttr::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   if (attr_expr != nullptr)
      tree->add ("attr_expr", attr_expr);
}

string CmmAttr::type_name ()
{
   return "CmmAttr";
}

void CmmAttrGroup::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
}

void CmmAttrGroup::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   for (CmmAttr * subitem = first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string CmmAttrGroup::type_name ()
{
   return "CmmAttrGroup";
}

void CmmAttrSect::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
}

void CmmAttrSect::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   for (CmmAttrGroup * subitem = first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string CmmAttrSect::type_name ()
{
   return "CmmAttrSect";
}

void CmmConstructorDecl::properties (PropertyIfc * prop)
{
   CmmSimpleDecl::properties (prop);
   prop->add_pointer ("ctor_init", this->ctor_init);
   prop->add_bool ("a_assign", this->a_assign);
   prop->add_string ("pure_value", this->pure_value);
   prop->add_bool ("a_pure", this->a_pure);
   prop->add_bool ("a_delete", this->a_delete);
   prop->add_bool ("a_default", this->a_default);
}

void CmmConstructorDecl::subitems (TreeIfc * tree)
{
   CmmSimpleDecl::subitems (tree);
   if (ctor_init != nullptr)
      tree->add ("ctor_init", ctor_init);
}

string CmmConstructorDecl::type_name ()
{
   return "CmmConstructorDecl";
}

void CmmNamespace::properties (PropertyIfc * prop)
{
   CmmScope::properties (prop);
   prop->add_string ("name", this->name);
   prop->add_pointer ("attr", this->attr);
   prop->add_pointer ("members", this->members);
}

void CmmNamespace::subitems (TreeIfc * tree)
{
   CmmScope::subitems (tree);
   if (attr != nullptr)
      tree->add ("attr", attr);
   if (members != nullptr)
      tree->add ("members", members);
}

string CmmNamespace::type_name ()
{
   return "CmmNamespace";
}

void CmmUsing::properties (PropertyIfc * prop)
{
   CmmDecl::properties (prop);
   prop->add_bool ("a_namespace", this->a_namespace);
   prop->add_pointer ("qual_name", this->qual_name);
   prop->add_pointer ("alias_type", this->alias_type);
}

void CmmUsing::subitems (TreeIfc * tree)
{
   CmmDecl::subitems (tree);
   if (qual_name != nullptr)
      tree->add ("qual_name", qual_name);
   if (alias_type != nullptr)
      tree->add ("alias_type", alias_type);
}

string CmmUsing::type_name ()
{
   return "CmmUsing";
}

void CmmExtern::properties (PropertyIfc * prop)
{
   CmmDecl::properties (prop);
   prop->add_string ("language", this->language);
   prop->add_pointer ("members", this->members);
   prop->add_pointer ("inner_declaration", this->inner_declaration);
}

void CmmExtern::subitems (TreeIfc * tree)
{
   CmmDecl::subitems (tree);
   if (members != nullptr)
      tree->add ("members", members);
   if (inner_declaration != nullptr)
      tree->add ("inner_declaration", inner_declaration);
}

string CmmExtern::type_name ()
{
   return "CmmExtern";
}

void CmmTypedef::properties (PropertyIfc * prop)
{
   CmmDecl::properties (prop);
   prop->add_pointer ("type_spec", this->type_spec);
   prop->add_pointer ("declarator", this->declarator);
}

void CmmTypedef::subitems (TreeIfc * tree)
{
   CmmDecl::subitems (tree);
   if (type_spec != nullptr)
      tree->add ("type_spec", type_spec);
   if (declarator != nullptr)
      tree->add ("declarator", declarator);
}

string CmmTypedef::type_name ()
{
   return "CmmTypedef";
}

void CmmFriend::properties (PropertyIfc * prop)
{
   CmmDecl::properties (prop);
   prop->add_pointer ("inner_declaration", this->inner_declaration);
}

void CmmFriend::subitems (TreeIfc * tree)
{
   CmmDecl::subitems (tree);
   if (inner_declaration != nullptr)
      tree->add ("inner_declaration", inner_declaration);
}

string CmmFriend::type_name ()
{
   return "CmmFriend";
}

void CmmEnum::properties (PropertyIfc * prop)
{
   CmmScope::properties (prop);
   prop->add_bool ("a_scoped", this->a_scoped);
   prop->add_string ("name", this->name);
   prop->add_pointer ("base_type", this->base_type);
   prop->add_pointer ("enum_items", this->enum_items);
}

void CmmEnum::subitems (TreeIfc * tree)
{
   CmmScope::subitems (tree);
   if (base_type != nullptr)
      tree->add ("base_type", base_type);
   if (enum_items != nullptr)
      tree->add ("enum_items", enum_items);
}

string CmmEnum::type_name ()
{
   return "CmmEnum";
}

void CmmEnumSect::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
}

void CmmEnumSect::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   for (CmmEnumItem * subitem = first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string CmmEnumSect::type_name ()
{
   return "CmmEnumSect";
}

void CmmEnumItem::properties (PropertyIfc * prop)
{
   CmmDecl::properties (prop);
   prop->add_string ("name", this->name);
   prop->add_pointer ("init_value", this->init_value);
}

void CmmEnumItem::subitems (TreeIfc * tree)
{
   CmmDecl::subitems (tree);
   if (init_value != nullptr)
      tree->add ("init_value", init_value);
}

string CmmEnumItem::type_name ()
{
   return "CmmEnumItem";
}

void CmmMemberVisibility::properties (PropertyIfc * prop)
{
   CmmItem::properties (prop);
   prop->add_string ("access", toCmmMemberVisibilityAccess (this->access));
}

void CmmMemberVisibility::subitems (TreeIfc * tree)
{
   CmmItem::subitems (tree);
}

string CmmMemberVisibility::type_name ()
{
   return "CmmMemberVisibility";
}

void CmmBaseSect::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
}

void CmmBaseSect::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   for (CmmBaseItem * subitem = first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string CmmBaseSect::type_name ()
{
   return "CmmBaseSect";
}

void CmmBaseItem::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_bool ("a_virtual", this->a_virtual);
   prop->add_string ("access", toCmmBaseItemAccess (this->access));
   prop->add_pointer ("from_cls", this->from_cls);
}

void CmmBaseItem::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   if (from_cls != nullptr)
      tree->add ("from_cls", from_cls);
}

string CmmBaseItem::type_name ()
{
   return "CmmBaseItem";
}

void CmmCtorInitializer::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
}

void CmmCtorInitializer::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   for (CmmMemberInitializer * subitem = first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string CmmCtorInitializer::type_name ()
{
   return "CmmCtorInitializer";
}

void CmmMemberInitializer::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_pointer ("simp_name", this->simp_name);
   prop->add_pointer ("targs", this->targs);
   prop->add_bool ("a_brace", this->a_brace);
   prop->add_pointer ("params", this->params);
}

void CmmMemberInitializer::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   if (simp_name != nullptr)
      tree->add ("simp_name", simp_name);
   if (targs != nullptr)
      tree->add ("targs", targs);
   if (params != nullptr)
      tree->add ("params", params);
}

string CmmMemberInitializer::type_name ()
{
   return "CmmMemberInitializer";
}

void CmmConvSpec::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_pointer ("type_spec", this->type_spec);
   prop->add_pointer ("ptr_spec", this->ptr_spec);
}

void CmmConvSpec::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   if (type_spec != nullptr)
      tree->add ("type_spec", type_spec);
   if (ptr_spec != nullptr)
      tree->add ("ptr_spec", ptr_spec);
}

string CmmConvSpec::type_name ()
{
   return "CmmConvSpec";
}

void CmmSpecialFuction::properties (PropertyIfc * prop)
{
   CmmName::properties (prop);
   prop->add_pointer ("conv", this->conv);
   prop->add_bool ("spec_new", this->spec_new);
   prop->add_bool ("spec_new_array", this->spec_new_array);
   prop->add_bool ("spec_delete", this->spec_delete);
   prop->add_bool ("spec_delete_array", this->spec_delete_array);
   prop->add_bool ("spec_add", this->spec_add);
   prop->add_bool ("spec_sub", this->spec_sub);
   prop->add_bool ("spec_mul", this->spec_mul);
   prop->add_bool ("spec_div", this->spec_div);
   prop->add_bool ("spec_mod", this->spec_mod);
   prop->add_bool ("spec_xor", this->spec_xor);
   prop->add_bool ("spec_and", this->spec_and);
   prop->add_bool ("spec_or", this->spec_or);
   prop->add_bool ("spec_not", this->spec_not);
   prop->add_bool ("spec_log_not", this->spec_log_not);
   prop->add_bool ("spec_assign", this->spec_assign);
   prop->add_bool ("spec_lt", this->spec_lt);
   prop->add_bool ("spec_gt", this->spec_gt);
   prop->add_bool ("spec_add_assign", this->spec_add_assign);
   prop->add_bool ("spec_sub_assign", this->spec_sub_assign);
   prop->add_bool ("spec_mul_assign", this->spec_mul_assign);
   prop->add_bool ("spec_div_assign", this->spec_div_assign);
   prop->add_bool ("spec_mod_assign", this->spec_mod_assign);
   prop->add_bool ("spec_xor_assign", this->spec_xor_assign);
   prop->add_bool ("spec_and_assign", this->spec_and_assign);
   prop->add_bool ("spec_or_assign", this->spec_or_assign);
   prop->add_bool ("spec_shl", this->spec_shl);
   prop->add_bool ("spec_shr", this->spec_shr);
   prop->add_bool ("spec_shl_assign", this->spec_shl_assign);
   prop->add_bool ("spec_shr_assign", this->spec_shr_assign);
   prop->add_bool ("spec_eq", this->spec_eq);
   prop->add_bool ("spec_ne", this->spec_ne);
   prop->add_bool ("spec_le", this->spec_le);
   prop->add_bool ("spec_ge", this->spec_ge);
   prop->add_bool ("spec_log_and", this->spec_log_and);
   prop->add_bool ("spec_log_or", this->spec_log_or);
   prop->add_bool ("spec_inc", this->spec_inc);
   prop->add_bool ("spec_dec", this->spec_dec);
   prop->add_bool ("spec_comma", this->spec_comma);
   prop->add_bool ("spec_member_deref", this->spec_member_deref);
   prop->add_bool ("spec_deref", this->spec_deref);
   prop->add_bool ("spec_call", this->spec_call);
   prop->add_bool ("spec_index", this->spec_index);
}

void CmmSpecialFuction::subitems (TreeIfc * tree)
{
   CmmName::subitems (tree);
   if (conv != nullptr)
      tree->add ("conv", conv);
}

string CmmSpecialFuction::type_name ()
{
   return "CmmSpecialFuction";
}

void CmmTemplate::properties (PropertyIfc * prop)
{
   CmmDecl::properties (prop);
   prop->add_pointer ("params", this->params);
   prop->add_pointer ("inner_declaration", this->inner_declaration);
}

void CmmTemplate::subitems (TreeIfc * tree)
{
   CmmDecl::subitems (tree);
   if (params != nullptr)
      tree->add ("params", params);
   if (inner_declaration != nullptr)
      tree->add ("inner_declaration", inner_declaration);
}

string CmmTemplate::type_name ()
{
   return "CmmTemplate";
}

void CmmTemplateParamSect::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
}

void CmmTemplateParamSect::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   for (CmmTemplateParam * subitem = first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string CmmTemplateParamSect::type_name ()
{
   return "CmmTemplateParamSect";
}

void CmmTemplateTypeParam::properties (PropertyIfc * prop)
{
   CmmTemplateParam::properties (prop);
   prop->add_pointer ("params", this->params);
   prop->add_bool ("a_class", this->a_class);
   prop->add_bool ("a_typename", this->a_typename);
   prop->add_bool ("a_variadic", this->a_variadic);
   prop->add_pointer ("simp_name", this->simp_name);
   prop->add_pointer ("default_type", this->default_type);
}

void CmmTemplateTypeParam::subitems (TreeIfc * tree)
{
   CmmTemplateParam::subitems (tree);
   if (params != nullptr)
      tree->add ("params", params);
   if (simp_name != nullptr)
      tree->add ("simp_name", simp_name);
   if (default_type != nullptr)
      tree->add ("default_type", default_type);
}

string CmmTemplateTypeParam::type_name ()
{
   return "CmmTemplateTypeParam";
}

void CmmTemplateNormalParam::properties (PropertyIfc * prop)
{
   CmmTemplateParam::properties (prop);
   prop->add_pointer ("type_spec", this->type_spec);
   prop->add_pointer ("declarator", this->declarator);
   prop->add_pointer ("init", this->init);
}

void CmmTemplateNormalParam::subitems (TreeIfc * tree)
{
   CmmTemplateParam::subitems (tree);
   if (type_spec != nullptr)
      tree->add ("type_spec", type_spec);
   if (declarator != nullptr)
      tree->add ("declarator", declarator);
   if (init != nullptr)
      tree->add ("init", init);
}

string CmmTemplateNormalParam::type_name ()
{
   return "CmmTemplateNormalParam";
}

void CmmTemplateArgSect::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
}

void CmmTemplateArgSect::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   for (CmmTemplateArg * subitem = first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string CmmTemplateArgSect::type_name ()
{
   return "CmmTemplateArgSect";
}

void CmmTemplateArg::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_pointer ("value", this->value);
}

void CmmTemplateArg::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   if (value != nullptr)
      tree->add ("value", value);
}

string CmmTemplateArg::type_name ()
{
   return "CmmTemplateArg";
}

void CmmTryStat::properties (PropertyIfc * prop)
{
   CmmStat::properties (prop);
   prop->add_pointer ("body", this->body);
   prop->add_pointer ("handlers", this->handlers);
}

void CmmTryStat::subitems (TreeIfc * tree)
{
   CmmStat::subitems (tree);
   if (body != nullptr)
      tree->add ("body", body);
   if (handlers != nullptr)
      tree->add ("handlers", handlers);
}

string CmmTryStat::type_name ()
{
   return "CmmTryStat";
}

void CmmHandlerSect::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
}

void CmmHandlerSect::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   for (CmmHandlerItem * subitem = first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string CmmHandlerSect::type_name ()
{
   return "CmmHandlerSect";
}

void CmmHandlerItem::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_pointer ("type_spec", this->type_spec);
   prop->add_pointer ("declarator", this->declarator);
   prop->add_bool ("dots", this->dots);
   prop->add_pointer ("body", this->body);
}

void CmmHandlerItem::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   if (type_spec != nullptr)
      tree->add ("type_spec", type_spec);
   if (declarator != nullptr)
      tree->add ("declarator", declarator);
   if (body != nullptr)
      tree->add ("body", body);
}

string CmmHandlerItem::type_name ()
{
   return "CmmHandlerItem";
}

void CmmThrowExpr::properties (PropertyIfc * prop)
{
   CmmUnaryExpr::properties (prop);
   prop->add_pointer ("inner_expr", this->inner_expr);
}

void CmmThrowExpr::subitems (TreeIfc * tree)
{
   CmmUnaryExpr::subitems (tree);
   if (inner_expr != nullptr)
      tree->add ("inner_expr", inner_expr);
}

string CmmThrowExpr::type_name ()
{
   return "CmmThrowExpr";
}

void CmmExceptionSect::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
}

void CmmExceptionSect::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   for (CmmExceptionItem * subitem = first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string CmmExceptionSect::type_name ()
{
   return "CmmExceptionSect";
}

void CmmExceptionItem::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_pointer ("type", this->type);
}

void CmmExceptionItem::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   if (type != nullptr)
      tree->add ("type", type);
}

string CmmExceptionItem::type_name ()
{
   return "CmmExceptionItem";
}

void CmmCastExpr::properties (PropertyIfc * prop)
{
   CmmExpr::properties (prop);
   prop->add_pointer ("left", this->left);
   prop->add_pointer ("right", this->right);
}

void CmmCastExpr::subitems (TreeIfc * tree)
{
   CmmExpr::subitems (tree);
   if (left != nullptr)
      tree->add ("left", left);
   if (right != nullptr)
      tree->add ("right", right);
}

string CmmCastExpr::type_name ()
{
   return "CmmCastExpr";
}

void CmmCommaExpr::properties (PropertyIfc * prop)
{
   CmmBinaryExpr::properties (prop);
}

void CmmCommaExpr::subitems (TreeIfc * tree)
{
   CmmBinaryExpr::subitems (tree);
}

string CmmCommaExpr::type_name ()
{
   return "CmmCommaExpr";
}

void CmmItem::insertBefore (CmmItem * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void CmmItem::insertAfter (CmmItem * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void CmmItem::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void CmmItemSect::syncItems ()
{
   items.clear ();
   for (CmmItem * p = first; p != nullptr; p = p->next) items.add (p);
}

void CmmItemSect::link_item (CmmItem * item, CmmItem * bef, CmmItem * aft)
{
   if (item == nullptr) return;
   item->prev = bef;
   item->next = aft;
   item->up = this;
   if (bef == nullptr) first = item;
   else bef->next = item;
   if (aft == nullptr) last = item;
   else aft->prev = item;
   syncItems ();
}

void CmmItemSect::insertFirst (CmmItem * item)
{
   link_item (item, nullptr, first);
}

void CmmItemSect::add (CmmItem * item)
{
   if (item == nullptr) return;
   item->prev = last;
   item->next = nullptr;
   item->up = this;
   if (last == nullptr) first = item;
   else last->next = item;
   last = item;
   items.add (item);
}

void CmmItemSect::removeItem (CmmItem * item)
{
   if (item == nullptr || item->up != this) return;
   if (item->prev == nullptr) first = item->next;
   else item->prev->next = item->next;
   if (item->next == nullptr) last = item->prev;
   else item->next->prev = item->prev;
   item->prev = nullptr;
   item->next = nullptr;
   item->up = nullptr;
   syncItems ();
}

void CmmItemSect::removeAll ()
{
   CmmItem * p = first;
   while (p != nullptr)
   {
      CmmItem * t = p;
      p = p->next;
      t->prev = nullptr;
      t->next = nullptr;
      t->up = nullptr;
      delete t;
   }
   first = nullptr;
   last = nullptr;
   items.clear ();
}

void CmmTemplateParam::insertBefore (CmmTemplateParam * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void CmmTemplateParam::insertAfter (CmmTemplateParam * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void CmmTemplateParam::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void CmmStringCont::syncItems ()
{
   items.clear ();
   for (CmmStringItem * p = first; p != nullptr; p = p->next) items.add (p);
}

void CmmStringCont::link_item (CmmStringItem * item, CmmStringItem * bef, CmmStringItem * aft)
{
   if (item == nullptr) return;
   item->prev = bef;
   item->next = aft;
   item->up = this;
   if (bef == nullptr) first = item;
   else bef->next = item;
   if (aft == nullptr) last = item;
   else aft->prev = item;
   syncItems ();
}

void CmmStringCont::insertFirst (CmmStringItem * item)
{
   link_item (item, nullptr, first);
}

void CmmStringCont::add (CmmStringItem * item)
{
   if (item == nullptr) return;
   item->prev = last;
   item->next = nullptr;
   item->up = this;
   if (last == nullptr) first = item;
   else last->next = item;
   last = item;
   items.add (item);
}

void CmmStringCont::removeItem (CmmStringItem * item)
{
   if (item == nullptr || item->up != this) return;
   if (item->prev == nullptr) first = item->next;
   else item->prev->next = item->next;
   if (item->next == nullptr) last = item->prev;
   else item->next->prev = item->prev;
   item->prev = nullptr;
   item->next = nullptr;
   item->up = nullptr;
   syncItems ();
}

void CmmStringCont::removeAll ()
{
   CmmStringItem * p = first;
   while (p != nullptr)
   {
      CmmStringItem * t = p;
      p = p->next;
      t->prev = nullptr;
      t->next = nullptr;
      t->up = nullptr;
      delete t;
   }
   first = nullptr;
   last = nullptr;
   items.clear ();
}

void CmmStringItem::insertBefore (CmmStringItem * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void CmmStringItem::insertAfter (CmmStringItem * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void CmmStringItem::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void CmmNewTypeId::syncItems ()
{
   items.clear ();
   for (CmmNewArrayLimit * p = first; p != nullptr; p = p->next) items.add (p);
}

void CmmNewTypeId::link_item (CmmNewArrayLimit * item, CmmNewArrayLimit * bef, CmmNewArrayLimit * aft)
{
   if (item == nullptr) return;
   item->prev = bef;
   item->next = aft;
   item->up = this;
   if (bef == nullptr) first = item;
   else bef->next = item;
   if (aft == nullptr) last = item;
   else aft->prev = item;
   syncItems ();
}

void CmmNewTypeId::insertFirst (CmmNewArrayLimit * item)
{
   link_item (item, nullptr, first);
}

void CmmNewTypeId::add (CmmNewArrayLimit * item)
{
   if (item == nullptr) return;
   item->prev = last;
   item->next = nullptr;
   item->up = this;
   if (last == nullptr) first = item;
   else last->next = item;
   last = item;
   items.add (item);
}

void CmmNewTypeId::removeItem (CmmNewArrayLimit * item)
{
   if (item == nullptr || item->up != this) return;
   if (item->prev == nullptr) first = item->next;
   else item->prev->next = item->next;
   if (item->next == nullptr) last = item->prev;
   else item->next->prev = item->prev;
   item->prev = nullptr;
   item->next = nullptr;
   item->up = nullptr;
   syncItems ();
}

void CmmNewTypeId::removeAll ()
{
   CmmNewArrayLimit * p = first;
   while (p != nullptr)
   {
      CmmNewArrayLimit * t = p;
      p = p->next;
      t->prev = nullptr;
      t->next = nullptr;
      t->up = nullptr;
      delete t;
   }
   first = nullptr;
   last = nullptr;
   items.clear ();
}

void CmmNewArrayLimit::insertBefore (CmmNewArrayLimit * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void CmmNewArrayLimit::insertAfter (CmmNewArrayLimit * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void CmmNewArrayLimit::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void CmmPtrSpecifier::insertBefore (CmmPtrSpecifier * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void CmmPtrSpecifier::insertAfter (CmmPtrSpecifier * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void CmmPtrSpecifier::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void CmmPtrSpecifierSect::syncItems ()
{
   items.clear ();
   for (CmmPtrSpecifier * p = first; p != nullptr; p = p->next) items.add (p);
}

void CmmPtrSpecifierSect::link_item (CmmPtrSpecifier * item, CmmPtrSpecifier * bef, CmmPtrSpecifier * aft)
{
   if (item == nullptr) return;
   item->prev = bef;
   item->next = aft;
   item->up = this;
   if (bef == nullptr) first = item;
   else bef->next = item;
   if (aft == nullptr) last = item;
   else aft->prev = item;
   syncItems ();
}

void CmmPtrSpecifierSect::insertFirst (CmmPtrSpecifier * item)
{
   link_item (item, nullptr, first);
}

void CmmPtrSpecifierSect::add (CmmPtrSpecifier * item)
{
   if (item == nullptr) return;
   item->prev = last;
   item->next = nullptr;
   item->up = this;
   if (last == nullptr) first = item;
   else last->next = item;
   last = item;
   items.add (item);
}

void CmmPtrSpecifierSect::removeItem (CmmPtrSpecifier * item)
{
   if (item == nullptr || item->up != this) return;
   if (item->prev == nullptr) first = item->next;
   else item->prev->next = item->next;
   if (item->next == nullptr) last = item->prev;
   else item->next->prev = item->prev;
   item->prev = nullptr;
   item->next = nullptr;
   item->up = nullptr;
   syncItems ();
}

void CmmPtrSpecifierSect::removeAll ()
{
   CmmPtrSpecifier * p = first;
   while (p != nullptr)
   {
      CmmPtrSpecifier * t = p;
      p = p->next;
      t->prev = nullptr;
      t->next = nullptr;
      t->up = nullptr;
      delete t;
   }
   first = nullptr;
   last = nullptr;
   items.clear ();
}

void CmmInitItem::insertBefore (CmmInitItem * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void CmmInitItem::insertAfter (CmmInitItem * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void CmmInitItem::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void CmmInitList::syncItems ()
{
   items.clear ();
   for (CmmInitItem * p = first; p != nullptr; p = p->next) items.add (p);
}

void CmmInitList::link_item (CmmInitItem * item, CmmInitItem * bef, CmmInitItem * aft)
{
   if (item == nullptr) return;
   item->prev = bef;
   item->next = aft;
   item->up = this;
   if (bef == nullptr) first = item;
   else bef->next = item;
   if (aft == nullptr) last = item;
   else aft->prev = item;
   syncItems ();
}

void CmmInitList::insertFirst (CmmInitItem * item)
{
   link_item (item, nullptr, first);
}

void CmmInitList::add (CmmInitItem * item)
{
   if (item == nullptr) return;
   item->prev = last;
   item->next = nullptr;
   item->up = this;
   if (last == nullptr) first = item;
   else last->next = item;
   last = item;
   items.add (item);
}

void CmmInitList::removeItem (CmmInitItem * item)
{
   if (item == nullptr || item->up != this) return;
   if (item->prev == nullptr) first = item->next;
   else item->prev->next = item->next;
   if (item->next == nullptr) last = item->prev;
   else item->next->prev = item->prev;
   item->prev = nullptr;
   item->next = nullptr;
   item->up = nullptr;
   syncItems ();
}

void CmmInitList::removeAll ()
{
   CmmInitItem * p = first;
   while (p != nullptr)
   {
      CmmInitItem * t = p;
      p = p->next;
      t->prev = nullptr;
      t->next = nullptr;
      t->up = nullptr;
      delete t;
   }
   first = nullptr;
   last = nullptr;
   items.clear ();
}

void CmmAttr::insertBefore (CmmAttr * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void CmmAttr::insertAfter (CmmAttr * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void CmmAttr::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void CmmAttrGroup::syncItems ()
{
   items.clear ();
   for (CmmAttr * p = first; p != nullptr; p = p->next) items.add (p);
}

void CmmAttrGroup::link_item (CmmAttr * item, CmmAttr * bef, CmmAttr * aft)
{
   if (item == nullptr) return;
   item->prev = bef;
   item->next = aft;
   item->up = this;
   if (bef == nullptr) first = item;
   else bef->next = item;
   if (aft == nullptr) last = item;
   else aft->prev = item;
   syncItems ();
}

void CmmAttrGroup::insertFirst (CmmAttr * item)
{
   link_item (item, nullptr, first);
}

void CmmAttrGroup::add (CmmAttr * item)
{
   if (item == nullptr) return;
   item->prev = last;
   item->next = nullptr;
   item->up = this;
   if (last == nullptr) first = item;
   else last->next = item;
   last = item;
   items.add (item);
}

void CmmAttrGroup::removeItem (CmmAttr * item)
{
   if (item == nullptr || item->up != this) return;
   if (item->prev == nullptr) first = item->next;
   else item->prev->next = item->next;
   if (item->next == nullptr) last = item->prev;
   else item->next->prev = item->prev;
   item->prev = nullptr;
   item->next = nullptr;
   item->up = nullptr;
   syncItems ();
}

void CmmAttrGroup::removeAll ()
{
   CmmAttr * p = first;
   while (p != nullptr)
   {
      CmmAttr * t = p;
      p = p->next;
      t->prev = nullptr;
      t->next = nullptr;
      t->up = nullptr;
      delete t;
   }
   first = nullptr;
   last = nullptr;
   items.clear ();
}

void CmmAttrGroup::insertBefore (CmmAttrGroup * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void CmmAttrGroup::insertAfter (CmmAttrGroup * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void CmmAttrGroup::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void CmmAttrSect::syncItems ()
{
   items.clear ();
   for (CmmAttrGroup * p = first; p != nullptr; p = p->next) items.add (p);
}

void CmmAttrSect::link_item (CmmAttrGroup * item, CmmAttrGroup * bef, CmmAttrGroup * aft)
{
   if (item == nullptr) return;
   item->prev = bef;
   item->next = aft;
   item->up = this;
   if (bef == nullptr) first = item;
   else bef->next = item;
   if (aft == nullptr) last = item;
   else aft->prev = item;
   syncItems ();
}

void CmmAttrSect::insertFirst (CmmAttrGroup * item)
{
   link_item (item, nullptr, first);
}

void CmmAttrSect::add (CmmAttrGroup * item)
{
   if (item == nullptr) return;
   item->prev = last;
   item->next = nullptr;
   item->up = this;
   if (last == nullptr) first = item;
   else last->next = item;
   last = item;
   items.add (item);
}

void CmmAttrSect::removeItem (CmmAttrGroup * item)
{
   if (item == nullptr || item->up != this) return;
   if (item->prev == nullptr) first = item->next;
   else item->prev->next = item->next;
   if (item->next == nullptr) last = item->prev;
   else item->next->prev = item->prev;
   item->prev = nullptr;
   item->next = nullptr;
   item->up = nullptr;
   syncItems ();
}

void CmmAttrSect::removeAll ()
{
   CmmAttrGroup * p = first;
   while (p != nullptr)
   {
      CmmAttrGroup * t = p;
      p = p->next;
      t->prev = nullptr;
      t->next = nullptr;
      t->up = nullptr;
      delete t;
   }
   first = nullptr;
   last = nullptr;
   items.clear ();
}

void CmmEnumSect::syncItems ()
{
   items.clear ();
   for (CmmEnumItem * p = first; p != nullptr; p = p->next) items.add (p);
}

void CmmEnumSect::link_item (CmmEnumItem * item, CmmEnumItem * bef, CmmEnumItem * aft)
{
   if (item == nullptr) return;
   item->prev = bef;
   item->next = aft;
   item->up = this;
   if (bef == nullptr) first = item;
   else bef->next = item;
   if (aft == nullptr) last = item;
   else aft->prev = item;
   syncItems ();
}

void CmmEnumSect::insertFirst (CmmEnumItem * item)
{
   link_item (item, nullptr, first);
}

void CmmEnumSect::add (CmmEnumItem * item)
{
   if (item == nullptr) return;
   item->prev = last;
   item->next = nullptr;
   item->up = this;
   if (last == nullptr) first = item;
   else last->next = item;
   last = item;
   items.add (item);
}

void CmmEnumSect::removeItem (CmmEnumItem * item)
{
   if (item == nullptr || item->up != this) return;
   if (item->prev == nullptr) first = item->next;
   else item->prev->next = item->next;
   if (item->next == nullptr) last = item->prev;
   else item->next->prev = item->prev;
   item->prev = nullptr;
   item->next = nullptr;
   item->up = nullptr;
   syncItems ();
}

void CmmEnumSect::removeAll ()
{
   CmmEnumItem * p = first;
   while (p != nullptr)
   {
      CmmEnumItem * t = p;
      p = p->next;
      t->prev = nullptr;
      t->next = nullptr;
      t->up = nullptr;
      delete t;
   }
   first = nullptr;
   last = nullptr;
   items.clear ();
}

void CmmEnumItem::insertBefore (CmmEnumItem * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void CmmEnumItem::insertAfter (CmmEnumItem * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void CmmEnumItem::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void CmmBaseSect::syncItems ()
{
   items.clear ();
   for (CmmBaseItem * p = first; p != nullptr; p = p->next) items.add (p);
}

void CmmBaseSect::link_item (CmmBaseItem * item, CmmBaseItem * bef, CmmBaseItem * aft)
{
   if (item == nullptr) return;
   item->prev = bef;
   item->next = aft;
   item->up = this;
   if (bef == nullptr) first = item;
   else bef->next = item;
   if (aft == nullptr) last = item;
   else aft->prev = item;
   syncItems ();
}

void CmmBaseSect::insertFirst (CmmBaseItem * item)
{
   link_item (item, nullptr, first);
}

void CmmBaseSect::add (CmmBaseItem * item)
{
   if (item == nullptr) return;
   item->prev = last;
   item->next = nullptr;
   item->up = this;
   if (last == nullptr) first = item;
   else last->next = item;
   last = item;
   items.add (item);
}

void CmmBaseSect::removeItem (CmmBaseItem * item)
{
   if (item == nullptr || item->up != this) return;
   if (item->prev == nullptr) first = item->next;
   else item->prev->next = item->next;
   if (item->next == nullptr) last = item->prev;
   else item->next->prev = item->prev;
   item->prev = nullptr;
   item->next = nullptr;
   item->up = nullptr;
   syncItems ();
}

void CmmBaseSect::removeAll ()
{
   CmmBaseItem * p = first;
   while (p != nullptr)
   {
      CmmBaseItem * t = p;
      p = p->next;
      t->prev = nullptr;
      t->next = nullptr;
      t->up = nullptr;
      delete t;
   }
   first = nullptr;
   last = nullptr;
   items.clear ();
}

void CmmBaseItem::insertBefore (CmmBaseItem * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void CmmBaseItem::insertAfter (CmmBaseItem * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void CmmBaseItem::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void CmmCtorInitializer::syncItems ()
{
   items.clear ();
   for (CmmMemberInitializer * p = first; p != nullptr; p = p->next) items.add (p);
}

void CmmCtorInitializer::link_item (CmmMemberInitializer * item, CmmMemberInitializer * bef, CmmMemberInitializer * aft)
{
   if (item == nullptr) return;
   item->prev = bef;
   item->next = aft;
   item->up = this;
   if (bef == nullptr) first = item;
   else bef->next = item;
   if (aft == nullptr) last = item;
   else aft->prev = item;
   syncItems ();
}

void CmmCtorInitializer::insertFirst (CmmMemberInitializer * item)
{
   link_item (item, nullptr, first);
}

void CmmCtorInitializer::add (CmmMemberInitializer * item)
{
   if (item == nullptr) return;
   item->prev = last;
   item->next = nullptr;
   item->up = this;
   if (last == nullptr) first = item;
   else last->next = item;
   last = item;
   items.add (item);
}

void CmmCtorInitializer::removeItem (CmmMemberInitializer * item)
{
   if (item == nullptr || item->up != this) return;
   if (item->prev == nullptr) first = item->next;
   else item->prev->next = item->next;
   if (item->next == nullptr) last = item->prev;
   else item->next->prev = item->prev;
   item->prev = nullptr;
   item->next = nullptr;
   item->up = nullptr;
   syncItems ();
}

void CmmCtorInitializer::removeAll ()
{
   CmmMemberInitializer * p = first;
   while (p != nullptr)
   {
      CmmMemberInitializer * t = p;
      p = p->next;
      t->prev = nullptr;
      t->next = nullptr;
      t->up = nullptr;
      delete t;
   }
   first = nullptr;
   last = nullptr;
   items.clear ();
}

void CmmMemberInitializer::insertBefore (CmmMemberInitializer * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void CmmMemberInitializer::insertAfter (CmmMemberInitializer * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void CmmMemberInitializer::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void CmmTemplateParamSect::syncItems ()
{
   items.clear ();
   for (CmmTemplateParam * p = first; p != nullptr; p = p->next) items.add (p);
}

void CmmTemplateParamSect::link_item (CmmTemplateParam * item, CmmTemplateParam * bef, CmmTemplateParam * aft)
{
   if (item == nullptr) return;
   item->prev = bef;
   item->next = aft;
   item->up = this;
   if (bef == nullptr) first = item;
   else bef->next = item;
   if (aft == nullptr) last = item;
   else aft->prev = item;
   syncItems ();
}

void CmmTemplateParamSect::insertFirst (CmmTemplateParam * item)
{
   link_item (item, nullptr, first);
}

void CmmTemplateParamSect::add (CmmTemplateParam * item)
{
   if (item == nullptr) return;
   item->prev = last;
   item->next = nullptr;
   item->up = this;
   if (last == nullptr) first = item;
   else last->next = item;
   last = item;
   items.add (item);
}

void CmmTemplateParamSect::removeItem (CmmTemplateParam * item)
{
   if (item == nullptr || item->up != this) return;
   if (item->prev == nullptr) first = item->next;
   else item->prev->next = item->next;
   if (item->next == nullptr) last = item->prev;
   else item->next->prev = item->prev;
   item->prev = nullptr;
   item->next = nullptr;
   item->up = nullptr;
   syncItems ();
}

void CmmTemplateParamSect::removeAll ()
{
   CmmTemplateParam * p = first;
   while (p != nullptr)
   {
      CmmTemplateParam * t = p;
      p = p->next;
      t->prev = nullptr;
      t->next = nullptr;
      t->up = nullptr;
      delete t;
   }
   first = nullptr;
   last = nullptr;
   items.clear ();
}

void CmmTemplateArgSect::syncItems ()
{
   items.clear ();
   for (CmmTemplateArg * p = first; p != nullptr; p = p->next) items.add (p);
}

void CmmTemplateArgSect::link_item (CmmTemplateArg * item, CmmTemplateArg * bef, CmmTemplateArg * aft)
{
   if (item == nullptr) return;
   item->prev = bef;
   item->next = aft;
   item->up = this;
   if (bef == nullptr) first = item;
   else bef->next = item;
   if (aft == nullptr) last = item;
   else aft->prev = item;
   syncItems ();
}

void CmmTemplateArgSect::insertFirst (CmmTemplateArg * item)
{
   link_item (item, nullptr, first);
}

void CmmTemplateArgSect::add (CmmTemplateArg * item)
{
   if (item == nullptr) return;
   item->prev = last;
   item->next = nullptr;
   item->up = this;
   if (last == nullptr) first = item;
   else last->next = item;
   last = item;
   items.add (item);
}

void CmmTemplateArgSect::removeItem (CmmTemplateArg * item)
{
   if (item == nullptr || item->up != this) return;
   if (item->prev == nullptr) first = item->next;
   else item->prev->next = item->next;
   if (item->next == nullptr) last = item->prev;
   else item->next->prev = item->prev;
   item->prev = nullptr;
   item->next = nullptr;
   item->up = nullptr;
   syncItems ();
}

void CmmTemplateArgSect::removeAll ()
{
   CmmTemplateArg * p = first;
   while (p != nullptr)
   {
      CmmTemplateArg * t = p;
      p = p->next;
      t->prev = nullptr;
      t->next = nullptr;
      t->up = nullptr;
      delete t;
   }
   first = nullptr;
   last = nullptr;
   items.clear ();
}

void CmmTemplateArg::insertBefore (CmmTemplateArg * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void CmmTemplateArg::insertAfter (CmmTemplateArg * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void CmmTemplateArg::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void CmmHandlerSect::syncItems ()
{
   items.clear ();
   for (CmmHandlerItem * p = first; p != nullptr; p = p->next) items.add (p);
}

void CmmHandlerSect::link_item (CmmHandlerItem * item, CmmHandlerItem * bef, CmmHandlerItem * aft)
{
   if (item == nullptr) return;
   item->prev = bef;
   item->next = aft;
   item->up = this;
   if (bef == nullptr) first = item;
   else bef->next = item;
   if (aft == nullptr) last = item;
   else aft->prev = item;
   syncItems ();
}

void CmmHandlerSect::insertFirst (CmmHandlerItem * item)
{
   link_item (item, nullptr, first);
}

void CmmHandlerSect::add (CmmHandlerItem * item)
{
   if (item == nullptr) return;
   item->prev = last;
   item->next = nullptr;
   item->up = this;
   if (last == nullptr) first = item;
   else last->next = item;
   last = item;
   items.add (item);
}

void CmmHandlerSect::removeItem (CmmHandlerItem * item)
{
   if (item == nullptr || item->up != this) return;
   if (item->prev == nullptr) first = item->next;
   else item->prev->next = item->next;
   if (item->next == nullptr) last = item->prev;
   else item->next->prev = item->prev;
   item->prev = nullptr;
   item->next = nullptr;
   item->up = nullptr;
   syncItems ();
}

void CmmHandlerSect::removeAll ()
{
   CmmHandlerItem * p = first;
   while (p != nullptr)
   {
      CmmHandlerItem * t = p;
      p = p->next;
      t->prev = nullptr;
      t->next = nullptr;
      t->up = nullptr;
      delete t;
   }
   first = nullptr;
   last = nullptr;
   items.clear ();
}

void CmmHandlerItem::insertBefore (CmmHandlerItem * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void CmmHandlerItem::insertAfter (CmmHandlerItem * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void CmmHandlerItem::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void CmmExceptionSect::syncItems ()
{
   items.clear ();
   for (CmmExceptionItem * p = first; p != nullptr; p = p->next) items.add (p);
}

void CmmExceptionSect::link_item (CmmExceptionItem * item, CmmExceptionItem * bef, CmmExceptionItem * aft)
{
   if (item == nullptr) return;
   item->prev = bef;
   item->next = aft;
   item->up = this;
   if (bef == nullptr) first = item;
   else bef->next = item;
   if (aft == nullptr) last = item;
   else aft->prev = item;
   syncItems ();
}

void CmmExceptionSect::insertFirst (CmmExceptionItem * item)
{
   link_item (item, nullptr, first);
}

void CmmExceptionSect::add (CmmExceptionItem * item)
{
   if (item == nullptr) return;
   item->prev = last;
   item->next = nullptr;
   item->up = this;
   if (last == nullptr) first = item;
   else last->next = item;
   last = item;
   items.add (item);
}

void CmmExceptionSect::removeItem (CmmExceptionItem * item)
{
   if (item == nullptr || item->up != this) return;
   if (item->prev == nullptr) first = item->next;
   else item->prev->next = item->next;
   if (item->next == nullptr) last = item->prev;
   else item->next->prev = item->prev;
   item->prev = nullptr;
   item->next = nullptr;
   item->up = nullptr;
   syncItems ();
}

void CmmExceptionSect::removeAll ()
{
   CmmExceptionItem * p = first;
   while (p != nullptr)
   {
      CmmExceptionItem * t = p;
      p = p->next;
      t->prev = nullptr;
      t->next = nullptr;
      t->up = nullptr;
      delete t;
   }
   first = nullptr;
   last = nullptr;
   items.clear ();
}

void CmmExceptionItem::insertBefore (CmmExceptionItem * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void CmmExceptionItem::insertAfter (CmmExceptionItem * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void CmmExceptionItem::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

CLOSE_NAMESPACE
