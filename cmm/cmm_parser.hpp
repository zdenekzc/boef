#ifndef ___CMM_CMM_PARSER_HPP
#define ___CMM_CMM_PARSER_HPP

#include "envio.h"
#include "cmm_decl.h"
#include <string>
#include <vector>
using std::string;
using std::vector;
#include "dictionary.h"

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

typedef int CmmSymbol;
enum CmmBasicKind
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
   wordStat,
   textStat,
   eolStat,
   indentStat,
   unindentStat,
   newLineStat,
   emptyLineStat,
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
   newTypeId,
   newArrayLimit,
   cvSpecifier,
   ptrSpecifier,
   ptrSpecifierSect,
   initializerKind,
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

inline string toCmmBasicKind (CmmBasicKind value)
{
   switch (value)
   {
      case basicKind: return "basicKind";
      case itemKind: return "itemKind";
      case typeKind: return "typeKind";
      case declKind: return "declKind";
      case scopeKind: return "scopeKind";
      case classDecl: return "classDecl";
      case simpleDecl: return "simpleDecl";
      case constructorDecl: return "constructorDecl";
      case templateInstance: return "templateInstance";
      case namespaceDecl: return "namespaceDecl";
      case enumDecl: return "enumDecl";
      case usingDecl: return "usingDecl";
      case externDecl: return "externDecl";
      case typedefDecl: return "typedefDecl";
      case friendDecl: return "friendDecl";
      case enumItem: return "enumItem";
      case templateDecl: return "templateDecl";
      case declaratorKind: return "declaratorKind";
      case functionDeclarator: return "functionDeclarator";
      case pointerDeclarator: return "pointerDeclarator";
      case referenceDeclarator: return "referenceDeclarator";
      case basicDeclarator: return "basicDeclarator";
      case emptyDeclarator: return "emptyDeclarator";
      case nestedDeclarator: return "nestedDeclarator";
      case arrayDeclarator: return "arrayDeclarator";
      case constructorDeclarator: return "constructorDeclarator";
      case exprKind: return "exprKind";
      case nameExpr: return "nameExpr";
      case simpleName: return "simpleName";
      case globalName: return "globalName";
      case destructorName: return "destructorName";
      case compoundName: return "compoundName";
      case templateName: return "templateName";
      case specialName: return "specialName";
      case postfixExpr: return "postfixExpr";
      case callExpr: return "callExpr";
      case accessExpr: return "accessExpr";
      case fieldExpr: return "fieldExpr";
      case ptrFieldExpr: return "ptrFieldExpr";
      case indexExpr: return "indexExpr";
      case groupExpr: return "groupExpr";
      case postIncExpr: return "postIncExpr";
      case postDecExpr: return "postDecExpr";
      case unaryExpr: return "unaryExpr";
      case incExpr: return "incExpr";
      case decExpr: return "decExpr";
      case derefExpr: return "derefExpr";
      case addrExpr: return "addrExpr";
      case plusExpr: return "plusExpr";
      case minusExpr: return "minusExpr";
      case bitNotExpr: return "bitNotExpr";
      case logNotExpr: return "logNotExpr";
      case sizeofExpr: return "sizeofExpr";
      case noexceptExpr: return "noexceptExpr";
      case newExpr: return "newExpr";
      case deleteExpr: return "deleteExpr";
      case throwExpr: return "throwExpr";
      case binaryExpr: return "binaryExpr";
      case dotMemberExpr: return "dotMemberExpr";
      case arrowMemberExpr: return "arrowMemberExpr";
      case mulExpr: return "mulExpr";
      case divExpr: return "divExpr";
      case modExpr: return "modExpr";
      case addExpr: return "addExpr";
      case subExpr: return "subExpr";
      case shlExpr: return "shlExpr";
      case shrExpr: return "shrExpr";
      case ltExpr: return "ltExpr";
      case gtExpr: return "gtExpr";
      case leExpr: return "leExpr";
      case geExpr: return "geExpr";
      case eqExpr: return "eqExpr";
      case neExpr: return "neExpr";
      case bitAndExpr: return "bitAndExpr";
      case bitXorExpr: return "bitXorExpr";
      case bitOrExpr: return "bitOrExpr";
      case logAndExpr: return "logAndExpr";
      case logOrExpr: return "logOrExpr";
      case assignmentExpr: return "assignmentExpr";
      case assignExpr: return "assignExpr";
      case addAssignExpr: return "addAssignExpr";
      case subAssignExpr: return "subAssignExpr";
      case mulAssignExpr: return "mulAssignExpr";
      case divAssignExpr: return "divAssignExpr";
      case modAssignExpr: return "modAssignExpr";
      case shlAssignExpr: return "shlAssignExpr";
      case shrAssignExpr: return "shrAssignExpr";
      case andAssignExpr: return "andAssignExpr";
      case xorAssignExpr: return "xorAssignExpr";
      case orAssignExpr: return "orAssignExpr";
      case condExpr: return "condExpr";
      case commaExpr: return "commaExpr";
      case intValue: return "intValue";
      case realValue: return "realValue";
      case charValue: return "charValue";
      case stringValue: return "stringValue";
      case thisExpr: return "thisExpr";
      case lambdaExpr: return "lambdaExpr";
      case subexprExpr: return "subexprExpr";
      case modernCastExpr: return "modernCastExpr";
      case typeidExpr: return "typeidExpr";
      case declSpec: return "declSpec";
      case constSpec: return "constSpec";
      case volatileSpec: return "volatileSpec";
      case simpleType: return "simpleType";
      case typeName: return "typeName";
      case castExpr: return "castExpr";
      case statKind: return "statKind";
      case withStat: return "withStat";
      case wordStat: return "wordStat";
      case textStat: return "textStat";
      case eolStat: return "eolStat";
      case indentStat: return "indentStat";
      case unindentStat: return "unindentStat";
      case newLineStat: return "newLineStat";
      case emptyLineStat: return "emptyLineStat";
      case emptyStat: return "emptyStat";
      case compoundStat: return "compoundStat";
      case ifStat: return "ifStat";
      case whileStat: return "whileStat";
      case doStat: return "doStat";
      case forStat: return "forStat";
      case switchStat: return "switchStat";
      case caseStat: return "caseStat";
      case defaultStat: return "defaultStat";
      case breakStat: return "breakStat";
      case continueStat: return "continueStat";
      case returnStat: return "returnStat";
      case gotoStat: return "gotoStat";
      case simpleStat: return "simpleStat";
      case labelStat: return "labelStat";
      case tryStat: return "tryStat";
      case dotsParam: return "dotsParam";
      case visibilityKind: return "visibilityKind";
      case itemSect: return "itemSect";
      case templateParam: return "templateParam";
      case templateTypeParam: return "templateTypeParam";
      case templateNormalParam: return "templateNormalParam";
      case stringCont: return "stringCont";
      case stringItem: return "stringItem";
      case newTypeId: return "newTypeId";
      case newArrayLimit: return "newArrayLimit";
      case cvSpecifier: return "cvSpecifier";
      case ptrSpecifier: return "ptrSpecifier";
      case ptrSpecifierSect: return "ptrSpecifierSect";
      case initializerKind: return "initializerKind";
      case initSimple: return "initSimple";
      case initList: return "initList";
      case attrKind: return "attrKind";
      case attrGroup: return "attrGroup";
      case attrSect: return "attrSect";
      case enumSect: return "enumSect";
      case baseSect: return "baseSect";
      case baseItem: return "baseItem";
      case ctorInitializer: return "ctorInitializer";
      case memberInitializer: return "memberInitializer";
      case convSpec: return "convSpec";
      case templateParamSect: return "templateParamSect";
      case templateArgSect: return "templateArgSect";
      case templateArg: return "templateArg";
      case handlerSect: return "handlerSect";
      case handlerItem: return "handlerItem";
      case exceptionSect: return "exceptionSect";
      case exceptionItem: return "exceptionItem";
   }
   return "";
}

