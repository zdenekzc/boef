#include "cmm_data.hpp"

OPEN_NAMESPACE

string toBasic_kind (CmmBasic_kind value)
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
      case artificialStat_Kind: return "artificialStat_Kind";
      case wordStat: return "wordStat";
      case textStat: return "textStat";
      case eolStat: return "eolStat";
      case indentStat: return "indentStat";
      case unindentStat: return "unindentStat";
      case newLineStat: return "newLineStat";
      case emptyLineStat: return "emptyLineStat";
      case destroyStat: return "destroyStat";
      case returnCleanStat: return "returnCleanStat";
      case tempInitStat: return "tempInitStat";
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
      case lambdaCaptures: return "lambdaCaptures";
      case lambdaCapture: return "lambdaCapture";
      case newTypeId: return "newTypeId";
      case newArrayLimit: return "newArrayLimit";
      case cvSpecifier: return "cvSpecifier";
      case ptrSpecifier: return "ptrSpecifier";
      case ptrSpecifierSect: return "ptrSpecifierSect";
      case typeid_Kind: return "typeid_Kind";
      case initializerKind: return "initializerKind";
      case initItem_Kind: return "initItem_Kind";
      case initDesignated: return "initDesignated";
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

string toClass_style (CmmClass_style value)
{
   switch (value)
   {
      case classStyle: return "classStyle";
      case structStyle: return "structStyle";
      case unionStyle: return "unionStyle";
   }
   return "";
}

string toModernCastExpr_cast_kind (CmmModernCastExpr_cast_kind value)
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

string toMemberVisibility_access (CmmMemberVisibility_access value)
{
   switch (value)
   {
      case privateAccess: return "privateAccess";
      case protectedAccess: return "protectedAccess";
      case publicAccess: return "publicAccess";
   }
   return "";
}

string toBaseItem_access (CmmBaseItem_access value)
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

CmmDestroyStat * CmmBasic::conv_CmmDestroyStat ()
{
      return NULL;
}

CmmDestroyStat * CmmBasic::toDestroyStat ()
{
      return NULL;
}

CmmReturnCleanStat * CmmBasic::conv_CmmReturnCleanStat ()
{
      return NULL;
}

CmmReturnCleanStat * CmmBasic::toReturnCleanStat ()
{
      return NULL;
}

CmmTempInitStat * CmmBasic::conv_CmmTempInitStat ()
{
      return NULL;
}

CmmTempInitStat * CmmBasic::toTempInitStat ()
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

CmmLambdaCaptures * CmmBasic::conv_CmmLambdaCaptures ()
{
      return NULL;
}

CmmLambdaCaptures * CmmBasic::toLambdaCaptures ()
{
      return NULL;
}

CmmLambdaCapture * CmmBasic::conv_CmmLambdaCapture ()
{
      return NULL;
}

CmmLambdaCapture * CmmBasic::toLambdaCapture ()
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

CmmInitDesignated * CmmBasic::conv_CmmInitDesignated ()
{
      return NULL;
}

CmmInitDesignated * CmmBasic::toInitDesignated ()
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
   constructor_flag (false),
   destructor_flag (false),
   type_flag (false),
   move_statement (false),
   skip_code (false),
   move_variable (false),
   alt_info (NULL)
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
   item_unit (0),
   clang_decl (NULL),
   clang_value (NULL),
   clang_func_type (NULL),
   clang_is_ref (false),
   clang_inx (0),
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
   clang_struct_type (NULL),
   style (CmmClass_style (0)),
   name (""),
   a_skipped_spec (false),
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
   temp_storage (false),
   elem_init (NULL),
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
   a_deferred_init (false),
   continue_block (NULL),
   a_deferred (false),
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
   a_volatile (false),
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
   clang_value (NULL),
   clang_is_ref (false),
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
   extra_assign (false),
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
   param_list (NULL)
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
      kind = artificialStat_Kind;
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

CmmDestroyStat::CmmDestroyStat () :
   var (NULL)
{
      kind = destroyStat;
}

CmmDestroyStat * CmmDestroyStat::conv_CmmDestroyStat ()
{
      return this;
}

CmmDestroyStat * CmmDestroyStat::toDestroyStat ()
{
      return this;
}

CmmReturnCleanStat::CmmReturnCleanStat () :
   return_expr (NULL),
   cleanup (NULL)
{
      kind = returnCleanStat;
}

CmmReturnCleanStat * CmmReturnCleanStat::conv_CmmReturnCleanStat ()
{
      return this;
}

CmmReturnCleanStat * CmmReturnCleanStat::toReturnCleanStat ()
{
      return this;
}

CmmTempInitStat::CmmTempInitStat () :
   var (NULL),
   from (NULL),
   elem (0)
{
      kind = tempInitStat;
}

