#ifndef CMM_DATA_HPP
#define CMM_DATA_HPP

#include <string>
#include <vector>
using std::string;
using std::vector;
#include "cmm_decl.h"

OPEN_NAMESPACE

class CmmBasic;
class CmmItem;
class CmmItemSect;
class CmmType;
class CmmDecl;
class CmmScope;
class CmmClass;
class CmmSimpleDecl;
class CmmDeclarator;
class CmmFunctionDeclarator;
class CmmStat;
class CmmWithStat;
class CmmExpr;
class CmmName;
class CmmTemplateInstance;
class CmmPostfixExpr;
class CmmCallExpr;
class CmmAccessExpr;
class CmmUnaryExpr;
class CmmBinaryExpr;
class CmmArtificialStat;
class CmmWordStat;
class CmmTextStat;
class CmmEolStat;
class CmmIndentStat;
class CmmUnindentStat;
class CmmNewLineStat;
class CmmEmplyLineStat;
class CmmDestroyStat;
class CmmReturnCleanStat;
class CmmTempInitStat;
class CmmAssignmentExpr;
class CmmTemplateParam;
class CmmSimpleName;
class CmmGlobalName;
class CmmDestructorName;
class CmmCompoundName;
class CmmTemplateName;
class CmmIntValue;
class CmmRealValue;
class CmmCharValue;
class CmmStringValue;
class CmmStringCont;
class CmmStringItem;
class CmmThisExpr;
class CmmLambdaExpr;
class CmmLambdaCaptures;
class CmmLambdaCapture;
class CmmSubexprExpr;
class CmmModernCastExpr;
class CmmTypeidExpr;
class CmmIndexExpr;
class CmmGroupExpr;
class CmmFieldExpr;
class CmmPtrFieldExpr;
class CmmPostIncExpr;
class CmmPostDecExpr;
class CmmIncExpr;
class CmmDecExpr;
class CmmDerefExpr;
class CmmAddrExpr;
class CmmPlusExpr;
class CmmMinusExpr;
class CmmBitNotExpr;
class CmmLogNotExpr;
class CmmSizeofExpr;
class CmmNoexceptExpr;
class CmmNewExpr;
class CmmNewTypeId;
class CmmNewArrayLimit;
class CmmDeleteExpr;
class CmmEmptyStat;
class CmmCompoundStat;
class CmmIfStat;
class CmmWhileStat;
class CmmDoStat;
class CmmForStat;
class CmmSwitchStat;
class CmmCaseStat;
class CmmDefaultStat;
class CmmBreakStat;
class CmmContinueStat;
class CmmReturnStat;
class CmmGotoStat;
class CmmSimpleStat;
class CmmLabelStat;
class CmmDeclSpec;
class CmmConstSpecifier;
class CmmVolatileSpecifier;
class CmmSimpleType;
class CmmTypename;
class CmmPointerDeclarator;
class CmmReferenceDeclarator;
class CmmCvSpecifier;
class CmmBasicDeclarator;
class CmmEmptyDeclarator;
class CmmNestedDeclarator;
class CmmArrayDeclarator;
class CmmConstructorDeclarator;
class CmmPtrSpecifier;
class CmmPtrSpecifierSect;
class CmmDotsParam;
class CmmTypeid;
class CmmInitializer;
class CmmInitItem;
class CmmInitDesignated;
class CmmInitSimple;
class CmmInitList;
class CmmAttr;
class CmmAttrGroup;
class CmmAttrSect;
class CmmConstructorDecl;
class CmmNamespace;
class CmmUsing;
class CmmExtern;
class CmmTypedef;
class CmmFriend;
class CmmEnum;
class CmmEnumSect;
class CmmEnumItem;
class CmmMemberVisibility;
class CmmBaseSect;
class CmmBaseItem;
class CmmCtorInitializer;
class CmmMemberInitializer;
class CmmConvSpec;
class CmmSpecialFuction;
class CmmTemplate;
class CmmTemplateParamSect;
class CmmTemplateTypeParam;
class CmmTemplateNormalParam;
class CmmTemplateArgSect;
class CmmTemplateArg;
class CmmTryStat;
class CmmHandlerSect;
class CmmHandlerItem;
class CmmThrowExpr;
class CmmExceptionSect;
class CmmExceptionItem;
class CmmCastExpr;
class CmmCommaExpr;

class PropertyIfc;
class TreeIfc;

typedef int CmmSymbol;

enum CmmBasic_kind
{
   basicKind,
   itemKind,
   typeKind,
   declKind,
   scopeKind,
   classDecl,
   simpleDecl,
   constructorDecl,
   templateInstance,
   namespaceDecl,
   enumDecl,
   usingDecl,
   externDecl,
   typedefDecl,
   friendDecl,
   enumItem,
   templateDecl,
   declaratorKind,
   functionDeclarator,
   pointerDeclarator,
   referenceDeclarator,
   basicDeclarator,
   emptyDeclarator,
   nestedDeclarator,
   arrayDeclarator,
   constructorDeclarator,
   exprKind,
   nameExpr,
   simpleName,
   globalName,
   destructorName,
   compoundName,
   templateName,
   specialName,
   postfixExpr,
   callExpr,
   accessExpr,
   fieldExpr,
   ptrFieldExpr,
   indexExpr,
   groupExpr,
   postIncExpr,
   postDecExpr,
   unaryExpr,
   incExpr,
   decExpr,
   derefExpr,
   addrExpr,
   plusExpr,
   minusExpr,
   bitNotExpr,
   logNotExpr,
   sizeofExpr,
   noexceptExpr,
   newExpr,
   deleteExpr,
   throwExpr,
   binaryExpr,
   dotMemberExpr,
   arrowMemberExpr,
   mulExpr,
   divExpr,
   modExpr,
   addExpr,
   subExpr,
   shlExpr,
   shrExpr,
   ltExpr,
   gtExpr,
   leExpr,
   geExpr,
   eqExpr,
   neExpr,
   bitAndExpr,
   bitXorExpr,
   bitOrExpr,
   logAndExpr,
   logOrExpr,
   assignmentExpr,
   assignExpr,
   addAssignExpr,
   subAssignExpr,
   mulAssignExpr,
   divAssignExpr,
   modAssignExpr,
   shlAssignExpr,
   shrAssignExpr,
   andAssignExpr,
   xorAssignExpr,
   orAssignExpr,
   condExpr,
   commaExpr,
   intValue,
   realValue,
   charValue,
   stringValue,
   thisExpr,
   lambdaExpr,
   subexprExpr,
   modernCastExpr,
   typeidExpr,
   declSpec,
   constSpec,
   volatileSpec,
   simpleType,
   typeName,
   castExpr,
   statKind,
   withStat,
   artificialStat_Kind,
   wordStat,
   textStat,
   eolStat,
   indentStat,
   unindentStat,
   newLineStat,
   emptyLineStat,
   destroyStat,
   returnCleanStat,
   tempInitStat,
   emptyStat,
   compoundStat,
   ifStat,
   whileStat,
   doStat,
   forStat,
   switchStat,
   caseStat,
   defaultStat,
   breakStat,
   continueStat,
   returnStat,
   gotoStat,
   simpleStat,
   labelStat,
   tryStat,
   dotsParam,
   visibilityKind,
   itemSect,
   templateParam,
   templateTypeParam,
   templateNormalParam,
   stringCont,
   stringItem,
   lambdaCaptures,
   lambdaCapture,
   newTypeId,
   newArrayLimit,
   cvSpecifier,
   ptrSpecifier,
   ptrSpecifierSect,
   typeid_Kind,
   initializerKind,
   initItem_Kind,
   initDesignated,
   initSimple,
   initList,
   attrKind,
   attrGroup,
   attrSect,
   enumSect,
   baseSect,
   baseItem,
   ctorInitializer,
   memberInitializer,
   convSpec,
   templateParamSect,
   templateArgSect,
   templateArg,
   handlerSect,
   handlerItem,
   exceptionSect,
   exceptionItem
};

string toBasic_kind (CmmBasic_kind value);
const CmmBasic_kind CmmBasic_min_tag = basicKind;
const CmmBasic_kind CmmBasic_max_tag = exceptionItem;
const CmmBasic_kind CmmItem_min_tag = itemKind;
const CmmBasic_kind CmmItem_max_tag = visibilityKind;
const CmmBasic_kind CmmType_min_tag = typeKind;
const CmmBasic_kind CmmType_max_tag = castExpr;
const CmmBasic_kind CmmDecl_min_tag = declKind;
const CmmBasic_kind CmmDecl_max_tag = templateDecl;
const CmmBasic_kind CmmScope_min_tag = scopeKind;
const CmmBasic_kind CmmScope_max_tag = enumDecl;
const CmmBasic_kind CmmSimpleDecl_min_tag = simpleDecl;
const CmmBasic_kind CmmSimpleDecl_max_tag = constructorDecl;
const CmmBasic_kind CmmDeclarator_min_tag = declaratorKind;
const CmmBasic_kind CmmDeclarator_max_tag = constructorDeclarator;
const CmmBasic_kind CmmStat_min_tag = statKind;
const CmmBasic_kind CmmStat_max_tag = tryStat;
const CmmBasic_kind CmmExpr_min_tag = exprKind;
const CmmBasic_kind CmmExpr_max_tag = castExpr;
const CmmBasic_kind CmmName_min_tag = nameExpr;
const CmmBasic_kind CmmName_max_tag = specialName;
const CmmBasic_kind CmmPostfixExpr_min_tag = postfixExpr;
const CmmBasic_kind CmmPostfixExpr_max_tag = postDecExpr;
const CmmBasic_kind CmmAccessExpr_min_tag = accessExpr;
const CmmBasic_kind CmmAccessExpr_max_tag = ptrFieldExpr;
const CmmBasic_kind CmmUnaryExpr_min_tag = unaryExpr;
const CmmBasic_kind CmmUnaryExpr_max_tag = throwExpr;
const CmmBasic_kind CmmBinaryExpr_min_tag = binaryExpr;
const CmmBasic_kind CmmBinaryExpr_max_tag = commaExpr;
const CmmBasic_kind CmmArtificialStat_min_tag = artificialStat_Kind;
const CmmBasic_kind CmmArtificialStat_max_tag = tempInitStat;
const CmmBasic_kind CmmAssignmentExpr_min_tag = assignmentExpr;
const CmmBasic_kind CmmAssignmentExpr_max_tag = condExpr;
const CmmBasic_kind CmmTemplateParam_min_tag = templateParam;
const CmmBasic_kind CmmTemplateParam_max_tag = templateNormalParam;
const CmmBasic_kind CmmInitItem_min_tag = initItem_Kind;
const CmmBasic_kind CmmInitItem_max_tag = initList;

