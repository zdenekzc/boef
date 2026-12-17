#include "declarationbuilder.h"

#include <language/duchain/classdeclaration.h>
#include <language/duchain/classfunctiondeclaration.h>
#include <language/duchain/duchainlock.h>
#include <language/duchain/functiondeclaration.h>
#include <language/duchain/types/enumerationtype.h>
#include <language/duchain/types/enumeratortype.h>
#include <language/duchain/types/functiontype.h>
#include <language/duchain/types/integraltype.h>
#include <language/duchain/types/typealiastype.h>

#include "astutils.h"
#include "editorintegrator.h"

namespace Pascal
{

PascalDeclarationBuilder::PascalDeclarationBuilder (PascalEditorIntegrator * editor) :
   DeclarationBuilderBase (), m_currentAccess (KDevelop::Declaration::Public)
{
   setEditor (editor);
}

void PascalDeclarationBuilder::closeDeclaration ()
{
   eventuallyAssignInternalContext ();
   DeclarationBuilderBase::closeDeclaration ();
}

void PascalDeclarationBuilder::visitModule (MiniPasModule * item)
{
   if (item == nullptr) return;
   KDevelop::DUChainWriteLocker lock (KDevelop::DUChain::lock ());
   KDevelop::Declaration * declaration = openDefinition<KDevelop::Declaration> (
      KDevelop::QualifiedIdentifier (QString::fromStdString (item->name)), editor ()->findRange (item));
   declaration->setDeclarationIsDefinition (true);
   declaration->setKind (KDevelop::Declaration::Namespace);
   DeclarationBuilderBase::visitModule (item);
   closeDeclaration ();
}

void PascalDeclarationBuilder::visitTypeDecl (MiniPasTypeDecl * item)
{
   if (item == nullptr || item->definition == nullptr) return;
   const KDevelop::QualifiedIdentifier id (QString::fromStdString (item->name));
   const KDevelop::RangeInRevision range = editor ()->findRange (item);
   KDevelop::DUChainWriteLocker lock (KDevelop::DUChain::lock ());

   if (MiniPasClassType * type = item->definition->toMiniPasClassType ())
   {
      KDevelop::ClassDeclaration * declaration = openDefinition<KDevelop::ClassDeclaration> (id, range);
      declaration->setDeclarationIsDefinition (type->with_body);
      declaration->setKind (KDevelop::Declaration::Type);
      declaration->setClassType (KDevelop::ClassDeclarationData::Class);
      declaration->clearBaseClasses ();
      if (! type->parent.empty ())
      {
         KDevelop::BaseClassInstance base;
         base.baseClass = KDevelop::IndexedType (typeForName (type->parent));
         base.access = KDevelop::Declaration::Public;
         declaration->addBaseClass (base);
      }

      const KDevelop::Declaration::AccessPolicy previous = m_currentAccess;
      m_currentAccess = KDevelop::Declaration::Public;
      DeclarationBuilderBase::visitTypeDecl (item);
      m_currentAccess = previous;
      closeDeclaration ();
   }
   else if (item->definition->toMiniPasEnumType () != nullptr)
   {
      KDevelop::Declaration * declaration = openDefinition<KDevelop::Declaration> (id, range);
      KDevelop::EnumerationType::Ptr type (new KDevelop::EnumerationType ());
      type->setDataType (KDevelop::IntegralType::TypeInt);
      declaration->setAbstractType (type);
      declaration->setKind (KDevelop::Declaration::Type);
      DeclarationBuilderBase::visitTypeDecl (item);
      closeDeclaration ();
   }
   else if (MiniPasAliasType * alias = item->definition->toMiniPasAliasType ())
   {
      KDevelop::Declaration * declaration = openDefinition<KDevelop::Declaration> (id, range);
      KDevelop::TypeAliasType::Ptr type (new KDevelop::TypeAliasType ());
      type->setType (typeForName (alias->name));
      declaration->setAbstractType (type);
      declaration->setKind (KDevelop::Declaration::Type);
      closeDeclaration ();
   }
}

void PascalDeclarationBuilder::visitEnumItem (MiniPasEnumItem * item)
{
   if (item == nullptr) return;
   KDevelop::DUChainWriteLocker lock (KDevelop::DUChain::lock ());
   KDevelop::Declaration * declaration = openDefinition<KDevelop::Declaration> (
      KDevelop::QualifiedIdentifier (QString::fromStdString (item->name)), editor ()->findRange (item));
   declaration->setAbstractType (KDevelop::EnumeratorType::Ptr (new KDevelop::EnumeratorType ()));
   declaration->setKind (KDevelop::Declaration::Instance);
   closeDeclaration ();
}

void PascalDeclarationBuilder::visitConstDecl (MiniPasConstDecl * item)
{
   if (item == nullptr) return;
   KDevelop::DUChainWriteLocker lock (KDevelop::DUChain::lock ());
   KDevelop::Declaration * declaration = openDefinition<KDevelop::Declaration> (
      KDevelop::QualifiedIdentifier (QString::fromStdString (item->name)), editor ()->findRange (item));
   declaration->setDeclarationIsDefinition (true);
   declaration->setKind (KDevelop::Declaration::Instance);
   declaration->setAbstractType (typeForName (item->type_id.empty () ? "mixed" : item->type_id));
   closeDeclaration ();
}

void PascalDeclarationBuilder::visitVarDecl (MiniPasVarDecl * item)
{
   if (item == nullptr || item->names == nullptr) return;
   KDevelop::DUChainWriteLocker lock (KDevelop::DUChain::lock ());
   for (MiniPasItem * entry : item->names->items)
   {
      if (entry == nullptr || entry->kind != nameItem) continue;
      MiniPasName * name = static_cast<MiniPasName *> (entry);
      KDevelop::QualifiedIdentifier id (QString::fromStdString (name->name));
      KDevelop::Declaration * declaration = nullptr;
      if (currentDeclaration<KDevelop::ClassDeclaration> () != nullptr)
         declaration = openDefinition<KDevelop::ClassMemberDeclaration> (id, editor ()->findRange (name));
      else
         declaration = openDefinition<KDevelop::Declaration> (id, editor ()->findRange (name));

      declaration->setDeclarationIsDefinition (true);
      declaration->setKind (KDevelop::Declaration::Instance);
      declaration->setAbstractType (typeForName (item->type_id));
      if (KDevelop::ClassMemberDeclaration * member =
             dynamic_cast<KDevelop::ClassMemberDeclaration *> (declaration))
      {
         member->setAccessPolicy (m_currentAccess);
      }
      closeDeclaration ();
   }
}

void PascalDeclarationBuilder::visitParamDecl (MiniPasParamDecl * item)
{
   if (item == nullptr || item->names == nullptr) return;
   KDevelop::DUChainWriteLocker lock (KDevelop::DUChain::lock ());
   for (MiniPasItem * entry : item->names->items)
   {
      if (entry == nullptr || entry->kind != nameItem) continue;
      MiniPasName * name = static_cast<MiniPasName *> (entry);
      KDevelop::Declaration * declaration = openDefinition<KDevelop::Declaration> (
         KDevelop::QualifiedIdentifier (QString::fromStdString (name->name)), editor ()->findRange (name));
      declaration->setKind (KDevelop::Declaration::Instance);
      KDevelop::AbstractType::Ptr type = typeForName (item->type_id);
      declaration->setAbstractType (type);
      closeDeclaration ();

      if (KDevelop::FunctionType::Ptr function = currentType<KDevelop::FunctionType> ())
         function->addArgument (type);
   }
}

void PascalDeclarationBuilder::visitFuncDecl (MiniPasFuncDecl * item)
{
   if (item == nullptr) return;
   const KDevelop::QualifiedIdentifier id (QString::fromStdString (functionName (item)));
   const KDevelop::RangeInRevision range = editor ()->findRange (item->function_name);
   KDevelop::DUChainWriteLocker lock (KDevelop::DUChain::lock ());

   if (currentDeclaration<KDevelop::ClassDeclaration> () != nullptr && functionOwner (item).empty ())
   {
      KDevelop::ClassFunctionDeclaration * declaration =
         openDefinition<KDevelop::ClassFunctionDeclaration> (id, range);
      declaration->setAccessPolicy (m_currentAccess);
      declaration->setKind (KDevelop::Declaration::Type);
      declaration->setDeclarationIsDefinition (item->body != nullptr);
   }
   else
   {
      KDevelop::FunctionDeclaration * declaration = openDefinition<KDevelop::FunctionDeclaration> (id, range);
      declaration->setKind (KDevelop::Declaration::Type);
      declaration->setDeclarationIsDefinition (item->body != nullptr);
   }

   DeclarationBuilderBase::visitFuncDecl (item);
   closeDeclaration ();
}

void PascalDeclarationBuilder::visitVisibility (MiniPasVisibility * item)
{
   if (item == nullptr) return;
   switch (item->access)
   {
      case PrivateAccess: m_currentAccess = KDevelop::Declaration::Private; break;
      case ProtectedAccess: m_currentAccess = KDevelop::Declaration::Protected; break;
      case PublicAccess:
      case PublishedAccess: m_currentAccess = KDevelop::Declaration::Public; break;
   }
}

void PascalDeclarationBuilder::updateCurrentType ()
{
   KDevelop::DUChainWriteLocker lock (KDevelop::DUChain::lock ());
   if (currentDeclaration () != nullptr)
      currentDeclaration ()->setAbstractType (currentAbstractType ());
}

} // namespace Pascal