/* CmmBasic: podstrom nema souvisly rozsah tagu */
/* CmmItem: podstrom nema souvisly rozsah tagu */
const CmmBasicKind CmmItemSect_min_tag = itemSect;
const CmmBasicKind CmmItemSect_max_tag = itemSect;
/* CmmType: podstrom nema souvisly rozsah tagu */
const CmmBasicKind CmmDecl_min_tag = declKind;
const CmmBasicKind CmmDecl_max_tag = templateDecl;
const CmmBasicKind CmmScope_min_tag = scopeKind;
const CmmBasicKind CmmScope_max_tag = enumDecl;
const CmmBasicKind CmmClass_min_tag = classDecl;
const CmmBasicKind CmmClass_max_tag = classDecl;
const CmmBasicKind CmmSimpleDecl_min_tag = simpleDecl;
const CmmBasicKind CmmSimpleDecl_max_tag = constructorDecl;
const CmmBasicKind CmmDeclarator_min_tag = declaratorKind;
const CmmBasicKind CmmDeclarator_max_tag = constructorDeclarator;
const CmmBasicKind CmmFunctionDeclarator_min_tag = functionDeclarator;
const CmmBasicKind CmmFunctionDeclarator_max_tag = functionDeclarator;
const CmmBasicKind CmmStat_min_tag = statKind;
const CmmBasicKind CmmStat_max_tag = tryStat;
const CmmBasicKind CmmWithStat_min_tag = withStat;
const CmmBasicKind CmmWithStat_max_tag = withStat;
/* CmmExpr: podstrom nema souvisly rozsah tagu */
const CmmBasicKind CmmName_min_tag = nameExpr;
const CmmBasicKind CmmName_max_tag = specialName;
const CmmBasicKind CmmTemplateInstance_min_tag = templateInstance;
const CmmBasicKind CmmTemplateInstance_max_tag = templateInstance;
const CmmBasicKind CmmPostfixExpr_min_tag = postfixExpr;
const CmmBasicKind CmmPostfixExpr_max_tag = postDecExpr;
const CmmBasicKind CmmCallExpr_min_tag = callExpr;
const CmmBasicKind CmmCallExpr_max_tag = callExpr;
const CmmBasicKind CmmAccessExpr_min_tag = accessExpr;
const CmmBasicKind CmmAccessExpr_max_tag = ptrFieldExpr;
const CmmBasicKind CmmUnaryExpr_min_tag = unaryExpr;
const CmmBasicKind CmmUnaryExpr_max_tag = throwExpr;
/* CmmBinaryExpr: podstrom nema souvisly rozsah tagu */
const CmmBasicKind CmmArtificialStat_min_tag = wordStat;
const CmmBasicKind CmmArtificialStat_max_tag = emptyLineStat;
const CmmBasicKind CmmWordStat_min_tag = wordStat;
const CmmBasicKind CmmWordStat_max_tag = wordStat;
const CmmBasicKind CmmTextStat_min_tag = textStat;
const CmmBasicKind CmmTextStat_max_tag = textStat;
const CmmBasicKind CmmEolStat_min_tag = eolStat;
const CmmBasicKind CmmEolStat_max_tag = eolStat;
const CmmBasicKind CmmIndentStat_min_tag = indentStat;
const CmmBasicKind CmmIndentStat_max_tag = indentStat;
const CmmBasicKind CmmUnindentStat_min_tag = unindentStat;
const CmmBasicKind CmmUnindentStat_max_tag = unindentStat;
const CmmBasicKind CmmNewLineStat_min_tag = newLineStat;
const CmmBasicKind CmmNewLineStat_max_tag = newLineStat;
const CmmBasicKind CmmEmplyLineStat_min_tag = emptyLineStat;
const CmmBasicKind CmmEmplyLineStat_max_tag = emptyLineStat;
const CmmBasicKind CmmAssignmentExpr_min_tag = assignmentExpr;
const CmmBasicKind CmmAssignmentExpr_max_tag = assignmentExpr;
const CmmBasicKind CmmTemplateParam_min_tag = templateParam;
const CmmBasicKind CmmTemplateParam_max_tag = templateNormalParam;
const CmmBasicKind CmmSimpleName_min_tag = simpleName;
const CmmBasicKind CmmSimpleName_max_tag = simpleName;
const CmmBasicKind CmmGlobalName_min_tag = globalName;
const CmmBasicKind CmmGlobalName_max_tag = globalName;
const CmmBasicKind CmmDestructorName_min_tag = destructorName;
const CmmBasicKind CmmDestructorName_max_tag = destructorName;
const CmmBasicKind CmmCompoundName_min_tag = compoundName;
const CmmBasicKind CmmCompoundName_max_tag = compoundName;
const CmmBasicKind CmmTemplateName_min_tag = templateName;
const CmmBasicKind CmmTemplateName_max_tag = templateName;
const CmmBasicKind CmmIntValue_min_tag = intValue;
const CmmBasicKind CmmIntValue_max_tag = intValue;
const CmmBasicKind CmmRealValue_min_tag = realValue;
const CmmBasicKind CmmRealValue_max_tag = realValue;
const CmmBasicKind CmmCharValue_min_tag = charValue;
const CmmBasicKind CmmCharValue_max_tag = charValue;
const CmmBasicKind CmmStringValue_min_tag = stringValue;
const CmmBasicKind CmmStringValue_max_tag = stringValue;
const CmmBasicKind CmmStringCont_min_tag = stringCont;
const CmmBasicKind CmmStringCont_max_tag = stringCont;
const CmmBasicKind CmmStringItem_min_tag = stringItem;
const CmmBasicKind CmmStringItem_max_tag = stringItem;
const CmmBasicKind CmmThisExpr_min_tag = thisExpr;
const CmmBasicKind CmmThisExpr_max_tag = thisExpr;
const CmmBasicKind CmmLambdaExpr_min_tag = lambdaExpr;
const CmmBasicKind CmmLambdaExpr_max_tag = lambdaExpr;
const CmmBasicKind CmmSubexprExpr_min_tag = subexprExpr;
const CmmBasicKind CmmSubexprExpr_max_tag = subexprExpr;
const CmmBasicKind CmmModernCastExpr_min_tag = modernCastExpr;
const CmmBasicKind CmmModernCastExpr_max_tag = modernCastExpr;
const CmmBasicKind CmmTypeidExpr_min_tag = typeidExpr;
const CmmBasicKind CmmTypeidExpr_max_tag = typeidExpr;
const CmmBasicKind CmmIndexExpr_min_tag = indexExpr;
const CmmBasicKind CmmIndexExpr_max_tag = indexExpr;
const CmmBasicKind CmmGroupExpr_min_tag = groupExpr;
const CmmBasicKind CmmGroupExpr_max_tag = groupExpr;
const CmmBasicKind CmmFieldExpr_min_tag = fieldExpr;
const CmmBasicKind CmmFieldExpr_max_tag = fieldExpr;
const CmmBasicKind CmmPtrFieldExpr_min_tag = ptrFieldExpr;
const CmmBasicKind CmmPtrFieldExpr_max_tag = ptrFieldExpr;
const CmmBasicKind CmmPostIncExpr_min_tag = postIncExpr;
const CmmBasicKind CmmPostIncExpr_max_tag = postIncExpr;
const CmmBasicKind CmmPostDecExpr_min_tag = postDecExpr;
const CmmBasicKind CmmPostDecExpr_max_tag = postDecExpr;
const CmmBasicKind CmmIncExpr_min_tag = incExpr;
const CmmBasicKind CmmIncExpr_max_tag = incExpr;
const CmmBasicKind CmmDecExpr_min_tag = decExpr;
const CmmBasicKind CmmDecExpr_max_tag = decExpr;
const CmmBasicKind CmmDerefExpr_min_tag = derefExpr;
const CmmBasicKind CmmDerefExpr_max_tag = derefExpr;
const CmmBasicKind CmmAddrExpr_min_tag = addrExpr;
const CmmBasicKind CmmAddrExpr_max_tag = addrExpr;
const CmmBasicKind CmmPlusExpr_min_tag = plusExpr;
const CmmBasicKind CmmPlusExpr_max_tag = plusExpr;
const CmmBasicKind CmmMinusExpr_min_tag = minusExpr;
const CmmBasicKind CmmMinusExpr_max_tag = minusExpr;
const CmmBasicKind CmmBitNotExpr_min_tag = bitNotExpr;
const CmmBasicKind CmmBitNotExpr_max_tag = bitNotExpr;
const CmmBasicKind CmmLogNotExpr_min_tag = logNotExpr;
const CmmBasicKind CmmLogNotExpr_max_tag = logNotExpr;
const CmmBasicKind CmmSizeofExpr_min_tag = sizeofExpr;
const CmmBasicKind CmmSizeofExpr_max_tag = sizeofExpr;
const CmmBasicKind CmmNoexceptExpr_min_tag = noexceptExpr;
const CmmBasicKind CmmNoexceptExpr_max_tag = noexceptExpr;
const CmmBasicKind CmmNewExpr_min_tag = newExpr;
const CmmBasicKind CmmNewExpr_max_tag = newExpr;
const CmmBasicKind CmmNewTypeId_min_tag = newTypeId;
const CmmBasicKind CmmNewTypeId_max_tag = newTypeId;
const CmmBasicKind CmmNewArrayLimit_min_tag = newArrayLimit;
const CmmBasicKind CmmNewArrayLimit_max_tag = newArrayLimit;
const CmmBasicKind CmmDeleteExpr_min_tag = deleteExpr;
const CmmBasicKind CmmDeleteExpr_max_tag = deleteExpr;
const CmmBasicKind CmmEmptyStat_min_tag = emptyStat;
const CmmBasicKind CmmEmptyStat_max_tag = emptyStat;
const CmmBasicKind CmmCompoundStat_min_tag = compoundStat;
const CmmBasicKind CmmCompoundStat_max_tag = compoundStat;
const CmmBasicKind CmmIfStat_min_tag = ifStat;
const CmmBasicKind CmmIfStat_max_tag = ifStat;
const CmmBasicKind CmmWhileStat_min_tag = whileStat;
const CmmBasicKind CmmWhileStat_max_tag = whileStat;
const CmmBasicKind CmmDoStat_min_tag = doStat;
const CmmBasicKind CmmDoStat_max_tag = doStat;
const CmmBasicKind CmmForStat_min_tag = forStat;
const CmmBasicKind CmmForStat_max_tag = forStat;
const CmmBasicKind CmmSwitchStat_min_tag = switchStat;
const CmmBasicKind CmmSwitchStat_max_tag = switchStat;
const CmmBasicKind CmmCaseStat_min_tag = caseStat;
const CmmBasicKind CmmCaseStat_max_tag = caseStat;
const CmmBasicKind CmmDefaultStat_min_tag = defaultStat;
const CmmBasicKind CmmDefaultStat_max_tag = defaultStat;
const CmmBasicKind CmmBreakStat_min_tag = breakStat;
const CmmBasicKind CmmBreakStat_max_tag = breakStat;
const CmmBasicKind CmmContinueStat_min_tag = continueStat;
const CmmBasicKind CmmContinueStat_max_tag = continueStat;
const CmmBasicKind CmmReturnStat_min_tag = returnStat;
const CmmBasicKind CmmReturnStat_max_tag = returnStat;
const CmmBasicKind CmmGotoStat_min_tag = gotoStat;
const CmmBasicKind CmmGotoStat_max_tag = gotoStat;
const CmmBasicKind CmmSimpleStat_min_tag = simpleStat;
const CmmBasicKind CmmSimpleStat_max_tag = simpleStat;
const CmmBasicKind CmmLabelStat_min_tag = labelStat;
const CmmBasicKind CmmLabelStat_max_tag = labelStat;
const CmmBasicKind CmmDeclSpec_min_tag = declSpec;
const CmmBasicKind CmmDeclSpec_max_tag = declSpec;
const CmmBasicKind CmmConstSpecifier_min_tag = constSpec;
const CmmBasicKind CmmConstSpecifier_max_tag = constSpec;
const CmmBasicKind CmmVolatileSpecifier_min_tag = volatileSpec;
const CmmBasicKind CmmVolatileSpecifier_max_tag = volatileSpec;
const CmmBasicKind CmmSimpleType_min_tag = simpleType;
const CmmBasicKind CmmSimpleType_max_tag = simpleType;
const CmmBasicKind CmmTypename_min_tag = typeName;
const CmmBasicKind CmmTypename_max_tag = typeName;
const CmmBasicKind CmmPointerDeclarator_min_tag = pointerDeclarator;
const CmmBasicKind CmmPointerDeclarator_max_tag = pointerDeclarator;
const CmmBasicKind CmmReferenceDeclarator_min_tag = referenceDeclarator;
const CmmBasicKind CmmReferenceDeclarator_max_tag = referenceDeclarator;
const CmmBasicKind CmmCvSpecifier_min_tag = cvSpecifier;
const CmmBasicKind CmmCvSpecifier_max_tag = cvSpecifier;
const CmmBasicKind CmmBasicDeclarator_min_tag = basicDeclarator;
const CmmBasicKind CmmBasicDeclarator_max_tag = basicDeclarator;
const CmmBasicKind CmmEmptyDeclarator_min_tag = emptyDeclarator;
const CmmBasicKind CmmEmptyDeclarator_max_tag = emptyDeclarator;
const CmmBasicKind CmmNestedDeclarator_min_tag = nestedDeclarator;
const CmmBasicKind CmmNestedDeclarator_max_tag = nestedDeclarator;
const CmmBasicKind CmmArrayDeclarator_min_tag = arrayDeclarator;
const CmmBasicKind CmmArrayDeclarator_max_tag = arrayDeclarator;
const CmmBasicKind CmmConstructorDeclarator_min_tag = constructorDeclarator;
const CmmBasicKind CmmConstructorDeclarator_max_tag = constructorDeclarator;
const CmmBasicKind CmmPtrSpecifier_min_tag = ptrSpecifier;
const CmmBasicKind CmmPtrSpecifier_max_tag = ptrSpecifier;
const CmmBasicKind CmmPtrSpecifierSect_min_tag = ptrSpecifierSect;
const CmmBasicKind CmmPtrSpecifierSect_max_tag = ptrSpecifierSect;
const CmmBasicKind CmmDotsParam_min_tag = dotsParam;
const CmmBasicKind CmmDotsParam_max_tag = dotsParam;
const CmmBasicKind CmmInitializer_min_tag = initializerKind;
const CmmBasicKind CmmInitializer_max_tag = initializerKind;
const CmmBasicKind CmmInitItem_min_tag = initSimple;
const CmmBasicKind CmmInitItem_max_tag = initList;
const CmmBasicKind CmmInitSimple_min_tag = initSimple;
const CmmBasicKind CmmInitSimple_max_tag = initSimple;
const CmmBasicKind CmmInitList_min_tag = initList;
const CmmBasicKind CmmInitList_max_tag = initList;
const CmmBasicKind CmmAttr_min_tag = attrKind;
const CmmBasicKind CmmAttr_max_tag = attrKind;
const CmmBasicKind CmmAttrGroup_min_tag = attrGroup;
const CmmBasicKind CmmAttrGroup_max_tag = attrGroup;
const CmmBasicKind CmmAttrSect_min_tag = attrSect;
const CmmBasicKind CmmAttrSect_max_tag = attrSect;
const CmmBasicKind CmmConstructorDecl_min_tag = constructorDecl;
const CmmBasicKind CmmConstructorDecl_max_tag = constructorDecl;
const CmmBasicKind CmmNamespace_min_tag = namespaceDecl;
const CmmBasicKind CmmNamespace_max_tag = namespaceDecl;
const CmmBasicKind CmmUsing_min_tag = usingDecl;
const CmmBasicKind CmmUsing_max_tag = usingDecl;
const CmmBasicKind CmmExtern_min_tag = externDecl;
const CmmBasicKind CmmExtern_max_tag = externDecl;
const CmmBasicKind CmmTypedef_min_tag = typedefDecl;
const CmmBasicKind CmmTypedef_max_tag = typedefDecl;
const CmmBasicKind CmmFriend_min_tag = friendDecl;
const CmmBasicKind CmmFriend_max_tag = friendDecl;
const CmmBasicKind CmmEnum_min_tag = enumDecl;
const CmmBasicKind CmmEnum_max_tag = enumDecl;
const CmmBasicKind CmmEnumSect_min_tag = enumSect;
const CmmBasicKind CmmEnumSect_max_tag = enumSect;
const CmmBasicKind CmmEnumItem_min_tag = enumItem;
const CmmBasicKind CmmEnumItem_max_tag = enumItem;
const CmmBasicKind CmmMemberVisibility_min_tag = visibilityKind;
const CmmBasicKind CmmMemberVisibility_max_tag = visibilityKind;
const CmmBasicKind CmmBaseSect_min_tag = baseSect;
const CmmBasicKind CmmBaseSect_max_tag = baseSect;
const CmmBasicKind CmmBaseItem_min_tag = baseItem;
const CmmBasicKind CmmBaseItem_max_tag = baseItem;
const CmmBasicKind CmmCtorInitializer_min_tag = ctorInitializer;
const CmmBasicKind CmmCtorInitializer_max_tag = ctorInitializer;
const CmmBasicKind CmmMemberInitializer_min_tag = memberInitializer;
const CmmBasicKind CmmMemberInitializer_max_tag = memberInitializer;
const CmmBasicKind CmmConvSpec_min_tag = convSpec;
const CmmBasicKind CmmConvSpec_max_tag = convSpec;
const CmmBasicKind CmmSpecialFuction_min_tag = specialName;
const CmmBasicKind CmmSpecialFuction_max_tag = specialName;
const CmmBasicKind CmmTemplate_min_tag = templateDecl;
const CmmBasicKind CmmTemplate_max_tag = templateDecl;
const CmmBasicKind CmmTemplateParamSect_min_tag = templateParamSect;
const CmmBasicKind CmmTemplateParamSect_max_tag = templateParamSect;
const CmmBasicKind CmmTemplateTypeParam_min_tag = templateTypeParam;
const CmmBasicKind CmmTemplateTypeParam_max_tag = templateTypeParam;
const CmmBasicKind CmmTemplateNormalParam_min_tag = templateNormalParam;
const CmmBasicKind CmmTemplateNormalParam_max_tag = templateNormalParam;
const CmmBasicKind CmmTemplateArgSect_min_tag = templateArgSect;
const CmmBasicKind CmmTemplateArgSect_max_tag = templateArgSect;
const CmmBasicKind CmmTemplateArg_min_tag = templateArg;
const CmmBasicKind CmmTemplateArg_max_tag = templateArg;
const CmmBasicKind CmmTryStat_min_tag = tryStat;
const CmmBasicKind CmmTryStat_max_tag = tryStat;
const CmmBasicKind CmmHandlerSect_min_tag = handlerSect;
const CmmBasicKind CmmHandlerSect_max_tag = handlerSect;
const CmmBasicKind CmmHandlerItem_min_tag = handlerItem;
const CmmBasicKind CmmHandlerItem_max_tag = handlerItem;
const CmmBasicKind CmmThrowExpr_min_tag = throwExpr;
const CmmBasicKind CmmThrowExpr_max_tag = throwExpr;
const CmmBasicKind CmmExceptionSect_min_tag = exceptionSect;
const CmmBasicKind CmmExceptionSect_max_tag = exceptionSect;
const CmmBasicKind CmmExceptionItem_min_tag = exceptionItem;
const CmmBasicKind CmmExceptionItem_max_tag = exceptionItem;
const CmmBasicKind CmmCastExpr_min_tag = castExpr;
const CmmBasicKind CmmCastExpr_max_tag = castExpr;

