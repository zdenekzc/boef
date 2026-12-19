#include "pas_data.hpp"

OPEN_NAMESPACE

string toTExprKind (TExprKind value)
{
   switch (value)
   {
      case IdentExp: return "IdentExp";
      case DirectiveExp: return "DirectiveExp";
      case MulExp: return "MulExp";
      case RDivExp: return "RDivExp";
      case DivExp: return "DivExp";
      case ModExp: return "ModExp";
      case ShlExp: return "ShlExp";
      case ShrExp: return "ShrExp";
      case AndExp: return "AndExp";
      case AsExp: return "AsExp";
      case AddExp: return "AddExp";
      case SubExp: return "SubExp";
      case OrExp: return "OrExp";
      case XorExp: return "XorExp";
      case EqExp: return "EqExp";
      case NeExp: return "NeExp";
      case LtExp: return "LtExp";
      case GtExp: return "GtExp";
      case LeExp: return "LeExp";
      case GeExp: return "GeExp";
      case InExp: return "InExp";
      case IsExp: return "IsExp";
   }
   return "";
}

string toTDirectiveExpr_directive (TDirectiveExpr_directive value)
{
   switch (value)
   {
      case ReadDirective: return "ReadDirective";
      case WriteDirective: return "WriteDirective";
      case DefaultDirective: return "DefaultDirective";
   }
   return "";
}

string toTParamItem_mode (TParamItem_mode value)
{
   switch (value)
   {
      case VarParam: return "VarParam";
      case ConstParam: return "ConstParam";
      case OutParam: return "OutParam";
      case ValueParam: return "ValueParam";
   }
   return "";
}

string toTComponentsItem_acs (TComponentsItem_acs value)
{
   switch (value)
   {
      case PrivateAccess: return "PrivateAccess";
      case ProtectedAccess: return "ProtectedAccess";
      case PublicAccess: return "PublicAccess";
      case PublishedAccess: return "PublishedAccess";
      case AutomatedAccess: return "AutomatedAccess";
   }
   return "";
}

string toTProcDecl_style (TProcDecl_style value)
{
   switch (value)
   {
      case ProcedureStyle: return "ProcedureStyle";
      case FunctionStyle: return "FunctionStyle";
      case ConstructorStyle: return "ConstructorStyle";
      case DestructorStyle: return "DestructorStyle";
   }
   return "";
}

string toTProcType_style (TProcType_style value)
{
   switch (value)
   {
      case ProcedureTypeStyle: return "ProcedureTypeStyle";
      case FunctionTypeStyle: return "FunctionTypeStyle";
   }
   return "";
}

string toTProcType_call_conv (TProcType_call_conv value)
{
   switch (value)
   {
      case RegisterCall: return "RegisterCall";
      case PascalCall: return "PascalCall";
      case CdeclCall: return "CdeclCall";
      case StdcallCall: return "StdcallCall";
      case SafecallCall: return "SafecallCall";
   }
   return "";
}


CmmBasic::CmmBasic () :
   src_file (0),
   src_line (0),
   src_col (0)
{
}

TExpr * CmmBasic::conv_TExpr ()
{
      return NULL;
}

TExpr * CmmBasic::toTExpr ()
{
      return NULL;
}

TLabelIdent * CmmBasic::conv_TLabelIdent ()
{
      return NULL;
}

TLabelIdent * CmmBasic::toTLabelIdent ()
{
      return NULL;
}

TQualName * CmmBasic::conv_TQualName ()
{
      return NULL;
}

TQualName * CmmBasic::toTQualName ()
{
      return NULL;
}

TContName * CmmBasic::conv_TContName ()
{
      return NULL;
}

TContName * CmmBasic::toTContName ()
{
      return NULL;
}

TType * CmmBasic::conv_TType ()
{
      return NULL;
}

TType * CmmBasic::toTType ()
{
      return NULL;
}

TAliasType * CmmBasic::conv_TAliasType ()
{
      return NULL;
}

TAliasType * CmmBasic::toTAliasType ()
{
      return NULL;
}

TStringType * CmmBasic::conv_TStringType ()
{
      return NULL;
}

TStringType * CmmBasic::toTStringType ()
{
      return NULL;
}

TFileType * CmmBasic::conv_TFileType ()
{
      return NULL;
}

TFileType * CmmBasic::toTFileType ()
{
      return NULL;
}

TInxItem * CmmBasic::conv_TInxItem ()
{
      return NULL;
}

TInxItem * CmmBasic::toTInxItem ()
{
      return NULL;
}

TInxList * CmmBasic::conv_TInxList ()
{
      return NULL;
}

TInxList * CmmBasic::toTInxList ()
{
      return NULL;
}

TArgItem * CmmBasic::conv_TArgItem ()
{
      return NULL;
}

TArgItem * CmmBasic::toTArgItem ()
{
      return NULL;
}

TArgSect * CmmBasic::conv_TArgSect ()
{
      return NULL;
}

TArgSect * CmmBasic::toTArgSect ()
{
      return NULL;
}

TElemSect * CmmBasic::conv_TElemSect ()
{
      return NULL;
}

TElemSect * CmmBasic::toTElemSect ()
{
      return NULL;
}

TElemItem * CmmBasic::conv_TElemItem ()
{
      return NULL;
}

TElemItem * CmmBasic::toTElemItem ()
{
      return NULL;
}

TStructItem * CmmBasic::conv_TStructItem ()
{
      return NULL;
}

TStructItem * CmmBasic::toTStructItem ()
{
      return NULL;
}

TStructSect * CmmBasic::conv_TStructSect ()
{
      return NULL;
}

TStructSect * CmmBasic::toTStructSect ()
{
      return NULL;
}

TIdentExpr * CmmBasic::conv_TIdentExpr ()
{
      return NULL;
}

TIdentExpr * CmmBasic::toTIdentExpr ()
{
      return NULL;
}

TIntValueExpr * CmmBasic::conv_TIntValueExpr ()
{
      return NULL;
}

TIntValueExpr * CmmBasic::toTIntValueExpr ()
{
      return NULL;
}

TFltValueExpr * CmmBasic::conv_TFltValueExpr ()
{
      return NULL;
}

TFltValueExpr * CmmBasic::toTFltValueExpr ()
{
      return NULL;
}

TStrValueExpr * CmmBasic::conv_TStrValueExpr ()
{
      return NULL;
}

TStrValueExpr * CmmBasic::toTStrValueExpr ()
{
      return NULL;
}

TNilExpr * CmmBasic::conv_TNilExpr ()
{
      return NULL;
}

TNilExpr * CmmBasic::toTNilExpr ()
{
      return NULL;
}

TStructExpr * CmmBasic::conv_TStructExpr ()
{
      return NULL;
}

TStructExpr * CmmBasic::toTStructExpr ()
{
      return NULL;
}

TCtrlCharExpr * CmmBasic::conv_TCtrlCharExpr ()
{
      return NULL;
}

TCtrlCharExpr * CmmBasic::toTCtrlCharExpr ()
{
      return NULL;
}

TNotExpr * CmmBasic::conv_TNotExpr ()
{
      return NULL;
}

TNotExpr * CmmBasic::toTNotExpr ()
{
      return NULL;
}

TPlusExpr * CmmBasic::conv_TPlusExpr ()
{
      return NULL;
}

TPlusExpr * CmmBasic::toTPlusExpr ()
{
      return NULL;
}

TMinusExpr * CmmBasic::conv_TMinusExpr ()
{
      return NULL;
}

TMinusExpr * CmmBasic::toTMinusExpr ()
{
      return NULL;
}

TAdrExpr * CmmBasic::conv_TAdrExpr ()
{
      return NULL;
}

TAdrExpr * CmmBasic::toTAdrExpr ()
{
      return NULL;
}

TSetExpr * CmmBasic::conv_TSetExpr ()
{
      return NULL;
}

TSetExpr * CmmBasic::toTSetExpr ()
{
      return NULL;
}

TSuperExpr * CmmBasic::conv_TSuperExpr ()
{
      return NULL;
}

TSuperExpr * CmmBasic::toTSuperExpr ()
{
      return NULL;
}

TDirectiveExpr * CmmBasic::conv_TDirectiveExpr ()
{
      return NULL;
}

TDirectiveExpr * CmmBasic::toTDirectiveExpr ()
{
      return NULL;
}

TStringExpr * CmmBasic::conv_TStringExpr ()
{
      return NULL;
}

TStringExpr * CmmBasic::toTStringExpr ()
{
      return NULL;
}

TIndexExpr * CmmBasic::conv_TIndexExpr ()
{
      return NULL;
}

TIndexExpr * CmmBasic::toTIndexExpr ()
{
      return NULL;
}

TCallExpr * CmmBasic::conv_TCallExpr ()
{
      return NULL;
}

TCallExpr * CmmBasic::toTCallExpr ()
{
      return NULL;
}

TDerefExpr * CmmBasic::conv_TDerefExpr ()
{
      return NULL;
}

TDerefExpr * CmmBasic::toTDerefExpr ()
{
      return NULL;
}

TFieldExpr * CmmBasic::conv_TFieldExpr ()
{
      return NULL;
}

TFieldExpr * CmmBasic::toTFieldExpr ()
{
      return NULL;
}

TStat * CmmBasic::conv_TStat ()
{
      return NULL;
}

TStat * CmmBasic::toTStat ()
{
      return NULL;
}

TGotoStat * CmmBasic::conv_TGotoStat ()
{
      return NULL;
}

TGotoStat * CmmBasic::toTGotoStat ()
{
      return NULL;
}

TBlockStat * CmmBasic::conv_TBlockStat ()
{
      return NULL;
}

TBlockStat * CmmBasic::toTBlockStat ()
{
      return NULL;
}

TStatSeq * CmmBasic::conv_TStatSeq ()
{
      return NULL;
}

TStatSeq * CmmBasic::toTStatSeq ()
{
      return NULL;
}

TIfStat * CmmBasic::conv_TIfStat ()
{
      return NULL;
}

TIfStat * CmmBasic::toTIfStat ()
{
      return NULL;
}

TCaseStat * CmmBasic::conv_TCaseStat ()
{
      return NULL;
}

TCaseStat * CmmBasic::toTCaseStat ()
{
      return NULL;
}

TCaseSect * CmmBasic::conv_TCaseSect ()
{
      return NULL;
}

TCaseSect * CmmBasic::toTCaseSect ()
{
      return NULL;
}

TCaseItem * CmmBasic::conv_TCaseItem ()
{
      return NULL;
}

TCaseItem * CmmBasic::toTCaseItem ()
{
      return NULL;
}

TWhileStat * CmmBasic::conv_TWhileStat ()
{
      return NULL;
}

TWhileStat * CmmBasic::toTWhileStat ()
{
      return NULL;
}

TRepeatStat * CmmBasic::conv_TRepeatStat ()
{
      return NULL;
}

TRepeatStat * CmmBasic::toTRepeatStat ()
{
      return NULL;
}

TForStat * CmmBasic::conv_TForStat ()
{
      return NULL;
}

TForStat * CmmBasic::toTForStat ()
{
      return NULL;
}

TWithStat * CmmBasic::conv_TWithStat ()
{
      return NULL;
}

TWithStat * CmmBasic::toTWithStat ()
{
      return NULL;
}

TWithSect * CmmBasic::conv_TWithSect ()
{
      return NULL;
}

TWithSect * CmmBasic::toTWithSect ()
{
      return NULL;
}

TWithItem * CmmBasic::conv_TWithItem ()
{
      return NULL;
}

TWithItem * CmmBasic::toTWithItem ()
{
      return NULL;
}

TRaiseStat * CmmBasic::conv_TRaiseStat ()
{
      return NULL;
}

TRaiseStat * CmmBasic::toTRaiseStat ()
{
      return NULL;
}

TTryStat * CmmBasic::conv_TTryStat ()
{
      return NULL;
}

TTryStat * CmmBasic::toTTryStat ()
{
      return NULL;
}

TFinallyPart * CmmBasic::conv_TFinallyPart ()
{
      return NULL;
}

TFinallyPart * CmmBasic::toTFinallyPart ()
{
      return NULL;
}

TExceptPart * CmmBasic::conv_TExceptPart ()
{
      return NULL;
}

TExceptPart * CmmBasic::toTExceptPart ()
{
      return NULL;
}

TOnSect * CmmBasic::conv_TOnSect ()
{
      return NULL;
}

TOnSect * CmmBasic::toTOnSect ()
{
      return NULL;
}

TOnItem * CmmBasic::conv_TOnItem ()
{
      return NULL;
}

TOnItem * CmmBasic::toTOnItem ()
{
      return NULL;
}

TEmptyStat * CmmBasic::conv_TEmptyStat ()
{
      return NULL;
}

TEmptyStat * CmmBasic::toTEmptyStat ()
{
      return NULL;
}

TAssignStat * CmmBasic::conv_TAssignStat ()
{
      return NULL;
}

TAssignStat * CmmBasic::toTAssignStat ()
{
      return NULL;
}

TCallStat * CmmBasic::conv_TCallStat ()
{
      return NULL;
}

TCallStat * CmmBasic::toTCallStat ()
{
      return NULL;
}

TLabeledTStat * CmmBasic::conv_TLabeledTStat ()
{
      return NULL;
}

