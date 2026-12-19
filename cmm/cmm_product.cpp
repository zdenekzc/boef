#include "cmm_product.hpp"

OPEN_NAMESPACE


void CmmProduct::send_identifier (string param)
{
   send (param);
}

void CmmProduct::send_number (string param)
{
   send (param);
}

void CmmProduct::send_real_number (string param)
{
   send (param);
}

void CmmProduct::send_character_literal (string param)
{
   send (param);
}

void CmmProduct::send_string_literal (string param)
{
   send (param);
}

void CmmProduct::send_string_cont (CmmStringCont * param)
{
   assert (param != NULL);
   CmmStringItem * subitem = param->first;
   while (subitem != NULL)
   {
      style_new_line ();
      send_string_item (subitem);
      subitem = subitem->next;
   }
}

void CmmProduct::send_string_item (CmmStringItem * param)
{
   assert (param != NULL);
   send_string_literal (param->value);
}

void CmmProduct::send_lambda_capture_list (CmmLambdaCaptures * param)
{
   assert (param != NULL);
   CmmLambdaCapture * subitem = param->first;
   if (subitem != NULL)
   {
      send_lambda_capture (subitem);
      subitem = subitem->next;
      while (subitem != NULL)
      {
         send (",");
         send_lambda_capture (subitem);
         subitem = subitem->next;
      }
   }
}

void CmmProduct::send_lambda_capture (CmmLambdaCapture * param)
{
   assert (param != NULL);
   if (param->by_copy)
   {
      send ("=");
   }
   else if (param->by_reference)
   {
      send ("&");
      if (param->name != "")
      {
         send_identifier (param->name);
      }
   }
   else if (param->a_this)
   {
      send ("this");
   }
   else if (param->name != "")
   {
      send_identifier (param->name);
   }
}

void CmmProduct::send_modern_cast_expr (CmmModernCastExpr * param)
{
   assert (param != NULL);
   if (param->cast_kind == dynamicCast)
   {
      send ("dynamic_cast");
   }
   else if (param->cast_kind == staticCast)
   {
      send ("static_cast");
   }
   else if (param->cast_kind == constCast)
   {
      send ("const_cast");
   }
   else if (param->cast_kind == reinterpreterCast)
   {
      send ("reinterpret_cast");
   }
   send ("<");
   style_no_space ();
   send_type_id (param->type);
   style_no_space ();
   send (">");
   send ("(");
   send_expr (param->param);
   send (")");
}

void CmmProduct::send_expr_list (CmmItemSect * param)
{
   assert (param != NULL);
   CmmItem * subitem = param->first;
   if (subitem != NULL)
   {
      send_versatile_expr (subitem);
      subitem = subitem->next;
      while (subitem != NULL)
      {
         send (",");
         send_versatile_expr (subitem);
         subitem = subitem->next;
      }
   }
}

void CmmProduct::send_allocation_expr (CmmNewExpr * param)
{
   assert (param != NULL);
   send ("new");
   if (param->place != NULL)
   {
      send_expr (param->place);
      if (param->type1 != NULL)
      {
         send_new_type_id (param->type1);
      }
   }
   else if (param->type1 != NULL)
   {
      send_new_type_id (param->type1);
   }
   if (param->init_list != NULL)
   {
      send ("(");
      send_expr_list (param->init_list);
      send (")");
   }
}

void CmmProduct::send_new_type_id (CmmNewTypeId * param)
{
   assert (param != NULL);
   CmmNewArrayLimit * subitem = param->first;
   send_type_specifiers (param->type_spec);
   send_ptr_specifier_list (param->ptr);
   while (subitem != NULL)
   {
      send_allocation_array_limit (subitem);
      subitem = subitem->next;
   }
}

void CmmProduct::send_allocation_array_limit (CmmNewArrayLimit * param)
{
   assert (param != NULL);
   send ("[");
   send_expr (param->value);
   send ("]");
}

void CmmProduct::send_deallocation_expr (CmmDeleteExpr * param)
{
   assert (param != NULL);
   send ("delete");
   if (param->a_array)
   {
      send ("[");
      send ("]");
   }
   send_expr (param->param);
}

void CmmProduct::send_stat (CmmItem * param)
{
   assert (param != NULL);
   if (param->kind == emptyStat)
   {
      CmmEmptyStat * param0 = param->conv_CmmEmptyStat ();
      send_empty_stat (param0->conv_CmmEmptyStat ());
   }
   else if (param->kind == compoundStat)
   {
      CmmCompoundStat * param0 = param->conv_CmmCompoundStat ();
      send_compound_stat (param0->conv_CmmCompoundStat ());
   }
   else if (param->kind == ifStat)
   {
      CmmIfStat * param0 = param->conv_CmmIfStat ();
      send_if_stat (param0->conv_CmmIfStat ());
   }
   else if (param->kind == whileStat)
   {
      CmmWhileStat * param0 = param->conv_CmmWhileStat ();
      send_while_stat (param0->conv_CmmWhileStat ());
   }
   else if (param->kind == doStat)
   {
      CmmDoStat * param0 = param->conv_CmmDoStat ();
      send_do_stat (param0->conv_CmmDoStat ());
   }
   else if (param->kind == forStat)
   {
      CmmForStat * param0 = param->conv_CmmForStat ();
      send_for_stat (param0->conv_CmmForStat ());
   }
   else if (param->kind == switchStat)
   {
      CmmSwitchStat * param0 = param->conv_CmmSwitchStat ();
      send_switch_stat (param0->conv_CmmSwitchStat ());
   }
   else if (param->kind == caseStat)
   {
      CmmCaseStat * param0 = param->conv_CmmCaseStat ();
      send_case_stat (param0->conv_CmmCaseStat ());
   }
   else if (param->kind == defaultStat)
   {
      CmmDefaultStat * param0 = param->conv_CmmDefaultStat ();
      send_default_stat (param0->conv_CmmDefaultStat ());
   }
   else if (param->kind == breakStat)
   {
      CmmBreakStat * param0 = param->conv_CmmBreakStat ();
      send_break_stat (param0->conv_CmmBreakStat ());
   }
   else if (param->kind == continueStat)
   {
      CmmContinueStat * param0 = param->conv_CmmContinueStat ();
      send_continue_stat (param0->conv_CmmContinueStat ());
   }
   else if (param->kind == returnStat)
   {
      CmmReturnStat * param0 = param->conv_CmmReturnStat ();
      send_return_stat (param0->conv_CmmReturnStat ());
   }
   else if (param->kind == gotoStat)
   {
      CmmGotoStat * param0 = param->conv_CmmGotoStat ();
      send_goto_stat (param0->conv_CmmGotoStat ());
   }
   else if (param->kind == tryStat)
   {
      CmmTryStat * param0 = param->conv_CmmTryStat ();
      send_try_stat (param0->conv_CmmTryStat ());
   }
   else if (param->kind == classDecl)
   {
      CmmClass * param0 = param->conv_CmmClass ();
      send_class_declaration (param0->conv_CmmClass ());
   }
   else if (param->kind == enumDecl)
   {
      CmmEnum * param0 = param->conv_CmmEnum ();
      send_enum_declaration (param0->conv_CmmEnum ());
   }
   else if (param->kind == typedefDecl)
   {
      CmmTypedef * param0 = param->conv_CmmTypedef ();
      send_typedef_declaration (param0->conv_CmmTypedef ());
   }
   else if (param->kind == externDecl)
   {
      CmmExtern * param0 = param->conv_CmmExtern ();
      send_extern_declaration (param0->conv_CmmExtern ());
   }
   else if (param->kind == usingDecl)
   {
      CmmUsing * param0 = param->conv_CmmUsing ();
      send_using_declaration (param0->conv_CmmUsing ());
   }
   else {
      CmmItem * param0 = param->conv_CmmItem ();
      send_flexible_stat (param0);
   }
}

void CmmProduct::send_nested_stat (CmmItem * param)
{
   assert (param != NULL);
   style_indent ();
   send_stat (param);
   style_unindent ();
}

void CmmProduct::send_tail_stat (CmmItem * param)
{
   assert (param != NULL);
   style_indent ();
   send_stat (param);
   style_unindent ();
}

void CmmProduct::send_empty_stat (CmmEmptyStat * param)
{
   assert (param != NULL);
   send (";");
}

void CmmProduct::send_compound_stat (CmmCompoundStat * param)
{
   assert (param != NULL);
   send ("{");
   style_indent ();
   send_statement_list (param->body);
   style_unindent ();
   send ("}");
}

void CmmProduct::send_statement_list (CmmItemSect * param)
{
   assert (param != NULL);
   CmmItem * subitem = param->first;
   while (subitem != NULL)
   {
      style_new_line ();
      send_stat (subitem);
      subitem = subitem->next;
   }
}

void CmmProduct::send_if_stat (CmmIfStat * param)
{
   assert (param != NULL);
   send ("if");
   send ("(");
   send_condition (param->cond);
   send (")");
   send_nested_stat (param->then_stat);
   if (param->else_stat != NULL)
   {
      style_new_line ();
      send ("else");
      send_tail_stat (param->else_stat);
   }
}

void CmmProduct::send_while_stat (CmmWhileStat * param)
{
   assert (param != NULL);
   send ("while");
   send ("(");
   send_condition (param->cond);
   send (")");
   send_nested_stat (param->body);
}

void CmmProduct::send_do_stat (CmmDoStat * param)
{
   assert (param != NULL);
   send ("do");
   send_nested_stat (param->body);
   send ("while");
   send ("(");
   send_expr (param->cond_expr);
   send (")");
   send (";");
}