enum CmmClassStyle
{
   classStyle,
   structStyle,
   unionStyle
};

inline string toCmmClassStyle (CmmClassStyle value)
{
   switch (value)
   {
      case classStyle: return "classStyle";
      case structStyle: return "structStyle";
      case unionStyle: return "unionStyle";
   }
   return "";
}


enum CmmModernCastExprCast_kind
{
   dynamicCast,
   staticCast,
   constCast,
   reinterpreterCast
};

inline string toCmmModernCastExprCast_kind (CmmModernCastExprCast_kind value)
{
   switch (value)
   {
      case dynamicCast: return "dynamicCast";
      case staticCast: return "staticCast";
      case constCast: return "constCast";
      case reinterpreterCast: return "reinterpreterCast";
   }
   return "";
}


enum CmmMemberVisibilityAccess
{
   privateAccess,
   protectedAccess,
   publicAccess
};

inline string toCmmMemberVisibilityAccess (CmmMemberVisibilityAccess value)
{
   switch (value)
   {
      case privateAccess: return "privateAccess";
      case protectedAccess: return "protectedAccess";
      case publicAccess: return "publicAccess";
   }
   return "";
}


enum CmmBaseItemAccess
{
   privateBase,
   protectedBase,
   publicBase,
   unknownBase
};

