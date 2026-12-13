
/* code-comp.cc */

#include "code-comp.h"

#include "inf.h" // trace 
#include "str.h"
#include "conv.h"
#include "dictionary.h"
// #include "queue.h" /* cecko: nepouziva se */

#include "code-utils.h"

#ifdef USE_CLANG_IMPORT
   #include "clang-ast.h"
#endif

#ifdef USE_LIBCLANG_IMPORT
   #include "clang-libclang.h"
#endif

// #include <map>

#include <iostream>
using std::cout;
using std::endl;

OPEN_NAMESPACE

/* --------------------------------------------------------------------- */

void CmmImportCompiler::selectColor (CmmDecl * decl, string color_table) { input_select_color (decl, color_table); }
void CmmImportCompiler::selectIcon (CmmDecl * decl, string icon_name) { decl->item_icon = iconNameToIndex (icon_name); }

void CmmImportCompiler::markDefn (CmmDecl * decl) { input_mark_defn (decl); }
void CmmImportCompiler::markUsage (CmmBasic * item, CmmDecl * decl) { input_mark_usage (item, decl);}
void CmmImportCompiler::markOutline (CmmDecl * decl) { input_mark_outline (decl);}
void CmmImportCompiler::markTooltip (CmmDecl * decl, string text) { input_mark_tooltip (decl, text);}
void CmmImportCompiler::markOwner (CmmDecl * decl) { input_mark_owner (decl); }

void CmmImportCompiler::openCompletion (CmmDecl * decl, bool outside) { input_open_completion (this, decl, outside); }
void CmmImportCompiler::closeCompletion (CmmDecl * decl, bool outside) { input_close_completion (this, decl, outside); }

void CmmImportCompiler::openRegion (CmmDecl * decl) { }
void CmmImportCompiler::closeRegion () { }

/* --------------------------------------------------------------------- */

CmmImportCompiler::CmmImportCompiler ()
{
   // import_scope = nullptr;
 
   initColorTables ();
   
   #ifdef USE_CLANG_IMPORT
      source_manager = nullptr;
      translation_unit = nullptr;
      // ast_unit = nullptr;
   #endif

   unknown_scope = setup_scope ("(unknown)");
   extra_scope = setup_scope ("(extra)");
   clang_scope = setup_scope ("(clang)");
   libclang_scope = setup_scope ("(libclang)");
   foreign_scope = setup_scope ("(foreign)");
   used_scope = setup_scope ("(used)");

   // null
   CmmSimpleDecl * var = new CmmSimpleDecl;
   var->item_name = "null";
   var->item_ink = colorNameToIndex ("null");
   enterIntoScope (extra_scope, var);
}

CmmScope * CmmImportCompiler::setup_scope (string name)
{
   CmmScope * top = global_scope;
   CmmScope * scope = registerInnerScope (top, name);
   // scope->search_only = true;
   top->add (scope);
   // NO display.push (scope);
   top->using_list.add (scope);
   return scope;
}

CmmScope * CmmImportCompiler::registerInnerScope (CmmScope *top, string name)
{
   CmmScope * result = nullptr;
   if (top->registered_scopes.contains (name))
   {
      result = top->registered_scopes.get (name);
   }
   else
   {
      result = new CmmScope;
      result->hidden_scope = true;
      registerScope (top, name, result);
   }
   return result;
}

void CmmImportCompiler::enter_unknown (CmmScope * top, string name, CmmName * qual_name)
{
   CmmScope * scope = registerInnerScope (top, "(unknown)");
   CmmDecl * unknown = nullptr;
   if (scope->item_dict.contains (name))
   {
      unknown = scope->get (name);
   }
   else
   {
      unknown = new CmmDecl;
      unknown->item_name = name;
      unknown->item_ink = colorNameToIndex ("unknown");
      enterIntoScope (scope, unknown);
      copy_location (unknown, qual_name);
   }
   // qual_name->sim_basic = unknown;
}

#ifdef USE_LIBCLANG_IMPORT
void CmmImportCompiler::import_libclang_classes (string file_name, vector <string> options)
{
    libClangImport (this, libclang_scope, file_name, options);
}
#endif // USE_LIBCLANG_IMPORT

/* --------------------------------------------------------------------- */