void CmmProduct::send_for_stat (CmmForStat * param)
{
   assert (param != NULL);
   send ("for");
   send ("(");
   if (param->from_expr != NULL)
   {
      send_condition (param->from_expr);
   }
   if (param->iter_expr != NULL)
   {
      send (":");
      send_expr (param->iter_expr);
   }
   else {
      send (";");
      if (param->cond_expr != NULL)
      {
         send_expr (param->cond_expr);
      }
      send (";");
      if (param->step_expr != NULL)
      {
         send_expr (param->step_expr);
      }
   }
   send (")");
   send_nested_stat (param->body);
}

void CmmProduct::send_switch_stat (CmmSwitchStat * param)
{
   assert (param != NULL);
   send ("switch");
   send ("(");
   send_condition (param->cond);
   send (")");
   send_nested_stat (param->body);
}

void CmmProduct::send_case_stat (CmmCaseStat * param)
{
   assert (param != NULL);
   send ("case");
   send_expr (param->case_expr);
   if (param->case_high != NULL)
   {
      send ("...");
      send_expr (param->case_high);
   }
   send (":");
}

void CmmProduct::send_default_stat (CmmDefaultStat * param)
{
   assert (param != NULL);
   send ("default");
   send (":");
}

void CmmProduct::send_break_stat (CmmBreakStat * param)
{
   assert (param != NULL);
   send ("break");
   send (";");
}

void CmmProduct::send_continue_stat (CmmContinueStat * param)
{
   assert (param != NULL);
   send ("continue");
   send (";");
}

void CmmProduct::send_return_stat (CmmReturnStat * param)
{
   assert (param != NULL);
   send ("return");
   if (param->return_expr != NULL || param->return_list != NULL)
   {
      if (param->return_expr != NULL)
      {
         send_expr (param->return_expr);
      }
      else if (param->return_list != NULL)
      {
         send_initializer_list (param->return_list);
      }
   }
   send (";");
}

void CmmProduct::send_goto_stat (CmmGotoStat * param)
{
   assert (param != NULL);
   send ("goto");
   send_identifier (param->goto_lab);
   send (";");
}

void CmmProduct::send_flexible_stat (CmmItem * param)
{
   assert (param != NULL);
   if (param->kind == labelStat)
   {
      CmmLabelStat * param0 = param->conv_CmmLabelStat ();
      send_expr (param0->inner_expr);
      send_label_stat (param0->conv_CmmLabelStat ());
   }
   else if (param->kind == simpleStat)
   {
      CmmSimpleStat * param0 = param->conv_CmmSimpleStat ();
      send_expr (param0->inner_expr);
      send_simple_stat (param0->conv_CmmSimpleStat ());
   }
   else if (param->kind == withStat)
   {
      CmmWithStat * param0 = param->conv_CmmWithStat ();
      send_expr (param0->inner_expr);
      send_with_stat (param0->conv_CmmWithStat ());
   }
   else if (param->kind == constructorDecl)
   {
      CmmConstructorDecl * param0 = param->conv_CmmConstructorDecl ();
      send_expr (param0->type_spec);
      send_constructor_declaration (param0->conv_CmmConstructorDecl ());
   }
   else if (param->conv_CmmSimpleDecl () != NULL)
   {
      CmmSimpleDecl * param0 = param->conv_CmmSimpleDecl ();
      send_expr (param0->type_spec);
      send_simple_declaration (param0->conv_CmmSimpleDecl ());
   }
}

void CmmProduct::send_simple_stat (CmmSimpleStat * param)
{
   assert (param != NULL);
   send (";");
}

void CmmProduct::send_label_stat (CmmLabelStat * param)
{
   assert (param != NULL);
   style_no_space ();
   send (":");
}

void CmmProduct::send_with_stat (CmmWithStat * param)
{
   assert (param != NULL);
   send_compound_stat (param->body);
}

void CmmProduct::send_versatile_expr (CmmItem * param)
{
   assert (param != NULL);
   if (param->conv_CmmExpr () != NULL)
   {
      CmmExpr * param0 = param->conv_CmmExpr ();
      send_expr (param0->conv_CmmExpr ());
   }
   else if (param->kind == compoundStat)
   {
      CmmCompoundStat * param0 = param->conv_CmmCompoundStat ();
      send_compound_stat (param0->conv_CmmCompoundStat ());
   }
   else if (param->kind == ifStat)
   {
      CmmIfStat * param0 = param->conv_CmmIfStat ();
      send_if_stat (param0->conv_CmmIfStat ());
   }
   else if (param->kind == whileStat)
   {
      CmmWhileStat * param0 = param->conv_CmmWhileStat ();
      send_while_stat (param0->conv_CmmWhileStat ());
   }
   else if (param->kind == doStat)
   {
      CmmDoStat * param0 = param->conv_CmmDoStat ();
      send_do_stat (param0->conv_CmmDoStat ());
   }
   else if (param->kind == forStat)
   {
      CmmForStat * param0 = param->conv_CmmForStat ();
      send_for_stat (param0->conv_CmmForStat ());
   }
   else if (param->kind == switchStat)
   {
      CmmSwitchStat * param0 = param->conv_CmmSwitchStat ();
      send_switch_stat (param0->conv_CmmSwitchStat ());
   }
   else if (param->kind == classDecl)
   {
      CmmClass * param0 = param->conv_CmmClass ();
      send_class_declaration (param0->conv_CmmClass ());
   }
   else if (param->kind == enumDecl)
   {
      CmmEnum * param0 = param->conv_CmmEnum ();
      send_enum_declaration (param0->conv_CmmEnum ());
   }
   else if (param->kind == caseStat)
   {
      CmmCaseStat * param0 = param->conv_CmmCaseStat ();
      send_case_stat (param0->conv_CmmCaseStat ());
   }
   else if (param->kind == defaultStat)
   {
      CmmDefaultStat * param0 = param->conv_CmmDefaultStat ();
      send_default_stat (param0->conv_CmmDefaultStat ());
   }
   else if (param->kind == breakStat)
   {
      CmmBreakStat * param0 = param->conv_CmmBreakStat ();
      send_break_stat (param0->conv_CmmBreakStat ());
   }
   else if (param->kind == continueStat)
   {
      CmmContinueStat * param0 = param->conv_CmmContinueStat ();
      send_continue_stat (param0->conv_CmmContinueStat ());
   }
   else if (param->kind == returnStat)
   {
      CmmReturnStat * param0 = param->conv_CmmReturnStat ();
      send_return_stat (param0->conv_CmmReturnStat ());
   }
   else if (param->kind == gotoStat)
   {
      CmmGotoStat * param0 = param->conv_CmmGotoStat ();
      send_goto_stat (param0->conv_CmmGotoStat ());
   }
   else if (param->kind == tryStat)
   {
      CmmTryStat * param0 = param->conv_CmmTryStat ();
      send_try_stat (param0->conv_CmmTryStat ());
   }
   else if (param->kind == typedefDecl)
   {
      CmmTypedef * param0 = param->conv_CmmTypedef ();
      send_typedef_declaration (param0->conv_CmmTypedef ());
   }
   else if (param->kind == friendDecl)
   {
      CmmFriend * param0 = param->conv_CmmFriend ();
      send_friend_declaration (param0->conv_CmmFriend ());
   }
   else if (param->kind == namespaceDecl)
   {
      CmmNamespace * param0 = param->conv_CmmNamespace ();
      send_namespace_declaration (param0->conv_CmmNamespace ());
   }
   else if (param->kind == usingDecl)
   {
      CmmUsing * param0 = param->conv_CmmUsing ();
      send_using_declaration (param0->conv_CmmUsing ());
   }
   else if (param->kind == externDecl)
   {
      CmmExtern * param0 = param->conv_CmmExtern ();
      send_extern_declaration (param0->conv_CmmExtern ());
   }
   else if (param->kind == templateDecl)
   {
      CmmTemplate * param0 = param->conv_CmmTemplate ();
      send_template_declaration (param0->conv_CmmTemplate ());
   }
}

void CmmProduct::send_decl_specifier (CmmDeclSpec * param)
{
   assert (param != NULL);
   if (param->a_inline || param->a_virtual || param->a_explicit || param->a_constexpr || param->a_mutable || param->a_static || param->a_register || param->a_inline || param->a_virtual || param->a_explicit || param->a_constexpr || param->a_friend || param->a_mutable || param->a_static || param->a_register)
   {
      if (param->a_inline)
      {
         send ("inline");
      }
      else if (param->a_virtual)
      {
         send ("virtual");
      }
      else if (param->a_explicit)
      {
         send ("explicit");
      }
      else if (param->a_constexpr)
      {
         send ("constexpr");
      }
      else if (param->a_mutable)
      {
         send ("mutable");
      }
      else if (param->a_static)
      {
         send ("static");
      }
      else if (param->a_register)
      {
         send ("register");
      }
      if (param->a_inline || param->a_virtual || param->a_explicit || param->a_constexpr || param->a_friend || param->a_mutable || param->a_static || param->a_register)
      {
         if (param->a_inline)
         {
            send ("inline");
         }
         if (param->a_virtual)
         {
            send ("virtual");
         }
         if (param->a_explicit)
         {
            send ("explicit");
         }
         if (param->a_constexpr)
         {
            send ("constexpr");
         }
         if (param->a_friend)
         {
            send ("friend");
         }
         if (param->a_mutable)
         {
            send ("mutable");
         }
         if (param->a_static)
         {
            send ("static");
         }
         if (param->a_register)
         {
            send ("register");
         }
      }
   }
   if (param->a_destructor)
   {
      send ("~");
   }
   send_type_specifiers (param->type_spec);
}