CmmTempInitStat * CmmTempInitStat::conv_CmmTempInitStat ()
{
      return this;
}

CmmTempInitStat * CmmTempInitStat::toTempInitStat ()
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
   captures (NULL),
   has_parameters (false),
   parameters (NULL),
   a_mutable (false),
   result_type (NULL),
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

CmmLambdaCaptures::CmmLambdaCaptures () :
   items ()
{
      kind = lambdaCaptures;
}

CmmLambdaCaptures * CmmLambdaCaptures::conv_CmmLambdaCaptures ()
{
      return this;
}

CmmLambdaCaptures * CmmLambdaCaptures::toLambdaCaptures ()
{
      return this;
}

CmmLambdaCapture::CmmLambdaCapture () :
   by_copy (false),
   by_reference (false),
   name (""),
   a_this (false)
{
      kind = lambdaCapture;
}

CmmLambdaCapture * CmmLambdaCapture::conv_CmmLambdaCapture ()
{
      return this;
}

CmmLambdaCapture * CmmLambdaCapture::toLambdaCapture ()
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
   cast_kind (CmmModernCastExpr_cast_kind (0)),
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
   a_pack (false),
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
   place (NULL),
   type1 (NULL),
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
   case_expr (NULL),
   case_high (NULL)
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
   a_friend (false),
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
   a_int (false),
   a_long (false),
   a_long_long (false),
   a_char (false),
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
   cv_spec (NULL),
   a_pack (false)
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
   cv_spec (NULL),
   a_pack (false)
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
   a_override (false),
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
      kind = typeid_Kind;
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
      kind = initItem_Kind;
}

CmmInitItem * CmmInitItem::conv_CmmInitItem ()
{
      return this;
}

CmmInitItem * CmmInitItem::toInitItem ()
{
      return this;
}

CmmInitDesignated::CmmInitDesignated () :
   name (""),
   index (NULL),
   sub_name (""),
   value (NULL)
{
      kind = initDesignated;
}

CmmInitDesignated * CmmInitDesignated::conv_CmmInitDesignated ()
{
      return this;
}

CmmInitDesignated * CmmInitDesignated::toInitDesignated ()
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
   a_assign (false),
   pure_value (""),
   a_pure (false),
   a_delete (false),
   a_default (false),
   ctor_init (NULL)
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
   a_typename (false),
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
   access (CmmMemberVisibility_access (0))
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
   access (CmmBaseItem_access (0)),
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
   spec_shr_assign (false),
   spec_shl_assign (false),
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
   a_pack (false),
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
   const_value (NULL),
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
   prop->add_string ("kind", toBasic_kind (this->kind));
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
   prop->add_bool ("constructor_flag", this->constructor_flag);
   prop->add_bool ("destructor_flag", this->destructor_flag);
   prop->add_bool ("type_flag", this->type_flag);
   prop->add_bool ("move_statement", this->move_statement);
   prop->add_bool ("skip_code", this->skip_code);
   prop->add_bool ("move_variable", this->move_variable);
   prop->add_unknown ("alt_info");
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
   for (int subitem_inx = 0; subitem_inx < this->items.size (); subitem_inx++)
      tree->add ("item", this->items.get (subitem_inx));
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
   prop->add_int ("item_unit", this->item_unit);
   prop->add_unknown ("clang_decl");
   prop->add_unknown ("clang_value");
   prop->add_unknown ("clang_func_type");
   prop->add_bool ("clang_is_ref", this->clang_is_ref);
   prop->add_int ("clang_inx", this->clang_inx);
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
   prop->add_unknown ("clang_struct_type");
   prop->add_string ("style", toClass_style (this->style));
   prop->add_string ("name", this->name);
   prop->add_bool ("a_skipped_spec", this->a_skipped_spec);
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
   prop->add_bool ("temp_storage", this->temp_storage);
   prop->add_pointer ("elem_init", this->elem_init);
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
   prop->add_bool ("a_deferred_init", this->a_deferred_init);
   prop->add_pointer ("continue_block", this->continue_block);
   prop->add_bool ("a_deferred", this->a_deferred);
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
   prop->add_bool ("a_volatile", this->a_volatile);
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
   prop->add_unknown ("clang_value");
   prop->add_bool ("clang_is_ref", this->clang_is_ref);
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
   prop->add_bool ("extra_assign", this->extra_assign);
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

void CmmDestroyStat::properties (PropertyIfc * prop)
{
   CmmArtificialStat::properties (prop);
   prop->add_pointer ("var", this->var);
}

void CmmDestroyStat::subitems (TreeIfc * tree)
{
   CmmArtificialStat::subitems (tree);
}

string CmmDestroyStat::type_name ()
{
   return "CmmDestroyStat";
}

