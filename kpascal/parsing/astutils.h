#ifndef PASCAL_ASTUTILS_H
#define PASCAL_ASTUTILS_H

#include "node.h"

namespace Pascal
{

inline string functionName (const MiniPasFuncDecl * item)
{
   if (item == nullptr || item->function_name == nullptr) return "";
   return item->function_name->second.empty () ? item->function_name->first
                                                : item->function_name->second;
}

inline string functionOwner (const MiniPasFuncDecl * item)
{
   if (item == nullptr || item->function_name == nullptr ||
       item->function_name->second.empty ()) return "";
   return item->function_name->first;
}

inline string itemName (const MiniPasItem * item)
{
   if (item == nullptr) return "";
   switch (item->kind)
   {
      case moduleDecl: return static_cast<const MiniPasModule *> (item)->name;
      case typeDecl: return static_cast<const MiniPasTypeDecl *> (item)->name;
      case constDecl: return static_cast<const MiniPasConstDecl *> (item)->name;
      case enumItem: return static_cast<const MiniPasEnumItem *> (item)->name;
      case funcDecl: return functionName (static_cast<const MiniPasFuncDecl *> (item));
      case nameItem: return static_cast<const MiniPasName *> (item)->name;
      case useDecl: return static_cast<const MiniPasUseDecl *> (item)->name;
      default: return "";
   }
}

} // namespace Pascal

#endif // PASCAL_ASTUTILS_H