void CmmProduct::send_simple_type (CmmSimpleType * param)
{
   assert (param != NULL);
   if (param->a_signed)
   {
      send ("signed");
      if (param->a_short || param->a_long || param->a_char || param->a_int)
      {
         if (param->a_short)
         {
            send ("short");
            if (param->a_int)
            {
               send ("int");
            }
         }
         else if (param->a_long)
         {
            send ("long");
            if (param->a_long_long || param->a_int)
            {
               if (param->a_long_long)
               {
                  send ("long");
                  if (param->a_int)
                  {
                     send ("int");
                  }
               }
               else if (param->a_int)
               {
                  send ("int");
               }
            }
         }
         else if (param->a_char)
         {
            send ("char");
         }
         else if (param->a_int)
         {
            send ("int");
         }
      }
   }
   else if (param->a_unsigned)
   {
      send ("unsigned");
      if (param->a_short || param->a_long || param->a_char || param->a_int)
      {
         if (param->a_short)
         {
            send ("short");
            if (param->a_int)
            {
               send ("int");
            }
         }
         else if (param->a_long)
         {
            send ("long");
            if (param->a_long_long || param->a_int)
            {
               if (param->a_long_long)
               {
                  send ("long");
                  if (param->a_int)
                  {
                     send ("int");
                  }
               }
               else if (param->a_int)
               {
                  send ("int");
               }
            }
         }
         else if (param->a_char)
         {
            send ("char");
         }
         else if (param->a_int)
         {
            send ("int");
         }
      }
   }
   else if (param->a_short)
   {
      send ("short");
      if (param->a_int || param->a_unsigned || param->a_signed)
      {
         if (param->a_int)
         {
            send ("int");
         }
         else if (param->a_unsigned)
         {
            send ("unsigned");
         }
         else if (param->a_signed)
         {
            send ("signed");
         }
      }
   }
   else if (param->a_long)
   {
      send ("long");
      if (param->a_long_long || param->a_long_double || param->a_int || param->a_unsigned || param->a_signed)
      {
         if (param->a_long_long)
         {
            send ("long");
            if (param->a_int)
            {
               send ("int");
            }
         }
         else if (param->a_long_double)
         {
            send ("double");
         }
         else if (param->a_int)
         {
            send ("int");
         }
         else if (param->a_unsigned)
         {
            send ("unsigned");
            if (param->a_int)
            {
               send ("int");
            }
         }
         else if (param->a_signed)
         {
            send ("signed");
            if (param->a_int)
            {
               send ("int");
            }
         }
      }
   }
   else if (param->a_bool)
   {
      send ("bool");
   }
   else if (param->a_char)
   {
      send ("char");
   }
   else if (param->a_wchar)
   {
      send ("wchar_t");
   }
   else if (param->a_int)
   {
      send ("int");
   }
   else if (param->a_float)
   {
      send ("float");
   }
   else if (param->a_double)
   {
      send ("double");
   }
   else if (param->a_void)
   {
      send ("void");
   }
}

void CmmProduct::send_type_specifiers (CmmType * param)
{
   assert (param != NULL);
   if (param->kind == simpleType)
   {
      CmmSimpleType * param0 = param->conv_CmmSimpleType ();
      send_simple_type (param0->conv_CmmSimpleType ());
   }
   else if (param->conv_CmmName () != NULL)
   {
      CmmName * param0 = param->conv_CmmName ();
      send_expr (param0->conv_CmmName ());
   }
   else if (param->kind == typeName)
   {
      CmmTypename * param0 = param->conv_CmmTypename ();
      send_expr (param0->conv_CmmTypename ());
   }
   else if (param->kind == constSpec)
   {
      CmmConstSpecifier * param0 = param->conv_CmmConstSpecifier ();
      send_expr (param0->conv_CmmConstSpecifier ());
   }
   else if (param->kind == volatileSpec)
   {
      CmmVolatileSpecifier * param0 = param->conv_CmmVolatileSpecifier ();
      send_expr (param0->conv_CmmVolatileSpecifier ());
   }
}

void CmmProduct::send_pointer_declarator (CmmPointerDeclarator * param)
{
   assert (param != NULL);
   send ("*");
   send_cv_specifier_list (param->cv_spec);
   if (param->a_pack)
   {
      send ("...");
   }
   send_declarator (param->inner_declarator);
}

void CmmProduct::send_reference_declarator (CmmReferenceDeclarator * param)
{
   assert (param != NULL);
   if (param->a_rvalue)
   {
      send ("&");
   }
   else if (param->a_rrvalue)
   {
      send ("&&");
   }
   send_cv_specifier_list (param->cv_spec);
   if (param->a_pack)
   {
      send ("...");
   }
   send_declarator (param->inner_declarator);
}

void CmmProduct::send_cv_specifier_list (CmmCvSpecifier * param)
{
   assert (param != NULL);
   if (param->cv_const || param->cv_volatile)
   {
      if (param->cv_const)
      {
         send ("const");
      }
      if (param->cv_volatile)
      {
         send ("volatile");
      }
   }
}

void CmmProduct::send_basic_declarator (CmmBasicDeclarator * param)
{
   assert (param != NULL);
   send_expr (param->qual_name);
   if (param->member_pointer)
   {
      send ("::*");
      send_cv_specifier_list (param->cv_spec);
      send_declarator (param->inner_declarator);
   }
}

void CmmProduct::send_empty_declarator (CmmEmptyDeclarator * param)
{
   assert (param != NULL);
}

void CmmProduct::send_nested_declarator (CmmNestedDeclarator * param)
{
   assert (param != NULL);
   send ("(");
   send_declarator (param->inner_declarator);
   send (")");
}

void CmmProduct::send_array_declarator (CmmArrayDeclarator * param)
{
   assert (param != NULL);
   send ("[");
   if (param->lim != NULL)
   {
      send_expr (param->lim);
   }
   send ("]");
}

void CmmProduct::send_function_declarator (CmmFunctionDeclarator * param)
{
   assert (param != NULL);
   send ("(");
   send_parameter_declaration_list (param->parameters);
   send (")");
   if (param->a_const)
   {
      send ("const");
   }
   if (param->a_volatile)
   {
      send ("volatile");
   }
   if (param->a_lvalue_this || param->a_rvalue_this)
   {
      if (param->a_lvalue_this)
      {
         send ("&");
      }
      else if (param->a_rvalue_this)
      {
         send ("&&");
      }
   }
   if (param->a_override)
   {
      send ("override");
   }
   if (param->a_noexcept)
   {
      send ("noexcept");
      if (param->noexcept_expr != NULL)
      {
         send ("(");
         send_expr (param->noexcept_expr);
         send (")");
      }
   }
   if (param->a_override2)
   {
      send ("override");
   }
   if (param->exception_spec != NULL)
   {
      send_exception_specification (param->exception_spec);
   }
}

void CmmProduct::send_entry_declarator (CmmDeclarator * param)
{
   assert (param != NULL);
   if (param->kind == basicDeclarator)
   {
      CmmBasicDeclarator * param0 = param->conv_CmmBasicDeclarator ();
      send_basic_declarator (param0->conv_CmmBasicDeclarator ());
   }
   else if (param->kind == nestedDeclarator)
   {
      CmmNestedDeclarator * param0 = param->conv_CmmNestedDeclarator ();
      send_nested_declarator (param0->conv_CmmNestedDeclarator ());
   }
   else {
      CmmEmptyDeclarator * param0 = param->conv_CmmEmptyDeclarator ();
      send_empty_declarator (param0->conv_CmmEmptyDeclarator ());
   }
}

void CmmProduct::send_continue_declarator (CmmDeclarator * param)
{
   assert (param != NULL);
   if (param->kind == arrayDeclarator)
   {
      CmmArrayDeclarator * param0 = param->conv_CmmArrayDeclarator ();
      send_continue_declarator (param0->inner_declarator);
      send_array_declarator (param0->conv_CmmArrayDeclarator ());
   }
   else if (param->kind == functionDeclarator)
   {
      CmmFunctionDeclarator * param0 = param->conv_CmmFunctionDeclarator ();
      send_continue_declarator (param0->inner_declarator);
      send_function_declarator (param0->conv_CmmFunctionDeclarator ());
   }
   else {
      send_entry_declarator (param);
   }
}

void CmmProduct::send_declarator (CmmDeclarator * param)
{
   assert (param != NULL);
   if (param->kind == pointerDeclarator)
   {
      CmmPointerDeclarator * param0 = param->conv_CmmPointerDeclarator ();
      send_pointer_declarator (param0->conv_CmmPointerDeclarator ());
   }
   else if (param->kind == referenceDeclarator)
   {
      CmmReferenceDeclarator * param0 = param->conv_CmmReferenceDeclarator ();
      send_reference_declarator (param0->conv_CmmReferenceDeclarator ());
   }
   else {
      CmmDeclarator * param0 = param->conv_CmmDeclarator ();
      send_continue_declarator (param0);
   }
}

void CmmProduct::send_simple_declarator (CmmDeclarator * param)
{
   assert (param != NULL);
   send_declarator (param);
}

void CmmProduct::send_common_declarator (CmmDeclarator * param)
{
   assert (param != NULL);
   send_declarator (param);
}