void CmmReturnCleanStat::properties (PropertyIfc * prop)
{
   CmmArtificialStat::properties (prop);
   prop->add_pointer ("return_expr", this->return_expr);
   prop->add_pointer ("cleanup", this->cleanup);
}

void CmmReturnCleanStat::subitems (TreeIfc * tree)
{
   CmmArtificialStat::subitems (tree);
}

string CmmReturnCleanStat::type_name ()
{
   return "CmmReturnCleanStat";
}

void CmmTempInitStat::properties (PropertyIfc * prop)
{
   CmmArtificialStat::properties (prop);
   prop->add_pointer ("var", this->var);
   prop->add_pointer ("from", this->from);
   prop->add_int ("elem", this->elem);
}

void CmmTempInitStat::subitems (TreeIfc * tree)
{
   CmmArtificialStat::subitems (tree);
}

string CmmTempInitStat::type_name ()
{
   return "CmmTempInitStat";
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
   for (int subitem_inx = 0; subitem_inx < this->items.size (); subitem_inx++)
      tree->add ("item", this->items.get (subitem_inx));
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
   prop->add_pointer ("captures", this->captures);
   prop->add_bool ("has_parameters", this->has_parameters);
   prop->add_pointer ("parameters", this->parameters);
   prop->add_bool ("a_mutable", this->a_mutable);
   prop->add_pointer ("result_type", this->result_type);
   prop->add_pointer ("body", this->body);
}

void CmmLambdaExpr::subitems (TreeIfc * tree)
{
   CmmExpr::subitems (tree);
   if (captures != nullptr)
      tree->add ("captures", captures);
   if (parameters != nullptr)
      tree->add ("parameters", parameters);
   if (result_type != nullptr)
      tree->add ("result_type", result_type);
   if (body != nullptr)
      tree->add ("body", body);
}

string CmmLambdaExpr::type_name ()
{
   return "CmmLambdaExpr";
}

void CmmLambdaCaptures::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
}

void CmmLambdaCaptures::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   for (int subitem_inx = 0; subitem_inx < this->items.size (); subitem_inx++)
      tree->add ("item", this->items.get (subitem_inx));
}

string CmmLambdaCaptures::type_name ()
{
   return "CmmLambdaCaptures";
}

void CmmLambdaCapture::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_bool ("by_copy", this->by_copy);
   prop->add_bool ("by_reference", this->by_reference);
   prop->add_string ("name", this->name);
   prop->add_bool ("a_this", this->a_this);
}

void CmmLambdaCapture::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
}

string CmmLambdaCapture::type_name ()
{
   return "CmmLambdaCapture";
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
   prop->add_string ("cast_kind", toModernCastExpr_cast_kind (this->cast_kind));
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
   prop->add_bool ("a_pack", this->a_pack);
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
   prop->add_pointer ("place", this->place);
   prop->add_pointer ("type1", this->type1);
   prop->add_pointer ("init_list", this->init_list);
}

void CmmNewExpr::subitems (TreeIfc * tree)
{
   CmmUnaryExpr::subitems (tree);
   if (place != nullptr)
      tree->add ("place", place);
   if (type1 != nullptr)
      tree->add ("type1", type1);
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
   for (int subitem_inx = 0; subitem_inx < this->items.size (); subitem_inx++)
      tree->add ("item", this->items.get (subitem_inx));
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
   prop->add_pointer ("case_high", this->case_high);
}

