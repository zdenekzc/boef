#include "visitor.h"

#include "cmm_ast_utils.h"
#include "note.h"

#include <QString>

namespace Easy {

/* --------------------------------------------------------------------- */

void EasyVisitor::visitElement (TDecl * item)
{
   if (item == nullptr) return;

   // trace ("one element");

   switch (item->kind)
   {
      case namespaceDecl:
         visitModule (item->toNamespace ());
         break;

      case classDecl:
         visitClass (item->toClass ());
         break;

      case visibilityKind:
         visitVisibility (item->toMemberVisibility ());
         break;

      case enumDecl:
         visitEnumType (item->toEnum ());
         break;

      case typedefDecl:
         visitTypedef (item->toTypedef ());
         break;

      case usingDecl:
         visitUsing (item->toUsing ());
         break;

      case simpleDecl:
      case constructorDecl:
         visitSimpleDecl (item->toSimpleDecl ());
         break;

      case templateDecl:
         if (CmmTemplate * tpl = item->toTemplate ())
            visitElement (tpl->inner_declaration);
         break;

      case externDecl:
         if (CmmExtern * ext = item->toExtern ())
            visitElement (ext->inner_declaration);
         break;

      case friendDecl:
         if (CmmFriend * fr = item->toFriend ())
            visitElement (fr->inner_declaration);
         break;

      default:
         break;
   }
}

void EasyVisitor::visitSubitems (TDeclList * decl_sect)
{
   if (decl_sect != nullptr)
      for (CmmItem * item : decl_sect->items)
         visitElement (item);
}

/* --------------------------------------------------------------------- */

void EasyVisitor::visitProject (TProject * item)
{
   visitSubitems (item);
}

void EasyVisitor::visitModule (TModule * item)
{
   if (item == nullptr) return;

   QString name = QString::fromStdString (item->name);
   note ("parsing module " + name);

   visitSubitems (item->members);
}

void EasyVisitor::visitEnumType (TEnumType * enum_type)
{
   if (enum_type == nullptr || enum_type->enum_items == nullptr) return;

   for (CmmEnumItem * item : enum_type->enum_items->items)
      visitEnumItem (item);
}

void EasyVisitor::visitEnumItem (TEnumItem * item)
{
}

void EasyVisitor::visitTypedef (CmmTypedef * item)
{
}

void EasyVisitor::visitUsing (CmmUsing * item)
{
}

void EasyVisitor::visitClass (TClass * cls)
{
   if (cls == nullptr) return;

   QString name = QString::fromStdString (cls->name);
   note ("parsing class " + name);

   visitSubitems (cls->members);
}

void EasyVisitor::visitVisibility (CmmMemberVisibility * item)
{
}

void EasyVisitor::visitSimpleDecl (TSimpleDecl * simple)
{
   if (simple == nullptr) return;

   if (cmm_is_function_decl (simple) || simple->kind == constructorDecl)
      visitFunc (simple);
   else
      visitVar (simple);

   // int a, b; je v AST reprezentovano pokracovacimi deklaracemi.
   if (simple->continue_block != nullptr)
      visitSubitems (simple->continue_block);
}

void EasyVisitor::visitVar (TVar * item)
{
}

void EasyVisitor::visitFunc (TFunc * item)
{
   if (item == nullptr) return;

   CmmItemSect * params = item->func_params;
   if (params == nullptr && item->func_spec != nullptr)
      params = item->func_spec->parameters;
   if (params == nullptr && cmm_function_declarator (item->declarator) != nullptr)
      params = cmm_function_declarator (item->declarator)->parameters;

   visitParamList (params);

   visitCompound (item->body);
}

void EasyVisitor::visitParamList (TParamList * item)
{
   if (item == nullptr) return;

   for (CmmItem * param : item->items)
   {
      if (param != nullptr && param->kind == simpleDecl)
         visitParamDecl (param->toSimpleDecl ());
   }
}

void EasyVisitor::visitCompound (CmmCompoundStat * item)
{
   if (item == nullptr || item->body == nullptr) return;

   for (CmmItem * statement : item->body->items)
      visitStatement (statement);
}

void EasyVisitor::visitStatement (CmmItem * item)
{
   if (item == nullptr) return;

   switch (item->kind)
   {
      case simpleDecl:
      case constructorDecl:
         visitSimpleDecl (item->toSimpleDecl ());
         break;
      case compoundStat:
         visitCompound (item->toCompoundStat ());
         break;
      case ifStat:
      {
         CmmIfStat * stat = item->toIfStat ();
         visitStatement (stat->cond);
         visitStatement (stat->then_stat);
         visitStatement (stat->else_stat);
         break;
      }
      case whileStat:
      {
         CmmWhileStat * stat = item->toWhileStat ();
         visitStatement (stat->cond);
         visitStatement (stat->body);
         break;
      }
      case doStat:
         visitStatement (item->toDoStat ()->body);
         break;
      case forStat:
      {
         CmmForStat * stat = item->toForStat ();
         visitStatement (stat->from_expr);
         visitStatement (stat->body);
         break;
      }
      case switchStat:
      {
         CmmSwitchStat * stat = item->toSwitchStat ();
         visitStatement (stat->cond);
         visitStatement (stat->body);
         break;
      }
      default:
         break;
   }
}

void EasyVisitor::visitParamDecl (TParamDecl * item)
{
}

void EasyVisitor::visitAttr (TAttr * item)
{
}

void EasyVisitor::visitList (TList * item)
{
}

/* --------------------------------------------------------------------- */

} // end of namespace
