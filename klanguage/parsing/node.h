
#ifndef EASY_NODE_H
#define EASY_NODE_H

/* AST pro C--: generovany parser z cmm/cmm.g (viz makefile, target parser). */

#include "cmm_parser.hpp"

namespace Easy {

/* --------------------------------------------------------------------- */

typedef CmmBasic Node;

typedef CmmItem TDecl;
typedef CmmItemSect TDeclList;

typedef CmmItemSect TProject;

typedef CmmNamespace TModule;
typedef CmmClass TClass;
typedef CmmEnum TEnumType;
typedef CmmEnumItem TEnumItem;

typedef CmmSimpleDecl TSimpleDecl;
typedef CmmSimpleDecl TVar;
typedef CmmSimpleDecl TFunc;

typedef CmmItemSect TParamList;
typedef CmmSimpleDecl TParamDecl;

typedef CmmItem TAttr;
typedef CmmItemSect TList;

/* --------------------------------------------------------------------- */

} // end of namespace

#endif