TLabeledTStat * CmmBasic::toTLabeledTStat ()
{
      return NULL;
}

TParamIdent * CmmBasic::conv_TParamIdent ()
{
      return NULL;
}

TParamIdent * CmmBasic::toTParamIdent ()
{
      return NULL;
}

TParamItem * CmmBasic::conv_TParamItem ()
{
      return NULL;
}

TParamItem * CmmBasic::toTParamItem ()
{
      return NULL;
}

TParamSect * CmmBasic::conv_TParamSect ()
{
      return NULL;
}

TParamSect * CmmBasic::toTParamSect ()
{
      return NULL;
}

TClassType * CmmBasic::conv_TClassType ()
{
      return NULL;
}

TClassType * CmmBasic::toTClassType ()
{
      return NULL;
}

TInterfaceType * CmmBasic::conv_TInterfaceType ()
{
      return NULL;
}

TInterfaceType * CmmBasic::toTInterfaceType ()
{
      return NULL;
}

TInterfaceSect * CmmBasic::conv_TInterfaceSect ()
{
      return NULL;
}

TInterfaceSect * CmmBasic::toTInterfaceSect ()
{
      return NULL;
}

TIntefaceItem * CmmBasic::conv_TIntefaceItem ()
{
      return NULL;
}

TIntefaceItem * CmmBasic::toTIntefaceItem ()
{
      return NULL;
}

TComponetsSect * CmmBasic::conv_TComponetsSect ()
{
      return NULL;
}

TComponetsSect * CmmBasic::toTComponetsSect ()
{
      return NULL;
}

TComponentsItem * CmmBasic::conv_TComponentsItem ()
{
      return NULL;
}

TComponentsItem * CmmBasic::toTComponentsItem ()
{
      return NULL;
}

TDeclGroup * CmmBasic::conv_TDeclGroup ()
{
      return NULL;
}

TDeclGroup * CmmBasic::toTDeclGroup ()
{
      return NULL;
}

TDeclSect * CmmBasic::conv_TDeclSect ()
{
      return NULL;
}

TDeclSect * CmmBasic::toTDeclSect ()
{
      return NULL;
}

TFieldItem * CmmBasic::conv_TFieldItem ()
{
      return NULL;
}

TFieldItem * CmmBasic::toTFieldItem ()
{
      return NULL;
}

TFieldDecl * CmmBasic::conv_TFieldDecl ()
{
      return NULL;
}

TFieldDecl * CmmBasic::toTFieldDecl ()
{
      return NULL;
}

TProcDecl * CmmBasic::conv_TProcDecl ()
{
      return NULL;
}

TProcDecl * CmmBasic::toTProcDecl ()
{
      return NULL;
}

TPropertyDecl * CmmBasic::conv_TPropertyDecl ()
{
      return NULL;
}

TPropertyDecl * CmmBasic::toTPropertyDecl ()
{
      return NULL;
}

TEnumType * CmmBasic::conv_TEnumType ()
{
      return NULL;
}

TEnumType * CmmBasic::toTEnumType ()
{
      return NULL;
}

TEnumSect * CmmBasic::conv_TEnumSect ()
{
      return NULL;
}

TEnumSect * CmmBasic::toTEnumSect ()
{
      return NULL;
}

TEnumItem * CmmBasic::conv_TEnumItem ()
{
      return NULL;
}

TEnumItem * CmmBasic::toTEnumItem ()
{
      return NULL;
}

TArrayType * CmmBasic::conv_TArrayType ()
{
      return NULL;
}

TArrayType * CmmBasic::toTArrayType ()
{
      return NULL;
}

TIndexTypeSect * CmmBasic::conv_TIndexTypeSect ()
{
      return NULL;
}

TIndexTypeSect * CmmBasic::toTIndexTypeSect ()
{
      return NULL;
}

TIndexTypeItem * CmmBasic::conv_TIndexTypeItem ()
{
      return NULL;
}

TIndexTypeItem * CmmBasic::toTIndexTypeItem ()
{
      return NULL;
}

TRecordType * CmmBasic::conv_TRecordType ()
{
      return NULL;
}

TRecordType * CmmBasic::toTRecordType ()
{
      return NULL;
}

TFieldDeclGroup * CmmBasic::conv_TFieldDeclGroup ()
{
      return NULL;
}

TFieldDeclGroup * CmmBasic::toTFieldDeclGroup ()
{
      return NULL;
}

TPointerType * CmmBasic::conv_TPointerType ()
{
      return NULL;
}

TPointerType * CmmBasic::toTPointerType ()
{
      return NULL;
}

TSetType * CmmBasic::conv_TSetType ()
{
      return NULL;
}

TSetType * CmmBasic::toTSetType ()
{
      return NULL;
}

TClassOfType * CmmBasic::conv_TClassOfType ()
{
      return NULL;
}

TClassOfType * CmmBasic::toTClassOfType ()
{
      return NULL;
}

TProcType * CmmBasic::conv_TProcType ()
{
      return NULL;
}

TProcType * CmmBasic::toTProcType ()
{
      return NULL;
}

TSubrangeType * CmmBasic::conv_TSubrangeType ()
{
      return NULL;
}

TSubrangeType * CmmBasic::toTSubrangeType ()
{
      return NULL;
}

TLabelDecl * CmmBasic::conv_TLabelDecl ()
{
      return NULL;
}

TLabelDecl * CmmBasic::toTLabelDecl ()
{
      return NULL;
}

TLabelSect * CmmBasic::conv_TLabelSect ()
{
      return NULL;
}

TLabelSect * CmmBasic::toTLabelSect ()
{
      return NULL;
}

TConstDecl * CmmBasic::conv_TConstDecl ()
{
      return NULL;
}

TConstDecl * CmmBasic::toTConstDecl ()
{
      return NULL;
}

TConstSect * CmmBasic::conv_TConstSect ()
{
      return NULL;
}

TConstSect * CmmBasic::toTConstSect ()
{
      return NULL;
}

TTypeDecl * CmmBasic::conv_TTypeDecl ()
{
      return NULL;
}

TTypeDecl * CmmBasic::toTTypeDecl ()
{
      return NULL;
}

TTypeSect * CmmBasic::conv_TTypeSect ()
{
      return NULL;
}

TTypeSect * CmmBasic::toTTypeSect ()
{
      return NULL;
}

TVarItem * CmmBasic::conv_TVarItem ()
{
      return NULL;
}

TVarItem * CmmBasic::toTVarItem ()
{
      return NULL;
}

TVarDecl * CmmBasic::conv_TVarDecl ()
{
      return NULL;
}

TVarDecl * CmmBasic::toTVarDecl ()
{
      return NULL;
}

TVarSect * CmmBasic::conv_TVarSect ()
{
      return NULL;
}

TVarSect * CmmBasic::toTVarSect ()
{
      return NULL;
}

TImportItem * CmmBasic::conv_TImportItem ()
{
      return NULL;
}

TImportItem * CmmBasic::toTImportItem ()
{
      return NULL;
}

TImportSect * CmmBasic::conv_TImportSect ()
{
      return NULL;
}

TImportSect * CmmBasic::toTImportSect ()
{
      return NULL;
}

TModule * CmmBasic::conv_TModule ()
{
      return NULL;
}

TModule * CmmBasic::toTModule ()
{
      return NULL;
}

TUnitModule * CmmBasic::conv_TUnitModule ()
{
      return NULL;
}

TUnitModule * CmmBasic::toTUnitModule ()
{
      return NULL;
}

TProgramModule * CmmBasic::conv_TProgramModule ()
{
      return NULL;
}

TProgramModule * CmmBasic::toTProgramModule ()
{
      return NULL;
}

TLibraryModule * CmmBasic::conv_TLibraryModule ()
{
      return NULL;
}

TLibraryModule * CmmBasic::toTLibraryModule ()
{
      return NULL;
}

TTermExpr * CmmBasic::conv_TTermExpr ()
{
      return NULL;
}

TTermExpr * CmmBasic::toTTermExpr ()
{
      return NULL;
}

TSimpleExpr * CmmBasic::conv_TSimpleExpr ()
{
      return NULL;
}

TSimpleExpr * CmmBasic::toTSimpleExpr ()
{
      return NULL;
}

TCompleteExpr * CmmBasic::conv_TCompleteExpr ()
{
      return NULL;
}

TCompleteExpr * CmmBasic::toTCompleteExpr ()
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

TExpr::TExpr ()
{
}

TExpr * TExpr::conv_TExpr ()
{
      return this;
}

TExpr * TExpr::toTExpr ()
{
      return this;
}

TLabelIdent::TLabelIdent () :
   id (""),
   num ("")
{
}

TLabelIdent * TLabelIdent::conv_TLabelIdent ()
{
      return this;
}

TLabelIdent * TLabelIdent::toTLabelIdent ()
{
      return this;
}

TQualName::TQualName () :
   id (""),
   items ()
{
}

TQualName * TQualName::conv_TQualName ()
{
      return this;
}

TQualName * TQualName::toTQualName ()
{
      return this;
}

TContName::TContName () :
   id ("")
{
}

TContName * TContName::conv_TContName ()
{
      return this;
}

TContName * TContName::toTContName ()
{
      return this;
}

TType::TType ()
{
}

TType * TType::conv_TType ()
{
      return this;
}

TType * TType::toTType ()
{
      return this;
}

TAliasType::TAliasType () :
   alias_name (NULL)
{
}

TAliasType * TAliasType::conv_TAliasType ()
{
      return this;
}

TAliasType * TAliasType::toTAliasType ()
{
      return this;
}

TStringType::TStringType () :
   lim (NULL)
{
}

TStringType * TStringType::conv_TStringType ()
{
      return this;
}

TStringType * TStringType::toTStringType ()
{
      return this;
}

TFileType::TFileType () :
   elem (NULL)
{
}

TFileType * TFileType::conv_TFileType ()
{
      return this;
}

TFileType * TFileType::toTFileType ()
{
      return this;
}

TInxItem::TInxItem () :
   value (NULL)
{
}

TInxItem * TInxItem::conv_TInxItem ()
{
      return this;
}

TInxItem * TInxItem::toTInxItem ()
{
      return this;
}

TInxList::TInxList () :
   items ()
{
}

TInxList * TInxList::conv_TInxList ()
{
      return this;
}

TInxList * TInxList::toTInxList ()
{
      return this;
}

TArgItem::TArgItem () :
   value (NULL),
   width (NULL),
   digits (NULL)
{
}

TArgItem * TArgItem::conv_TArgItem ()
{
      return this;
}

TArgItem * TArgItem::toTArgItem ()
{
      return this;
}

TArgSect::TArgSect () :
   items ()
{
}

TArgSect * TArgSect::conv_TArgSect ()
{
      return this;
}

TArgSect * TArgSect::toTArgSect ()
{
      return this;
}

TElemSect::TElemSect () :
   items ()
{
}

TElemSect * TElemSect::conv_TElemSect ()
{
      return this;
}

TElemSect * TElemSect::toTElemSect ()
{
      return this;
}

TElemItem::TElemItem () :
   low (NULL),
   high (NULL)
{
}

TElemItem * TElemItem::conv_TElemItem ()
{
      return this;
}

TElemItem * TElemItem::toTElemItem ()
{
      return this;
}

TStructItem::TStructItem () :
   name (""),
   value (NULL)
{
}

TStructItem * TStructItem::conv_TStructItem ()
{
      return this;
}

TStructItem * TStructItem::toTStructItem ()
{
      return this;
}

TStructSect::TStructSect () :
   items ()
{
}

TStructSect * TStructSect::conv_TStructSect ()
{
      return this;
}

TStructSect * TStructSect::toTStructSect ()
{
      return this;
}

TIdentExpr::TIdentExpr () :
   name ("")
{
      fce = IdentExp;
}

TIdentExpr * TIdentExpr::conv_TIdentExpr ()
{
      return this;
}

TIdentExpr * TIdentExpr::toTIdentExpr ()
{
      return this;
}

TIntValueExpr::TIntValueExpr () :
   value ("")
{
}

TIntValueExpr * TIntValueExpr::conv_TIntValueExpr ()
{
      return this;
}

TIntValueExpr * TIntValueExpr::toTIntValueExpr ()
{
      return this;
}

TFltValueExpr::TFltValueExpr () :
   value ("")
{
}

TFltValueExpr * TFltValueExpr::conv_TFltValueExpr ()
{
      return this;
}

TFltValueExpr * TFltValueExpr::toTFltValueExpr ()
{
      return this;
}

TStrValueExpr::TStrValueExpr () :
   value ("")
{
}

TStrValueExpr * TStrValueExpr::conv_TStrValueExpr ()
{
      return this;
}

TStrValueExpr * TStrValueExpr::toTStrValueExpr ()
{
      return this;
}

TNilExpr::TNilExpr ()
{
}

TNilExpr * TNilExpr::conv_TNilExpr ()
{
      return this;
}

TNilExpr * TNilExpr::toTNilExpr ()
{
      return this;
}

TStructExpr::TStructExpr () :
   fields (NULL),
   value (NULL),
   items ()
{
}

TStructExpr * TStructExpr::conv_TStructExpr ()
{
      return this;
}

TStructExpr * TStructExpr::toTStructExpr ()
{
      return this;
}

TCtrlCharExpr::TCtrlCharExpr () :
   value ("")
{
}

