#include "visitor.h"

namespace Pascal
{

void PascalVisitor::visitProject (TModule * item)
{
   visitModule (item);
}

void PascalVisitor::visitModule (TModule * item)
{
   if (item == nullptr) return;
   if (TUnitModule * unit = item->toTUnitModule ())
   {
      visitDeclGroup (unit->intf_decl);
      visitDeclGroup (unit->impl_decl);
      visitStatementList (unit->init);
      visitStatementList (unit->finish);
   }
   else if (TProgramModule * program = item->toTProgramModule ())
   {
      visitDeclGroup (program->impl_decl);
      visitStatementList (program->init);
   }
   else if (TLibraryModule * library = item->toTLibraryModule ())
   {
      visitDeclGroup (library->impl_decl);
      visitStatementList (library->init);
   }
}

void PascalVisitor::visitDeclGroup (TDeclGroup * items)
{
   if (items == nullptr) return;
   for (TDeclSect * item = items->first; item != nullptr; item = item->next)
      visitDeclSect (item);
}

void PascalVisitor::visitDeclSect (TDeclSect * item)
{
   if (item == nullptr) return;
   if (TConstSect * sect = item->toTConstSect ())
   {
      for (TConstDecl * decl = sect->first; decl != nullptr; decl = decl->next)
         visitConstDecl (decl);
   }
   else if (TTypeSect * sect = item->toTTypeSect ())
   {
      for (TTypeDecl * decl = sect->first; decl != nullptr; decl = decl->next)
         visitTypeDecl (decl);
   }
   else if (TVarSect * sect = item->toTVarSect ())
   {
      for (TVarDecl * decl = sect->first; decl != nullptr; decl = decl->next)
         visitVarDecl (decl);
   }
   else if (TProcDecl * proc = item->toTProcDecl ())
      visitFuncDecl (proc);
   else if (TFieldDecl * field = item->toTFieldDecl ())
      visitFieldDecl (field);
   else if (TPropertyDecl * property = item->toTPropertyDecl ())
      visitPropertyDecl (property);
}

void PascalVisitor::visitTypeDecl (TTypeDecl * item)
{
   if (item == nullptr || item->typ == nullptr) return;
   if (TClassType * type = item->typ->toTClassType ())
      visitClass (item, type);
   else if (TInterfaceType * type = item->typ->toTInterfaceType ())
      visitInterface (item, type);
   else if (TRecordType * type = item->typ->toTRecordType ())
      visitRecord (item, type);
   else if (TEnumType * type = item->typ->toTEnumType ())
      visitEnum (item, type);
}

void PascalVisitor::visitClass (TTypeDecl *, TClassType * type)
{
   if (type != nullptr) visitComponents (type->components);
}

void PascalVisitor::visitInterface (TTypeDecl *, TInterfaceType * type)
{
   if (type != nullptr) visitComponents (type->components);
}

void PascalVisitor::visitComponents (TComponetsSect * items)
{
   if (items == nullptr) return;
   for (TComponentsItem * item = items->first; item != nullptr; item = item->next)
   {
      visitVisibility (item->acs);
      visitDeclGroup (item->members);
   }
}

void PascalVisitor::visitRecord (TTypeDecl *, TRecordType * type)
{
   if (type == nullptr || type->fields == nullptr) return;
   visitVisibility (PublicAccess);
   for (TFieldDecl * field = type->fields->first; field != nullptr; field = field->next)
      visitFieldDecl (field);
}

void PascalVisitor::visitEnum (TTypeDecl *, TEnumType * type)
{
   if (type == nullptr || type->elements == nullptr) return;
   for (TEnumItem * item = type->elements->first; item != nullptr; item = item->next)
      visitEnumItem (item);
}

void PascalVisitor::visitEnumItem (TEnumItem *)
{
}

void PascalVisitor::visitConstDecl (TConstDecl *)
{
}

void PascalVisitor::visitVarDecl (TVarDecl *)
{
}

void PascalVisitor::visitFieldDecl (TFieldDecl *)
{
}

void PascalVisitor::visitPropertyDecl (TPropertyDecl *)
{
}

void PascalVisitor::visitFuncDecl (TProcDecl * item)
{
   if (item == nullptr) return;
   visitParamList (item->param_list);
   visitDeclGroup (item->local);
   visitStatementList (item->body);
}

void PascalVisitor::visitParamList (TParamSect * items)
{
   if (items == nullptr) return;
   for (TParamItem * item = items->first; item != nullptr; item = item->next)
      visitParamDecl (item);
}

void PascalVisitor::visitParamDecl (TParamItem *)
{
}

void PascalVisitor::visitStatementList (TStatSeq *)
{
}

void PascalVisitor::visitVisibility (TComponentsItem_acs)
{
}

} // namespace Pascal