inline string toCmmBaseItemAccess (CmmBaseItemAccess value)
{
   switch (value)
   {
      case privateBase: return "privateBase";
      case protectedBase: return "protectedBase";
      case publicBase: return "publicBase";
      case unknownBase: return "unknownBase";
   }
   return "";
}


class CmmParser : public EnvInput
{
public:
   static const CmmSymbol NONE = 0;
   static const CmmSymbol IDENT = 1;
   static const CmmSymbol NUMBER = 2;
   static const CmmSymbol REAL_NUMBER = 3;
   static const CmmSymbol CHAR_LITERAL = 4;
   static const CmmSymbol STRING_LITERAL = 5;
   static const CmmSymbol separator = 6;
   static const CmmSymbol end_of_line = 7;
   static const CmmSymbol LOG_NOT = 8;
   static const CmmSymbol UNEQUAL = 9;
   static const CmmSymbol MOD = 10;
   static const CmmSymbol MOD_ASSIGN = 11;
   static const CmmSymbol BIT_AND = 12;
   static const CmmSymbol LOG_AND = 13;
   static const CmmSymbol BIT_AND_ASSIGN = 14;
   static const CmmSymbol LPAREN = 15;
   static const CmmSymbol RPAREN = 16;
   static const CmmSymbol STAR = 17;
   static const CmmSymbol MUL_ASSIGN = 18;
   static const CmmSymbol PLUS = 19;
   static const CmmSymbol INC = 20;
   static const CmmSymbol PLUS_ASSIGN = 21;
   static const CmmSymbol COMMA = 22;
   static const CmmSymbol MINUS = 23;
   static const CmmSymbol DEC = 24;
   static const CmmSymbol MINUS_ASSIGN = 25;
   static const CmmSymbol ARROW = 26;
   static const CmmSymbol ARROW_STAR = 27;
   static const CmmSymbol DOT = 28;
   static const CmmSymbol DOT_STAR = 29;
   static const CmmSymbol DOTS = 30;
   static const CmmSymbol SLASH = 31;
   static const CmmSymbol DIV_ASSIGN = 32;
   static const CmmSymbol COLON = 33;
   static const CmmSymbol SCOPE = 34;
   static const CmmSymbol SCOPE_STAR = 35;
   static const CmmSymbol SEMICOLON = 36;
   static const CmmSymbol LESS = 37;
   static const CmmSymbol SHL = 38;
   static const CmmSymbol SHL_ASSIGN = 39;
   static const CmmSymbol LESS_OR_EQUAL = 40;
   static const CmmSymbol ASSIGN = 41;
   static const CmmSymbol EQUAL = 42;
   static const CmmSymbol GREATER = 43;
   static const CmmSymbol GREATER_OR_EQUAL = 44;
   static const CmmSymbol SHR = 45;
   static const CmmSymbol SHR_ASSIGN = 46;
   static const CmmSymbol QUESTION = 47;
   static const CmmSymbol LBRACKET = 48;
   static const CmmSymbol LITERAL_1 = 49;
   static const CmmSymbol RBRACKET = 50;
   static const CmmSymbol BIT_XOR = 51;
   static const CmmSymbol BIT_XOR_ASSIGN = 52;
   static const CmmSymbol LBRACE = 53;
   static const CmmSymbol BIT_OR = 54;
   static const CmmSymbol BIT_OR_ASSIGN = 55;
   static const CmmSymbol LOG_OR = 56;
   static const CmmSymbol RBRACE = 57;
   static const CmmSymbol BIT_NOT = 58;
   static const CmmSymbol KEYWORD_bool = 59;
   static const CmmSymbol KEYWORD_break = 60;
   static const CmmSymbol KEYWORD_case = 61;
   static const CmmSymbol KEYWORD_catch = 62;
   static const CmmSymbol KEYWORD_char = 63;
   static const CmmSymbol KEYWORD_class = 64;
   static const CmmSymbol KEYWORD_const = 65;
   static const CmmSymbol KEYWORD_const_cast = 66;
   static const CmmSymbol KEYWORD_constexpr = 67;
   static const CmmSymbol KEYWORD_continue = 68;
   static const CmmSymbol KEYWORD_default = 69;
   static const CmmSymbol KEYWORD_delete = 70;
   static const CmmSymbol KEYWORD_do = 71;
   static const CmmSymbol KEYWORD_double = 72;
   static const CmmSymbol KEYWORD_dynamic_cast = 73;
   static const CmmSymbol KEYWORD_else = 74;
   static const CmmSymbol KEYWORD_enum = 75;
   static const CmmSymbol KEYWORD_explicit = 76;
   static const CmmSymbol KEYWORD_extern = 77;
   static const CmmSymbol KEYWORD_float = 78;
   static const CmmSymbol KEYWORD_for = 79;
   static const CmmSymbol KEYWORD_friend = 80;
   static const CmmSymbol KEYWORD_goto = 81;
   static const CmmSymbol KEYWORD_if = 82;
   static const CmmSymbol KEYWORD_inline = 83;
   static const CmmSymbol KEYWORD_int = 84;
   static const CmmSymbol KEYWORD_long = 85;
   static const CmmSymbol KEYWORD_mutable = 86;
   static const CmmSymbol KEYWORD_namespace = 87;
   static const CmmSymbol KEYWORD_new = 88;
   static const CmmSymbol KEYWORD_noexcept = 89;
   static const CmmSymbol KEYWORD_operator = 90;
   static const CmmSymbol KEYWORD_override = 91;
   static const CmmSymbol KEYWORD_private = 92;
   static const CmmSymbol KEYWORD_protected = 93;
   static const CmmSymbol KEYWORD_public = 94;
   static const CmmSymbol KEYWORD_register = 95;
   static const CmmSymbol KEYWORD_reinterpret_cast = 96;
   static const CmmSymbol KEYWORD_return = 97;
   static const CmmSymbol KEYWORD_short = 98;
   static const CmmSymbol KEYWORD_signed = 99;
   static const CmmSymbol KEYWORD_sizeof = 100;
   static const CmmSymbol KEYWORD_static = 101;
   static const CmmSymbol KEYWORD_static_cast = 102;
   static const CmmSymbol KEYWORD_struct = 103;
   static const CmmSymbol KEYWORD_switch = 104;
   static const CmmSymbol KEYWORD_template = 105;
   static const CmmSymbol KEYWORD_this = 106;
   static const CmmSymbol KEYWORD_throw = 107;
   static const CmmSymbol KEYWORD_try = 108;
   static const CmmSymbol KEYWORD_typedef = 109;
   static const CmmSymbol KEYWORD_typeid = 110;
   static const CmmSymbol KEYWORD_typename = 111;
   static const CmmSymbol KEYWORD_union = 112;
   static const CmmSymbol KEYWORD_unsigned = 113;
   static const CmmSymbol KEYWORD_using = 114;
   static const CmmSymbol KEYWORD_virtual = 115;
   static const CmmSymbol KEYWORD_void = 116;
   static const CmmSymbol KEYWORD_volatile = 117;
   static const CmmSymbol KEYWORD_wchar_t = 118;
   static const CmmSymbol KEYWORD_while = 119;

