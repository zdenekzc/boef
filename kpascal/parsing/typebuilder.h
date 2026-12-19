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

   void visitClass (TTypeDecl * declaration, TClassType * type) override;
   void visitInterface (TTypeDecl * declaration, TInterfaceType * type) override;
   void visitRecord (TTypeDecl * declaration, TRecordType * type) override;
   void visitFuncDecl (TProcDecl * item) override;

protected:
   KDevelop::AbstractType::Ptr typeForName (const string & name);
   virtual void updateCurrentType ();
};

} // namespace Pascal

#endif // PASCAL_TYPE_BUILDER_H
