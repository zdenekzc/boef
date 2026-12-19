#include "pas_parser.hpp"

OPEN_NAMESPACE

const unsigned char set_0 [15] = {62, 41, 0, 44, 0, 2, 0, 64, 64, 1, 0, 2, 8, 128, 0};
// set_0 :  IDENT NUMBER REAL_NUMBER CHAR_LITERAL STRING_LITERAL ( + - @ [ ^ default inherited nil not read string write

const unsigned char set_1 [15] = {0, 65, 0, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
// set_1 :  ( . [ ^

const unsigned char set_2 [15] = {2, 1, 0, 0, 0, 2, 0, 64, 0, 0, 0, 2, 0, 128, 0};
// set_2 :  IDENT ( default inherited read write

const unsigned char set_3 [15] = {0, 4, 1, 128, 2, 8, 0, 0, 32, 0, 0, 128, 1, 0, 0};
// set_3 :  * / and as div mod shl shr

const unsigned char set_4 [15] = {0, 40, 0, 0, 0, 0, 0, 0, 0, 16, 0, 0, 0, 0, 1};
// set_4 :  + - or xor

const unsigned char set_5 [15] = {0, 0, 240, 3, 0, 0, 0, 32, 4, 0, 0, 0, 0, 0, 0};
// set_5 :  < <= <> = > >= in is

const unsigned char set_6 [15] = {62, 41, 8, 44, 24, 2, 64, 70, 64, 1, 0, 19, 72, 224, 0};
// set_6 :  IDENT NUMBER REAL_NUMBER CHAR_LITERAL STRING_LITERAL ( + - ; @ [ ^ begin case default for goto if inherited nil not raise read repeat string try while with write

const unsigned char set_7 [15] = {2, 0, 0, 0, 68, 5, 1, 1, 0, 0, 246, 0, 0, 0, 0};
// set_7 :  IDENT automated class constructor destructor end function private procedure property protected public published

const unsigned char set_8 [15] = {0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 226, 0, 0, 0, 0};
// set_8 :  automated private protected public published

const unsigned char set_9 [15] = {2, 0, 0, 0, 64, 5, 0, 1, 0, 0, 20, 0, 0, 0, 0};
// set_9 :  IDENT class constructor destructor function procedure property

const unsigned char set_10 [15] = {0, 0, 0, 0, 64, 5, 0, 1, 0, 0, 4, 0, 0, 0, 0};
// set_10 :  class constructor destructor function procedure

const unsigned char set_11 [15] = {0, 0, 0, 64, 0, 64, 0, 0, 0, 64, 0, 0, 0, 16, 0};
// set_11 :  abstract dynamic override virtual

const unsigned char set_12 [15] = {0, 0, 0, 0, 32, 0, 0, 0, 0, 0, 1, 40, 2, 0, 0};
// set_12 :  cdecl pascal register safecall stdcall

const unsigned char set_13 [15] = {0, 0, 0, 0, 200, 5, 0, 1, 9, 0, 4, 0, 128, 8, 0};
// set_13 :  begin class const constructor destructor function inline label procedure type var

const unsigned char set_14 [15] = {0, 0, 0, 0, 192, 5, 0, 1, 0, 0, 4, 0, 128, 8, 0};
// set_14 :  class const constructor destructor function procedure type var

const unsigned char set_15 [15] = {0, 0, 0, 0, 192, 5, 0, 1, 8, 0, 4, 0, 128, 8, 0};
// set_15 :  class const constructor destructor function label procedure type var


TLabelIdent * PasParser::parse_label_ident ()
{

      TLabelIdent * result = new TLabelIdent;
      storeLocation (result);
      stack_push (result);
      if (isSymbol (IDENT))
      {
         result->id = readIdent ();
      }
      else if (isSymbol (NUMBER))
      {
         result->num = readNumber ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

TQualName * PasParser::parse_qualified_name ()
{

      TQualName * result = new TQualName;
      storeLocation (result);
      stack_push (result);
      result->id = readIdent ();
      while (isSymbol (LITERAL_7))
      {
         result->add (parse_cont_name ());
         stack_pop ();
      }
      return result;
}

TContName * PasParser::parse_cont_name ()
{

      TContName * result = new TContName;
      storeLocation (result);
      stack_push (result);
      checkSymbol (LITERAL_7);
      result->id = readIdent ();
      return result;
}

TType * PasParser::parse_ifc_type ()
{

      TType * result = NULL;
      result = parse_simple_alias_type ();
      return result;
}

TType * PasParser::parse_param_type ()
{

      TType * result = NULL;
      if (isSymbol (IDENT))
      {
         result = parse_simple_alias_type ();
      }
      else if (isSymbol (KEYWORD_string))
      {
         result = parse_simple_string_type ();
      }
      else if (isSymbol (KEYWORD_file))
      {
         result = parse_simple_file_type ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

TType * PasParser::parse_result_type ()
{

      TType * result = NULL;
      if (isSymbol (IDENT))
      {
         result = parse_simple_alias_type ();
      }
      else if (isSymbol (KEYWORD_string))
      {
         result = parse_simple_string_type ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

TAliasType * PasParser::parse_simple_alias_type ()
{

      TAliasType * result = new TAliasType;
      storeLocation (result);
      stack_push (result);
      result->alias_name = parse_qualified_name ();
      stack_pop ();
      return result;
}

TStringType * PasParser::parse_simple_string_type ()
{

      TStringType * result = new TStringType;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_string);
      return result;
}

TFileType * PasParser::parse_simple_file_type ()
{

      TFileType * result = new TFileType;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_file);
      return result;
}

TInxItem * PasParser::parse_index_expr_item ()
{

      TInxItem * result = new TInxItem;
      storeLocation (result);
      stack_push (result);
      result->value = parse_expr ();
      stack_pop ();
      return result;
}

TInxList * PasParser::parse_index_expr_list ()
{

      TInxList * result = new TInxList;
      storeLocation (result);
      stack_push (result);
      result->add (parse_index_expr_item ());
      stack_pop ();
      while (isSymbol (LITERAL_5))
      {
         checkSymbol (LITERAL_5);
         result->add (parse_index_expr_item ());
         stack_pop ();
      }
      return result;
}

TArgItem * PasParser::parse_arg_item ()
{

      TArgItem * result = new TArgItem;
      storeLocation (result);
      stack_push (result);
      result->value = parse_expr ();
      stack_pop ();
      if (isSymbol (LITERAL_10))
      {
         checkSymbol (LITERAL_10);
         result->width = parse_expr ();
         stack_pop ();
         if (isSymbol (LITERAL_10))
         {
            checkSymbol (LITERAL_10);
            result->digits = parse_expr ();
            stack_pop ();
         }
      }
      return result;
}

TArgSect * PasParser::parse_arg_list ()
{

      TArgSect * result = new TArgSect;
      storeLocation (result);
      stack_push (result);
      result->add (parse_arg_item ());
      stack_pop ();
      while (isSymbol (LITERAL_5))
      {
         checkSymbol (LITERAL_5);
         result->add (parse_arg_item ());
         stack_pop ();
      }
      return result;
}

TElemSect * PasParser::parse_elem_sect ()
{

      TElemSect * result = new TElemSect;
      storeLocation (result);
      stack_push (result);
      result->add (parse_elem_item ());
      stack_pop ();
      while (isSymbol (LITERAL_5))
      {
         checkSymbol (LITERAL_5);
         result->add (parse_elem_item ());
         stack_pop ();
      }
      return result;
}

TElemItem * PasParser::parse_elem_item ()
{

      TElemItem * result = new TElemItem;
      storeLocation (result);
      stack_push (result);
      result->low = parse_expr ();
      stack_pop ();
      if (isSymbol (LITERAL_8))
      {
         checkSymbol (LITERAL_8);
         result->high = parse_expr ();
         stack_pop ();
      }
      return result;
}

TStructItem * PasParser::parse_struct_item ()
{

      TStructItem * result = new TStructItem;
      storeLocation (result);
      stack_push (result);
      result->name = readIdent ();
      checkSymbol (LITERAL_10);
      result->value = parse_expr ();
      stack_pop ();
      return result;
}

TStructSect * PasParser::parse_struct_sect ()
{

      TStructSect * result = new TStructSect;
      storeLocation (result);
      stack_push (result);
      result->add (parse_struct_item ());
      stack_pop ();
      while (isSymbol (LITERAL_12))
      {
         checkSymbol (LITERAL_12);
         if (isSymbol (IDENT))
         {
            result->add (parse_struct_item ());
            stack_pop ();
         }
      }
      return result;
}

TIdentExpr * PasParser::parse_ident_expr ()
{

      TIdentExpr * result = new TIdentExpr;
      result->fce = IdentExp;
      storeLocation (result);
      stack_push (result);
      result->name = readIdent ();
      on_ident_expr (result);
      return result;
}

TIntValueExpr * PasParser::parse_int_value_expr ()
{

      TIntValueExpr * result = new TIntValueExpr;
      storeLocation (result);
      stack_push (result);
      result->value = readNumber ();
      return result;
}

TFltValueExpr * PasParser::parse_float_value_expr ()
{

      TFltValueExpr * result = new TFltValueExpr;
      storeLocation (result);
      stack_push (result);
      result->value = readReal ();
      return result;
}

TStrValueExpr * PasParser::parse_string_value_expr ()
{

      TStrValueExpr * result = new TStrValueExpr;
      storeLocation (result);
      stack_push (result);
      result->value = readQuotedString ();
      return result;
}

TStrValueExpr * PasParser::parse_char_value_expr ()
{

      TStrValueExpr * result = new TStrValueExpr;
      storeLocation (result);
      stack_push (result);
      result->value = readQuotedCharAsString ();
      return result;
}

TNilExpr * PasParser::parse_nil_expr ()
{

      TNilExpr * result = new TNilExpr;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_nil);
      return result;
}

TStructExpr * PasParser::parse_sub_expr ()
{

      TStructExpr * result = new TStructExpr;
      storeLocation (result);
      stack_push (result);
      checkSymbol (LITERAL_1);
      if (isSymbol (IDENT) && test_1 ())
      {
         result->fields = parse_struct_sect ();
         stack_pop ();
      }
      else if (testSymbols (set_0))
      {
         result->value = parse_expr ();
         stack_pop ();
         while (isSymbol (LITERAL_5))
         {
            checkSymbol (LITERAL_5);
            result->add (parse_expr ());
            stack_pop ();
         }
      }
      else {
         stop ("Unexpected token");
      }
      checkSymbol (LITERAL_2);
      return result;
}

TCtrlCharExpr * PasParser::parse_ctrl_char_expr ()
{

      TCtrlCharExpr * result = new TCtrlCharExpr;
      storeLocation (result);
      stack_push (result);
      checkSymbol (LITERAL_22);
      result->value = readIdent ();
      return result;
}

TNotExpr * PasParser::parse_not_expr ()
{

      TNotExpr * result = new TNotExpr;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_not);
      result->param = parse_factor ();
      stack_pop ();
      return result;
}

TPlusExpr * PasParser::parse_plus_expr ()
{

      TPlusExpr * result = new TPlusExpr;
      storeLocation (result);
      stack_push (result);
      checkSymbol (LITERAL_4);
      result->param = parse_factor ();
      stack_pop ();
      return result;
}

TMinusExpr * PasParser::parse_minus_expr ()
{

      TMinusExpr * result = new TMinusExpr;
      storeLocation (result);
      stack_push (result);
      checkSymbol (LITERAL_6);
      result->param = parse_factor ();
      stack_pop ();
      return result;
}

TAdrExpr * PasParser::parse_adr_expr ()
{

      TAdrExpr * result = new TAdrExpr;
      storeLocation (result);
      stack_push (result);
      checkSymbol (LITERAL_19);
      result->param = parse_factor ();
      stack_pop ();
      return result;
}

TSetExpr * PasParser::parse_set_expr ()
{

      TSetExpr * result = new TSetExpr;
      storeLocation (result);
      stack_push (result);
      checkSymbol (LITERAL_20);
      if (testSymbols (set_0))
      {
         result->list = parse_elem_sect ();
         stack_pop ();
      }
      checkSymbol (LITERAL_21);
      return result;
}

TSuperExpr * PasParser::parse_super_expr ()
{

      TSuperExpr * result = new TSuperExpr;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_inherited);
      if (isSymbol (IDENT))
      {
         result->name = readIdent ();
      }
      return result;
}

TDirectiveExpr * PasParser::parse_directive_expr ()
{

      TDirectiveExpr * result = new TDirectiveExpr;
      result->fce = DirectiveExp;
      storeLocation (result);
      stack_push (result);
      if (isSymbol (KEYWORD_read))
      {
         checkSymbol (KEYWORD_read);
         result->directive = ReadDirective;
      }
      else if (isSymbol (KEYWORD_write))
      {
         checkSymbol (KEYWORD_write);
         result->directive = WriteDirective;
      }
      else if (isSymbol (KEYWORD_default))
      {
         checkSymbol (KEYWORD_default);
         result->directive = DefaultDirective;
      }
      else {
         stop ("Unexpected token");
      }
      on_directive_expr (result);
      return result;
}

TStringExpr * PasParser::parse_string_type_expr ()
{

      TStringExpr * result = new TStringExpr;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_string);
      checkSymbol (LITERAL_1);
      result->param = parse_expr ();
      stack_pop ();
      checkSymbol (LITERAL_2);
      return result;
}

TExpr * PasParser::parse_variable ()
{

      TExpr * result = NULL;
      if (isSymbol (IDENT))
      {
         result = parse_ident_expr ();
      }
      else if (isSymbol (KEYWORD_default) || isSymbol (KEYWORD_read) || isSymbol (KEYWORD_write))
      {
         result = parse_directive_expr ();
      }
      else if (isSymbol (LITERAL_1))
      {
         result = parse_sub_expr ();
      }
      else if (isSymbol (KEYWORD_inherited))
      {
         result = parse_super_expr ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

TExpr * PasParser::parse_reference ()
{

      TExpr * result = NULL;
      result = parse_variable ();
      while (isSymbol (LITERAL_20) || isSymbol (LITERAL_1) || isSymbol (LITERAL_22) || isSymbol (LITERAL_7))
      {
         if (isSymbol (LITERAL_20))
         {
            result = parse_index_expr (result);
         }
         else if (isSymbol (LITERAL_1))
         {
            result = parse_call_expr (result);
         }
         else if (isSymbol (LITERAL_22))
         {
            result = parse_deref_expr (result);
         }
         else if (isSymbol (LITERAL_7))
         {
            result = parse_field_expr (result);
         }
         else {
            stop ("Unexpected token");
         }
      }
      return result;
}

TIndexExpr * PasParser::parse_index_expr (TExpr * store)
{

      TIndexExpr * result = new TIndexExpr;
      storeLocation (result);
      result->left = store;
      stack_pop ();
      stack_push (result);
      checkSymbol (LITERAL_20);
      result->list = parse_index_expr_list ();
      stack_pop ();
      checkSymbol (LITERAL_21);
      return result;
}

TCallExpr * PasParser::parse_call_expr (TExpr * store)
{

      TCallExpr * result = new TCallExpr;
      storeLocation (result);
      result->func = store;
      stack_pop ();
      stack_push (result);
      checkSymbol (LITERAL_1);
      if (testSymbols (set_0))
      {
         result->list = parse_arg_list ();
         stack_pop ();
      }
      checkSymbol (LITERAL_2);
      return result;
}

TDerefExpr * PasParser::parse_deref_expr (TExpr * store)
{

      TDerefExpr * result = new TDerefExpr;
      storeLocation (result);
      result->param = store;
      stack_pop ();
      stack_push (result);
      checkSymbol (LITERAL_22);
      return result;
}

TFieldExpr * PasParser::parse_field_expr (TExpr * store)
{

      TFieldExpr * result = new TFieldExpr;
      storeLocation (result);
      result->param = store;
      stack_pop ();
      stack_push (result);
      checkSymbol (LITERAL_7);
      result->name = readIdent ();
      on_field_expr (result);
      return result;
}

TExpr * PasParser::parse_factor ()
{

      TExpr * result = NULL;
      if (isSymbol (NUMBER))
      {
         result = parse_int_value_expr ();
      }
      else if (isSymbol (REAL_NUMBER))
      {
         result = parse_float_value_expr ();
      }
      else if (isSymbol (STRING_LITERAL))
      {
         result = parse_string_value_expr ();
      }
      else if (isSymbol (CHAR_LITERAL))
      {
         result = parse_char_value_expr ();
      }
      else if (isSymbol (KEYWORD_not))
      {
         result = parse_not_expr ();
      }
      else if (isSymbol (LITERAL_4))
      {
         result = parse_plus_expr ();
      }
      else if (isSymbol (LITERAL_6))
      {
         result = parse_minus_expr ();
      }
      else if (isSymbol (LITERAL_19))
      {
         result = parse_adr_expr ();
      }
      else if (isSymbol (LITERAL_22))
      {
         result = parse_ctrl_char_expr ();
      }
      else if (isSymbol (KEYWORD_nil))
      {
         result = parse_nil_expr ();
      }
      else if (isSymbol (LITERAL_20))
      {
         result = parse_set_expr ();
      }
      else if (isSymbol (KEYWORD_string) && test_2 ())
      {
         result = parse_string_type_expr ();
      }
      else if (testSymbols (set_2))
      {
         result = parse_reference ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

TExpr * PasParser::parse_term ()
{

      TExpr * result = NULL;
      result = parse_factor ();
      while (isSymbol (LITERAL_3) || isSymbol (LITERAL_9) || isSymbol (KEYWORD_div) || isSymbol (KEYWORD_mod) || isSymbol (KEYWORD_shl) || isSymbol (KEYWORD_shr) || isSymbol (KEYWORD_and) || isSymbol (KEYWORD_as))
      {
         TExpr * store = result;
         TTermExpr * result0 = new TTermExpr;
         storeLocation (result0);
         result0->left = store;
         stack_pop ();
         stack_push (result0);
         result = result0;
         if (isSymbol (LITERAL_3))
         {
            checkSymbol (LITERAL_3);
            result0->fce = MulExp;
         }
         else if (isSymbol (LITERAL_9))
         {
            checkSymbol (LITERAL_9);
            result0->fce = RDivExp;
         }
         else if (isSymbol (KEYWORD_div))
         {
            checkSymbol (KEYWORD_div);
            result0->fce = DivExp;
         }
         else if (isSymbol (KEYWORD_mod))
         {
            checkSymbol (KEYWORD_mod);
            result0->fce = ModExp;
         }
         else if (isSymbol (KEYWORD_shl))
         {
            checkSymbol (KEYWORD_shl);
            result0->fce = ShlExp;
         }
         else if (isSymbol (KEYWORD_shr))
         {
            checkSymbol (KEYWORD_shr);
            result0->fce = ShrExp;
         }
         else if (isSymbol (KEYWORD_and))
         {
            checkSymbol (KEYWORD_and);
            result0->fce = AndExp;
         }
         else if (isSymbol (KEYWORD_as))
         {
            checkSymbol (KEYWORD_as);
            result0->fce = AsExp;
         }
         else {
            stop ("Unexpected token");
         }
         result0->right = parse_factor ();
         stack_pop ();
      }
      return result;
}

TExpr * PasParser::parse_simple_expr ()
{

      TExpr * result = NULL;
      result = parse_term ();
      while (isSymbol (LITERAL_4) || isSymbol (LITERAL_6) || isSymbol (KEYWORD_or) || isSymbol (KEYWORD_xor))
      {
         TExpr * store = result;
         TSimpleExpr * result0 = new TSimpleExpr;
         storeLocation (result0);
         result0->left = store;
         stack_pop ();
         stack_push (result0);
         result = result0;
         if (isSymbol (LITERAL_4))
         {
            checkSymbol (LITERAL_4);
            result0->fce = AddExp;
         }
         else if (isSymbol (LITERAL_6))
         {
            checkSymbol (LITERAL_6);
            result0->fce = SubExp;
         }
         else if (isSymbol (KEYWORD_or))
         {
            checkSymbol (KEYWORD_or);
            result0->fce = OrExp;
         }
         else if (isSymbol (KEYWORD_xor))
         {
            checkSymbol (KEYWORD_xor);
            result0->fce = XorExp;
         }
         else {
            stop ("Unexpected token");
         }
         result0->right = parse_term ();
         stack_pop ();
      }
      return result;
}

TExpr * PasParser::parse_expr ()
{

      TExpr * result = NULL;
      result = parse_simple_expr ();
      if (isSymbol (LITERAL_16) || isSymbol (LITERAL_15) || isSymbol (LITERAL_13) || isSymbol (LITERAL_17) || isSymbol (LITERAL_14) || isSymbol (LITERAL_18) || isSymbol (KEYWORD_in) || isSymbol (KEYWORD_is))
      {
         TExpr * store = result;
         TCompleteExpr * result0 = new TCompleteExpr;
         storeLocation (result0);
         result0->left = store;
         stack_pop ();
         stack_push (result0);
         result = result0;
         if (isSymbol (LITERAL_16))
         {
            checkSymbol (LITERAL_16);
            result0->fce = EqExp;
         }
         else if (isSymbol (LITERAL_15))
         {
            checkSymbol (LITERAL_15);
            result0->fce = NeExp;
         }
         else if (isSymbol (LITERAL_13))
         {
            checkSymbol (LITERAL_13);
            result0->fce = LtExp;
         }
         else if (isSymbol (LITERAL_17))
         {
            checkSymbol (LITERAL_17);
            result0->fce = GtExp;
         }
         else if (isSymbol (LITERAL_14))
         {
            checkSymbol (LITERAL_14);
            result0->fce = LeExp;
         }
         else if (isSymbol (LITERAL_18))
         {
            checkSymbol (LITERAL_18);
            result0->fce = GeExp;
         }
         else if (isSymbol (KEYWORD_in))
         {
            checkSymbol (KEYWORD_in);
            result0->fce = InExp;
         }
         else if (isSymbol (KEYWORD_is))
         {
            checkSymbol (KEYWORD_is);
            result0->fce = IsExp;
         }
         else {
            stop ("Unexpected token");
         }
         result0->right = parse_simple_expr ();
         stack_pop ();
      }
      return result;
}

TGotoStat * PasParser::parse_goto_stat ()
{

      TGotoStat * result = new TGotoStat;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_goto);
      result->goto_lab = parse_label_ident ();
      stack_pop ();
      return result;
}

TBlockStat * PasParser::parse_begin_stat ()
{

      TBlockStat * result = new TBlockStat;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_begin);
      result->body_seq = parse_stat_list ();
      stack_pop ();
      checkSymbol (KEYWORD_end);
      return result;
}

TStatSeq * PasParser::parse_stat_list ()
{

      TStatSeq * result = new TStatSeq;
      storeLocation (result);
      stack_push (result);
      result->add (parse_stat ());
      stack_pop ();
      while (isSymbol (LITERAL_12))
      {
         checkSymbol (LITERAL_12);
         result->add (parse_stat ());
         stack_pop ();
      }
      return result;
}

TStat * PasParser::parse_inner_stat ()
{

      TStat * result = NULL;
      result = parse_stat ();
      return result;
}

TIfStat * PasParser::parse_if_stat ()
{

      TIfStat * result = new TIfStat;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_if);
      result->cond_expr = parse_expr ();
      stack_pop ();
      checkSymbol (KEYWORD_then);
      result->then_stat = parse_inner_stat ();
      stack_pop ();
      if (isSymbol (KEYWORD_else))
      {
         checkSymbol (KEYWORD_else);
         result->else_stat = parse_inner_stat ();
         stack_pop ();
      }
      return result;
}

TCaseStat * PasParser::parse_case_stat ()
{

      TCaseStat * result = new TCaseStat;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_case);
      result->case_expr = parse_expr ();
      stack_pop ();
      checkSymbol (KEYWORD_of);
      result->case_list = parse_case_sect ();
      stack_pop ();
      if (isSymbol (KEYWORD_else))
      {
         checkSymbol (KEYWORD_else);
         result->else_seq = parse_stat_list ();
         stack_pop ();
      }
      checkSymbol (KEYWORD_end);
      return result;
}

TCaseSect * PasParser::parse_case_sect ()
{

      TCaseSect * result = new TCaseSect;
      storeLocation (result);
      stack_push (result);
      result->add (parse_case_item ());
      stack_pop ();
      while (isSymbol (LITERAL_12))
      {
         checkSymbol (LITERAL_12);
         if (testSymbols (set_0))
         {
            result->add (parse_case_item ());
            stack_pop ();
         }
      }
      return result;
}

TCaseItem * PasParser::parse_case_item ()
{

      TCaseItem * result = new TCaseItem;
      storeLocation (result);
      stack_push (result);
      result->sel_list = parse_elem_sect ();
      stack_pop ();
      checkSymbol (LITERAL_10);
      result->sel_stat = parse_inner_stat ();
      stack_pop ();
      return result;
}

TWhileStat * PasParser::parse_while_stat ()
{

      TWhileStat * result = new TWhileStat;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_while);
      result->cond_expr = parse_expr ();
      stack_pop ();
      checkSymbol (KEYWORD_do);
      result->body_stat = parse_inner_stat ();
      stack_pop ();
      return result;
}