CmmClass * CmmImportCompiler::addClass (string name)
{
   CmmClass * cls = convClass (searchScope (display.top (), name));
   
   if (cls == nullptr)
   {
       cls = new CmmClass;
       cls->name = name;
       cls->item_name = name;
       
       cls->attr = new CmmAttrSect;
       cls->members = new CmmItemSect;
       
       enter (cls);  
       selectColor (cls, "classColors");
       selectIcon (cls, "class");
   }

   return cls;
}

CmmSimpleDecl * CmmImportCompiler::addFunction (string name)
{
   CmmSimpleDecl * func = new CmmSimpleDecl;
   // func->name = name;
   func->item_name = name;
       
   func->is_function = true;
   func->item_ink = colorNameToIndex ("foreign");
   func->item_icon = iconNameToIndex ("function");
   
   CmmSimpleType * simple_type = new CmmSimpleType;
   simple_type->a_void = true;
   func->type_spec = simple_type;

   CmmSimpleName * simple_name = new CmmSimpleName;
   simple_name->id = name;
   
   CmmBasicDeclarator * basic_declarator = new CmmBasicDeclarator;
   basic_declarator->qual_name = simple_name;
      
   func->func_spec = new CmmFunctionDeclarator;
   func->func_spec->inner_declarator = basic_declarator;
   func->func_spec->parameters = new CmmItemSect;
   
   func->declarator = func->func_spec;
   
   func->attr = new CmmAttrSect;
   func->continue_block = new CmmItemSect;
   
   enter (func);
   return func;
}

void split_type (CmmItem * type, CmmExpr * & type_spec, CmmDeclarator * & declarator)
{
#if 0
   CmmDeclarator * d = type->toDeclarator ();
   if (d != nullptr)
   {
       while (d->type_from->toDeclarator () != nullptr)
          d = d->type_from->toDeclarator ();
        
       type_spec = d->type_from;
       assert (convExpr (type_spec) != nullptr);
       
       d->inner_declarator = declarator;
       declarator = d;
   }
   else
   {
      type_spec = type;
   }
   assert (convExpr (type_spec) != nullptr);
#endif
}

void CmmImportCompiler::addResult (CmmSimpleDecl * func, CmmType * type)
{
   split_type (type, func->type_spec, func->declarator);
}

void CmmImportCompiler::addParameter (CmmSimpleDecl * func, CmmType * type, string name)
{
   CmmSimpleDecl * param = new CmmSimpleDecl;
   param->item_name = name;
   param->item_type = type;
   
   CmmSimpleName * simple_name = new CmmSimpleName;
   simple_name->id = name;
   
   CmmBasicDeclarator * basic_declarator = new CmmBasicDeclarator;
   basic_declarator->qual_name = simple_name;
   // basic_declarator->type_from = type;

   param->declarator = basic_declarator;
   split_type (type, param->type_spec, param->declarator);
   
   /*
   CmmDeclarator * declarator = type->toDeclarator ();
   if (declarator != nullptr)
   {
       CmmDeclarator * d = declarator;
       while (d->type_from->toDeclarator () != nullptr)
          d = d->type_from->toDeclarator ();
        
       type = d->type_from;
       assert (convExpr (type) != nullptr);
       declarator->inner_declarator = basic_declarator;
   }
   else
   {
       declarator = basic_declarator;
   }
   
   param->type_spec = type; 
   param->declarator = declarator;
   */
   
   param->attr = new CmmAttrSect;
   param->continue_block = new CmmItemSect;
   
   func->func_spec->parameters->add (param);
}

CmmPointerDeclarator * CmmImportCompiler::addPointerType (CmmType * from)
{
    CmmPointerDeclarator * result = new CmmPointerDeclarator;
    result->type_from = from;
    result->cv_spec = new CmmCvSpecifier;
    return result;
}

CmmType * CmmImportCompiler::addReferenceType (CmmType * from)
{
    CmmReferenceDeclarator * result = new CmmReferenceDeclarator;
    result->type_from = from;
    result->cv_spec = new CmmCvSpecifier;
    return result;
}

CmmType * CmmImportCompiler::addArrayType (CmmType * from)
{
    CmmArrayDeclarator * result = new CmmArrayDeclarator;
    result->type_from = from;
    return result;
}

CmmType * CmmImportCompiler::addFunctionType (CmmType * from)
{
    CmmFunctionDeclarator * result = new CmmFunctionDeclarator;
    result->type_from = from;
    result->parameters = new CmmItemSect;
    return result;
}

/* --------------------------------------------------------------------- */

CLOSE_NAMESPACE

/* kate: indent-width 1; show-tabs true; replace-tabs true; remove-trailing-spaces all */
