#include "contextbuilder.h"

#include <language/duchain/duchain.h>
#include <language/duchain/topducontext.h>
#include <language/duchain/duchainlock.h>

#include "astutils.h"
#include "ducontext.h"
#include "editorintegrator.h"

namespace Pascal
{

PascalContextBuilder::PascalContextBuilder () : m_editor (nullptr)
{
}

PascalContextBuilder::~PascalContextBuilder ()
{
}

PascalEditorIntegrator * PascalContextBuilder::editor () const
{
   return m_editor;
}

void PascalContextBuilder::setEditor (PascalEditorIntegrator * editor)
{
   m_editor = editor;
}

KDevelop::ReferencedTopDUContext PascalContextBuilder::build (
   const KDevelop::IndexedString & url, Node * node,
   KDevelop::ReferencedTopDUContext updateContext)
{
   return ContextBuilderBase::build (url, node, updateContext);
}

KDevelop::DUContext * PascalContextBuilder::newContext (const KDevelop::RangeInRevision & range)
{
   return new PascalNormalDUContext (range, currentContext ());
}

KDevelop::TopDUContext * PascalContextBuilder::newTopContext (
   const KDevelop::RangeInRevision & range, KDevelop::ParsingEnvironmentFile * file)
{
   if (file == nullptr)
   {
      file = new KDevelop::ParsingEnvironmentFile (editor ()->currentDocument ());
      file->setLanguage (KDevelop::IndexedString ("Pascal"));
   }
   return new PascalTopDUContext (editor ()->currentDocument (), range, file);
}

void PascalContextBuilder::setContextOnNode (Node * item, KDevelop::DUContext * context)
{
   m_editor->setContextOnNode (item, context);
}

KDevelop::DUContext * PascalContextBuilder::contextFromNode (Node * item)
{
   return m_editor->contextFromNode (item);
}

KDevelop::RangeInRevision PascalContextBuilder::editorFindRange (Node * from, Node * to)
{
   return editor ()->findRange (from, to);
}

KDevelop::QualifiedIdentifier PascalContextBuilder::identifierForNode (Node * item)
{
   return KDevelop::QualifiedIdentifier (QString::fromStdString (itemName (dynamic_cast<MiniPasItem *> (item))));
}

void PascalContextBuilder::startVisiting (Node * item)
{
   if (item != nullptr && item->kind == moduleDecl)
      visitProject (static_cast<MiniPasModule *> (item));
}

void PascalContextBuilder::visitModule (MiniPasModule * item)
{
   if (item == nullptr) return;
   openContext (item, editor ()->findContextRange (item, true),
                KDevelop::DUContext::Namespace, item);
   PascalVisitor::visitModule (item);
   closeContext ();
}

void PascalContextBuilder::visitClass (MiniPasTypeDecl * declaration, MiniPasClassType * type)
{
   if (declaration == nullptr || type == nullptr) return;
   openContext (declaration, editor ()->findContextRange (declaration, type->with_body),
                KDevelop::DUContext::Class, declaration);
   PascalVisitor::visitClass (declaration, type);
   closeContext ();
}

void PascalContextBuilder::visitEnum (MiniPasTypeDecl * declaration, MiniPasEnumType * type)
{
   if (declaration == nullptr || type == nullptr) return;
   openContext (declaration, editor ()->findRange (declaration),
                KDevelop::DUContext::Other, declaration);
   PascalVisitor::visitEnum (declaration, type);
   closeContext ();
}

void PascalContextBuilder::visitFuncDecl (MiniPasFuncDecl * item)
{
   if (item == nullptr) return;
   openContext (item, editor ()->findContextRange (item, item->body != nullptr),
                KDevelop::DUContext::Function, item);
   PascalVisitor::visitFuncDecl (item);
   closeContext ();
}

} // namespace Pascal
