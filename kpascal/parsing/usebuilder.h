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

   void visitConstDecl (TConstDecl * item) override;
   void visitVarDecl (TVarDecl * item) override;
   void visitParamDecl (TParamItem * item) override;
   void visitStatementList (TStatSeq * items) override;

   /* every TIdentExpr of a subtree (statements, expressions) - through the generated
      subitems: the name of a field (a.b), of a record constant or of on E: ... is a
      string in its node, not a TIdentExpr, and is left out */
   void visitTree (Node * item);
   void visitName (TIdentExpr * item);

   KDevelop::ReferencedTopDUContext m_top;
};

} // namespace Pascal

#endif // PASCAL_USE_BUILDER_H