TCtrlCharExpr * TCtrlCharExpr::conv_TCtrlCharExpr ()
{
      return this;
}

TCtrlCharExpr * TCtrlCharExpr::toTCtrlCharExpr ()
{
      return this;
}

TNotExpr::TNotExpr () :
   param (NULL)
{
}

TNotExpr * TNotExpr::conv_TNotExpr ()
{
      return this;
}

TNotExpr * TNotExpr::toTNotExpr ()
{
      return this;
}

TPlusExpr::TPlusExpr () :
   param (NULL)
{
}

TPlusExpr * TPlusExpr::conv_TPlusExpr ()
{
      return this;
}

TPlusExpr * TPlusExpr::toTPlusExpr ()
{
      return this;
}

TMinusExpr::TMinusExpr () :
   param (NULL)
{
}

TMinusExpr * TMinusExpr::conv_TMinusExpr ()
{
      return this;
}

TMinusExpr * TMinusExpr::toTMinusExpr ()
{
      return this;
}

TAdrExpr::TAdrExpr () :
   param (NULL)
{
}

TAdrExpr * TAdrExpr::conv_TAdrExpr ()
{
      return this;
}

TAdrExpr * TAdrExpr::toTAdrExpr ()
{
      return this;
}

TSetExpr::TSetExpr () :
   list (NULL)
{
}

TSetExpr * TSetExpr::conv_TSetExpr ()
{
      return this;
}

TSetExpr * TSetExpr::toTSetExpr ()
{
      return this;
}

TSuperExpr::TSuperExpr () :
   name ("")
{
}

TSuperExpr * TSuperExpr::conv_TSuperExpr ()
{
      return this;
}

TSuperExpr * TSuperExpr::toTSuperExpr ()
{
      return this;
}

TDirectiveExpr::TDirectiveExpr () :
   directive (TDirectiveExpr_directive (0))
{
      fce = DirectiveExp;
}

TDirectiveExpr * TDirectiveExpr::conv_TDirectiveExpr ()
{
      return this;
}

TDirectiveExpr * TDirectiveExpr::toTDirectiveExpr ()
{
      return this;
}

TStringExpr::TStringExpr () :
   param (NULL)
{
}

TStringExpr * TStringExpr::conv_TStringExpr ()
{
      return this;
}

TStringExpr * TStringExpr::toTStringExpr ()
{
      return this;
}

TIndexExpr::TIndexExpr () :
   left (NULL),
   list (NULL)
{
}

TIndexExpr * TIndexExpr::conv_TIndexExpr ()
{
      return this;
}

TIndexExpr * TIndexExpr::toTIndexExpr ()
{
      return this;
}

TCallExpr::TCallExpr () :
   func (NULL),
   list (NULL)
{
}

TCallExpr * TCallExpr::conv_TCallExpr ()
{
      return this;
}

TCallExpr * TCallExpr::toTCallExpr ()
{
      return this;
}

TDerefExpr::TDerefExpr () :
   param (NULL)
{
}

TDerefExpr * TDerefExpr::conv_TDerefExpr ()
{
      return this;
}

TDerefExpr * TDerefExpr::toTDerefExpr ()
{
      return this;
}

TFieldExpr::TFieldExpr () :
   param (NULL),
   name ("")
{
}

TFieldExpr * TFieldExpr::conv_TFieldExpr ()
{
      return this;
}

TFieldExpr * TFieldExpr::toTFieldExpr ()
{
      return this;
}

TStat::TStat ()
{
}

TStat * TStat::conv_TStat ()
{
      return this;
}

TStat * TStat::toTStat ()
{
      return this;
}

TGotoStat::TGotoStat () :
   goto_lab (NULL)
{
}

TGotoStat * TGotoStat::conv_TGotoStat ()
{
      return this;
}

TGotoStat * TGotoStat::toTGotoStat ()
{
      return this;
}

TBlockStat::TBlockStat () :
   body_seq (NULL)
{
}

TBlockStat * TBlockStat::conv_TBlockStat ()
{
      return this;
}

TBlockStat * TBlockStat::toTBlockStat ()
{
      return this;
}

TStatSeq::TStatSeq () :
   items ()
{
}

TStatSeq * TStatSeq::conv_TStatSeq ()
{
      return this;
}

TStatSeq * TStatSeq::toTStatSeq ()
{
      return this;
}

TIfStat::TIfStat () :
   cond_expr (NULL),
   then_stat (NULL),
   else_stat (NULL)
{
}

TIfStat * TIfStat::conv_TIfStat ()
{
      return this;
}

TIfStat * TIfStat::toTIfStat ()
{
      return this;
}

TCaseStat::TCaseStat () :
   case_expr (NULL),
   case_list (NULL),
   else_seq (NULL)
{
}

TCaseStat * TCaseStat::conv_TCaseStat ()
{
      return this;
}

TCaseStat * TCaseStat::toTCaseStat ()
{
      return this;
}

TCaseSect::TCaseSect () :
   items ()
{
}

TCaseSect * TCaseSect::conv_TCaseSect ()
{
      return this;
}

TCaseSect * TCaseSect::toTCaseSect ()
{
      return this;
}

TCaseItem::TCaseItem () :
   sel_list (NULL),
   sel_stat (NULL)
{
}

TCaseItem * TCaseItem::conv_TCaseItem ()
{
      return this;
}

TCaseItem * TCaseItem::toTCaseItem ()
{
      return this;
}

TWhileStat::TWhileStat () :
   cond_expr (NULL),
   body_stat (NULL)
{
}

TWhileStat * TWhileStat::conv_TWhileStat ()
{
      return this;
}

TWhileStat * TWhileStat::toTWhileStat ()
{
      return this;
}

TRepeatStat::TRepeatStat () :
   body_seq (NULL),
   until_expr (NULL)
{
}

TRepeatStat * TRepeatStat::conv_TRepeatStat ()
{
      return this;
}

TRepeatStat * TRepeatStat::toTRepeatStat ()
{
      return this;
}

TForStat::TForStat () :
   var_expr (NULL),
   from_expr (NULL),
   incr (false),
   to_expr (NULL),
   body_stat (NULL)
{
}

TForStat * TForStat::conv_TForStat ()
{
      return this;
}

TForStat * TForStat::toTForStat ()
{
      return this;
}

TWithStat::TWithStat () :
   with_list (NULL),
   body_stat (NULL)
{
}

TWithStat * TWithStat::conv_TWithStat ()
{
      return this;
}

TWithStat * TWithStat::toTWithStat ()
{
      return this;
}

TWithSect::TWithSect () :
   items ()
{
}

TWithSect * TWithSect::conv_TWithSect ()
{
      return this;
}

TWithSect * TWithSect::toTWithSect ()
{
      return this;
}

TWithItem::TWithItem () :
   expr (NULL)
{
}

TWithItem * TWithItem::conv_TWithItem ()
{
      return this;
}

TWithItem * TWithItem::toTWithItem ()
{
      return this;
}

TRaiseStat::TRaiseStat () :
   raise_expr (NULL)
{
}

TRaiseStat * TRaiseStat::conv_TRaiseStat ()
{
      return this;
}

TRaiseStat * TRaiseStat::toTRaiseStat ()
{
      return this;
}

TTryStat::TTryStat () :
   body_seq (NULL),
   finally_branch (NULL),
   except_branch (NULL)
{
}

TTryStat * TTryStat::conv_TTryStat ()
{
      return this;
}

TTryStat * TTryStat::toTTryStat ()
{
      return this;
}

TFinallyPart::TFinallyPart () :
   finally_seq (NULL)
{
}

TFinallyPart * TFinallyPart::conv_TFinallyPart ()
{
      return this;
}

TFinallyPart * TFinallyPart::toTFinallyPart ()
{
      return this;
}

TExceptPart::TExceptPart () :
   on_list (NULL),
   else_seq (NULL)
{
}

TExceptPart * TExceptPart::conv_TExceptPart ()
{
      return this;
}

TExceptPart * TExceptPart::toTExceptPart ()
{
      return this;
}

TOnSect::TOnSect () :
   items (),
   semicolon (false)
{
}

TOnSect * TOnSect::conv_TOnSect ()
{
      return this;
}

TOnSect * TOnSect::toTOnSect ()
{
      return this;
}

TOnItem::TOnItem () :
   on_ident (""),
   on_type (NULL),
   body_stat (NULL)
{
}

TOnItem * TOnItem::conv_TOnItem ()
{
      return this;
}

TOnItem * TOnItem::toTOnItem ()
{
      return this;
}

TEmptyStat::TEmptyStat ()
{
}

TEmptyStat * TEmptyStat::conv_TEmptyStat ()
{
      return this;
}

TEmptyStat * TEmptyStat::toTEmptyStat ()
{
      return this;
}

TAssignStat::TAssignStat () :
   left_expr (NULL),
   right_expr (NULL)
{
}

TAssignStat * TAssignStat::conv_TAssignStat ()
{
      return this;
}

TAssignStat * TAssignStat::toTAssignStat ()
{
      return this;
}

TCallStat::TCallStat () :
   call_expr (NULL)
{
}

TCallStat * TCallStat::conv_TCallStat ()
{
      return this;
}

TCallStat * TCallStat::toTCallStat ()
{
      return this;
}

TLabeledTStat::TLabeledTStat () :
   lab (NULL),
   body (NULL)
{
}

TLabeledTStat * TLabeledTStat::conv_TLabeledTStat ()
{
      return this;
}

TLabeledTStat * TLabeledTStat::toTLabeledTStat ()
{
      return this;
}

TParamIdent::TParamIdent () :
   name ("")
{
}

TParamIdent * TParamIdent::conv_TParamIdent ()
{
      return this;
}

TParamIdent * TParamIdent::toTParamIdent ()
{
      return this;
}

TParamItem::TParamItem () :
   mode (TParamItem_mode (0)),
   items (),
   typ (NULL),
   ini (NULL)
{
}

TParamItem * TParamItem::conv_TParamItem ()
{
      return this;
}

TParamItem * TParamItem::toTParamItem ()
{
      return this;
}

TParamSect::TParamSect () :
   items ()
{
}

TParamSect * TParamSect::conv_TParamSect ()
{
      return this;
}

TParamSect * TParamSect::toTParamSect ()
{
      return this;
}

TClassType::TClassType () :
   parent (NULL),
   ifc_list (NULL),
   components (NULL),
   with_body (false)
{
}

TClassType * TClassType::conv_TClassType ()
{
      return this;
}

TClassType * TClassType::toTClassType ()
{
      return this;
}

TInterfaceType::TInterfaceType () :
   ifc_list (NULL),
   components (NULL)
{
}

TInterfaceType * TInterfaceType::conv_TInterfaceType ()
{
      return this;
}

TInterfaceType * TInterfaceType::toTInterfaceType ()
{
      return this;
}

TInterfaceSect::TInterfaceSect () :
   items ()
{
}

TInterfaceSect * TInterfaceSect::conv_TInterfaceSect ()
{
      return this;
}

TInterfaceSect * TInterfaceSect::toTInterfaceSect ()
{
      return this;
}

TIntefaceItem::TIntefaceItem () :
   ifc (NULL)
{
}

TIntefaceItem * TIntefaceItem::conv_TIntefaceItem ()
{
      return this;
}

TIntefaceItem * TIntefaceItem::toTIntefaceItem ()
{
      return this;
}

TComponetsSect::TComponetsSect () :
   items ()
{
}

TComponetsSect * TComponetsSect::conv_TComponetsSect ()
{
      return this;
}

TComponetsSect * TComponetsSect::toTComponetsSect ()
{
      return this;
}

TComponentsItem::TComponentsItem () :
   acs (TComponentsItem_acs (0)),
   members (NULL)
{
}

TComponentsItem * TComponentsItem::conv_TComponentsItem ()
{
      return this;
}

TComponentsItem * TComponentsItem::toTComponentsItem ()
{
      return this;
}

TDeclGroup::TDeclGroup () :
   items ()
{
}

TDeclGroup * TDeclGroup::conv_TDeclGroup ()
{
      return this;
}

TDeclGroup * TDeclGroup::toTDeclGroup ()
{
      return this;
}

TDeclSect::TDeclSect ()
{
}

TDeclSect * TDeclSect::conv_TDeclSect ()
{
      return this;
}

TDeclSect * TDeclSect::toTDeclSect ()
{
      return this;
}

TFieldItem::TFieldItem () :
   name ("")
{
}

TFieldItem * TFieldItem::conv_TFieldItem ()
{
      return this;
}

TFieldItem * TFieldItem::toTFieldItem ()
{
      return this;
}

TFieldDecl::TFieldDecl () :
   items (),
   typ (NULL)
{
}

TFieldDecl * TFieldDecl::conv_TFieldDecl ()
{
      return this;
}

TFieldDecl * TFieldDecl::toTFieldDecl ()
{
      return this;
}

TProcDecl::TProcDecl () :
   a_virtual (false),
   a_dynamic (false),
   a_override (false),
   a_abstract (false),
   a_static (false),
   style (TProcDecl_style (0)),
   proc_name (NULL),
   param_list (NULL),
   answer (NULL),
   a_forward (false),
   external_spec (false),
   a_inline (false),
   local (NULL),
   body (NULL),
   a_external (false),
   a_lib (NULL)
{
}

TProcDecl * TProcDecl::conv_TProcDecl ()
{
      return this;
}