enum CmmClass_style
{
   classStyle,
   structStyle,
   unionStyle
};

string toClass_style (CmmClass_style value);

enum CmmModernCastExpr_cast_kind
{
   dynamicCast,
   staticCast,
   constCast,
   reinterpreterCast
};

string toModernCastExpr_cast_kind (CmmModernCastExpr_cast_kind value);

enum CmmMemberVisibility_access
{
   privateAccess,
   protectedAccess,
   publicAccess
};

string toMemberVisibility_access (CmmMemberVisibility_access value);

enum CmmBaseItem_access
{
   privateBase,
   protectedBase,
   publicBase,
   unknownBase
};

string toBaseItem_access (CmmBaseItem_access value);

class CmmBasic
{
public:
   CmmBasic_kind kind;
   int src_file;
   int src_line;
   int src_col;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmBasic ();
   virtual CmmItem * conv_CmmItem ();
   virtual CmmItem * toItem ();
   virtual CmmItemSect * conv_CmmItemSect ();
   virtual CmmItemSect * toItemSect ();
   virtual CmmType * conv_CmmType ();
   virtual CmmType * toType ();
   virtual CmmDecl * conv_CmmDecl ();
   virtual CmmDecl * toDecl ();
   virtual CmmScope * conv_CmmScope ();
   virtual CmmScope * toScope ();
   virtual CmmClass * conv_CmmClass ();
   virtual CmmClass * toClass ();
   virtual CmmSimpleDecl * conv_CmmSimpleDecl ();
   virtual CmmSimpleDecl * toSimpleDecl ();
   virtual CmmDeclarator * conv_CmmDeclarator ();
   virtual CmmDeclarator * toDeclarator ();
   virtual CmmFunctionDeclarator * conv_CmmFunctionDeclarator ();
   virtual CmmFunctionDeclarator * toFunctionDeclarator ();
   virtual CmmStat * conv_CmmStat ();
   virtual CmmStat * toStat ();
   virtual CmmWithStat * conv_CmmWithStat ();
   virtual CmmWithStat * toWithStat ();
   virtual CmmExpr * conv_CmmExpr ();
   virtual CmmExpr * toExpr ();
   virtual CmmName * conv_CmmName ();
   virtual CmmName * toName ();
   virtual CmmTemplateInstance * conv_CmmTemplateInstance ();
   virtual CmmTemplateInstance * toTemplateInstance ();
   virtual CmmPostfixExpr * conv_CmmPostfixExpr ();
   virtual CmmPostfixExpr * toPostfixExpr ();
   virtual CmmCallExpr * conv_CmmCallExpr ();
   virtual CmmCallExpr * toCallExpr ();
   virtual CmmAccessExpr * conv_CmmAccessExpr ();
   virtual CmmAccessExpr * toAccessExpr ();
   virtual CmmUnaryExpr * conv_CmmUnaryExpr ();
   virtual CmmUnaryExpr * toUnaryExpr ();
   virtual CmmBinaryExpr * conv_CmmBinaryExpr ();
   virtual CmmBinaryExpr * toBinaryExpr ();
   virtual CmmArtificialStat * conv_CmmArtificialStat ();
   virtual CmmArtificialStat * toArtificialStat ();
   virtual CmmWordStat * conv_CmmWordStat ();
   virtual CmmWordStat * toWordStat ();
   virtual CmmTextStat * conv_CmmTextStat ();
   virtual CmmTextStat * toTextStat ();
   virtual CmmEolStat * conv_CmmEolStat ();
   virtual CmmEolStat * toEolStat ();
   virtual CmmIndentStat * conv_CmmIndentStat ();
   virtual CmmIndentStat * toIndentStat ();
   virtual CmmUnindentStat * conv_CmmUnindentStat ();
   virtual CmmUnindentStat * toUnindentStat ();
   virtual CmmNewLineStat * conv_CmmNewLineStat ();
   virtual CmmNewLineStat * toNewLineStat ();
   virtual CmmEmplyLineStat * conv_CmmEmplyLineStat ();
   virtual CmmEmplyLineStat * toEmplyLineStat ();
   virtual CmmDestroyStat * conv_CmmDestroyStat ();
   virtual CmmDestroyStat * toDestroyStat ();
   virtual CmmReturnCleanStat * conv_CmmReturnCleanStat ();
   virtual CmmReturnCleanStat * toReturnCleanStat ();
   virtual CmmTempInitStat * conv_CmmTempInitStat ();
   virtual CmmTempInitStat * toTempInitStat ();
   virtual CmmAssignmentExpr * conv_CmmAssignmentExpr ();
   virtual CmmAssignmentExpr * toAssignmentExpr ();
   virtual CmmTemplateParam * conv_CmmTemplateParam ();
   virtual CmmTemplateParam * toTemplateParam ();
   virtual CmmSimpleName * conv_CmmSimpleName ();
   virtual CmmSimpleName * toSimpleName ();
   virtual CmmGlobalName * conv_CmmGlobalName ();
   virtual CmmGlobalName * toGlobalName ();
   virtual CmmDestructorName * conv_CmmDestructorName ();
   virtual CmmDestructorName * toDestructorName ();
   virtual CmmCompoundName * conv_CmmCompoundName ();
   virtual CmmCompoundName * toCompoundName ();
   virtual CmmTemplateName * conv_CmmTemplateName ();
   virtual CmmTemplateName * toTemplateName ();
   virtual CmmIntValue * conv_CmmIntValue ();
   virtual CmmIntValue * toIntValue ();
   virtual CmmRealValue * conv_CmmRealValue ();
   virtual CmmRealValue * toRealValue ();
   virtual CmmCharValue * conv_CmmCharValue ();
   virtual CmmCharValue * toCharValue ();
   virtual CmmStringValue * conv_CmmStringValue ();
   virtual CmmStringValue * toStringValue ();
   virtual CmmStringCont * conv_CmmStringCont ();
   virtual CmmStringCont * toStringCont ();
   virtual CmmStringItem * conv_CmmStringItem ();
   virtual CmmStringItem * toStringItem ();
   virtual CmmThisExpr * conv_CmmThisExpr ();
   virtual CmmThisExpr * toThisExpr ();
   virtual CmmLambdaExpr * conv_CmmLambdaExpr ();
   virtual CmmLambdaExpr * toLambdaExpr ();
   virtual CmmLambdaCaptures * conv_CmmLambdaCaptures ();
   virtual CmmLambdaCaptures * toLambdaCaptures ();
   virtual CmmLambdaCapture * conv_CmmLambdaCapture ();
   virtual CmmLambdaCapture * toLambdaCapture ();
   virtual CmmSubexprExpr * conv_CmmSubexprExpr ();
   virtual CmmSubexprExpr * toSubexprExpr ();
   virtual CmmModernCastExpr * conv_CmmModernCastExpr ();
   virtual CmmModernCastExpr * toModernCastExpr ();
   virtual CmmTypeidExpr * conv_CmmTypeidExpr ();
   virtual CmmTypeidExpr * toTypeidExpr ();
   virtual CmmIndexExpr * conv_CmmIndexExpr ();
   virtual CmmIndexExpr * toIndexExpr ();
   virtual CmmGroupExpr * conv_CmmGroupExpr ();
   virtual CmmGroupExpr * toGroupExpr ();
   virtual CmmFieldExpr * conv_CmmFieldExpr ();
   virtual CmmFieldExpr * toFieldExpr ();
   virtual CmmPtrFieldExpr * conv_CmmPtrFieldExpr ();
   virtual CmmPtrFieldExpr * toPtrFieldExpr ();
   virtual CmmPostIncExpr * conv_CmmPostIncExpr ();
   virtual CmmPostIncExpr * toPostIncExpr ();
   virtual CmmPostDecExpr * conv_CmmPostDecExpr ();
   virtual CmmPostDecExpr * toPostDecExpr ();
   virtual CmmIncExpr * conv_CmmIncExpr ();
   virtual CmmIncExpr * toIncExpr ();
   virtual CmmDecExpr * conv_CmmDecExpr ();
   virtual CmmDecExpr * toDecExpr ();
   virtual CmmDerefExpr * conv_CmmDerefExpr ();
   virtual CmmDerefExpr * toDerefExpr ();
   virtual CmmAddrExpr * conv_CmmAddrExpr ();
   virtual CmmAddrExpr * toAddrExpr ();
   virtual CmmPlusExpr * conv_CmmPlusExpr ();
   virtual CmmPlusExpr * toPlusExpr ();
   virtual CmmMinusExpr * conv_CmmMinusExpr ();
   virtual CmmMinusExpr * toMinusExpr ();
   virtual CmmBitNotExpr * conv_CmmBitNotExpr ();
   virtual CmmBitNotExpr * toBitNotExpr ();
   virtual CmmLogNotExpr * conv_CmmLogNotExpr ();
   virtual CmmLogNotExpr * toLogNotExpr ();
   virtual CmmSizeofExpr * conv_CmmSizeofExpr ();
   virtual CmmSizeofExpr * toSizeofExpr ();
   virtual CmmNoexceptExpr * conv_CmmNoexceptExpr ();
   virtual CmmNoexceptExpr * toNoexceptExpr ();
   virtual CmmNewExpr * conv_CmmNewExpr ();
   virtual CmmNewExpr * toNewExpr ();
   virtual CmmNewTypeId * conv_CmmNewTypeId ();
   virtual CmmNewTypeId * toNewTypeId ();
   virtual CmmNewArrayLimit * conv_CmmNewArrayLimit ();
   virtual CmmNewArrayLimit * toNewArrayLimit ();
   virtual CmmDeleteExpr * conv_CmmDeleteExpr ();
   virtual CmmDeleteExpr * toDeleteExpr ();
   virtual CmmEmptyStat * conv_CmmEmptyStat ();
   virtual CmmEmptyStat * toEmptyStat ();
   virtual CmmCompoundStat * conv_CmmCompoundStat ();
   virtual CmmCompoundStat * toCompoundStat ();
   virtual CmmIfStat * conv_CmmIfStat ();
   virtual CmmIfStat * toIfStat ();
   virtual CmmWhileStat * conv_CmmWhileStat ();
   virtual CmmWhileStat * toWhileStat ();
   virtual CmmDoStat * conv_CmmDoStat ();
   virtual CmmDoStat * toDoStat ();
   virtual CmmForStat * conv_CmmForStat ();
   virtual CmmForStat * toForStat ();
   virtual CmmSwitchStat * conv_CmmSwitchStat ();
   virtual CmmSwitchStat * toSwitchStat ();
   virtual CmmCaseStat * conv_CmmCaseStat ();
   virtual CmmCaseStat * toCaseStat ();
   virtual CmmDefaultStat * conv_CmmDefaultStat ();
   virtual CmmDefaultStat * toDefaultStat ();
   virtual CmmBreakStat * conv_CmmBreakStat ();
   virtual CmmBreakStat * toBreakStat ();
   virtual CmmContinueStat * conv_CmmContinueStat ();
   virtual CmmContinueStat * toContinueStat ();
   virtual CmmReturnStat * conv_CmmReturnStat ();
   virtual CmmReturnStat * toReturnStat ();
   virtual CmmGotoStat * conv_CmmGotoStat ();
   virtual CmmGotoStat * toGotoStat ();
   virtual CmmSimpleStat * conv_CmmSimpleStat ();
   virtual CmmSimpleStat * toSimpleStat ();
   virtual CmmLabelStat * conv_CmmLabelStat ();
   virtual CmmLabelStat * toLabelStat ();
   virtual CmmDeclSpec * conv_CmmDeclSpec ();
   virtual CmmDeclSpec * toDeclSpec ();
   virtual CmmConstSpecifier * conv_CmmConstSpecifier ();
   virtual CmmConstSpecifier * toConstSpecifier ();
   virtual CmmVolatileSpecifier * conv_CmmVolatileSpecifier ();
   virtual CmmVolatileSpecifier * toVolatileSpecifier ();
   virtual CmmSimpleType * conv_CmmSimpleType ();
   virtual CmmSimpleType * toSimpleType ();
   virtual CmmTypename * conv_CmmTypename ();
   virtual CmmTypename * toTypename ();
   virtual CmmPointerDeclarator * conv_CmmPointerDeclarator ();
   virtual CmmPointerDeclarator * toPointerDeclarator ();
   virtual CmmReferenceDeclarator * conv_CmmReferenceDeclarator ();
   virtual CmmReferenceDeclarator * toReferenceDeclarator ();
   virtual CmmCvSpecifier * conv_CmmCvSpecifier ();
   virtual CmmCvSpecifier * toCvSpecifier ();
   virtual CmmBasicDeclarator * conv_CmmBasicDeclarator ();
   virtual CmmBasicDeclarator * toBasicDeclarator ();
   virtual CmmEmptyDeclarator * conv_CmmEmptyDeclarator ();
   virtual CmmEmptyDeclarator * toEmptyDeclarator ();
   virtual CmmNestedDeclarator * conv_CmmNestedDeclarator ();
   virtual CmmNestedDeclarator * toNestedDeclarator ();
   virtual CmmArrayDeclarator * conv_CmmArrayDeclarator ();
   virtual CmmArrayDeclarator * toArrayDeclarator ();
   virtual CmmConstructorDeclarator * conv_CmmConstructorDeclarator ();
   virtual CmmConstructorDeclarator * toConstructorDeclarator ();
   virtual CmmPtrSpecifier * conv_CmmPtrSpecifier ();
   virtual CmmPtrSpecifier * toPtrSpecifier ();
   virtual CmmPtrSpecifierSect * conv_CmmPtrSpecifierSect ();
   virtual CmmPtrSpecifierSect * toPtrSpecifierSect ();
   virtual CmmDotsParam * conv_CmmDotsParam ();
   virtual CmmDotsParam * toDotsParam ();
   virtual CmmTypeid * conv_CmmTypeid ();
   virtual CmmTypeid * toTypeid ();
   virtual CmmInitializer * conv_CmmInitializer ();
   virtual CmmInitializer * toInitializer ();
   virtual CmmInitItem * conv_CmmInitItem ();
   virtual CmmInitItem * toInitItem ();
   virtual CmmInitDesignated * conv_CmmInitDesignated ();
   virtual CmmInitDesignated * toInitDesignated ();
   virtual CmmInitSimple * conv_CmmInitSimple ();
   virtual CmmInitSimple * toInitSimple ();
   virtual CmmInitList * conv_CmmInitList ();
   virtual CmmInitList * toInitList ();
   virtual CmmAttr * conv_CmmAttr ();
   virtual CmmAttr * toAttr ();
   virtual CmmAttrGroup * conv_CmmAttrGroup ();
   virtual CmmAttrGroup * toAttrGroup ();
   virtual CmmAttrSect * conv_CmmAttrSect ();
   virtual CmmAttrSect * toAttrSect ();
   virtual CmmConstructorDecl * conv_CmmConstructorDecl ();
   virtual CmmConstructorDecl * toConstructorDecl ();
   virtual CmmNamespace * conv_CmmNamespace ();
   virtual CmmNamespace * toNamespace ();
   virtual CmmUsing * conv_CmmUsing ();
   virtual CmmUsing * toUsing ();
   virtual CmmExtern * conv_CmmExtern ();
   virtual CmmExtern * toExtern ();
   virtual CmmTypedef * conv_CmmTypedef ();
   virtual CmmTypedef * toTypedef ();
   virtual CmmFriend * conv_CmmFriend ();
   virtual CmmFriend * toFriend ();
   virtual CmmEnum * conv_CmmEnum ();
   virtual CmmEnum * toEnum ();
   virtual CmmEnumSect * conv_CmmEnumSect ();
   virtual CmmEnumSect * toEnumSect ();
   virtual CmmEnumItem * conv_CmmEnumItem ();
   virtual CmmEnumItem * toEnumItem ();
   virtual CmmMemberVisibility * conv_CmmMemberVisibility ();
   virtual CmmMemberVisibility * toMemberVisibility ();
   virtual CmmBaseSect * conv_CmmBaseSect ();
   virtual CmmBaseSect * toBaseSect ();
   virtual CmmBaseItem * conv_CmmBaseItem ();
   virtual CmmBaseItem * toBaseItem ();
   virtual CmmCtorInitializer * conv_CmmCtorInitializer ();
   virtual CmmCtorInitializer * toCtorInitializer ();
   virtual CmmMemberInitializer * conv_CmmMemberInitializer ();
   virtual CmmMemberInitializer * toMemberInitializer ();
   virtual CmmConvSpec * conv_CmmConvSpec ();
   virtual CmmConvSpec * toConvSpec ();
   virtual CmmSpecialFuction * conv_CmmSpecialFuction ();
   virtual CmmSpecialFuction * toSpecialFuction ();
   virtual CmmTemplate * conv_CmmTemplate ();
   virtual CmmTemplate * toTemplate ();
   virtual CmmTemplateParamSect * conv_CmmTemplateParamSect ();
   virtual CmmTemplateParamSect * toTemplateParamSect ();
   virtual CmmTemplateTypeParam * conv_CmmTemplateTypeParam ();
   virtual CmmTemplateTypeParam * toTemplateTypeParam ();
   virtual CmmTemplateNormalParam * conv_CmmTemplateNormalParam ();
   virtual CmmTemplateNormalParam * toTemplateNormalParam ();
   virtual CmmTemplateArgSect * conv_CmmTemplateArgSect ();
   virtual CmmTemplateArgSect * toTemplateArgSect ();
   virtual CmmTemplateArg * conv_CmmTemplateArg ();
   virtual CmmTemplateArg * toTemplateArg ();
   virtual CmmTryStat * conv_CmmTryStat ();
   virtual CmmTryStat * toTryStat ();
   virtual CmmHandlerSect * conv_CmmHandlerSect ();
   virtual CmmHandlerSect * toHandlerSect ();
   virtual CmmHandlerItem * conv_CmmHandlerItem ();
   virtual CmmHandlerItem * toHandlerItem ();
   virtual CmmThrowExpr * conv_CmmThrowExpr ();
   virtual CmmThrowExpr * toThrowExpr ();
   virtual CmmExceptionSect * conv_CmmExceptionSect ();
   virtual CmmExceptionSect * toExceptionSect ();
   virtual CmmExceptionItem * conv_CmmExceptionItem ();
   virtual CmmExceptionItem * toExceptionItem ();
   virtual CmmCastExpr * conv_CmmCastExpr ();
   virtual CmmCastExpr * toCastExpr ();
   virtual CmmCommaExpr * conv_CmmCommaExpr ();
   virtual CmmCommaExpr * toCommaExpr ();
   virtual CmmBasic * conv_CmmBasic ();
   virtual CmmBasic * toBasic ();
};