   Dictionary <string, CmmSymbol> keyword_dict;
   CmmSimpleName * parse_simple_name ();
   CmmName * parse_global_variant ();
   CmmGlobalName * parse_global_name ();
   CmmName * parse_base_variant ();
   CmmName * parse_base_name ();
   CmmDestructorName * parse_destructor_name ();
   CmmName * parse_cont_variant ();
   CmmCompoundName * parse_cont_name (CmmName * store);
   CmmTemplateName * parse_template_name (CmmName * store);
   CmmName * parse_field_name ();
   CmmName * parse_field_scoped_name ();
   CmmName * parse_field_start ();
   CmmName * parse_qualified_name ();
   CmmExpr * parse_primary_expr ();
   CmmName * parse_ident_expr ();
   CmmIntValue * parse_int_value ();
   CmmRealValue * parse_real_value ();
   CmmCharValue * parse_char_value ();
   CmmStringValue * parse_string_value ();
   CmmStringCont * parse_string_cont ();
   CmmStringItem * parse_string_item ();
   CmmThisExpr * parse_this_expr ();
   CmmLambdaExpr * parse_lambda_expr ();
   CmmSubexprExpr * parse_subexpr_expr ();
   CmmExpr * parse_postfix_start ();
   CmmModernCastExpr * parse_modern_cast_expr ();
   CmmTypeidExpr * parse_typeid_expr ();
   CmmExpr * parse_postfix_expr ();
   CmmIndexExpr * parse_index_expr (CmmExpr * store);
   CmmCallExpr * parse_call_expr (CmmExpr * store);
   CmmCallExpr * parse_brace_call_expr (CmmExpr * store);
   CmmGroupExpr * parse_group_expr (CmmExpr * store);
   CmmFieldExpr * parse_field_expr (CmmExpr * store);
   CmmPtrFieldExpr * parse_ptr_field_expr (CmmExpr * store);
   CmmPostIncExpr * parse_post_inc_expr (CmmExpr * store);
   CmmPostDecExpr * parse_post_dec_expr (CmmExpr * store);
   CmmItemSect * parse_expr_list ();
   CmmExpr * parse_unary_expr ();
   CmmIncExpr * parse_inc_expr ();
   CmmDecExpr * parse_dec_expr ();
   CmmDerefExpr * parse_deref_expr ();
   CmmAddrExpr * parse_addr_expr ();
   CmmPlusExpr * parse_plus_expr ();
   CmmMinusExpr * parse_minus_expr ();
   CmmBitNotExpr * parse_bit_not_expr ();
   CmmLogNotExpr * parse_log_not_expr ();
   CmmSizeofExpr * parse_sizeof_expr ();
   CmmNoexceptExpr * parse_noexcept_expr ();
   CmmNewExpr * parse_allocation_expr ();
   CmmNewTypeId * parse_new_type_id ();
   CmmNewArrayLimit * parse_allocation_array_limit ();
   CmmDeleteExpr * parse_deallocation_expr ();
   CmmExpr * parse_cast_expr ();
   CmmExpr * parse_pm_expr ();
   CmmExpr * parse_multiplicative_expr ();
   CmmExpr * parse_additive_expr ();
   CmmExpr * parse_shift_expr ();
   CmmExpr * parse_relational_expr ();
   CmmExpr * parse_equality_expr ();
   CmmExpr * parse_and_expr ();
   CmmExpr * parse_exclusive_or_expr ();
   CmmExpr * parse_inclusive_or_expr ();
   CmmExpr * parse_logical_and_expr ();
   CmmExpr * parse_logical_or_expr ();
   CmmExpr * parse_assignment_expr ();
   CmmExpr * parse_comma_expr ();
   CmmExpr * parse_expr ();
   CmmExpr * parse_const_expr ();
   CmmItem * parse_stat ();
   CmmItem * parse_nested_stat ();
   CmmItem * parse_tail_stat ();
   CmmEmptyStat * parse_empty_stat ();
   CmmCompoundStat * parse_compound_stat ();
   CmmItemSect * parse_statement_list ();
   CmmIfStat * parse_if_stat ();
   CmmWhileStat * parse_while_stat ();
   CmmDoStat * parse_do_stat ();
   CmmForStat * parse_for_stat ();
   CmmSwitchStat * parse_switch_stat ();
   CmmCaseStat * parse_case_stat ();
   CmmDefaultStat * parse_default_stat ();
   CmmBreakStat * parse_break_stat ();
   CmmContinueStat * parse_continue_stat ();
   CmmReturnStat * parse_return_stat ();
   CmmGotoStat * parse_goto_stat ();
   CmmItem * parse_flexible_stat ();
   CmmSimpleStat * parse_simple_stat (CmmExpr * store);
   CmmLabelStat * parse_label_stat (CmmExpr * store);
   CmmWithStat * parse_with_stat (CmmExpr * store);
   CmmItem * parse_versatile_expr ();
   CmmDeclSpec * parse_decl_specifier ();
   CmmConstSpecifier * parse_const_specifier ();
   CmmVolatileSpecifier * parse_volatile_specifier ();
   CmmSimpleType * parse_simple_type ();
   CmmTypename * parse_type_name ();
   CmmType * parse_type_specifiers ();
   CmmPointerDeclarator * parse_pointer_declarator ();
   CmmReferenceDeclarator * parse_reference_declarator ();
   CmmCvSpecifier * parse_cv_specifier_list ();
   CmmBasicDeclarator * parse_basic_declarator ();
   CmmEmptyDeclarator * parse_empty_declarator ();
   CmmNestedDeclarator * parse_nested_declarator ();
   CmmArrayDeclarator * parse_array_declarator (CmmDeclarator * store);
   CmmFunctionDeclarator * parse_function_declarator (CmmDeclarator * store);
   CmmDeclarator * parse_entry_declarator ();
   CmmDeclarator * parse_continue_declarator ();
   CmmDeclarator * parse_declarator ();
   CmmDeclarator * parse_simple_declarator ();
   CmmDeclarator * parse_common_declarator ();
   CmmDeclarator * parse_constructor_declarator ();
   CmmConstructorDeclarator * parse_constructor_declarator_detail ();
   CmmPtrSpecifier * parse_ptr_specifier ();
   CmmPtrSpecifierSect * parse_ptr_specifier_list ();
   CmmItemSect * parse_parameter_declaration_list ();
   CmmItem * parse_parameter_declaration ();
   CmmSimpleDecl * parse_plain_parameter ();
   CmmDotsParam * parse_dots_parameter ();
   CmmTypeid * parse_type_id ();
   CmmInitializer * parse_initializer ();
   CmmInitItem * parse_initializer_item ();
   CmmInitSimple * parse_simple_initializer ();
   CmmInitList * parse_initializer_list ();
   CmmAttr * parse_attr_item ();
   CmmAttrGroup * parse_attr_group ();
   CmmAttrSect * parse_attr_list ();
   CmmSimpleDecl * parse_simple_declaration (CmmExpr * store);
   CmmItemSect * parse_continue_list ();
   CmmItem * parse_continue_item ();
   CmmSimpleDecl * parse_continue_declaration ();
   CmmConstructorDecl * parse_constructor_declaration (CmmExpr * store);
   CmmItem * parse_condition ();
   CmmSimpleDecl * parse_condition_declaration (CmmExpr * store);
   CmmSimpleStat * parse_condition_value (CmmExpr * store);
   CmmItemSect * parse_declaration_list ();
   CmmItem * parse_declaration ();
   CmmNamespace * parse_namespace_declaration ();
   CmmUsing * parse_using_declaration ();
   CmmExtern * parse_extern_declaration ();
   CmmTypedef * parse_typedef_declaration ();
   CmmType * parse_typedef_type ();
   CmmFriend * parse_friend_declaration ();
   CmmEnum * parse_enum_declaration ();
   CmmEnumSect * parse_enum_list ();
   CmmEnumItem * parse_enumerator ();
   CmmClass * parse_class_declaration ();
   CmmMemberVisibility * parse_member_visibility ();
   CmmItem * parse_member_item ();
   CmmItemSect * parse_member_list ();
   CmmBaseSect * parse_base_specifier_list ();
   CmmBaseItem * parse_base_specifier ();
   CmmCtorInitializer * parse_ctor_initializer ();
   CmmMemberInitializer * parse_member_initializer ();
   CmmConvSpec * parse_conversion_specifiers ();
   CmmSpecialFuction * parse_special_function ();
   CmmTemplate * parse_template_declaration ();
   CmmTemplateParamSect * parse_template_param_list ();
   CmmTemplateParam * parse_template_param ();
   CmmTemplateTypeParam * parse_template_type_param ();
   CmmTemplateNormalParam * parse_template_normal_param ();
   CmmTemplateArgSect * parse_template_arg_list ();
   CmmTemplateArg * parse_template_arg ();
   CmmTryStat * parse_try_stat ();
   CmmHandlerSect * parse_handler_list ();
   CmmHandlerItem * parse_handler ();
   CmmThrowExpr * parse_throw_expr ();
   CmmExceptionSect * parse_exception_specification ();
   CmmExceptionItem * parse_exception_specification_item ();
   bool isSymbol (CmmSymbol sym);
   void checkSymbol (CmmSymbol sym);
   bool testSymbols (const unsigned char table [ ]);
   void stop (string msg);
   void stop_str ();
   void lookupKeyword ();
   void processSeparator ();
   string tokenToString (CmmSymbol value);
   void translate ();
   void storeLocation (CmmBasic * item);
   virtual void on_binary_expr (CmmExpr * item);
   virtual bool is_binary_expression (CmmExpr * item);
   virtual bool is_postfix_expression (CmmExpr * item);
   virtual bool is_cast_expression (CmmExpr * item);
   virtual void on_ident_expr (CmmName * item);
   virtual void on_int_value (CmmIntValue * item);
   virtual void on_real_value (CmmRealValue * item);
   virtual void on_char_value (CmmCharValue * item);
   virtual void on_string_value (CmmStringValue * item);
   virtual void on_this_expr (CmmThisExpr * item);
   virtual void on_subexpr_expr (CmmSubexprExpr * item);
   virtual void on_modern_cast_expr (CmmModernCastExpr * item);
   virtual void on_typeid_expr (CmmTypeidExpr * item);
   virtual void on_type_name (CmmTypename * item);
   virtual void on_simple_type (CmmSimpleType * item);
   virtual void on_const_specifier (CmmConstSpecifier * item);
   virtual void on_volatile_specifier (CmmVolatileSpecifier * item);
   virtual void on_decl_specifier (CmmDeclSpec * item);
   virtual void on_index_expr (CmmIndexExpr * item);
   virtual void on_call_expr (CmmCallExpr * item);
   virtual void on_field_expr (CmmFieldExpr * item);
   virtual void on_ptr_field_expr (CmmPtrFieldExpr * item);
   virtual void on_post_inc_expr (CmmPostIncExpr * item);
   virtual void on_post_dec_expr (CmmPostDecExpr * item);
   virtual void on_bit_not_expr (CmmBitNotExpr * item);
   virtual void on_inc_expr (CmmIncExpr * item);
   virtual void on_dec_expr (CmmDecExpr * item);
   virtual void on_deref_expr (CmmDerefExpr * item);
   virtual void on_addr_expr (CmmAddrExpr * item);
   virtual void on_plus_expr (CmmPlusExpr * item);
   virtual void on_minus_expr (CmmMinusExpr * item);
   virtual void on_log_not_expr (CmmLogNotExpr * item);
   virtual void on_sizeof_expr (CmmSizeofExpr * item);
   virtual void on_allocation_expr (CmmNewExpr * item);
   virtual void on_deallocation_expr (CmmDeleteExpr * item);
   virtual void on_throw_expr (CmmThrowExpr * item);
   virtual void on_simple_name (CmmSimpleName * item);
   virtual void on_base_name (CmmName * item);
   virtual void on_cont_name (CmmCompoundName * item);
   virtual void on_template_name (CmmTemplateName * item);
   virtual bool is_template_name (CmmName * item);
   virtual void on_middle_bit_not_expr (CmmBitNotExpr * item);
   virtual void on_expr (CmmExpr * item);
   virtual void on_open_compound_statement (CmmCompoundStat * item);
   virtual void on_close_compound_statement (CmmCompoundStat * item);
   virtual void on_declaration (CmmItemSect * item);
   virtual void on_open_if_statement (CmmIfStat * item);
   virtual void on_close_if_statement (CmmIfStat * item);
   virtual void on_open_while_statement (CmmWhileStat * item);
   virtual void on_close_while_statement (CmmWhileStat * item);
   virtual void on_open_for_statement (CmmForStat * item);
   virtual void on_close_for_statement (CmmForStat * item);
   virtual void on_open_switch_statement (CmmSwitchStat * item);
   virtual void on_close_switch_statement (CmmSwitchStat * item);
   virtual bool is_label_stat (CmmItem * item);
   virtual bool is_simple_stat (CmmItem * item);
   virtual bool is_with_stat (CmmItem * item);
   virtual bool is_constructor (CmmItem * item);
   virtual void on_open_simple_stat (CmmSimpleStat * item);
   virtual void on_simple_statement (CmmSimpleStat * item);
   virtual void on_open_with_stat (CmmWithStat * item);
   virtual void on_close_with_stat (CmmWithStat * item);
   virtual void on_middle_decl_specifier (CmmDeclSpec * item);
   virtual void on_open_function_params (CmmFunctionDeclarator * item);
   virtual void on_close_function_params (CmmFunctionDeclarator * item);
   virtual void on_simple_declarator (CmmDeclarator * item);
   virtual void on_initializer (CmmSimpleDecl * item);
   virtual void on_parameter_item (CmmSimpleDecl * item);
   virtual void on_open_simple_declaration (CmmSimpleDecl * item);
   virtual void on_simple_item (CmmSimpleDecl * item);
   virtual void on_open_function (CmmSimpleDecl * item);
   virtual void on_close_function (CmmSimpleDecl * item);
   virtual void on_simple_declaration (CmmSimpleDecl * item);
   virtual void on_continue_declaration (CmmSimpleDecl * item);
   virtual void on_open_constructor_declaration (CmmConstructorDecl * item);
   virtual bool is_expression (CmmItem * item);
   virtual void on_declaration_list (CmmItemSect * item);
   virtual void on_added_declaration (CmmItemSect * item);
   virtual void on_start_namespace (CmmNamespace * item);
   virtual void on_namespace (CmmNamespace * item);
   virtual void on_open_namespace (CmmNamespace * item);
   virtual void on_close_namespace (CmmNamespace * item);
   virtual void on_stop_namespace (CmmNamespace * item);
   virtual void on_using (CmmUsing * item);
   virtual void on_typedef (CmmTypedef * item);
   virtual void on_start_enum (CmmEnum * item);
   virtual void on_enum (CmmEnum * item);
   virtual void on_open_enum (CmmEnum * item);
   virtual void on_close_enum (CmmEnum * item);
   virtual void on_stop_enum (CmmEnum * item);
   virtual void on_enum_item (CmmEnumItem * item);
   virtual void on_start_class (CmmClass * item);
   virtual void on_class (CmmClass * item);
   virtual void on_open_class (CmmClass * item);
   virtual void on_close_class (CmmClass * item);
   virtual void on_stop_class (CmmClass * item);
   virtual void on_member_visibility (CmmMemberVisibility * item);
   virtual void on_start_member_item (CmmItemSect * item);
   virtual void on_member_initializer (CmmMemberInitializer * item);
   virtual void on_template_params (CmmTemplate * item);
   virtual void on_template_declaration (CmmTemplate * item);
   CmmParser ();
   string conv (int sym) { return tokenToString ((CmmSymbol) sym); }
   bool isIdentToken () { return symbol == IDENT; }
};