TRepeatStat * PasParser::parse_repeat_stat ()
{

      TRepeatStat * result = new TRepeatStat;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_repeat);
      result->body_seq = parse_stat_list ();
      stack_pop ();
      checkSymbol (KEYWORD_until);
      result->until_expr = parse_expr ();
      stack_pop ();
      return result;
}

TForStat * PasParser::parse_for_stat ()
{

      TForStat * result = new TForStat;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_for);
      result->var_expr = parse_variable ();
      stack_pop ();
      checkSymbol (LITERAL_11);
      result->from_expr = parse_expr ();
      stack_pop ();
      if (isSymbol (KEYWORD_to))
      {
         checkSymbol (KEYWORD_to);
         result->incr = true;
      }
      else if (isSymbol (KEYWORD_downto))
      {
         checkSymbol (KEYWORD_downto);
         result->incr = false;
      }
      else {
         stop ("Unexpected token");
      }
      result->to_expr = parse_expr ();
      stack_pop ();
      checkSymbol (KEYWORD_do);
      result->body_stat = parse_inner_stat ();
      stack_pop ();
      return result;
}

TWithStat * PasParser::parse_with_stat ()
{

      TWithStat * result = new TWithStat;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_with);
      result->with_list = parse_with_sect ();
      stack_pop ();
      checkSymbol (KEYWORD_do);
      result->body_stat = parse_inner_stat ();
      stack_pop ();
      return result;
}

