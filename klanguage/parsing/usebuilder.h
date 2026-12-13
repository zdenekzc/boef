#ifndef USE_BUILDER_H
#define USE_BUILDER_H

#include "contextbuilder.h"

#include <language/duchain/builders/abstractusebuilder.h>

namespace Easy
{

typedef KDevelop::AbstractUseBuilder <Node, Node, EasyContextBuilder> UseBuilderBase;

class EasyUseBuilder: public UseBuilderBase
{
   public:
      EasyUseBuilder (EasyEditorIntegrator* editor, KDevelop::ReferencedTopDUContext top);

      using UseBuilderBase::newUse;

   protected:
      virtual void visitStatement (CmmItem * item);

   private:
      void visitExpression (CmmExpr * item);
      void visitExpressionList (CmmItemSect * items);
      void visitInitializer (CmmInitializer * item);
      void visitInitItem (CmmInitItem * item);
      void visitName (CmmSimpleName * item);

      KDevelop::ReferencedTopDUContext m_top;
};

} // end of namespace

#endif // USE_BUILDER_H
