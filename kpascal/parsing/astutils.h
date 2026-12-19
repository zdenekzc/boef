#ifndef PASCAL_ASTUTILS_H
#define PASCAL_ASTUTILS_H

#include "node.h"

namespace Pascal
{

/* A.B.C of a qualified name */
inline string qualifiedName (const TQualName * name)
{
   if (name == nullptr) return "";
   string result = name->id;
   for (TContName * cont = name->first; cont != nullptr; cont = cont->next)
      result += "." + cont->id;
   return result;
}

/* TFoo.Bar: the name of the procedure (Bar) and its class (TFoo) */
inline string procName (const TProcDecl * item)
{
   if (item == nullptr || item->proc_name == nullptr) return "";
   return item->proc_name->last != nullptr ? item->proc_name->last->id : item->proc_name->id;
}

inline string procOwner (const TProcDecl * item)
{
   if (item == nullptr || item->proc_name == nullptr || item->proc_name->first == nullptr) return "";
   string result = item->proc_name->id;
   for (TContName * cont = item->proc_name->first; cont != nullptr && cont != item->proc_name->last; cont = cont->next)
      result += "." + cont->id;
   return result;
}

inline bool isFunction (const TProcDecl * item)
{
   return item != nullptr && item->style == FunctionStyle;
}

/* the name of a type as written (Integer, string, TFoo) - "" for an anonymous structure */
inline string typeName (TType * type)
{
   if (type == nullptr) return "";
   if (TAliasType * alias = type->toTAliasType ()) return qualifiedName (alias->alias_name);
   if (type->toTStringType () != nullptr) return "string";
   if (TPointerType * pointer = type->toTPointerType ())
      return typeName (pointer->elem).empty () ? "" : "^" + typeName (pointer->elem);
   if (TArrayType * array = type->toTArrayType ())
      return typeName (array->elem).empty () ? "" : "array of " + typeName (array->elem);
   if (TSetType * set = type->toTSetType ())
      return typeName (set->elem).empty () ? "" : "set of " + typeName (set->elem);
   if (TClassOfType * cls = type->toTClassOfType ())
      return typeName (cls->elem).empty () ? "" : "class of " + typeName (cls->elem);
   return "";
}

inline string moduleName (Node * item)
{
   if (item == nullptr) return "";
   if (TUnitModule * unit = item->toTUnitModule ()) return unit->name;
   if (TProgramModule * program = item->toTProgramModule ()) return program->name;
   if (TLibraryModule * library = item->toTLibraryModule ()) return library->name;
   return "";
}

inline string itemName (Node * item)
{
   if (item == nullptr) return "";
   if (TTypeDecl * type = item->toTTypeDecl ()) return type->name;
   if (TConstDecl * constant = item->toTConstDecl ()) return constant->name;
   if (TEnumItem * value = item->toTEnumItem ()) return value->name;
   if (TProcDecl * proc = item->toTProcDecl ()) return procName (proc);
   if (TVarItem * variable = item->toTVarItem ()) return variable->name;
   if (TFieldItem * field = item->toTFieldItem ()) return field->name;
   if (TParamIdent * param = item->toTParamIdent ()) return param->name;
   if (TPropertyDecl * property = item->toTPropertyDecl ()) return property->name;
   if (TImportItem * import = item->toTImportItem ()) return import->name;
   return moduleName (item);
}

} // namespace Pascal

#endif // PASCAL_ASTUTILS_H
