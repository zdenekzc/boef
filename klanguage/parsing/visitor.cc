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

      case enumDecl:
         visitEnumType (item->toEnum ());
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

void EasyVisitor::visitClass (TClass * cls)
{
   if (cls == nullptr) return;

   QString name = QString::fromStdString (cls->name);
   note ("parsing class " + name);

   visitSubitems (cls->members);
}

void EasyVisitor::visitSimpleDecl (TSimpleDecl * simple)
{
   if (simple == nullptr) return;

   if (cmm_is_function_decl (simple) || simple->kind == constructorDecl)
      visitFunc (simple);
   else
      visitVar (simple);
}

void EasyVisitor::visitVar (TVar * item)
{
}

void EasyVisitor::visitFunc (TFunc * item)
{
   // if (item->Params != NULL)
   //    visitParamList (item->Params);
}

void EasyVisitor::visitParamList (TParamList * item)
{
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