void CmmProduct::send_constructor_declarator (CmmDeclarator * param)
{
   assert (param != NULL);
   send_constructor_declarator_detail (param->conv_CmmConstructorDeclarator ());
}

void CmmProduct::send_constructor_declarator_detail (CmmConstructorDeclarator * param)
{
   assert (param != NULL);
   send ("(");
   send_parameter_declaration_list (param->parameters);
   send (")");
   if (param->a_const)
   {
      send ("const");
   }
   if (param->a_noexcept)
   {
      send ("noexcept");
      if (param->noexcept_expr != NULL)
      {
         send ("(");
         send_expr (param->noexcept_expr);
         send (")");
      }
   }
   if (param->a_override)
   {
      send ("override");
   }
   if (param->exception_spec != NULL)
   {
      send_exception_specification (param->exception_spec);
   }
}

void CmmProduct::send_ptr_specifier (CmmPtrSpecifier * param)
{
   assert (param != NULL);
   if (param->ref_sprc)
   {
      send ("&");
   }
   else {
      send ("*");
   }
   send_cv_specifier_list (param->cv_spec);
}

void CmmProduct::send_ptr_specifier_list (CmmPtrSpecifierSect * param)
{
   assert (param != NULL);
   CmmPtrSpecifier * subitem = param->first;
   while (subitem != NULL)
   {
      send_ptr_specifier (subitem);
      subitem = subitem->next;
   }
}

void CmmProduct::send_parameter_declaration_list (CmmItemSect * param)
{
   assert (param != NULL);
   CmmItem * subitem = param->first;
   if (subitem != NULL)
   {
      send_parameter_declaration (subitem);
      subitem = subitem->next;
      while (subitem != NULL)
      {
         send (",");
         send_parameter_declaration (subitem);
         subitem = subitem->next;
      }
   }
}

void CmmProduct::send_parameter_declaration (CmmItem * param)
{
   assert (param != NULL);
   if (param->conv_CmmSimpleDecl () != NULL)
   {
      CmmSimpleDecl * param0 = param->conv_CmmSimpleDecl ();
      send_plain_parameter (param0->conv_CmmSimpleDecl ());
   }
   else if (param->kind == dotsParam)
   {
      CmmDotsParam * param0 = param->conv_CmmDotsParam ();
      send_dots_parameter (param0->conv_CmmDotsParam ());
   }
}

void CmmProduct::send_plain_parameter (CmmSimpleDecl * param)
{
   assert (param != NULL);
   send_expr (param->type_spec);
   if (param->a_pack)
   {
      send ("...");
   }
   send_common_declarator (param->declarator);
   if (param->init != NULL)
   {
      send_initializer (param->init);
   }
   send_attr_list (param->attr);
}

void CmmProduct::send_dots_parameter (CmmDotsParam * param)
{
   assert (param != NULL);
   send ("...");
}

void CmmProduct::send_type_id (CmmTypeid * param)
{
   assert (param != NULL);
   send_type_specifiers (param->type_spec);
   send_common_declarator (param->declarator);
}

void CmmProduct::send_initializer (CmmInitializer * param)
{
   assert (param != NULL);
   send ("=");
   if (param->a_default)
   {
      send ("default");
   }
   else if (param->a_delete)
   {
      send ("delete");
   }
   else if (param->value != NULL)
   {
      send_initializer_item (param->value);
   }
}

void CmmProduct::send_initializer_item (CmmInitItem * param)
{
   assert (param != NULL);
   if (param->kind == initDesignated)
   {
      CmmInitDesignated * param0 = param->conv_CmmInitDesignated ();
      send_designated_initializer (param0->conv_CmmInitDesignated ());
   }
   else if (param->kind == initSimple)
   {
      CmmInitSimple * param0 = param->conv_CmmInitSimple ();
      send_simple_initializer (param0->conv_CmmInitSimple ());
   }
   else if (param->kind == initList)
   {
      CmmInitList * param0 = param->conv_CmmInitList ();
      send_initializer_list (param0->conv_CmmInitList ());
   }
}

void CmmProduct::send_designated_initializer (CmmInitDesignated * param)
{
   assert (param != NULL);
   send (".");
   send_identifier (param->name);
   if (param->index != NULL)
   {
      send ("(");
      send_expr (param->index);
      send (")");
   }
   if (param->sub_name != "")
   {
      send (".");
      send_identifier (param->sub_name);
   }
   send ("=");
   send_initializer_item (param->value);
}

void CmmProduct::send_simple_initializer (CmmInitSimple * param)
{
   assert (param != NULL);
   send_expr (param->inner_expr);
}

void CmmProduct::send_initializer_list (CmmInitList * param)
{
   assert (param != NULL);
   CmmInitItem * subitem = param->first;
   send ("{");
   style_indent ();
   if (subitem != NULL)
   {
      send_initializer_item (subitem);
      subitem = subitem->next;
      while (subitem != NULL)
      {
         send (",");
         style_new_line ();
         if (subitem != NULL)
         {
            send_initializer_item (subitem);
            subitem = subitem->next;
         }
      }
   }
   style_unindent ();
   send ("}");
}

void CmmProduct::send_attr_item (CmmAttr * param)
{
   assert (param != NULL);
   send_expr (param->attr_expr);
}

void CmmProduct::send_attr_group (CmmAttrGroup * param)
{
   assert (param != NULL);
   CmmAttr * subitem = param->first;
   send ("[[");
   send_attr_item (subitem);
   subitem = subitem->next;
   while (subitem != NULL)
   {
      send (",");
      send_attr_item (subitem);
      subitem = subitem->next;
   }
   send ("]");
   style_no_space ();
   send ("]");
}

void CmmProduct::send_attr_list (CmmAttrSect * param)
{
   assert (param != NULL);
   CmmAttrGroup * subitem = param->first;
   while (subitem != NULL)
   {
      send_attr_group (subitem);
      subitem = subitem->next;
   }
}

void CmmProduct::send_simple_declaration (CmmSimpleDecl * param)
{
   assert (param != NULL);
   send_simple_declarator (param->declarator);
   if (param->width != NULL)
   {
      send (":");
      send_expr (param->width);
   }
   if (param->a_deferred_init)
   {
   }
   else {
      if (param->init != NULL)
      {
         send_initializer (param->init);
      }
   }
   send_attr_list (param->attr);
   send_continue_list (param->continue_block);
   if (param->a_deferred || param->body != NULL)
   {
      style_new_line ();
      if (param->a_deferred)
      {
      }
      else if (param->body != NULL)
      {
         send_compound_stat (param->body);
      }
   }
   else {
      send (";");
   }
}

void CmmProduct::send_continue_list (CmmItemSect * param)
{
   assert (param != NULL);
   CmmItem * subitem = param->first;
   while (subitem != NULL)
   {
      send (",");
      send_continue_item (subitem);
      subitem = subitem->next;
   }
}

void CmmProduct::send_continue_item (CmmItem * param)
{
   assert (param != NULL);
   send_continue_declaration (param->conv_CmmSimpleDecl ());
}

void CmmProduct::send_continue_declaration (CmmSimpleDecl * param)
{
   assert (param != NULL);
   send_simple_declarator (param->declarator);
   if (param->width != NULL)
   {
      send (":");
      send_expr (param->width);
   }
   if (param->init != NULL)
   {
      send_initializer (param->init);
   }
   send_attr_list (param->attr);
}

void CmmProduct::send_constructor_declaration (CmmConstructorDecl * param)
{
   assert (param != NULL);
   send_constructor_declarator (param->declarator);
   send_attr_list (param->attr);
   if (param->a_deferred || param->body != NULL)
   {
      if (param->a_deferred)
      {
      }
      else if (param->body != NULL)
      {
         if (param->ctor_init != NULL)
         {
            send (":");
            style_new_line ();
            send_ctor_initializer (param->ctor_init);
         }
         style_new_line ();
         send_compound_stat (param->body);
      }
   }
   else {
      if (param->a_assign)
      {
         send ("=");
         if (param->pure_value != "")
         {
            send_number (param->pure_value);
         }
         else if (param->a_delete)
         {
            send ("delete");
         }
         else if (param->a_default)
         {
            send ("default");
         }
      }
      send (";");
   }
}

void CmmProduct::send_condition (CmmItem * param)
{
   assert (param != NULL);
   if (param->kind == simpleStat)
   {
      CmmSimpleStat * param0 = param->conv_CmmSimpleStat ();
      send_expr (param0->inner_expr);
      send_condition_value (param0->conv_CmmSimpleStat ());
   }
   else if (param->conv_CmmSimpleDecl () != NULL)
   {
      CmmSimpleDecl * param0 = param->conv_CmmSimpleDecl ();
      send_expr (param0->type_spec);
      send_condition_declaration (param0->conv_CmmSimpleDecl ());
   }
}

void CmmProduct::send_condition_declaration (CmmSimpleDecl * param)
{
   assert (param != NULL);
   send_simple_declarator (param->declarator);
   if (param->init != NULL)
   {
      send_initializer (param->init);
   }
   send_attr_list (param->attr);
}

void CmmProduct::send_condition_value (CmmSimpleStat * param)
{
   assert (param != NULL);
}

void CmmProduct::send_declaration_list (CmmItemSect * param)
{
   assert (param != NULL);
   CmmItem * subitem = param->first;
   while (subitem != NULL)
   {
      send_declaration (subitem);
      subitem = subitem->next;
      style_new_line ();
   }
}

