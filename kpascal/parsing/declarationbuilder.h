#ifndef PASCAL_DECLARATION_BUILDER_H
#define PASCAL_DECLARATION_BUILDER_H

#include "typebuilder.h"
#include <language/duchain/builders/abstractdeclarationbuilder.h>
#include <language/duchain/declaration.h>
#include <language/duchain/classdeclaration.h>

namespace Pascal
{

typedef KDevelop::AbstractDeclarationBuilder<Node, Node, PascalTypeBuilder> DeclarationBuilderBase;

class PascalDeclarationBuilder : public DeclarationBuilderBase
{
public:
   PascalDeclarationBuilder (PascalEditorIntegrator * editor);

   void visitModule (TModule * item) override;
   void visitTypeDecl (TTypeDecl * item) override;
   void visitEnumItem (TEnumItem * item) override;
   void visitConstDecl (TConstDecl * item) override;
   void visitVarDecl (TVarDecl * item) override;
   void visitFieldDecl (TFieldDecl * item) override;
   void visitPropertyDecl (TPropertyDecl * item) override;
   void visitFuncDecl (TProcDecl * item) override;
   void visitParamDecl (TParamItem * item) override;
   void visitVisibility (TComponentsItem_acs access) override;

protected:
   void closeDeclaration () override;
   void updateCurrentType () override;

private:
   /* a variable or a field: a member of the class (record) whose context is open, or a
      plain declaration */
   void declareInstance (Node * node, const string & name, TType * type);
   void declareClass (TTypeDecl * item, KDevelop::ClassDeclarationData::ClassType classType,
                      bool definition, TType * parent);

   KDevelop::Declaration::AccessPolicy m_currentAccess;
};

} // namespace Pascal

#endif // PASCAL_DECLARATION_BUILDER_H