class CmmItem : public CmmBasic
{
public:
   CmmTemplate * template_decl;
   CmmTemplateInstance * template_instance;
   string item_name;
   CmmType * item_type;
   CmmDecl * item_decl;
   bool constructor_flag;
   bool destructor_flag;
   bool type_flag;
   bool move_statement;
   bool skip_code;
   bool move_variable;
   CmmAltInfo * alt_info;

   CmmAltInfo * alt ();
   CmmAltInfo * alt_get ();

      CmmItemSect * up = nullptr;
      CmmItem * prev = nullptr;
      CmmItem * next = nullptr;
      void insertBefore (CmmItem * item);
      void insertAfter (CmmItem * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmItem ();
   virtual CmmItem * conv_CmmItem ();
   virtual CmmItem * toItem ();
};

class CmmItemSect : public CmmBasic
{
public:
   Sequence < CmmItem * > items;

      CmmItem * first = nullptr;
      CmmItem * last = nullptr;
      void syncItems ();
      void link_item (CmmItem * item, CmmItem * bef, CmmItem * aft);
      void insertFirst (CmmItem * item);
      void add (CmmItem * item);
      void removeItem (CmmItem * item);
      void removeAll ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmItemSect ();
   virtual CmmItemSect * conv_CmmItemSect ();
   virtual CmmItemSect * toItemSect ();
};

class CmmType : public CmmItem
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmType ();
   virtual CmmType * conv_CmmType ();
   virtual CmmType * toType ();
};