void CmmProduct::send_declaration (CmmItem * param)
{
   assert (param != NULL);
   if (param->kind == emptyStat)
   {
      CmmEmptyStat * param0 = param->conv_CmmEmptyStat ();
      send_empty_stat (param0->conv_CmmEmptyStat ());
   }
   else if (param->kind == compoundStat)
   {
      CmmCompoundStat * param0 = param->conv_CmmCompoundStat ();
      send_compound_stat (param0->conv_CmmCompoundStat ());
   }
   else if (param->kind == ifStat)
   {
      CmmIfStat * param0 = param->conv_CmmIfStat ();
      send_if_stat (param0->conv_CmmIfStat ());
   }
   else if (param->kind == whileStat)
   {
      CmmWhileStat * param0 = param->conv_CmmWhileStat ();
      send_while_stat (param0->conv_CmmWhileStat ());
   }
   else if (param->kind == doStat)
   {
      CmmDoStat * param0 = param->conv_CmmDoStat ();
      send_do_stat (param0->conv_CmmDoStat ());
   }
   else if (param->kind == forStat)
   {
      CmmForStat * param0 = param->conv_CmmForStat ();
      send_for_stat (param0->conv_CmmForStat ());
   }
   else if (param->kind == switchStat)
   {
      CmmSwitchStat * param0 = param->conv_CmmSwitchStat ();
      send_switch_stat (param0->conv_CmmSwitchStat ());
   }
   else if (param->kind == classDecl)
   {
      CmmClass * param0 = param->conv_CmmClass ();
      send_class_declaration (param0->conv_CmmClass ());
   }
   else if (param->kind == enumDecl)
   {
      CmmEnum * param0 = param->conv_CmmEnum ();
      send_enum_declaration (param0->conv_CmmEnum ());
   }
   else if (param->kind == typedefDecl)
   {
      CmmTypedef * param0 = param->conv_CmmTypedef ();
      send_typedef_declaration (param0->conv_CmmTypedef ());
   }
   else if (param->kind == friendDecl)
   {
      CmmFriend * param0 = param->conv_CmmFriend ();
      send_friend_declaration (param0->conv_CmmFriend ());
   }
   else if (param->kind == namespaceDecl)
   {
      CmmNamespace * param0 = param->conv_CmmNamespace ();
      send_namespace_declaration (param0->conv_CmmNamespace ());
   }
   else if (param->kind == usingDecl)
   {
      CmmUsing * param0 = param->conv_CmmUsing ();
      send_using_declaration (param0->conv_CmmUsing ());
   }
   else if (param->kind == externDecl)
   {
      CmmExtern * param0 = param->conv_CmmExtern ();
      send_extern_declaration (param0->conv_CmmExtern ());
   }
   else if (param->kind == templateDecl)
   {
      CmmTemplate * param0 = param->conv_CmmTemplate ();
      send_template_declaration (param0->conv_CmmTemplate ());
   }
   else {
      CmmItem * param0 = param->conv_CmmItem ();
      send_flexible_stat (param0);
   }
}

void CmmProduct::send_namespace_declaration (CmmNamespace * param)
{
   assert (param != NULL);
   send ("namespace");
   send_identifier (param->name);
   send_attr_list (param->attr);
   style_new_line ();
   send ("{");
   style_new_line ();
   style_indent ();
   send_declaration_list (param->members);
   style_unindent ();
   send ("}");
}

void CmmProduct::send_using_declaration (CmmUsing * param)
{
   assert (param != NULL);
   send ("using");
   if (param->a_namespace || param->a_typename)
   {
      if (param->a_namespace)
      {
         send ("namespace");
      }
      else if (param->a_typename)
      {
         send ("typename");
      }
   }
   send_expr (param->qual_name);
   if (param->alias_type != NULL)
   {
      send ("=");
      send_type_id (param->alias_type);
   }
   send (";");
}

void CmmProduct::send_extern_declaration (CmmExtern * param)
{
   assert (param != NULL);
   send ("extern");
   if (param->language != "")
   {
      send_string_literal (param->language);
   }
   if (param->members != NULL)
   {
      send ("{");
      send_declaration_list (param->members);
      send ("}");
   }
   else if (param->inner_declaration != NULL)
   {
      send_declaration (param->inner_declaration);
   }
}

void CmmProduct::send_typedef_declaration (CmmTypedef * param)
{
   assert (param != NULL);
   send ("typedef");
   send_typedef_type (param->type_spec);
   send_simple_declarator (param->declarator);
   send (";");
}

void CmmProduct::send_typedef_type (CmmType * param)
{
   assert (param != NULL);
   if (param->kind == classDecl)
   {
      CmmClass * param0 = param->conv_CmmClass ();
      send_class_declaration (param0->conv_CmmClass ());
   }
   else if (param->kind == enumDecl)
   {
      CmmEnum * param0 = param->conv_CmmEnum ();
      send_enum_declaration (param0->conv_CmmEnum ());
   }
   else {
      CmmType * param0 = param->conv_CmmType ();
      send_type_specifiers (param0);
   }
}

void CmmProduct::send_friend_declaration (CmmFriend * param)
{
   assert (param != NULL);
   send ("friend");
   send_declaration (param->inner_declaration);
}

void CmmProduct::send_enum_declaration (CmmEnum * param)
{
   assert (param != NULL);
   send ("enum");
   if (param->a_scoped || param->a_scoped)
   {
      if (param->a_scoped)
      {
         send ("class");
      }
      else if (param->a_scoped)
      {
         send ("struct");
      }
   }
   if (param->name != "")
   {
      send_identifier (param->name);
   }
   if (param->base_type != NULL)
   {
      send (":");
      send_type_specifiers (param->base_type);
   }
   if (param->enum_items != NULL)
   {
      style_new_line ();
      send ("{");
      style_indent ();
      send_enum_list (param->enum_items);
      style_unindent ();
      style_new_line ();
      send ("}");
   }
   {
      send (";");
   }
}

void CmmProduct::send_enum_list (CmmEnumSect * param)
{
   assert (param != NULL);
   CmmEnumItem * subitem = param->first;
   if (subitem != NULL)
   {
      send_enumerator (subitem);
      subitem = subitem->next;
      while (subitem != NULL)
      {
         send (",");
         if (subitem != NULL)
         {
            send_enumerator (subitem);
            subitem = subitem->next;
         }
      }
   }
}

void CmmProduct::send_enumerator (CmmEnumItem * param)
{
   assert (param != NULL);
   style_new_line ();
   send_identifier (param->name);
   if (param->init_value != NULL)
   {
      send ("=");
      send_expr (param->init_value);
   }
}

void CmmProduct::send_class_declaration (CmmClass * param)
{
   assert (param != NULL);
   if (param->style == classStyle)
   {
      send ("class");
   }
   else if (param->style == structStyle)
   {
      send ("struct");
   }
   else if (param->style == unionStyle)
   {
      send ("union");
   }
   if (param->name != "")
   {
      send_identifier (param->name);
      if (param->name != "")
      {
         send ("::");
         send_identifier (param->name);
      }
   }
   if (param->a_skipped_spec)
   {
   }
   else {
      if (param->template_params != NULL)
      {
         send ("<");
         send_template_param_list (param->template_params);
         send (">");
      }
   }
   send_attr_list (param->attr);
   if (param->members != NULL)
   {
      if (param->base_list != NULL)
      {
         send (":");
         send_base_specifier_list (param->base_list);
      }
      style_new_line ();
      send ("{");
      style_indent ();
      send_member_list (param->members);
      style_unindent ();
      send ("}");
   }
   {
      send (";");
   }
}

void CmmProduct::send_member_visibility (CmmMemberVisibility * param)
{
   assert (param != NULL);
   if (param->access == privateAccess)
   {
      send ("private");
   }
   else if (param->access == protectedAccess)
   {
      send ("protected");
   }
   else if (param->access == publicAccess)
   {
      send ("public");
   }
   style_no_space ();
   send (":");
}

void CmmProduct::send_member_item (CmmItem * param)
{
   assert (param != NULL);
   if (param->kind == visibilityKind)
   {
      CmmMemberVisibility * param0 = param->conv_CmmMemberVisibility ();
      send_member_visibility (param0->conv_CmmMemberVisibility ());
   }
   else if (param->kind == emptyStat)
   {
      CmmEmptyStat * param0 = param->conv_CmmEmptyStat ();
      send_empty_stat (param0->conv_CmmEmptyStat ());
   }
   else if (param->kind == compoundStat)
   {
      CmmCompoundStat * param0 = param->conv_CmmCompoundStat ();
      send_compound_stat (param0->conv_CmmCompoundStat ());
   }
   else if (param->kind == ifStat)
   {
      CmmIfStat * param0 = param->conv_CmmIfStat ();
      send_if_stat (param0->conv_CmmIfStat ());
   }
   else if (param->kind == whileStat)
   {
      CmmWhileStat * param0 = param->conv_CmmWhileStat ();
      send_while_stat (param0->conv_CmmWhileStat ());
   }
   else if (param->kind == forStat)
   {
      CmmForStat * param0 = param->conv_CmmForStat ();
      send_for_stat (param0->conv_CmmForStat ());
   }
   else if (param->kind == classDecl)
   {
      CmmClass * param0 = param->conv_CmmClass ();
      send_class_declaration (param0->conv_CmmClass ());
   }
   else if (param->kind == enumDecl)
   {
      CmmEnum * param0 = param->conv_CmmEnum ();
      send_enum_declaration (param0->conv_CmmEnum ());
   }
   else if (param->kind == typedefDecl)
   {
      CmmTypedef * param0 = param->conv_CmmTypedef ();
      send_typedef_declaration (param0->conv_CmmTypedef ());
   }
   else if (param->kind == friendDecl)
   {
      CmmFriend * param0 = param->conv_CmmFriend ();
      send_friend_declaration (param0->conv_CmmFriend ());
   }
   else if (param->kind == usingDecl)
   {
      CmmUsing * param0 = param->conv_CmmUsing ();
      send_using_declaration (param0->conv_CmmUsing ());
   }
   else if (param->kind == templateDecl)
   {
      CmmTemplate * param0 = param->conv_CmmTemplate ();
      send_template_declaration (param0->conv_CmmTemplate ());
   }
   else {
      CmmItem * param0 = param->conv_CmmItem ();
      send_flexible_stat (param0);
   }
}