TWithSect * PasParser::parse_with_sect ()
{

      TWithSect * result = new TWithSect;
      storeLocation (result);
      stack_push (result);
      result->add (parse_with_item ());
      stack_pop ();
      while (isSymbol (LITERAL_5))
      {
         checkSymbol (LITERAL_5);
         result->add (parse_with_item ());
         stack_pop ();
      }
      return result;
}

TWithItem * PasParser::parse_with_item ()
{

      TWithItem * result = new TWithItem;
      storeLocation (result);
      stack_push (result);
      result->expr = parse_expr ();
      stack_pop ();
      return result;
}

TRaiseStat * PasParser::parse_raise_stat ()
{

      TRaiseStat * result = new TRaiseStat;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_raise);
      if (testSymbols (set_0))
      {
         result->raise_expr = parse_expr ();
         stack_pop ();
      }
      return result;
}

TTryStat * PasParser::parse_try_stat ()
{

      TTryStat * result = new TTryStat;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_try);
      result->body_seq = parse_stat_list ();
      stack_pop ();
      if (isSymbol (KEYWORD_finally))
      {
         result->finally_branch = parse_finally_part ();
         stack_pop ();
      }
      else if (isSymbol (KEYWORD_except))
      {
         result->except_branch = parse_except_part ();
         stack_pop ();
      }
      else {
         stop ("Unexpected token");
      }
      checkSymbol (KEYWORD_end);
      return result;
}

TFinallyPart * PasParser::parse_finally_part ()
{

      TFinallyPart * result = new TFinallyPart;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_finally);
      result->finally_seq = parse_stat_list ();
      stack_pop ();
      return result;
}

TExceptPart * PasParser::parse_except_part ()
{

      TExceptPart * result = new TExceptPart;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_except);
      if (isSymbol (KEYWORD_on))
      {
         result->on_list = parse_on_sect ();
         stack_pop ();
         if (isSymbol (KEYWORD_else))
         {
            checkSymbol (KEYWORD_else);
            result->else_seq = parse_stat_list ();
            stack_pop ();
         }
      }
      else
      {
         result->else_seq = parse_stat_list ();
         stack_pop ();
      }
      return result;
}

TOnSect * PasParser::parse_on_sect ()
{

      TOnSect * result = new TOnSect;
      storeLocation (result);
      stack_push (result);
      result->add (parse_on_item ());
      stack_pop ();
      while (isSymbol (LITERAL_12))
      {
         checkSymbol (LITERAL_12);
         result->semicolon = true;
         if (isSymbol (KEYWORD_on))
         {
            result->add (parse_on_item ());
            stack_pop ();
            result->semicolon = false;
         }
      }
      return result;
}

TOnItem * PasParser::parse_on_item ()
{

      TOnItem * result = new TOnItem;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_on);
      if (isSymbol (IDENT))
      {
         result->on_ident = readIdent ();
         checkSymbol (LITERAL_10);
      }
      result->on_type = parse_type ();
      stack_pop ();
      checkSymbol (KEYWORD_do);
      result->body_stat = parse_inner_stat ();
      stack_pop ();
      return result;
}

TEmptyStat * PasParser::parse_empty_stat ()
{

      TEmptyStat * result = new TEmptyStat;
      storeLocation (result);
      stack_push (result);
      return result;
}

TStat * PasParser::parse_simple_stat ()
{

      TStat * result = NULL;
      TExpr * result0 = parse_expr ();
      if (isSymbol (LITERAL_11))
      {
         result = parse_assign_stat (result0);
      }
      else
      {
         result = parse_call_stat (result0);
      }
      return result;
}

TAssignStat * PasParser::parse_assign_stat (TExpr * store)
{

      TAssignStat * result = new TAssignStat;
      storeLocation (result);
      result->left_expr = store;
      stack_pop ();
      stack_push (result);
      checkSymbol (LITERAL_11);
      result->right_expr = parse_expr ();
      stack_pop ();
      return result;
}

TCallStat * PasParser::parse_call_stat (TExpr * store)
{

      TCallStat * result = new TCallStat;
      storeLocation (result);
      result->call_expr = store;
      stack_pop ();
      stack_push (result);
      return result;
}

TLabeledTStat * PasParser::parse_labeled_stat ()
{

      TLabeledTStat * result = new TLabeledTStat;
      storeLocation (result);
      stack_push (result);
      result->lab = parse_label_ident ();
      stack_pop ();
      checkSymbol (LITERAL_10);
      result->body = parse_stat ();
      stack_pop ();
      return result;
}

TStat * PasParser::parse_stat ()
{

      TStat * result = NULL;
      if ((isSymbol (IDENT) || isSymbol (NUMBER)) && test_3 ())
      {
         result = parse_labeled_stat ();
      }
      else if (isSymbol (KEYWORD_goto))
      {
         result = parse_goto_stat ();
      }
      else if (isSymbol (KEYWORD_begin))
      {
         result = parse_begin_stat ();
      }
      else if (isSymbol (KEYWORD_if))
      {
         result = parse_if_stat ();
      }
      else if (isSymbol (KEYWORD_case))
      {
         result = parse_case_stat ();
      }
      else if (isSymbol (KEYWORD_while))
      {
         result = parse_while_stat ();
      }
      else if (isSymbol (KEYWORD_repeat))
      {
         result = parse_repeat_stat ();
      }
      else if (isSymbol (KEYWORD_for))
      {
         result = parse_for_stat ();
      }
      else if (isSymbol (KEYWORD_with))
      {
         result = parse_with_stat ();
      }
      else if (isSymbol (KEYWORD_raise))
      {
         result = parse_raise_stat ();
      }
      else if (isSymbol (KEYWORD_try))
      {
         result = parse_try_stat ();
      }
      else if (testSymbols (set_0))
      {
         result = parse_simple_stat ();
      }
      else
      {
         result = parse_empty_stat ();
      }
      return result;
}

TParamIdent * PasParser::parse_param_ident ()
{

      TParamIdent * result = new TParamIdent;
      storeLocation (result);
      stack_push (result);
      result->name = readIdent ();
      on_param (result);
      return result;
}

TParamItem * PasParser::parse_param_item ()
{

      TParamItem * result = new TParamItem;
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
      result->add (parse_param_ident ());
      stack_pop ();
      while (isSymbol (LITERAL_5))
      {
         checkSymbol (LITERAL_5);
         result->add (parse_param_ident ());
         stack_pop ();
      }
      if (isSymbol (LITERAL_10))
      {
         checkSymbol (LITERAL_10);
         result->typ = parse_param_type ();
         stack_pop ();
         if (isSymbol (LITERAL_16))
         {
            checkSymbol (LITERAL_16);
            result->ini = parse_expr ();
            stack_pop ();
         }
      }
      add_param (result);
      return result;
}

TParamSect * PasParser::parse_formal_param_list ()
{

      TParamSect * result = new TParamSect;
      storeLocation (result);
      stack_push (result);
      if (isSymbol (LITERAL_1))
      {
         checkSymbol (LITERAL_1);
         result->add (parse_param_item ());
         stack_pop ();
         while (isSymbol (LITERAL_12))
         {
            checkSymbol (LITERAL_12);
            result->add (parse_param_item ());
            stack_pop ();
         }
         checkSymbol (LITERAL_2);
      }
      return result;
}

TParamSect * PasParser::parse_property_param_list ()
{

      TParamSect * result = new TParamSect;
      storeLocation (result);
      stack_push (result);
      checkSymbol (LITERAL_20);
      result->add (parse_param_item ());
      stack_pop ();
      while (isSymbol (LITERAL_12))
      {
         checkSymbol (LITERAL_12);
         result->add (parse_param_item ());
         stack_pop ();
      }
      checkSymbol (LITERAL_21);
      return result;
}

TClassType * PasParser::parse_class_type ()
{

      TClassType * result = new TClassType;
      storeLocation (result);
      stack_push (result);
      open_class (result);
      checkSymbol (KEYWORD_class);
      if (isSymbol (LITERAL_1))
      {
         checkSymbol (LITERAL_1);
         result->parent = parse_ifc_type ();
         stack_pop ();
         if (isSymbol (LITERAL_5))
         {
            checkSymbol (LITERAL_5);
            result->ifc_list = parse_interface_sect ();
            stack_pop ();
         }
         checkSymbol (LITERAL_2);
      }
      if (testSymbols (set_7))
      {
         result->components = parse_components_sect ();
         stack_pop ();
         checkSymbol (KEYWORD_end);
         result->with_body = true;
      }
      close_class (result);
      return result;
}

TInterfaceType * PasParser::parse_interface_type ()
{

      TInterfaceType * result = new TInterfaceType;
      storeLocation (result);
      stack_push (result);
      open_interface (result);
      checkSymbol (KEYWORD_interface);
      if (isSymbol (LITERAL_1))
      {
         checkSymbol (LITERAL_1);
         result->ifc_list = parse_interface_sect ();
         stack_pop ();
         checkSymbol (LITERAL_2);
      }
      result->components = parse_components_sect ();
      stack_pop ();
      checkSymbol (KEYWORD_end);
      close_interface (result);
      return result;
}

TInterfaceSect * PasParser::parse_interface_sect ()
{

      TInterfaceSect * result = new TInterfaceSect;
      storeLocation (result);
      stack_push (result);
      result->add (parse_interface_item ());
      stack_pop ();
      while (isSymbol (LITERAL_5))
      {
         checkSymbol (LITERAL_5);
         result->add (parse_interface_item ());
         stack_pop ();
      }
      return result;
}

TIntefaceItem * PasParser::parse_interface_item ()
{

      TIntefaceItem * result = new TIntefaceItem;
      storeLocation (result);
      stack_push (result);
      result->ifc = parse_ifc_type ();
      stack_pop ();
      return result;
}

TComponetsSect * PasParser::parse_components_sect ()
{

      TComponetsSect * result = new TComponetsSect;
      storeLocation (result);
      stack_push (result);
      result->add (parse_components_first_item ());
      stack_pop ();
      while (testSymbols (set_8))
      {
         result->add (parse_components_item ());
         stack_pop ();
      }
      return result;
}