class CmmDecl : public CmmType
{
public:
   string item_qual;
   CmmScope * item_context;
   CmmScope * item_place;
   int item_ink;
   int item_icon;
   int item_unit;
   clang::Decl * clang_decl;
   llvm::Value * clang_value;
   llvm::FunctionType * clang_func_type;
   bool clang_is_ref;
   int clang_inx;
   CmmScope * last_usage;
   Sequence < CmmDecl * > usage_list;
   bool exported;
   LldbInfo * lldb_info;
   QtInfo * qt_info;
   string mod_rename;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmDecl ();
   virtual CmmDecl * conv_CmmDecl ();
   virtual CmmDecl * toDecl ();
};

class CmmScope : public CmmDecl
{
public:
   Sequence < CmmDecl * > item_list;
   Sequence < CmmScope * > using_list;
   Sequence < CmmScope * > registered_list;
   int registered_count;
   bool hidden_scope;
   bool search_only;
   bool independent_scope;
   CmmSimpleDecl * owner_var;
   CmmExpr * owner_expr;
   bool owner_arrow;
   bool owner_parenthesis;
   CmmClass * owner_cls;

   Dictionary <string, CmmDecl *> item_dict;
   Dictionary <string, CmmScope *> registered_scopes;
   void add (CmmDecl * item);
   CmmDecl * get (string name);

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmScope ();
   virtual CmmScope * conv_CmmScope ();
   virtual CmmScope * toScope ();
};

class CmmClass : public CmmScope
{
public:
   Sequence < CmmSimpleDecl * > implementation_list;
   Sequence < CmmItem * > init_list;
   Sequence < CmmSimpleDecl * > additional_methods;
   Sequence < CmmSimpleDecl * > virtual_methods;
   int constructor_count;
   int virtual_count;
   CmmClass * full_class;
   int needs_ctor_flag;
   int needs_dtor_flag;
   int needs_copy_flag;
   int default_ctor_state;
   int default_ctor_index;
   int layout_state;
   long long layout_size;
   long long layout_align;
   long long layout_vptr;
   llvm::StructType * clang_struct_type;
   CmmClass_style style;
   string name;
   bool a_skipped_spec;
   CmmTemplateParamSect * template_params;
   CmmAttrSect * attr;
   CmmBaseSect * base_list;
   CmmItemSect * members;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmClass ();
   virtual CmmClass * conv_CmmClass ();
   virtual CmmClass * toClass ();
};

class CmmSimpleDecl : public CmmScope
{
public:
   long long layout_offset;
   bool is_function;
   bool is_constructor;
   bool is_destructor;
   bool is_virtual;
   bool continue_item;
   CmmFunctionDeclarator * func_spec;
   CmmItem * func_result;
   CmmItemSect * func_params;
   string func_alias;
   Sequence < CmmExpr * > construction_list;
   CmmClass * item_origin;
   string item_label;
   bool method_implementation;
   CmmClass * outer_class;
   bool virtual_method;
   int virtual_index;
   void * addr;
   string alt_init;
   string alt_create;
   bool alt_create_place;
   bool alt_create_owner;
   string alt_setup;
   string alt_setup_param;
   CmmDecl * with_decl;
   bool no_init;
   bool cont_line;
   bool temp_storage;
   CmmItemSect * elem_init;
   bool moved_result;
   bool is_signal;
   bool is_slot;
   string prop_read;
   string prop_write;
   string prop_index;
   string prop_param;
   CmmExpr * type_spec;
   bool a_pack;
   CmmDeclarator * declarator;
   CmmInitializer * init;
   CmmAttrSect * attr;
   CmmExpr * width;
   bool a_deferred_init;
   CmmItemSect * continue_block;
   bool a_deferred;
   CmmCompoundStat * body;

   void send (string text);
   void put (string text);
   void putLn (string text);
   void putEol ();
   void indent ();
   void unindent ();
   void newLine ();
   void emptyLine ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmSimpleDecl ();
   virtual CmmSimpleDecl * conv_CmmSimpleDecl ();
   virtual CmmSimpleDecl * toSimpleDecl ();
};

class CmmDeclarator : public CmmType
{
public:
   CmmDeclarator * inner_declarator;
   CmmType * type_from;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmDeclarator ();
   virtual CmmDeclarator * conv_CmmDeclarator ();
   virtual CmmDeclarator * toDeclarator ();
};

class CmmFunctionDeclarator : public CmmDeclarator
{
public:
   bool all_values;
   CmmItemSect * parameters;
   bool a_const;
   bool a_volatile;
   bool a_lvalue_this;
   bool a_rvalue_this;
   bool a_override;
   bool a_noexcept;
   CmmExpr * noexcept_expr;
   bool a_override2;
   CmmExceptionSect * exception_spec;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmFunctionDeclarator ();
   virtual CmmFunctionDeclarator * conv_CmmFunctionDeclarator ();
   virtual CmmFunctionDeclarator * toFunctionDeclarator ();
};

class CmmStat : public CmmItem
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmStat ();
   virtual CmmStat * conv_CmmStat ();
   virtual CmmStat * toStat ();
};

class CmmWithStat : public CmmStat
{
public:
   CmmDecl * with_decl;
   CmmSimpleDecl * remember_method;
   CmmExpr * inner_expr;
   CmmCompoundStat * body;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmWithStat ();
   virtual CmmWithStat * conv_CmmWithStat ();
   virtual CmmWithStat * toWithStat ();
};

class CmmExpr : public CmmType
{
public:
   CmmScope * item_owner;
   Variant * item_value;
   CmmExpr * prev_param;
   CmmExpr * next_param;
   int param_inx;
   llvm::Value * clang_value;
   bool clang_is_ref;
   long long imm_value;
   Memory mem;
   unsigned short used_regs;
   unsigned char reg_count;
   unsigned char reg;
   unsigned char xmm_reg;
   bool on_stack;
   bool is_reg;
   bool is_xmm;
   bool is_imm;
   bool is_mem;
   bool is_lvalue;
   bool reorder;
   bool not_propagated;
   bool allocated_text;
   bool in_postfix;
   bool extra_assign;
   int cpp_state;
   CmmSimpleDecl * cpp_func;
   bool cpp_member;
   CmmClass * ctor_class;
   int ctor_count;
   int ctor_index;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmExpr ();
   virtual CmmExpr * conv_CmmExpr ();
   virtual CmmExpr * toExpr ();
};

class CmmName : public CmmExpr
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmName ();
   virtual CmmName * conv_CmmName ();
   virtual CmmName * toName ();
};

class CmmTemplateInstance : public CmmScope
{
public:
   string key;
   string template_alias;
   CmmTemplateName * orig_name;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmTemplateInstance ();
   virtual CmmTemplateInstance * conv_CmmTemplateInstance ();
   virtual CmmTemplateInstance * toTemplateInstance ();
};

class CmmPostfixExpr : public CmmExpr
{
public:
   CmmExpr * left;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmPostfixExpr ();
   virtual CmmPostfixExpr * conv_CmmPostfixExpr ();
   virtual CmmPostfixExpr * toPostfixExpr ();
};

class CmmCallExpr : public CmmPostfixExpr
{
public:
   CmmExpr * first_param;
   CmmExpr * last_param;
   CmmItemSect * param_list;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmCallExpr ();
   virtual CmmCallExpr * conv_CmmCallExpr ();
   virtual CmmCallExpr * toCallExpr ();
};

class CmmAccessExpr : public CmmPostfixExpr
{
public:
   CmmName * field_name;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmAccessExpr ();
   virtual CmmAccessExpr * conv_CmmAccessExpr ();
   virtual CmmAccessExpr * toAccessExpr ();
};

class CmmUnaryExpr : public CmmExpr
{
public:
   CmmExpr * param;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmUnaryExpr ();
   virtual CmmUnaryExpr * conv_CmmUnaryExpr ();
   virtual CmmUnaryExpr * toUnaryExpr ();
};

class CmmBinaryExpr : public CmmExpr
{
public:
   CmmExpr * left;
   CmmExpr * right;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmBinaryExpr ();
   virtual CmmBinaryExpr * conv_CmmBinaryExpr ();
   virtual CmmBinaryExpr * toBinaryExpr ();
};

class CmmArtificialStat : public CmmStat
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmArtificialStat ();
   virtual CmmArtificialStat * conv_CmmArtificialStat ();
   virtual CmmArtificialStat * toArtificialStat ();
};

class CmmWordStat : public CmmArtificialStat
{
public:
   string text;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmWordStat ();
   virtual CmmWordStat * conv_CmmWordStat ();
   virtual CmmWordStat * toWordStat ();
};

class CmmTextStat : public CmmArtificialStat
{
public:
   string text;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmTextStat ();
   virtual CmmTextStat * conv_CmmTextStat ();
   virtual CmmTextStat * toTextStat ();
};

class CmmEolStat : public CmmArtificialStat
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmEolStat ();
   virtual CmmEolStat * conv_CmmEolStat ();
   virtual CmmEolStat * toEolStat ();
};

class CmmIndentStat : public CmmArtificialStat
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmIndentStat ();
   virtual CmmIndentStat * conv_CmmIndentStat ();
   virtual CmmIndentStat * toIndentStat ();
};

class CmmUnindentStat : public CmmArtificialStat
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmUnindentStat ();
   virtual CmmUnindentStat * conv_CmmUnindentStat ();
   virtual CmmUnindentStat * toUnindentStat ();
};

class CmmNewLineStat : public CmmArtificialStat
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmNewLineStat ();
   virtual CmmNewLineStat * conv_CmmNewLineStat ();
   virtual CmmNewLineStat * toNewLineStat ();
};

class CmmEmplyLineStat : public CmmArtificialStat
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmEmplyLineStat ();
   virtual CmmEmplyLineStat * conv_CmmEmplyLineStat ();
   virtual CmmEmplyLineStat * toEmplyLineStat ();
};

class CmmDestroyStat : public CmmArtificialStat
{
public:
   CmmSimpleDecl * var;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmDestroyStat ();
   virtual CmmDestroyStat * conv_CmmDestroyStat ();
   virtual CmmDestroyStat * toDestroyStat ();
};

