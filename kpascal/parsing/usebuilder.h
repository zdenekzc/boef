#ifndef PASCAL_USE_BUILDER_H
#define PASCAL_USE_BUILDER_H

#include "contextbuilder.h"
#include <language/duchain/builders/abstractusebuilder.h>

namespace Pascal
{

typedef KDevelop::AbstractUseBuilder<Node, Node, PascalContextBuilder> UseBuilderBase;

class PascalUseBuilder : public UseBuilderBase
{
public:
   PascalUseBuilder (PascalEditorIntegrator * editor, KDevelop::ReferencedTopDUContext top);

   using UseBuilderBase::newUse;

   void visitConstDecl (MiniPasConstDecl * item) override;
   void visitVarDecl (MiniPasVarDecl * item) override;
   void visitParamDecl (MiniPasParamDecl * item) override;
   void visitStatementList (MiniPasItemSect * items) override;

private:
   void visitStatement (MiniPasStatement * item);
   void visitExpression (MiniPasExpr * item);
   void visitExpressions (MiniPasItemSect * items);
   void visitName (MiniPasExpr * item);

   KDevelop::ReferencedTopDUContext m_top;
};

} // namespace Pascal

#endif // PASCAL_USE_BUILDER_H