TComponentsItem * PasParser::parse_components_item ()
{

      TComponentsItem * result = new TComponentsItem;
      storeLocation (result);
      stack_push (result);
      if (isSymbol (KEYWORD_private))
      {
         checkSymbol (KEYWORD_private);
         result->acs = PrivateAccess;
      }
      else if (isSymbol (KEYWORD_protected))
      {
         checkSymbol (KEYWORD_protected);
         result->acs = ProtectedAccess;
      }
      else if (isSymbol (KEYWORD_public))
      {
         checkSymbol (KEYWORD_public);
         result->acs = PublicAccess;
      }
      else if (isSymbol (KEYWORD_published))
      {
         checkSymbol (KEYWORD_published);
         result->acs = PublishedAccess;
      }
      else if (isSymbol (KEYWORD_automated))
      {
         checkSymbol (KEYWORD_automated);
         result->acs = AutomatedAccess;
      }
      else {
         stop ("Unexpected token");
      }
      result->members = parse_member_sect ();
      stack_pop ();
      return result;
}

TComponentsItem * PasParser::parse_components_first_item ()
{

      TComponentsItem * result = new TComponentsItem;
      storeLocation (result);
      stack_push (result);
      result->acs = PublicAccess;
      result->members = parse_member_sect ();
      stack_pop ();
      return result;
}

TDeclGroup * PasParser::parse_member_sect ()
{

      TDeclGroup * result = new TDeclGroup;
      storeLocation (result);
      stack_push (result);
      while (testSymbols (set_9))
      {
         result->add (parse_member_decl ());
         stack_pop ();
      }
      return result;
}

TDeclSect * PasParser::parse_member_decl ()
{

      TDeclSect * result = NULL;
      if (isSymbol (IDENT))
      {
         result = parse_field_decl ();
      }
      else if (testSymbols (set_10))
      {
         result = parse_method_decl ();
      }
      else if (isSymbol (KEYWORD_property))
      {
         result = parse_property_decl ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

TFieldItem * PasParser::parse_field_ident ()
{

      TFieldItem * result = new TFieldItem;
      storeLocation (result);
      stack_push (result);
      result->name = readIdent ();
      on_field (result);
      return result;
}

TFieldDecl * PasParser::parse_field_decl ()
{

      TFieldDecl * result = new TFieldDecl;
      storeLocation (result);
      stack_push (result);
      result->add (parse_field_ident ());
      stack_pop ();
      while (isSymbol (LITERAL_5))
      {
         checkSymbol (LITERAL_5);
         result->add (parse_field_ident ());
         stack_pop ();
      }
      checkSymbol (LITERAL_10);
      result->typ = parse_type ();
      stack_pop ();
      checkSymbol (LITERAL_12);
      add_field (result);
      return result;
}

TProcDecl * PasParser::parse_method_decl ()
{

      TProcDecl * result = new TProcDecl;
      storeLocation (result);
      stack_push (result);
      open_proc (result);
      parse_proc_head (result);
      while (isSymbol (KEYWORD_virtual) || isSymbol (KEYWORD_dynamic) || isSymbol (KEYWORD_override) || isSymbol (KEYWORD_abstract))
      {
         if (isSymbol (KEYWORD_virtual))
         {
            checkSymbol (KEYWORD_virtual);
            result->a_virtual = true;
            checkSymbol (LITERAL_12);
         }
         else if (isSymbol (KEYWORD_dynamic))
         {
            checkSymbol (KEYWORD_dynamic);
            result->a_dynamic = true;
            checkSymbol (LITERAL_12);
         }
         else if (isSymbol (KEYWORD_override))
         {
            checkSymbol (KEYWORD_override);
            result->a_override = true;
            checkSymbol (LITERAL_12);
         }
         else if (isSymbol (KEYWORD_abstract))
         {
            checkSymbol (KEYWORD_abstract);
            result->a_abstract = true;
            checkSymbol (LITERAL_12);
         }
         else {
            stop ("Unexpected token");
         }
      }
      close_proc (result);
      return result;
}

TPropertyDecl * PasParser::parse_property_decl ()
{

      TPropertyDecl * result = new TPropertyDecl;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_property);
      result->name = readIdent ();
      if (isSymbol (LITERAL_20))
      {
         result->param_list = parse_property_param_list ();
         stack_pop ();
      }
      if (isSymbol (LITERAL_10))
      {
         checkSymbol (LITERAL_10);
         result->typ = parse_result_type ();
         stack_pop ();
      }
      if (isSymbol (KEYWORD_read))
      {
         checkSymbol (KEYWORD_read);
         result->a_read = parse_expr ();
         stack_pop ();
      }
      if (isSymbol (KEYWORD_write))
      {
         checkSymbol (KEYWORD_write);
         result->a_write = parse_expr ();
         stack_pop ();
      }
      if (isSymbol (KEYWORD_stored))
      {
         checkSymbol (KEYWORD_stored);
         result->a_stored = true;
      }
      if (isSymbol (KEYWORD_default))
      {
         checkSymbol (KEYWORD_default);
         result->a_default = true;
      }
      if (isSymbol (KEYWORD_nodefault))
      {
         checkSymbol (KEYWORD_nodefault);
         result->a_nodefault = true;
      }
      if (isSymbol (KEYWORD_implements))
      {
         checkSymbol (KEYWORD_implements);
         result->a_implements = parse_interface_sect ();
         stack_pop ();
      }
      if (isSymbol (LITERAL_12) && test_4 ())
      {
         checkSymbol (LITERAL_12);
         checkSymbol (KEYWORD_default);
         result->a_def_array = true;
      }
      checkSymbol (LITERAL_12);
      return result;
}

TEnumType * PasParser::parse_enum_type ()
{

      TEnumType * result = new TEnumType;
      storeLocation (result);
      stack_push (result);
      simple_type ();
      checkSymbol (LITERAL_1);
      result->elements = parse_enum_sect ();
      stack_pop ();
      checkSymbol (LITERAL_2);
      return result;
}

TEnumSect * PasParser::parse_enum_sect ()
{

      TEnumSect * result = new TEnumSect;
      storeLocation (result);
      stack_push (result);
      result->add (parse_enum_item ());
      stack_pop ();
      while (isSymbol (LITERAL_5))
      {
         checkSymbol (LITERAL_5);
         result->add (parse_enum_item ());
         stack_pop ();
      }
      return result;
}

TEnumItem * PasParser::parse_enum_item ()
{

      TEnumItem * result = new TEnumItem;
      storeLocation (result);
      stack_push (result);
      result->name = readIdent ();
      return result;
}

TStringType * PasParser::parse_string_type ()
{

      TStringType * result = new TStringType;
      storeLocation (result);
      stack_push (result);
      simple_type ();
      checkSymbol (KEYWORD_string);
      if (isSymbol (LITERAL_20))
      {
         checkSymbol (LITERAL_20);
         result->lim = parse_expr ();
         stack_pop ();
         checkSymbol (LITERAL_21);
      }
      return result;
}

TArrayType * PasParser::parse_array_type ()
{

      TArrayType * result = new TArrayType;
      storeLocation (result);
      stack_push (result);
      simple_type ();
      checkSymbol (KEYWORD_array);
      if (isSymbol (LITERAL_20))
      {
         checkSymbol (LITERAL_20);
         result->index_list = parse_index_type_sect ();
         stack_pop ();
         checkSymbol (LITERAL_21);
      }
      checkSymbol (KEYWORD_of);
      result->elem = parse_type ();
      stack_pop ();
      return result;
}

TIndexTypeSect * PasParser::parse_index_type_sect ()
{

      TIndexTypeSect * result = new TIndexTypeSect;
      storeLocation (result);
      stack_push (result);
      result->add (parse_index_type_item ());
      stack_pop ();
      while (isSymbol (LITERAL_5))
      {
         checkSymbol (LITERAL_5);
         result->add (parse_index_type_item ());
         stack_pop ();
      }
      return result;
}

TIndexTypeItem * PasParser::parse_index_type_item ()
{

      TIndexTypeItem * result = new TIndexTypeItem;
      storeLocation (result);
      stack_push (result);
      result->index = parse_type ();
      stack_pop ();
      return result;
}

TRecordType * PasParser::parse_record_type ()
{

      TRecordType * result = new TRecordType;
      storeLocation (result);
      stack_push (result);
      simple_type ();
      if (isSymbol (KEYWORD_packed))
      {
         checkSymbol (KEYWORD_packed);
         result->a_packed = true;
      }
      checkSymbol (KEYWORD_record);
      result->fields = parse_field_sect ();
      stack_pop ();
      checkSymbol (KEYWORD_end);
      return result;
}

TFieldDeclGroup * PasParser::parse_field_sect ()
{

      TFieldDeclGroup * result = new TFieldDeclGroup;
      storeLocation (result);
      stack_push (result);
      while (isSymbol (IDENT))
      {
         result->add (parse_field_decl ());
         stack_pop ();
      }
      return result;
}

TPointerType * PasParser::parse_pointer_type ()
{

      TPointerType * result = new TPointerType;
      storeLocation (result);
      stack_push (result);
      simple_type ();
      checkSymbol (LITERAL_22);
      result->elem = parse_type ();
      stack_pop ();
      return result;
}

TSetType * PasParser::parse_set_type ()
{

      TSetType * result = new TSetType;
      storeLocation (result);
      stack_push (result);
      simple_type ();
      checkSymbol (KEYWORD_set);
      checkSymbol (KEYWORD_of);
      result->elem = parse_type ();
      stack_pop ();
      return result;
}

TFileType * PasParser::parse_file_type ()
{

      TFileType * result = new TFileType;
      storeLocation (result);
      stack_push (result);
      simple_type ();
      checkSymbol (KEYWORD_file);
      if (isSymbol (KEYWORD_of))
      {
         checkSymbol (KEYWORD_of);
         result->elem = parse_type ();
         stack_pop ();
      }
      return result;
}

TClassOfType * PasParser::parse_class_of_type ()
{

      TClassOfType * result = new TClassOfType;
      storeLocation (result);
      stack_push (result);
      simple_type ();
      checkSymbol (KEYWORD_class);
      checkSymbol (KEYWORD_of);
      result->elem = parse_type ();
      stack_pop ();
      return result;
}

TProcType * PasParser::parse_proc_type ()
{

      TProcType * result = new TProcType;
      storeLocation (result);
      stack_push (result);
      simple_type ();
      if (isSymbol (KEYWORD_procedure))
      {
         checkSymbol (KEYWORD_procedure);
         result->style = ProcedureTypeStyle;
      }
      else if (isSymbol (KEYWORD_function))
      {
         checkSymbol (KEYWORD_function);
         result->style = FunctionTypeStyle;
      }
      else {
         stop ("Unexpected token");
      }
      result->param_list = parse_formal_param_list ();
      stack_pop ();
      if (isSymbol (LITERAL_10))
      {
         checkSymbol (LITERAL_10);
         result->answer = parse_result_type ();
         stack_pop ();
      }
      if (isSymbol (KEYWORD_of))
      {
         checkSymbol (KEYWORD_of);
         checkSymbol (KEYWORD_object);
         result->of_object = true;
      }
      if (isSymbol (KEYWORD_register) || isSymbol (KEYWORD_pascal) || isSymbol (KEYWORD_cdecl) || isSymbol (KEYWORD_stdcall) || isSymbol (KEYWORD_safecall))
      {
         if (isSymbol (KEYWORD_register))
         {
            checkSymbol (KEYWORD_register);
            result->call_conv = RegisterCall;
         }
         else if (isSymbol (KEYWORD_pascal))
         {
            checkSymbol (KEYWORD_pascal);
            result->call_conv = PascalCall;
         }
         else if (isSymbol (KEYWORD_cdecl))
         {
            checkSymbol (KEYWORD_cdecl);
            result->call_conv = CdeclCall;
         }
         else if (isSymbol (KEYWORD_stdcall))
         {
            checkSymbol (KEYWORD_stdcall);
            result->call_conv = StdcallCall;
         }
         else if (isSymbol (KEYWORD_safecall))
         {
            checkSymbol (KEYWORD_safecall);
            result->call_conv = SafecallCall;
         }
         else {
            stop ("Unexpected token");
         }
      }
      return result;
}

TSubrangeType * PasParser::parse_range_type ()
{

      TSubrangeType * result = new TSubrangeType;
      storeLocation (result);
      stack_push (result);
      simple_type ();
      result->low = parse_simple_expr ();
      stack_pop ();
      checkSymbol (LITERAL_8);
      result->high = parse_simple_expr ();
      stack_pop ();
      return result;
}

TAliasType * PasParser::parse_alias_type ()
{

      TAliasType * result = new TAliasType;
      storeLocation (result);
      stack_push (result);
      simple_type ();
      result->alias_name = parse_qualified_name ();
      stack_pop ();
      return result;
}

TType * PasParser::parse_type ()
{

      TType * result = NULL;
      if (isSymbol (KEYWORD_string))
      {
         result = parse_string_type ();
      }
      else if (isSymbol (KEYWORD_array))
      {
         result = parse_array_type ();
      }
      else if (isSymbol (KEYWORD_set))
      {
         result = parse_set_type ();
      }
      else if (isSymbol (KEYWORD_file))
      {
         result = parse_file_type ();
      }
      else if (isSymbol (KEYWORD_packed) || isSymbol (KEYWORD_record))
      {
         result = parse_record_type ();
      }
      else if (isSymbol (KEYWORD_class) && test_5 ())
      {
         result = parse_class_of_type ();
      }
      else if (isSymbol (KEYWORD_class))
      {
         result = parse_class_type ();
      }
      else if (isSymbol (KEYWORD_interface))
      {
         result = parse_interface_type ();
      }
      else if (isSymbol (KEYWORD_function) || isSymbol (KEYWORD_procedure))
      {
         result = parse_proc_type ();
      }
      else if (isSymbol (LITERAL_22))
      {
         result = parse_pointer_type ();
      }
      else if (testSymbols (set_0) && test_6 ())
      {
         result = parse_range_type ();
      }
      else if (isSymbol (LITERAL_1) && test_7 ())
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

TLabelDecl * PasParser::parse_label_decl ()
{

      TLabelDecl * result = new TLabelDecl;
      storeLocation (result);
      stack_push (result);
      result->name = parse_label_ident ();
      stack_pop ();
      return result;
}

TLabelSect * PasParser::parse_label_sect ()
{

      TLabelSect * result = new TLabelSect;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_label);
      result->add (parse_label_decl ());
      stack_pop ();
      while (isSymbol (LITERAL_5))
      {
         checkSymbol (LITERAL_5);
         result->add (parse_label_decl ());
         stack_pop ();
      }
      checkSymbol (LITERAL_12);
      return result;
}

TConstDecl * PasParser::parse_const_decl ()
{

      TConstDecl * result = new TConstDecl;
      storeLocation (result);
      stack_push (result);
      result->name = readIdent ();
      on_const (result);
      if (isSymbol (LITERAL_10))
      {
         checkSymbol (LITERAL_10);
         result->typ = parse_type ();
         stack_pop ();
      }
      checkSymbol (LITERAL_16);
      result->val = parse_expr ();
      stack_pop ();
      checkSymbol (LITERAL_12);
      add_const (result);
      return result;
}

TConstSect * PasParser::parse_const_sect ()
{

      TConstSect * result = new TConstSect;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_const);
      result->add (parse_const_decl ());
      stack_pop ();
      while (isSymbol (IDENT))
      {
         result->add (parse_const_decl ());
         stack_pop ();
      }
      return result;
}

