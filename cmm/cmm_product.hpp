#ifndef ___CMM_CMM_PRODUCT_HPP
#define ___CMM_CMM_PRODUCT_HPP

#include "cmm_parser.hpp"

OPEN_NAMESPACE

class CmmProduct : public TextOutput
{
public:
   virtual void send_expr (CmmExpr * param);
   virtual void send_artificial (CmmArtificialStat * param);
      virtual void send_word_stat (CmmWordStat * param);
      virtual void send_text_stat (CmmTextStat * param);
      virtual void send_eol_stat (CmmEolStat * param);
      virtual void send_indent_stat (CmmIndentStat * param);
      virtual void send_unindent_stat (CmmUnindentStat * param);
      virtual void send_new_line_stat (CmmNewLineStat * param);
      virtual void send_empty_line_stat (CmmEmplyLineStat * param);
      virtual void send_destroy_stat (CmmDestroyStat * param);
      virtual void send_return_clean_stat (CmmReturnCleanStat * param);
      virtual void send_temp_init_stat (CmmTempInitStat * param);
   virtual void send_identifier (string param);
   virtual void send_number (string param);
   virtual void send_real_number (string param);
   virtual void send_character_literal (string param);
   virtual void send_string_literal (string param);
   virtual void send_string_cont (CmmStringCont * param);
   virtual void send_string_item (CmmStringItem * param);
   virtual void send_lambda_capture_list (CmmLambdaCaptures * param);
   virtual void send_lambda_capture (CmmLambdaCapture * param);
   virtual void send_modern_cast_expr (CmmModernCastExpr * param);
   virtual void send_expr_list (CmmItemSect * param);
   virtual void send_allocation_expr (CmmNewExpr * param);
   virtual void send_new_type_id (CmmNewTypeId * param);
   virtual void send_allocation_array_limit (CmmNewArrayLimit * param);
   virtual void send_deallocation_expr (CmmDeleteExpr * param);
   virtual void send_stat (CmmItem * param);
   virtual void send_nested_stat (CmmItem * param);
   virtual void send_tail_stat (CmmItem * param);
   virtual void send_empty_stat (CmmEmptyStat * param);
   virtual void send_compound_stat (CmmCompoundStat * param);
   virtual void send_statement_list (CmmItemSect * param);
   virtual void send_if_stat (CmmIfStat * param);
   virtual void send_while_stat (CmmWhileStat * param);
   virtual void send_do_stat (CmmDoStat * param);
   virtual void send_for_stat (CmmForStat * param);
   virtual void send_switch_stat (CmmSwitchStat * param);
   virtual void send_case_stat (CmmCaseStat * param);
   virtual void send_default_stat (CmmDefaultStat * param);
   virtual void send_break_stat (CmmBreakStat * param);
   virtual void send_continue_stat (CmmContinueStat * param);
   virtual void send_return_stat (CmmReturnStat * param);
   virtual void send_goto_stat (CmmGotoStat * param);
   virtual void send_flexible_stat (CmmItem * param);
   virtual void send_simple_stat (CmmSimpleStat * param);
   virtual void send_label_stat (CmmLabelStat * param);
   virtual void send_with_stat (CmmWithStat * param);
   virtual void send_versatile_expr (CmmItem * param);
   virtual void send_decl_specifier (CmmDeclSpec * param);
   virtual void send_simple_type (CmmSimpleType * param);
   virtual void send_type_specifiers (CmmType * param);
   virtual void send_pointer_declarator (CmmPointerDeclarator * param);
   virtual void send_reference_declarator (CmmReferenceDeclarator * param);
   virtual void send_cv_specifier_list (CmmCvSpecifier * param);
   virtual void send_basic_declarator (CmmBasicDeclarator * param);
   virtual void send_empty_declarator (CmmEmptyDeclarator * param);
   virtual void send_nested_declarator (CmmNestedDeclarator * param);
   virtual void send_array_declarator (CmmArrayDeclarator * param);
   virtual void send_function_declarator (CmmFunctionDeclarator * param);
   virtual void send_entry_declarator (CmmDeclarator * param);
   virtual void send_continue_declarator (CmmDeclarator * param);
   virtual void send_declarator (CmmDeclarator * param);
   virtual void send_simple_declarator (CmmDeclarator * param);
   virtual void send_common_declarator (CmmDeclarator * param);
   virtual void send_constructor_declarator (CmmDeclarator * param);
   virtual void send_constructor_declarator_detail (CmmConstructorDeclarator * param);
   virtual void send_ptr_specifier (CmmPtrSpecifier * param);
   virtual void send_ptr_specifier_list (CmmPtrSpecifierSect * param);
   virtual void send_parameter_declaration_list (CmmItemSect * param);
   virtual void send_parameter_declaration (CmmItem * param);
   virtual void send_plain_parameter (CmmSimpleDecl * param);
   virtual void send_dots_parameter (CmmDotsParam * param);
   virtual void send_type_id (CmmTypeid * param);
   virtual void send_initializer (CmmInitializer * param);
   virtual void send_initializer_item (CmmInitItem * param);
   virtual void send_designated_initializer (CmmInitDesignated * param);
   virtual void send_simple_initializer (CmmInitSimple * param);
   virtual void send_initializer_list (CmmInitList * param);
   virtual void send_attr_item (CmmAttr * param);
   virtual void send_attr_group (CmmAttrGroup * param);
   virtual void send_attr_list (CmmAttrSect * param);
   virtual void send_simple_declaration (CmmSimpleDecl * param);
   virtual void send_continue_list (CmmItemSect * param);
   virtual void send_continue_item (CmmItem * param);
   virtual void send_continue_declaration (CmmSimpleDecl * param);
   virtual void send_constructor_declaration (CmmConstructorDecl * param);
   virtual void send_condition (CmmItem * param);
   virtual void send_condition_declaration (CmmSimpleDecl * param);
   virtual void send_condition_value (CmmSimpleStat * param);
   virtual void send_declaration_list (CmmItemSect * param);
   virtual void send_declaration (CmmItem * param);
   virtual void send_namespace_declaration (CmmNamespace * param);
   virtual void send_using_declaration (CmmUsing * param);
   virtual void send_extern_declaration (CmmExtern * param);
   virtual void send_typedef_declaration (CmmTypedef * param);
   virtual void send_typedef_type (CmmType * param);
   virtual void send_friend_declaration (CmmFriend * param);
   virtual void send_enum_declaration (CmmEnum * param);
   virtual void send_enum_list (CmmEnumSect * param);
   virtual void send_enumerator (CmmEnumItem * param);
   virtual void send_class_declaration (CmmClass * param);
   virtual void send_member_visibility (CmmMemberVisibility * param);
   virtual void send_member_item (CmmItem * param);
   virtual void send_member_list (CmmItemSect * param);
   virtual void send_base_specifier_list (CmmBaseSect * param);
   virtual void send_base_specifier (CmmBaseItem * param);
   virtual void send_ctor_initializer (CmmCtorInitializer * param);
   virtual void send_member_initializer (CmmMemberInitializer * param);
   virtual void send_conversion_specifiers (CmmConvSpec * param);
   virtual void send_special_function (CmmSpecialFuction * param);
   virtual void send_template_declaration (CmmTemplate * param);
   virtual void send_template_param_list (CmmTemplateParamSect * param);
   virtual void send_template_param (CmmTemplateParam * param);
   virtual void send_template_type_param (CmmTemplateTypeParam * param);
   virtual void send_template_normal_param (CmmTemplateNormalParam * param);
   virtual void send_template_arg_list (CmmTemplateArgSect * param);
   virtual void send_template_arg (CmmTemplateArg * param);
   virtual void send_try_stat (CmmTryStat * param);
   virtual void send_handler_list (CmmHandlerSect * param);
   virtual void send_handler (CmmHandlerItem * param);
   virtual void send_exception_specification (CmmExceptionSect * param);
   virtual void send_exception_specification_item (CmmExceptionItem * param);
};

CLOSE_NAMESPACE

#endif //___CMM_CMM_PRODUCT_HPP
