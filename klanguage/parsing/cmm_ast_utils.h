#ifndef EASY_CMM_AST_UTILS_H
#define EASY_CMM_AST_UTILS_H

/* Pomocne funkce nad AST generovanym z cmm/cmm.g (C--). */

#include "node.h"

namespace Easy {

/* --------------------------------------------------------------------- */

inline string cmm_name_id (CmmName * name)
{
   if (name == nullptr) return "";

   switch (name->kind)
   {
      case simpleName:
         return name->toSimpleName ()->id;
      case globalName:
         return cmm_name_id (name->toGlobalName ()->inner_name);
      case destructorName:
         return cmm_name_id (name->toDestructorName ()->inner_name);
      case compoundName:
         return cmm_name_id (name->toCompoundName ()->right);
      case templateName:
         return cmm_name_id (name->toTemplateName ()->left);
      default:
         return "";
   }
}

inline CmmName * cmm_declarator_name (CmmDeclarator * declarator)
{
   CmmDeclarator * d = declarator;
   while (d != nullptr)
   {
      if (CmmBasicDeclarator * basic = d->toBasicDeclarator ())
         return basic->qual_name;
      d = d->inner_declarator;
   }
   return nullptr;
}

inline CmmFunctionDeclarator * cmm_function_declarator (CmmDeclarator * declarator)
{
   CmmDeclarator * d = declarator;
   while (d != nullptr)
   {
      if (CmmFunctionDeclarator * function = d->toFunctionDeclarator ())
         return function;
      d = d->inner_declarator;
   }
   return nullptr;
}

inline bool cmm_declarator_is_function (CmmDeclarator * declarator)
{
   CmmDeclarator * d = declarator;
   while (d != nullptr)
   {
      if (d->toFunctionDeclarator () != nullptr) return true;
      if (d->toConstructorDeclarator () != nullptr) return true;
      d = d->inner_declarator;
   }
   return false;
}

inline bool cmm_is_function_decl (CmmSimpleDecl * decl)
{
   if (decl == nullptr) return false;

   return cmm_declarator_is_function (decl->declarator) ||
          decl->body != nullptr ||
          decl->func_params != nullptr ||
          decl->func_spec != nullptr ||
          decl->is_function;
}

inline string cmm_declarator_id (CmmDeclarator * declarator)
{
   return cmm_name_id (cmm_declarator_name (declarator));
}

/* jmeno deklarace; konstruktor nema jmeno v deklaratoru, ale v type_spec */
inline string cmm_simple_decl_id (CmmSimpleDecl * decl)
{
   if (decl == nullptr) return "";

   string result = cmm_declarator_id (decl->declarator);
   if (result == "" && decl->type_spec != nullptr)
      result = cmm_name_id (decl->type_spec->toName ());
   return result;
}

inline string cmm_item_name (CmmItem * item)
{
   if (item == nullptr) return "";

   switch (item->kind)
   {
      case namespaceDecl:
         return item->toNamespace ()->name;
      case classDecl:
         return item->toClass ()->name;
      case enumDecl:
         return item->toEnum ()->name;
      case enumItem:
         return item->toEnumItem ()->name;
      case typedefDecl:
         return cmm_declarator_id (item->toTypedef ()->declarator);
      case simpleDecl:
      case constructorDecl:
         return cmm_simple_decl_id (item->toSimpleDecl ());
      default:
         return item->item_name;
   }
}

/* --------------------------------------------------------------------- */

} // end of namespace

#endif