void CmmProduct::send_member_list (CmmItemSect * param)
{
   assert (param != NULL);
   CmmItem * subitem = param->first;
   while (subitem != NULL)
   {
      send_member_item (subitem);
      subitem = subitem->next;
      style_new_line ();
   }
}

void CmmProduct::send_base_specifier_list (CmmBaseSect * param)
{
   assert (param != NULL);
   CmmBaseItem * subitem = param->first;
   send_base_specifier (subitem);
   subitem = subitem->next;
   while (subitem != NULL)
   {
      send (",");
      send_base_specifier (subitem);
      subitem = subitem->next;
   }
}

void CmmProduct::send_base_specifier (CmmBaseItem * param)
{
   assert (param != NULL);
   if (param->a_virtual)
   {
      send ("virtual");
   }
   if (param->access == privateBase)
   {
      send ("private");
   }
   else if (param->access == protectedBase)
   {
      send ("protected");
   }
   else if (param->access == publicBase)
   {
      send ("public");
   }
   else if (param->access == unknownBase)
   {
   }
   send_expr (param->from_cls);
}

void CmmProduct::send_ctor_initializer (CmmCtorInitializer * param)
{
   assert (param != NULL);
   CmmMemberInitializer * subitem = param->first;
   style_indent ();
   send_member_initializer (subitem);
   subitem = subitem->next;
   while (subitem != NULL)
   {
      send (",");
      style_new_line ();
      send_member_initializer (subitem);
      subitem = subitem->next;
   }
   style_unindent ();
}

void CmmProduct::send_member_initializer (CmmMemberInitializer * param)
{
   assert (param != NULL);
   send_expr (param->simp_name);
   if (param->targs != NULL)
   {
      send_template_arg_list (param->targs);
   }
   if (param->a_brace)
   {
      send ("{");
      send_expr_list (param->params);
      send ("}");
   }
   else if (param->params != NULL)
   {
      send ("(");
      send_expr_list (param->params);
      send (")");
   }
}

void CmmProduct::send_conversion_specifiers (CmmConvSpec * param)
{
   assert (param != NULL);
   send_type_specifiers (param->type_spec);
   send_ptr_specifier_list (param->ptr_spec);
}

void CmmProduct::send_special_function (CmmSpecialFuction * param)
{
   assert (param != NULL);
   send ("operator");
   if (param->conv != NULL)
   {
      send_conversion_specifiers (param->conv);
   }
   else if (param->spec_new)
   {
      send ("new");
      if (param->spec_new_array)
      {
         send ("[");
         send ("]");
      }
   }
   else if (param->spec_delete)
   {
      send ("delete");
      if (param->spec_delete_array)
      {
         send ("[");
         send ("]");
      }
   }
   else if (param->spec_add)
   {
      send ("+");
   }
   else if (param->spec_sub)
   {
      send ("-");
   }
   else if (param->spec_mul)
   {
      send ("*");
   }
   else if (param->spec_div)
   {
      send ("/");
   }
   else if (param->spec_mod)
   {
      send ("%");
   }
   else if (param->spec_xor)
   {
      send ("^");
   }
   else if (param->spec_and)
   {
      send ("&");
   }
   else if (param->spec_or)
   {
      send ("|");
   }
   else if (param->spec_not)
   {
      send ("~");
   }
   else if (param->spec_log_not)
   {
      send ("!");
   }
   else if (param->spec_assign)
   {
      send ("=");
   }
   else if (param->spec_lt)
   {
      send ("<");
   }
   else if (param->spec_gt)
   {
      send (">");
   }
   else if (param->spec_add_assign)
   {
      send ("+=");
   }
   else if (param->spec_sub_assign)
   {
      send ("-=");
   }
   else if (param->spec_mul_assign)
   {
      send ("*=");
   }
   else if (param->spec_div_assign)
   {
      send ("/=");
   }
   else if (param->spec_mod_assign)
   {
      send ("%=");
   }
   else if (param->spec_xor_assign)
   {
      send ("^=");
   }
   else if (param->spec_and_assign)
   {
      send ("&=");
   }
   else if (param->spec_or_assign)
   {
      send ("|=");
   }
   else if (param->spec_shl)
   {
      send ("<<");
   }
   else if (param->spec_shr)
   {
      send (">>");
   }
   else if (param->spec_shr_assign)
   {
      send (">>=");
   }
   else if (param->spec_shl_assign)
   {
      send ("<<=");
   }
   else if (param->spec_eq)
   {
      send ("==");
   }
   else if (param->spec_ne)
   {
      send ("!=");
   }
   else if (param->spec_le)
   {
      send ("<=");
   }
   else if (param->spec_ge)
   {
      send (">=");
   }
   else if (param->spec_log_and)
   {
      send ("&&");
   }
   else if (param->spec_log_or)
   {
      send ("||");
   }
   else if (param->spec_inc)
   {
      send ("++");
   }
   else if (param->spec_dec)
   {
      send ("--");
   }
   else if (param->spec_comma)
   {
      send (",");
   }
   else if (param->spec_member_deref)
   {
      send ("->*");
   }
   else if (param->spec_deref)
   {
      send ("->");
   }
   else if (param->spec_call)
   {
      send ("(");
      send (")");
   }
   else if (param->spec_index)
   {
      send ("[");
      send ("]");
   }
}

void CmmProduct::send_template_declaration (CmmTemplate * param)
{
   assert (param != NULL);
   send ("template");
   if (param->params != NULL)
   {
      send ("<");
      send_template_param_list (param->params);
      send (">");
   }
   send_declaration (param->inner_declaration);
}

void CmmProduct::send_template_param_list (CmmTemplateParamSect * param)
{
   assert (param != NULL);
   CmmTemplateParam * subitem = param->first;
   if (subitem != NULL)
   {
      send_template_param (subitem);
      subitem = subitem->next;
      while (subitem != NULL)
      {
         send (",");
         send_template_param (subitem);
         subitem = subitem->next;
      }
   }
}

void CmmProduct::send_template_param (CmmTemplateParam * param)
{
   assert (param != NULL);
   if (param->kind == templateTypeParam)
   {
      CmmTemplateTypeParam * param0 = param->conv_CmmTemplateTypeParam ();
      send_template_type_param (param0->conv_CmmTemplateTypeParam ());
   }
   else if (param->kind == templateNormalParam)
   {
      CmmTemplateNormalParam * param0 = param->conv_CmmTemplateNormalParam ();
      send_template_normal_param (param0->conv_CmmTemplateNormalParam ());
   }
}

void CmmProduct::send_template_type_param (CmmTemplateTypeParam * param)
{
   assert (param != NULL);
   if (param->params != NULL)
   {
      send ("template");
      send ("<");
      send_template_param_list (param->params);
      send (">");
   }
   if (param->a_class)
   {
      send ("class");
   }
   else if (param->a_typename)
   {
      send ("typename");
   }
   if (param->a_variadic)
   {
      send ("...");
   }
   if (param->simp_name != NULL)
   {
      send_expr (param->simp_name);
   }
   if (param->default_type != NULL)
   {
      send ("=");
      send_type_id (param->default_type);
   }
}

void CmmProduct::send_template_normal_param (CmmTemplateNormalParam * param)
{
   assert (param != NULL);
   send_type_specifiers (param->type_spec);
   if (param->a_pack)
   {
      send ("...");
   }
   send_common_declarator (param->declarator);
   if (param->init != NULL)
   {
      send ("=");
      send_expr (param->init);
   }
}

void CmmProduct::send_template_arg_list (CmmTemplateArgSect * param)
{
   assert (param != NULL);
   CmmTemplateArg * subitem = param->first;
   send ("<");
   if (subitem != NULL)
   {
      send_template_arg (subitem);
      subitem = subitem->next;
      while (subitem != NULL)
      {
         send (",");
         send_template_arg (subitem);
         subitem = subitem->next;
      }
   }
   send (">");
}

void CmmProduct::send_template_arg (CmmTemplateArg * param)
{
   assert (param != NULL);
   if (param->const_value != NULL)
   {
      send_expr (param->const_value);
   }
   else if (param->value != NULL)
   {
      send_parameter_declaration (param->value);
   }
}

void CmmProduct::send_try_stat (CmmTryStat * param)
{
   assert (param != NULL);
   send ("try");
   style_new_line ();
   send_compound_stat (param->body);
   send_handler_list (param->handlers);
}

void CmmProduct::send_handler_list (CmmHandlerSect * param)
{
   assert (param != NULL);
   CmmHandlerItem * subitem = param->first;
   send_handler (subitem);
   subitem = subitem->next;
   while (subitem != NULL)
   {
      send_handler (subitem);
      subitem = subitem->next;
   }
}

