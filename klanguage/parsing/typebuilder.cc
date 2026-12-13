#include "typebuilder.h"

#include <language/duchain/types/functiontype.h>
#include <language/duchain/types/delayedtype.h>
#include <language/duchain/types/integraltype.h>

#include "cmm_ast_utils.h"

#include "note.h"

namespace Easy {

/* --------------------------------------------------------------------- */

EasyTypeBuilder::EasyTypeBuilder() : TypeBuilderBase()
{
}

static KDevelop::AbstractType::Ptr named_type (CmmName * name)
{
   if (name == nullptr)
      return KDevelop::AbstractType::Ptr (new KDevelop::StructureType());

   const QString text = QString::fromStdString (cmm_name_id (name));
   if (text == QStringLiteral ("string"))
      return KDevelop::AbstractType::Ptr (new KDevelop::IntegralType (KDevelop::IntegralType::TypeString));
   if (text == QStringLiteral ("auto"))
      return KDevelop::AbstractType::Ptr (new KDevelop::IntegralType (KDevelop::IntegralType::TypeMixed));

   KDevelop::DelayedType::Ptr type (new KDevelop::DelayedType());
   type->setIdentifier (KDevelop::IndexedTypeIdentifier (
      KDevelop::IndexedQualifiedIdentifier (KDevelop::QualifiedIdentifier (text))));
   return type;
}

KDevelop::AbstractType::Ptr EasyTypeBuilder::typeForNode (CmmType * spec)
{
   if (spec == nullptr)
      return KDevelop::AbstractType::Ptr (new KDevelop::StructureType());

   if (CmmDeclSpec * wrapped = spec->toDeclSpec ())
      return typeForNode (wrapped->type_spec);
   if (CmmConstSpecifier * wrapped = spec->toConstSpecifier ())
      return typeForNode (wrapped->type_spec);
   if (CmmVolatileSpecifier * wrapped = spec->toVolatileSpecifier ())
      return typeForNode (wrapped->type_spec);
   if (CmmTypename * wrapped = spec->toTypename ())
      return named_type (wrapped->qual_name);
   if (CmmName * name = spec->toName ())
      return named_type (name);

   CmmSimpleType * simple = spec->toSimpleType ();
   if (simple == nullptr)
      return KDevelop::AbstractType::Ptr (new KDevelop::StructureType());

   uint type = KDevelop::IntegralType::TypeInt;
   if (simple->a_void) type = KDevelop::IntegralType::TypeVoid;
   else if (simple->a_bool) type = KDevelop::IntegralType::TypeBoolean;
   else if (simple->a_wchar) type = KDevelop::IntegralType::TypeWchar_t;
   else if (simple->a_char) type = KDevelop::IntegralType::TypeChar;
   else if (simple->a_short) type = KDevelop::IntegralType::TypeShort;
   else if (simple->a_long || simple->a_long_long) type = KDevelop::IntegralType::TypeLong;
   else if (simple->a_float) type = KDevelop::IntegralType::TypeFloat;
   else if (simple->a_double || simple->a_long_double) type = KDevelop::IntegralType::TypeDouble;

   return KDevelop::AbstractType::Ptr (new KDevelop::IntegralType (type));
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
   KDevelop::AbstractType::Ptr returnType = typeForNode (item->type_spec);
   type->setReturnType (returnType);
   TypeBuilderBase::visitFunc (item);
   updateCurrentType ();
   closeType ();
}


void EasyTypeBuilder::visitVar (TVar * item)
{
   KDevelop::AbstractType::Ptr type = typeForNode (item->type_spec);
   openType (type);
   TypeBuilderBase::visitVar (item);
   updateCurrentType ();
   closeType ();
}

void EasyTypeBuilder::visitParamDecl (TParamDecl * item)
{
   KDevelop::AbstractType::Ptr type = typeForNode (item->type_spec);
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
