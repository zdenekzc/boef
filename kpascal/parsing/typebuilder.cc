#include "typebuilder.h"
#include "astutils.h"

#include <language/duchain/types/delayedtype.h>
#include <language/duchain/types/functiontype.h>
#include <language/duchain/types/integraltype.h>

#include <algorithm>
#include <cctype>

namespace Pascal
{

PascalTypeBuilder::PascalTypeBuilder () : TypeBuilderBase ()
{
}

KDevelop::AbstractType::Ptr PascalTypeBuilder::typeForName (const string & name)
{
   if (name.empty ())   // (a type without a name: record, array of a record ...)
      return KDevelop::AbstractType::Ptr (new KDevelop::IntegralType (KDevelop::IntegralType::TypeMixed));
   string lower = name;
   std::transform (lower.begin (), lower.end (), lower.begin (),
                   [] (unsigned char c) { return static_cast<char> (std::tolower (c)); });

   using KDevelop::IntegralType;
   uint type = IntegralType::TypeNone;
   if (lower == "integer" || lower == "longint" || lower == "int64") type = IntegralType::TypeInt;
   else if (lower == "cardinal" || lower == "longword" || lower == "word" || lower == "byte")
      type = IntegralType::TypeInt;
   else if (lower == "shortint" || lower == "smallint") type = IntegralType::TypeShort;
   else if (lower == "boolean" || lower == "bytebool" || lower == "wordbool" || lower == "longbool")
      type = IntegralType::TypeBoolean;
   else if (lower == "char" || lower == "ansichar") type = IntegralType::TypeChar;
   else if (lower == "widechar") type = IntegralType::TypeWchar_t;
   else if (lower == "string" || lower == "ansistring" || lower == "widestring" || lower == "shortstring")
      type = IntegralType::TypeString;
   else if (lower == "single") type = IntegralType::TypeFloat;
   else if (lower == "real" || lower == "double" || lower == "extended" || lower == "currency")
      type = IntegralType::TypeDouble;
   else if (lower == "pointer" || lower == "nil") type = IntegralType::TypeNull;
   else if (lower == "mixed" || lower == "variant") type = IntegralType::TypeMixed;
   else if (lower == "void") type = IntegralType::TypeVoid;

   if (type != IntegralType::TypeNone)
      return KDevelop::AbstractType::Ptr (new IntegralType (type));

   KDevelop::DelayedType::Ptr delayed (new KDevelop::DelayedType ());
   delayed->setIdentifier (KDevelop::IndexedTypeIdentifier (
      KDevelop::IndexedQualifiedIdentifier (KDevelop::QualifiedIdentifier (QString::fromStdString (name)))));
   return delayed;
}

void PascalTypeBuilder::visitClass (TTypeDecl * declaration, TClassType * type)
{
   KDevelop::StructureType::Ptr structure (new KDevelop::StructureType ());
   openType (structure);
   TypeBuilderBase::visitClass (declaration, type);
   updateCurrentType ();
   closeType ();
}

void PascalTypeBuilder::visitInterface (TTypeDecl * declaration, TInterfaceType * type)
{
   KDevelop::StructureType::Ptr structure (new KDevelop::StructureType ());
   openType (structure);
   TypeBuilderBase::visitInterface (declaration, type);
   updateCurrentType ();
   closeType ();
}

void PascalTypeBuilder::visitRecord (TTypeDecl * declaration, TRecordType * type)
{
   KDevelop::StructureType::Ptr structure (new KDevelop::StructureType ());
   openType (structure);
   TypeBuilderBase::visitRecord (declaration, type);
   updateCurrentType ();
   closeType ();
}

void PascalTypeBuilder::visitFuncDecl (TProcDecl * item)
{
   if (item == nullptr) return;
   KDevelop::FunctionType::Ptr function (new KDevelop::FunctionType ());
   openType (function);
   function->setReturnType (typeForName (isFunction (item) ? typeName (item->answer) : "void"));
   TypeBuilderBase::visitFuncDecl (item);
   updateCurrentType ();
   closeType ();
}

void PascalTypeBuilder::updateCurrentType ()
{
}

} // namespace Pascal