void CmmProduct::send_handler (CmmHandlerItem * param)
{
   assert (param != NULL);
   style_new_line ();
   send ("catch");
   send ("(");
   if (param->type_spec != NULL)
   {
      send_type_specifiers (param->type_spec);
      send_common_declarator (param->declarator);
   }
   else if (param->dots)
   {
      send ("...");
   }
   send (")");
   style_new_line ();
   send_compound_stat (param->body);
}

void CmmProduct::send_exception_specification (CmmExceptionSect * param)
{
   assert (param != NULL);
   CmmExceptionItem * subitem = param->first;
   send ("throw");
   send ("(");
   if (subitem != NULL)
   {
      send_exception_specification_item (subitem);
      subitem = subitem->next;
      while (subitem != NULL)
      {
         send (",");
         send_exception_specification_item (subitem);
         subitem = subitem->next;
      }
   }
   send (")");
}

void CmmProduct::send_exception_specification_item (CmmExceptionItem * param)
{
   assert (param != NULL);
   send_type_id (param->type);
}

void CmmProduct::send_expr (CmmExpr * param)
{
   if (param->kind == callExpr)
   {
      CmmCallExpr * param0 = param->conv_CmmCallExpr ();
      send_expr (param0->left);
      send ("(");
      send_expr_list (param0->param_list);
      send (")");
   }
   else if (param->kind == fieldExpr)
   {
      CmmFieldExpr * param0 = param->conv_CmmFieldExpr ();
      send_expr (param0->left);
      style_no_space ();
      send (".");
      style_no_space ();
      send_expr (param0->field_name);
   }
   else if (param->kind == ptrFieldExpr)
   {
      CmmPtrFieldExpr * param0 = param->conv_CmmPtrFieldExpr ();
      send_expr (param0->left);
      style_no_space ();
      send ("->");
      style_no_space ();
      send_expr (param0->field_name);
   }
   else if (param->kind == simpleName)
   {
      CmmSimpleName * param0 = param->conv_CmmSimpleName ();
      send_identifier (param0->id);
   }
   else if (param->kind == globalName)
   {
      CmmGlobalName * param0 = param->conv_CmmGlobalName ();
      send ("::");
      send_expr (param0->inner_name);
   }
   else if (param->kind == destructorName)
   {
      CmmDestructorName * param0 = param->conv_CmmDestructorName ();
      send ("~");
      send_expr (param0->inner_name);
   }
   else if (param->kind == compoundName)
   {
      CmmCompoundName * param0 = param->conv_CmmCompoundName ();
      send_expr (param0->left);
      style_no_space ();
      send ("::");
      style_no_space ();
      send_expr (param0->right);
   }
   else if (param->kind == templateName)
   {
      CmmTemplateName * param0 = param->conv_CmmTemplateName ();
      send_expr (param0->left);
      send_template_arg_list (param0->template_args);
   }
   else if (param->kind == intValue)
   {
      CmmIntValue * param0 = param->conv_CmmIntValue ();
      send_number (param0->value);
   }
   else if (param->kind == realValue)
   {
      CmmRealValue * param0 = param->conv_CmmRealValue ();
      send_real_number (param0->value);
   }
   else if (param->kind == charValue)
   {
      CmmCharValue * param0 = param->conv_CmmCharValue ();
      send_character_literal (param0->value);
   }
   else if (param->kind == stringValue)
   {
      CmmStringValue * param0 = param->conv_CmmStringValue ();
      send_string_literal (param0->value);
      send_string_cont (param0->cont);
   }
   else if (param->kind == thisExpr)
   {
      CmmThisExpr * param0 = param->conv_CmmThisExpr ();
      send ("this");
   }
   else if (param->kind == lambdaExpr)
   {
      CmmLambdaExpr * param0 = param->conv_CmmLambdaExpr ();
      send ("[");
      send_lambda_capture_list (param0->captures);
      send ("]");
      if (param0->has_parameters)
      {
         send ("(");
         send_parameter_declaration_list (param0->parameters);
         send (")");
      }
      if (param0->a_mutable)
      {
         send ("mutable");
      }
      if (param0->result_type != NULL)
      {
         send ("->");
         send_type_id (param0->result_type);
      }
      send_compound_stat (param0->body);
   }
   else if (param->kind == subexprExpr)
   {
      CmmSubexprExpr * param0 = param->conv_CmmSubexprExpr ();
      send ("(");
      send_expr (param0->param);
      send_ptr_specifier_list (param0->ptr);
      send (")");
   }
   else if (param->kind == modernCastExpr)
   {
      CmmModernCastExpr * param0 = param->conv_CmmModernCastExpr ();
      send_modern_cast_expr (param0);
   }
   else if (param->kind == typeidExpr)
   {
      CmmTypeidExpr * param0 = param->conv_CmmTypeidExpr ();
      send ("typeid");
      send ("(");
      send_expr (param0->value);
      send (")");
   }
   else if (param->kind == indexExpr)
   {
      CmmIndexExpr * param0 = param->conv_CmmIndexExpr ();
      send_expr (param0->left);
      send ("[");
      send_expr_list (param0->param_list);
      send ("]");
   }
   else if (param->kind == groupExpr)
   {
      CmmGroupExpr * param0 = param->conv_CmmGroupExpr ();
      send_expr (param0->left);
      send ("{");
      send_statement_list (param0->param_list);
      send ("}");
   }
   else if (param->kind == postIncExpr)
   {
      CmmPostIncExpr * param0 = param->conv_CmmPostIncExpr ();
      send_expr (param0->left);
      send ("++");
   }
   else if (param->kind == postDecExpr)
   {
      CmmPostDecExpr * param0 = param->conv_CmmPostDecExpr ();
      send_expr (param0->left);
      send ("--");
   }
   else if (param->kind == incExpr)
   {
      CmmIncExpr * param0 = param->conv_CmmIncExpr ();
      send ("++");
      send_expr (param0->param);
   }
   else if (param->kind == decExpr)
   {
      CmmDecExpr * param0 = param->conv_CmmDecExpr ();
      send ("--");
      send_expr (param0->param);
   }
   else if (param->kind == derefExpr)
   {
      CmmDerefExpr * param0 = param->conv_CmmDerefExpr ();
      send ("*");
      send_expr (param0->param);
   }
   else if (param->kind == addrExpr)
   {
      CmmAddrExpr * param0 = param->conv_CmmAddrExpr ();
      send ("&");
      send_expr (param0->param);
   }
   else if (param->kind == plusExpr)
   {
      CmmPlusExpr * param0 = param->conv_CmmPlusExpr ();
      send ("+");
      send_expr (param0->param);
   }
   else if (param->kind == minusExpr)
   {
      CmmMinusExpr * param0 = param->conv_CmmMinusExpr ();
      send ("-");
      send_expr (param0->param);
   }
   else if (param->kind == bitNotExpr)
   {
      CmmBitNotExpr * param0 = param->conv_CmmBitNotExpr ();
      send ("~");
      send_expr (param0->param);
   }
   else if (param->kind == logNotExpr)
   {
      CmmLogNotExpr * param0 = param->conv_CmmLogNotExpr ();
      send ("!");
      send_expr (param0->param);
   }
   else if (param->kind == sizeofExpr)
   {
      CmmSizeofExpr * param0 = param->conv_CmmSizeofExpr ();
      send ("sizeof");
      if (param0->a_pack)
      {
         send ("...");
      }
      send_expr (param0->value);
   }
   else if (param->kind == noexceptExpr)
   {
      CmmNoexceptExpr * param0 = param->conv_CmmNoexceptExpr ();
      send ("noexcept");
      send ("(");
      send_expr (param0->param);
      send (")");
   }
   else if (param->kind == newExpr)
   {
      CmmNewExpr * param0 = param->conv_CmmNewExpr ();
      send_allocation_expr (param0);
   }
   else if (param->kind == deleteExpr)
   {
      CmmDeleteExpr * param0 = param->conv_CmmDeleteExpr ();
      send_deallocation_expr (param0);
   }
   else if (param->kind == castExpr)
   {
      CmmCastExpr * param0 = param->conv_CmmCastExpr ();
      send_expr (param0->left);
      send_expr (param0->right);
   }
   else if (param->kind == dotMemberExpr)
   {
      CmmBinaryExpr * param0 = param->conv_CmmBinaryExpr ();
      send_expr (param0->left);
      send (".*");
      send_expr (param0->right);
   }
   else if (param->kind == arrowMemberExpr)
   {
      CmmBinaryExpr * param0 = param->conv_CmmBinaryExpr ();
      send_expr (param0->left);
      send ("->*");
      send_expr (param0->right);
   }
   else if (param->kind == mulExpr)
   {
      CmmBinaryExpr * param0 = param->conv_CmmBinaryExpr ();
      send_expr (param0->left);
      send ("*");
      send_expr (param0->right);
   }
   else if (param->kind == divExpr)
   {
      CmmBinaryExpr * param0 = param->conv_CmmBinaryExpr ();
      send_expr (param0->left);
      send ("/");
      send_expr (param0->right);
   }
   else if (param->kind == modExpr)
   {
      CmmBinaryExpr * param0 = param->conv_CmmBinaryExpr ();
      send_expr (param0->left);
      send ("%");
      send_expr (param0->right);
   }
   else if (param->kind == addExpr)
   {
      CmmBinaryExpr * param0 = param->conv_CmmBinaryExpr ();
      send_expr (param0->left);
      send ("+");
      send_expr (param0->right);
   }
   else if (param->kind == subExpr)
   {
      CmmBinaryExpr * param0 = param->conv_CmmBinaryExpr ();
      send_expr (param0->left);
      send ("-");
      send_expr (param0->right);
   }
   else if (param->kind == shlExpr)
   {
      CmmBinaryExpr * param0 = param->conv_CmmBinaryExpr ();
      send_expr (param0->left);
      send ("<<");
      send_expr (param0->right);
   }
   else if (param->kind == shrExpr)
   {
      CmmBinaryExpr * param0 = param->conv_CmmBinaryExpr ();
      send_expr (param0->left);
      send (">>");
      send_expr (param0->right);
   }
   else if (param->kind == ltExpr)
   {
      CmmBinaryExpr * param0 = param->conv_CmmBinaryExpr ();
      send_expr (param0->left);
      send ("<");
      send_expr (param0->right);
   }
   else if (param->kind == gtExpr)
   {
      CmmBinaryExpr * param0 = param->conv_CmmBinaryExpr ();
      send_expr (param0->left);
      send (">");
      send_expr (param0->right);
   }
   else if (param->kind == leExpr)
   {
      CmmBinaryExpr * param0 = param->conv_CmmBinaryExpr ();
      send_expr (param0->left);
      send ("<=");
      send_expr (param0->right);
   }
   else if (param->kind == geExpr)
   {
      CmmBinaryExpr * param0 = param->conv_CmmBinaryExpr ();
      send_expr (param0->left);
      send (">=");
      send_expr (param0->right);
   }
   else if (param->kind == eqExpr)
   {
      CmmBinaryExpr * param0 = param->conv_CmmBinaryExpr ();
      send_expr (param0->left);
      send ("==");
      send_expr (param0->right);
   }
   else if (param->kind == neExpr)
   {
      CmmBinaryExpr * param0 = param->conv_CmmBinaryExpr ();
      send_expr (param0->left);
      send ("!=");
      send_expr (param0->right);
   }
   else if (param->kind == bitAndExpr)
   {
      CmmBinaryExpr * param0 = param->conv_CmmBinaryExpr ();
      send_expr (param0->left);
      send ("&");
      send_expr (param0->right);
   }
   else if (param->kind == bitXorExpr)
   {
      CmmBinaryExpr * param0 = param->conv_CmmBinaryExpr ();
      send_expr (param0->left);
      send ("^");
      send_expr (param0->right);
   }
   else if (param->kind == bitOrExpr)
   {
      CmmBinaryExpr * param0 = param->conv_CmmBinaryExpr ();
      send_expr (param0->left);
      send ("|");
      send_expr (param0->right);
   }
   else if (param->kind == logAndExpr)
   {
      CmmBinaryExpr * param0 = param->conv_CmmBinaryExpr ();
      send_expr (param0->left);
      send ("&&");
      send_expr (param0->right);
   }
   else if (param->kind == logOrExpr)
   {
      CmmBinaryExpr * param0 = param->conv_CmmBinaryExpr ();
      send_expr (param0->left);
      send ("||");
      send_expr (param0->right);
   }
   else if (param->kind == assignExpr)
   {
      CmmAssignmentExpr * param0 = param->conv_CmmAssignmentExpr ();
      send_expr (param0->left);
      send ("=");
      send_expr (param0->right);
   }
   else if (param->kind == addAssignExpr)
   {
      CmmAssignmentExpr * param0 = param->conv_CmmAssignmentExpr ();
      send_expr (param0->left);
      send ("+=");
      send_expr (param0->right);
   }
   else if (param->kind == subAssignExpr)
   {
      CmmAssignmentExpr * param0 = param->conv_CmmAssignmentExpr ();
      send_expr (param0->left);
      send ("-=");
      send_expr (param0->right);
   }
   else if (param->kind == mulAssignExpr)
   {
      CmmAssignmentExpr * param0 = param->conv_CmmAssignmentExpr ();
      send_expr (param0->left);
      send ("*=");
      send_expr (param0->right);
   }
   else if (param->kind == divAssignExpr)
   {
      CmmAssignmentExpr * param0 = param->conv_CmmAssignmentExpr ();
      send_expr (param0->left);
      send ("/=");
      send_expr (param0->right);
   }
   else if (param->kind == modAssignExpr)
   {
      CmmAssignmentExpr * param0 = param->conv_CmmAssignmentExpr ();
      send_expr (param0->left);
      send ("%=");
      send_expr (param0->right);
   }
   else if (param->kind == shlAssignExpr)
   {
      CmmAssignmentExpr * param0 = param->conv_CmmAssignmentExpr ();
      send_expr (param0->left);
      send ("<<=");
      send_expr (param0->right);
   }
   else if (param->kind == shrAssignExpr)
   {
      CmmAssignmentExpr * param0 = param->conv_CmmAssignmentExpr ();
      send_expr (param0->left);
      send (">>=");
      send_expr (param0->right);
   }
   else if (param->kind == andAssignExpr)
   {
      CmmAssignmentExpr * param0 = param->conv_CmmAssignmentExpr ();
      send_expr (param0->left);
      send ("&=");
      send_expr (param0->right);
   }
   else if (param->kind == xorAssignExpr)
   {
      CmmAssignmentExpr * param0 = param->conv_CmmAssignmentExpr ();
      send_expr (param0->left);
      send ("^=");
      send_expr (param0->right);
   }
   else if (param->kind == orAssignExpr)
   {
      CmmAssignmentExpr * param0 = param->conv_CmmAssignmentExpr ();
      send_expr (param0->left);
      send ("|=");
      send_expr (param0->right);
   }
   else if (param->kind == condExpr)
   {
      CmmAssignmentExpr * param0 = param->conv_CmmAssignmentExpr ();
      send_expr (param0->left);
      send ("?");
      if (param0->middle != NULL)
      {
         send_expr (param0->middle);
      }
      send (":");
      send_expr (param0->right);
   }
   else if (param->kind == commaExpr)
   {
      CmmCommaExpr * param0 = param->conv_CmmCommaExpr ();
      send_expr (param0->left);
      send (",");
      send_expr (param0->right);
   }
   else if (param->kind == declSpec)
   {
      CmmDeclSpec * param0 = param->conv_CmmDeclSpec ();
      send_decl_specifier (param0);
   }
   else if (param->kind == constSpec)
   {
      CmmConstSpecifier * param0 = param->conv_CmmConstSpecifier ();
      send ("const");
      send_type_specifiers (param0->type_spec);
   }
   else if (param->kind == volatileSpec)
   {
      CmmVolatileSpecifier * param0 = param->conv_CmmVolatileSpecifier ();
      send ("volatile");
      send_type_specifiers (param0->type_spec);
   }
   else if (param->kind == simpleType)
   {
      CmmSimpleType * param0 = param->conv_CmmSimpleType ();
      send_simple_type (param0);
   }
   else if (param->kind == typeName)
   {
      CmmTypename * param0 = param->conv_CmmTypename ();
      send ("typename");
      send_expr (param0->qual_name);
   }
   else if (param->kind == specialName)
   {
      CmmSpecialFuction * param0 = param->conv_CmmSpecialFuction ();
      send_special_function (param0);
   }
   else if (param->kind == throwExpr)
   {
      CmmThrowExpr * param0 = param->conv_CmmThrowExpr ();
      send ("throw");
      if (param0->inner_expr != NULL)
      {
         send_expr (param0->inner_expr);
      }
   }
}

