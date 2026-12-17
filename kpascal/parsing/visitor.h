#ifndef PASCAL_VISITOR_H
#define PASCAL_VISITOR_H

#include "node.h"

namespace Pascal
{

class PascalVisitor
{
public:
   virtual ~PascalVisitor () {}

   virtual void visitProject (MiniPasModule * item);
   virtual void visitElement (MiniPasItem * item);
   virtual void visitSubitems (MiniPasItemSect * items);

   virtual void visitModule (MiniPasModule * item);
   virtual void visitTypeDecl (MiniPasTypeDecl * item);
   virtual void visitClass (MiniPasTypeDecl * declaration, MiniPasClassType * type);
   virtual void visitEnum (MiniPasTypeDecl * declaration, MiniPasEnumType * type);
   virtual void visitEnumItem (MiniPasEnumItem * item);
   virtual void visitConstDecl (MiniPasConstDecl * item);
   virtual void visitVarDecl (MiniPasVarDecl * item);
   virtual void visitFuncDecl (MiniPasFuncDecl * item);
   virtual void visitParamList (MiniPasItemSect * items);
   virtual void visitParamDecl (MiniPasParamDecl * item);
   virtual void visitStatementList (MiniPasItemSect * items);
   virtual void visitVisibility (MiniPasVisibility * item);
};

} // namespace Pascal

#endif // PASCAL_VISITOR_H
