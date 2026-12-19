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

void PascalDeclarationBuilder::visitModule (TModule * item)
{
   if (item == nullptr) return;
   KDevelop::DUChainWriteLocker lock (KDevelop::DUChain::lock ());
   KDevelop::Declaration * declaration = openDefinition<KDevelop::Declaration> (
      KDevelop::QualifiedIdentifier (QString::fromStdString (moduleName (item))), editor ()->findRange (item));
   declaration->setDeclarationIsDefinition (true);
   declaration->setKind (KDevelop::Declaration::Namespace);
   lock.unlock ();
   DeclarationBuilderBase::visitModule (item);
   lock.lock ();
   closeDeclaration ();
}

void PascalDeclarationBuilder::declareClass (TTypeDecl * item,
                                             KDevelop::ClassDeclarationData::ClassType classType,
                                             bool definition, TType * parent)
{
   KDevelop::DUChainWriteLocker lock (KDevelop::DUChain::lock ());
   KDevelop::ClassDeclaration * declaration = openDefinition<KDevelop::ClassDeclaration> (
      KDevelop::QualifiedIdentifier (QString::fromStdString (item->name)), editor ()->findRange (item));
   declaration->setDeclarationIsDefinition (definition);
   declaration->setKind (KDevelop::Declaration::Type);
   declaration->setClassType (classType);
   declaration->clearBaseClasses ();
   if (! typeName (parent).empty ())
   {
      KDevelop::BaseClassInstance base;
      base.baseClass = KDevelop::IndexedType (typeForName (typeName (parent)));
      base.access = KDevelop::Declaration::Public;
      declaration->addBaseClass (base);
   }
   lock.unlock ();

   const KDevelop::Declaration::AccessPolicy previous = m_currentAccess;
   m_currentAccess = KDevelop::Declaration::Public;
   DeclarationBuilderBase::visitTypeDecl (item);
   m_currentAccess = previous;

   lock.lock ();
   closeDeclaration ();
}

void PascalDeclarationBuilder::visitTypeDecl (TTypeDecl * item)
{
   if (item == nullptr || item->typ == nullptr) return;
   const KDevelop::QualifiedIdentifier id (QString::fromStdString (item->name));
   const KDevelop::RangeInRevision range = editor ()->findRange (item);

   if (TClassType * type = item->typ->toTClassType ())
      declareClass (item, KDevelop::ClassDeclarationData::Class, type->with_body, type->parent);
   else if (item->typ->toTInterfaceType () != nullptr)
      declareClass (item, KDevelop::ClassDeclarationData::Interface, true, nullptr);
   else if (item->typ->toTRecordType () != nullptr)
      declareClass (item, KDevelop::ClassDeclarationData::Struct, true, nullptr);
   else if (item->typ->toTEnumType () != nullptr)
   {
      KDevelop::DUChainWriteLocker lock (KDevelop::DUChain::lock ());
      KDevelop::Declaration * declaration = openDefinition<KDevelop::Declaration> (id, range);
      KDevelop::EnumerationType::Ptr type (new KDevelop::EnumerationType ());
      type->setDataType (KDevelop::IntegralType::TypeInt);
      declaration->setAbstractType (type);
      declaration->setKind (KDevelop::Declaration::Type);
      lock.unlock ();
      DeclarationBuilderBase::visitTypeDecl (item);
      lock.lock ();
      closeDeclaration ();
   }
   else
   {
      // alias, string, array, set, pointer, subrange, procedural type, class of
      KDevelop::DUChainWriteLocker lock (KDevelop::DUChain::lock ());
      KDevelop::Declaration * declaration = openDefinition<KDevelop::Declaration> (id, range);
      KDevelop::TypeAliasType::Ptr type (new KDevelop::TypeAliasType ());
      type->setType (typeForName (typeName (item->typ)));
      declaration->setAbstractType (type);
      declaration->setKind (KDevelop::Declaration::Type);
      closeDeclaration ();
   }
}

void PascalDeclarationBuilder::visitEnumItem (TEnumItem * item)
{
   if (item == nullptr) return;
   KDevelop::DUChainWriteLocker lock (KDevelop::DUChain::lock ());
   KDevelop::Declaration * declaration = openDefinition<KDevelop::Declaration> (
      KDevelop::QualifiedIdentifier (QString::fromStdString (item->name)), editor ()->findRange (item));
   declaration->setAbstractType (KDevelop::EnumeratorType::Ptr (new KDevelop::EnumeratorType ()));
   declaration->setKind (KDevelop::Declaration::Instance);
   closeDeclaration ();
}

void PascalDeclarationBuilder::visitConstDecl (TConstDecl * item)
{
   if (item == nullptr) return;
   KDevelop::DUChainWriteLocker lock (KDevelop::DUChain::lock ());
   KDevelop::Declaration * declaration = openDefinition<KDevelop::Declaration> (
      KDevelop::QualifiedIdentifier (QString::fromStdString (item->name)), editor ()->findRange (item));
   declaration->setDeclarationIsDefinition (true);
   declaration->setKind (KDevelop::Declaration::Instance);
   declaration->setAbstractType (typeForName (typeName (item->typ)));
   closeDeclaration ();
}

