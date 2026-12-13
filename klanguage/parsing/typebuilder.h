#ifndef TYPE_BUILDER_H
#define TYPE_BUILDER_H

#include "contextbuilder.h"

#include <language/duchain/builders/abstracttypebuilder.h>

namespace Easy {

typedef KDevelop::AbstractTypeBuilder <Node, Node, EasyContextBuilder> TypeBuilderBase;

/* --------------------------------------------------------------------- */

class EasyTypeBuilder: public TypeBuilderBase
{

   public:
      EasyTypeBuilder();

   public:
      virtual void visitClass (TClass * item);
      virtual void visitFunc (TFunc * item);
      virtual void visitVar (TVar * item);
      virtual void visitParamDecl (TParamDecl * item);

   protected:
      KDevelop::AbstractType::Ptr typeForNode (CmmType * spec);
      virtual void updateCurrentType();

};

/* --------------------------------------------------------------------- */

} // end of namespace

#endif // TYPE_BUILDER_H