class CmmReturnCleanStat : public CmmArtificialStat
{
public:
   CmmExpr * return_expr;
   CmmItemSect * cleanup;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmReturnCleanStat ();
   virtual CmmReturnCleanStat * conv_CmmReturnCleanStat ();
   virtual CmmReturnCleanStat * toReturnCleanStat ();
};

class CmmTempInitStat : public CmmArtificialStat
{
public:
   CmmSimpleDecl * var;
   CmmSimpleDecl * from;
   int elem;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmTempInitStat ();
   virtual CmmTempInitStat * conv_CmmTempInitStat ();
   virtual CmmTempInitStat * toTempInitStat ();
};

class CmmAssignmentExpr : public CmmBinaryExpr
{
public:
   CmmExpr * middle;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmAssignmentExpr ();
   virtual CmmAssignmentExpr * conv_CmmAssignmentExpr ();
   virtual CmmAssignmentExpr * toAssignmentExpr ();
};

class CmmTemplateParam : public CmmBasic
{
public:

      CmmTemplateParamSect * up = nullptr;
      CmmTemplateParam * prev = nullptr;
      CmmTemplateParam * next = nullptr;
      void insertBefore (CmmTemplateParam * item);
      void insertAfter (CmmTemplateParam * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmTemplateParam ();
   virtual CmmTemplateParam * conv_CmmTemplateParam ();
   virtual CmmTemplateParam * toTemplateParam ();
};

class CmmSimpleName : public CmmName
{
public:
   string id;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmSimpleName ();
   virtual CmmSimpleName * conv_CmmSimpleName ();
   virtual CmmSimpleName * toSimpleName ();
};

class CmmGlobalName : public CmmName
{
public:
   CmmName * inner_name;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmGlobalName ();
   virtual CmmGlobalName * conv_CmmGlobalName ();
   virtual CmmGlobalName * toGlobalName ();
};

class CmmDestructorName : public CmmName
{
public:
   CmmSimpleName * inner_name;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmDestructorName ();
   virtual CmmDestructorName * conv_CmmDestructorName ();
   virtual CmmDestructorName * toDestructorName ();
};

class CmmCompoundName : public CmmName
{
public:
   CmmName * left;
   CmmName * right;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmCompoundName ();
   virtual CmmCompoundName * conv_CmmCompoundName ();
   virtual CmmCompoundName * toCompoundName ();
};

class CmmTemplateName : public CmmName
{
public:
   CmmName * left;
   CmmTemplateArgSect * template_args;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmTemplateName ();
   virtual CmmTemplateName * conv_CmmTemplateName ();
   virtual CmmTemplateName * toTemplateName ();
};

class CmmIntValue : public CmmExpr
{
public:
   string value;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmIntValue ();
   virtual CmmIntValue * conv_CmmIntValue ();
   virtual CmmIntValue * toIntValue ();
};

class CmmRealValue : public CmmExpr
{
public:
   string value;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmRealValue ();
   virtual CmmRealValue * conv_CmmRealValue ();
   virtual CmmRealValue * toRealValue ();
};

class CmmCharValue : public CmmExpr
{
public:
   string value;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmCharValue ();
   virtual CmmCharValue * conv_CmmCharValue ();
   virtual CmmCharValue * toCharValue ();
};

class CmmStringValue : public CmmExpr
{
public:
   string value;
   CmmStringCont * cont;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmStringValue ();
   virtual CmmStringValue * conv_CmmStringValue ();
   virtual CmmStringValue * toStringValue ();
};

class CmmStringCont : public CmmBasic
{
public:
   Sequence < CmmStringItem * > items;

      CmmStringItem * first = nullptr;
      CmmStringItem * last = nullptr;
      void syncItems ();
      void link_item (CmmStringItem * item, CmmStringItem * bef, CmmStringItem * aft);
      void insertFirst (CmmStringItem * item);
      void add (CmmStringItem * item);
      void removeItem (CmmStringItem * item);
      void removeAll ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmStringCont ();
   virtual CmmStringCont * conv_CmmStringCont ();
   virtual CmmStringCont * toStringCont ();
};

class CmmStringItem : public CmmBasic
{
public:
   string value;

      CmmStringCont * up = nullptr;
      CmmStringItem * prev = nullptr;
      CmmStringItem * next = nullptr;
      void insertBefore (CmmStringItem * item);
      void insertAfter (CmmStringItem * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmStringItem ();
   virtual CmmStringItem * conv_CmmStringItem ();
   virtual CmmStringItem * toStringItem ();
};

class CmmThisExpr : public CmmExpr
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmThisExpr ();
   virtual CmmThisExpr * conv_CmmThisExpr ();
   virtual CmmThisExpr * toThisExpr ();
};

class CmmLambdaExpr : public CmmExpr
{
public:
   CmmLambdaCaptures * captures;
   bool has_parameters;
   CmmItemSect * parameters;
   bool a_mutable;
   CmmTypeid * result_type;
   CmmCompoundStat * body;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmLambdaExpr ();
   virtual CmmLambdaExpr * conv_CmmLambdaExpr ();
   virtual CmmLambdaExpr * toLambdaExpr ();
};

class CmmLambdaCaptures : public CmmBasic
{
public:
   Sequence < CmmLambdaCapture * > items;

      CmmLambdaCapture * first = nullptr;
      CmmLambdaCapture * last = nullptr;
      void syncItems ();
      void link_item (CmmLambdaCapture * item, CmmLambdaCapture * bef, CmmLambdaCapture * aft);
      void insertFirst (CmmLambdaCapture * item);
      void add (CmmLambdaCapture * item);
      void removeItem (CmmLambdaCapture * item);
      void removeAll ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmLambdaCaptures ();
   virtual CmmLambdaCaptures * conv_CmmLambdaCaptures ();
   virtual CmmLambdaCaptures * toLambdaCaptures ();
};

class CmmLambdaCapture : public CmmBasic
{
public:
   bool by_copy;
   bool by_reference;
   string name;
   bool a_this;

      CmmLambdaCaptures * up = nullptr;
      CmmLambdaCapture * prev = nullptr;
      CmmLambdaCapture * next = nullptr;
      void insertBefore (CmmLambdaCapture * item);
      void insertAfter (CmmLambdaCapture * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmLambdaCapture ();
   virtual CmmLambdaCapture * conv_CmmLambdaCapture ();
   virtual CmmLambdaCapture * toLambdaCapture ();
};

class CmmSubexprExpr : public CmmExpr
{
public:
   CmmExpr * param;
   CmmPtrSpecifierSect * ptr;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmSubexprExpr ();
   virtual CmmSubexprExpr * conv_CmmSubexprExpr ();
   virtual CmmSubexprExpr * toSubexprExpr ();
};

class CmmModernCastExpr : public CmmExpr
{
public:
   CmmModernCastExpr_cast_kind cast_kind;
   CmmTypeid * type;
   CmmExpr * param;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmModernCastExpr ();
   virtual CmmModernCastExpr * conv_CmmModernCastExpr ();
   virtual CmmModernCastExpr * toModernCastExpr ();
};

class CmmTypeidExpr : public CmmExpr
{
public:
   CmmExpr * value;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmTypeidExpr ();
   virtual CmmTypeidExpr * conv_CmmTypeidExpr ();
   virtual CmmTypeidExpr * toTypeidExpr ();
};

class CmmIndexExpr : public CmmPostfixExpr
{
public:
   CmmItemSect * param_list;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmIndexExpr ();
   virtual CmmIndexExpr * conv_CmmIndexExpr ();
   virtual CmmIndexExpr * toIndexExpr ();
};

class CmmGroupExpr : public CmmPostfixExpr
{
public:
   CmmItemSect * param_list;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmGroupExpr ();
   virtual CmmGroupExpr * conv_CmmGroupExpr ();
   virtual CmmGroupExpr * toGroupExpr ();
};

class CmmFieldExpr : public CmmAccessExpr
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmFieldExpr ();
   virtual CmmFieldExpr * conv_CmmFieldExpr ();
   virtual CmmFieldExpr * toFieldExpr ();
};

class CmmPtrFieldExpr : public CmmAccessExpr
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmPtrFieldExpr ();
   virtual CmmPtrFieldExpr * conv_CmmPtrFieldExpr ();
   virtual CmmPtrFieldExpr * toPtrFieldExpr ();
};

class CmmPostIncExpr : public CmmPostfixExpr
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmPostIncExpr ();
   virtual CmmPostIncExpr * conv_CmmPostIncExpr ();
   virtual CmmPostIncExpr * toPostIncExpr ();
};

class CmmPostDecExpr : public CmmPostfixExpr
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmPostDecExpr ();
   virtual CmmPostDecExpr * conv_CmmPostDecExpr ();
   virtual CmmPostDecExpr * toPostDecExpr ();
};

class CmmIncExpr : public CmmUnaryExpr
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmIncExpr ();
   virtual CmmIncExpr * conv_CmmIncExpr ();
   virtual CmmIncExpr * toIncExpr ();
};

class CmmDecExpr : public CmmUnaryExpr
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmDecExpr ();
   virtual CmmDecExpr * conv_CmmDecExpr ();
   virtual CmmDecExpr * toDecExpr ();
};

class CmmDerefExpr : public CmmUnaryExpr
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmDerefExpr ();
   virtual CmmDerefExpr * conv_CmmDerefExpr ();
   virtual CmmDerefExpr * toDerefExpr ();
};

class CmmAddrExpr : public CmmUnaryExpr
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmAddrExpr ();
   virtual CmmAddrExpr * conv_CmmAddrExpr ();
   virtual CmmAddrExpr * toAddrExpr ();
};

class CmmPlusExpr : public CmmUnaryExpr
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmPlusExpr ();
   virtual CmmPlusExpr * conv_CmmPlusExpr ();
   virtual CmmPlusExpr * toPlusExpr ();
};

class CmmMinusExpr : public CmmUnaryExpr
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmMinusExpr ();
   virtual CmmMinusExpr * conv_CmmMinusExpr ();
   virtual CmmMinusExpr * toMinusExpr ();
};

class CmmBitNotExpr : public CmmUnaryExpr
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmBitNotExpr ();
   virtual CmmBitNotExpr * conv_CmmBitNotExpr ();
   virtual CmmBitNotExpr * toBitNotExpr ();
};

class CmmLogNotExpr : public CmmUnaryExpr
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmLogNotExpr ();
   virtual CmmLogNotExpr * conv_CmmLogNotExpr ();
   virtual CmmLogNotExpr * toLogNotExpr ();
};