void PascalDeclarationBuilder::declareInstance (Node * node, const string & name, TType * type)
{
   KDevelop::DUChainWriteLocker lock (KDevelop::DUChain::lock ());
   KDevelop::QualifiedIdentifier id (QString::fromStdString (name));
   KDevelop::Declaration * declaration = nullptr;
   if (currentDeclaration<KDevelop::ClassDeclaration> () != nullptr)
      declaration = openDefinition<KDevelop::ClassMemberDeclaration> (id, editor ()->findRange (node));
   else
      declaration = openDefinition<KDevelop::Declaration> (id, editor ()->findRange (node));

   declaration->setDeclarationIsDefinition (true);
   declaration->setKind (KDevelop::Declaration::Instance);
   declaration->setAbstractType (typeForName (typeName (type)));
   if (KDevelop::ClassMemberDeclaration * member =
          dynamic_cast<KDevelop::ClassMemberDeclaration *> (declaration))
   {
      member->setAccessPolicy (m_currentAccess);
   }
   closeDeclaration ();
}

void PascalDeclarationBuilder::visitVarDecl (TVarDecl * item)
{
   if (item == nullptr) return;
   for (TVarItem * name = item->first; name != nullptr; name = name->next)
      declareInstance (name, name->name, item->typ);
}

void PascalDeclarationBuilder::visitFieldDecl (TFieldDecl * item)
{
   if (item == nullptr) return;
   for (TFieldItem * name = item->first; name != nullptr; name = name->next)
      declareInstance (name, name->name, item->typ);
}

void PascalDeclarationBuilder::visitPropertyDecl (TPropertyDecl * item)
{
   if (item != nullptr) declareInstance (item, item->name, item->typ);
}

void PascalDeclarationBuilder::visitParamDecl (TParamItem * item)
{
   if (item == nullptr) return;
   KDevelop::DUChainWriteLocker lock (KDevelop::DUChain::lock ());
   for (TParamIdent * name = item->first; name != nullptr; name = name->next)
   {
      KDevelop::Declaration * declaration = openDefinition<KDevelop::Declaration> (
         KDevelop::QualifiedIdentifier (QString::fromStdString (name->name)), editor ()->findRange (name));
      declaration->setKind (KDevelop::Declaration::Instance);
      KDevelop::AbstractType::Ptr type = typeForName (typeName (item->typ));
      declaration->setAbstractType (type);
      closeDeclaration ();

      if (KDevelop::FunctionType::Ptr function = currentType<KDevelop::FunctionType> ())
         function->addArgument (type);
   }
}

void PascalDeclarationBuilder::visitFuncDecl (TProcDecl * item)
{
   if (item == nullptr) return;
   const KDevelop::QualifiedIdentifier id (QString::fromStdString (procName (item)));
   const KDevelop::RangeInRevision range = editor ()->findRange (item->proc_name != nullptr ?
                                                                   static_cast<Node *> (item->proc_name) : item);
   KDevelop::DUChainWriteLocker lock (KDevelop::DUChain::lock ());

   if (currentDeclaration<KDevelop::ClassDeclaration> () != nullptr && procOwner (item).empty ())
   {
      KDevelop::ClassFunctionDeclaration * declaration =
         openDefinition<KDevelop::ClassFunctionDeclaration> (id, range);
      declaration->setAccessPolicy (m_currentAccess);
      declaration->setKind (KDevelop::Declaration::Type);
      declaration->setDeclarationIsDefinition (item->body != nullptr);
      declaration->setStatic (item->a_static);
      declaration->setIsAbstract (item->a_abstract);
   }
   else
   {
      KDevelop::FunctionDeclaration * declaration = openDefinition<KDevelop::FunctionDeclaration> (id, range);
      declaration->setKind (KDevelop::Declaration::Type);
      declaration->setDeclarationIsDefinition (item->body != nullptr);
   }
   lock.unlock ();

   DeclarationBuilderBase::visitFuncDecl (item);

   lock.lock ();
   closeDeclaration ();
}

void PascalDeclarationBuilder::visitVisibility (TComponentsItem_acs access)
{
   switch (access)
   {
      case PrivateAccess: m_currentAccess = KDevelop::Declaration::Private; break;
      case ProtectedAccess: m_currentAccess = KDevelop::Declaration::Protected; break;
      case PublicAccess:
      case PublishedAccess:
      case AutomatedAccess: m_currentAccess = KDevelop::Declaration::Public; break;
   }
}

void PascalDeclarationBuilder::updateCurrentType ()
{
   KDevelop::DUChainWriteLocker lock (KDevelop::DUChain::lock ());
   if (currentDeclaration () != nullptr)
      currentDeclaration ()->setAbstractType (currentAbstractType ());
}

} // namespace Pascal