void CmmCaseStat::subitems (TreeIfc * tree)
{
   CmmStat::subitems (tree);
   if (case_expr != nullptr)
      tree->add ("case_expr", case_expr);
   if (case_high != nullptr)
      tree->add ("case_high", case_high);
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
   prop->add_bool ("a_friend", this->a_friend);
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
   prop->add_bool ("a_int", this->a_int);
   prop->add_bool ("a_long", this->a_long);
   prop->add_bool ("a_long_long", this->a_long_long);
   prop->add_bool ("a_char", this->a_char);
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
   prop->add_bool ("a_pack", this->a_pack);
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
   prop->add_bool ("a_pack", this->a_pack);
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
   prop->add_bool ("a_override", this->a_override);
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
   for (int subitem_inx = 0; subitem_inx < this->items.size (); subitem_inx++)
      tree->add ("item", this->items.get (subitem_inx));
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

void CmmInitDesignated::properties (PropertyIfc * prop)
{
   CmmInitItem::properties (prop);
   prop->add_string ("name", this->name);
   prop->add_pointer ("index", this->index);
   prop->add_string ("sub_name", this->sub_name);
   prop->add_pointer ("value", this->value);
}

void CmmInitDesignated::subitems (TreeIfc * tree)
{
   CmmInitItem::subitems (tree);
   if (index != nullptr)
      tree->add ("index", index);
   if (value != nullptr)
      tree->add ("value", value);
}

string CmmInitDesignated::type_name ()
{
   return "CmmInitDesignated";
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
   for (int subitem_inx = 0; subitem_inx < this->items.size (); subitem_inx++)
      tree->add ("item", this->items.get (subitem_inx));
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
   for (int subitem_inx = 0; subitem_inx < this->items.size (); subitem_inx++)
      tree->add ("item", this->items.get (subitem_inx));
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
   for (int subitem_inx = 0; subitem_inx < this->items.size (); subitem_inx++)
      tree->add ("item", this->items.get (subitem_inx));
}

string CmmAttrSect::type_name ()
{
   return "CmmAttrSect";
}

void CmmConstructorDecl::properties (PropertyIfc * prop)
{
   CmmSimpleDecl::properties (prop);
   prop->add_bool ("a_assign", this->a_assign);
   prop->add_string ("pure_value", this->pure_value);
   prop->add_bool ("a_pure", this->a_pure);
   prop->add_bool ("a_delete", this->a_delete);
   prop->add_bool ("a_default", this->a_default);
   prop->add_pointer ("ctor_init", this->ctor_init);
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
   prop->add_bool ("a_typename", this->a_typename);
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
   for (int subitem_inx = 0; subitem_inx < this->items.size (); subitem_inx++)
      tree->add ("item", this->items.get (subitem_inx));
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
   prop->add_string ("access", toMemberVisibility_access (this->access));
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
   for (int subitem_inx = 0; subitem_inx < this->items.size (); subitem_inx++)
      tree->add ("item", this->items.get (subitem_inx));
}

string CmmBaseSect::type_name ()
{
   return "CmmBaseSect";
}

void CmmBaseItem::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_bool ("a_virtual", this->a_virtual);
   prop->add_string ("access", toBaseItem_access (this->access));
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
   for (int subitem_inx = 0; subitem_inx < this->items.size (); subitem_inx++)
      tree->add ("item", this->items.get (subitem_inx));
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
   prop->add_bool ("spec_shr_assign", this->spec_shr_assign);
   prop->add_bool ("spec_shl_assign", this->spec_shl_assign);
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
   for (int subitem_inx = 0; subitem_inx < this->items.size (); subitem_inx++)
      tree->add ("item", this->items.get (subitem_inx));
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
   prop->add_bool ("a_pack", this->a_pack);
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
   for (int subitem_inx = 0; subitem_inx < this->items.size (); subitem_inx++)
      tree->add ("item", this->items.get (subitem_inx));
}

string CmmTemplateArgSect::type_name ()
{
   return "CmmTemplateArgSect";
}

void CmmTemplateArg::properties (PropertyIfc * prop)
{
   CmmBasic::properties (prop);
   prop->add_pointer ("const_value", this->const_value);
   prop->add_pointer ("value", this->value);
}

void CmmTemplateArg::subitems (TreeIfc * tree)
{
   CmmBasic::subitems (tree);
   if (const_value != nullptr)
      tree->add ("const_value", const_value);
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
   for (int subitem_inx = 0; subitem_inx < this->items.size (); subitem_inx++)
      tree->add ("item", this->items.get (subitem_inx));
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
   for (int subitem_inx = 0; subitem_inx < this->items.size (); subitem_inx++)
      tree->add ("item", this->items.get (subitem_inx));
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

/* PropertyIfc */

PropertyIfc::PropertyIfc ()
{ }

/* TreeIfc */

TreeIfc::TreeIfc ()
{ }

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

void CmmLambdaCaptures::syncItems ()
{
   items.clear ();
   for (CmmLambdaCapture * p = first; p != nullptr; p = p->next) items.add (p);
}

void CmmLambdaCaptures::link_item (CmmLambdaCapture * item, CmmLambdaCapture * bef, CmmLambdaCapture * aft)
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

void CmmLambdaCaptures::insertFirst (CmmLambdaCapture * item)
{
   link_item (item, nullptr, first);
}

void CmmLambdaCaptures::add (CmmLambdaCapture * item)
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

void CmmLambdaCaptures::removeItem (CmmLambdaCapture * item)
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

void CmmLambdaCaptures::removeAll ()
{
   CmmLambdaCapture * p = first;
   while (p != nullptr)
   {
      CmmLambdaCapture * t = p;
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

void CmmLambdaCapture::insertBefore (CmmLambdaCapture * item)
{
   if (up != nullptr) up->link_item (item, prev, this);
}

void CmmLambdaCapture::insertAfter (CmmLambdaCapture * item)
{
   if (up != nullptr) up->link_item (item, this, next);
}

void CmmLambdaCapture::remove ()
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