class CmmSizeofExpr : public CmmUnaryExpr
{
public:
   bool a_pack;
   CmmExpr * value;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmSizeofExpr ();
   virtual CmmSizeofExpr * conv_CmmSizeofExpr ();
   virtual CmmSizeofExpr * toSizeofExpr ();
};

class CmmNoexceptExpr : public CmmUnaryExpr
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmNoexceptExpr ();
   virtual CmmNoexceptExpr * conv_CmmNoexceptExpr ();
   virtual CmmNoexceptExpr * toNoexceptExpr ();
};

class CmmNewExpr : public CmmUnaryExpr
{
public:
   CmmSubexprExpr * place;
   CmmNewTypeId * type1;
   CmmItemSect * init_list;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmNewExpr ();
   virtual CmmNewExpr * conv_CmmNewExpr ();
   virtual CmmNewExpr * toNewExpr ();
};

class CmmNewTypeId : public CmmBasic
{
public:
   CmmType * type_spec;
   CmmPtrSpecifierSect * ptr;
   Sequence < CmmNewArrayLimit * > items;

      CmmNewArrayLimit * first = nullptr;
      CmmNewArrayLimit * last = nullptr;
      void syncItems ();
      void link_item (CmmNewArrayLimit * item, CmmNewArrayLimit * bef, CmmNewArrayLimit * aft);
      void insertFirst (CmmNewArrayLimit * item);
      void add (CmmNewArrayLimit * item);
      void removeItem (CmmNewArrayLimit * item);
      void removeAll ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmNewTypeId ();
   virtual CmmNewTypeId * conv_CmmNewTypeId ();
   virtual CmmNewTypeId * toNewTypeId ();
};

class CmmNewArrayLimit : public CmmBasic
{
public:
   CmmExpr * value;

      CmmNewTypeId * up = nullptr;
      CmmNewArrayLimit * prev = nullptr;
      CmmNewArrayLimit * next = nullptr;
      void insertBefore (CmmNewArrayLimit * item);
      void insertAfter (CmmNewArrayLimit * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmNewArrayLimit ();
   virtual CmmNewArrayLimit * conv_CmmNewArrayLimit ();
   virtual CmmNewArrayLimit * toNewArrayLimit ();
};

class CmmDeleteExpr : public CmmUnaryExpr
{
public:
   bool a_array;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmDeleteExpr ();
   virtual CmmDeleteExpr * conv_CmmDeleteExpr ();
   virtual CmmDeleteExpr * toDeleteExpr ();
};

class CmmEmptyStat : public CmmStat
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmEmptyStat ();
   virtual CmmEmptyStat * conv_CmmEmptyStat ();
   virtual CmmEmptyStat * toEmptyStat ();
};

class CmmCompoundStat : public CmmStat
{
public:
   CmmItemSect * body;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmCompoundStat ();
   virtual CmmCompoundStat * conv_CmmCompoundStat ();
   virtual CmmCompoundStat * toCompoundStat ();
};

class CmmIfStat : public CmmStat
{
public:
   CmmItem * cond;
   CmmItem * then_stat;
   CmmItem * else_stat;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmIfStat ();
   virtual CmmIfStat * conv_CmmIfStat ();
   virtual CmmIfStat * toIfStat ();
};

class CmmWhileStat : public CmmStat
{
public:
   CmmItem * cond;
   CmmItem * body;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmWhileStat ();
   virtual CmmWhileStat * conv_CmmWhileStat ();
   virtual CmmWhileStat * toWhileStat ();
};

class CmmDoStat : public CmmStat
{
public:
   CmmItem * body;
   CmmExpr * cond_expr;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmDoStat ();
   virtual CmmDoStat * conv_CmmDoStat ();
   virtual CmmDoStat * toDoStat ();
};

class CmmForStat : public CmmStat
{
public:
   CmmItem * from_expr;
   CmmExpr * iter_expr;
   CmmExpr * cond_expr;
   CmmExpr * step_expr;
   CmmItem * body;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmForStat ();
   virtual CmmForStat * conv_CmmForStat ();
   virtual CmmForStat * toForStat ();
};

class CmmSwitchStat : public CmmStat
{
public:
   CmmItem * cond;
   CmmItem * body;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmSwitchStat ();
   virtual CmmSwitchStat * conv_CmmSwitchStat ();
   virtual CmmSwitchStat * toSwitchStat ();
};

class CmmCaseStat : public CmmStat
{
public:
   CmmExpr * case_expr;
   CmmExpr * case_high;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmCaseStat ();
   virtual CmmCaseStat * conv_CmmCaseStat ();
   virtual CmmCaseStat * toCaseStat ();
};

class CmmDefaultStat : public CmmStat
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmDefaultStat ();
   virtual CmmDefaultStat * conv_CmmDefaultStat ();
   virtual CmmDefaultStat * toDefaultStat ();
};

class CmmBreakStat : public CmmStat
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmBreakStat ();
   virtual CmmBreakStat * conv_CmmBreakStat ();
   virtual CmmBreakStat * toBreakStat ();
};

class CmmContinueStat : public CmmStat
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmContinueStat ();
   virtual CmmContinueStat * conv_CmmContinueStat ();
   virtual CmmContinueStat * toContinueStat ();
};

class CmmReturnStat : public CmmStat
{
public:
   CmmExpr * return_expr;
   CmmInitList * return_list;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmReturnStat ();
   virtual CmmReturnStat * conv_CmmReturnStat ();
   virtual CmmReturnStat * toReturnStat ();
};

class CmmGotoStat : public CmmStat
{
public:
   string goto_lab;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmGotoStat ();
   virtual CmmGotoStat * conv_CmmGotoStat ();
   virtual CmmGotoStat * toGotoStat ();
};

class CmmSimpleStat : public CmmStat
{
public:
   CmmExpr * inner_expr;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmSimpleStat ();
   virtual CmmSimpleStat * conv_CmmSimpleStat ();
   virtual CmmSimpleStat * toSimpleStat ();
};

class CmmLabelStat : public CmmStat
{
public:
   CmmExpr * inner_expr;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmLabelStat ();
   virtual CmmLabelStat * conv_CmmLabelStat ();
   virtual CmmLabelStat * toLabelStat ();
};

class CmmDeclSpec : public CmmExpr
{
public:
   bool a_inline;
   bool a_virtual;
   bool a_explicit;
   bool a_constexpr;
   bool a_mutable;
   bool a_static;
   bool a_register;
   bool a_friend;
   bool a_destructor;
   CmmType * type_spec;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmDeclSpec ();
   virtual CmmDeclSpec * conv_CmmDeclSpec ();
   virtual CmmDeclSpec * toDeclSpec ();
};

class CmmConstSpecifier : public CmmExpr
{
public:
   CmmType * type_spec;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmConstSpecifier ();
   virtual CmmConstSpecifier * conv_CmmConstSpecifier ();
   virtual CmmConstSpecifier * toConstSpecifier ();
};

class CmmVolatileSpecifier : public CmmExpr
{
public:
   CmmType * type_spec;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmVolatileSpecifier ();
   virtual CmmVolatileSpecifier * conv_CmmVolatileSpecifier ();
   virtual CmmVolatileSpecifier * toVolatileSpecifier ();
};

class CmmSimpleType : public CmmExpr
{
public:
   bool a_signed;
   bool a_short;
   bool a_int;
   bool a_long;
   bool a_long_long;
   bool a_char;
   bool a_unsigned;
   bool a_long_double;
   bool a_bool;
   bool a_wchar;
   bool a_float;
   bool a_double;
   bool a_void;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmSimpleType ();
   virtual CmmSimpleType * conv_CmmSimpleType ();
   virtual CmmSimpleType * toSimpleType ();
};

class CmmTypename : public CmmExpr
{
public:
   CmmName * qual_name;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmTypename ();
   virtual CmmTypename * conv_CmmTypename ();
   virtual CmmTypename * toTypename ();
};

class CmmPointerDeclarator : public CmmDeclarator
{
public:
   CmmCvSpecifier * cv_spec;
   bool a_pack;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmPointerDeclarator ();
   virtual CmmPointerDeclarator * conv_CmmPointerDeclarator ();
   virtual CmmPointerDeclarator * toPointerDeclarator ();
};

class CmmReferenceDeclarator : public CmmDeclarator
{
public:
   bool a_rvalue;
   bool a_rrvalue;
   CmmCvSpecifier * cv_spec;
   bool a_pack;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmReferenceDeclarator ();
   virtual CmmReferenceDeclarator * conv_CmmReferenceDeclarator ();
   virtual CmmReferenceDeclarator * toReferenceDeclarator ();
};

class CmmCvSpecifier : public CmmBasic
{
public:
   bool cv_const;
   bool cv_volatile;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmCvSpecifier ();
   virtual CmmCvSpecifier * conv_CmmCvSpecifier ();
   virtual CmmCvSpecifier * toCvSpecifier ();
};

class CmmBasicDeclarator : public CmmDeclarator
{
public:
   CmmName * qual_name;
   bool member_pointer;
   CmmCvSpecifier * cv_spec;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmBasicDeclarator ();
   virtual CmmBasicDeclarator * conv_CmmBasicDeclarator ();
   virtual CmmBasicDeclarator * toBasicDeclarator ();
};

class CmmEmptyDeclarator : public CmmDeclarator
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmEmptyDeclarator ();
   virtual CmmEmptyDeclarator * conv_CmmEmptyDeclarator ();
   virtual CmmEmptyDeclarator * toEmptyDeclarator ();
};

class CmmNestedDeclarator : public CmmDeclarator
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmNestedDeclarator ();
   virtual CmmNestedDeclarator * conv_CmmNestedDeclarator ();
   virtual CmmNestedDeclarator * toNestedDeclarator ();
};

class CmmArrayDeclarator : public CmmDeclarator
{
public:
   CmmExpr * lim;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmArrayDeclarator ();
   virtual CmmArrayDeclarator * conv_CmmArrayDeclarator ();
   virtual CmmArrayDeclarator * toArrayDeclarator ();
};

class CmmConstructorDeclarator : public CmmDeclarator
{
public:
   CmmItemSect * parameters;
   bool a_const;
   bool a_noexcept;
   CmmExpr * noexcept_expr;
   bool a_override;
   CmmExceptionSect * exception_spec;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmConstructorDeclarator ();
   virtual CmmConstructorDeclarator * conv_CmmConstructorDeclarator ();
   virtual CmmConstructorDeclarator * toConstructorDeclarator ();
};

