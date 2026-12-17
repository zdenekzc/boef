#ifndef PASCAL_CONTEXT_BUILDER_H
#define PASCAL_CONTEXT_BUILDER_H

#include <language/duchain/builders/abstractcontextbuilder.h>
#include <ktexteditor/range.h>

#include "visitor.h"

namespace Pascal
{

class PascalEditorIntegrator;
typedef KDevelop::AbstractContextBuilder<Node, Node> ContextBuilderBase;

class PascalContextBuilder : public ContextBuilderBase, public PascalVisitor
{
public:
   PascalContextBuilder ();
   ~PascalContextBuilder () override;

   PascalEditorIntegrator * editor () const;
   void setEditor (PascalEditorIntegrator * editor);

   KDevelop::ReferencedTopDUContext build (
      const KDevelop::IndexedString & url, Node * node,
      KDevelop::ReferencedTopDUContext updateContext = KDevelop::ReferencedTopDUContext ());

   void visitModule (MiniPasModule * item) override;
   void visitClass (MiniPasTypeDecl * declaration, MiniPasClassType * type) override;
   void visitEnum (MiniPasTypeDecl * declaration, MiniPasEnumType * type) override;
   void visitFuncDecl (MiniPasFuncDecl * item) override;

protected:
   PascalEditorIntegrator * m_editor;

   KDevelop::DUContext * newContext (const KDevelop::RangeInRevision & range) override;
   KDevelop::TopDUContext * newTopContext (const KDevelop::RangeInRevision & range,
                                           KDevelop::ParsingEnvironmentFile * file = nullptr) override;
   void startVisiting (Node * item) override;
   void setContextOnNode (Node * node, KDevelop::DUContext * context) override;
   KDevelop::DUContext * contextFromNode (Node * node) override;
   KDevelop::RangeInRevision editorFindRange (Node * from, Node * to) override;
   KDevelop::QualifiedIdentifier identifierForNode (Node * item) override;
};

} // namespace Pascal

#endif // PASCAL_CONTEXT_BUILDER_H