TProcDecl * TProcDecl::toTProcDecl ()
{
      return this;
}

TPropertyDecl::TPropertyDecl () :
   name (""),
   param_list (NULL),
   typ (NULL),
   a_read (NULL),
   a_write (NULL),
   a_stored (false),
   a_default (false),
   a_nodefault (false),
   a_implements (NULL),
   a_def_array (false)
{
}

TPropertyDecl * TPropertyDecl::conv_TPropertyDecl ()
{
      return this;
}

TPropertyDecl * TPropertyDecl::toTPropertyDecl ()
{
      return this;
}

TEnumType::TEnumType () :
   elements (NULL)
{
}

TEnumType * TEnumType::conv_TEnumType ()
{
      return this;
}

TEnumType * TEnumType::toTEnumType ()
{
      return this;
}

TEnumSect::TEnumSect () :
   items ()
{
}

TEnumSect * TEnumSect::conv_TEnumSect ()
{
      return this;
}

TEnumSect * TEnumSect::toTEnumSect ()
{
      return this;
}

TEnumItem::TEnumItem () :
   name ("")
{
}

TEnumItem * TEnumItem::conv_TEnumItem ()
{
      return this;
}

TEnumItem * TEnumItem::toTEnumItem ()
{
      return this;
}

TArrayType::TArrayType () :
   index_list (NULL),
   elem (NULL)
{
}

TArrayType * TArrayType::conv_TArrayType ()
{
      return this;
}

TArrayType * TArrayType::toTArrayType ()
{
      return this;
}

TIndexTypeSect::TIndexTypeSect () :
   items ()
{
}

TIndexTypeSect * TIndexTypeSect::conv_TIndexTypeSect ()
{
      return this;
}

TIndexTypeSect * TIndexTypeSect::toTIndexTypeSect ()
{
      return this;
}

TIndexTypeItem::TIndexTypeItem () :
   index (NULL)
{
}

TIndexTypeItem * TIndexTypeItem::conv_TIndexTypeItem ()
{
      return this;
}

TIndexTypeItem * TIndexTypeItem::toTIndexTypeItem ()
{
      return this;
}

TRecordType::TRecordType () :
   a_packed (false),
   fields (NULL)
{
}

TRecordType * TRecordType::conv_TRecordType ()
{
      return this;
}

TRecordType * TRecordType::toTRecordType ()
{
      return this;
}

TFieldDeclGroup::TFieldDeclGroup () :
   items ()
{
}

TFieldDeclGroup * TFieldDeclGroup::conv_TFieldDeclGroup ()
{
      return this;
}

TFieldDeclGroup * TFieldDeclGroup::toTFieldDeclGroup ()
{
      return this;
}

TPointerType::TPointerType () :
   elem (NULL)
{
}

TPointerType * TPointerType::conv_TPointerType ()
{
      return this;
}

TPointerType * TPointerType::toTPointerType ()
{
      return this;
}

TSetType::TSetType () :
   elem (NULL)
{
}

TSetType * TSetType::conv_TSetType ()
{
      return this;
}

TSetType * TSetType::toTSetType ()
{
      return this;
}

TClassOfType::TClassOfType () :
   elem (NULL)
{
}

TClassOfType * TClassOfType::conv_TClassOfType ()
{
      return this;
}

TClassOfType * TClassOfType::toTClassOfType ()
{
      return this;
}

TProcType::TProcType () :
   style (TProcType_style (0)),
   param_list (NULL),
   answer (NULL),
   of_object (false),
   call_conv (TProcType_call_conv (0))
{
}

TProcType * TProcType::conv_TProcType ()
{
      return this;
}

TProcType * TProcType::toTProcType ()
{
      return this;
}

TSubrangeType::TSubrangeType () :
   low (NULL),
   high (NULL)
{
}

TSubrangeType * TSubrangeType::conv_TSubrangeType ()
{
      return this;
}

TSubrangeType * TSubrangeType::toTSubrangeType ()
{
      return this;
}

TLabelDecl::TLabelDecl () :
   name (NULL)
{
}

TLabelDecl * TLabelDecl::conv_TLabelDecl ()
{
      return this;
}

TLabelDecl * TLabelDecl::toTLabelDecl ()
{
      return this;
}

TLabelSect::TLabelSect () :
   items ()
{
}

TLabelSect * TLabelSect::conv_TLabelSect ()
{
      return this;
}

TLabelSect * TLabelSect::toTLabelSect ()
{
      return this;
}

TConstDecl::TConstDecl () :
   name (""),
   typ (NULL),
   val (NULL)
{
}

TConstDecl * TConstDecl::conv_TConstDecl ()
{
      return this;
}

TConstDecl * TConstDecl::toTConstDecl ()
{
      return this;
}

TConstSect::TConstSect () :
   items ()
{
}

TConstSect * TConstSect::conv_TConstSect ()
{
      return this;
}

TConstSect * TConstSect::toTConstSect ()
{
      return this;
}

TTypeDecl::TTypeDecl () :
   name (""),
   typ (NULL)
{
}

TTypeDecl * TTypeDecl::conv_TTypeDecl ()
{
      return this;
}

TTypeDecl * TTypeDecl::toTTypeDecl ()
{
      return this;
}

TTypeSect::TTypeSect () :
   items ()
{
}

TTypeSect * TTypeSect::conv_TTypeSect ()
{
      return this;
}

TTypeSect * TTypeSect::toTTypeSect ()
{
      return this;
}

TVarItem::TVarItem () :
   name ("")
{
}

TVarItem * TVarItem::conv_TVarItem ()
{
      return this;
}

TVarItem * TVarItem::toTVarItem ()
{
      return this;
}

TVarDecl::TVarDecl () :
   items (),
   typ (NULL),
   ini (NULL)
{
}

TVarDecl * TVarDecl::conv_TVarDecl ()
{
      return this;
}

TVarDecl * TVarDecl::toTVarDecl ()
{
      return this;
}

TVarSect::TVarSect () :
   items ()
{
}

TVarSect * TVarSect::conv_TVarSect ()
{
      return this;
}

TVarSect * TVarSect::toTVarSect ()
{
      return this;
}

TImportItem::TImportItem () :
   name (""),
   path ("")
{
}

TImportItem * TImportItem::conv_TImportItem ()
{
      return this;
}

TImportItem * TImportItem::toTImportItem ()
{
      return this;
}

TImportSect::TImportSect () :
   items ()
{
}

TImportSect * TImportSect::conv_TImportSect ()
{
      return this;
}

TImportSect * TImportSect::toTImportSect ()
{
      return this;
}

TModule::TModule ()
{
}

TModule * TModule::conv_TModule ()
{
      return this;
}

TModule * TModule::toTModule ()
{
      return this;
}

TUnitModule::TUnitModule () :
   name (""),
   intf_imports (NULL),
   intf_decl (NULL),
   impl_imports (NULL),
   impl_decl (NULL),
   init (NULL),
   finish (NULL),
   no_begin (false)
{
}

TUnitModule * TUnitModule::conv_TUnitModule ()
{
      return this;
}

TUnitModule * TUnitModule::toTUnitModule ()
{
      return this;
}

TProgramModule::TProgramModule () :
   name (""),
   impl_imports (NULL),
   impl_decl (NULL),
   init (NULL)
{
}

TProgramModule * TProgramModule::conv_TProgramModule ()
{
      return this;
}

TProgramModule * TProgramModule::toTProgramModule ()
{
      return this;
}

TLibraryModule::TLibraryModule () :
   name (""),
   impl_imports (NULL),
   impl_decl (NULL),
   init (NULL)
{
}

TLibraryModule * TLibraryModule::conv_TLibraryModule ()
{
      return this;
}

TLibraryModule * TLibraryModule::toTLibraryModule ()
{
      return this;
}

TTermExpr::TTermExpr () :
   left (NULL),
   right (NULL)
{
}

TTermExpr * TTermExpr::conv_TTermExpr ()
{
      return this;
}

TTermExpr * TTermExpr::toTTermExpr ()
{
      return this;
}

TSimpleExpr::TSimpleExpr () :
   left (NULL),
   right (NULL)
{
}

TSimpleExpr * TSimpleExpr::conv_TSimpleExpr ()
{
      return this;
}

TSimpleExpr * TSimpleExpr::toTSimpleExpr ()
{
      return this;
}

TCompleteExpr::TCompleteExpr () :
   left (NULL),
   right (NULL)
{
}

TCompleteExpr * TCompleteExpr::conv_TCompleteExpr ()
{
      return this;
}

TCompleteExpr * TCompleteExpr::toTCompleteExpr ()
{
      return this;
}

void CmmBasic::properties (PropertyIfc * prop)
{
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

void TExpr::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_string ("fce", toTExprKind (this->fce));
}

void TExpr::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
}

string TExpr::type_name ()
{
   return "TExpr";
}

void TLabelIdent::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_string ("id", this->id);
   prop->add_string ("num", this->num);
}

void TLabelIdent::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
}

string TLabelIdent::type_name ()
{
   return "TLabelIdent";
}

void TQualName::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_string ("id", this->id);
}

void TQualName::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   for (TContName * subitem = this->first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string TQualName::type_name ()
{
   return "TQualName";
}

void TContName::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_string ("id", this->id);
}

void TContName::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
}

string TContName::type_name ()
{
   return "TContName";
}

void TType::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
}

void TType::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
}

string TType::type_name ()
{
   return "TType";
}

void TAliasType::properties (PropertyIfc * prop)
{
   TType::properties (prop);
   prop->add_pointer ("alias_name", this->alias_name);
}

void TAliasType::subitems (TreeIfc * tree)
{
   TType::subitems (tree);
   if (alias_name != nullptr)
      tree->add ("alias_name", alias_name);
}

string TAliasType::type_name ()
{
   return "TAliasType";
}

void TStringType::properties (PropertyIfc * prop)
{
   TType::properties (prop);
   prop->add_pointer ("lim", this->lim);
}

void TStringType::subitems (TreeIfc * tree)
{
   TType::subitems (tree);
   if (lim != nullptr)
      tree->add ("lim", lim);
}

string TStringType::type_name ()
{
   return "TStringType";
}

void TFileType::properties (PropertyIfc * prop)
{
   TType::properties (prop);
   prop->add_pointer ("elem", this->elem);
}

void TFileType::subitems (TreeIfc * tree)
{
   TType::subitems (tree);
   if (elem != nullptr)
      tree->add ("elem", elem);
}

string TFileType::type_name ()
{
   return "TFileType";
}

void TInxItem::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_pointer ("value", this->value);
}

void TInxItem::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   if (value != nullptr)
      tree->add ("value", value);
}

string TInxItem::type_name ()
{
   return "TInxItem";
}

void TInxList::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
}

void TInxList::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   for (TInxItem * subitem = this->first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string TInxList::type_name ()
{
   return "TInxList";
}

void TArgItem::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_pointer ("value", this->value);
   prop->add_pointer ("width", this->width);
   prop->add_pointer ("digits", this->digits);
}

void TArgItem::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   if (value != nullptr)
      tree->add ("value", value);
   if (width != nullptr)
      tree->add ("width", width);
   if (digits != nullptr)
      tree->add ("digits", digits);
}

string TArgItem::type_name ()
{
   return "TArgItem";
}

void TArgSect::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
}

void TArgSect::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   for (TArgItem * subitem = this->first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string TArgSect::type_name ()
{
   return "TArgSect";
}

void TElemSect::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
}

void TElemSect::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   for (TElemItem * subitem = this->first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string TElemSect::type_name ()
{
   return "TElemSect";
}

void TElemItem::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_pointer ("low", this->low);
   prop->add_pointer ("high", this->high);
}

void TElemItem::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   if (low != nullptr)
      tree->add ("low", low);
   if (high != nullptr)
      tree->add ("high", high);
}

string TElemItem::type_name ()
{
   return "TElemItem";
}

void TStructItem::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_string ("name", this->name);
   prop->add_pointer ("value", this->value);
}

void TStructItem::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   if (value != nullptr)
      tree->add ("value", value);
}

string TStructItem::type_name ()
{
   return "TStructItem";
}

void TStructSect::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
}

