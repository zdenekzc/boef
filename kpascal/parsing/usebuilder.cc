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

void PascalUseBuilder::visitConstDecl (MiniPasConstDecl * item)
{
   if (item != nullptr) visitExpression (item->value);
}

void PascalUseBuilder::visitVarDecl (MiniPasVarDecl * item)
{
   if (item != nullptr) visitExpression (item->init);
}

void PascalUseBuilder::visitParamDecl (MiniPasParamDecl * item)
{
   if (item != nullptr) visitExpression (item->init);
}

void PascalUseBuilder::visitStatementList (MiniPasItemSect * items)
{
   if (items == nullptr) return;
   for (MiniPasItem * item : items->items)
      if (item != nullptr && item->kind == statementItem)
         visitStatement (static_cast<MiniPasStatement *> (item));
}

void PascalUseBuilder::visitStatement (MiniPasStatement * item)
{
   if (item == nullptr) return;
   visitExpression (item->expression);
   visitExpression (item->second);
   visitExpression (item->third);
   visitStatementList (item->body);
   visitStatement (item->statement);
   visitStatement (item->else_statement);
}

void PascalUseBuilder::visitExpressions (MiniPasItemSect * items)
{
   if (items == nullptr) return;
   for (MiniPasItem * item : items->items)
      if (item != nullptr && item->kind == expressionItem)
         visitExpression (static_cast<MiniPasExpr *> (item));
}

void PascalUseBuilder::visitExpression (MiniPasExpr * item)
{
   if (item == nullptr) return;
   if (item->expr_kind == IdentifierExpr)
      visitName (item);

   // FieldExpr->name je nazev clenu; bez typove analyzy leve strany jej
   // nepripojujeme k nahodne deklaraci se stejnym jmenem.
   visitExpression (item->left);
   visitExpression (item->right);
   visitExpressions (item->arguments);
}

void PascalUseBuilder::visitName (MiniPasExpr * item)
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