TTypeDecl * PasParser::parse_type_decl ()
{

      TTypeDecl * result = new TTypeDecl;
      storeLocation (result);
      stack_push (result);
      result->name = readIdent ();
      on_type (result);
      checkSymbol (LITERAL_16);
      result->typ = parse_type ();
      stack_pop ();
      checkSymbol (LITERAL_12);
      add_type (result);
      return result;
}

TTypeSect * PasParser::parse_type_sect ()
{

      TTypeSect * result = new TTypeSect;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_type);
      result->add (parse_type_decl ());
      stack_pop ();
      while (isSymbol (IDENT))
      {
         result->add (parse_type_decl ());
         stack_pop ();
      }
      return result;
}

TVarItem * PasParser::parse_var_item ()
{

      TVarItem * result = new TVarItem;
      storeLocation (result);
      stack_push (result);
      result->name = readIdent ();
      on_var (result);
      return result;
}

TVarDecl * PasParser::parse_var_decl ()
{

      TVarDecl * result = new TVarDecl;
      storeLocation (result);
      stack_push (result);
      result->add (parse_var_item ());
      stack_pop ();
      while (isSymbol (LITERAL_5))
      {
         checkSymbol (LITERAL_5);
         result->add (parse_var_item ());
         stack_pop ();
      }
      checkSymbol (LITERAL_10);
      result->typ = parse_type ();
      stack_pop ();
      if (isSymbol (LITERAL_16))
      {
         checkSymbol (LITERAL_16);
         result->ini = parse_expr ();
         stack_pop ();
      }
      checkSymbol (LITERAL_12);
      add_var (result);
      return result;
}

TVarSect * PasParser::parse_var_sect ()
{

      TVarSect * result = new TVarSect;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_var);
      result->add (parse_var_decl ());
      stack_pop ();
      while (isSymbol (IDENT))
      {
         result->add (parse_var_decl ());
         stack_pop ();
      }
      return result;
}

TProcDecl * PasParser::parse_proc_head (TProcDecl * result)
{

      if (isSymbol (KEYWORD_class))
      {
         checkSymbol (KEYWORD_class);
         result->a_static = true;
      }
      if (isSymbol (KEYWORD_procedure))
      {
         checkSymbol (KEYWORD_procedure);
         result->style = ProcedureStyle;
      }
      else if (isSymbol (KEYWORD_function))
      {
         checkSymbol (KEYWORD_function);
         result->style = FunctionStyle;
      }
      else if (isSymbol (KEYWORD_constructor))
      {
         checkSymbol (KEYWORD_constructor);
         result->style = ConstructorStyle;
      }
      else if (isSymbol (KEYWORD_destructor))
      {
         checkSymbol (KEYWORD_destructor);
         result->style = DestructorStyle;
      }
      else {
         stop ("Unexpected token");
      }
      result->proc_name = parse_qualified_name ();
      stack_pop ();
      on_proc (result);
      result->param_list = parse_formal_param_list ();
      stack_pop ();
      if (isSymbol (LITERAL_10))
      {
         checkSymbol (LITERAL_10);
         result->answer = parse_result_type ();
         stack_pop ();
      }
      checkSymbol (LITERAL_12);
      return result;
}

TProcDecl * PasParser::parse_proc_decl ()
{

      TProcDecl * result = new TProcDecl;
      storeLocation (result);
      stack_push (result);
      open_proc (result);
      parse_proc_head (result);
      if (isSymbol (KEYWORD_forward))
      {
         checkSymbol (KEYWORD_forward);
         result->a_forward = true;
      }
      else if (isSymbol (KEYWORD_external))
      {
         parse_proc_external (result);
         result->external_spec = true;
      }
      else if (testSymbols (set_13))
      {
         if (isSymbol (KEYWORD_inline))
         {
            checkSymbol (KEYWORD_inline);
            checkSymbol (LITERAL_12);
            result->a_inline = true;
         }
         result->local = parse_decl_part ();
         stack_pop ();
         on_begin_proc (result);
         checkSymbol (KEYWORD_begin);
         result->body = parse_stat_list ();
         stack_pop ();
         on_end_proc (result);
         checkSymbol (KEYWORD_end);
         on_tail_proc (result);
      }
      else {
         stop ("Unexpected token");
      }
      checkSymbol (LITERAL_12);
      close_proc (result);
      return result;
}

TProcDecl * PasParser::parse_proc_external (TProcDecl * result)
{

      checkSymbol (KEYWORD_external);
      result->a_external = true;
      if (testSymbols (set_0))
      {
         result->a_lib = parse_expr ();
         stack_pop ();
      }
      checkSymbol (LITERAL_12);
      return result;
}

TProcDecl * PasParser::parse_proc_intf_decl ()
{

      TProcDecl * result = new TProcDecl;
      storeLocation (result);
      stack_push (result);
      open_proc (result);
      parse_proc_head (result);
      if (isSymbol (KEYWORD_inline))
      {
         checkSymbol (KEYWORD_inline);
         checkSymbol (LITERAL_12);
         result->a_inline = true;
      }
      if (isSymbol (KEYWORD_external))
      {
         parse_proc_external (result);
         result->external_spec = true;
      }
      close_proc (result);
      return result;
}

TDeclSect * PasParser::parse_intf_decl ()
{

      TDeclSect * result = NULL;
      if (isSymbol (KEYWORD_const))
      {
         result = parse_const_sect ();
      }
      else if (isSymbol (KEYWORD_type))
      {
         result = parse_type_sect ();
      }
      else if (isSymbol (KEYWORD_var))
      {
         result = parse_var_sect ();
      }
      else if (testSymbols (set_10))
      {
         result = parse_proc_intf_decl ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

TDeclGroup * PasParser::parse_intf_decl_part ()
{

      TDeclGroup * result = new TDeclGroup;
      storeLocation (result);
      stack_push (result);
      while (testSymbols (set_14))
      {
         result->add (parse_intf_decl ());
         stack_pop ();
      }
      return result;
}

TDeclSect * PasParser::parse_decl ()
{

      TDeclSect * result = NULL;
      if (isSymbol (KEYWORD_label))
      {
         result = parse_label_sect ();
      }
      else if (isSymbol (KEYWORD_const))
      {
         result = parse_const_sect ();
      }
      else if (isSymbol (KEYWORD_type))
      {
         result = parse_type_sect ();
      }
      else if (isSymbol (KEYWORD_var))
      {
         result = parse_var_sect ();
      }
      else if (testSymbols (set_10))
      {
         result = parse_proc_decl ();
      }
      else {
         stop ("Unexpected token");
      }
      return result;
}

TDeclGroup * PasParser::parse_decl_part ()
{

      TDeclGroup * result = new TDeclGroup;
      storeLocation (result);
      stack_push (result);
      while (testSymbols (set_15))
      {
         result->add (parse_decl ());
         stack_pop ();
      }
      return result;
}

TImportItem * PasParser::parse_import_item ()
{

      TImportItem * result = new TImportItem;
      storeLocation (result);
      stack_push (result);
      result->name = readIdent ();
      on_import (result);
      if (isSymbol (KEYWORD_in))
      {
         checkSymbol (KEYWORD_in);
         result->path = readQuotedString ();
      }
      return result;
}

TImportSect * PasParser::parse_import_sect ()
{

      TImportSect * result = new TImportSect;
      storeLocation (result);
      stack_push (result);
      if (isSymbol (KEYWORD_uses))
      {
         checkSymbol (KEYWORD_uses);
         result->add (parse_import_item ());
         stack_pop ();
         while (isSymbol (LITERAL_5))
         {
            checkSymbol (LITERAL_5);
            result->add (parse_import_item ());
            stack_pop ();
         }
         checkSymbol (LITERAL_12);
      }
      return result;
}

TUnitModule * PasParser::parse_unit_decl ()
{

      TUnitModule * result = new TUnitModule;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_unit);
      result->name = readIdent ();
      open_unit (result);
      checkSymbol (LITERAL_12);
      checkSymbol (KEYWORD_interface);
      result->intf_imports = parse_import_sect ();
      stack_pop ();
      result->intf_decl = parse_intf_decl_part ();
      stack_pop ();
      checkSymbol (KEYWORD_implementation);
      result->impl_imports = parse_import_sect ();
      stack_pop ();
      result->impl_decl = parse_decl_part ();
      stack_pop ();
      if (isSymbol (KEYWORD_finalization) || isSymbol (KEYWORD_initialization) || isSymbol (KEYWORD_begin))
      {
         if (isSymbol (KEYWORD_begin))
         {
            checkSymbol (KEYWORD_begin);
            result->init = parse_stat_list ();
            stack_pop ();
         }
         else if (isSymbol (KEYWORD_finalization) || isSymbol (KEYWORD_initialization))
         {
            if (isSymbol (KEYWORD_initialization))
            {
               checkSymbol (KEYWORD_initialization);
               result->init = parse_stat_list ();
               stack_pop ();
            }
            if (isSymbol (KEYWORD_finalization))
            {
               checkSymbol (KEYWORD_finalization);
               result->finish = parse_stat_list ();
               stack_pop ();
            }
            result->no_begin = true;
         }
      }
      checkSymbol (KEYWORD_end);
      checkSymbol (LITERAL_7);
      close_module (result);
      return result;
}

TProgramModule * PasParser::parse_program_decl ()
{

      TProgramModule * result = new TProgramModule;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_program);
      result->name = readIdent ();
      open_program (result);
      checkSymbol (LITERAL_12);
      result->impl_imports = parse_import_sect ();
      stack_pop ();
      result->impl_decl = parse_decl_part ();
      stack_pop ();
      checkSymbol (KEYWORD_begin);
      result->init = parse_stat_list ();
      stack_pop ();
      checkSymbol (KEYWORD_end);
      checkSymbol (LITERAL_7);
      close_program (result);
      return result;
}