void TStructSect::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   for (TStructItem * subitem = this->first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string TStructSect::type_name ()
{
   return "TStructSect";
}

void TIdentExpr::properties (PropertyIfc * prop)
{
   TExpr::properties (prop);
   prop->add_string ("name", this->name);
}

void TIdentExpr::subitems (TreeIfc * tree)
{
   TExpr::subitems (tree);
}

string TIdentExpr::type_name ()
{
   return "TIdentExpr";
}

void TIntValueExpr::properties (PropertyIfc * prop)
{
   TExpr::properties (prop);
   prop->add_string ("value", this->value);
}

void TIntValueExpr::subitems (TreeIfc * tree)
{
   TExpr::subitems (tree);
}

string TIntValueExpr::type_name ()
{
   return "TIntValueExpr";
}

void TFltValueExpr::properties (PropertyIfc * prop)
{
   TExpr::properties (prop);
   prop->add_string ("value", this->value);
}

void TFltValueExpr::subitems (TreeIfc * tree)
{
   TExpr::subitems (tree);
}

string TFltValueExpr::type_name ()
{
   return "TFltValueExpr";
}

void TStrValueExpr::properties (PropertyIfc * prop)
{
   TExpr::properties (prop);
   prop->add_string ("value", this->value);
}

void TStrValueExpr::subitems (TreeIfc * tree)
{
   TExpr::subitems (tree);
}

string TStrValueExpr::type_name ()
{
   return "TStrValueExpr";
}

void TNilExpr::properties (PropertyIfc * prop)
{
   TExpr::properties (prop);
}

void TNilExpr::subitems (TreeIfc * tree)
{
   TExpr::subitems (tree);
}

string TNilExpr::type_name ()
{
   return "TNilExpr";
}

void TStructExpr::properties (PropertyIfc * prop)
{
   TExpr::properties (prop);
   prop->add_pointer ("fields", this->fields);
   prop->add_pointer ("value", this->value);
}

void TStructExpr::subitems (TreeIfc * tree)
{
   TExpr::subitems (tree);
   if (fields != nullptr)
      tree->add ("fields", fields);
   if (value != nullptr)
      tree->add ("value", value);
   for (TExpr * subitem = this->first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string TStructExpr::type_name ()
{
   return "TStructExpr";
}

void TCtrlCharExpr::properties (PropertyIfc * prop)
{
   TExpr::properties (prop);
   prop->add_string ("value", this->value);
}

void TCtrlCharExpr::subitems (TreeIfc * tree)
{
   TExpr::subitems (tree);
}

string TCtrlCharExpr::type_name ()
{
   return "TCtrlCharExpr";
}

void TNotExpr::properties (PropertyIfc * prop)
{
   TExpr::properties (prop);
   prop->add_pointer ("param", this->param);
}

void TNotExpr::subitems (TreeIfc * tree)
{
   TExpr::subitems (tree);
   if (param != nullptr)
      tree->add ("param", param);
}

string TNotExpr::type_name ()
{
   return "TNotExpr";
}

void TPlusExpr::properties (PropertyIfc * prop)
{
   TExpr::properties (prop);
   prop->add_pointer ("param", this->param);
}

void TPlusExpr::subitems (TreeIfc * tree)
{
   TExpr::subitems (tree);
   if (param != nullptr)
      tree->add ("param", param);
}

string TPlusExpr::type_name ()
{
   return "TPlusExpr";
}

void TMinusExpr::properties (PropertyIfc * prop)
{
   TExpr::properties (prop);
   prop->add_pointer ("param", this->param);
}

void TMinusExpr::subitems (TreeIfc * tree)
{
   TExpr::subitems (tree);
   if (param != nullptr)
      tree->add ("param", param);
}

string TMinusExpr::type_name ()
{
   return "TMinusExpr";
}

void TAdrExpr::properties (PropertyIfc * prop)
{
   TExpr::properties (prop);
   prop->add_pointer ("param", this->param);
}

void TAdrExpr::subitems (TreeIfc * tree)
{
   TExpr::subitems (tree);
   if (param != nullptr)
      tree->add ("param", param);
}

string TAdrExpr::type_name ()
{
   return "TAdrExpr";
}

void TSetExpr::properties (PropertyIfc * prop)
{
   TExpr::properties (prop);
   prop->add_pointer ("list", this->list);
}

void TSetExpr::subitems (TreeIfc * tree)
{
   TExpr::subitems (tree);
   if (list != nullptr)
      tree->add ("list", list);
}

string TSetExpr::type_name ()
{
   return "TSetExpr";
}

void TSuperExpr::properties (PropertyIfc * prop)
{
   TExpr::properties (prop);
   prop->add_string ("name", this->name);
}

void TSuperExpr::subitems (TreeIfc * tree)
{
   TExpr::subitems (tree);
}

string TSuperExpr::type_name ()
{
   return "TSuperExpr";
}

void TDirectiveExpr::properties (PropertyIfc * prop)
{
   TExpr::properties (prop);
   prop->add_string ("directive", toTDirectiveExpr_directive (this->directive));
}

void TDirectiveExpr::subitems (TreeIfc * tree)
{
   TExpr::subitems (tree);
}

string TDirectiveExpr::type_name ()
{
   return "TDirectiveExpr";
}

void TStringExpr::properties (PropertyIfc * prop)
{
   TExpr::properties (prop);
   prop->add_pointer ("param", this->param);
}

void TStringExpr::subitems (TreeIfc * tree)
{
   TExpr::subitems (tree);
   if (param != nullptr)
      tree->add ("param", param);
}

string TStringExpr::type_name ()
{
   return "TStringExpr";
}

void TIndexExpr::properties (PropertyIfc * prop)
{
   TExpr::properties (prop);
   prop->add_pointer ("left", this->left);
   prop->add_pointer ("list", this->list);
}

void TIndexExpr::subitems (TreeIfc * tree)
{
   TExpr::subitems (tree);
   if (left != nullptr)
      tree->add ("left", left);
   if (list != nullptr)
      tree->add ("list", list);
}

string TIndexExpr::type_name ()
{
   return "TIndexExpr";
}

void TCallExpr::properties (PropertyIfc * prop)
{
   TExpr::properties (prop);
   prop->add_pointer ("func", this->func);
   prop->add_pointer ("list", this->list);
}

void TCallExpr::subitems (TreeIfc * tree)
{
   TExpr::subitems (tree);
   if (func != nullptr)
      tree->add ("func", func);
   if (list != nullptr)
      tree->add ("list", list);
}

string TCallExpr::type_name ()
{
   return "TCallExpr";
}

void TDerefExpr::properties (PropertyIfc * prop)
{
   TExpr::properties (prop);
   prop->add_pointer ("param", this->param);
}

void TDerefExpr::subitems (TreeIfc * tree)
{
   TExpr::subitems (tree);
   if (param != nullptr)
      tree->add ("param", param);
}

string TDerefExpr::type_name ()
{
   return "TDerefExpr";
}

void TFieldExpr::properties (PropertyIfc * prop)
{
   TExpr::properties (prop);
   prop->add_pointer ("param", this->param);
   prop->add_string ("name", this->name);
}

void TFieldExpr::subitems (TreeIfc * tree)
{
   TExpr::subitems (tree);
   if (param != nullptr)
      tree->add ("param", param);
}

string TFieldExpr::type_name ()
{
   return "TFieldExpr";
}

void TStat::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
}

void TStat::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
}

string TStat::type_name ()
{
   return "TStat";
}

void TGotoStat::properties (PropertyIfc * prop)
{
   TStat::properties (prop);
   prop->add_pointer ("goto_lab", this->goto_lab);
}

void TGotoStat::subitems (TreeIfc * tree)
{
   TStat::subitems (tree);
   if (goto_lab != nullptr)
      tree->add ("goto_lab", goto_lab);
}

string TGotoStat::type_name ()
{
   return "TGotoStat";
}

void TBlockStat::properties (PropertyIfc * prop)
{
   TStat::properties (prop);
   prop->add_pointer ("body_seq", this->body_seq);
}

void TBlockStat::subitems (TreeIfc * tree)
{
   TStat::subitems (tree);
   if (body_seq != nullptr)
      tree->add ("body_seq", body_seq);
}

string TBlockStat::type_name ()
{
   return "TBlockStat";
}

void TStatSeq::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
}

void TStatSeq::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   for (TStat * subitem = this->first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string TStatSeq::type_name ()
{
   return "TStatSeq";
}

void TIfStat::properties (PropertyIfc * prop)
{
   TStat::properties (prop);
   prop->add_pointer ("cond_expr", this->cond_expr);
   prop->add_pointer ("then_stat", this->then_stat);
   prop->add_pointer ("else_stat", this->else_stat);
}

void TIfStat::subitems (TreeIfc * tree)
{
   TStat::subitems (tree);
   if (cond_expr != nullptr)
      tree->add ("cond_expr", cond_expr);
   if (then_stat != nullptr)
      tree->add ("then_stat", then_stat);
   if (else_stat != nullptr)
      tree->add ("else_stat", else_stat);
}

string TIfStat::type_name ()
{
   return "TIfStat";
}

void TCaseStat::properties (PropertyIfc * prop)
{
   TStat::properties (prop);
   prop->add_pointer ("case_expr", this->case_expr);
   prop->add_pointer ("case_list", this->case_list);
   prop->add_pointer ("else_seq", this->else_seq);
}

void TCaseStat::subitems (TreeIfc * tree)
{
   TStat::subitems (tree);
   if (case_expr != nullptr)
      tree->add ("case_expr", case_expr);
   if (case_list != nullptr)
      tree->add ("case_list", case_list);
   if (else_seq != nullptr)
      tree->add ("else_seq", else_seq);
}

string TCaseStat::type_name ()
{
   return "TCaseStat";
}

void TCaseSect::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
}

void TCaseSect::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   for (TCaseItem * subitem = this->first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string TCaseSect::type_name ()
{
   return "TCaseSect";
}

void TCaseItem::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_pointer ("sel_list", this->sel_list);
   prop->add_pointer ("sel_stat", this->sel_stat);
}

void TCaseItem::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   if (sel_list != nullptr)
      tree->add ("sel_list", sel_list);
   if (sel_stat != nullptr)
      tree->add ("sel_stat", sel_stat);
}

string TCaseItem::type_name ()
{
   return "TCaseItem";
}

void TWhileStat::properties (PropertyIfc * prop)
{
   TStat::properties (prop);
   prop->add_pointer ("cond_expr", this->cond_expr);
   prop->add_pointer ("body_stat", this->body_stat);
}

void TWhileStat::subitems (TreeIfc * tree)
{
   TStat::subitems (tree);
   if (cond_expr != nullptr)
      tree->add ("cond_expr", cond_expr);
   if (body_stat != nullptr)
      tree->add ("body_stat", body_stat);
}

string TWhileStat::type_name ()
{
   return "TWhileStat";
}

void TRepeatStat::properties (PropertyIfc * prop)
{
   TStat::properties (prop);
   prop->add_pointer ("body_seq", this->body_seq);
   prop->add_pointer ("until_expr", this->until_expr);
}

void TRepeatStat::subitems (TreeIfc * tree)
{
   TStat::subitems (tree);
   if (body_seq != nullptr)
      tree->add ("body_seq", body_seq);
   if (until_expr != nullptr)
      tree->add ("until_expr", until_expr);
}

string TRepeatStat::type_name ()
{
   return "TRepeatStat";
}

void TForStat::properties (PropertyIfc * prop)
{
   TStat::properties (prop);
   prop->add_pointer ("var_expr", this->var_expr);
   prop->add_pointer ("from_expr", this->from_expr);
   prop->add_bool ("incr", this->incr);
   prop->add_pointer ("to_expr", this->to_expr);
   prop->add_pointer ("body_stat", this->body_stat);
}

void TForStat::subitems (TreeIfc * tree)
{
   TStat::subitems (tree);
   if (var_expr != nullptr)
      tree->add ("var_expr", var_expr);
   if (from_expr != nullptr)
      tree->add ("from_expr", from_expr);
   if (to_expr != nullptr)
      tree->add ("to_expr", to_expr);
   if (body_stat != nullptr)
      tree->add ("body_stat", body_stat);
}

string TForStat::type_name ()
{
   return "TForStat";
}

void TWithStat::properties (PropertyIfc * prop)
{
   TStat::properties (prop);
   prop->add_pointer ("with_list", this->with_list);
   prop->add_pointer ("body_stat", this->body_stat);
}

void TWithStat::subitems (TreeIfc * tree)
{
   TStat::subitems (tree);
   if (with_list != nullptr)
      tree->add ("with_list", with_list);
   if (body_stat != nullptr)
      tree->add ("body_stat", body_stat);
}

string TWithStat::type_name ()
{
   return "TWithStat";
}

void TWithSect::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
}

void TWithSect::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   for (TWithItem * subitem = this->first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string TWithSect::type_name ()
{
   return "TWithSect";
}

void TWithItem::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_pointer ("expr", this->expr);
}

void TWithItem::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   if (expr != nullptr)
      tree->add ("expr", expr);
}

string TWithItem::type_name ()
{
   return "TWithItem";
}

void TRaiseStat::properties (PropertyIfc * prop)
{
   TStat::properties (prop);
   prop->add_pointer ("raise_expr", this->raise_expr);
}

void TRaiseStat::subitems (TreeIfc * tree)
{
   TStat::subitems (tree);
   if (raise_expr != nullptr)
      tree->add ("raise_expr", raise_expr);
}

string TRaiseStat::type_name ()
{
   return "TRaiseStat";
}

void TTryStat::properties (PropertyIfc * prop)
{
   TStat::properties (prop);
   prop->add_pointer ("body_seq", this->body_seq);
   prop->add_pointer ("finally_branch", this->finally_branch);
   prop->add_pointer ("except_branch", this->except_branch);
}

void TTryStat::subitems (TreeIfc * tree)
{
   TStat::subitems (tree);
   if (body_seq != nullptr)
      tree->add ("body_seq", body_seq);
   if (finally_branch != nullptr)
      tree->add ("finally_branch", finally_branch);
   if (except_branch != nullptr)
      tree->add ("except_branch", except_branch);
}

string TTryStat::type_name ()
{
   return "TTryStat";
}

void TFinallyPart::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_pointer ("finally_seq", this->finally_seq);
}

void TFinallyPart::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   if (finally_seq != nullptr)
      tree->add ("finally_seq", finally_seq);
}