class CmmPtrSpecifier : public CmmBasic
{
public:
   bool ref_sprc;
   CmmCvSpecifier * cv_spec;

      CmmPtrSpecifierSect * up = nullptr;
      CmmPtrSpecifier * prev = nullptr;
      CmmPtrSpecifier * next = nullptr;
      void insertBefore (CmmPtrSpecifier * item);
      void insertAfter (CmmPtrSpecifier * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmPtrSpecifier ();
   virtual CmmPtrSpecifier * conv_CmmPtrSpecifier ();
   virtual CmmPtrSpecifier * toPtrSpecifier ();
};

class CmmPtrSpecifierSect : public CmmBasic
{
public:
   Sequence < CmmPtrSpecifier * > items;

      CmmPtrSpecifier * first = nullptr;
      CmmPtrSpecifier * last = nullptr;
      void syncItems ();
      void link_item (CmmPtrSpecifier * item, CmmPtrSpecifier * bef, CmmPtrSpecifier * aft);
      void insertFirst (CmmPtrSpecifier * item);
      void add (CmmPtrSpecifier * item);
      void removeItem (CmmPtrSpecifier * item);
      void removeAll ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmPtrSpecifierSect ();
   virtual CmmPtrSpecifierSect * conv_CmmPtrSpecifierSect ();
   virtual CmmPtrSpecifierSect * toPtrSpecifierSect ();
};

class CmmDotsParam : public CmmItem
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmDotsParam ();
   virtual CmmDotsParam * conv_CmmDotsParam ();
   virtual CmmDotsParam * toDotsParam ();
};

class CmmTypeid : public CmmBasic
{
public:
   CmmType * type_spec;
   CmmDeclarator * declarator;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmTypeid ();
   virtual CmmTypeid * conv_CmmTypeid ();
   virtual CmmTypeid * toTypeid ();
};

class CmmInitializer : public CmmBasic
{
public:
   bool a_default;
   bool a_delete;
   CmmInitItem * value;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmInitializer ();
   virtual CmmInitializer * conv_CmmInitializer ();
   virtual CmmInitializer * toInitializer ();
};

class CmmInitItem : public CmmBasic
{
public:

      CmmInitList * up = nullptr;
      CmmInitItem * prev = nullptr;
      CmmInitItem * next = nullptr;
      void insertBefore (CmmInitItem * item);
      void insertAfter (CmmInitItem * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmInitItem ();
   virtual CmmInitItem * conv_CmmInitItem ();
   virtual CmmInitItem * toInitItem ();
};

class CmmInitDesignated : public CmmInitItem
{
public:
   string name;
   CmmExpr * index;
   string sub_name;
   CmmInitItem * value;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmInitDesignated ();
   virtual CmmInitDesignated * conv_CmmInitDesignated ();
   virtual CmmInitDesignated * toInitDesignated ();
};

class CmmInitSimple : public CmmInitItem
{
public:
   CmmExpr * inner_expr;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmInitSimple ();
   virtual CmmInitSimple * conv_CmmInitSimple ();
   virtual CmmInitSimple * toInitSimple ();
};

class CmmInitList : public CmmInitItem
{
public:
   Sequence < CmmInitItem * > items;

      CmmInitItem * first = nullptr;
      CmmInitItem * last = nullptr;
      void syncItems ();
      void link_item (CmmInitItem * item, CmmInitItem * bef, CmmInitItem * aft);
      void insertFirst (CmmInitItem * item);
      void add (CmmInitItem * item);
      void removeItem (CmmInitItem * item);
      void removeAll ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmInitList ();
   virtual CmmInitList * conv_CmmInitList ();
   virtual CmmInitList * toInitList ();
};

class CmmAttr : public CmmBasic
{
public:
   CmmExpr * attr_expr;

      CmmAttrGroup * up = nullptr;
      CmmAttr * prev = nullptr;
      CmmAttr * next = nullptr;
      void insertBefore (CmmAttr * item);
      void insertAfter (CmmAttr * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmAttr ();
   virtual CmmAttr * conv_CmmAttr ();
   virtual CmmAttr * toAttr ();
};

class CmmAttrGroup : public CmmBasic
{
public:
   Sequence < CmmAttr * > items;

      CmmAttr * first = nullptr;
      CmmAttr * last = nullptr;
      void syncItems ();
      void link_item (CmmAttr * item, CmmAttr * bef, CmmAttr * aft);
      void insertFirst (CmmAttr * item);
      void add (CmmAttr * item);
      void removeItem (CmmAttr * item);
      void removeAll ();

      CmmAttrSect * up = nullptr;
      CmmAttrGroup * prev = nullptr;
      CmmAttrGroup * next = nullptr;
      void insertBefore (CmmAttrGroup * item);
      void insertAfter (CmmAttrGroup * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmAttrGroup ();
   virtual CmmAttrGroup * conv_CmmAttrGroup ();
   virtual CmmAttrGroup * toAttrGroup ();
};

class CmmAttrSect : public CmmBasic
{
public:
   Sequence < CmmAttrGroup * > items;

      CmmAttrGroup * first = nullptr;
      CmmAttrGroup * last = nullptr;
      void syncItems ();
      void link_item (CmmAttrGroup * item, CmmAttrGroup * bef, CmmAttrGroup * aft);
      void insertFirst (CmmAttrGroup * item);
      void add (CmmAttrGroup * item);
      void removeItem (CmmAttrGroup * item);
      void removeAll ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmAttrSect ();
   virtual CmmAttrSect * conv_CmmAttrSect ();
   virtual CmmAttrSect * toAttrSect ();
};

class CmmConstructorDecl : public CmmSimpleDecl
{
public:
   bool a_assign;
   string pure_value;
   bool a_pure;
   bool a_delete;
   bool a_default;
   CmmCtorInitializer * ctor_init;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmConstructorDecl ();
   virtual CmmConstructorDecl * conv_CmmConstructorDecl ();
   virtual CmmConstructorDecl * toConstructorDecl ();
};

class CmmNamespace : public CmmScope
{
public:
   string name;
   CmmAttrSect * attr;
   CmmItemSect * members;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmNamespace ();
   virtual CmmNamespace * conv_CmmNamespace ();
   virtual CmmNamespace * toNamespace ();
};

class CmmUsing : public CmmDecl
{
public:
   bool a_namespace;
   bool a_typename;
   CmmName * qual_name;
   CmmTypeid * alias_type;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmUsing ();
   virtual CmmUsing * conv_CmmUsing ();
   virtual CmmUsing * toUsing ();
};

class CmmExtern : public CmmDecl
{
public:
   string language;
   CmmItemSect * members;
   CmmItem * inner_declaration;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmExtern ();
   virtual CmmExtern * conv_CmmExtern ();
   virtual CmmExtern * toExtern ();
};

class CmmTypedef : public CmmDecl
{
public:
   CmmType * type_spec;
   CmmDeclarator * declarator;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmTypedef ();
   virtual CmmTypedef * conv_CmmTypedef ();
   virtual CmmTypedef * toTypedef ();
};

class CmmFriend : public CmmDecl
{
public:
   CmmItem * inner_declaration;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmFriend ();
   virtual CmmFriend * conv_CmmFriend ();
   virtual CmmFriend * toFriend ();
};

class CmmEnum : public CmmScope
{
public:
   bool a_scoped;
   string name;
   CmmType * base_type;
   CmmEnumSect * enum_items;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmEnum ();
   virtual CmmEnum * conv_CmmEnum ();
   virtual CmmEnum * toEnum ();
};

class CmmEnumSect : public CmmBasic
{
public:
   Sequence < CmmEnumItem * > items;

      CmmEnumItem * first = nullptr;
      CmmEnumItem * last = nullptr;
      void syncItems ();
      void link_item (CmmEnumItem * item, CmmEnumItem * bef, CmmEnumItem * aft);
      void insertFirst (CmmEnumItem * item);
      void add (CmmEnumItem * item);
      void removeItem (CmmEnumItem * item);
      void removeAll ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmEnumSect ();
   virtual CmmEnumSect * conv_CmmEnumSect ();
   virtual CmmEnumSect * toEnumSect ();
};

class CmmEnumItem : public CmmDecl
{
public:
   string name;
   CmmExpr * init_value;

      CmmEnumSect * up = nullptr;
      CmmEnumItem * prev = nullptr;
      CmmEnumItem * next = nullptr;
      void insertBefore (CmmEnumItem * item);
      void insertAfter (CmmEnumItem * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmEnumItem ();
   virtual CmmEnumItem * conv_CmmEnumItem ();
   virtual CmmEnumItem * toEnumItem ();
};

class CmmMemberVisibility : public CmmItem
{
public:
   CmmMemberVisibility_access access;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmMemberVisibility ();
   virtual CmmMemberVisibility * conv_CmmMemberVisibility ();
   virtual CmmMemberVisibility * toMemberVisibility ();
};

class CmmBaseSect : public CmmBasic
{
public:
   Sequence < CmmBaseItem * > items;

      CmmBaseItem * first = nullptr;
      CmmBaseItem * last = nullptr;
      void syncItems ();
      void link_item (CmmBaseItem * item, CmmBaseItem * bef, CmmBaseItem * aft);
      void insertFirst (CmmBaseItem * item);
      void add (CmmBaseItem * item);
      void removeItem (CmmBaseItem * item);
      void removeAll ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmBaseSect ();
   virtual CmmBaseSect * conv_CmmBaseSect ();
   virtual CmmBaseSect * toBaseSect ();
};

class CmmBaseItem : public CmmBasic
{
public:
   bool a_virtual;
   CmmBaseItem_access access;
   CmmName * from_cls;

      CmmBaseSect * up = nullptr;
      CmmBaseItem * prev = nullptr;
      CmmBaseItem * next = nullptr;
      void insertBefore (CmmBaseItem * item);
      void insertAfter (CmmBaseItem * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmBaseItem ();
   virtual CmmBaseItem * conv_CmmBaseItem ();
   virtual CmmBaseItem * toBaseItem ();
};

class CmmCtorInitializer : public CmmBasic
{
public:
   Sequence < CmmMemberInitializer * > items;