TLibraryModule * PasParser::parse_library_decl ()
{

      TLibraryModule * result = new TLibraryModule;
      storeLocation (result);
      stack_push (result);
      checkSymbol (KEYWORD_library);
      result->name = readIdent ();
      open_library (result);
      checkSymbol (LITERAL_12);
      result->impl_imports = parse_import_sect ();
      stack_pop ();
      result->impl_decl = parse_decl_part ();
      stack_pop ();
      checkSymbol (KEYWORD_begin);
      result->init = parse_stat_list ();
      stack_pop ();
      checkSymbol (KEYWORD_end);
      checkSymbol (LITERAL_7);
      close_library (result);
      return result;
}

TModule * PasParser::parse_module_decl ()
{

      TModule * result = NULL;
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

bool PasParser::test_1 ()
{

      bool result = true;
      InputItem * position = mark ();
      if (result && symbol != IDENT)
      {
         result = false;
      }
      if (result)
      {
         nextToken ();
      }
      if (result && symbol != LITERAL_10)
      {
         result = false;
      }
      if (result)
      {
         nextToken ();
      }
      rewind (position);
      return result;
}

bool PasParser::test_2 ()
{
      bool result = true;
      InputItem * position = mark ();
      if (result && symbol != KEYWORD_string)
      {
         result = false;
      }
      if (result)
      {
         nextToken ();
      }
      if (result && symbol != LITERAL_1)
      {
         result = false;
      }
      if (result)
      {
         nextToken ();
      }
      rewind (position);
      return result;
}

bool PasParser::test_3 ()
{
      bool result = true;
      InputItem * position = mark ();
      if (result)
      {
         if (!test_label_ident ())
         {
            result = false;
         }
      }
      if (result && symbol != LITERAL_10)
      {
         result = false;
      }
      if (result)
      {
         nextToken ();
      }
      rewind (position);
      return result;
}

bool PasParser::test_4 ()
{
      bool result = true;
      InputItem * position = mark ();
      if (result && symbol != LITERAL_12)
      {
         result = false;
      }
      if (result)
      {
         nextToken ();
      }
      if (result && symbol != KEYWORD_default)
      {
         result = false;
      }
      if (result)
      {
         nextToken ();
      }
      rewind (position);
      return result;
}

bool PasParser::test_5 ()
{
      bool result = true;
      InputItem * position = mark ();
      if (result)
      {
         if (!test_class_of_type ())
         {
            result = false;
         }
      }
      rewind (position);
      return result;
}

bool PasParser::test_6 ()
{
      bool result = true;
      InputItem * position = mark ();
      if (result)
      {
         if (!test_range_type ())
         {
            result = false;
         }
      }
      rewind (position);
      return result;
}

bool PasParser::test_7 ()
{
      bool result = true;
      InputItem * position = mark ();
      if (result)
      {
         if (!test_enum_type ())
         {
            result = false;
         }
      }
      rewind (position);
      return result;
}

bool PasParser::test_label_ident ()
{
      if (isSymbol (IDENT))
      {
         nextToken ();
      }
      else if (isSymbol (NUMBER))
      {
         nextToken ();
      }
      else {
         return false;
      }
      return true;
}

bool PasParser::test_class_of_type ()
{
      if (symbol != KEYWORD_class)
      {
         return false;
      }
      nextToken ();
      if (symbol != KEYWORD_of)
      {
         return false;
      }
      nextToken ();
      if (!test_type ())
      {
         return false;
      }
      return true;
}

bool PasParser::test_type ()
{
      if (isSymbol (KEYWORD_string))
      {
         if (!test_string_type ())
         {
            return false;
         }
      }
      else if (isSymbol (KEYWORD_array))
      {
         if (!test_array_type ())
         {
            return false;
         }
      }
      else if (isSymbol (KEYWORD_set))
      {
         if (!test_set_type ())
         {
            return false;
         }
      }
      else if (isSymbol (KEYWORD_file))
      {
         if (!test_file_type ())
         {
            return false;
         }
      }
      else if (isSymbol (KEYWORD_packed) || isSymbol (KEYWORD_record))
      {
         if (!test_record_type ())
         {
            return false;
         }
      }
      else if (isSymbol (KEYWORD_class) && test_5 ())
      {
         if (!test_class_of_type ())
         {
            return false;
         }
      }
      else if (isSymbol (KEYWORD_class))
      {
         if (!test_class_type ())
         {
            return false;
         }
      }
      else if (isSymbol (KEYWORD_interface))
      {
         if (!test_interface_type ())
         {
            return false;
         }
      }
      else if (isSymbol (KEYWORD_function) || isSymbol (KEYWORD_procedure))
      {
         if (!test_proc_type ())
         {
            return false;
         }
      }
      else if (isSymbol (LITERAL_22))
      {
         if (!test_pointer_type ())
         {
            return false;
         }
      }
      else if (testSymbols (set_0) && test_6 ())
      {
         if (!test_range_type ())
         {
            return false;
         }
      }
      else if (isSymbol (LITERAL_1) && test_7 ())
      {
         if (!test_enum_type ())
         {
            return false;
         }
      }
      else if (isSymbol (IDENT))
      {
         if (!test_alias_type ())
         {
            return false;
         }
      }
      else {
         return false;
      }
      return true;
}

bool PasParser::test_string_type ()
{
      if (symbol != KEYWORD_string)
      {
         return false;
      }
      nextToken ();
      if (isSymbol (LITERAL_20))
      {
         nextToken ();
         if (!test_expr ())
         {
            return false;
         }
         if (symbol != LITERAL_21)
         {
            return false;
         }
         nextToken ();
      }
      return true;
}

bool PasParser::test_expr ()
{
      if (!test_simple_expr ())
      {
         return false;
      }
      if (isSymbol (LITERAL_16) || isSymbol (LITERAL_15) || isSymbol (LITERAL_13) || isSymbol (LITERAL_17) || isSymbol (LITERAL_14) || isSymbol (LITERAL_18) || isSymbol (KEYWORD_in) || isSymbol (KEYWORD_is))
      {
         if (isSymbol (LITERAL_16))
         {
            nextToken ();
         }
         else if (isSymbol (LITERAL_15))
         {
            nextToken ();
         }
         else if (isSymbol (LITERAL_13))
         {
            nextToken ();
         }
         else if (isSymbol (LITERAL_17))
         {
            nextToken ();
         }
         else if (isSymbol (LITERAL_14))
         {
            nextToken ();
         }
         else if (isSymbol (LITERAL_18))
         {
            nextToken ();
         }
         else if (isSymbol (KEYWORD_in))
         {
            nextToken ();
         }
         else if (isSymbol (KEYWORD_is))
         {
            nextToken ();
         }
         else {
            return false;
         }
         if (!test_simple_expr ())
         {
            return false;
         }
      }
      return true;
}

bool PasParser::test_simple_expr ()
{
      if (!test_term ())
      {
         return false;
      }
      while (isSymbol (LITERAL_4) || isSymbol (LITERAL_6) || isSymbol (KEYWORD_or) || isSymbol (KEYWORD_xor))
      {
         if (isSymbol (LITERAL_4))
         {
            nextToken ();
         }
         else if (isSymbol (LITERAL_6))
         {
            nextToken ();
         }
         else if (isSymbol (KEYWORD_or))
         {
            nextToken ();
         }
         else if (isSymbol (KEYWORD_xor))
         {
            nextToken ();
         }
         else {
            return false;
         }
         if (!test_term ())
         {
            return false;
         }
      }
      return true;
}

bool PasParser::test_term ()
{
      if (!test_factor ())
      {
         return false;
      }
      while (isSymbol (LITERAL_3) || isSymbol (LITERAL_9) || isSymbol (KEYWORD_div) || isSymbol (KEYWORD_mod) || isSymbol (KEYWORD_shl) || isSymbol (KEYWORD_shr) || isSymbol (KEYWORD_and) || isSymbol (KEYWORD_as))
      {
         if (isSymbol (LITERAL_3))
         {
            nextToken ();
         }
         else if (isSymbol (LITERAL_9))
         {
            nextToken ();
         }
         else if (isSymbol (KEYWORD_div))
         {
            nextToken ();
         }
         else if (isSymbol (KEYWORD_mod))
         {
            nextToken ();
         }
         else if (isSymbol (KEYWORD_shl))
         {
            nextToken ();
         }
         else if (isSymbol (KEYWORD_shr))
         {
            nextToken ();
         }
         else if (isSymbol (KEYWORD_and))
         {
            nextToken ();
         }
         else if (isSymbol (KEYWORD_as))
         {
            nextToken ();
         }
         else {
            return false;
         }
         if (!test_factor ())
         {
            return false;
         }
      }
      return true;
}

bool PasParser::test_factor ()
{
      if (isSymbol (NUMBER))
      {
         if (!test_int_value_expr ())
         {
            return false;
         }
      }
      else if (isSymbol (REAL_NUMBER))
      {
         if (!test_float_value_expr ())
         {
            return false;
         }
      }
      else if (isSymbol (STRING_LITERAL))
      {
         if (!test_string_value_expr ())
         {
            return false;
         }
      }
      else if (isSymbol (CHAR_LITERAL))
      {
         if (!test_char_value_expr ())
         {
            return false;
         }
      }
      else if (isSymbol (KEYWORD_not))
      {
         if (!test_not_expr ())
         {
            return false;
         }
      }
      else if (isSymbol (LITERAL_4))
      {
         if (!test_plus_expr ())
         {
            return false;
         }
      }
      else if (isSymbol (LITERAL_6))
      {
         if (!test_minus_expr ())
         {
            return false;
         }
      }
      else if (isSymbol (LITERAL_19))
      {
         if (!test_adr_expr ())
         {
            return false;
         }
      }
      else if (isSymbol (LITERAL_22))
      {
         if (!test_ctrl_char_expr ())
         {
            return false;
         }
      }
      else if (isSymbol (KEYWORD_nil))
      {
         if (!test_nil_expr ())
         {
            return false;
         }
      }
      else if (isSymbol (LITERAL_20))
      {
         if (!test_set_expr ())
         {
            return false;
         }
      }
      else if (isSymbol (KEYWORD_string) && test_2 ())
      {
         if (!test_string_type_expr ())
         {
            return false;
         }
      }
      else if (testSymbols (set_2))
      {
         if (!test_reference ())
         {
            return false;
         }
      }
      else {
         return false;
      }
      return true;
}

bool PasParser::test_int_value_expr ()
{
      if (symbol != NUMBER)
      {
         return false;
      }
      nextToken ();
      return true;
}

bool PasParser::test_float_value_expr ()
{
      if (symbol != REAL_NUMBER)
      {
         return false;
      }
      nextToken ();
      return true;
}

bool PasParser::test_string_value_expr ()
{
      if (symbol != STRING_LITERAL)
      {
         return false;
      }
      nextToken ();
      return true;
}

bool PasParser::test_char_value_expr ()
{
      if (symbol != CHAR_LITERAL)
      {
         return false;
      }
      nextToken ();
      return true;
}

bool PasParser::test_not_expr ()
{
      if (symbol != KEYWORD_not)
      {
         return false;
      }
      nextToken ();
      if (!test_factor ())
      {
         return false;
      }
      return true;
}

bool PasParser::test_plus_expr ()
{
      if (symbol != LITERAL_4)
      {
         return false;
      }
      nextToken ();
      if (!test_factor ())
      {
         return false;
      }
      return true;
}

bool PasParser::test_minus_expr ()
{
      if (symbol != LITERAL_6)
      {
         return false;
      }
      nextToken ();
      if (!test_factor ())
      {
         return false;
      }
      return true;
}

bool PasParser::test_adr_expr ()
{
      if (symbol != LITERAL_19)
      {
         return false;
      }
      nextToken ();
      if (!test_factor ())
      {
         return false;
      }
      return true;
}

bool PasParser::test_ctrl_char_expr ()
{
      if (symbol != LITERAL_22)
      {
         return false;
      }
      nextToken ();
      if (symbol != IDENT)
      {
         return false;
      }
      nextToken ();
      return true;
}

bool PasParser::test_nil_expr ()
{
      if (symbol != KEYWORD_nil)
      {
         return false;
      }
      nextToken ();
      return true;
}

bool PasParser::test_set_expr ()
{
      if (symbol != LITERAL_20)
      {
         return false;
      }
      nextToken ();
      if (testSymbols (set_0))
      {
         if (!test_elem_sect ())
         {
            return false;
         }
      }
      if (symbol != LITERAL_21)
      {
         return false;
      }
      nextToken ();
      return true;
}

bool PasParser::test_elem_sect ()
{
      if (!test_elem_item ())
      {
         return false;
      }
      while (isSymbol (LITERAL_5))
      {
         nextToken ();
         if (!test_elem_item ())
         {
            return false;
         }
      }
      return true;
}

bool PasParser::test_elem_item ()
{
      if (!test_expr ())
      {
         return false;
      }
      if (isSymbol (LITERAL_8))
      {
         nextToken ();
         if (!test_expr ())
         {
            return false;
         }
      }
      return true;
}

bool PasParser::test_string_type_expr ()
{
      if (symbol != KEYWORD_string)
      {
         return false;
      }
      nextToken ();
      if (symbol != LITERAL_1)
      {
         return false;
      }
      nextToken ();
      if (!test_expr ())
      {
         return false;
      }
      if (symbol != LITERAL_2)
      {
         return false;
      }
      nextToken ();
      return true;
}

bool PasParser::test_reference ()
{
      if (!test_variable ())
      {
         return false;
      }
      while (isSymbol (LITERAL_20) || isSymbol (LITERAL_1) || isSymbol (LITERAL_22) || isSymbol (LITERAL_7))
      {
         if (isSymbol (LITERAL_20))
         {
            if (!test_index_expr ())
            {
               return false;
            }
         }
         else if (isSymbol (LITERAL_1))
         {
            if (!test_call_expr ())
            {
               return false;
            }
         }
         else if (isSymbol (LITERAL_22))
         {
            if (!test_deref_expr ())
            {
               return false;
            }
         }
         else if (isSymbol (LITERAL_7))
         {
            if (!test_field_expr ())
            {
               return false;
            }
         }
         else {
            return false;
         }
      }
      return true;
}

bool PasParser::test_variable ()
{
      if (isSymbol (IDENT))
      {
         if (!test_ident_expr ())
         {
            return false;
         }
      }
      else if (isSymbol (KEYWORD_default) || isSymbol (KEYWORD_read) || isSymbol (KEYWORD_write))
      {
         if (!test_directive_expr ())
         {
            return false;
         }
      }
      else if (isSymbol (LITERAL_1))
      {
         if (!test_sub_expr ())
         {
            return false;
         }
      }
      else if (isSymbol (KEYWORD_inherited))
      {
         if (!test_super_expr ())
         {
            return false;
         }
      }
      else {
         return false;
      }
      return true;
}

bool PasParser::test_ident_expr ()
{
      if (symbol != IDENT)
      {
         return false;
      }
      nextToken ();
      return true;
}

bool PasParser::test_directive_expr ()
{
      if (isSymbol (KEYWORD_read))
      {
         nextToken ();
      }
      else if (isSymbol (KEYWORD_write))
      {
         nextToken ();
      }
      else if (isSymbol (KEYWORD_default))
      {
         nextToken ();
      }
      else {
         return false;
      }
      return true;
}

bool PasParser::test_sub_expr ()
{
      if (symbol != LITERAL_1)
      {
         return false;
      }
      nextToken ();
      if (isSymbol (IDENT) && test_1 ())
      {
         if (!test_struct_sect ())
         {
            return false;
         }
      }
      else if (testSymbols (set_0))
      {
         if (!test_expr ())
         {
            return false;
         }
         while (isSymbol (LITERAL_5))
         {
            nextToken ();
            if (!test_expr ())
            {
               return false;
            }
         }
      }
      else {
         return false;
      }
      if (symbol != LITERAL_2)
      {
         return false;
      }
      nextToken ();
      return true;
}

bool PasParser::test_struct_sect ()
{
      if (!test_struct_item ())
      {
         return false;
      }
      while (isSymbol (LITERAL_12))
      {
         nextToken ();
         if (isSymbol (IDENT))
         {
            if (!test_struct_item ())
            {
               return false;
            }
         }
      }
      return true;
}

bool PasParser::test_struct_item ()
{
      if (symbol != IDENT)
      {
         return false;
      }
      nextToken ();
      if (symbol != LITERAL_10)
      {
         return false;
      }
      nextToken ();
      if (!test_expr ())
      {
         return false;
      }
      return true;
}

bool PasParser::test_super_expr ()
{
      if (symbol != KEYWORD_inherited)
      {
         return false;
      }
      nextToken ();
      if (isSymbol (IDENT))
      {
         nextToken ();
      }
      return true;
}

bool PasParser::test_index_expr ()
{
      if (symbol != LITERAL_20)
      {
         return false;
      }
      nextToken ();
      if (!test_index_expr_list ())
      {
         return false;
      }
      if (symbol != LITERAL_21)
      {
         return false;
      }
      nextToken ();
      return true;
}

bool PasParser::test_index_expr_list ()
{
      if (!test_index_expr_item ())
      {
         return false;
      }
      while (isSymbol (LITERAL_5))
      {
         nextToken ();
         if (!test_index_expr_item ())
         {
            return false;
         }
      }
      return true;
}

bool PasParser::test_index_expr_item ()
{
      if (!test_expr ())
      {
         return false;
      }
      return true;
}

bool PasParser::test_call_expr ()
{
      if (symbol != LITERAL_1)
      {
         return false;
      }
      nextToken ();
      if (testSymbols (set_0))
      {
         if (!test_arg_list ())
         {
            return false;
         }
      }
      if (symbol != LITERAL_2)
      {
         return false;
      }
      nextToken ();
      return true;
}

bool PasParser::test_arg_list ()
{
      if (!test_arg_item ())
      {
         return false;
      }
      while (isSymbol (LITERAL_5))
      {
         nextToken ();
         if (!test_arg_item ())
         {
            return false;
         }
      }
      return true;
}

bool PasParser::test_arg_item ()
{
      if (!test_expr ())
      {
         return false;
      }
      if (isSymbol (LITERAL_10))
      {
         nextToken ();
         if (!test_expr ())
         {
            return false;
         }
         if (isSymbol (LITERAL_10))
         {
            nextToken ();
            if (!test_expr ())
            {
               return false;
            }
         }
      }
      return true;
}

bool PasParser::test_deref_expr ()
{
      if (symbol != LITERAL_22)
      {
         return false;
      }
      nextToken ();
      return true;
}

bool PasParser::test_field_expr ()
{
      if (symbol != LITERAL_7)
      {
         return false;
      }
      nextToken ();
      if (symbol != IDENT)
      {
         return false;
      }
      nextToken ();
      return true;
}

bool PasParser::test_array_type ()
{
      if (symbol != KEYWORD_array)
      {
         return false;
      }
      nextToken ();
      if (isSymbol (LITERAL_20))
      {
         nextToken ();
         if (!test_index_type_sect ())
         {
            return false;
         }
         if (symbol != LITERAL_21)
         {
            return false;
         }
         nextToken ();
      }
      if (symbol != KEYWORD_of)
      {
         return false;
      }
      nextToken ();
      if (!test_type ())
      {
         return false;
      }
      return true;
}

bool PasParser::test_index_type_sect ()
{
      if (!test_index_type_item ())
      {
         return false;
      }
      while (isSymbol (LITERAL_5))
      {
         nextToken ();
         if (!test_index_type_item ())
         {
            return false;
         }
      }
      return true;
}

bool PasParser::test_index_type_item ()
{
      if (!test_type ())
      {
         return false;
      }
      return true;
}

bool PasParser::test_set_type ()
{
      if (symbol != KEYWORD_set)
      {
         return false;
      }
      nextToken ();
      if (symbol != KEYWORD_of)
      {
         return false;
      }
      nextToken ();
      if (!test_type ())
      {
         return false;
      }
      return true;
}

bool PasParser::test_file_type ()
{
      if (symbol != KEYWORD_file)
      {
         return false;
      }
      nextToken ();
      if (isSymbol (KEYWORD_of))
      {
         nextToken ();
         if (!test_type ())
         {
            return false;
         }
      }
      return true;
}

bool PasParser::test_record_type ()
{
      if (isSymbol (KEYWORD_packed))
      {
         nextToken ();
      }
      if (symbol != KEYWORD_record)
      {
         return false;
      }
      nextToken ();
      if (!test_field_sect ())
      {
         return false;
      }
      if (symbol != KEYWORD_end)
      {
         return false;
      }
      nextToken ();
      return true;
}

bool PasParser::test_field_sect ()
{
      while (isSymbol (IDENT))
      {
         if (!test_field_decl ())
         {
            return false;
         }
      }
      return true;
}

bool PasParser::test_field_decl ()
{
      if (!test_field_ident ())
      {
         return false;
      }
      while (isSymbol (LITERAL_5))
      {
         nextToken ();
         if (!test_field_ident ())
         {
            return false;
         }
      }
      if (symbol != LITERAL_10)
      {
         return false;
      }
      nextToken ();
      if (!test_type ())
      {
         return false;
      }
      if (symbol != LITERAL_12)
      {
         return false;
      }
      nextToken ();
      return true;
}

bool PasParser::test_field_ident ()
{
      if (symbol != IDENT)
      {
         return false;
      }
      nextToken ();
      return true;
}

bool PasParser::test_class_type ()
{
      if (symbol != KEYWORD_class)
      {
         return false;
      }
      nextToken ();
      if (isSymbol (LITERAL_1))
      {
         nextToken ();
         if (!test_ifc_type ())
         {
            return false;
         }
         if (isSymbol (LITERAL_5))
         {
            nextToken ();
            if (!test_interface_sect ())
            {
               return false;
            }
         }
         if (symbol != LITERAL_2)
         {
            return false;
         }
         nextToken ();
      }
      if (testSymbols (set_7))
      {
         if (!test_components_sect ())
         {
            return false;
         }
         if (symbol != KEYWORD_end)
         {
            return false;
         }
         nextToken ();
      }
      return true;
}

bool PasParser::test_ifc_type ()
{
      if (!test_simple_alias_type ())
      {
         return false;
      }
      return true;
}

bool PasParser::test_simple_alias_type ()
{
      if (!test_qualified_name ())
      {
         return false;
      }
      return true;
}

bool PasParser::test_qualified_name ()
{
      if (symbol != IDENT)
      {
         return false;
      }
      nextToken ();
      while (isSymbol (LITERAL_7))
      {
         if (!test_cont_name ())
         {
            return false;
         }
      }
      return true;
}

bool PasParser::test_cont_name ()
{
      if (symbol != LITERAL_7)
      {
         return false;
      }
      nextToken ();
      if (symbol != IDENT)
      {
         return false;
      }
      nextToken ();
      return true;
}

bool PasParser::test_interface_sect ()
{
      if (!test_interface_item ())
      {
         return false;
      }
      while (isSymbol (LITERAL_5))
      {
         nextToken ();
         if (!test_interface_item ())
         {
            return false;
         }
      }
      return true;
}

bool PasParser::test_interface_item ()
{
      if (!test_ifc_type ())
      {
         return false;
      }
      return true;
}

bool PasParser::test_components_sect ()
{
      if (!test_components_first_item ())
      {
         return false;
      }
      while (testSymbols (set_8))
      {
         if (!test_components_item ())
         {
            return false;
         }
      }
      return true;
}

bool PasParser::test_components_first_item ()
{
      if (!test_member_sect ())
      {
         return false;
      }
      return true;
}

bool PasParser::test_member_sect ()
{
      while (testSymbols (set_9))
      {
         if (!test_member_decl ())
         {
            return false;
         }
      }
      return true;
}

bool PasParser::test_member_decl ()
{
      if (isSymbol (IDENT))
      {
         if (!test_field_decl ())
         {
            return false;
         }
      }
      else if (testSymbols (set_10))
      {
         if (!test_method_decl ())
         {
            return false;
         }
      }
      else if (isSymbol (KEYWORD_property))
      {
         if (!test_property_decl ())
         {
            return false;
         }
      }
      else {
         return false;
      }
      return true;
}

bool PasParser::test_method_decl ()
{
      if (!test_proc_head ())
      {
         return false;
      }
      while (isSymbol (KEYWORD_virtual) || isSymbol (KEYWORD_dynamic) || isSymbol (KEYWORD_override) || isSymbol (KEYWORD_abstract))
      {
         if (isSymbol (KEYWORD_virtual))
         {
            nextToken ();
            if (symbol != LITERAL_12)
            {
               return false;
            }
            nextToken ();
         }
         else if (isSymbol (KEYWORD_dynamic))
         {
            nextToken ();
            if (symbol != LITERAL_12)
            {
               return false;
            }
            nextToken ();
         }
         else if (isSymbol (KEYWORD_override))
         {
            nextToken ();
            if (symbol != LITERAL_12)
            {
               return false;
            }
            nextToken ();
         }
         else if (isSymbol (KEYWORD_abstract))
         {
            nextToken ();
            if (symbol != LITERAL_12)
            {
               return false;
            }
            nextToken ();
         }
         else {
            return false;
         }
      }
      return true;
}

bool PasParser::test_proc_head ()
{
      if (isSymbol (KEYWORD_class))
      {
         nextToken ();
      }
      if (isSymbol (KEYWORD_procedure))
      {
         nextToken ();
      }
      else if (isSymbol (KEYWORD_function))
      {
         nextToken ();
      }
      else if (isSymbol (KEYWORD_constructor))
      {
         nextToken ();
      }
      else if (isSymbol (KEYWORD_destructor))
      {
         nextToken ();
      }
      else {
         return false;
      }
      if (!test_qualified_name ())
      {
         return false;
      }
      if (!test_formal_param_list ())
      {
         return false;
      }
      if (isSymbol (LITERAL_10))
      {
         nextToken ();
         if (!test_result_type ())
         {
            return false;
         }
      }
      if (symbol != LITERAL_12)
      {
         return false;
      }
      nextToken ();
      return true;
}

bool PasParser::test_formal_param_list ()
{
      if (isSymbol (LITERAL_1))
      {
         nextToken ();
         if (!test_param_item ())
         {
            return false;
         }
         while (isSymbol (LITERAL_12))
         {
            nextToken ();
            if (!test_param_item ())
            {
               return false;
            }
         }
         if (symbol != LITERAL_2)
         {
            return false;
         }
         nextToken ();
      }
      return true;
}

bool PasParser::test_param_item ()
{
      if (isSymbol (KEYWORD_var))
      {
         nextToken ();
      }
      else if (isSymbol (KEYWORD_const))
      {
         nextToken ();
      }
      else if (isSymbol (KEYWORD_out))
      {
         nextToken ();
      }
      else {
      }
      if (!test_param_ident ())
      {
         return false;
      }
      while (isSymbol (LITERAL_5))
      {
         nextToken ();
         if (!test_param_ident ())
         {
            return false;
         }
      }
      if (isSymbol (LITERAL_10))
      {
         nextToken ();
         if (!test_param_type ())
         {
            return false;
         }
         if (isSymbol (LITERAL_16))
         {
            nextToken ();
            if (!test_expr ())
            {
               return false;
            }
         }
      }
      return true;
}

bool PasParser::test_param_ident ()
{
      if (symbol != IDENT)
      {
         return false;
      }
      nextToken ();
      return true;
}

bool PasParser::test_param_type ()
{
      if (isSymbol (IDENT))
      {
         if (!test_simple_alias_type ())
         {
            return false;
         }
      }
      else if (isSymbol (KEYWORD_string))
      {
         if (!test_simple_string_type ())
         {
            return false;
         }
      }
      else if (isSymbol (KEYWORD_file))
      {
         if (!test_simple_file_type ())
         {
            return false;
         }
      }
      else {
         return false;
      }
      return true;
}

bool PasParser::test_simple_string_type ()
{
      if (symbol != KEYWORD_string)
      {
         return false;
      }
      nextToken ();
      return true;
}

bool PasParser::test_simple_file_type ()
{
      if (symbol != KEYWORD_file)
      {
         return false;
      }
      nextToken ();
      return true;
}

bool PasParser::test_result_type ()
{
      if (isSymbol (IDENT))
      {
         if (!test_simple_alias_type ())
         {
            return false;
         }
      }
      else if (isSymbol (KEYWORD_string))
      {
         if (!test_simple_string_type ())
         {
            return false;
         }
      }
      else {
         return false;
      }
      return true;
}

bool PasParser::test_property_decl ()
{
      if (symbol != KEYWORD_property)
      {
         return false;
      }
      nextToken ();
      if (symbol != IDENT)
      {
         return false;
      }
      nextToken ();
      if (isSymbol (LITERAL_20))
      {
         if (!test_property_param_list ())
         {
            return false;
         }
      }
      if (isSymbol (LITERAL_10))
      {
         nextToken ();
         if (!test_result_type ())
         {
            return false;
         }
      }
      if (isSymbol (KEYWORD_read))
      {
         nextToken ();
         if (!test_expr ())
         {
            return false;
         }
      }
      if (isSymbol (KEYWORD_write))
      {
         nextToken ();
         if (!test_expr ())
         {
            return false;
         }
      }
      if (isSymbol (KEYWORD_stored))
      {
         nextToken ();
      }
      if (isSymbol (KEYWORD_default))
      {
         nextToken ();
      }
      if (isSymbol (KEYWORD_nodefault))
      {
         nextToken ();
      }
      if (isSymbol (KEYWORD_implements))
      {
         nextToken ();
         if (!test_interface_sect ())
         {
            return false;
         }
      }
      if (isSymbol (LITERAL_12) && test_4 ())
      {
         nextToken ();
         if (symbol != KEYWORD_default)
         {
            return false;
         }
         nextToken ();
      }
      if (symbol != LITERAL_12)
      {
         return false;
      }
      nextToken ();
      return true;
}

bool PasParser::test_property_param_list ()
{
      if (symbol != LITERAL_20)
      {
         return false;
      }
      nextToken ();
      if (!test_param_item ())
      {
         return false;
      }
      while (isSymbol (LITERAL_12))
      {
         nextToken ();
         if (!test_param_item ())
         {
            return false;
         }
      }
      if (symbol != LITERAL_21)
      {
         return false;
      }
      nextToken ();
      return true;
}

bool PasParser::test_components_item ()
{
      if (isSymbol (KEYWORD_private))
      {
         nextToken ();
      }
      else if (isSymbol (KEYWORD_protected))
      {
         nextToken ();
      }
      else if (isSymbol (KEYWORD_public))
      {
         nextToken ();
      }
      else if (isSymbol (KEYWORD_published))
      {
         nextToken ();
      }
      else if (isSymbol (KEYWORD_automated))
      {
         nextToken ();
      }
      else {
         return false;
      }
      if (!test_member_sect ())
      {
         return false;
      }
      return true;
}

bool PasParser::test_interface_type ()
{
      if (symbol != KEYWORD_interface)
      {
         return false;
      }
      nextToken ();
      if (isSymbol (LITERAL_1))
      {
         nextToken ();
         if (!test_interface_sect ())
         {
            return false;
         }
         if (symbol != LITERAL_2)
         {
            return false;
         }
         nextToken ();
      }
      if (!test_components_sect ())
      {
         return false;
      }
      if (symbol != KEYWORD_end)
      {
         return false;
      }
      nextToken ();
      return true;
}

bool PasParser::test_proc_type ()
{
      if (isSymbol (KEYWORD_procedure))
      {
         nextToken ();
      }
      else if (isSymbol (KEYWORD_function))
      {
         nextToken ();
      }
      else {
         return false;
      }
      if (!test_formal_param_list ())
      {
         return false;
      }
      if (isSymbol (LITERAL_10))
      {
         nextToken ();
         if (!test_result_type ())
         {
            return false;
         }
      }
      if (isSymbol (KEYWORD_of))
      {
         nextToken ();
         if (symbol != KEYWORD_object)
         {
            return false;
         }
         nextToken ();
      }
      if (isSymbol (KEYWORD_register) || isSymbol (KEYWORD_pascal) || isSymbol (KEYWORD_cdecl) || isSymbol (KEYWORD_stdcall) || isSymbol (KEYWORD_safecall))
      {
         if (isSymbol (KEYWORD_register))
         {
            nextToken ();
         }
         else if (isSymbol (KEYWORD_pascal))
         {
            nextToken ();
         }
         else if (isSymbol (KEYWORD_cdecl))
         {
            nextToken ();
         }
         else if (isSymbol (KEYWORD_stdcall))
         {
            nextToken ();
         }
         else if (isSymbol (KEYWORD_safecall))
         {
            nextToken ();
         }
         else {
            return false;
         }
      }
      return true;
}

bool PasParser::test_pointer_type ()
{
      if (symbol != LITERAL_22)
      {
         return false;
      }
      nextToken ();
      if (!test_type ())
      {
         return false;
      }
      return true;
}

bool PasParser::test_range_type ()
{
      if (!test_simple_expr ())
      {
         return false;
      }
      if (symbol != LITERAL_8)
      {
         return false;
      }
      nextToken ();
      if (!test_simple_expr ())
      {
         return false;
      }
      return true;
}

bool PasParser::test_enum_type ()
{
      if (symbol != LITERAL_1)
      {
         return false;
      }
      nextToken ();
      if (!test_enum_sect ())
      {
         return false;
      }
      if (symbol != LITERAL_2)
      {
         return false;
      }
      nextToken ();
      return true;
}

bool PasParser::test_enum_sect ()
{
      if (!test_enum_item ())
      {
         return false;
      }
      while (isSymbol (LITERAL_5))
      {
         nextToken ();
         if (!test_enum_item ())
         {
            return false;
         }
      }
      return true;
}

bool PasParser::test_enum_item ()
{
      if (symbol != IDENT)
      {
         return false;
      }
      nextToken ();
      return true;
}

bool PasParser::test_alias_type ()
{
      if (!test_qualified_name ())
      {
         return false;
      }
      return true;
}

bool PasParser::isSymbol (CmmSymbol sym)
{
      return symbol == sym;
}

void PasParser::checkSymbol (CmmSymbol sym)
{
      if (symbol != sym)
      {
         stop (conv (sym) + " expected");
      }
      advance ();
}

bool PasParser::testSymbols (const unsigned char table [ ])
{
      int pos = symbol / 8;
      int bit = symbol % 8;
      return table [pos]  &  (1 << bit);
}

void PasParser::on_ident_expr (TIdentExpr * item)
{
}

void PasParser::on_directive_expr (TDirectiveExpr * item)
{
}

void PasParser::on_field_expr (TFieldExpr * item)
{
}

void PasParser::on_param (TParamIdent * item)
{
}

void PasParser::add_param (TParamItem * item)
{
}

void PasParser::open_class (TClassType * item)
{
}

void PasParser::close_class (TClassType * item)
{
}

void PasParser::open_interface (TInterfaceType * item)
{
}

void PasParser::close_interface (TInterfaceType * item)
{
}

void PasParser::on_field (TFieldItem * item)
{
}

void PasParser::add_field (TFieldDecl * item)
{
}

void PasParser::open_proc (TProcDecl * item)
{
}

void PasParser::close_proc (TProcDecl * item)
{
}

void PasParser::simple_type ()
{
}

void PasParser::on_const (TConstDecl * item)
{
}

void PasParser::add_const (TConstDecl * item)
{
}

void PasParser::on_type (TTypeDecl * item)
{
}

void PasParser::add_type (TTypeDecl * item)
{
}

void PasParser::on_var (TVarItem * item)
{
}

void PasParser::add_var (TVarDecl * item)
{
}

void PasParser::on_proc (TProcDecl * item)
{
}

void PasParser::on_begin_proc (TProcDecl * item)
{
}

void PasParser::on_end_proc (TProcDecl * item)
{
}

void PasParser::on_tail_proc (TProcDecl * item)
{
}

void PasParser::on_import (TImportItem * item)
{
}

void PasParser::open_unit (TUnitModule * item)
{
}

void PasParser::close_module (TUnitModule * item)
{
}

void PasParser::open_program (TProgramModule * item)
{
}

void PasParser::close_program (TProgramModule * item)
{
}

void PasParser::open_library (TLibraryModule * item)
{
}

void PasParser::close_library (TLibraryModule * item)
{
}

CLOSE_NAMESPACE