string TFinallyPart::type_name ()
{
   return "TFinallyPart";
}

void TExceptPart::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_pointer ("on_list", this->on_list);
   prop->add_pointer ("else_seq", this->else_seq);
}

void TExceptPart::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   if (on_list != nullptr)
      tree->add ("on_list", on_list);
   if (else_seq != nullptr)
      tree->add ("else_seq", else_seq);
}

string TExceptPart::type_name ()
{
   return "TExceptPart";
}

void TOnSect::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_bool ("semicolon", this->semicolon);
}

void TOnSect::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   for (TOnItem * subitem = this->first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string TOnSect::type_name ()
{
   return "TOnSect";
}

void TOnItem::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_string ("on_ident", this->on_ident);
   prop->add_pointer ("on_type", this->on_type);
   prop->add_pointer ("body_stat", this->body_stat);
}

void TOnItem::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   if (on_type != nullptr)
      tree->add ("on_type", on_type);
   if (body_stat != nullptr)
      tree->add ("body_stat", body_stat);
}

string TOnItem::type_name ()
{
   return "TOnItem";
}

void TEmptyStat::properties (PropertyIfc * prop)
{
   TStat::properties (prop);
}

void TEmptyStat::subitems (TreeIfc * tree)
{
   TStat::subitems (tree);
}

string TEmptyStat::type_name ()
{
   return "TEmptyStat";
}

void TAssignStat::properties (PropertyIfc * prop)
{
   TStat::properties (prop);
   prop->add_pointer ("left_expr", this->left_expr);
   prop->add_pointer ("right_expr", this->right_expr);
}

void TAssignStat::subitems (TreeIfc * tree)
{
   TStat::subitems (tree);
   if (left_expr != nullptr)
      tree->add ("left_expr", left_expr);
   if (right_expr != nullptr)
      tree->add ("right_expr", right_expr);
}

string TAssignStat::type_name ()
{
   return "TAssignStat";
}

void TCallStat::properties (PropertyIfc * prop)
{
   TStat::properties (prop);
   prop->add_pointer ("call_expr", this->call_expr);
}

void TCallStat::subitems (TreeIfc * tree)
{
   TStat::subitems (tree);
   if (call_expr != nullptr)
      tree->add ("call_expr", call_expr);
}

string TCallStat::type_name ()
{
   return "TCallStat";
}

void TLabeledTStat::properties (PropertyIfc * prop)
{
   TStat::properties (prop);
   prop->add_pointer ("lab", this->lab);
   prop->add_pointer ("body", this->body);
}

void TLabeledTStat::subitems (TreeIfc * tree)
{
   TStat::subitems (tree);
   if (lab != nullptr)
      tree->add ("lab", lab);
   if (body != nullptr)
      tree->add ("body", body);
}

string TLabeledTStat::type_name ()
{
   return "TLabeledTStat";
}

void TParamIdent::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_string ("name", this->name);
}

void TParamIdent::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
}

string TParamIdent::type_name ()
{
   return "TParamIdent";
}

void TParamItem::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_string ("mode", toTParamItem_mode (this->mode));
   prop->add_pointer ("typ", this->typ);
   prop->add_pointer ("ini", this->ini);
}

void TParamItem::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   if (typ != nullptr)
      tree->add ("typ", typ);
   if (ini != nullptr)
      tree->add ("ini", ini);
   for (TParamIdent * subitem = this->first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string TParamItem::type_name ()
{
   return "TParamItem";
}

void TParamSect::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
}

void TParamSect::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   for (TParamItem * subitem = this->first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string TParamSect::type_name ()
{
   return "TParamSect";
}

void TClassType::properties (PropertyIfc * prop)
{
   TType::properties (prop);
   prop->add_pointer ("parent", this->parent);
   prop->add_pointer ("ifc_list", this->ifc_list);
   prop->add_pointer ("components", this->components);
   prop->add_bool ("with_body", this->with_body);
}

void TClassType::subitems (TreeIfc * tree)
{
   TType::subitems (tree);
   if (parent != nullptr)
      tree->add ("parent", parent);
   if (ifc_list != nullptr)
      tree->add ("ifc_list", ifc_list);
   if (components != nullptr)
      tree->add ("components", components);
}

string TClassType::type_name ()
{
   return "TClassType";
}

void TInterfaceType::properties (PropertyIfc * prop)
{
   TType::properties (prop);
   prop->add_pointer ("ifc_list", this->ifc_list);
   prop->add_pointer ("components", this->components);
}

void TInterfaceType::subitems (TreeIfc * tree)
{
   TType::subitems (tree);
   if (ifc_list != nullptr)
      tree->add ("ifc_list", ifc_list);
   if (components != nullptr)
      tree->add ("components", components);
}

string TInterfaceType::type_name ()
{
   return "TInterfaceType";
}

void TInterfaceSect::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
}

void TInterfaceSect::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   for (TIntefaceItem * subitem = this->first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string TInterfaceSect::type_name ()
{
   return "TInterfaceSect";
}

void TIntefaceItem::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_pointer ("ifc", this->ifc);
}

void TIntefaceItem::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   if (ifc != nullptr)
      tree->add ("ifc", ifc);
}

string TIntefaceItem::type_name ()
{
   return "TIntefaceItem";
}

void TComponetsSect::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
}

void TComponetsSect::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   for (TComponentsItem * subitem = this->first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string TComponetsSect::type_name ()
{
   return "TComponetsSect";
}

void TComponentsItem::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_string ("acs", toTComponentsItem_acs (this->acs));
   prop->add_pointer ("members", this->members);
}

void TComponentsItem::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   if (members != nullptr)
      tree->add ("members", members);
}

string TComponentsItem::type_name ()
{
   return "TComponentsItem";
}

void TDeclGroup::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
}

void TDeclGroup::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   for (TDeclSect * subitem = this->first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string TDeclGroup::type_name ()
{
   return "TDeclGroup";
}

void TDeclSect::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
}

void TDeclSect::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
}

string TDeclSect::type_name ()
{
   return "TDeclSect";
}

void TFieldItem::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_string ("name", this->name);
}

void TFieldItem::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
}

string TFieldItem::type_name ()
{
   return "TFieldItem";
}

void TFieldDecl::properties (PropertyIfc * prop)
{
   TDeclSect::properties (prop);
   prop->add_pointer ("typ", this->typ);
}

void TFieldDecl::subitems (TreeIfc * tree)
{
   TDeclSect::subitems (tree);
   if (typ != nullptr)
      tree->add ("typ", typ);
   for (TFieldItem * subitem = this->first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string TFieldDecl::type_name ()
{
   return "TFieldDecl";
}

void TProcDecl::properties (PropertyIfc * prop)
{
   TDeclSect::properties (prop);
   prop->add_bool ("a_virtual", this->a_virtual);
   prop->add_bool ("a_dynamic", this->a_dynamic);
   prop->add_bool ("a_override", this->a_override);
   prop->add_bool ("a_abstract", this->a_abstract);
   prop->add_bool ("a_static", this->a_static);
   prop->add_string ("style", toTProcDecl_style (this->style));
   prop->add_pointer ("proc_name", this->proc_name);
   prop->add_pointer ("param_list", this->param_list);
   prop->add_pointer ("answer", this->answer);
   prop->add_bool ("a_forward", this->a_forward);
   prop->add_bool ("external_spec", this->external_spec);
   prop->add_bool ("a_inline", this->a_inline);
   prop->add_pointer ("local", this->local);
   prop->add_pointer ("body", this->body);
   prop->add_bool ("a_external", this->a_external);
   prop->add_pointer ("a_lib", this->a_lib);
}

void TProcDecl::subitems (TreeIfc * tree)
{
   TDeclSect::subitems (tree);
   if (proc_name != nullptr)
      tree->add ("proc_name", proc_name);
   if (param_list != nullptr)
      tree->add ("param_list", param_list);
   if (answer != nullptr)
      tree->add ("answer", answer);
   if (local != nullptr)
      tree->add ("local", local);
   if (body != nullptr)
      tree->add ("body", body);
   if (a_lib != nullptr)
      tree->add ("a_lib", a_lib);
}

string TProcDecl::type_name ()
{
   return "TProcDecl";
}

void TPropertyDecl::properties (PropertyIfc * prop)
{
   TDeclSect::properties (prop);
   prop->add_string ("name", this->name);
   prop->add_pointer ("param_list", this->param_list);
   prop->add_pointer ("typ", this->typ);
   prop->add_pointer ("a_read", this->a_read);
   prop->add_pointer ("a_write", this->a_write);
   prop->add_bool ("a_stored", this->a_stored);
   prop->add_bool ("a_default", this->a_default);
   prop->add_bool ("a_nodefault", this->a_nodefault);
   prop->add_pointer ("a_implements", this->a_implements);
   prop->add_bool ("a_def_array", this->a_def_array);
}

void TPropertyDecl::subitems (TreeIfc * tree)
{
   TDeclSect::subitems (tree);
   if (param_list != nullptr)
      tree->add ("param_list", param_list);
   if (typ != nullptr)
      tree->add ("typ", typ);
   if (a_read != nullptr)
      tree->add ("a_read", a_read);
   if (a_write != nullptr)
      tree->add ("a_write", a_write);
   if (a_implements != nullptr)
      tree->add ("a_implements", a_implements);
}

string TPropertyDecl::type_name ()
{
   return "TPropertyDecl";
}

void TEnumType::properties (PropertyIfc * prop)
{
   TType::properties (prop);
   prop->add_pointer ("elements", this->elements);
}

void TEnumType::subitems (TreeIfc * tree)
{
   TType::subitems (tree);
   if (elements != nullptr)
      tree->add ("elements", elements);
}

string TEnumType::type_name ()
{
   return "TEnumType";
}

void TEnumSect::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
}

void TEnumSect::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   for (TEnumItem * subitem = this->first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string TEnumSect::type_name ()
{
   return "TEnumSect";
}

void TEnumItem::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_string ("name", this->name);
}

void TEnumItem::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
}

string TEnumItem::type_name ()
{
   return "TEnumItem";
}

void TArrayType::properties (PropertyIfc * prop)
{
   TType::properties (prop);
   prop->add_pointer ("index_list", this->index_list);
   prop->add_pointer ("elem", this->elem);
}

void TArrayType::subitems (TreeIfc * tree)
{
   TType::subitems (tree);
   if (index_list != nullptr)
      tree->add ("index_list", index_list);
   if (elem != nullptr)
      tree->add ("elem", elem);
}

string TArrayType::type_name ()
{
   return "TArrayType";
}

void TIndexTypeSect::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
}

void TIndexTypeSect::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   for (TIndexTypeItem * subitem = this->first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string TIndexTypeSect::type_name ()
{
   return "TIndexTypeSect";
}

void TIndexTypeItem::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_pointer ("index", this->index);
}

void TIndexTypeItem::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   if (index != nullptr)
      tree->add ("index", index);
}

string TIndexTypeItem::type_name ()
{
   return "TIndexTypeItem";
}

void TRecordType::properties (PropertyIfc * prop)
{
   TType::properties (prop);
   prop->add_bool ("a_packed", this->a_packed);
   prop->add_pointer ("fields", this->fields);
}

void TRecordType::subitems (TreeIfc * tree)
{
   TType::subitems (tree);
   if (fields != nullptr)
      tree->add ("fields", fields);
}

string TRecordType::type_name ()
{
   return "TRecordType";
}

void TFieldDeclGroup::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
}

void TFieldDeclGroup::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   for (TFieldDecl * subitem = this->first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string TFieldDeclGroup::type_name ()
{
   return "TFieldDeclGroup";
}

void TPointerType::properties (PropertyIfc * prop)
{
   TType::properties (prop);
   prop->add_pointer ("elem", this->elem);
}

void TPointerType::subitems (TreeIfc * tree)
{
   TType::subitems (tree);
   if (elem != nullptr)
      tree->add ("elem", elem);
}

string TPointerType::type_name ()
{
   return "TPointerType";
}

void TSetType::properties (PropertyIfc * prop)
{
   TType::properties (prop);
   prop->add_pointer ("elem", this->elem);
}

void TSetType::subitems (TreeIfc * tree)
{
   TType::subitems (tree);
   if (elem != nullptr)
      tree->add ("elem", elem);
}

string TSetType::type_name ()
{
   return "TSetType";
}

void TClassOfType::properties (PropertyIfc * prop)
{
   TType::properties (prop);
   prop->add_pointer ("elem", this->elem);
}

void TClassOfType::subitems (TreeIfc * tree)
{
   TType::subitems (tree);
   if (elem != nullptr)
      tree->add ("elem", elem);
}

string TClassOfType::type_name ()
{
   return "TClassOfType";
}

void TProcType::properties (PropertyIfc * prop)
{
   TType::properties (prop);
   prop->add_string ("style", toTProcType_style (this->style));
   prop->add_pointer ("param_list", this->param_list);
   prop->add_pointer ("answer", this->answer);
   prop->add_bool ("of_object", this->of_object);
   prop->add_string ("call_conv", toTProcType_call_conv (this->call_conv));
}

void TProcType::subitems (TreeIfc * tree)
{
   TType::subitems (tree);
   if (param_list != nullptr)
      tree->add ("param_list", param_list);
   if (answer != nullptr)
      tree->add ("answer", answer);
}

string TProcType::type_name ()
{
   return "TProcType";
}

void TSubrangeType::properties (PropertyIfc * prop)
{
   TType::properties (prop);
   prop->add_pointer ("low", this->low);
   prop->add_pointer ("high", this->high);
}

void TSubrangeType::subitems (TreeIfc * tree)
{
   TType::subitems (tree);
   if (low != nullptr)
      tree->add ("low", low);
   if (high != nullptr)
      tree->add ("high", high);
}

string TSubrangeType::type_name ()
{
   return "TSubrangeType";
}

void TLabelDecl::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_pointer ("name", this->name);
}

