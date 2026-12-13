#include "declarationbuilder.h"

#include <interfaces/icore.h>
#include <language/duchain/classdeclaration.h>
#include <language/duchain/functiondeclaration.h>
#include <language/duchain/classfunctiondeclaration.h>
#include <language/duchain/types/functiontype.h>

#include <language/duchain/identifier.h>

#include "node.h"
#include "cmm_ast_utils.h"
#include "editorintegrator.h"

#include "note.h"

namespace Easy {

/* --------------------------------------------------------------------- */

EasyDeclarationBuilder::EasyDeclarationBuilder (EasyEditorIntegrator * editor) :
   DeclarationBuilderBase (),
   m_currentAccess (KDevelop::Declaration::Public)
{
   setEditor (editor);
   // trace ("Declaration Builder constructor");
}

void EasyDeclarationBuilder::closeDeclaration ()
{
   eventuallyAssignInternalContext ();
   DeclarationBuilderBase::closeDeclaration();
}

void EasyDeclarationBuilder::visitModule (TModule * item)
{
   QString name = QString::fromStdString (item->name);
   note_open ("DeclarationBuilder Module " + name);

   KDevelop::RangeInRevision range = editor()->findRange (item);
   KDevelop::QualifiedIdentifier id (name);

   KDevelop::DUChainWriteLocker lock (KDevelop::DUChain::lock());

   KDevelop::Declaration * decl = openDefinition<KDevelop::Declaration> (id, range);
   decl->setDeclarationIsDefinition (true);
   decl->setKind (KDevelop::Declaration::Namespace);

   DeclarationBuilderBase::visitModule (item);
   closeDeclaration();

    note_close ();
}

void EasyDeclarationBuilder::visitClass (TClass * item)
{
   QString name = QString::fromStdString (item->name);
   note_open ("DeclarationBuilder Class " + name);

   KDevelop::RangeInRevision range = editor()->findRange (item);
   KDevelop::QualifiedIdentifier id (name);

   KDevelop::DUChainWriteLocker lock (KDevelop::DUChain::lock());

   KDevelop::ClassDeclaration * decl = openDefinition<KDevelop::ClassDeclaration> (id, range);
   decl->setDeclarationIsDefinition (true);
   decl->setKind (KDevelop::Declaration::Type);
   decl->clearBaseClasses ();
   decl->setClassType (KDevelop::ClassDeclarationData::Class);

   const KDevelop::Declaration::AccessPolicy previousAccess = m_currentAccess;
   m_currentAccess = KDevelop::Declaration::Private;
   DeclarationBuilderBase::visitClass (item);
   m_currentAccess = previousAccess;
   closeDeclaration();

   note_close ();
}

QString simple_declarator_name (CmmDeclarator * declarator)
{
   string result = cmm_declarator_id (declarator);
   if (result == "") result = "???";
   return QString::fromStdString (result);
}

QString simple_declaration_name (CmmSimpleDecl * decl)
{
   string result = cmm_simple_decl_id (decl);
   if (result == "") result = "???";
   return QString::fromStdString (result);
}

void EasyDeclarationBuilder::visitFunc (TFunc * item)
{
   QString name = simple_declaration_name (item);
   note_open ("DeclarationBuilder Function " + name);

   KDevelop::RangeInRevision range = editor()->findRange (item);
   KDevelop::QualifiedIdentifier id (name);

   KDevelop::DUChainWriteLocker lock (KDevelop::DUChain::lock());

   /* kazda otevrena deklarace musi mit svuj closeDeclaration; drive tu bylo
      openDefinition zakomentovane a closeDeclaration pak sundalo deklaraci
      tridy (pad v eventuallyAssignInternalContext) */
   if (currentDeclaration<KDevelop::ClassDeclaration>() != nullptr)
   {
      KDevelop::ClassFunctionDeclaration * decl =
         openDefinition<KDevelop::ClassFunctionDeclaration> (id, range);
      if (decl != nullptr)
      {
         decl->setAccessPolicy (m_currentAccess);
         decl->setKind (KDevelop::Declaration::Type);
      }
   }
   else
   {
      KDevelop::FunctionDeclaration * decl =
         openDefinition<KDevelop::FunctionDeclaration> (id, range);
      if (decl != nullptr)
         decl->setKind (KDevelop::Declaration::Type);
   }

   DeclarationBuilderBase::visitFunc (item);
   closeDeclaration();

   note_close ();
}

void EasyDeclarationBuilder::visitParamDecl (TParamDecl * item)
{
   QString name = simple_declaration_name (item);
   note_open ("DeclarationBuilder Parameter " + name);

   // create variable declaration for argument
   KDevelop::DUChainWriteLocker lock(KDevelop::DUChain::lock());
   KDevelop::RangeInRevision range = editor()->findRange(item);
   KDevelop::QualifiedIdentifier id (name);

   KDevelop::Declaration * decl = openDefinition<KDevelop::Declaration> (id, range);
   decl->setKind(KDevelop::Declaration::Instance);

   DeclarationBuilderBase::visitParamDecl (item);
   closeDeclaration();

   note_close ();
}

void EasyDeclarationBuilder::visitVar (TVar * item)
{
   QString name = simple_declaration_name (item);
   note_open ("DeclarationBuilder Variable " + name);

   KDevelop::RangeInRevision range = editor()->findRange (item);
   KDevelop::QualifiedIdentifier id (name);

   KDevelop::DUChainWriteLocker lock (KDevelop::DUChain::lock());

   KDevelop::Declaration * decl;
   if (currentDeclaration<KDevelop::ClassDeclaration>() != nullptr)
      decl = openDefinition<KDevelop::ClassMemberDeclaration> (id, range);
   else
      decl = openDefinition<KDevelop::Declaration> (id, range);

   if (decl != nullptr)
   {
      decl->setDeclarationIsDefinition (true);
      decl->setKind (KDevelop::Declaration::Instance);
      if (KDevelop::ClassMemberDeclaration * member =
             dynamic_cast<KDevelop::ClassMemberDeclaration *> (decl))
         member->setAccessPolicy (m_currentAccess);
   }

   DeclarationBuilderBase::visitVar (item);
   closeDeclaration();

   note_close ();
}

void EasyDeclarationBuilder::visitVisibility (CmmMemberVisibility * item)
{
   if (item == nullptr) return;

   switch (item->access)
   {
      case privateAccess:
         m_currentAccess = KDevelop::Declaration::Private;
         break;
      case protectedAccess:
         m_currentAccess = KDevelop::Declaration::Protected;
         break;
      case publicAccess:
         m_currentAccess = KDevelop::Declaration::Public;
         break;
   }
}

void EasyDeclarationBuilder::updateCurrentType()
{
   KDevelop::DUChainWriteLocker lock (KDevelop::DUChain::lock());

   /* TypeBuilder muze visitClass/visitFunc zavolat driv, nez je otevrena
      deklarace (KDevelop 5.6); bez kontroly to padalo na NULL */
   if (currentDeclaration() != nullptr)
      currentDeclaration()->setAbstractType (currentAbstractType());
}

/* --------------------------------------------------------------------- */

} // end of namespace
