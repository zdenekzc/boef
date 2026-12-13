#include "usebuilder.h"

#include <language/duchain/declaration.h>
#include <language/duchain/duchainlock.h>
#include <language/duchain/ducontext.h>
#include <language/duchain/identifier.h>

#include "cmm_ast_utils.h"
#include "editorintegrator.h"

namespace Easy {

EasyUseBuilder::EasyUseBuilder (EasyEditorIntegrator* editor, KDevelop::ReferencedTopDUContext top) :
   UseBuilderBase (),
   m_top (top)
{
   setEditor (editor);
}

void EasyUseBuilder::visitName (CmmSimpleName * item)
{
   if (item == nullptr || item->item_decl == nullptr) return;

   const KDevelop::QualifiedIdentifier id (QString::fromStdString (item->id));
   const KDevelop::RangeInRevision range = editor()->findRange (item);

   KDevelop::DUChainReadLocker lock (KDevelop::DUChain::lock());
   const QList<KDevelop::Declaration *> declarations =
      currentContext()->findDeclarations (id, range.start);
   if (declarations.isEmpty()) return;

   const KDevelop::DeclarationPointer declaration (declarations.first());
   lock.unlock();
   newUse (range, declaration);
}

void EasyUseBuilder::visitExpressionList (CmmItemSect * items)
{
   if (items == nullptr) return;

   for (CmmItem * item : items->items)
      visitExpression (dynamic_cast<CmmExpr *> (item));
}

void EasyUseBuilder::visitExpression (CmmExpr * item)
{
   if (item == nullptr) return;

   // Pro prvni verzi uses vytvarime jen z jednoduchych jmen. Slozena jmena a
   // pristupy k clenum vyzaduji typovou analyzu leve strany.
   if (CmmSimpleName * name = item->toSimpleName ())
   {
      visitName (name);
      return;
   }

   if (CmmPostfixExpr * postfix = item->toPostfixExpr ())
   {
      visitExpression (postfix->left);
      if (CmmCallExpr * call = item->toCallExpr ())
         visitExpressionList (call->param_list);
      if (CmmIndexExpr * index = item->toIndexExpr ())
         visitExpressionList (index->param_list);
      if (CmmGroupExpr * group = item->toGroupExpr ())
         visitExpressionList (group->param_list);
   }
   else if (CmmUnaryExpr * unary = item->toUnaryExpr ())
   {
      visitExpression (unary->param);
   }
   else if (CmmBinaryExpr * binary = item->toBinaryExpr ())
   {
      visitExpression (binary->left);
      visitExpression (binary->right);
   }

   if (CmmAssignmentExpr * assignment = item->toAssignmentExpr ())
      visitExpression (assignment->middle);
   if (CmmSubexprExpr * subexpr = item->toSubexprExpr ())
      visitExpression (subexpr->param);
   if (CmmModernCastExpr * cast = item->toModernCastExpr ())
      visitExpression (cast->param);
   if (CmmTypeidExpr * typeidExpr = item->toTypeidExpr ())
      visitExpression (typeidExpr->value);
   if (CmmCastExpr * cast = item->toCastExpr ())
   {
      visitExpression (cast->left);
      visitExpression (cast->right);
   }
}

void EasyUseBuilder::visitInitItem (CmmInitItem * item)
{
   if (item == nullptr) return;

   if (CmmInitSimple * simple = item->toInitSimple ())
      visitExpression (simple->inner_expr);
   else if (CmmInitList * list = item->toInitList ())
      for (CmmInitItem * nested : list->items)
         visitInitItem (nested);
}

void EasyUseBuilder::visitInitializer (CmmInitializer * item)
{
   if (item != nullptr)
      visitInitItem (item->value);
}

void EasyUseBuilder::visitStatement (CmmItem * item)
{
   if (item == nullptr) return;

   switch (item->kind)
   {
      case simpleDecl:
      case constructorDecl:
         visitInitializer (item->toSimpleDecl ()->init);
         break;
      case simpleStat:
         visitExpression (item->toSimpleStat ()->inner_expr);
         return;
      case labelStat:
         visitExpression (item->toLabelStat ()->inner_expr);
         return;
      case returnStat:
         visitExpression (item->toReturnStat ()->return_expr);
         return;
      case ifStat:
         visitExpression (dynamic_cast<CmmExpr *> (item->toIfStat ()->cond));
         break;
      case whileStat:
         visitExpression (dynamic_cast<CmmExpr *> (item->toWhileStat ()->cond));
         break;
      case doStat:
         visitExpression (item->toDoStat ()->cond_expr);
         break;
      case forStat:
      {
         CmmForStat * stat = item->toForStat ();
         visitExpression (dynamic_cast<CmmExpr *> (stat->from_expr));
         visitExpression (stat->iter_expr);
         visitExpression (stat->cond_expr);
         visitExpression (stat->step_expr);
         break;
      }
      case switchStat:
         visitExpression (dynamic_cast<CmmExpr *> (item->toSwitchStat ()->cond));
         break;
      default:
         break;
   }

   EasyVisitor::visitStatement (item);
}

} // end of namespace