void TLabelDecl::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   if (name != nullptr)
      tree->add ("name", name);
}

string TLabelDecl::type_name ()
{
   return "TLabelDecl";
}

void TLabelSect::properties (PropertyIfc * prop)
{
   TDeclSect::properties (prop);
}

void TLabelSect::subitems (TreeIfc * tree)
{
   TDeclSect::subitems (tree);
   for (TLabelDecl * subitem = this->first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string TLabelSect::type_name ()
{
   return "TLabelSect";
}

void TConstDecl::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_string ("name", this->name);
   prop->add_pointer ("typ", this->typ);
   prop->add_pointer ("val", this->val);
}

void TConstDecl::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   if (typ != nullptr)
      tree->add ("typ", typ);
   if (val != nullptr)
      tree->add ("val", val);
}

string TConstDecl::type_name ()
{
   return "TConstDecl";
}

void TConstSect::properties (PropertyIfc * prop)
{
   TDeclSect::properties (prop);
}

void TConstSect::subitems (TreeIfc * tree)
{
   TDeclSect::subitems (tree);
   for (TConstDecl * subitem = this->first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string TConstSect::type_name ()
{
   return "TConstSect";
}

void TTypeDecl::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_string ("name", this->name);
   prop->add_pointer ("typ", this->typ);
}

void TTypeDecl::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   if (typ != nullptr)
      tree->add ("typ", typ);
}

string TTypeDecl::type_name ()
{
   return "TTypeDecl";
}

void TTypeSect::properties (PropertyIfc * prop)
{
   TDeclSect::properties (prop);
}

void TTypeSect::subitems (TreeIfc * tree)
{
   TDeclSect::subitems (tree);
   for (TTypeDecl * subitem = this->first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string TTypeSect::type_name ()
{
   return "TTypeSect";
}

void TVarItem::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_string ("name", this->name);
}

void TVarItem::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
}

string TVarItem::type_name ()
{
   return "TVarItem";
}

void TVarDecl::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_pointer ("typ", this->typ);
   prop->add_pointer ("ini", this->ini);
}

void TVarDecl::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   if (typ != nullptr)
      tree->add ("typ", typ);
   if (ini != nullptr)
      tree->add ("ini", ini);
   for (TVarItem * subitem = this->first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string TVarDecl::type_name ()
{
   return "TVarDecl";
}

void TVarSect::properties (PropertyIfc * prop)
{
   TDeclSect::properties (prop);
}

void TVarSect::subitems (TreeIfc * tree)
{
   TDeclSect::subitems (tree);
   for (TVarDecl * subitem = this->first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string TVarSect::type_name ()
{
   return "TVarSect";
}

void TImportItem::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_string ("name", this->name);
   prop->add_string ("path", this->path);
}

void TImportItem::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
}

string TImportItem::type_name ()
{
   return "TImportItem";
}

void TImportSect::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
}

void TImportSect::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   for (TImportItem * subitem = this->first; subitem != nullptr; subitem = subitem->next)
      tree->add ("item", subitem);
}

string TImportSect::type_name ()
{
   return "TImportSect";
}

void TModule::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
}

void TModule::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
}

string TModule::type_name ()
{
   return "TModule";
}

void TUnitModule::properties (PropertyIfc * prop)
{
   TModule::properties (prop);
   prop->add_string ("name", this->name);
   prop->add_pointer ("intf_imports", this->intf_imports);
   prop->add_pointer ("intf_decl", this->intf_decl);
   prop->add_pointer ("impl_imports", this->impl_imports);
   prop->add_pointer ("impl_decl", this->impl_decl);
   prop->add_pointer ("init", this->init);
   prop->add_pointer ("finish", this->finish);
   prop->add_bool ("no_begin", this->no_begin);
}

void TUnitModule::subitems (TreeIfc * tree)
{
   TModule::subitems (tree);
   if (intf_imports != nullptr)
      tree->add ("intf_imports", intf_imports);
   if (intf_decl != nullptr)
      tree->add ("intf_decl", intf_decl);
   if (impl_imports != nullptr)
      tree->add ("impl_imports", impl_imports);
   if (impl_decl != nullptr)
      tree->add ("impl_decl", impl_decl);
   if (init != nullptr)
      tree->add ("init", init);
   if (finish != nullptr)
      tree->add ("finish", finish);
}

string TUnitModule::type_name ()
{
   return "TUnitModule";
}

void TProgramModule::properties (PropertyIfc * prop)
{
   TModule::properties (prop);
   prop->add_string ("name", this->name);
   prop->add_pointer ("impl_imports", this->impl_imports);
   prop->add_pointer ("impl_decl", this->impl_decl);
   prop->add_pointer ("init", this->init);
}

void TProgramModule::subitems (TreeIfc * tree)
{
   TModule::subitems (tree);
   if (impl_imports != nullptr)
      tree->add ("impl_imports", impl_imports);
   if (impl_decl != nullptr)
      tree->add ("impl_decl", impl_decl);
   if (init != nullptr)
      tree->add ("init", init);
}

string TProgramModule::type_name ()
{
   return "TProgramModule";
}

void TLibraryModule::properties (PropertyIfc * prop)
{
   TModule::properties (prop);
   prop->add_string ("name", this->name);
   prop->add_pointer ("impl_imports", this->impl_imports);
   prop->add_pointer ("impl_decl", this->impl_decl);
   prop->add_pointer ("init", this->init);
}

void TLibraryModule::subitems (TreeIfc * tree)
{
   TModule::subitems (tree);
   if (impl_imports != nullptr)
      tree->add ("impl_imports", impl_imports);
   if (impl_decl != nullptr)
      tree->add ("impl_decl", impl_decl);
   if (init != nullptr)
      tree->add ("init", init);
}

string TLibraryModule::type_name ()
{
   return "TLibraryModule";
}

void TTermExpr::properties (PropertyIfc * prop)
{
   TExpr::properties (prop);
   prop->add_pointer ("left", this->left);
   prop->add_pointer ("right", this->right);
}

void TTermExpr::subitems (TreeIfc * tree)
{
   TExpr::subitems (tree);
   if (left != nullptr)
      tree->add ("left", left);
   if (right != nullptr)
      tree->add ("right", right);
}

string TTermExpr::type_name ()
{
   return "TTermExpr";
}

void TSimpleExpr::properties (PropertyIfc * prop)
{
   TExpr::properties (prop);
   prop->add_pointer ("left", this->left);
   prop->add_pointer ("right", this->right);
}

void TSimpleExpr::subitems (TreeIfc * tree)
{
   TExpr::subitems (tree);
   if (left != nullptr)
      tree->add ("left", left);
   if (right != nullptr)
      tree->add ("right", right);
}

string TSimpleExpr::type_name ()
{
   return "TSimpleExpr";
}

void TCompleteExpr::properties (PropertyIfc * prop)
{
   TExpr::properties (prop);
   prop->add_pointer ("left", this->left);
   prop->add_pointer ("right", this->right);
}

void TCompleteExpr::subitems (TreeIfc * tree)
{
   TExpr::subitems (tree);
   if (left != nullptr)
      tree->add ("left", left);
   if (right != nullptr)
      tree->add ("right", right);
}

string TCompleteExpr::type_name ()
{
   return "TCompleteExpr";
}

/* PropertyIfc */

PropertyIfc::PropertyIfc ()
{ }

/* TreeIfc */

TreeIfc::TreeIfc ()
{ }

