#ifndef PASCAL_VISITOR_H
#define PASCAL_VISITOR_H

#include "node.h"

namespace Pascal
{

/* the walk of the tree of pas.g for the DUChain builders: modules, declaration groups,
   types (class, interface, record, enum), procedures, parameters, statements */
class PascalVisitor
{
public:
   virtual ~PascalVisitor () {}

   virtual void visitProject (TModule * item);

   virtual void visitModule (TModule * item);
   virtual void visitDeclGroup (TDeclGroup * items);
   virtual void visitDeclSect (TDeclSect * item);
   virtual void visitTypeDecl (TTypeDecl * item);
   virtual void visitClass (TTypeDecl * declaration, TClassType * type);
   virtual void visitInterface (TTypeDecl * declaration, TInterfaceType * type);
   virtual void visitRecord (TTypeDecl * declaration, TRecordType * type);
   virtual void visitComponents (TComponetsSect * items);
   virtual void visitEnum (TTypeDecl * declaration, TEnumType * type);
   virtual void visitEnumItem (TEnumItem * item);
   virtual void visitConstDecl (TConstDecl * item);
   virtual void visitVarDecl (TVarDecl * item);
   virtual void visitFieldDecl (TFieldDecl * item);
   virtual void visitPropertyDecl (TPropertyDecl * item);
   virtual void visitFuncDecl (TProcDecl * item);
   virtual void visitParamList (TParamSect * items);
   virtual void visitParamDecl (TParamItem * item);
   virtual void visitStatementList (TStatSeq * items);
   virtual void visitVisibility (TComponentsItem_acs access);
};

} // namespace Pascal

#endif // PASCAL_VISITOR_H
