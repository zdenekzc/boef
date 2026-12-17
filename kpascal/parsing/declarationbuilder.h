#ifndef PASCAL_DECLARATION_BUILDER_H
#define PASCAL_DECLARATION_BUILDER_H

#include "typebuilder.h"
#include <language/duchain/builders/abstractdeclarationbuilder.h>
#include <language/duchain/declaration.h>

namespace Pascal
{

typedef KDevelop::AbstractDeclarationBuilder<Node, Node, PascalTypeBuilder> DeclarationBuilderBase;

class PascalDeclarationBuilder : public DeclarationBuilderBase
{
public:
   PascalDeclarationBuilder (PascalEditorIntegrator * editor);

   void visitModule (MiniPasModule * item) override;
   void visitTypeDecl (MiniPasTypeDecl * item) override;
   void visitEnumItem (MiniPasEnumItem * item) override;
   void visitConstDecl (MiniPasConstDecl * item) override;
   void visitVarDecl (MiniPasVarDecl * item) override;
   void visitFuncDecl (MiniPasFuncDecl * item) override;
   void visitParamDecl (MiniPasParamDecl * item) override;
   void visitVisibility (MiniPasVisibility * item) override;

protected:
   void closeDeclaration () override;
   void updateCurrentType () override;

private:
   KDevelop::Declaration::AccessPolicy m_currentAccess;
};

} // namespace Pascal

#endif // PASCAL_DECLARATION_BUILDER_H