void TExpr::insertBefore (TExpr * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void TExpr::insertAfter (TExpr * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void TExpr::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void TQualName::syncItems ()
{
   items.clear ();
   for (TContName * p = first; p != nullptr; p = p->next) items.add (p);
}

void TQualName::link_item (TContName * item, TContName * bef, TContName * aft)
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

void TQualName::insertFirst (TContName * item)
{
   link_item (item, nullptr, first);
}

void TQualName::add (TContName * item)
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

void TQualName::removeItem (TContName * item)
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

void TQualName::removeAll ()
{
   TContName * p = first;
   while (p != nullptr)
   {
      TContName * t = p;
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

void TContName::insertBefore (TContName * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void TContName::insertAfter (TContName * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void TContName::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void TInxItem::insertBefore (TInxItem * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void TInxItem::insertAfter (TInxItem * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void TInxItem::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void TInxList::syncItems ()
{
   items.clear ();
   for (TInxItem * p = first; p != nullptr; p = p->next) items.add (p);
}

void TInxList::link_item (TInxItem * item, TInxItem * bef, TInxItem * aft)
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

void TInxList::insertFirst (TInxItem * item)
{
   link_item (item, nullptr, first);
}

void TInxList::add (TInxItem * item)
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

void TInxList::removeItem (TInxItem * item)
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

void TInxList::removeAll ()
{
   TInxItem * p = first;
   while (p != nullptr)
   {
      TInxItem * t = p;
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

void TArgItem::insertBefore (TArgItem * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void TArgItem::insertAfter (TArgItem * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void TArgItem::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void TArgSect::syncItems ()
{
   items.clear ();
   for (TArgItem * p = first; p != nullptr; p = p->next) items.add (p);
}

void TArgSect::link_item (TArgItem * item, TArgItem * bef, TArgItem * aft)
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

void TArgSect::insertFirst (TArgItem * item)
{
   link_item (item, nullptr, first);
}

void TArgSect::add (TArgItem * item)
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

void TArgSect::removeItem (TArgItem * item)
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

void TArgSect::removeAll ()
{
   TArgItem * p = first;
   while (p != nullptr)
   {
      TArgItem * t = p;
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

void TElemSect::syncItems ()
{
   items.clear ();
   for (TElemItem * p = first; p != nullptr; p = p->next) items.add (p);
}

void TElemSect::link_item (TElemItem * item, TElemItem * bef, TElemItem * aft)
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

void TElemSect::insertFirst (TElemItem * item)
{
   link_item (item, nullptr, first);
}

void TElemSect::add (TElemItem * item)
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

void TElemSect::removeItem (TElemItem * item)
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

void TElemSect::removeAll ()
{
   TElemItem * p = first;
   while (p != nullptr)
   {
      TElemItem * t = p;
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

void TElemItem::insertBefore (TElemItem * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void TElemItem::insertAfter (TElemItem * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void TElemItem::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void TStructItem::insertBefore (TStructItem * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void TStructItem::insertAfter (TStructItem * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void TStructItem::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void TStructSect::syncItems ()
{
   items.clear ();
   for (TStructItem * p = first; p != nullptr; p = p->next) items.add (p);
}

void TStructSect::link_item (TStructItem * item, TStructItem * bef, TStructItem * aft)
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

void TStructSect::insertFirst (TStructItem * item)
{
   link_item (item, nullptr, first);
}

void TStructSect::add (TStructItem * item)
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

void TStructSect::removeItem (TStructItem * item)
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

void TStructSect::removeAll ()
{
   TStructItem * p = first;
   while (p != nullptr)
   {
      TStructItem * t = p;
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

void TStructExpr::syncItems ()
{
   items.clear ();
   for (TExpr * p = first; p != nullptr; p = p->next) items.add (p);
}

void TStructExpr::link_item (TExpr * item, TExpr * bef, TExpr * aft)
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

void TStructExpr::insertFirst (TExpr * item)
{
   link_item (item, nullptr, first);
}

void TStructExpr::add (TExpr * item)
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

void TStructExpr::removeItem (TExpr * item)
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

void TStructExpr::removeAll ()
{
   TExpr * p = first;
   while (p != nullptr)
   {
      TExpr * t = p;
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

void TStat::insertBefore (TStat * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void TStat::insertAfter (TStat * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void TStat::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void TStatSeq::syncItems ()
{
   items.clear ();
   for (TStat * p = first; p != nullptr; p = p->next) items.add (p);
}

void TStatSeq::link_item (TStat * item, TStat * bef, TStat * aft)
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

void TStatSeq::insertFirst (TStat * item)
{
   link_item (item, nullptr, first);
}

void TStatSeq::add (TStat * item)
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

void TStatSeq::removeItem (TStat * item)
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

void TStatSeq::removeAll ()
{
   TStat * p = first;
   while (p != nullptr)
   {
      TStat * t = p;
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

void TCaseSect::syncItems ()
{
   items.clear ();
   for (TCaseItem * p = first; p != nullptr; p = p->next) items.add (p);
}

void TCaseSect::link_item (TCaseItem * item, TCaseItem * bef, TCaseItem * aft)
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

void TCaseSect::insertFirst (TCaseItem * item)
{
   link_item (item, nullptr, first);
}

void TCaseSect::add (TCaseItem * item)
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

void TCaseSect::removeItem (TCaseItem * item)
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

void TCaseSect::removeAll ()
{
   TCaseItem * p = first;
   while (p != nullptr)
   {
      TCaseItem * t = p;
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

void TCaseItem::insertBefore (TCaseItem * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void TCaseItem::insertAfter (TCaseItem * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void TCaseItem::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void TWithSect::syncItems ()
{
   items.clear ();
   for (TWithItem * p = first; p != nullptr; p = p->next) items.add (p);
}

void TWithSect::link_item (TWithItem * item, TWithItem * bef, TWithItem * aft)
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

void TWithSect::insertFirst (TWithItem * item)
{
   link_item (item, nullptr, first);
}

void TWithSect::add (TWithItem * item)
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

void TWithSect::removeItem (TWithItem * item)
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

void TWithSect::removeAll ()
{
   TWithItem * p = first;
   while (p != nullptr)
   {
      TWithItem * t = p;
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

void TWithItem::insertBefore (TWithItem * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void TWithItem::insertAfter (TWithItem * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void TWithItem::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void TOnSect::syncItems ()
{
   items.clear ();
   for (TOnItem * p = first; p != nullptr; p = p->next) items.add (p);
}

void TOnSect::link_item (TOnItem * item, TOnItem * bef, TOnItem * aft)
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

void TOnSect::insertFirst (TOnItem * item)
{
   link_item (item, nullptr, first);
}

void TOnSect::add (TOnItem * item)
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

void TOnSect::removeItem (TOnItem * item)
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

void TOnSect::removeAll ()
{
   TOnItem * p = first;
   while (p != nullptr)
   {
      TOnItem * t = p;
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

void TOnItem::insertBefore (TOnItem * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void TOnItem::insertAfter (TOnItem * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void TOnItem::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void TParamIdent::insertBefore (TParamIdent * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void TParamIdent::insertAfter (TParamIdent * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void TParamIdent::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void TParamItem::syncItems ()
{
   items.clear ();
   for (TParamIdent * p = first; p != nullptr; p = p->next) items.add (p);
}

void TParamItem::link_item (TParamIdent * item, TParamIdent * bef, TParamIdent * aft)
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

void TParamItem::insertFirst (TParamIdent * item)
{
   link_item (item, nullptr, first);
}

void TParamItem::add (TParamIdent * item)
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

void TParamItem::removeItem (TParamIdent * item)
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

void TParamItem::removeAll ()
{
   TParamIdent * p = first;
   while (p != nullptr)
   {
      TParamIdent * t = p;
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

void TParamItem::insertBefore (TParamItem * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void TParamItem::insertAfter (TParamItem * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void TParamItem::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void TParamSect::syncItems ()
{
   items.clear ();
   for (TParamItem * p = first; p != nullptr; p = p->next) items.add (p);
}

void TParamSect::link_item (TParamItem * item, TParamItem * bef, TParamItem * aft)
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

void TParamSect::insertFirst (TParamItem * item)
{
   link_item (item, nullptr, first);
}

void TParamSect::add (TParamItem * item)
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

void TParamSect::removeItem (TParamItem * item)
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

void TParamSect::removeAll ()
{
   TParamItem * p = first;
   while (p != nullptr)
   {
      TParamItem * t = p;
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

void TInterfaceSect::syncItems ()
{
   items.clear ();
   for (TIntefaceItem * p = first; p != nullptr; p = p->next) items.add (p);
}

void TInterfaceSect::link_item (TIntefaceItem * item, TIntefaceItem * bef, TIntefaceItem * aft)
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

void TInterfaceSect::insertFirst (TIntefaceItem * item)
{
   link_item (item, nullptr, first);
}

void TInterfaceSect::add (TIntefaceItem * item)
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

void TInterfaceSect::removeItem (TIntefaceItem * item)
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

void TInterfaceSect::removeAll ()
{
   TIntefaceItem * p = first;
   while (p != nullptr)
   {
      TIntefaceItem * t = p;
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

void TIntefaceItem::insertBefore (TIntefaceItem * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void TIntefaceItem::insertAfter (TIntefaceItem * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void TIntefaceItem::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void TComponetsSect::syncItems ()
{
   items.clear ();
   for (TComponentsItem * p = first; p != nullptr; p = p->next) items.add (p);
}

void TComponetsSect::link_item (TComponentsItem * item, TComponentsItem * bef, TComponentsItem * aft)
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

void TComponetsSect::insertFirst (TComponentsItem * item)
{
   link_item (item, nullptr, first);
}

void TComponetsSect::add (TComponentsItem * item)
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

void TComponetsSect::removeItem (TComponentsItem * item)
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

void TComponetsSect::removeAll ()
{
   TComponentsItem * p = first;
   while (p != nullptr)
   {
      TComponentsItem * t = p;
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

void TComponentsItem::insertBefore (TComponentsItem * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void TComponentsItem::insertAfter (TComponentsItem * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void TComponentsItem::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void TDeclGroup::syncItems ()
{
   items.clear ();
   for (TDeclSect * p = first; p != nullptr; p = p->next) items.add (p);
}

void TDeclGroup::link_item (TDeclSect * item, TDeclSect * bef, TDeclSect * aft)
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

void TDeclGroup::insertFirst (TDeclSect * item)
{
   link_item (item, nullptr, first);
}

void TDeclGroup::add (TDeclSect * item)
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

void TDeclGroup::removeItem (TDeclSect * item)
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

void TDeclGroup::removeAll ()
{
   TDeclSect * p = first;
   while (p != nullptr)
   {
      TDeclSect * t = p;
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

void TDeclSect::insertBefore (TDeclSect * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void TDeclSect::insertAfter (TDeclSect * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void TDeclSect::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void TFieldItem::insertBefore (TFieldItem * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void TFieldItem::insertAfter (TFieldItem * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void TFieldItem::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void TFieldDecl::syncItems ()
{
   items.clear ();
   for (TFieldItem * p = first; p != nullptr; p = p->next) items.add (p);
}

void TFieldDecl::link_item (TFieldItem * item, TFieldItem * bef, TFieldItem * aft)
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

void TFieldDecl::insertFirst (TFieldItem * item)
{
   link_item (item, nullptr, first);
}

void TFieldDecl::add (TFieldItem * item)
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

void TFieldDecl::removeItem (TFieldItem * item)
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

void TFieldDecl::removeAll ()
{
   TFieldItem * p = first;
   while (p != nullptr)
   {
      TFieldItem * t = p;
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

void TFieldDecl::insertBefore (TFieldDecl * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void TFieldDecl::insertAfter (TFieldDecl * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void TFieldDecl::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void TEnumSect::syncItems ()
{
   items.clear ();
   for (TEnumItem * p = first; p != nullptr; p = p->next) items.add (p);
}

void TEnumSect::link_item (TEnumItem * item, TEnumItem * bef, TEnumItem * aft)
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

void TEnumSect::insertFirst (TEnumItem * item)
{
   link_item (item, nullptr, first);
}

void TEnumSect::add (TEnumItem * item)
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

void TEnumSect::removeItem (TEnumItem * item)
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

void TEnumSect::removeAll ()
{
   TEnumItem * p = first;
   while (p != nullptr)
   {
      TEnumItem * t = p;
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

void TEnumItem::insertBefore (TEnumItem * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void TEnumItem::insertAfter (TEnumItem * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void TEnumItem::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void TIndexTypeSect::syncItems ()
{
   items.clear ();
   for (TIndexTypeItem * p = first; p != nullptr; p = p->next) items.add (p);
}

void TIndexTypeSect::link_item (TIndexTypeItem * item, TIndexTypeItem * bef, TIndexTypeItem * aft)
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

void TIndexTypeSect::insertFirst (TIndexTypeItem * item)
{
   link_item (item, nullptr, first);
}

void TIndexTypeSect::add (TIndexTypeItem * item)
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

void TIndexTypeSect::removeItem (TIndexTypeItem * item)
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

void TIndexTypeSect::removeAll ()
{
   TIndexTypeItem * p = first;
   while (p != nullptr)
   {
      TIndexTypeItem * t = p;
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

void TIndexTypeItem::insertBefore (TIndexTypeItem * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void TIndexTypeItem::insertAfter (TIndexTypeItem * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void TIndexTypeItem::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void TFieldDeclGroup::syncItems ()
{
   items.clear ();
   for (TFieldDecl * p = first; p != nullptr; p = p->next) items.add (p);
}

void TFieldDeclGroup::link_item (TFieldDecl * item, TFieldDecl * bef, TFieldDecl * aft)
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

void TFieldDeclGroup::insertFirst (TFieldDecl * item)
{
   link_item (item, nullptr, first);
}

void TFieldDeclGroup::add (TFieldDecl * item)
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

void TFieldDeclGroup::removeItem (TFieldDecl * item)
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

void TFieldDeclGroup::removeAll ()
{
   TFieldDecl * p = first;
   while (p != nullptr)
   {
      TFieldDecl * t = p;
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

void TLabelDecl::insertBefore (TLabelDecl * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void TLabelDecl::insertAfter (TLabelDecl * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void TLabelDecl::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void TLabelSect::syncItems ()
{
   items.clear ();
   for (TLabelDecl * p = first; p != nullptr; p = p->next) items.add (p);
}

void TLabelSect::link_item (TLabelDecl * item, TLabelDecl * bef, TLabelDecl * aft)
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

void TLabelSect::insertFirst (TLabelDecl * item)
{
   link_item (item, nullptr, first);
}

void TLabelSect::add (TLabelDecl * item)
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

void TLabelSect::removeItem (TLabelDecl * item)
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

void TLabelSect::removeAll ()
{
   TLabelDecl * p = first;
   while (p != nullptr)
   {
      TLabelDecl * t = p;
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

void TConstDecl::insertBefore (TConstDecl * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void TConstDecl::insertAfter (TConstDecl * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void TConstDecl::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void TConstSect::syncItems ()
{
   items.clear ();
   for (TConstDecl * p = first; p != nullptr; p = p->next) items.add (p);
}

void TConstSect::link_item (TConstDecl * item, TConstDecl * bef, TConstDecl * aft)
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

void TConstSect::insertFirst (TConstDecl * item)
{
   link_item (item, nullptr, first);
}

void TConstSect::add (TConstDecl * item)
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

void TConstSect::removeItem (TConstDecl * item)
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

void TConstSect::removeAll ()
{
   TConstDecl * p = first;
   while (p != nullptr)
   {
      TConstDecl * t = p;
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

void TTypeDecl::insertBefore (TTypeDecl * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void TTypeDecl::insertAfter (TTypeDecl * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void TTypeDecl::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void TTypeSect::syncItems ()
{
   items.clear ();
   for (TTypeDecl * p = first; p != nullptr; p = p->next) items.add (p);
}

void TTypeSect::link_item (TTypeDecl * item, TTypeDecl * bef, TTypeDecl * aft)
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

void TTypeSect::insertFirst (TTypeDecl * item)
{
   link_item (item, nullptr, first);
}

void TTypeSect::add (TTypeDecl * item)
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

void TTypeSect::removeItem (TTypeDecl * item)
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

void TTypeSect::removeAll ()
{
   TTypeDecl * p = first;
   while (p != nullptr)
   {
      TTypeDecl * t = p;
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

void TVarItem::insertBefore (TVarItem * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void TVarItem::insertAfter (TVarItem * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void TVarItem::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void TVarDecl::syncItems ()
{
   items.clear ();
   for (TVarItem * p = first; p != nullptr; p = p->next) items.add (p);
}

void TVarDecl::link_item (TVarItem * item, TVarItem * bef, TVarItem * aft)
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

void TVarDecl::insertFirst (TVarItem * item)
{
   link_item (item, nullptr, first);
}

void TVarDecl::add (TVarItem * item)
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

void TVarDecl::removeItem (TVarItem * item)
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

void TVarDecl::removeAll ()
{
   TVarItem * p = first;
   while (p != nullptr)
   {
      TVarItem * t = p;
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

void TVarDecl::insertBefore (TVarDecl * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void TVarDecl::insertAfter (TVarDecl * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void TVarDecl::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void TVarSect::syncItems ()
{
   items.clear ();
   for (TVarDecl * p = first; p != nullptr; p = p->next) items.add (p);
}

void TVarSect::link_item (TVarDecl * item, TVarDecl * bef, TVarDecl * aft)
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

void TVarSect::insertFirst (TVarDecl * item)
{
   link_item (item, nullptr, first);
}

void TVarSect::add (TVarDecl * item)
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

void TVarSect::removeItem (TVarDecl * item)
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

void TVarSect::removeAll ()
{
   TVarDecl * p = first;
   while (p != nullptr)
   {
      TVarDecl * t = p;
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

void TImportItem::insertBefore (TImportItem * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void TImportItem::insertAfter (TImportItem * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void TImportItem::remove ()
{
   if (up != nullptr) up->removeItem (this);
}

void TImportSect::syncItems ()
{
   items.clear ();
   for (TImportItem * p = first; p != nullptr; p = p->next) items.add (p);
}

void TImportSect::link_item (TImportItem * item, TImportItem * bef, TImportItem * aft)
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

void TImportSect::insertFirst (TImportItem * item)
{
   link_item (item, nullptr, first);
}

void TImportSect::add (TImportItem * item)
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

void TImportSect::removeItem (TImportItem * item)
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

void TImportSect::removeAll ()
{
   TImportItem * p = first;
   while (p != nullptr)
   {
      TImportItem * t = p;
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

CLOSE_NAMESPACE