void CmmProduct::send_artificial (CmmArtificialStat * param)
{
   if (param->kind == wordStat)
      send_word_stat ((CmmWordStat *) param);
   if (param->kind == textStat)
      send_text_stat ((CmmTextStat *) param);
   if (param->kind == eolStat)
      send_eol_stat ((CmmEolStat *) param);
   if (param->kind == indentStat)
      send_indent_stat ((CmmIndentStat *) param);
   if (param->kind == unindentStat)
      send_unindent_stat ((CmmUnindentStat *) param);
   if (param->kind == newLineStat)
      send_new_line_stat ((CmmNewLineStat *) param);
   if (param->kind == emptyLineStat)
      send_empty_line_stat ((CmmEmplyLineStat *) param);
   if (param->kind == destroyStat)
      send_destroy_stat ((CmmDestroyStat *) param);
   if (param->kind == returnCleanStat)
      send_return_clean_stat ((CmmReturnCleanStat *) param);
   if (param->kind == tempInitStat)
      send_temp_init_stat ((CmmTempInitStat *) param);
}

void CmmProduct::send_word_stat (CmmWordStat * param)
{
}

void CmmProduct::send_text_stat (CmmTextStat * param)
{
}

void CmmProduct::send_eol_stat (CmmEolStat * param)
{
}

void CmmProduct::send_indent_stat (CmmIndentStat * param)
{
}

void CmmProduct::send_unindent_stat (CmmUnindentStat * param)
{
}

void CmmProduct::send_new_line_stat (CmmNewLineStat * param)
{
}

void CmmProduct::send_empty_line_stat (CmmEmplyLineStat * param)
{
}

void CmmProduct::send_destroy_stat (CmmDestroyStat * param)
{
}

void CmmProduct::send_return_clean_stat (CmmReturnCleanStat * param)
{
}

void CmmProduct::send_temp_init_stat (CmmTempInitStat * param)
{
}

CLOSE_NAMESPACE