typedef CmmParser CmmLexer;

class CmmBasic
{
public:
   CmmBasicKind kind;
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
   string expr_alias;
   bool constructor_flag;
   bool destructor_flag;
   bool type_flag;
   bool move_statement;
   bool skip_code;
   bool move_variable;
   string alt_assign;
   string alt_assign_param;
   int alt_assign_index;
   string alt_display;
   string alt_read;
   string alt_store;
   string alt_read_json;
   string alt_write_json;
   string alt_read_xml;
   string alt_write_xml;
   CmmExpr * alt_connect_expr;
   bool alt_connect_owner;
   string alt_connect_from;
   string alt_connect_signal;
   string alt_connect_cls;
   string alt_connect;
   bool extra_assign;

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
   CmmClassStyle style;
   string name;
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
   CmmItemSect * continue_block;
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
   bool a_brace;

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
   bool by_reference;
   CmmCompoundStat * body;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   CmmLambdaExpr ();
   virtual CmmLambdaExpr * conv_CmmLambdaExpr ();
   virtual CmmLambdaExpr * toLambdaExpr ();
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
   CmmModernCastExprCast_kind cast_kind;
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
   CmmNewTypeId * type1;
   CmmTypeid * type2;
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
   bool a_long;
   bool a_long_long;
   bool a_char;
   bool a_int;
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
   CmmCtorInitializer * ctor_init;
   bool a_assign;
   string pure_value;
   bool a_pure;
   bool a_delete;
   bool a_default;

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
   CmmMemberVisibilityAccess access;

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
   CmmBaseItemAccess access;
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
   bool spec_shl_assign;
   bool spec_shr_assign;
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

CLOSE_NAMESPACE

#endif //___CMM_CMM_PARSER_HPP
