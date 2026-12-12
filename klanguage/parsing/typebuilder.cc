#include "typebuilder.h"

#include <language/duchain/types/functiontype.h>
#include <language/duchain/types/delayedtype.h>

#include "note.h"

namespace Easy {

/* --------------------------------------------------------------------- */

EasyTypeBuilder::EasyTypeBuilder() : TypeBuilderBase()
{
}

void EasyTypeBuilder::visitClass (TClass * item)
{
   // trace ("TypeBuilder - Class " + item->name);
   KDevelop::StructureType::Ptr type = KDevelop::StructureType::Ptr (new KDevelop::StructureType());
   openType (type);
   TypeBuilderBase::visitClass (item);
   updateCurrentType ();
   closeType ();
}

void EasyTypeBuilder::visitFunc (TFunc * item)
{
   // trace ("TypeBuilder - Function " + item->name);
   KDevelop::FunctionType::Ptr type = KDevelop::FunctionType::Ptr (new KDevelop::FunctionType());
   openType (type);
   KDevelop::AbstractType::Ptr returnType (new KDevelop::StructureType());
   type->setReturnType (returnType);
   TypeBuilderBase::visitFunc (item);
   updateCurrentType ();
   closeType ();
}


void EasyTypeBuilder::visitParamDecl (TParamDecl * item)
{
   KDevelop::AbstractType::Ptr type (new KDevelop::StructureType());
   openAbstractType (type);
   TypeBuilderBase::visitParamDecl (item);
   closeType ();

   KDevelop::DUChainWriteLocker lock(KDevelop::DUChain::lock());
   KDevelop::FunctionType::Ptr function = currentType<KDevelop::FunctionType>();
   if (function)
      function->addArgument(type);
}

void EasyTypeBuilder::updateCurrentType()
{
   // reimplemented in DeclarationBuilder
}

/* --------------------------------------------------------------------- */

} // end of namespace
