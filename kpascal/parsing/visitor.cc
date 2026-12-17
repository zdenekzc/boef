#include "visitor.h"

namespace Pascal
{

void PascalVisitor::visitProject (MiniPasModule * item)
{
   visitModule (item);
}

void PascalVisitor::visitElement (MiniPasItem * item)
{
   if (item == nullptr) return;
   switch (item->kind)
   {
      case itemSect: visitSubitems (static_cast<MiniPasItemSect *> (item)); break;
      case moduleDecl: visitModule (static_cast<MiniPasModule *> (item)); break;
      case typeDecl: visitTypeDecl (static_cast<MiniPasTypeDecl *> (item)); break;
      case constDecl: visitConstDecl (static_cast<MiniPasConstDecl *> (item)); break;
      case varDecl: visitVarDecl (static_cast<MiniPasVarDecl *> (item)); break;
      case funcDecl: visitFuncDecl (static_cast<MiniPasFuncDecl *> (item)); break;
      case paramDecl: visitParamDecl (static_cast<MiniPasParamDecl *> (item)); break;
      case visibilityKind: visitVisibility (static_cast<MiniPasVisibility *> (item)); break;
      default: break;
   }
}

void PascalVisitor::visitSubitems (MiniPasItemSect * items)
{
   if (items == nullptr) return;
   for (MiniPasItem * item : items->items)
      visitElement (item);
}

void PascalVisitor::visitModule (MiniPasModule * item)
{
   if (item == nullptr) return;
   visitSubitems (item->interface_decl);
   visitSubitems (item->implementation_decl);
   visitStatementList (item->init);
   visitStatementList (item->finish);
}

void PascalVisitor::visitTypeDecl (MiniPasTypeDecl * item)
{
   if (item == nullptr || item->definition == nullptr) return;
   if (MiniPasClassType * type = item->definition->toMiniPasClassType ())
      visitClass (item, type);
   else if (MiniPasEnumType * type = item->definition->toMiniPasEnumType ())
      visitEnum (item, type);
}

void PascalVisitor::visitClass (MiniPasTypeDecl *, MiniPasClassType * type)
{
   if (type != nullptr) visitSubitems (type->members);
}

void PascalVisitor::visitEnum (MiniPasTypeDecl *, MiniPasEnumType * type)
{
   if (type == nullptr) return;
   for (int i = 0; i < type->items.size (); ++ i)
   {
      MiniPasItem * item = type->items.get (i);
      if (item != nullptr && item->kind == enumItem)
         visitEnumItem (static_cast<MiniPasEnumItem *> (item));
   }
}

void PascalVisitor::visitEnumItem (MiniPasEnumItem *)
{
}

void PascalVisitor::visitConstDecl (MiniPasConstDecl *)
{
}

void PascalVisitor::visitVarDecl (MiniPasVarDecl *)
{
}

void PascalVisitor::visitFuncDecl (MiniPasFuncDecl * item)
{
   if (item == nullptr) return;
   visitParamList (item->params);
   visitSubitems (item->local);
   visitStatementList (item->body);
}

void PascalVisitor::visitParamList (MiniPasItemSect * items)
{
   if (items == nullptr) return;
   for (MiniPasItem * item : items->items)
      if (item != nullptr && item->kind == paramDecl)
         visitParamDecl (static_cast<MiniPasParamDecl *> (item));
}

void PascalVisitor::visitParamDecl (MiniPasParamDecl *)
{
}

void PascalVisitor::visitStatementList (MiniPasItemSect *)
{
}

void PascalVisitor::visitVisibility (MiniPasVisibility *)
{
}

} // namespace Pascal
