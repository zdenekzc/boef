#include "usebuilder.h"

#include <language/duchain/declaration.h>
#include <language/duchain/duchainlock.h>
#include <language/duchain/ducontext.h>
#include <language/duchain/identifier.h>

#include "editorintegrator.h"

namespace Pascal
{

PascalUseBuilder::PascalUseBuilder (PascalEditorIntegrator * editor,
                                    KDevelop::ReferencedTopDUContext top) :
   UseBuilderBase (), m_top (top)
{
   setEditor (editor);
}

void PascalUseBuilder::visitConstDecl (TConstDecl * item)
{
   if (item != nullptr) visitTree (item->val);
}

void PascalUseBuilder::visitVarDecl (TVarDecl * item)
{
   if (item != nullptr) visitTree (item->ini);
}

void PascalUseBuilder::visitParamDecl (TParamItem * item)
{
   if (item != nullptr) visitTree (item->ini);
}

void PascalUseBuilder::visitStatementList (TStatSeq * items)
{
   visitTree (items);
}

namespace
{
   class UseWalker : public TreeIfc
   {
   public:
      explicit UseWalker (PascalUseBuilder * builder) : m_builder (builder) {}
      void add (string, CmmBasic * value) override { m_builder->visitTree (value); }
   private:
      PascalUseBuilder * m_builder;
   };
}

void PascalUseBuilder::visitTree (Node * item)
{
   if (item == nullptr) return;
   if (TIdentExpr * name = item->toTIdentExpr ())
   {
      visitName (name);
      return;
   }
   UseWalker walker (this);
   item->subitems (& walker);
}

void PascalUseBuilder::visitName (TIdentExpr * item)
{
   if (item == nullptr || item->name.empty ()) return;
   const KDevelop::QualifiedIdentifier id (QString::fromStdString (item->name));
   const KDevelop::RangeInRevision range = editor ()->findRange (item);

   KDevelop::DUChainReadLocker lock (KDevelop::DUChain::lock ());
   QList<KDevelop::Declaration *> declarations = currentContext ()->findDeclarations (id, range.start);

   if (declarations.isEmpty ())
   {
      const QString lower = id.toString ().toLower ();
      const auto visible = currentContext ()->allDeclarations (range.start, currentContext ()->topContext ());
      for (const auto & entry : visible)
      {
         if (entry.first != nullptr && entry.first->identifier ().toString ().toLower () == lower)
         {
            declarations.append (entry.first);
            break;
         }
      }
   }

   if (declarations.isEmpty ()) return;
   const KDevelop::DeclarationPointer declaration (declarations.first ());
   lock.unlock ();
   newUse (range, declaration);
}

} // namespace Pascal