      CmmMemberInitializer * first = nullptr;
      CmmMemberInitializer * last = nullptr;
      void syncItems ();
      void link_item (CmmMemberInitializer * item, CmmMemberInitializer * bef, CmmMemberInitializer * aft);
      void insertFirst (CmmMemberInitializer * item);
      void add (CmmMemberInitializer * item);
      void removeItem (CmmMemberInitializer * item);
      void removeAll ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmCtorInitializer ();
   virtual CmmCtorInitializer * conv_CmmCtorInitializer ();
   virtual CmmCtorInitializer * toCtorInitializer ();
};

class CmmMemberInitializer : public CmmBasic
{
public:
   CmmSimpleName * simp_name;
   CmmTemplateArgSect * targs;
   bool a_brace;
   CmmItemSect * params;

      CmmCtorInitializer * up = nullptr;
      CmmMemberInitializer * prev = nullptr;
      CmmMemberInitializer * next = nullptr;
      void insertBefore (CmmMemberInitializer * item);
      void insertAfter (CmmMemberInitializer * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmMemberInitializer ();
   virtual CmmMemberInitializer * conv_CmmMemberInitializer ();
   virtual CmmMemberInitializer * toMemberInitializer ();
};

class CmmConvSpec : public CmmBasic
{
public:
   CmmType * type_spec;
   CmmPtrSpecifierSect * ptr_spec;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmConvSpec ();
   virtual CmmConvSpec * conv_CmmConvSpec ();
   virtual CmmConvSpec * toConvSpec ();
};

class CmmSpecialFuction : public CmmName
{
public:
   CmmConvSpec * conv;
   bool spec_new;
   bool spec_new_array;
   bool spec_delete;
   bool spec_delete_array;
   bool spec_add;
   bool spec_sub;
   bool spec_mul;
   bool spec_div;
   bool spec_mod;
   bool spec_xor;
   bool spec_and;
   bool spec_or;
   bool spec_not;
   bool spec_log_not;
   bool spec_assign;
   bool spec_lt;
   bool spec_gt;
   bool spec_add_assign;
   bool spec_sub_assign;
   bool spec_mul_assign;
   bool spec_div_assign;
   bool spec_mod_assign;
   bool spec_xor_assign;
   bool spec_and_assign;
   bool spec_or_assign;
   bool spec_shl;
   bool spec_shr;
   bool spec_shr_assign;
   bool spec_shl_assign;
   bool spec_eq;
   bool spec_ne;
   bool spec_le;
   bool spec_ge;
   bool spec_log_and;
   bool spec_log_or;
   bool spec_inc;
   bool spec_dec;
   bool spec_comma;
   bool spec_member_deref;
   bool spec_deref;
   bool spec_call;
   bool spec_index;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmSpecialFuction ();
   virtual CmmSpecialFuction * conv_CmmSpecialFuction ();
   virtual CmmSpecialFuction * toSpecialFuction ();
};

class CmmTemplate : public CmmDecl
{
public:
   CmmTemplateParamSect * params;
   CmmItem * inner_declaration;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmTemplate ();
   virtual CmmTemplate * conv_CmmTemplate ();
   virtual CmmTemplate * toTemplate ();
};

class CmmTemplateParamSect : public CmmBasic
{
public:
   Sequence < CmmTemplateParam * > items;

      CmmTemplateParam * first = nullptr;
      CmmTemplateParam * last = nullptr;
      void syncItems ();
      void link_item (CmmTemplateParam * item, CmmTemplateParam * bef, CmmTemplateParam * aft);
      void insertFirst (CmmTemplateParam * item);
      void add (CmmTemplateParam * item);
      void removeItem (CmmTemplateParam * item);
      void removeAll ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmTemplateParamSect ();
   virtual CmmTemplateParamSect * conv_CmmTemplateParamSect ();
   virtual CmmTemplateParamSect * toTemplateParamSect ();
};

class CmmTemplateTypeParam : public CmmTemplateParam
{
public:
   CmmTemplateParamSect * params;
   bool a_class;
   bool a_typename;
   bool a_variadic;
   CmmSimpleName * simp_name;
   CmmTypeid * default_type;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmTemplateTypeParam ();
   virtual CmmTemplateTypeParam * conv_CmmTemplateTypeParam ();
   virtual CmmTemplateTypeParam * toTemplateTypeParam ();
};

class CmmTemplateNormalParam : public CmmTemplateParam
{
public:
   CmmType * type_spec;
   bool a_pack;
   CmmDeclarator * declarator;
   CmmExpr * init;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmTemplateNormalParam ();
   virtual CmmTemplateNormalParam * conv_CmmTemplateNormalParam ();
   virtual CmmTemplateNormalParam * toTemplateNormalParam ();
};

class CmmTemplateArgSect : public CmmBasic
{
public:
   Sequence < CmmTemplateArg * > items;

      CmmTemplateArg * first = nullptr;
      CmmTemplateArg * last = nullptr;
      void syncItems ();
      void link_item (CmmTemplateArg * item, CmmTemplateArg * bef, CmmTemplateArg * aft);
      void insertFirst (CmmTemplateArg * item);
      void add (CmmTemplateArg * item);
      void removeItem (CmmTemplateArg * item);
      void removeAll ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmTemplateArgSect ();
   virtual CmmTemplateArgSect * conv_CmmTemplateArgSect ();
   virtual CmmTemplateArgSect * toTemplateArgSect ();
};

class CmmTemplateArg : public CmmBasic
{
public:
   CmmIntValue * const_value;
   CmmItem * value;

      CmmTemplateArgSect * up = nullptr;
      CmmTemplateArg * prev = nullptr;
      CmmTemplateArg * next = nullptr;
      void insertBefore (CmmTemplateArg * item);
      void insertAfter (CmmTemplateArg * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmTemplateArg ();
   virtual CmmTemplateArg * conv_CmmTemplateArg ();
   virtual CmmTemplateArg * toTemplateArg ();
};

class CmmTryStat : public CmmStat
{
public:
   CmmCompoundStat * body;
   CmmHandlerSect * handlers;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmTryStat ();
   virtual CmmTryStat * conv_CmmTryStat ();
   virtual CmmTryStat * toTryStat ();
};

class CmmHandlerSect : public CmmBasic
{
public:
   Sequence < CmmHandlerItem * > items;

      CmmHandlerItem * first = nullptr;
      CmmHandlerItem * last = nullptr;
      void syncItems ();
      void link_item (CmmHandlerItem * item, CmmHandlerItem * bef, CmmHandlerItem * aft);
      void insertFirst (CmmHandlerItem * item);
      void add (CmmHandlerItem * item);
      void removeItem (CmmHandlerItem * item);
      void removeAll ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmHandlerSect ();
   virtual CmmHandlerSect * conv_CmmHandlerSect ();
   virtual CmmHandlerSect * toHandlerSect ();
};

class CmmHandlerItem : public CmmBasic
{
public:
   CmmType * type_spec;
   CmmDeclarator * declarator;
   bool dots;
   CmmCompoundStat * body;

      CmmHandlerSect * up = nullptr;
      CmmHandlerItem * prev = nullptr;
      CmmHandlerItem * next = nullptr;
      void insertBefore (CmmHandlerItem * item);
      void insertAfter (CmmHandlerItem * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmHandlerItem ();
   virtual CmmHandlerItem * conv_CmmHandlerItem ();
   virtual CmmHandlerItem * toHandlerItem ();
};

class CmmThrowExpr : public CmmUnaryExpr
{
public:
   CmmExpr * inner_expr;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmThrowExpr ();
   virtual CmmThrowExpr * conv_CmmThrowExpr ();
   virtual CmmThrowExpr * toThrowExpr ();
};

class CmmExceptionSect : public CmmBasic
{
public:
   Sequence < CmmExceptionItem * > items;

      CmmExceptionItem * first = nullptr;
      CmmExceptionItem * last = nullptr;
      void syncItems ();
      void link_item (CmmExceptionItem * item, CmmExceptionItem * bef, CmmExceptionItem * aft);
      void insertFirst (CmmExceptionItem * item);
      void add (CmmExceptionItem * item);
      void removeItem (CmmExceptionItem * item);
      void removeAll ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmExceptionSect ();
   virtual CmmExceptionSect * conv_CmmExceptionSect ();
   virtual CmmExceptionSect * toExceptionSect ();
};

class CmmExceptionItem : public CmmBasic
{
public:
   CmmTypeid * type;

      CmmExceptionSect * up = nullptr;
      CmmExceptionItem * prev = nullptr;
      CmmExceptionItem * next = nullptr;
      void insertBefore (CmmExceptionItem * item);
      void insertAfter (CmmExceptionItem * item);
      void remove ();

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmExceptionItem ();
   virtual CmmExceptionItem * conv_CmmExceptionItem ();
   virtual CmmExceptionItem * toExceptionItem ();
};

class CmmCastExpr : public CmmExpr
{
public:
   CmmExpr * left;
   CmmExpr * right;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmCastExpr ();
   virtual CmmCastExpr * conv_CmmCastExpr ();
   virtual CmmCastExpr * toCastExpr ();
};

class CmmCommaExpr : public CmmBinaryExpr
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmCommaExpr ();
   virtual CmmCommaExpr * conv_CmmCommaExpr ();
   virtual CmmCommaExpr * toCommaExpr ();
};

class PropertyIfc
{
   public:
      virtual void add_bool (string name, bool value) {  }
      virtual void add_schar (string name, signed char value) {  }
      virtual void add_short (string name, short value) {  }
      virtual void add_int (string name, int value) {  }
      virtual void add_long_long (string name, long long value) {  }
      virtual void add_unsigned_char (string name, unsigned char value) {  }
      virtual void add_unsigned_short (string name, unsigned short value) {  }
      virtual void add_unsigned_int (string name, unsigned int value) {  }
      virtual void add_unsigned_long_long (string name, unsigned long long value) {  }
      virtual void add_string (string name, string value) {  }
      virtual void add_memory (string name, Memory value) {  }
      virtual void add_pointer (string name, CmmBasic * value) {  }
      virtual void add_unknown (string name) {  }

   public:
      PropertyIfc ();
};

class TreeIfc
{
   public:
      virtual void add (string name, CmmBasic * value) {  }

   public:
      TreeIfc ();
};

CLOSE_NAMESPACE

#endif //cmm_data.hpp
