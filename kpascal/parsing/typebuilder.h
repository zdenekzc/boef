#ifndef PASCAL_TYPE_BUILDER_H
#define PASCAL_TYPE_BUILDER_H

#include "contextbuilder.h"
#include <language/duchain/builders/abstracttypebuilder.h>

namespace Pascal
{

typedef KDevelop::AbstractTypeBuilder<Node, Node, PascalContextBuilder> TypeBuilderBase;

class PascalTypeBuilder : public TypeBuilderBase
{
public:
   PascalTypeBuilder ();

   void visitClass (MiniPasTypeDecl * declaration, MiniPasClassType * type) override;
   void visitFuncDecl (MiniPasFuncDecl * item) override;

protected:
   KDevelop::AbstractType::Ptr typeForName (const string & name);
   virtual void updateCurrentType ();
};

} // namespace Pascal

#endif // PASCAL_TYPE_BUILDER_H
