
/* comp.cc */

#include "comp.h"
#include <stdlib.h>   // realpath (.ti)
#include <stdio.h>
#include <string.h>   // memcpy (lib_parse)
#include <setjmp.h>
#include "c2cpp.h"
#include "cmm-classes.h"   // pozdni pruchody: tridy, kody typu pro pretizeni
#include "cpp-common.h"    // resolve_cpp: vyber funkci trid C++ (Qt)
#include "dump.h"          // tpl_instance_text (CMM_AST_TEMPLATES)
#include "cpp-lib.h"       // cmm_lib_inline, cmm_lib_c_linkage
#include "cmm-app.h"       // cmm --dcl: shared headers of an application
#include "textio.h"        // recallFileName

#include "inf.h" // trace 
#include "str.h"

#include "conv.h"
#include "dictionary.h"
// #include "queue.h"  /* cecko: queue.h vypusten (jako v gram) */

#include <map>
#include <cstdlib>   // strtoull

#include <iostream>
using std::cout;
using std::endl;

OPEN_NAMESPACE

/* cecko: typ za referenci (T & x => T) */
static CmmType * strip_reference (CmmType * type)
{
   while (type != nullptr && (type->kind == referenceDeclarator || type->kind == constSpec))
      if (type->kind == constSpec)
         type = type->toConstSpecifier ()->type_spec;   // const T & (declared_type)
      else
         type = type->toReferenceDeclarator ()->type_from;
   return type;
}


/* Lexer: translate () a storeLocation () generuje grm/cparser.py do
   cmm_parser.cpp (CmmParser : EnvInput); CmmLexer je typedef CmmParser. */

/********************************* TYPES **********************************/


/* The parser of the text of a template instance (parse_nested) shares the basic types and the
   global scope of the parser that makes it: thousands of such parsers are made for the headers
   of Qt and each had its own copies (4 KB, 2026-12-14). Set only around its constructor. */
static CmmCompiler * cmm_nested_parent = nullptr;

void CmmCompiler::init_types ()
{
   if (cmm_nested_parent != nullptr)
   {
      CmmCompiler * p = cmm_nested_parent;
      shortType = p->shortType;
      unsignedShortType = p->unsignedShortType;
      intType = p->intType;
      unsignedIntType = p->unsignedIntType;
      longType = p->longType;
      unsignedLongType = p->unsignedLongType;
      floatType = p->floatType;
      doubleType = p->doubleType;
      voidType = p->voidType;
      boolType = p->boolType;
      charType = p->charType;
      unsignedCharType = p->unsignedCharType;
      signedCharType = p->signedCharType;
      charPtrType = p->charPtrType;
      stringType = p->stringType;
      return;
   }

   shortType = new CmmSimpleType;
   shortType->a_short = true;

   unsignedShortType = new CmmSimpleType;
   unsignedShortType->a_unsigned = true;
   unsignedShortType->a_short = true;
   
   intType = new CmmSimpleType;
   intType->a_int = true;

   unsignedIntType = new CmmSimpleType;
   unsignedIntType->a_unsigned = true;
   unsignedIntType->a_int = true;

   longType = new CmmSimpleType;
   longType->a_long = true;

   unsignedLongType = new CmmSimpleType;
   unsignedLongType->a_unsigned = true;
   unsignedLongType->a_long = true;

   floatType = new CmmSimpleType;
   floatType->a_float = true;

   doubleType = new CmmSimpleType;
   doubleType->a_double = true;

   voidType = new CmmSimpleType;
   voidType->a_void = true;

   boolType = new CmmSimpleType;
   boolType->a_bool = true;

   charType = new CmmSimpleType;
   charType->a_char = true;

   signedCharType = new CmmSimpleType;
   signedCharType->a_char = true;
   signedCharType->a_signed = true;

   unsignedCharType = new CmmSimpleType;
   unsignedCharType->a_char = true;
   unsignedCharType->a_unsigned = true;

   charPtrType = new CmmPointerDeclarator;
   charPtrType->type_from = charType;
   
   stringType = new CmmSimpleName;
   stringType->id = "string";
}

/***************************** CMM COMPILER ******************************/

CmmCompiler::CmmCompiler ()
{
   remember_constructor = false;
   remember_tilda = false;
   pending_template = nullptr;
   lazy_bodies = false;
   lazy_scanned = 0;
   lazy_before = nullptr;
   extern_lang_depth = 0;
   extern_cpp_depth = 0;
   extern_c_depth = 0;
   lib_decl_depth = 0;
   lib_raw_free_template = false;
   lib_spec_count = 0;
   class_qualifier = nullptr;
   angle_split = false;
   enum_tail = 0;
   enum_typedef = false;
   pq_pos = 0;
   inline_namespace = false;
   template_keyword = false;
   alignas_pending = false;
   embed_pending = nullptr;
   attr_class = nullptr;
   prev_raw_symbol = 0;
   rq_pos = 0;
   attr_ident = "";
   attr_brackets = 0;
   attr_weak = false;
   attr_ctor = false;
   last_symbol = 0;
   func_depth = 0;
   class_var_count = 0;
   decl_class_level = -1;
   typedef_pending = false;
   defer_on = -1;
   tpl_root = nullptr;
   tpl_spec_decl = nullptr;
   tpl_extern_pending = false;
   tpl_extern = false;
   tpl_explicit_count = 0;
   tpl_partial_count = 0;
   tpl_depth = 0;
   ast_templates = -1;
   param_depth = 0;
   search_depth = 0;
   allow_conversion = false;
   remember_destructor = false;
   remember_global = false;
   remember_leading = false;

   #if 0
      using_modern_cast = false;
      cast_import = false;
   #endif

   if (cmm_nested_parent != nullptr)
      global_scope = cmm_nested_parent->global_scope;   // (parse_nested sets the scopes itself)
   else
   {
      global_scope = new CmmNamespace ();
      global_scope->name =  "";
   }
   display.push (global_scope);

   global_declarations = nullptr; // cecko: on_declaration_list testuje nullptr (CmmCompiler na zasobniku v qview)
   reopened_namespace = nullptr;
   tok_pos = 0;
   cond_open = 0;

   init_types ();
}

void CmmCompiler::on_declaration_list (CmmItemSect * decl_list)
{
   if (global_declarations == nullptr)
      global_declarations = decl_list;
} 

void CmmCompiler::parse_global_declarations ()
{
   global_declarations = parse_declaration_list ();
}

void CmmCompiler::rename (string old_name, string new_name)
{
   rename_dict.store (old_name, new_name);
}

/********************************** ITEM **********************************/

/* values of the generators of Qt and Python (CmmAltInfo, cmm_decl.h): the object of an item for
   writing ... */
CmmAltInfo * CmmItem::alt ()
{
   if (alt_info == nullptr) alt_info = new CmmAltInfo;
   return alt_info;
}

/* ... and for reading: an item without the object reads the empty values of a shared one */
static CmmAltInfo * cmm_alt_empty = nullptr;

CmmAltInfo * CmmItem::alt_get ()
{
   if (alt_info != nullptr) return alt_info;
   if (cmm_alt_empty == nullptr) cmm_alt_empty = new CmmAltInfo;
   return cmm_alt_empty;
}

/********************************* SCOPE **********************************/

CmmDecl * CmmScope::get (string name)
{
    return item_dict.get (name);
}

void CmmScope::add (CmmDecl * item)
{
    item_dict.store (item->item_name,item);
    item_list.add (item);
}

void CmmCompiler::enter (CmmDecl * item)
{
   // cout << "ENTER " << item->name << endl;
   CmmScope * scope = nullptr;
   int inx = display.size () - 1;
   if (inx < 0)
   {
      error ("No scopes in display");
   }
   while (scope == nullptr && inx >= 0)
   {
       CmmScope * tmp = display.get (inx);
       if (! tmp->search_only)
       {
          scope = tmp;
       }
      inx --;
   }
   if (scope == nullptr)
   {
      error ("All scopes are search-only");
   }

   enterIntoScope (scope, item);

   CmmScope * top = display.top ();
   if (top->search_only)
   {
      item->item_place = top;
      markOwner (item);   // owner block: navigator in the editor (input_mark_owner in qview)
   }
}

void CmmCompiler::enterIntoScope (CmmScope * scope, CmmDecl * item)
{
   // cout << "ENTER " << item->name << " to " << scope->name << endl;
   // struct stat { ... }; and then int stat (const char *, struct stat *); (sys/stat.h): the name
   // is the function from now on, the structure keeps the name __cm_struct_stat - the name that
   // getToken gives to stat after the keyword struct
   if (cmm_lib_main != "" && item->toClass () == nullptr && item->item_name != "" && scope->item_dict.contains (item->item_name))
      if (CmmDecl * old = scope->item_dict.get (item->item_name))
         if (old->toClass () != nullptr && item->toSimpleDecl () != nullptr && scope->toClass () == nullptr)
            scope->item_dict.store ("__cm_struct_" + item->item_name, old);
   // a source of C: a local variable with the name of a structure of an outer scope
   // (packet_t * packet = ...; sizeof (struct packet *) of packetfs.c of ToaruOS) - the same
   if (cmm_lib_main.length () > 2 && cmm_lib_main.substr (cmm_lib_main.length () - 2) == ".c" && item->toSimpleDecl () != nullptr &&
       item->item_name != "" && scope->toClass () == nullptr && ! scope->item_dict.contains (item->item_name))
      if (CmmDecl * outer = lookup (item->item_name))
         if (outer->toClass () != nullptr)
         {
            // (in the scope of the structure: the token after } of the function - struct tm * f
            // () after a function with a parameter tm - is read while its scope is still open,
            // the name it gets has to be known after it too)
            CmmScope * home = outer->item_context != nullptr ? outer->item_context : scope;
            home->item_dict.store ("__cm_struct_" + item->item_name, outer);
         }
   // a source of C: enum { ..., MenuEntry_Normal, ... } and then struct MenuEntry_Normal { ... }
   // (toaru/menu.h): the name stays the value of the enum (or the function, the variable), the
   // structure is known by the name that getToken gives it after the keyword struct
   bool tag_only = false;
   if (cmm_lib_main.length () > 2 && cmm_lib_main.substr (cmm_lib_main.length () - 2) == ".c" && item->toClass () != nullptr &&
       item->item_name != "" && scope->toClass () == nullptr && scope->item_dict.contains (item->item_name))
      if (CmmDecl * old = scope->item_dict.get (item->item_name))
         if (old != item && (old->toEnumItem () != nullptr || old->toSimpleDecl () != nullptr))
         {
            scope->item_dict.store ("__cm_struct_" + item->item_name, item);
            tag_only = true;
         }
   if (! tag_only) scope->item_dict.store (item->item_name, item);
   scope->item_list.add (item);
   if (cmm_app_track) item->item_unit = tpl_root != nullptr ? app_unit : cmm_app_cur_unit;   // cmm --dcl

   item->item_context = scope;
   if (scope->item_qual != "")
   {
      item->item_qual = scope->item_qual + '.' + item->item_name;
   }
   else
   {
      item->item_qual = item->item_name;
   }
}

void CmmCompiler::openScope (CmmScope * scope)
{
   display.push (scope);
}

void CmmCompiler::closeScope ()
{
   display.pop ();
   assert (display.size () > 0);
}

/*
CmmDecl * CmmCompiler::searchScope (CmmScope * scope, string name)
{
   CmmDecl * result = scope->item_dict.get (name);
   #if 0
   if (result == nullptr && scope->search_func != nullptr)
   {
      result = scope->search_func (name);
   }
   #endif
   // if (result != nullptr && scope->search_only)
   //   cout << "FOUND IN SEARCH ONLY SCOPE "<< result->item_qual << endl;
   return result;
}
*/

CmmDecl * CmmCompiler::searchScope (CmmScope * scope, string name)
{
   CmmDecl * result = scope->item_dict.get (name);
  
   // --lib-headers: a member of an anonymous union or struct of the class (union { QListData p;
   // Data * d; }; of QList <T>) is a member of the class
   if (result == nullptr && cmm_lib_main != "" && scope->kind == classDecl && search_depth < 50)
      if (CmmClass * ac = scope->toClass ())
         if (ac->members != nullptr)
            for (CmmItem * item = ac->members->first; item != nullptr && result == nullptr; item = item->next)
               if (CmmClass * inner = item->toClass ())
                  if (inner->item_name == "" && inner->members != nullptr && ! cmm_lib_named_member.contains (inner))
                  {
                     search_depth ++;
                     result = searchScope (inner, name);
                     search_depth --;
                  }

   // cout << "searching for " << name << " in " << scope->item_name << endl;
   if (result == nullptr)
      if (scope->kind == classDecl)
      {
          CmmClass * cls = scope->toClass ();
          if (cls->base_list != nullptr)
          {
             int cnt = 0;
             for (CmmBaseItem * base_item = cls->base_list->first; base_item != nullptr; base_item = base_item->next)
             {
                 CmmClass * base_cls = convClass (base_item->from_cls->item_decl);
                 // cecko: specializace sablony s bazi tehoz jmena (struct X <T *> : X <T>) - cyklus
                 if (base_cls != nullptr && base_cls != cls && search_depth < 50)
                 {
                     // cout << "searching for " << name << " in " << base_cls->name << endl;
                     search_depth ++;
                     CmmDecl * tmp = searchScope (base_cls, name);
                     search_depth --;
                     if (tmp != nullptr)
                     {
                        cnt ++;
                        if (cnt == 1)
                        {
                           result = tmp;
                        }
                        else
                        {
                           warning ("ambiguous name");
                        }
                     }
                 }
             }
          }
       }

   // owner block (openAccessScope): the scope has a copy of the dictionary of the owner
   // class only, members of its bases are found through the class (QPushButton => text
   // of QAbstractButton)
   if (result == nullptr && scope->search_only && scope->owner_cls != nullptr && scope->owner_cls != scope &&
       search_depth < 50)
   {
      search_depth ++;
      result = searchScope (scope->owner_cls, name);
      search_depth --;
   }

   if (cmm_app_track && result != nullptr && result->item_unit != 0) cmm_app_hit (result->item_unit);   // cmm --dcl
   return result;
}

CmmDecl * CmmCompiler::lookup (string name)
{
   CmmDecl * result = nullptr;
   int inx = display.size () - 1;
   while (result == nullptr && inx >= 0)
   {
      CmmScope * scope = display.get (inx);
      // out << "searching for " << name << " in " << scope->item_name << endl;
      result = searchScope (scope, name);
      
      if (result == nullptr)
      {
          int cnt = scope->using_list.size ();
          for (int inx = 0; inx < cnt && result == nullptr; inx++)
          {
             CmmScope * item = scope->using_list.get (inx);
             result = searchScope (item, name);
          }
      }
      
      inx = inx - 1;
   }
   // if (result != nullptr) cout << "LOOKUP " << name << endl;
   return result;
}

void CmmCompiler::lookupItemAndOwner (string name, CmmDecl * & result, CmmScope * & owner)
{
   result = nullptr;
   owner = nullptr;
   int inx = display.size () - 1;
   while (result == nullptr && inx >= 0)
   {
      CmmScope * scope = display.get (inx);
      
      result = searchScope (scope, name);
      if (result != nullptr)
      {
         owner = scope;
      }
         
      if (result == nullptr)
      {
         int cnt = scope->using_list.size ();
         for (int i = 0; i < cnt && result == nullptr; i++)
         {
            CmmScope * item = scope->using_list.get (i);
            result = searchScope (item, name);
            if (result != nullptr)
            {
               owner = item;
            }
         }
      }
      
      inx = inx - 1;
   }
}

void CmmCompiler::registerScope (CmmScope * scope, string name, CmmScope * item)
{
   item->item_name = name;
   scope->registered_scopes.store (name, item);
   scope->registered_list.add (item);
   item->item_context = scope;
   if (scope->item_qual != "")
   {
      item->item_qual = scope->item_qual + '.' + item->item_name;
   }
   else
   {
      item->item_qual = item->item_name;
   }
}

CmmScope * CmmCompiler::createLocalScope ()
{
   CmmScope * scope = new CmmScope;

   CmmScope * top = display.top ();
   top->registered_count = top->registered_count + 1;
   registerScope (top, '(' + IntToStr (top->registered_count) + ')', scope);

   return scope;
}

void CmmCompiler::openLocalScope (CmmItem * cond)
{
   CmmScope * top = display.top ();
   if (!top->search_only)
   {
      CmmScope * scope = createLocalScope ();
      scope->hidden_scope = true;
      openScope (scope);
      if (CmmSimpleDecl * simple_decl = convSimpleDecl (cond))
      {
         enterIntoScope (scope, simple_decl);
      }
   }
}

void CmmCompiler::closeLocalScope ()
{
   CmmScope * top = display.top ();
   if (!top->search_only)
      closeScope ();
}

void CmmCompiler::on_expr (CmmExpr * expr)
{
   #if 0
   expr->stop_file_search = true;
   #endif
}

void CmmCompiler::on_declarator (CmmDeclarator * declarator)
{
   #if 0
   declarator->stop_file_search = true;
   #endif
}

/******************************* NAMESPACE ********************************/

void CmmCompiler::on_namespace (CmmNamespace * ns)
{
   // cout << "NAMESPACE " << ns->simp_name->id << endl;
   if (ns->item_name == "")
      ns->item_name = ns->name; // cecko: jinak se prostor jmen zapise bez jmena (using namespace N)
   // cecko: znovu otevreny prostor jmen (namespace Qt { } v nekolika hlavickach) - deklarace
   // jdou do puvodniho (jinak by jmeno ukazovalo jen na posledni blok)
   reopened_namespace = nullptr;
   if (inline_namespace)
   {
      // library header: inline namespace N { ... } - the declarations go to the enclosing
      // namespace, the name N denotes it (std::__cxx11::basic_string, later namespace __cxx11 { })
      inline_namespace = false;
      CmmNamespace * parent = display.size () > 0 ? display.top ()->toNamespace () : nullptr;
      if (parent != nullptr && ns->item_name != "")
      {
         parent->item_dict.store (ns->item_name, parent);
         reopened_namespace = parent;
         inline_ns_pending = ns->item_name;   // (the classes declared in it keep the name for their symbols)
         return;
      }
   }
   if (ns->item_name != "" && display.size () > 0)
   {
      CmmDecl * old = searchScope (display.top (), ns->item_name);
      if (old != nullptr && old != ns && old->toNamespace () != nullptr)
      {
         reopened_namespace = old->toNamespace ();
         // namespace __cxx11 { ... } opened again: the name denotes the enclosing namespace
         // (declared inline before) - still the inline one for the symbols
         if (cmm_lib_main != "" && old->item_name != ns->item_name && old == display.top ())
            inline_ns_pending = ns->item_name;
      }
   }
   if (reopened_namespace == nullptr)
      enter (ns);
   selectColor (ns, "namespaceColors");
   selectIcon (ns, "namespace");
   markDefn (ns);
}

void CmmCompiler::on_open_namespace (CmmNamespace * ns)
{
   inline_ns_open.add (inline_ns_pending);
   inline_ns_pending = "";
   if (reopened_namespace != nullptr)
   {
      openScope (reopened_namespace);
      reopened_namespace = nullptr;
   }
   else
      openScope (ns);
   openCompletion (ns);
}

void CmmCompiler::on_close_namespace (CmmNamespace * ns)
{
   if (inline_ns_open.size () > 0) inline_ns_open.pop ();
   closeCompletion (ns);
   closeScope ();
}

/********************************** CLASS ********************************/

/* cecko: dopredna deklarace (class X;) a definice tridy jsou ruzne objekty - typy
   zachycene pred definici ukazuji na doprednou deklaraci; full_class => definice */
CmmClass * complete_class (CmmClass * cls)
{
   int guard = 0;
   while (cls != nullptr && cls->members == nullptr && cls->full_class != nullptr && guard++ < 100)
      cls = cls->full_class;
   // cmm --dcl: the definition of the class is needed, not only its declaration
   if (cmm_app_track && cls != nullptr && cls->item_unit != 0) cmm_app_hit (cls->item_unit);
   return cls;
}

void CmmCompiler::on_class (CmmClass * cls)
{
   // cout << "ON CLASS " << cls->src_file << ", " << cls->src_line << endl;
   cls->item_name = cls->name;
   // a class of an inline namespace of a library header (std::__cxx11::basic_string): the name
   // of the namespace is a part of its symbols
   if (cmm_lib_main != "" && inline_ns_open.size () > 0 && inline_ns_open.get (inline_ns_open.size () - 1) != "" && class_stack.size () == 0)
      cmm_lib_inline_ns.store (cls, inline_ns_open.get (inline_ns_open.size () - 1));
   class_qualifier = nullptr;
   if (cls->item_name == "")
      return;   // cecko: typedef struct { ... } X; - jmeno a zapis v on_typedef
   if (class_outer.contains (cls))
   {
      // class Outer::Inner { ... }: the definition belongs to the scope Outer
      CmmScope * outer = class_outer.get (cls);
      CmmClass * prev_inner = convClass (searchScope (outer, cls->item_name));
      if (prev_inner != nullptr && prev_inner != cls && prev_inner->members == nullptr)
         prev_inner->full_class = cls;
      pending_template = nullptr;
      enterIntoScope (outer, cls);
      markDefn (cls);
      return;
   }
   if (is_skipped_spec (cls) && tpl_extern && cmm_lib_main != "")
   {
      // extern template class allocator <char>; of a library header: not a specialization (it
      // was taken for one, without members - std::allocator <char> had no layout); the instance
      // is made from the template when it is used
      lib_skipped_spec.store (cls, false);
      pending_template = nullptr;
      return;
   }
   if (is_skipped_spec (cls))
   {
      // library header: a specialization X < ... > is a class of its own with a hidden name
      // (it does not hide the primary template, instances are not created)
      lib_skipped_spec.store (cls, false);
      lib_spec_count ++;
      lib_spec_name.store (cls, cls->item_name);
      // template <class> class function; (only declared) and class function <R (Args ...)> { ... }:
      // the first specialization gives the members of the template (std::function)
      if (CmmClass * primary = convClass (lookup (cls->item_name)))
         if (primary != cls && primary->members == nullptr && primary->full_class == nullptr &&
             primary->template_decl != nullptr)
            primary->full_class = cls;
      cls->name = cls->item_name + "__cm_lib_spec_" + IntToStr (lib_spec_count);
      cls->item_name = cls->name;
      if (pending_template != nullptr)
      {
         // (--lib-headers: a full specialization - template <> - is a class, not a pattern: it is
         // the instance for its arguments, tpl_instantiate_class_args)
         if (! (cmm_lib_main != "" && (pending_template->params == nullptr || pending_template->params->first == nullptr)))
            cls->template_decl = pending_template;
         // the real libstdc++ (-imacros): a partial specialization is chosen for the instances
         // as one of a template of C-- (template <typename _Val> struct _Node_traits <_Val, _Val *>
         // of std::map - the general template is for other kinds of pointers)
         // (only for the headers of libstdc++ itself: the templates of Qt are read as before)
         string spec_file = recallFileName (cls->src_file);
         bool std_file = (int) spec_file.find ("/include/c++/") >= 0 || (int) spec_file.find ("/cxx-std/") >= 0;
         if (cmm_lib_main != "" && cmm_imacros != "" && std_file && cls->template_decl != nullptr && lib_spec_args.contains (cls) &&
             lib_spec_name.contains (cls))
            if (CmmClass * primary = convClass (lookup (lib_spec_name.get (cls))))
               if (primary != cls && primary->template_decl != nullptr)
               {
                  CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
                  root->tpl_partials.add (cls);
                  root->tpl_partial_primary.store (cls, primary);
                  root->tpl_partial_args.store (cls, lib_spec_args.get (cls));
               }
         pending_template = nullptr;
      }
      enter (cls);
      return;
   }
   tpl_class_explicit (cls);   // explicitni instance template class Box <int>; (bod 7.19)
   tpl_class_partial (cls);    // castecna specializace template <class T> class Box <T *> (bod 7.21)

   // cecko: predchozi deklarace stejne tridy ve stejnem rozsahu
   CmmDecl * prev = lookup (cls->item_name);
   CmmClass * prev_cls = prev != nullptr ? prev->toClass () : nullptr;
   if (prev_cls != nullptr && prev_cls != cls)
   {
      if (prev_cls->members != nullptr)
         cls->full_class = prev_cls;     // class X; az po definici
      else if (prev_cls->item_context == display.top ())
         prev_cls->full_class = cls;     // class X; ... class X { ... };
      else
         cls->full_class = prev_cls;     // friend class X; ve tride => vnejsi X (az bude definovana)
   }

   // uplna specializace template <> class Info <char>: trida instance Info_char (registr instanci)
   if (tpl_class_specialization (cls))
   {
      pending_template = nullptr;
      tpl_spec_decl = cls;
   }
   // cecko: sablona tridy - Box <T> uz uvnitr jeji deklarace (metody QList <T> mid ())
   if (pending_template != nullptr)
   {
      cls->template_decl = pending_template;
      pending_template = nullptr;
   }
   // library header: friend class X; in a class declares X in the enclosing namespace, not a
   // nested class (the name of the symbol would be Outer::X)
   if (lib_decl_depth > 0 && isSymbol (SEMICOLON) && recent_token (3) == "friend" && get_class () != nullptr)
   {
      CmmScope * outer = nullptr;
      for (int i = display.size () - 1; i >= 0 && outer == nullptr; i --)
         if (display.get (i)->toClass () == nullptr && display.get (i)->toNamespace () != nullptr) outer = display.get (i);
      if (outer != nullptr)
      {
         pending_template = nullptr;
         CmmClass * known = convClass (searchScope (outer, cls->item_name));
         if (known != nullptr) cls->full_class = known;
         else enterIntoScope (outer, cls);
         return;
      }
   }
   enter (cls);
   selectColor (cls, "classColors");
   selectIcon (cls, "class");
   markDefn (cls);
}

/* class Outer::Inner { ... }: cls->name is the name before :: (class or namespace) */
void CmmCompiler::on_class_qualifier (CmmClass * cls)
{
   CmmDecl * d = class_qualifier != nullptr ? searchScope (class_qualifier, cls->name) : lookup (cls->name);
   CmmScope * scope = nullptr;
   if (d != nullptr)
   {
      if (CmmClass * c = d->toClass ()) scope = complete_class (c);
      else if (d->toNamespace () != nullptr) scope = d->toScope ();
   }
   if (scope == nullptr) error ("Unknown class or namespace " + cls->name);
   class_qualifier = scope;
   class_outer.store (cls, scope);
   if (cmm_app_capture && scope->item_unit != 0 && class_stack.size () == 0 && tpl_root == nullptr)
      cmm_app_unit_member (scope->item_unit);   // cmm --dcl: kept with the outer class
}

/* library header: class X < ... > - the arguments of a specialization are skipped (they are
   patterns: X <T *>, X <R (Args ...)>, X <1>, ...) */
void CmmCompiler::on_class_name (CmmClass * cls)
{
   if (lib_decl_depth == 0 || ! isSymbol (LESS)) return;
   int depth = 0;
   int inside = 0;
   string spec_args = "";   // text of the arguments without spaces
   bool closed = false;
   while (tokenKind != eofToken)
   {
      bool outer = false;   // the first < and the last >
      if (isSymbol (LPAREN) || isSymbol (LBRACKET) || isSymbol (LBRACE)) inside ++;
      else if (isSymbol (RPAREN) || isSymbol (RBRACKET) || isSymbol (RBRACE)) inside --;
      else if (inside == 0)
      {
         if (isSymbol (LESS)) { depth ++; outer = depth == 1; }
         else if (isSymbol (GREATER)) { depth --; outer = depth == 0; }
         else if (isSymbol (SHR)) { depth = depth - 2; if (depth <= 0) { spec_args = spec_args + ">"; outer = true; } }
         else if (isSymbol (SEMICOLON)) break;   // not a template argument list
      }
      // (token_text: :: and not ":" - template <> struct QMetaTypeId <QTextOption::Tab>)
      if (! outer) spec_args = spec_args + token_text ();
      // cmm --dcl: the specialization needs the declarations its arguments name
      if (cmm_app_capture && ! outer && symbol == IDENT) lookup (tokenTxt);
      checkSymbol (symbol);
      if (depth <= 0 && inside == 0) { closed = true; break; }
   }
   if (cmm_app_capture && class_stack.size () == 0 && tpl_root == nullptr)
   {
      lookup (cls->name);        // ... and its template
      cmm_app_unit_head ();      // (it is kept when these are, cmm-app.cc)
   }
   lib_skipped_spec.store (cls, true);
   if (closed) lib_spec_args.store (cls, spec_args);
   // a full specialization (template <> struct QListSpecialMethods <QString> { ... join ... }):
   // the class of the instance with these arguments (tpl_instantiate_class_args)
   // (not extern template class allocator <char>; - that is no specialization)
   if (closed && cmm_lib_main != "" && pending_template != nullptr && ! tpl_extern &&
       (pending_template->params == nullptr || pending_template->params->first == nullptr))
   {
      CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
      string skey = cls->name + "<" + spec_args + ">";
      // (declared before: template <> struct QListSpecialMethods <QString>; - its definition)
      if (root->lib_full_specs.contains (skey))
      {
         CmmClass * old = root->lib_full_specs.get (skey);
         if (old != nullptr && old != cls && old->members == nullptr && old->full_class == nullptr)
         {
            old->full_class = cls;
            if (root->lib_spec_used.contains (old))
            {
               root->lib_spec_used.store (cls, true);
               if (cmm_lib_file (cls->src_file) && ! cmm_lib_inst_classes.contains (cls)) cmm_lib_inst_classes.add (cls);
            }
            // (the instance was asked for already: its name with the arguments, for the symbols)
            if (cmm_lib_inst_name.contains (old) && ! cmm_lib_inst_name.contains (cls))
               cmm_lib_inst_name.store (cls, cmm_lib_inst_name.get (old));
            if (cmm_lib_inst_defaults.contains (old) && ! cmm_lib_inst_defaults.contains (cls))
               cmm_lib_inst_defaults.store (cls, cmm_lib_inst_defaults.get (old));
         }
      }
      else root->lib_full_specs.store (skey, cls);
      // an argument that is a typedef (Q_DECLARE_BUILTIN_METATYPE (ulong, ULong): template <>
      // struct QMetaTypeId2 <ulong>; QVariantList): the instance names the type it stands for -
      // QMetaTypeId2 <unsigned long> - the key with that text too
      {
         string alt = "";
         bool changed = false, first = true;
         int start = 0;
         for (int q = 0; q <= (int) spec_args.length (); q ++)
            if (q == (int) spec_args.length () || spec_args [q] == ',')
            {
               string part = spec_args.substr (start, q - start);
               start = q + 1;
               bool ident = part != "";
               for (int c = 0; c < (int) part.length () && ident; c ++)
               {
                  char ch = part [c];
                  ident = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == '_';
               }
               if (ident)
                  if (CmmTypedef * td = lookup (part) != nullptr ? lookup (part)->toTypedef () : nullptr)
                     if (td->item_type != nullptr && td->template_decl == nullptr)
                     {
                        string text = tpl_ast_arg_text (td->item_type);
                        string compact = "";
                        for (int c = 0; c < (int) text.length (); c ++)
                           if (text [c] != ' ') compact = compact + text.substr (c, 1);
                        if (compact != "" && compact != part) { part = compact; changed = true; }
                     }
               alt = alt + (first ? "" : ",") + part;
               first = false;
            }
         string akey = cls->name + "<" + alt + ">";
         if (changed && ! root->lib_full_specs.contains (akey)) root->lib_full_specs.store (akey, cls);
      }
      // (Q_DECLARE_TYPEINFO (QString, Q_MOVABLE_TYPE): cpp-common.cc cpp_lib_typeinfo)
      if (cls->name == "QTypeInfo")
      {
         cmm_lib_typeinfo_specs.store (spec_args, cls);
         cmm_lib_typeinfo_arg.store (cls, spec_args);
      }
   }
}

bool CmmCompiler::is_skipped_spec (CmmClass * cls)
{
   return lib_skipped_spec.contains (cls) && lib_skipped_spec.get (cls);
}

void CmmCompiler::on_open_class (CmmClass * cls)
{
   if (embed_pending != nullptr)
   {
      // struct A { struct B; ... } of C with the extensions of Plan 9 (getToken): B is the base
      CmmClass * bc = embed_pending;
      embed_pending = nullptr;
      if (cls->base_list == nullptr)
      {
         CmmSimpleName * bn = new CmmSimpleName;
         bn->kind = simpleName;
         bn->id = bc->item_name;
         bn->item_decl = bc;
         bn->item_type = bc;
         bn->type_flag = true;
         CmmBaseItem * bi = new CmmBaseItem;
         bi->kind = baseItem;
         bi->access = publicBase;
         bi->from_cls = bn;
         CmmBaseSect * bs = new CmmBaseSect;
         bs->kind = baseSect;
         bs->add (bi);
         cls->base_list = bs;
      }
   }
   // cecko: baze pres typedef (class QBitArray : public QByteArray, typedef QArray <char>
   //        QByteArray) - jmeno baze dal oznacuje tridu (hledani clenu, vptr, base_class)
   if (cls->base_list != nullptr)
      for (CmmBaseItem * b = cls->base_list->first; b != nullptr; b = b->next)
         if (b->from_cls != nullptr && b->from_cls->item_decl != nullptr)
            for (int guard = 0; guard < 20; guard ++)
            {
               CmmTypedef * td = b->from_cls->item_decl->toTypedef ();
               if (td == nullptr || td->item_type == nullptr) break;
               CmmDecl * target = td->item_type->toDecl ();
               if (target == nullptr || (target->toClass () == nullptr && target->toTypedef () == nullptr)) break;
               b->from_cls->item_decl = target;
            }
   // cecko: specializace sablony s bazi tehoz jmena (struct X <T *> : X <T>) - bez cyklu
   if (cls->base_list != nullptr)
      for (CmmBaseItem * b = cls->base_list->first; b != nullptr; b = b->next)
         if (b->from_cls != nullptr && b->from_cls->item_decl != nullptr && convClass (b->from_cls->item_decl) == cls)
            b->from_cls->item_decl = nullptr;
   if (cls->base_list != nullptr)
   {
      CmmBaseItem * base_item = cls->base_list->first; // !? only first
      if (base_item != nullptr)
      {
          CmmClass * base_cls = convClass (base_item->from_cls->item_decl);
          if (base_cls != nullptr)
          {
              cls->virtual_count = base_cls->virtual_count;
              int cnt = base_cls->virtual_methods.size ();
              for (int i = 0; i < cnt; i++)
                  cls->virtual_methods.add (base_cls->virtual_methods.get (i));
          }
      }
   }
   
   if (class_outer.contains (cls)) openScope (class_outer.get (cls));   // class Outer::Inner: names of Outer
   openScope (cls);
   // uplna specializace Info_char: jmeno Info uvnitr tridy oznacuje ji (konstruktor Info (char c))
   if (tpl_spec_decl == cls && tpl_spec_name != "")
      cls->item_dict.store (tpl_spec_name, cls);
   // library header: the same for a skipped specialization (constructor X (...) in class X <T *>)
   if (lib_spec_name.contains (cls))
      cls->item_dict.store (lib_spec_name.get (cls), cls);
   openCompletion (cls);
   class_stack.add (cls);
   if (alignas_pending)
   {
      alignas_pending = false;
      cmm_lib_alignas.store (cls, true);
   }
}

/* library header: struct { ... } name;  union U { ... } u;  struct X * p; as members - the parser
   reads the declarator as a statement after the class; here it becomes a member of that type
   (its place in the object, its members in expressions: ct.argb.alpha, d.data.shared) */
void CmmCompiler::lib_member_statements (CmmClass * cls)
{
   if (cmm_lib_main == "" || cls == nullptr || cls->members == nullptr || ! cmm_lib_file (cls->src_file)) return;
   CmmItem * item = cls->members->first;
   while (item != nullptr)
   {
      CmmItem * next = item->next;
      CmmClass * ic = item->toClass ();
      CmmSimpleStat * st = next != nullptr ? next->toSimpleStat () : nullptr;
      if (ic != nullptr && st != nullptr && st->inner_expr != nullptr && st->inner_expr->kind == simpleName)
      {
         CmmSimpleName * name = st->inner_expr->toSimpleName ();
         bool star = cmm_lib_star_names.contains (IntToStr (name->src_file) + ":" + IntToStr (name->src_line) + ":" +
                                                  IntToStr (name->src_col));
         CmmSimpleName * tname = new CmmSimpleName;
         tname->kind = simpleName;
         tname->id = ic->item_name;
         tname->item_decl = ic;
         tname->item_type = ic;
         tname->type_flag = true;
         CmmBasicDeclarator * bd = new CmmBasicDeclarator;
         bd->kind = basicDeclarator;
         bd->qual_name = name;
         CmmDeclarator * decl = bd;
         CmmType * type = ic;
         if (star)
         {
            CmmPointerDeclarator * pd = new CmmPointerDeclarator;
            pd->kind = pointerDeclarator;
            pd->inner_declarator = bd;
            pd->type_from = ic;
            decl = pd;
            type = pd;
         }
         CmmSimpleDecl * f = new CmmSimpleDecl;
         f->kind = simpleDecl;
         f->item_name = name->id;
         f->type_spec = tname;
         f->declarator = decl;
         f->item_type = type;
         f->src_file = name->src_file;
         f->src_line = name->src_line;
         f->src_col = name->src_col;
         cmm_lib_named_member.store (ic, true);
         CmmItem * after = next->next;
         next->remove ();
         item->insertAfter (f);
         enter (f);
         item = after;
         continue;
      }
      item = next;
   }
}

/* a default value of a parameter of a member function is read in the complete class:
      void paintBackground (QPainter *, const QRect &, int flags = DrawAsRoot) const;
      enum DrawWidgetFlags { DrawAsRoot = 0x01, ... };   (qwidget_p.h)
   The names of members that were not known yet are found at the end of the class. */
class LateDefaultNames : public TreeIfc
{
public:
   CmmCompiler * comp;
   CmmClass * cls;
   void add (string name, CmmBasic * value) override { visit (value); }
   void visit (CmmBasic * b)
   {
      if (b == nullptr) return;
      if (CmmSimpleName * n = b->toSimpleName ())
      {
         if (n->item_decl == nullptr)
            if (CmmDecl * d = comp->searchScope (cls, n->id))
            {
               n->item_decl = d;
               n->item_type = comp->type_from_decl (d);
            }
         return;
      }
      b->subitems (this);
   }
};

void CmmCompiler::lib_late_defaults (CmmClass * cls)
{
   if (cmm_lib_main == "" || cls == nullptr || cls->members == nullptr || ! cmm_lib_file (cls->src_file)) return;
   if (cls->template_decl != nullptr) return;
   LateDefaultNames v;
   v.comp = this;
   v.cls = cls;
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * d = item->toSimpleDecl ())
         if (is_func_decl (d) || d->is_function)
            if (CmmItemSect * plist = params_of (d))
               for (CmmItem * p = plist->first; p != nullptr; p = p->next)
                  if (CmmSimpleDecl * pd = p->toSimpleDecl ())
                     if (pd->init != nullptr) v.visit (pd->init);
}

void CmmCompiler::on_close_class (CmmClass * cls)
{
   attr_class = cls;   // (the token is }: __attribute__ ((packed)) may follow it)
   {
      string key = IntToStr (getTokenFileInx ()) + ":" + IntToStr (getTokenLine ()) + ":" + IntToStr (getTokenCol ());
      if (attr_later.contains (key) && attr_later.get (key) != 0)
      {
         long a = attr_later.get (key);
         if (a & 1) cmm_class_packed.store (cls, true);
         if (a / 2 > 0) cmm_class_aligned.store (cls, a / 2);
      }
   }
   lib_member_statements (cls);
   lib_late_defaults (cls);
   // nejvnejsi trida mimo telo funkce: odlozena tela (i vnorenych trid) - aktualni token je }
   if (class_stack.size () == 1 && func_depth == 0 && deferred.size () > 0)
      parse_deferred ();
   if (class_stack.size () > 0) class_stack.pop ();
   closeCompletion (cls);
   closeScope ();
   if (class_outer.contains (cls)) closeScope ();   // class Outer::Inner
   // --lib-headers: union { QHashData * d; Node * e; }; in a function (QHashData::detach_helper of
   // qhash.cpp) - the members of a local anonymous union are local variables at one place
   // (the generator gives them the same address: scan_locals)
   // (not union { ... } x; - a variable of the union, QVector <T>::realloc: the token after } decides)
   bool lone_union = false;
   if (cmm_lib_main != "" && func_depth > 0 && class_stack.size () == 0 && cls->item_name == "" && cls->members != nullptr &&
       display.size () > 0 && isSymbol (RBRACE))
   {
      InputItem * pos = mark ();
      checkSymbol (symbol);
      lone_union = isSymbol (SEMICOLON);
      rewind (pos);
   }
   if (lone_union)
      for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * m = item->toSimpleDecl ())
            if (m->item_name != "" && ! m->is_function && ! is_func_decl (m) && ! display.top ()->item_dict.contains (m->item_name))
            {
               display.top ()->item_dict.store (m->item_name, m);
               cm_local_union_members.store (m, true);
            }
   if (cmm_lib_main != "" && cls->template_decl != nullptr && cls->members != nullptr && ! in_template_pattern ())
   {
      CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
      if (root->tpl_fwd_names.size () > 0) tpl_complete_forward (cls);
   }
   // (a member of a class of the source - struct Data { ... } * data; in QDirPrivate of Qt 4 -
   // too; in a class of a library header lib_member_statements does it)
   if (class_stack.size () == decl_class_level ||
       (! class_typedef.contains (cls) && (class_stack.size () == 0 || func_depth > 0 || ! cmm_lib_file (cls->src_file))))
      class_variable (cls);
}

/* static const union { unsigned char c [8]; double d; } x = { ... };  (qnumeric_p.h of Qt 4) -
   a class with a body after the specifiers of a declaration: the class is read here, as a
   declaration of its own that is put before the one that is being read, and its name follows
   as a token (class_variable) - the type of the declaration. */

void CmmCompiler::decl_class ()
{
   if (! (tokenTxt == "union" || tokenTxt == "struct")) return;
   if (isSymbol (IDENT)) return;
   InputItem * pos = mark ();
   checkSymbol (symbol);
   if (isSymbol (IDENT)) checkSymbol (symbol);
   bool body = isSymbol (LBRACE);
   rewind (pos);
   if (! body) return;
   int save = decl_class_level;
   decl_class_level = class_stack.size ();
   CmmClass * cls = parse_class_declaration ();
   decl_class_level = save;
   if (cls != nullptr) add_global (cls);
}

void CmmCompiler::on_decl_class (CmmDeclSpec * spec)
{
   decl_class ();
}

void CmmCompiler::on_const_class (CmmConstSpecifier * spec)
{
   decl_class ();
}

/* struct { int a; } x;  union U { ... } * p, q;  (not a member of a class - lib_member_statements,
   not the type of a typedef): the current token is } of the class and the next one is a name or *.
   The name of the class is put between them as a token (struct { int a; } __cm_anon_1 x;), so a
   declaration follows the class. The token is put into the queue of the tokens of the input:
   the tokens of a body that is read again (mark / rewind) do not pass getToken. */
void CmmCompiler::class_variable (CmmClass * cls)
{
   if (! isSymbol (RBRACE)) return;
   InputItem * pos = mark ();   // (a token read directly is put into the queue by mark)
   InputItem * brace = present;
   if (brace == nullptr) { rewind (pos); return; }
   checkSymbol (RBRACE);
   bool var = isSymbol (STAR) || (isSymbol (IDENT) && tokenTxt.find ("__attribute") != 0);
   string next_txt = tokenTxt;
   bool is_name = isSymbol (IDENT);
   rewind (pos);
   InputItem * after = brace->next_token;
   if (! var || after == nullptr) return;
   // (the tokens are read again: the name is there)
   bool done = is_name && (next_txt.find ("__cm_anon_") == 0 || (cls->item_name != "" && next_txt == cls->item_name));
   if (cls->item_name == "")
   {
      if (done) cls->item_name = next_txt;
      else
      {
         CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
         root->class_var_count ++;
         cls->item_name = "__cm_anon_" + IntToStr (root->class_var_count);
      }
      cls->name = cls->item_name;
      enter (cls);
   }
   if (done) return;
   InputItem * item = new InputItem;
   item->symbol = IDENT;
   item->kind = nameToken;
   item->token_text = cls->item_name;
   item->token_val = "";
   item->token_sym = 0;
   item->token_tag = -1;
   item->inp_ch = after->inp_ch;
   item->inp_started = after->inp_started;
   item->inp_eof = after->inp_eof;
   item->file_num = after->file_num;
   item->line_num = after->line_num;
   item->col_num = after->col_num;
   item->prev_comment = nullptr;
   // (comments and spaces between } and the next token stay before the new token)
   InputItem * before = brace;
   while (before->next != nullptr && before->next != after) before = before->next;
   item->next = after;
   item->next_token = after;
   before->next = item;
   for (InputItem * t = brace; t != item; t = t->next)
      if (t->next_token == after) t->next_token = item;
}

void CmmCompiler::on_start_class (CmmClass * cls)
{
   if (typedef_pending) class_typedef.store (cls, true);
   typedef_pending = false;
}

void CmmCompiler::on_open_typedef (CmmTypedef * decl)
{
   typedef_pending = true;   // typedef struct { ... } X; - X is not a variable
}


/* ---------------------------------------------------------------------- */

/* Library headers (-isystem DIR): C++ headers of a library (Qt 5) are read tolerantly.
   - a function body in a library header is skipped (the code is in the library),
   - each declaration (global, in a namespace, member of a class) is read under its own error
     handler; when the parser cannot read it, the declaration is skipped and reading goes on
     (CMM_LIB_VERBOSE=1 prints every skipped declaration, otherwise only the summary),
   - declarations are read like extern "C++" { ... } (no C-- checks, names are not changed). */

Sequence <string> cmm_lib_dirs;
string cmm_lib_main = "";
Sequence <CmmClass *> cmm_lambda_classes;
string cmm_lib_uses = "";
string cmm_imacros = "";
int cmm_lib_skipped = 0;
int cmm_lib_declarations = 0;
int cmm_lib_stray = 0;
static Sequence <int> lib_file_state;        // by file index: 0 = unknown, 1 = other, 2 = library
static Sequence <int> c_file_state;          // by file index: 0 = unknown, 1 = no, 2 = a file of C (x.c)
static Sequence <int> lib_own_state;         // by file index: 0 = unknown, 1 = no, 2 = own (cmm_lib_own_file)
static Sequence <string> lib_skip_messages;  // first messages for the summary
static Dictionary <string, int> lib_skip_files;
static Sequence <string> lib_skip_file_names;

/* cmm --dcl: another main file (a process made for one source of an application) */
void cmm_lib_file_reset ()
{
   lib_file_state.clear ();
   lib_own_state.clear ();
   c_file_state.clear ();
}

bool cmm_lib_file (int inx)
{
   if (cmm_lib_dirs.size () == 0 || inx < 0) return false;
   while (lib_file_state.size () <= inx) lib_file_state.add (0);
   int st = lib_file_state.get (inx);
   if (st == 0)
   {
      string name = recallFileName (inx);
      st = 1;
      // --lib-headers: the source of a library is compiled - its headers are in the same
      // directories as the source, so every file except the main one is a library header
      if (cmm_lib_main != "" && name != cmm_lib_main) st = 2;
      // (the code made by moc and included in the source - "x.moc", "moc_x.cpp" - is a part of
      // the source: g++ compiles it into the object of the source too)
      if (st == 2)
      {
         int slash = (int) name.rfind ('/');
         string base = slash >= 0 ? name.substr (slash + 1) : name;
         int n = (int) base.length ();
         if ((n > 4 && base.substr (n - 4) == ".moc") || (n > 8 && base.substr (0, 4) == "moc_" && base.substr (n - 4) == ".cpp"))
            st = 1;
         // (a part of the source kept in a file of its own: #include "instr-asm-cpp.inc")
         if (n > 4 && base.substr (n - 4) == ".inc") st = 1;
         // (a source included in the source: #include "qchar.cpp" of qstring.cpp, #include
         // "harfbuzz-gsub.c" of harfbuzz.c - its functions are compiled into the object of the
         // source; nobody else compiles them)
         if ((n > 4 && base.substr (n - 4) == ".cpp") || (n > 3 && base.substr (n - 3) == ".cc") ||
             (n > 2 && base.substr (n - 2) == ".c")) st = 1;
      }
      for (int i = 0; i < cmm_lib_dirs.size (); i ++)
      {
         string dir = cmm_lib_dirs.get (i);
         if (name.length () > dir.length () && name.substr (0, dir.length ()) == dir) st = 2;
      }
      lib_file_state.change (inx, st);
   }
   return st == 2;
}

/* --lib-headers and at least one -isystem directory: the headers of the library are in the
   -isystem directories, the other headers (not those of cmm) belong to the program - nobody
   else compiles the inline functions of their classes */
int cmm_lib_user_dirs = 0;

bool cmm_lib_own_file (int inx)
{
   if (cmm_lib_main == "" || inx < 0 || ! cmm_lib_file (inx)) return false;
   while (lib_own_state.size () <= inx) lib_own_state.add (0);
   int st = lib_own_state.get (inx);
   if (st == 0)
   {
      string name = recallFileName (inx);
      bool real_dir = false;
      st = 2;
      for (int i = 0; i < cmm_lib_dirs.size (); i ++)
      {
         string dir = cmm_lib_dirs.get (i);
         if (dir == "//") continue;
         real_dir = true;
         if (name.length () > dir.length () && name.substr (0, dir.length ()) == dir) st = 1;
      }
      if (! real_dir || cmm_lib_user_dirs == 0) st = 1;
      // headers of cmm itself: include/ (stdio.h, cxx/vector) and lib/ (cmm-string-rc.h)
      if (cmm_sys_include != "" && name.length () > cmm_sys_include.length () && name.substr (0, cmm_sys_include.length ()) == cmm_sys_include) st = 1;
      if ((int) name.find ("/cmm/lib/") >= 0 || (int) name.find ("/cminirt/") >= 0 || (int) name.find ("/cmm/include/") >= 0) st = 1;
      if ((int) name.find ("lib/cmm-") >= 0 || (int) name.find ("cminirt/") >= 0) st = 1;   // (relative names)
      if (cmm_sys_include.length () > 8)
      {
         string lib_dir = cmm_sys_include.substr (0, cmm_sys_include.length () - 8) + "lib/";   // ".../include/" => ".../lib/"
         if (name.length () > lib_dir.length () && name.substr (0, lib_dir.length ()) == lib_dir) st = 1;
      }
      lib_own_state.change (inx, st);
   }
   return st == 2;
}

/* a header whose inline functions are read on demand and compiled by cmm: a header of the
   program; with --lib-inline also a header of the library (not the headers of cmm itself) */
bool cmm_lib_inline_all = false;
Sequence <CmmSimpleDecl *> cmm_lib_lazy_functions;   // functions of namespaces read on demand
Sequence <CmmSimpleDecl *> cmm_lib_wanted;           // functions selected by calls and operators in function bodies
static Sequence <CmmClass *> lib_wanted_classes;     // classes of the values of expressions in function bodies
static Dictionary <CmmClass *, bool> lib_wanted_class_set;

bool cmm_lib_lazy_file (int inx)
{
   if (cmm_lib_own_file (inx)) return true;
   if (! cmm_lib_inline_all || cmm_lib_main == "" || inx < 0 || ! cmm_lib_file (inx)) return false;
   string name = recallFileName (inx);
   if (cmm_sys_include != "" && name.length () > cmm_sys_include.length () && name.substr (0, cmm_sys_include.length ()) == cmm_sys_include) return false;
   if ((int) name.find ("/cmm/lib/") >= 0 || (int) name.find ("/cminirt/") >= 0 || (int) name.find ("/cmm/include/") >= 0) return false;
   // the real libstdc++: the bodies of its headers are not compiled by cmm (rvalue references,
   // parameter packs, tag dispatch - a body that was read was compiled wrong); the code of its
   // templates is made by g++ (lib-support.py), the rest is in libstdc++.so
   if (cmm_imacros != "" && (int) name.find ("/include/c++/") >= 0) return false;
   return true;
}

void cmm_lib_report ()
{
   if (cmm_lib_dirs.size () == 0) return;
   string text = "library headers: " + IntToStr (cmm_lib_declarations) + " declarations read, " +
                 IntToStr (cmm_lib_skipped) + " skipped";
   if (cmm_lib_stray > 0) text = text + ", " + IntToStr (cmm_lib_stray) + " groups of stray tokens";
   err_putln (text);
   if (cmm_lib_skipped == 0) return;
   // files with the most skipped declarations first (at most 10 lines)
   Dictionary <string, bool> shown;
   for (int n = 0; n < 10 && n < lib_skip_file_names.size (); n ++)
   {
      string best = "";
      for (int i = 0; i < lib_skip_file_names.size (); i ++)
      {
         string name = lib_skip_file_names.get (i);
         if (! shown.contains (name) && (best == "" || lib_skip_files.get (name) > lib_skip_files.get (best))) best = name;
      }
      shown.store (best, true);
      err_putln ("   " + IntToStr (lib_skip_files.get (best)) + " in " + best);
   }
   if (lib_skip_file_names.size () > 10) err_putln ("   ... (CMM_LIB_VERBOSE=1 prints every skipped declaration)");
}

bool CmmCompiler::lib_guard ()
{
   if (cmm_tolerant) return true;   // --uses: also the sources of the program
   return cmm_lib_dirs.size () > 0 && func_depth == 0 && cmm_lib_file (getTokenFileInx ());
}

CmmItem * CmmCompiler::parse_declaration ()
{
   // cmm --dcl: the driver only looks for the headers a source includes - the text of the
   // program (the source and its own headers) is left out
   if (cmm_app_scan && tpl_root == nullptr && class_stack.size () == 0 && func_depth == 0)
   {
      bool app_any = false;
      while (tokenKind != eofToken && cmm_app_program_file (getTokenFileInx ())) { checkSymbol (symbol); app_any = true; }
      if (tokenKind == eofToken || app_any)
      {
         // (the caller tests the next token itself: a declaration is returned for the text left out)
         CmmEmptyStat * none = new CmmEmptyStat;
         none->kind = emptyStat;
         storeLocation (none);
         stack_push (none);   // the caller pops the result (generated parser)
         return none;
      }
   }
   if (! lib_guard ()) return CmmParser::parse_declaration ();
   return lib_parse (0);
}

CmmItem * CmmCompiler::parse_member_item ()
{
   if (! lib_guard ()) return CmmParser::parse_member_item ();
   return lib_parse (1);
}

/* --uses: a statement of a function body that cannot be read is skipped */
CmmItem * CmmCompiler::parse_stat ()
{
   // --lib-headers: extern T f (); in a block that comes from a macro (Q_INIT_RESOURCE (name) is
   // do { extern int qInitResources_name (); qInitResources_name (); } while (0) - the pass over
   // the text of the source moves only the declarations it sees): the declaration is read in
   // the global scope, the statement is empty
   // --lib-headers: static_assert (condition, "text"); in a function is not a statement with code
   // (it was read as a call of a function without a declaration)
   if (! cmm_tolerant && cmm_lib_main != "" && func_depth > 0 && symbol == IDENT && tokenTxt == "static_assert")
   {
      CmmEmptyStat * none = new CmmEmptyStat;
      none->kind = emptyStat;
      storeLocation (none);
      int depth = 0;
      while (tokenKind != eofToken && ! (depth == 0 && isSymbol (SEMICOLON)))
      {
         if (isSymbol (LPAREN)) depth ++;
         else if (isSymbol (RPAREN)) depth --;
         checkSymbol (symbol);
      }
      checkSymbol (SEMICOLON);
      stack_push (none);   // the caller pops the result (generated parser)
      return none;
   }
   if (! cmm_tolerant && cmm_lib_main != "" && func_depth > 0 && isSymbol (KEYWORD_extern))
   {
      string text = "";
      int file = getTokenFileInx ();
      bool usable = true;
      CmmEmptyStat * none = new CmmEmptyStat;
      none->kind = emptyStat;
      storeLocation (none);
      for (int guard = 0; ! isSymbol (SEMICOLON) && tokenKind != eofToken && usable; guard ++)
      {
         if (tokenKind == stringToken || isSymbol (LBRACE) || guard > 200) usable = false;
         // (token_text: :: and not ":" - extern Qt::HANDLE qt_application_thread_id; in the
         // constructor of QEventDispatcherUNIXPrivate was a definition of a variable)
         text = text + token_text () + " ";
         checkSymbol (symbol);
      }
      if (! usable || ! isSymbol (SEMICOLON)) error ("Unsupported extern declaration in a block");
      checkSymbol (symbol);
      CmmDeclSect * list = parse_nested (text + ";", recallFileName (file), true);
      while (list != nullptr && list->first != nullptr)
      {
         CmmItem * item = list->first;
         item->remove ();
         add_global (item);
      }
      stack_push (none);   // the caller pops the result (generated parser)
      return none;
   }
   if (! cmm_tolerant) return CmmParser::parse_stat ();
   return lib_parse (2);
}

/* ---------------------------------------------------------------------- */

/* --uses FILE: declarations of the library headers used by the sources of the program */

bool cmm_tolerant = false;
bool cmm_far_externs = false;
bool cmm_pic = false;           // --pic: code for a shared library (the global variables of the unit through the GOT too)   // --far-externs: the address of an extern variable or function from the global offset table
int cmm_src_items = 0;
int cmm_src_skipped = 0;
static Dictionary <CmmDecl *, int> uses_count;
static Sequence <CmmDecl *> uses_list;
static Dictionary <string, int> unknown_count;   // names without a declaration
static Sequence <string> unknown_list;
static Dictionary <string, string> unknown_place;

/* --lib-headers: header functions that keep their bodies (lib_keep_body) and the names used by
   the main file and by each other: only the reachable ones are compiled */
string cmm_sys_include = "";
CmmClass * cmm_lib_qflags = nullptr;
Dictionary <CmmSimpleDecl *, bool> cmm_lib_kept;
static Dictionary <string, bool> lib_used_names;                    // used from the main file
static Dictionary <string, Sequence <string> *> lib_used_edges;     // kept function => names it uses
static Dictionary <string, bool> lib_kept_names;
static bool lib_closure_done = false;

static void lib_reach (string name, int depth)
{
   if (depth > 200 || ! lib_used_edges.contains (name)) return;
   Sequence <string> * list = lib_used_edges.get (name);
   for (int i = 0; i < list->size (); i ++)
   {
      string n = list->get (i);
      if (lib_used_names.contains (n)) continue;
      lib_used_names.store (n, true);
      lib_reach (n, depth + 1);
   }
}

Sequence <string> cmm_lib_kept_order;
static Dictionary <CmmSimpleDecl *, bool> cmm_lib_instances;   // instances of function templates of headers

/* An instance asked for by a declaration of a header outside of any function (a constant of
   an enum: isComplex = ! qIsTrivial <T> () of QTypeInfo) is not code of this unit: it is not
   compiled, unless the same instance is asked for by code later. The instances made for one
   such request (the instance and those its text asks for) form a group, forced together. */
static int lib_optional_depth = 0;                              // > 0: inside such a request
static Sequence <CmmSimpleDecl *> lib_optional_list;            // instances made for the requests
static Dictionary <CmmSimpleDecl *, int> lib_optional_first;    // group of an instance: [first, last)
static Dictionary <CmmSimpleDecl *, int> lib_optional_last;

static int lib_optional_begin ()
{
   lib_optional_depth ++;
   return lib_optional_list.size ();
}

static void lib_optional_end (int start)
{
   lib_optional_depth --;
   for (int k = start; k < lib_optional_list.size (); k ++)
   {
      CmmSimpleDecl * d = lib_optional_list.get (k);
      if (lib_optional_first.contains (d)) continue;
      lib_optional_first.store (d, start);
      lib_optional_last.store (d, lib_optional_list.size ());
   }
}

/* the instance is asked for by code: compiled, with its group */
static void lib_instance_force (CmmSimpleDecl * inst)
{
   if (inst == nullptr || lib_optional_depth > 0 || cmm_lib_instances.contains (inst)) return;
   if (! lib_optional_first.contains (inst)) return;   // not an instance of a header
   int first = lib_optional_first.get (inst);
   int last = lib_optional_last.get (inst);
   for (int k = first; k < last && k < lib_optional_list.size (); k ++)
      cmm_lib_instances.store (lib_optional_list.get (k), true);
}

/* the instance of a function template of a header made for a declaration or for a body read on
   demand (not compiled yet) with this symbol - the generator found a call of it */
CmmSimpleDecl * cmm_lib_optional_function (string symbol)
{
   static Dictionary <string, CmmSimpleDecl *> by_symbol;
   static int scanned = 0;
   while (scanned < lib_optional_list.size ())
   {
      CmmSimpleDecl * d = lib_optional_list.get (scanned ++);
      if (d == nullptr || d->body == nullptr || d->template_decl != nullptr || member_class (d) != nullptr) continue;
      string sym = cpp_lib_symbol (d);
      if (sym != "" && ! by_symbol.contains (sym)) by_symbol.store (sym, d);
   }
   return by_symbol.contains (symbol) ? by_symbol.get (symbol) : nullptr;
}

void cmm_lib_force (CmmSimpleDecl * f)
{
   if (f != nullptr && cmm_lib_kept.contains (f)) cmm_lib_instances.store (f, true);
}

/* an instance made for a request that need not be used, not asked for by code yet */
bool cmm_lib_optional (CmmSimpleDecl * f)
{
   return f != nullptr && lib_optional_first.contains (f) && ! cmm_lib_instances.contains (f);
}

bool cmm_lib_instance (CmmSimpleDecl * f)
{
   return f != nullptr && cmm_lib_instances.contains (f);
}

static int lib_lazy_reading = 0;   // > 0: lib_lazy_body reads a body (markUsage)

bool cmm_lib_needed (CmmSimpleDecl * f)
{
   if (f == nullptr || ! cmm_lib_kept.contains (f)) return false;
   if (cmm_lib_instances.contains (f)) return true;
   // an instance of an operator template made for a body that need not be used (a == b of QPair
   // <int, QCss::StyleRule> in QVector <T>::operator==, StyleRule has no operator ==): all the
   // operators have one name - compiled only when the generator finds a call of its symbol
   if (lib_optional_first.contains (f) && cpp_decl_op (f) != "" && member_class (f) == nullptr) return false;
   if (! lib_closure_done)
   {
      lib_closure_done = true;
      // closure: names used by the kept functions that are used
      // (Dictionary has no iteration: the names of the kept functions were recorded in order)
      for (int k = 0; k < cmm_lib_kept_order.size (); k ++)
         if (lib_used_names.contains (cmm_lib_kept_order.get (k))) lib_reach (cmm_lib_kept_order.get (k), 0);
   }
   return lib_used_names.contains (f->item_name);
}

void CmmCompiler::markUsage (CmmBasic * item, CmmDecl * decl)
{
   if (cmm_lib_main != "" && decl != nullptr && item != nullptr)
      if (CmmSimpleDecl * used = decl->toSimpleDecl ())
         if (used->is_function || is_func_decl (used))
         {
            // use of a function: from the main file, or from a kept header function
            CmmSimpleDecl * from = current_function ();
            if (! cmm_lib_file (item->src_file)) lib_used_names.store (used->item_name, true);
            // a body of a header read on demand (lib_lazy_body: operator== of QSizeF calls the static
            // inline qFuzzyCompare): read because it is needed - what it names is used
            else if (lib_lazy_reading > 0) lib_used_names.store (used->item_name, true);
            else if (from != nullptr && cmm_lib_kept.contains (from))
            {
               if (! lib_used_edges.contains (from->item_name)) lib_used_edges.store (from->item_name, new Sequence <string>);
               lib_used_edges.get (from->item_name)->add (used->item_name);
            }
         }
   if (! cmm_tolerant || item == nullptr || cmm_lib_file (item->src_file)) return;
   if (lib_decl_depth > 0) return;
   if (decl == nullptr)
   {
      string name = get_simple_name (item);
      if (name == "" || name == "nullptr" || name == "NULL" || name == "true" || name == "false") return;
      if (template_type_params.contains (name)) return;   // template <class T>
      if (! unknown_count.contains (name))
      {
         unknown_count.store (name, 0);
         unknown_list.add (name);
         unknown_place.store (name, recallFileName (item->src_file) + ":" + IntToStr (item->src_line));
      }
      unknown_count.store (name, unknown_count.get (name) + 1);
      return;
   }
   if (! cmm_lib_file (decl->src_file)) return;
   if (! uses_count.contains (decl))
   {
      uses_count.store (decl, 0);
      uses_list.add (decl);
   }
   uses_count.store (decl, uses_count.get (decl) + 1);
}

static string uses_kind (CmmDecl * d)
{
   if (d->toClass () != nullptr) return "class";
   if (d->toEnum () != nullptr) return "enum";
   if (d->toEnumItem () != nullptr) return "enum-item";
   if (d->toTypedef () != nullptr) return "typedef";
   if (d->toNamespace () != nullptr) return "namespace";
   if (CmmSimpleDecl * sd = d->toSimpleDecl ())
   {
      if (sd->is_constructor) return "constructor";
      if (sd->is_destructor) return "destructor";
      if (sd->is_function) return "function";
      return "variable";
   }
   return "other";
}

/* sorted lines (simple merge sort of strings) */
static void uses_sort (Sequence <string> & a)
{
   int n = a.size ();
   for (int width = 1; width < n; width = width * 2)
   {
      Sequence <string> b;
      for (int lo = 0; lo < n; lo = lo + 2 * width)
      {
         int mid = lo + width < n ? lo + width : n;
         int hi = lo + 2 * width < n ? lo + 2 * width : n;
         int i = lo;
         int j = mid;
         while (i < mid || j < hi)
         {
            if (j >= hi || (i < mid && ! (a.get (j) < a.get (i)))) { b.add (a.get (i)); i ++; }
            else { b.add (a.get (j)); j ++; }
         }
      }
      for (int k = 0; k < n; k ++) a.change (k, b.get (k));
   }
}

void cmm_uses_write (string file_name)
{
   FILE * f = fopen (file_name.c_str (), "w");
   if (f == nullptr) error ("Cannot write " + file_name);
   Sequence <string> lines;
   for (int i = 0; i < uses_list.size (); i ++)
   {
      CmmDecl * d = uses_list.get (i);
      string name = d->item_qual != "" ? d->item_qual : d->item_name;
      string file = recallFileName (d->src_file);
      int slash = (int) file.rfind ('/');
      if (slash >= 0) file = file.substr (slash + 1);
      lines.add (name + "\t" + uses_kind (d) + "\t" + IntToStr (uses_count.get (d)) + "\t" + file + ":" + IntToStr (d->src_line));
   }
   uses_sort (lines);
   string text = "# declarations of the library headers used by the sources: name, kind, number of uses, header:line\n";
   for (int i = 0; i < lines.size (); i ++) text = text + lines.get (i) + "\n";
   fputs (text.c_str (), f);
   Sequence <string> unknown;
   for (int i = 0; i < unknown_list.size (); i ++)
   {
      string name = unknown_list.get (i);
      unknown.add (name + "\t" + IntToStr (unknown_count.get (name)) + "\t" + unknown_place.get (name));
   }
   uses_sort (unknown);
   text = "# names without a declaration: name, number of uses, first place\n";
   for (int i = 0; i < unknown.size (); i ++) text = text + unknown.get (i) + "\n";
   fputs (text.c_str (), f);
   fclose (f);
   err_putln ("sources: " + IntToStr (cmm_src_items) + " declarations and statements read, " + IntToStr (cmm_src_skipped) +
              " skipped; " + IntToStr (uses_list.size ()) + " library declarations used, " +
              IntToStr (unknown_list.size ()) + " names without a declaration");
}

/* skips one declaration: to ; outside of brackets or to the } that closes its block */
void CmmCompiler::lib_skip_declaration ()
{
   bool typed = isSymbol (KEYWORD_typedef) || isSymbol (KEYWORD_class) || isSymbol (KEYWORD_struct) ||
                isSymbol (KEYWORD_union) || isSymbol (KEYWORD_enum);
   int depth = 0;
   int count = 0;
   while (tokenKind != eofToken)
   {
      if (depth == 0 && isSymbol (SEMICOLON)) { checkSymbol (symbol); break; }
      if (isSymbol (LPAREN) || isSymbol (LBRACKET) || isSymbol (LBRACE)) depth ++;
      else if (isSymbol (RPAREN) || isSymbol (RBRACKET))
      {
         if (depth > 0) depth --;
      }
      else if (isSymbol (RBRACE))
      {
         if (depth == 0)
         {
            // } of the enclosing block: the declaration ends before it
            if (count == 0) checkSymbol (symbol);   // never leave without progress
            break;
         }
         depth --;
         checkSymbol (symbol);
         count ++;
         if (depth == 0)
         {
            if (isSymbol (SEMICOLON)) { checkSymbol (symbol); break; }
            // struct { ... } x;  typedef struct { ... } T;  - continue to ;
            if (typed && ((symbol == IDENT) || isSymbol (STAR) || isSymbol (BIT_AND))) continue;
            break;
         }
         continue;
      }
      checkSymbol (symbol);
      count ++;
   }
}

/* tokens that cannot start a declaration (the generated loop of declarations would end and
   the enclosing rule would fail): skipped up to the next possible start */
void CmmCompiler::lib_skip_strays (bool member)
{
   int count = 0;
   bool only_stars = true;
   while (tokenKind != eofToken && (cmm_tolerant || cmm_lib_file (getTokenFileInx ())))
   {
      // } ends the enclosing block; on the global level (--uses) it is a stray token
      if (isSymbol (RBRACE) && ! (cmm_tolerant && display.size () == 1 && extern_lang_depth == 0)) break;
      bool ok = tokenKind == nameToken || isSymbol (SEMICOLON) || isSymbol (LBRACE) || isSymbol (BIT_NOT) ||
                isSymbol (SCOPE);
      // keywords that start no declaration (the loop of declarations would end)
      if (isSymbol (KEYWORD_else) || isSymbol (KEYWORD_catch) || isSymbol (KEYWORD_case) || isSymbol (KEYWORD_default) ||
          isSymbol (KEYWORD_break) || isSymbol (KEYWORD_continue) || isSymbol (KEYWORD_return) || isSymbol (KEYWORD_goto) ||
          isSymbol (KEYWORD_try) || isSymbol (KEYWORD_do))
         ok = false;
      // (a declaration after template <...> or friend in a class is read by the rule for declarations)
      if (! member && get_class () == nullptr &&
          (isSymbol (KEYWORD_public) || isSymbol (KEYWORD_private) || isSymbol (KEYWORD_protected)))
         ok = false;
      if (ok) break;
      if (! isSymbol (STAR)) only_stars = false;
      checkSymbol (symbol);
      count ++;
   }
   // struct { ... } * p; - the name after the stars is a pointer (layout of the class, cpp-lib.cc)
   if (count > 0 && only_stars)
      cmm_lib_star_names.store (IntToStr (getTokenFileInx ()) + ":" + IntToStr (getTokenLine ()) + ":" + IntToStr (getTokenCol ()), true);
   if (count > 0)
   {
      cmm_lib_stray ++;
      if (getenv ("CMM_LIB_VERBOSE") != nullptr)
         err_putln (recallFileName (getTokenFileInx ()) + ":" + IntToStr (getTokenLine ()) + ":" + IntToStr (getTokenCol ()) +
                    ": skipped " + IntToStr (count) + " tokens before this place (no declaration starts with them)");
   }
}

CmmItem * CmmCompiler::lib_parse (int rule)
{
   bool member = rule == 1;
   bool lib = cmm_lib_file (getTokenFileInx ());   // library header (not a source read with --uses)
   if (lib && rule != 2 && symbol == IDENT && tokenTxt == "static_assert")
   {
      // library header: static_assert (...) is not a declaration, it is left out
      CmmEmptyStat * none = new CmmEmptyStat;
      none->kind = emptyStat;
      storeLocation (none);
      lib_skip_declaration ();
      stack_push (none);   // the caller pops the result (generated parser)
      return none;
   }
   if (rule == 2 && isSymbol (LBRACE)) return CmmParser::parse_stat ();   // block: its statements have handlers
   // namespace N { ... } and extern "C" { ... }: only containers, their declarations have
   // handlers of their own
   bool container = false;
   if (rule == 0)
   {
      if (isSymbol (KEYWORD_namespace)) container = true;
      else if (isSymbol (KEYWORD_extern))
      {
         InputItem * pos = mark ();
         checkSymbol (symbol);
         if (tokenKind == stringToken)
         {
            checkSymbol (symbol);
            container = isSymbol (LBRACE);
         }
         rewind (pos);
      }
   }
   if (container)
   {
      // cmm --dcl: the text that opens the block (namespace N {, extern "C" {) - written again
      // around the declarations of the block that are kept; namespace A = B; is a declaration
      bool app_block = false;
      int app_alias = 0;
      if (cmm_app_capture && lib && tpl_root == nullptr && cmm_app_cur_unit == 0)
      {
         string open_text = inline_namespace ? "inline " : "";
         InputItem * pos = mark ();
         int count = 0;
         while (tokenKind != eofToken && ! isSymbol (LBRACE) && ! isSymbol (SEMICOLON) && ! isSymbol (ASSIGN) && count < 20)
         {
            open_text = open_text + tokenTxt + " ";
            checkSymbol (symbol);
            count ++;
         }
         app_block = isSymbol (LBRACE);
         rewind (pos);
         if (app_block) cmm_app_block_open (open_text + "{");
         else app_alias = cmm_app_unit_begin (this);
      }
      if (lib) lib_decl_depth ++;
      CmmItem * inner = CmmParser::parse_declaration ();
      if (lib) lib_decl_depth --;
      if (app_block) cmm_app_block_close (this);
      if (app_alias != 0) cmm_app_unit_end (app_alias, this, inner, 0);
      return inner;
   }
   int app_unit_now = 0;
   int app_skips = cmm_lib_skipped;
   if (cmm_app_capture && lib && rule == 0 && tpl_root == nullptr && cmm_app_cur_unit == 0) app_unit_now = cmm_app_unit_begin (this);

   // state of the parser before the declaration
   int s_display = display.size ();
   int s_class = class_stack.size ();
   int s_func = func_depth;
   int s_param = param_depth;
   int s_tpl = tpl_depth;
   int s_stack = stack.size ();
   int s_params_scope = params_scope.size ();
   int s_deferred = deferred.size ();
   int s_extern_lang = extern_lang_depth;
   int s_extern_cpp = extern_cpp_depth;
   int s_extern_c = extern_c_depth;
   int s_lib = lib_decl_depth;
   int s_angle = angle_stack.size ();
   CmmTemplate * s_pending = pending_template;
   bool s_tpl_extern = tpl_extern;
   bool s_tpl_extern_pending = tpl_extern_pending;
   bool s_parameter_item = parameter_item;
   int s_file = getTokenFileInx ();
   int s_line = getTokenLine ();
   int s_col = getTokenCol ();
   InputItem * start = mark ();
   int s_mark = mark_level;
   jmp_buf s_jump;
   memcpy (s_jump, error_jump, sizeof (jmp_buf));
   int s_optional_1 = lib_optional_depth;   // (an error leaves the requests of optional instances open)
   bool s_ready = error_jump_ready;

   CmmItem * result = nullptr;
   if (lib) { lib_decl_depth ++; cmm_lib_declarations ++; }
   else cmm_src_items ++;
   disable_error_messages ();
   noMessages ++;
   error_jump_ready = true;
   if (setjmp (error_jump) == 0)
   {
      if (rule == 1) result = CmmParser::parse_member_item ();
      else if (rule == 2) result = CmmParser::parse_stat ();
      else result = CmmParser::parse_declaration ();
      memcpy (error_jump, s_jump, sizeof (jmp_buf));
      lib_optional_depth = s_optional_1;
      error_jump_ready = s_ready;
      noMessages --;
      enable_error_messages ();
      lib_decl_depth = s_lib;
      mark_level = s_mark - 1;   // the mark is not needed any more (skipRewind)
   }
   else
   {
      // error inside the declaration: parser state back, the declaration is skipped
      memcpy (error_jump, s_jump, sizeof (jmp_buf));
      lib_optional_depth = s_optional_1;
      error_jump_ready = s_ready;
      noMessages --;
      enable_error_messages ();
      while (display.size () > s_display) display.pop ();
      while (class_stack.size () > s_class) class_stack.pop ();
      while (stack.size () > s_stack) stack.pop ();
      while (params_scope.size () > s_params_scope) params_scope.pop ();
      while (deferred.size () > s_deferred) deferred.pop ();
      while (angle_stack.size () > s_angle) angle_stack.pop ();
      angle_split = false;
      func_depth = s_func;
      param_depth = s_param;
      tpl_depth = s_tpl;
      extern_lang_depth = s_extern_lang;
      extern_cpp_depth = s_extern_cpp;
      extern_c_depth = s_extern_c;
      lib_decl_depth = s_lib;
      pending_template = s_pending;
      tpl_extern = s_tpl_extern;
      tpl_extern_pending = s_tpl_extern_pending;
      parameter_item = s_parameter_item;
      tpl_spec_decl = nullptr;
      class_qualifier = nullptr;
      cond_open = 0;
      nested_app_unit = 0;

      string file_name = recallFileName (s_file);
      if (lib)
      {
         cmm_lib_skipped ++;
         if (! lib_skip_files.contains (file_name))
         {
            lib_skip_files.store (file_name, 0);
            lib_skip_file_names.add (file_name);
         }
         lib_skip_files.store (file_name, lib_skip_files.get (file_name) + 1);
      }
      else cmm_src_skipped ++;
      if (cmm_app_on && lib) cmm_app_skipped (s_file, s_line, s_col);
      if (getenv ("CMM_LIB_VERBOSE") != nullptr || ! lib)
         err_putln (file_name + ":" + IntToStr (s_line) + ":" + IntToStr (s_col) + (rule == 2 ? ": skipped statement: " : ": skipped declaration: ") +
                    last_error_msg + " (" + last_error_file_name + ":" + IntToStr (last_error_line) + ":" +
                    IntToStr (last_error_column) + ")");

      mark_level = s_mark;
      rewind (start);
      lib_skip_declaration ();

      CmmEmptyStat * empty = new CmmEmptyStat;
      empty->kind = emptyStat;
      empty->src_file = s_file;
      empty->src_line = s_line;
      empty->src_col = s_col;
      stack_push (empty);   // the caller pops the result (generated parser)
      result = empty;
   }
   if (rule != 2) lib_skip_strays (member);
   if (app_unit_now != 0) cmm_app_unit_end (app_unit_now, this, result, cmm_lib_skipped - app_skips);
   return result;
}

/* the declaration that is read is the declaration of friend ... in a class (objects made by
   the parser: ... class, friend, declaration) */
bool CmmCompiler::lib_in_friend ()
{
   for (int k = stack.size () - 1; k >= 0 && k >= stack.size () - 6; k --)
   {
      CmmBasic * b = stack.get (k);
      if (b == nullptr) continue;
      if (b->kind == friendDecl) return true;
      if (b->kind == classDecl) return false;
   }
   return false;
}

/* --lib-headers (the source of a library is compiled): a static inline function and a function
   template of a header at namespace level have no symbol in any object - their bodies are
   read and they are compiled where they are used; also the text of a template instance */
bool CmmCompiler::lib_keep_body (CmmSimpleDecl * decl)
{
   if (cmm_lib_main == "" || ! isSymbol (LBRACE)) return false;
   if (! (decl->is_function || is_func_decl (decl))) return false;
   bool keep = false;
   // a method of an instance of a class template of a header whose bodies are read on demand
   // (the text of the instance has the bodies of the pattern): skipped here, its place is kept
   if (tpl_root != nullptr && (class_stack.size () > 0 || decl->item_origin != nullptr) && cmm_lib_lazy_file (getTokenFileInx ()))
      return false;
   if (tpl_root != nullptr) keep = true;   // instance of a function template (nested parser)
   else if (class_stack.size () == 0 && get_class () == nullptr && decl->item_origin == nullptr)
   {
      keep = is_static_decl (decl) || pending_template != nullptr;
      // a function template with new (p) T (x) or p->~T () in its body (v_construct and v_clear
      // of qvariant_p.h): with a scalar T (int) they cannot be read - the tokens of the body are
      // kept for the texts of the instances (dump.cc scalar_forms), as for a method of a class
      // template (lib_tpl_body_wanted)
      lib_raw_free_template = false;
      if (pending_template != nullptr && cmm_lib_lazy_file (getTokenFileInx ()) && lib_body_raw_forms ())
      {
         lib_raw_free_template = true;
         return false;
      }
   }
   // friend function defined in a class (friend inline bool operator!= (const QString & s1, const
   // QString & s2) { return ! (s1 == s2); } of Qt 5): a function of the namespace without a symbol
   else if (class_stack.size () > 0 && pending_template == nullptr && decl->item_origin == nullptr && lib_in_friend ())
      keep = true;
   // method template of a class that is not a template (template <typename T> T value () const
   // of QVariant): no symbol either - an instance is compiled for a call (v.value <QColor> ())
   else if (pending_template != nullptr && class_stack.size () > 0 && class_stack.last () != nullptr &&
            class_stack.last ()->template_decl == nullptr && decl->item_origin == nullptr)
      keep = true;
   if (! keep) return false;
   cmm_lib_kept.store (decl, true);
   if (tpl_root != nullptr)
   {
      if (lib_optional_depth > 0) lib_optional_list.add (decl);   // asked for by a declaration of a header
      else cmm_lib_instances.store (decl, true);                   // asked for by code: always needed
   }
   if (! lib_kept_names.contains (decl->item_name))
   {
      lib_kept_names.store (decl->item_name, true);
      cmm_lib_kept_order.add (decl->item_name);
   }
   return true;
}

/* the body at the current token { has a form that only the texts of instances can express:
   new (place) T ..., p->~T (), p.~T () (the tokens are only looked at) */
bool CmmCompiler::lib_body_raw_forms ()
{
   if (! isSymbol (LBRACE)) return false;
   InputItem * pos = mark ();
   bool found = false;
   int depth = 0;
   int prev = 0;   // 1 = new, 2 = -> or .
   while (tokenKind != eofToken && ! found)
   {
      if (isSymbol (LBRACE)) depth ++;
      else if (isSymbol (RBRACE)) depth --;
      if (prev == 1 && isSymbol (LPAREN)) found = true;
      if (prev == 2 && isSymbol (BIT_NOT)) found = true;
      prev = 0;
      if (tokenTxt == "new" && ! isSymbol (IDENT) && tokenKind != separatorToken) prev = 1;
      else if (isSymbol (ARROW) || isSymbol (DOT)) prev = 2;
      checkSymbol (symbol);
      if (depth == 0) break;
   }
   rewind (pos);
   return found;
}

/* body of a function in a library header: skipped, never read */
bool CmmCompiler::lib_body_skipped (CmmSimpleDecl * decl)
{
   return lib_skipped_bodies.contains (decl) && lib_skipped_bodies.get (decl);
}

/* telo se odlozi: ve tride (ne v tele funkce), funkce nebo konstruktor s telem */
bool CmmCompiler::defer_body (CmmSimpleDecl * decl)
{
   if (defer_on < 0) defer_on = getenv ("CMM_NO_DEFER") == nullptr ? 1 : 0;
   if (defer_on == 0 || func_depth > 0 || class_stack.size () == 0) return false;
   if (deferred_pending.contains (decl) && ! deferred_pending.get (decl)) return false;   // parse_deferred: telo se prave cte
   // library header: the kept body of a method template (lib_keep_body) is read at its place
   if (lib_decl_depth > 0 && cmm_lib_kept.contains (decl)) return false;
   if (! (decl->is_function || constructor_node (decl))) return false;
   if (! isSymbol (LBRACE) && ! (isSymbol (COLON) && decl->toConstructorDecl () != nullptr)) return false;
   return true;
}

/* int a = b + 1; nestaticke polozky ve tride: hodnota se odlozi (vidi celou tridu jako
   v C++); staticke hodnoty (static const int N = 5;) ne - pouzivaji je dalsi deklarace */
void CmmCompiler::on_initializer (CmmSimpleDecl * decl)
{
   if (defer_on < 0) defer_on = getenv ("CMM_NO_DEFER") == nullptr ? 1 : 0;
   if (defer_on == 0 || func_depth > 0 || param_depth > 0 || class_stack.size () == 0) return;
   if (! isSymbol (ASSIGN) || decl->is_function || is_func_decl (decl) || is_static_decl (decl)) return;
   // a header whose inline functions cmm compiles (a header of the program, of Qt), a class that
   // is not a template: the value is read after the class as in a source (lib_member_value) -
   // the constructors of the class compiled here store it (CmmSimpleDecl * last = nullptr; in
   // comp.h was never stored by CmmCompiler::CmmCompiler compiled by cmm)
   bool lib_value = lib_decl_depth > 0 && tpl_root == nullptr && pending_template == nullptr &&                     cmm_lib_lazy_file (getTokenFileInx ()) && getenv ("CMM_NO_LIB_VALUES") == nullptr;
   for (int k = 0; k < class_stack.size () && lib_value; k ++)
      if (class_stack.get (k) == nullptr || class_stack.get (k)->template_decl != nullptr) lib_value = false;
   if (lib_decl_depth > 0 && ! lib_value)
   {
      // library header: the value of a member is skipped and never read
      int lib_depth = 0;
      bool lib_first = true;
      while (tokenKind != eofToken)
      {
         if (! lib_first && lib_depth == 0 && ! cmm_lib_special.contains (decl))
         {
            // f () = delete;  f () = default;  virtual f () = 0;
            if (isSymbol (KEYWORD_delete)) cmm_lib_special.store (decl, 1);
            else if (isSymbol (KEYWORD_default)) cmm_lib_special.store (decl, 2);
            else if (tokenTxt == "0") cmm_lib_special.store (decl, 3);
            else cmm_lib_special.store (decl, 0);
         }
         lib_first = false;
         if (lib_depth == 0 && (isSymbol (COMMA) || isSymbol (SEMICOLON))) break;
         if (isSymbol (LPAREN) || isSymbol (LBRACE) || isSymbol (LBRACKET)) lib_depth ++;
         else if (isSymbol (RPAREN) || isSymbol (RBRACE) || isSymbol (RBRACKET)) lib_depth --;
         checkSymbol (symbol);
      }
      return;
   }
   CmmDeferredBody * d = new CmmDeferredBody;
   d->decl = decl;
   d->init = true;
   for (int k = 0; k < class_stack.size (); k ++) d->chain.add (class_stack.get (k));
   d->pos = mark ();
   deferred.add (d);
   deferred_init.store (decl, true);
   // = hodnota az po , nebo ; v hloubce 0 (Pair <int, int> (1, 2) by se rozdelilo - neumime)
   int depth = 0;
   while (tokenKind != eofToken)
   {
      if (depth == 0 && (isSymbol (COMMA) || isSymbol (SEMICOLON))) break;
      if (isSymbol (LPAREN) || isSymbol (LBRACE) || isSymbol (LBRACKET)) depth ++;
      else if (isSymbol (RPAREN) || isSymbol (RBRACE) || isSymbol (RBRACKET)) depth --;
      checkSymbol (symbol);
   }
}

bool CmmCompiler::is_deferred_init (CmmSimpleDecl * decl)
{
   return deferred_init.contains (decl) && deferred_init.get (decl);
}

bool CmmCompiler::is_deferred_body (CmmSimpleDecl * decl)
{
   return deferred_pending.contains (decl) && deferred_pending.get (decl);
}

/* preskoci : seznam konstruktoru a { telo } - aktualni token je pak prvni za telem */
void CmmCompiler::skip_body ()
{
   if (isSymbol (COLON))
   {
      // : a (x), b {y}, Base <T> (z) { telo } - { telo } je { v hloubce 0 za ) nebo }
      int depth = 0;
      bool after_close = false;
      checkSymbol (COLON);
      while (tokenKind != eofToken)
      {
         if (depth == 0 && isSymbol (LBRACE) && after_close) break;
         if (isSymbol (LPAREN) || isSymbol (LBRACE) || isSymbol (LBRACKET)) depth ++;
         else if (isSymbol (RPAREN) || isSymbol (RBRACE) || isSymbol (RBRACKET)) depth --;
         after_close = depth == 0 && (isSymbol (RPAREN) || isSymbol (RBRACE));
         checkSymbol (symbol);
      }
   }
   int depth = 0;
   while (tokenKind != eofToken)
   {
      if (isSymbol (LBRACE)) depth ++;
      else if (isSymbol (RBRACE)) depth --;
      checkSymbol (symbol);
      if (depth == 0) break;
   }
}

/* the value of a member of a class of a header (on_initializer), the current token is = :
   read as in a source, but a value cmm cannot read is left out without a message */
void CmmCompiler::lib_member_value (CmmDeferredBody * d)
{
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   int s_display = display.size ();
   int s_class = class_stack.size ();
   int s_func = func_depth;
   int s_param = param_depth;
   int s_stack = stack.size ();
   int s_params_scope = params_scope.size ();
   int s_angle = angle_stack.size ();
   int s_names = root->lazy_names.size ();
   int s_mark = mark_level;
   jmp_buf s_jump;
   memcpy (s_jump, error_jump, sizeof (jmp_buf));
   int s_optional_2 = lib_optional_depth;
   bool s_ready = error_jump_ready;
   disable_error_messages ();
   noMessages ++;
   error_jump_ready = true;
   bool ok = false;
   if (setjmp (error_jump) == 0)
   {
      d->decl->init = parse_initializer ();
      ok = true;
   }
   memcpy (error_jump, s_jump, sizeof (jmp_buf));
   lib_optional_depth = s_optional_2;
   error_jump_ready = s_ready;
   noMessages --;
   enable_error_messages ();
   if (! ok)
   {
      while (display.size () > s_display) display.pop ();
      while (class_stack.size () > s_class) class_stack.pop ();
      while (stack.size () > s_stack) stack.pop ();
      while (params_scope.size () > s_params_scope) params_scope.pop ();
      while (angle_stack.size () > s_angle) angle_stack.pop ();
      while (root->lazy_names.size () > s_names) root->lazy_names.pop ();
      angle_split = false;
      func_depth = s_func;
      param_depth = s_param;
      class_qualifier = nullptr;
      cond_open = 0;
      mark_level = s_mark;
      d->decl->init = nullptr;
      if (getenv ("CMM_LIB_VERBOSE") != nullptr)
         err_putln ("value of the member " + d->decl->item_name + " of a header not read: " + last_error_msg + " (" + last_error_file_name + ":" +
                    IntToStr (last_error_line) + ":" + IntToStr (last_error_column) + ")");
   }
}

/* odlozena tela: navrat na poznamenanou pozici, parsovani v rozsazich tridy a funkce,
   nakonec zpet na } nejvnejsi tridy */
static bool tpl_always_body (CmmSimpleDecl * d);

void CmmCompiler::parse_deferred ()
{
   InputItem * after = mark ();
   for (int i = 0; i < deferred.size (); i ++)
   {
      CmmDeferredBody * d = deferred.get (i);
      for (int k = 1; k < d->chain.size (); k ++) openScope (d->chain.get (k));
      rewind (d->pos);
      if (d->init)
      {
         deferred_init.store (d->decl, false);
         if (cmm_lib_file (d->decl->src_file)) lib_member_value (d);
         else d->decl->init = parse_initializer ();
         d->decl->a_deferred_init = false;
         for (int k = 1; k < d->chain.size (); k ++) closeScope ();
         continue;
      }
      if (lazy_bodies && ! tpl_always_body (d->decl) && d->decl->template_decl == nullptr)   // vzor sablony metody: telo potrebuje instance
      {
         // telo metody instance sablony az na pozadani (tpl_parse_lazy)
         CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
         d->owner = this;
         d->app_unit = tpl_root != nullptr ? app_unit : cmm_app_cur_unit;   // cmm --dcl
         d->inst = d->chain.size () > 0 ? d->chain.get (0) : nullptr;
         root->lazy_of.store (d->decl, d);
         for (int k = 1; k < d->chain.size (); k ++) closeScope ();
         continue;
      }
      deferred_pending.store (d->decl, false);
      on_open_function (d->decl);
      if (CmmConstructorDecl * c = d->decl->toConstructorDecl ())
         if (isSymbol (COLON))
         {
            checkSymbol (COLON);
            c->ctor_init = parse_ctor_initializer ();
         }
      d->decl->body = parse_compound_stat ();
      d->decl->a_deferred = false;   // telo je zpet (product, vypisy)
      on_close_function (d->decl);
      for (int k = 1; k < d->chain.size (); k ++) closeScope ();
   }
   deferred.clear ();
   rewind (after);
}

/* __cm_auto & cm_rN = s; (range_lower, cmm-classes.cc): typ deklarace je trida hodnoty s, ktera
   ma size () a operator [] (drive ji urcilo pomocne parsovani celeho programu) */
static void error_at_place (string msg, string file_name, int line, int column);

void CmmCompiler::range_auto_type (CmmSimpleDecl * d)
{
   CmmSimpleName * tn = d->type_spec != nullptr ? d->type_spec->toSimpleName () : nullptr;
   // (const __cm_auto x = value;)
   if (tn == nullptr && d->type_spec != nullptr)
      if (CmmConstSpecifier * cs = d->type_spec->toConstSpecifier ())
         if (cs->type_spec != nullptr) tn = cs->type_spec->toSimpleName ();
   if (tn == nullptr || tn->id != "__cm_auto") return;
   CmmExpr * value = nullptr;
   if (d->init != nullptr && d->init->value != nullptr)
      if (CmmInitSimple * is = d->init->value->toInitSimple ()) value = is->inner_expr;
   CmmClass * cls = value != nullptr ? complete_class (class_of_type (value->item_type)) : nullptr;
   if (cls != nullptr && is_pointer_type (value->item_type)) cls = nullptr;
   // --lib-headers (foreach of Qt): a container of the library - QList <T>, QVector <T>, QStringList
   if (cmm_lib_main != "" && value != nullptr)
   {
      CmmType * vt = value->item_type;
      for (int guard = 0; vt != nullptr && guard < 10; guard ++)
      {
         if (CmmReferenceDeclarator * r = vt->toReferenceDeclarator ()) vt = r->type_from;
         else if (CmmConstSpecifier * c = vt->toConstSpecifier ()) vt = c->type_spec;
         else if (CmmDeclSpec * ds = vt->toDeclSpec ()) vt = ds->type_spec;
         else if (CmmTypedef * td = vt->toTypedef ()) vt = td->item_type;
         else break;
      }
      // x = obj.begin (): the declared result of the method - of the const one, when there are
      // both (the object of foreach is const): a nested class (QList <T>::const_iterator) or a
      // typedef (QVector <T>::const_iterator is const T *)
      if (CmmCallExpr * vc = value->toCallExpr ())
         if (CmmAccessExpr * va = vc->left != nullptr ? vc->left->toAccessExpr () : nullptr)
            if (va->kind == fieldExpr && va->left != nullptr && va->field_name != nullptr)
            {
               CmmClass * oc = complete_class (class_of_type (va->left->item_type));
               string fname = get_simple_name (va->field_name);
               CmmSimpleDecl * chosen = nullptr;
               for (int guard = 0; oc != nullptr && oc->members != nullptr && chosen == nullptr && guard < 20; guard ++)
               {
                  for (CmmItem * item = oc->members->first; item != nullptr; item = item->next)
                     if (CmmSimpleDecl * m = item->toSimpleDecl ())
                        if (m->is_function && m->item_name == fname)
                        {
                           bool is_const = false;
                           for (CmmDeclarator * dc = m->declarator; dc != nullptr; dc = dc->inner_declarator)
                              if (CmmFunctionDeclarator * fd = dc->toFunctionDeclarator ()) { is_const = fd->a_const; break; }
                           if (chosen == nullptr || is_const) chosen = m;
                        }
                  if (chosen == nullptr) oc = complete_class (base_class (oc));
               }
               if (chosen != nullptr && chosen->declarator != nullptr && chosen->declarator->toFunctionDeclarator () != nullptr)
               {
                  CmmItem * rs = chosen->type_spec;
                  for (int guard = 0; rs != nullptr && guard < 10; guard ++)
                  {
                     if (CmmDeclSpec * ds = rs->toDeclSpec ()) rs = ds->type_spec;
                     else break;
                  }
                  CmmName * rn = rs != nullptr && rs->toExpr () != nullptr ? rs->toExpr ()->toName () : nullptr;
                  if (rn != nullptr && rn->toTemplateName () == nullptr && rn->item_decl != nullptr &&
                      (rn->item_decl->toClass () != nullptr || rn->item_decl->toTypedef () != nullptr))
                  {
                     tn->id = get_simple_name (rn);
                     tn->item_decl = rn->item_decl;
                     tn->item_type = rn->item_type != nullptr ? rn->item_type : (CmmType *) rn->item_decl;
                     return;
                  }
               }
            }
      CmmClass * lc = nullptr;
      if (vt != nullptr && vt->toClass () != nullptr) lc = complete_class (vt->toClass ());
      else if (vt != nullptr && vt->toName () != nullptr) lc = complete_class (convClass (vt->toName ()->item_decl));
      if (lc != nullptr && lc->template_decl == nullptr && lc->members != nullptr && cmm_lib_file (lc->src_file))
      {
         tn->id = lc->item_name;
         tn->item_decl = lc;
         tn->item_type = lc;
         return;
      }
      if (value->item_type == nullptr || lc == nullptr)
      {
         error_at_place ("foreach: the type of the container is not known",
                         recallFileName (d->src_file), d->src_line, d->src_col);
         return;
      }
   }
   if (cls == nullptr || ! range_class_ok (cls))
   {
      error_at_place ("Range for is supported only for a variable of type Sequence",
                      recallFileName (d->src_file), d->src_line, d->src_col);
      return;
   }
   tn->id = cls->item_name;
   tn->item_decl = cls;
   tn->item_type = cls;
}

/* metoda instance, ktera se generuje vzdy (konstruktor, destruktor, virtualni, operator - jako
   TplUsed::always, cmm-classes.cc) */
static bool tpl_always_body (CmmSimpleDecl * d)
{
   if (d->is_constructor || d->is_destructor || is_ctor_decl (d) || is_dtor_decl (d)) return true;
   if (d->toConstructorDecl () != nullptr) return true;
   if (d->virtual_method || d->is_virtual || d->item_name == "") return true;
   return d->item_name.substr (0, 8) == "operator";
}

/* telo metody instance (parser owner, jeho tokeny) - jako parse_deferred */
void CmmCompiler::parse_lazy_body (CmmDeferredBody * d)
{
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   CmmClass * save_before = root->lazy_before;
   root->lazy_before = d->inst;
   InputItem * after = mark ();
   for (int k = 0; k < d->chain.size (); k ++) openScope (d->chain.get (k));
   rewind (d->pos);
   deferred_pending.store (d->decl, false);
   on_open_function (d->decl);
   if (CmmConstructorDecl * c = d->decl->toConstructorDecl ())
      if (isSymbol (COLON))
      {
         checkSymbol (COLON);
         c->ctor_init = parse_ctor_initializer ();
      }
   d->decl->body = parse_compound_stat ();
   d->decl->a_deferred = false;
   on_close_function (d->decl);
   for (int k = 0; k < d->chain.size (); k ++) closeScope ();
   rewind (after);
   root->lazy_before = save_before;
}

/* ---- --lib-headers: bodies of inline functions of the headers of the program, on demand ----

   A header of the program (cmm_lib_own_file) is a library header: the bodies of its functions
   are skipped. But no other compiler makes their code, so the place of a body is kept
   (lib_lazy_record) and after the unit is read the bodies that its code uses are read
   (lib_lazy_run): a function or method named by the main file or by a body read this way,
   with its overloads; of a class named there the constructors, the destructor and the virtual
   methods (they are called without a name), also of its bases and of the classes of its members.
   A body that cannot be read stays skipped. The generator compiles the functions that are
   called as weak symbols (instr-asm-cpp.inc, lib_lazy_request). */

class LibBodyItems : public TreeIfc
{
public:
   Sequence <CmmBasic *> nodes;
   void add (string name, CmmBasic * value) override
   {
      if (value != nullptr) nodes.add (value);
   }
};

/* a body read on demand can be compiled only when the members it names are known (a method that
   a replacement header of cmm does not declare: target.insert (...) of std::vector) */
static string lib_body_unknown = "";   // the name lib_body_resolved did not find

/* p->name where p is a pointer to a class that has a member of the name (or one of its bases):
   the parser did not find it (selectionModel->isRowSelected (...) with a QPointer converted to
   the pointer), the generator chooses the method */
static bool lib_member_of_pointer (CmmExpr * p, string name)
{
   if (p == nullptr || p->item_type == nullptr || ! is_pointer_type (p->item_type)) return false;
   CmmClass * cls = complete_class (class_of_ptr (p->item_type));
   for (int guard = 0; cls != nullptr && guard < 20; guard ++)
   {
      if (cls->members != nullptr)
         for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
            if (CmmSimpleDecl * d = item->toSimpleDecl ())
               if (d->item_name == name) return true;
      cls = complete_class (base_class (cls));
   }
   return false;
}

static bool lib_body_resolved (CmmBasic * b, int depth)
{
   if (b == nullptr) return true;
   if (depth > 500) return false;
   if (CmmAccessExpr * a = b->toAccessExpr ())
   {
      CmmDecl * d = a->field_name != nullptr ? a->field_name->item_decl : nullptr;
      if (d == nullptr) d = a->item_decl;
      if (d == nullptr && a->field_name != nullptr &&
          (get_simple_name (a->field_name) == "__cm_destroy" || get_simple_name (a->field_name) == "__cm_construct"))
      {
         // p->~T (), new (p) T (x) (dump.cc): the object and the arguments, not the name
         if (! lib_body_resolved (a->left, depth + 1)) return false;
         return true;
      }
      // selectionModel->isRowSelected (row, root) with a QPointer <QItemSelectionModel>: the
      // operator -> of the object, the method of the library class is chosen by the generator
      bool arrow_object = d == nullptr && a->kind == ptrFieldExpr && a->left != nullptr && a->field_name != nullptr &&
                          (cpp_has_arrow_op (a->left) || lib_member_of_pointer (a->left, get_simple_name (a->field_name)));
      // flags.testFlag (f) of QFlags <E>: an integer for cmm, the generator makes the test
      if (d == nullptr && a->kind == fieldExpr && a->field_name != nullptr && get_simple_name (a->field_name) == "testFlag" &&
          a->left != nullptr)
         return lib_body_resolved (a->left, depth + 1);
      if (d == nullptr && ! arrow_object)
      {
         lib_body_unknown = "member " + (a->field_name != nullptr ? get_simple_name (a->field_name) : string ("?")) +
                            ", line " + IntToStr (a->src_line);
         return false;
      }
   }
   // for (const T & e : other) is rewritten only in the text of the source (range_lower)
   if (CmmForStat * fs = b->toForStat ())
      if (fs->iter_expr != nullptr) { lib_body_unknown = "a range for"; return false; }
   if (CmmCallExpr * c = b->toCallExpr ())
      if (c->left != nullptr && c->left->kind == simpleName && c->left->item_decl == nullptr &&
          get_simple_name (c->left) != "alignof" &&   // (a number: the generator)
          get_simple_name (c->left) != "__alignof__" &&   // (Q_ALIGNOF of Qt 4)
          get_simple_name (c->left) != "__builtin_expect" &&   // (Q_LIKELY (x): the value of x)
          get_simple_name (c->left) != "__builtin_ctz" && get_simple_name (c->left) != "__builtin_ctzll")   // (the generator)
      {
         lib_body_unknown = "function " + get_simple_name (c->left);
         return false;
      }
   LibBodyItems sub;
   b->subitems (& sub);
   for (int i = 0; i < sub.nodes.size (); i++)
      if (CmmItemSect * sect = sub.nodes [i]->toItemSect ())
      {
         for (CmmItem * s = sect->first; s != nullptr; s = s->next)
            if (! lib_body_resolved (s, depth + 1)) return false;
      }
      else if (! lib_body_resolved (sub.nodes [i], depth + 1)) return false;
   return true;
}

/* Methods of class templates of the headers. The pattern of a template keeps the tokens of the
   bodies of its methods (defined in the class or outside of it); the text of an instance gets
   them with the arguments in place of the parameters (dump.cc TplPrinter). The parser of the
   instance skips the bodies as any body of a header and keeps their places - they are read on
   demand as the bodies of the other inline functions (lib_lazy_run). */
Dictionary <CmmSimpleDecl *, Sequence <string> *> cmm_lib_tpl_bodies;
Dictionary <CmmSimpleDecl *, bool> cmm_lib_tpl_raw_free;   // function template of a header whose body is kept as tokens
Dictionary <CmmSimpleDecl *, bool> cmm_lib_lazy_read;
Sequence <CmmClass *> cmm_lib_inst_classes;

void cmm_lib_drop_body (CmmSimpleDecl * d)
{
   d->body = nullptr;
   if (getenv ("CMM_LIB_VERBOSE") != nullptr)
      err_putln ("body of " + d->item_name + " of a header dropped: " + last_error_msg + " (" + last_error_file_name + ":" +
                 IntToStr (last_error_line) + ":" + IntToStr (last_error_column) + ")");
}

bool CmmCompiler::lib_tpl_body_wanted (CmmSimpleDecl * decl)
{
   if (tpl_root != nullptr || ! cmm_lib_lazy_file (getTokenFileInx ())) return false;
   if (getenv ("CMM_NO_TPL_BODIES") != nullptr) return false;
   if (lib_raw_free_template) { lib_raw_free_template = false; return true; }   // (lib_keep_body)
   // a method of a class template defined outside: template <class T> void QList <T>::append (...) { }
   if (decl->item_origin != nullptr)
   {
      CmmClass * oc = decl->item_origin->toClass ();
      return pending_template != nullptr && oc != nullptr && oc->template_decl != nullptr;
   }
   // a constructor or destructor of a class template defined outside (the parser does not join it
   // to its class): template <class T> QList <T>::~QList () { ... }
   if (pending_template != nullptr && class_stack.size () == 0 && decl->toConstructorDecl () != nullptr)
      return tpl_member_class (decl) != nullptr;
   // in the class template (not a method template: template <class U> void f (U x) { })
   if (pending_template != nullptr || class_stack.size () == 0) return false;
   for (int k = 0; k < class_stack.size (); k ++)
      if (class_stack.get (k) != nullptr && class_stack.get (k)->template_decl != nullptr) return true;
   return false;
}

void CmmCompiler::lib_lazy_record (CmmSimpleDecl * decl)
{
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   if (! cmm_lib_lazy_file (getTokenFileInx ())) return;
   if (pending_template != nullptr || decl->template_decl != nullptr) return;
   // inline C::C (int x) : a (x) { } and C::~C () { } outside of the class in a header: the parser
   // reads a constructor, but does not join it to its class (in a source the pass over its text does)
   if (decl->item_origin == nullptr && class_stack.size () == 0 && decl->toConstructorDecl () != nullptr && decl->type_spec != nullptr)
   {
      CmmExpr * tn = decl->type_spec->toExpr ();
      for (int guard = 0; guard < 5 && tn != nullptr && tn->toDeclSpec () != nullptr; guard ++)
         tn = tn->toDeclSpec ()->type_spec != nullptr ? tn->toDeclSpec ()->type_spec->toExpr () : nullptr;
      CmmCompoundName * cn = tn != nullptr ? tn->toCompoundName () : nullptr;
      CmmClass * oc = cn != nullptr && cn->left != nullptr ? convClass (cn->left->item_decl) : nullptr;
      if (oc == nullptr || oc->template_decl != nullptr || oc->members == nullptr) return;
      decl->item_origin = oc;
      decl->method_implementation = true;
      decl->outer_class = oc;
      oc->implementation_list.add (decl);
   }
   // (inline T C::f () { ... } outside of its class - the usual form in Qt: a class that is not a template)
   if (decl->item_origin != nullptr)
   {
      CmmClass * oc = decl->item_origin->toClass ();
      if (oc == nullptr || oc->template_decl != nullptr) return;
   }
   if (! (decl->is_function || is_func_decl (decl) || decl->toConstructorDecl () != nullptr || constructor_node (decl) ||
          is_ctor_decl (decl) || is_dtor_decl (decl))) return;
   for (int k = 0; k < class_stack.size (); k ++)
      if (class_stack.get (k) == nullptr || class_stack.get (k)->template_decl != nullptr) return;
   for (int k = 1; k < display.size (); k ++)
      if (CmmClass * c = display.get (k)->toClass ())
         if (c->template_decl != nullptr) return;
   CmmDeferredBody * d = new CmmDeferredBody;
   d->decl = decl;
   d->init = false;
   d->owner = this;
   d->app_unit = tpl_root != nullptr ? app_unit : cmm_app_cur_unit;   // cmm --dcl
   d->inst = nullptr;
   for (int k = 1; k < display.size (); k ++) d->scopes.add (display.get (k));
   d->pos = mark ();
   skipRewind ();   // (only the place; the tokens stay in the queue)
   root->lib_lazy_of.store (decl, d);
}

void CmmCompiler::lib_lazy_parse (CmmSimpleDecl * decl)
{
   if (decl == nullptr || ! lib_lazy_of.contains (decl)) return;
   CmmDeferredBody * d = lib_lazy_of.get (decl);
   if (d == nullptr) return;
   lib_lazy_of.store (decl, nullptr);
   d->owner->lib_lazy_body (d);   // (the parser with the tokens: this one, or the parser of an instance of a template)
}

void CmmCompiler::lib_lazy_body (CmmDeferredBody * d)
{
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   CmmSimpleDecl * decl = d->decl;
   if (cmm_app_track && d->app_unit != 0) cmm_app_use (d->app_unit);   // cmm --dcl: the body is used

   int s_display = display.size ();
   int s_class = class_stack.size ();
   int s_func = func_depth;
   int s_param = param_depth;
   int s_stack = stack.size ();
   int s_params_scope = params_scope.size ();
   int s_deferred = deferred.size ();
   int s_angle = angle_stack.size ();
   int s_names = root->lazy_names.size ();
   InputItem * after = mark ();
   int s_mark = mark_level;
   jmp_buf s_jump;
   memcpy (s_jump, error_jump, sizeof (jmp_buf));
   int s_optional_3 = lib_optional_depth;
   int s_reading = lib_lazy_reading;
   bool s_ready = error_jump_ready;
   disable_error_messages ();
   noMessages ++;
   error_jump_ready = true;
   bool ok = false;
   // (instances of function templates the body asks for are compiled only when its code is)
   int s_optional = lib_optional_depth;
   int ostart = lib_optional_begin ();
   if (setjmp (error_jump) == 0)
   {
      for (int k = 0; k < d->scopes.size (); k ++) openScope (d->scopes.get (k));
      mark_level ++;
      rewind (d->pos);
      deferred_pending.store (decl, false);
      lib_skipped_bodies.store (decl, false);
      on_open_function (decl);
      CmmCtorInitializer * init = nullptr;
      if (CmmConstructorDecl * c = decl->toConstructorDecl ())
         if (isSymbol (COLON))
         {
            checkSymbol (COLON);
            init = parse_ctor_initializer ();
         }
      lib_lazy_reading ++;
      CmmCompoundStat * body = parse_compound_stat ();
      lib_lazy_reading --;
      on_close_function (decl);
      if (! lib_body_resolved (body, 0)) error ("a name without a declaration in the body: " + lib_body_unknown);
      if (CmmConstructorDecl * c = decl->toConstructorDecl ()) c->ctor_init = init;
      decl->body = body;
      decl->a_deferred = false;
      ok = true;
      cmm_lib_lazy_read.store (decl, true);
      if ((decl->item_context == nullptr || decl->item_context->toClass () == nullptr) && decl->item_origin == nullptr &&
          ! is_ctor_decl (decl) && ! is_dtor_decl (decl))
         cmm_lib_lazy_functions.add (decl);   // a function of a namespace (not a member defined outside of its class)
   }
   memcpy (error_jump, s_jump, sizeof (jmp_buf));
   lib_lazy_reading = s_reading;   // (also after an error in the body)
   lib_optional_depth = s_optional_3;
   error_jump_ready = s_ready;
   noMessages --;
   enable_error_messages ();
   lib_optional_depth = s_optional + 1;
   lib_optional_end (ostart);
   while (display.size () > s_display) display.pop ();
   if (! ok)
   {
      // the body cannot be read: the function stays a declaration (its code must come from g++)
      while (class_stack.size () > s_class) class_stack.pop ();
      while (stack.size () > s_stack) stack.pop ();
      while (params_scope.size () > s_params_scope) params_scope.pop ();
      while (deferred.size () > s_deferred) deferred.pop ();
      while (angle_stack.size () > s_angle) angle_stack.pop ();
      while (root->lazy_names.size () > s_names) root->lazy_names.pop ();
      angle_split = false;
      func_depth = s_func;
      param_depth = s_param;
      class_qualifier = nullptr;
      cond_open = 0;
      decl->body = nullptr;
      if (getenv ("CMM_LIB_VERBOSE") != nullptr)
         err_putln ("body of " + decl->item_name + " of a header not read: " + last_error_msg + " (" + last_error_file_name + ":" +
                    IntToStr (last_error_line) + ":" + IntToStr (last_error_column) + ")");
   }
   mark_level = s_mark;
   rewind (after);
}

/* the declaration of an operator (its name is not a simple name) */
bool CmmCompiler::lib_is_operator (CmmSimpleDecl * d)
{
   if (d == nullptr) return false;
   if (d->item_name.substr (0, 8) == "operator") return true;
   CmmName * name = d->declarator != nullptr ? get_declarator_name (d->declarator) : nullptr;
   if (name != nullptr)
      if (CmmCompoundName * cn = name->toCompoundName ()) name = cn->right;
   return name != nullptr && name->kind == specialName;
}

/* constructors, destructor and virtual methods of a class, of its bases and of its members */
/* a method of a class of a header that overrides a virtual method of a base without the word
   virtual (Tree * getClasses () override { return classes; } of qview/view.h): by its name - the
   virtual table of the class names it, its code is needed with the table */
static bool lib_overrides_virtual (CmmClass * cls, CmmSimpleDecl * m, int depth)
{
   if (cls == nullptr || cls->base_list == nullptr || depth > 20) return false;
   for (CmmBaseItem * b = cls->base_list->first; b != nullptr; b = b->next)
   {
      CmmClass * bc = b->from_cls != nullptr ? convClass (b->from_cls->item_decl) : nullptr;
      if (bc == nullptr || bc->members == nullptr) continue;
      for (CmmItem * item = bc->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * f = item->toSimpleDecl ())
            if (f->item_name == m->item_name && (f->is_virtual || f->virtual_method)) return true;
      if (lib_overrides_virtual (bc, m, depth + 1)) return true;
   }
   return false;
}

void CmmCompiler::lib_lazy_class (CmmClass * cls, int depth)
{
   cls = complete_class (cls);
   if (cls == nullptr || cls->members == nullptr || depth > 30 || lib_lazy_classes.contains (cls)) return;
   lib_lazy_classes.store (cls, true);
   if (! cmm_lib_lazy_file (cls->src_file)) return;
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * m = item->toSimpleDecl ())
      {
         // (operators: list [i], * it, ++ it, a conversion have no name to find them by and are
         // not all selected by the parser)
         if (lib_lazy_of.contains (m) && (is_ctor_decl (m) || is_dtor_decl (m) || m->is_virtual || m->virtual_method ||
                                          lib_is_operator (m) || lib_overrides_virtual (cls, m, 0)))
            lib_lazy_parse (m);
         else if (is_field (m))
            if (CmmClass * fc = class_of_type (m->item_type)) lib_lazy_class (fc, depth + 1);
      }
   // the same defined outside of the class in the header
   for (int k = 0; k < cls->implementation_list.size (); k ++)
   {
      CmmSimpleDecl * defn = cls->implementation_list.get (k);
      if (! lib_lazy_of.contains (defn)) continue;
      bool wanted = is_ctor_decl (defn) || is_dtor_decl (defn) || constructor_node (defn) || lib_is_operator (defn);
      for (CmmItem * item = cls->members->first; item != nullptr && ! wanted; item = item->next)
         if (CmmSimpleDecl * m = item->toSimpleDecl ())
            wanted = m->item_name == defn->item_name && (m->is_virtual || m->virtual_method || lib_overrides_virtual (cls, m, 0));
      if (wanted) lib_lazy_parse (defn);
   }
   if (cls->base_list != nullptr)
      for (CmmBaseItem * b = cls->base_list->first; b != nullptr; b = b->next)
         if (b->from_cls != nullptr) lib_lazy_class (convClass (b->from_cls->item_decl), depth + 1);
}

void CmmCompiler::lib_lazy_run ()
{
   if (cmm_lib_main == "") return;
   if (lib_lazy_live < 0) lib_lazy_live = lazy_names.size ();   // (names added from now on: of the bodies read here)
   static int scanned = 0;
   static int wanted_done = 0;
   static int classes_done = 0;
   while (scanned < lazy_names.size () || wanted_done < cmm_lib_wanted.size () || classes_done < lib_wanted_classes.size ())
   {
      // the functions selected by calls and operators (the exact overload; operators have no name)
      while (wanted_done < cmm_lib_wanted.size ())
      {
         CmmSimpleDecl * f = cmm_lib_wanted.get (wanted_done ++);
         if (f == nullptr || ! cmm_lib_lazy_file (f->src_file)) continue;
         lib_lazy_parse (f);
         // a declaration without a body, the definition is another declaration of the namespace
         // (operator== of QRect: friend Q_CORE_EXPORT_INLINE bool operator== (...); in the class,
         // the same again after it, then inline bool operator== (...) { ... })
         if (f->body == nullptr && f->item_origin == nullptr)
         {
            CmmScope * sc = f->item_context;
            bool in_class = false;
            while (sc != nullptr && sc->toClass () != nullptr) { sc = sc->item_context; in_class = true; }
            CmmDeclSpec * ds = f->type_spec != nullptr ? f->type_spec->toDeclSpec () : nullptr;
            bool friend_decl = cmm_lib_friend.contains (f) || (ds != nullptr && ds->a_friend);
            if (sc != nullptr && (in_class ? friend_decl : true))
               for (int k = 0; k < sc->item_list.size (); k ++)
                  if (CmmSimpleDecl * o = convSimpleDecl (sc->item_list.get (k)))
                     if (o != f && o->item_name == f->item_name) lib_lazy_parse (o);
         }
         if (CmmClass * oc = f->item_context != nullptr ? f->item_context->toClass () : nullptr)
            lib_member_demand (oc, f->item_name);   // (instances of definitions put off)
         if (CmmClass * oc = f->item_context != nullptr ? f->item_context->toClass () : nullptr)
            for (int k = 0; k < oc->implementation_list.size (); k ++)   // defined outside of the class
               if (oc->implementation_list.get (k)->item_name == f->item_name) lib_lazy_parse (oc->implementation_list.get (k));
      }
      while (classes_done < lib_wanted_classes.size ()) lib_lazy_class (lib_wanted_classes.get (classes_done ++), 0);
      if (scanned >= lazy_names.size ()) continue;
      int inx = scanned ++;
      CmmSimpleName * n = lazy_names.get (inx);
      if (n == nullptr || n->item_decl == nullptr) continue;
      if (inx < lib_lazy_live && cmm_lib_file (n->src_file) && ! lib_kept_name_inx.contains (inx)) continue;   // a name in a header
      if (CmmClass * cls = n->item_decl->toClass ()) { lib_lazy_class (cls, 0); continue; }
      // (a typedef of a class: Node of QHash <K, V> in new (p) Node (...))
      if (CmmTypedef * td = n->item_decl->toTypedef ())
      {
         if (td->item_type != nullptr)
            if (CmmClass * tc = class_of_type (td->item_type)) lib_lazy_class (tc, 0);
         continue;
      }
      CmmSimpleDecl * d = n->item_decl->toSimpleDecl ();
      if (d == nullptr) continue;
      if (! (d->is_function || is_func_decl (d)))
      {
         // a variable, a parameter, a member: its class (constructed and destroyed without a name)
         if (d->item_type != nullptr)
            if (CmmClass * vc = class_of_type (d->item_type)) lib_lazy_class (vc, 0);
         continue;
      }
      if (! cmm_lib_lazy_file (d->src_file)) continue;
      lib_lazy_parse (d);
      // the other functions with the same name in the same class or namespace (the overload is
      // selected by the generator)
      if (CmmScope * sc = d->item_context)
      {
         if (CmmClass * oc = sc->toClass ())
         {
            if (oc->members != nullptr)
               for (CmmItem * item = oc->members->first; item != nullptr; item = item->next)
                  if (CmmSimpleDecl * o = item->toSimpleDecl ())
                     if (o->item_name == d->item_name) lib_lazy_parse (o);
            lib_member_demand (oc, d->item_name);   // (instances of definitions put off)
            for (int k = 0; k < oc->implementation_list.size (); k ++)   // defined outside of the class
               if (oc->implementation_list.get (k)->item_name == d->item_name) lib_lazy_parse (oc->implementation_list.get (k));
         }
         else
            for (int k = 0; k < sc->item_list.size (); k ++)
               if (CmmSimpleDecl * o = convSimpleDecl (sc->item_list.get (k)))
                  if (o->item_name == d->item_name) lib_lazy_parse (o);
      }
   }
}

/* po parsovani: tela metod instanci, na ktere ukazuje nektere jmeno (i z prave zparsovanych tel);
   nepouzite metody zustanou bez tela (drive je zahodil tpl_ast_drop_unused) */
void CmmCompiler::tpl_parse_lazy ()
{
   while (lazy_scanned < lazy_names.size ())
   {
      CmmSimpleName * n = lazy_names.get (lazy_scanned);
      lazy_scanned ++;
      CmmSimpleDecl * d = convSimpleDecl (n->item_decl);
      if (d == nullptr || ! lazy_of.contains (d)) continue;
      CmmDeferredBody * b = lazy_of.get (d);
      if (b == nullptr) continue;
      lazy_of.store (d, nullptr);   // uz zparsovane
      b->owner->parse_lazy_body (b);
   }
}

/* ---- soubor instanci .ti (bod 7.17 planu) ---- */

static bool tpl_list_contains (Sequence <CmmDecl *> & list, CmmDecl * d)
{
   for (int k = 0; k < list.size (); k ++) if (list.get (k) == d) return true;
   return false;
}


static string ti_abs (string name)
{
   char * p = realpath (name.c_str (), nullptr);
   if (p == nullptr) return "";
   string r = p;
   free (p);
   return r;
}

static string ti_sig (CmmSimpleDecl * d)
{
   bool k = false;
   for (CmmDeclarator * dc = d->declarator; dc != nullptr; dc = dc->inner_declarator)
      if (CmmFunctionDeclarator * f = dc->toFunctionDeclarator ()) { k = f->a_const; break; }
   return ov_signature (d) + (k ? "_K" : "");
}

/* kontrola ODR (bod 7.18): hash textu instance - vzor s dosazenymi argumenty vypsany pres product
   (tpl_instance_text), metody mimo tridu se pricitaji (nezavisle na poradi); FNV-1a 32 bitu */
static long tpl_hash_value (string text)
{
   long h = 2166136261L;
   for (int k = 0; k < (int) text.length (); k ++)
   {
      int c = text [k];
      if (c < 0) c = c + 256;
      h = ((h ^ c) * 16777619L) & 0xffffffffL;
   }
   return h;
}

void CmmCompiler::tpl_hash_add (string alias, string text)
{
   long h = tpl_hash_value (text);
   long old = tpl_inst_hash.contains (alias) ? tpl_inst_hash.get (alias) : 0L;
   tpl_inst_hash.store (alias, (old + h) & 0xffffffffL);
}

static string ti_hex (long h)
{
   string digits = "0123456789abcdef";
   string r = "";
   for (int k = 0; k < 8; k ++)
   {
      r = digits.substr ((int) (h & 15), 1) + r;
      h = h >> 4;
   }
   return r;
}

/* rozlozeni tridy pro kontrolu ODR (bod 7.28): baze a nestaticke polozky s typy, tridy hodnotou
   vnorene; metody ne (jsou to samostatne symboly) */
static string ti_class_layout (CmmClass * cls, int depth)
{
   cls = complete_class (cls);
   if (cls == nullptr || cls->members == nullptr || depth > 5) return "";
   string r = cls->item_name + "{";
   if (cls->base_list != nullptr)
      for (CmmBaseItem * b = cls->base_list->first; b != nullptr; b = b->next)
         if (b->from_cls != nullptr)
            if (CmmClass * bc = convClass (b->from_cls->item_decl)) r = r + ":" + ti_class_layout (bc, depth + 1);
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * d = item->toSimpleDecl ())
      {
         if (d->is_function || is_func_decl (d) || is_static_decl (d) || d->template_decl != nullptr) continue;
         r = r + d->item_name + ":" + (d->item_type != nullptr ? tpl_ast_arg_text (d->item_type) : string ("?")) + ";";
         if (CmmClass * fc = d->item_type != nullptr ? convClass (d->item_type->toDecl ()) : nullptr)
            r = r + ti_class_layout (fc, depth + 1);
      }
   return r + "}";
}

/* hash instance pro .ti: text vzoru + rozlozeni trid v argumentech (Box <Point> s jinou Point) */
long CmmCompiler::ti_full_hash (long base, string args)
{
   string layout = "";
   string id = "";
   for (int k = 0; k <= (int) args.length (); k ++)
   {
      char c = k < (int) args.length () ? args [k] : ' ';
      if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_') { id = id + args.substr (k, 1); continue; }
      int n = k;   // Sequence <CmmScope *>: ukazatel - rozlozeni nehraje roli (a trida muze byt jen deklarovana)
      while (n < (int) args.length () && args [n] == ' ') n ++;
      bool indirect = n < (int) args.length () && (args [n] == '*' || args [n] == '&');
      if (id != "" && ! indirect && global_scope != nullptr)
         if (CmmDecl * d = global_scope->get (id))
            if (CmmClass * cls = d->toClass ()) layout = layout + ti_class_layout (cls, 0);
      id = "";
   }
   if (layout == "") return base;
   return (base + tpl_hash_value (layout)) & 0xffffffffL;
}

/* vzor funkcni sablony ma v rozsahu dalsi funkci nebo vzor stejneho jmena */
static bool ti_overloaded (CmmSimpleDecl * pattern)
{
   CmmScope * sc = pattern->item_context;
   if (sc == nullptr) return true;
   int cnt = 0;
   for (int k = 0; k < sc->item_list.size (); k ++)
      if (CmmSimpleDecl * d = convSimpleDecl (sc->item_list.get (k)))
         if (d->item_name == pattern->item_name && d->is_function) cnt ++;
   return cnt > 1;
}

/* instance tridy, kterou muze prelozit zaverecny krok: vzor i typy argumentu z hlavicek
   (ne z hlavniho souboru); Box <LokalniTrida> zustava v jednotce */
bool CmmCompiler::ti_eligible (string alias, string main_file)
{
   CmmClass * inst = tpl_inst.contains (alias) ? tpl_inst.get (alias) : nullptr;
   if (inst == nullptr || inst->members == nullptr) return false;
   if (tpl_list_contains (tpl_explicit_list, inst) || tpl_list_contains (tpl_extern_list, inst)) return false;   // bod 7.19
   if (tpl_member_spec.contains (inst)) return false;   // specializace metody (bod 7.22) - instance v jednotce
   if (recallFileName (inst->src_file) == main_file) return false;   // vzor v hlavnim souboru
   ti_files.store (inst->src_file, true);   // hlavicka se vzorem
   string args = tpl_inst_args.contains (alias) ? tpl_inst_args.get (alias) : string ("");
   return ti_args_ok (args, main_file);
}

/* typy v argumentech instance (text) jsou vestavene nebo z hlavicek (ne z hlavniho souboru);
   hlavicky s typy si zapamatuje (radky H) */
bool CmmCompiler::ti_args_ok (string args, string main_file)
{
   string id = "";
   for (int k = 0; k <= (int) args.length (); k ++)
   {
      char c = k < (int) args.length () ? args [k] : ' ';
      if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_') { id = id + args.substr (k, 1); continue; }
      bool keyword = id == "int" || id == "char" || id == "short" || id == "long" || id == "unsigned" ||
                     id == "signed" || id == "float" || id == "double" || id == "bool" || id == "void" ||
                     id == "const" || id == "wchar_t" || (id [0] >= '0' && id [0] <= '9');
      if (id != "" && ! keyword && (global_scope == nullptr || global_scope->get (id) == nullptr))
         return false;   // typ, ktery zaverecny krok nenajde (ffi_type ze systemove hlavicky)
      if (id != "" && ! keyword && global_scope != nullptr)
         if (CmmDecl * d = global_scope->get (id))
         {
            if (recallFileName (d->src_file) == main_file) return false;   // typ z hlavniho souboru
            ti_files.store (d->src_file, true);   // hlavicka s typem argumentu (radka H)
         }
      id = "";
   }
   return true;
}

/* --ti: zapsat instance (C), pouzite metody (M), hlavicky (H); tela metod vynechat - prelozi je
   zaverecny krok (cmm --instances) */
void CmmCompiler::ti_finish (string main_file, string sys_dir, string lib_header)
{
   if (cmm_ti_file == "") return;
   string sys = ti_abs (sys_dir);
   string lib = ti_abs (lib_header);
   string main_abs = ti_abs (main_file);
   string out = "";
   for (int k = 0; k < tpl_inst_names.size (); k ++)
   {
      string alias = tpl_inst_names.get (k);
      if (! ti_eligible (alias, main_file)) continue;
      CmmClass * inst = tpl_inst.get (alias);
      string args = tpl_inst_args.get (alias);
      string joined = "";
      for (int i = 0; i < (int) args.length (); i ++) joined = joined + (args [i] == '\t' ? string (", ") : args.substr (i, 1));
      string pattern = tpl_inst_pattern.get (alias);
      string hash = tpl_inst_hash.contains (alias) ? ti_hex (ti_full_hash (tpl_inst_hash.get (alias), args)) : string ("-");
      out = out + "C\t" + alias + "\t" + pattern + "\t" + joined + "\t" + hash + "\t" + main_abs + "\n";
      for (CmmItem * item = inst->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * d = item->toSimpleDecl ())
            if (d->body != nullptr && (d->is_function || is_func_decl (d)) && ! is_ctor_decl (d) && ! is_dtor_decl (d) &&
                d->toConstructorDecl () == nullptr && ! cm_instance_decls.contains (d))
            {
               out = out + "M\t" + alias + "\t" + d->item_name + "\t" + ti_sig (d) + "\n";
               d->body = nullptr;   // jen deklarace - telo v objektu zaverecneho kroku
               d->a_deferred = false;
            }
   }
   for (int k = 0; k < tpl_func_insts.size (); k ++)   // instance funkcnich sablon z hlavicek (F, bod 7.20)
   {
      CmmSimpleDecl * inst = tpl_func_insts.get (k);
      CmmSimpleDecl * pattern = tpl_func_pattern_of.get (inst);
      if (inst->body == nullptr || cm_explicit_decl (inst) || pattern == nullptr) continue;   // extern / explicitni
      if (recallFileName (pattern->src_file) == main_file) continue;
      // sablona metody definovana mimo tridu (template <class U> U Pl::plus (U x), bod 7.23): zaverecny krok
      // by mezi cleny tridy nasel jen deklaraci => instance zustava v jednotce (bod 7.29)
      CmmName * dn = get_declarator_name (pattern->declarator);
      if (dn != nullptr && dn->toCompoundName () != nullptr) continue;
      if (pattern->body == nullptr) continue;
      string pname = pattern->item_name;
      if (CmmClass * mc = convClass (pattern->item_context))   // sablona metody (bod 7.29)
      {
         if (tpl_inst.contains (mc->item_name))
         {
            if (! ti_eligible (mc->item_name, main_file)) continue;   // trida instance zustava v jednotce
         }
         else
         {
            if (mc->item_context != nullptr && mc->item_context->toClass () != nullptr) continue;   // vnorena trida
            if (recallFileName (mc->src_file) == main_file) continue;
            ti_files.store (mc->src_file, true);
         }
         pname = mc->item_name + "::" + pname;
      }
      // --mangle=simple: jmeno instance pretizeneho vzoru (pick_int__ii) zavisi na poradi => v jednotce
      if (! cmm_mangle_itanium && ti_overloaded (pattern)) continue;
      string args = tpl_func_args_of.get (inst);
      if (! ti_args_ok (args, main_file)) continue;
      string file = ti_abs (recallFileName (pattern->src_file));
      if (file == "") continue;
      ti_files.store (pattern->src_file, true);
      out = out + "F\t" + inst->item_name + "\t" + ti_hex (ti_full_hash (tpl_func_hash.get (inst), args)) + "\t" + main_abs + "\t" + file + "\t" +
            IntToStr (pattern->src_line) + "\t" + IntToStr (pattern->src_col) + "\t" + pname + "\t" + args + "\n";
      inst->body = nullptr;   // jen deklarace - telo v objektu zaverecneho kroku
      inst->a_deferred = false;
   }
   for (int k = 0; k < tpl_spec_names.size (); k ++)   // specializace z hlavicek: jen kontrola ODR (S)
   {
      string alias = tpl_spec_names.get (k);
      CmmClass * spec = tpl_inst.contains (alias) ? tpl_inst.get (alias) : nullptr;
      if (spec == nullptr || recallFileName (spec->src_file) == main_file || ! tpl_inst_hash.contains (alias)) continue;
      out = out + "S\t" + alias + "\t" + ti_hex (tpl_inst_hash.get (alias)) + "\t" + main_abs + "\n";
   }
   if (out == "") return;
   for (int i = 1; i <= fileNameCount (); i ++)
   {
      if (! ti_files.contains (i)) continue;   // jen hlavicky se vzory a typy argumentu (ne vsechny vlozene)
      string f = ti_abs (recallFileName (i));
      if (f == "" || f == main_abs || f == lib) continue;
      string lib_dir = lib.length () > 0 && lib.rfind ('/') != string::npos ? lib.substr (0, lib.rfind ('/') + 1) : string ("");
      if (lib_dir != "" && f.substr (0, lib_dir.length ()) == lib_dir) continue;   // predehra lib/ (vlozi se sama)
      out = out + "H\t" + f + "\n";
   }
   if (FILE * fp = fopen (cmm_ti_file.c_str (), "a"))
   {
      fputs (out.c_str (), fp);   // jeden zapis (paralelni preklady, make -j)
      fclose (fp);
   }
}

/* --instances: vzor podle mista (soubor, radka, sloupec) - i v prostoru jmen */
CmmSimpleDecl * CmmCompiler::ti_find_pattern (CmmItemSect * list, string file, int line, int col, string name, int & count)
{
   CmmSimpleDecl * found = nullptr;
   for (CmmItem * item = list != nullptr ? list->first : nullptr; item != nullptr; item = item->next)
   {
      if (CmmNamespace * ns = item->toNamespace ())
      {
         if (CmmSimpleDecl * r = ti_find_pattern (ns->members, file, line, col, name, count)) found = r;
         if (found != nullptr && line > 0) return found;
         continue;
      }
      if (CmmExtern * ext = item->toExtern ())
      {
         if (CmmSimpleDecl * r = ti_find_pattern (ext->members, file, line, col, name, count)) found = r;
         if (found != nullptr && line > 0) return found;
         continue;
      }
      CmmTemplate * t = item->toTemplate ();
      CmmSimpleDecl * d = t != nullptr && t->inner_declaration != nullptr ? t->inner_declaration->toSimpleDecl () : nullptr;
      if (d == nullptr || d->item_name != name) continue;
      if (line > 0 && d->src_line == line && d->src_col == col && ti_abs (recallFileName (d->src_file)) == file)
         return d;
      if (line == 0 && ti_abs (recallFileName (d->src_file)) == file) { count ++; found = d; }   // podle jmena
   }
   return found;
}

/* --instances: radka F (alias hash jednotka soubor radka sloupec argumenty...) - instance funkcni
   sablony jako slaby globalni symbol (jako explicitni instance), kontrola ODR proti hashi jednotky */
void CmmCompiler::ti_function_request (string line)
{
   Sequence <string> f;
   int b = 0;
   for (int i = 0; i <= (int) line.length (); i ++)
      if (i == (int) line.length () || line [i] == '\t') { f.add (line.substr (b, i - b)); b = i + 1; }
   if (f.size () < 7) return;
   int count = 0;
   CmmItemSect * where = global_declarations;
   string pname = f.get (6);
   int sep = (int) pname.find ("::");
   if (sep > 0)   // sablona metody Trida::metoda (bod 7.29)
   {
      CmmDecl * cd = global_scope != nullptr ? global_scope->get (pname.substr (0, sep)) : nullptr;
      CmmClass * cls = cd != nullptr ? convClass (cd) : nullptr;
      where = cls != nullptr ? cls->members : nullptr;
      pname = pname.substr (sep + 2);
   }
   CmmSimpleDecl * pattern = ti_find_pattern (where, f.get (3), atoi (f.get (4).c_str ()), atoi (f.get (5).c_str ()), pname, count);
   if (pattern == nullptr)   // vzor jinde (zmenena hlavicka, makra) - podle jmena, je-li jediny
   {
      count = 0;
      pattern = ti_find_pattern (where, f.get (3), 0, 0, pname, count);
      if (count != 1) pattern = nullptr;
   }
   if (pattern == nullptr)
   {
      error ("ODR: template instance " + f.get (0) + " from " + f.get (2) + ": function template " + f.get (6) +
             " not found in " + f.get (3) + " (header changed or different macros; recompile the unit)");
      return;
   }
   Sequence <string> args;
   for (int k = 7; k < f.size (); k ++) args.add (f.get (k));
   CmmSimpleDecl * inst = tpl_function_instance (pattern, args, nullptr);
   if (inst == nullptr) return;
   cm_mark_explicit (inst);
   string fargs = "";
   for (int k = 7; k < f.size (); k ++) fargs = fargs + (k > 7 ? "\t" : "") + f.get (k);
   if (tpl_func_hash.contains (inst) && ti_hex (ti_full_hash (tpl_func_hash.get (inst), fargs)) != f.get (1))
      error ("ODR: template instance " + f.get (0) + " in " + f.get (2) +
             " differs from the definition seen by --instances (header changed or different macros; recompile the unit)");
}

/* --instances: instance z hlavicek, jak je vidi zaverecny krok, proti hashi z jednotky - jina
   definice vzoru (hlavicka zmenena po prekladu jednotky, jina makra -D) => chyba */
void CmmCompiler::ti_check_hashes ()
{
   for (int k = 0; k < tpl_inst_names.size (); k ++)
   {
      string alias = tpl_inst_names.get (k);
      if (! cm_ti_hash.contains (alias) || ! tpl_inst_hash.contains (alias)) continue;
      string rec = cm_ti_hash.get (alias);   // C \t hash \t jednotka
      int p2 = (int) rec.find ('\t', 2);
      string hash = rec.substr (2, p2 - 2);
      string iargs = tpl_inst_args.contains (alias) ? tpl_inst_args.get (alias) : string ("");
      if (rec [0] == 'C' && hash != "-" && hash != ti_hex (ti_full_hash (tpl_inst_hash.get (alias), iargs)))
         error ("ODR: template instance " + alias + " in " + rec.substr (p2 + 1) +
                " differs from the definition seen by --instances (header changed or different macros; recompile the unit)");
   }
}

/* explicitni instance tridy (bod 7.19): tela vsech metod (ne jen pouzitych) */
/* A function template declared, called and defined after the call (template <class Iterator>
   bool qt_stroke_side (Iterator * it, ...) of qstroker.cpp): the instance made for the call is
   only a declaration, as its pattern was. Its definition is the instance of the pattern with
   the body, for the same arguments. */
static int tpl_param_count (CmmSimpleDecl * d)
{
   int n = 0;
   if (CmmItemSect * ps = params_of (d))
      for (CmmItem * item = ps->first; item != nullptr; item = item->next) n ++;
   return n;
}

void CmmCompiler::tpl_late_definitions ()
{
   if (tpl_root != nullptr) return;
   for (int k = 0; k < tpl_func_insts.size (); k ++)   // (the list grows: the new instances have bodies)
   {
      CmmSimpleDecl * inst = tpl_func_insts.get (k);
      if (inst == nullptr || inst->body != nullptr || ! tpl_func_pattern_of.contains (inst)) continue;
      CmmSimpleDecl * pattern = tpl_func_pattern_of.get (inst);
      if (pattern == nullptr || pattern->body != nullptr || pattern->template_decl == nullptr || pattern->item_name == "") continue;
      CmmScope * sc = pattern->item_context;
      if (sc == nullptr || sc->toClass () != nullptr) continue;
      Sequence <string> params, defaults;
      tpl_template_params (pattern->template_decl, params, defaults);
      CmmSimpleDecl * defn = nullptr;
      for (int i = 0; i < sc->item_list.size () && defn == nullptr; i ++)
         if (CmmSimpleDecl * d = convSimpleDecl (sc->item_list.get (i)))
            if (d != pattern && d->template_decl != nullptr && d->body != nullptr && ! tpl_explicit_spec (d->template_decl) &&
                cm_source_name (d) == cm_source_name (pattern) && tpl_param_count (d) == tpl_param_count (pattern))
            {
               Sequence <string> dparams, ddefaults;
               tpl_template_params (d->template_decl, dparams, ddefaults);
               if (dparams.size () == params.size ()) defn = d;
            }
      if (defn == nullptr) continue;
      Sequence <string> args;
      string joined = tpl_func_args_of.get (inst);
      while (joined != "")
      {
         int t = (int) joined.find ('\t');
         args.add (t < 0 ? joined : joined.substr (0, t));
         joined = t < 0 ? string ("") : joined.substr (t + 1);
      }
      if (args.size () != params.size ()) continue;
      tpl_function_instance (defn, args, nullptr);
   }
}

void CmmCompiler::tpl_explicit_bodies ()
{
   for (int k = 0; k < tpl_explicit_members.size (); k ++)   // template int Box <short>::id (); (bod 7.22)
   {
      CmmSimpleDecl * d = tpl_explicit_members.get (k);
      if (lazy_of.contains (d))
         if (CmmDeferredBody * b = lazy_of.get (d))
         {
            lazy_of.store (d, nullptr);
            b->owner->parse_lazy_body (b);
         }
   }
   for (int k = 0; k < tpl_explicit_list.size (); k ++)
      if (CmmClass * inst = tpl_explicit_list.get (k)->toClass ())
         for (CmmItem * item = inst->members != nullptr ? inst->members->first : nullptr; item != nullptr; item = item->next)
            if (CmmSimpleDecl * d = item->toSimpleDecl ())
               if (lazy_of.contains (d))
                  if (CmmDeferredBody * b = lazy_of.get (d))
                  {
                     lazy_of.store (d, nullptr);
                     b->owner->parse_lazy_body (b);
                  }
}

/* extern template (bod 7.19): metody a funkce instance jen jako deklarace - definuje je jednotka
   s explicitni instanci (globalni slabe symboly); konstruktory a destruktory zustavaji v jednotce */
void CmmCompiler::tpl_extern_finish ()
{
   for (int k = 0; k < tpl_extern_list.size (); k ++)
   {
      CmmDecl * inst = tpl_extern_list.get (k);
      if (tpl_list_contains (tpl_explicit_list, inst)) continue;   // extern i explicitni instance
      if (CmmSimpleDecl * f = inst->toSimpleDecl ())
      {
         // funkce, instance sablony metody (A::conv <int>), metoda instance (Box <int>::get)
         if (! is_ctor_decl (f) && ! is_dtor_decl (f)) { f->body = nullptr; f->a_deferred = false; }
         if (lazy_of.contains (f)) lazy_of.store (f, nullptr);
         continue;
      }
      CmmClass * cls = inst->toClass ();
      for (CmmItem * item = cls != nullptr && cls->members != nullptr ? cls->members->first : nullptr; item != nullptr; item = item->next)
         if (CmmSimpleDecl * d = item->toSimpleDecl ())
            if (d->body != nullptr && (d->is_function || is_func_decl (d)) && ! is_ctor_decl (d) && ! is_dtor_decl (d) &&
                d->toConstructorDecl () == nullptr && ! cm_instance_decls.contains (d))
            {
               d->body = nullptr;
               d->a_deferred = false;
            }
   }
}

/* --instances: telo metody instance z pozadavku M (jmeno a signatura pred prejmenovanim) */
void CmmCompiler::ti_request (string alias, string name, string sig)
{
   CmmClass * inst = tpl_inst.contains (alias) ? tpl_inst.get (alias) : nullptr;
   if (inst == nullptr || inst->members == nullptr) return;
   for (CmmItem * item = inst->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * d = item->toSimpleDecl ())
         if (d->item_name == name && ti_sig (d) == sig && lazy_of.contains (d))
            if (CmmDeferredBody * b = lazy_of.get (d))
            {
               lazy_of.store (d, nullptr);
               b->owner->parse_lazy_body (b);
            }
}

/* --instances: objekt jen s instancemi - funkce a metody mimo tridu z vlozenych zdroju (.cc)
   zustanou jen deklaracemi (definuji je jejich jednotky); static a inline zustavaji */
void CmmCompiler::ti_drop_others (CmmItemSect * list)
{
   for (CmmItem * item = list != nullptr ? list->first : nullptr; item != nullptr; item = item->next)
   {
      if (CmmNamespace * ns = item->toNamespace ()) { ti_drop_others (ns->members); continue; }
      if (CmmExtern * ext = item->toExtern ()) { ti_drop_others (ext->members); continue; }
      CmmSimpleDecl * d = item->toSimpleDecl ();
      if (d == nullptr || d->body == nullptr || cm_instance_decls.contains (d)) continue;
      if (CmmClass * c = member_class (d))
         if (cm_instance_decls.contains (c)) continue;
      if (is_static_decl (d)) continue;
      if (d->type_spec != nullptr && d->type_spec->toDeclSpec () != nullptr && d->type_spec->toDeclSpec ()->a_inline) continue;
      d->body = nullptr;
   }
}

/* nova instance (trida, funkce) do seznamu deklaraci; pri cteni tela metody instance na pozadani
   pred tridu teto instance (poradi jako drive - instance pred pouzitim) */
void CmmCompiler::add_global (CmmItem * item)
{
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   if (root->lazy_before != nullptr && root->lazy_before->up != nullptr) root->lazy_before->insertBefore (item);
   else if (root->global_declarations != nullptr) root->global_declarations->add (item);
}

/* chyba na miste uzlu (inf.h error; CmmCompiler::error hlasi aktualni token) - bez ::error,
   globalName samopreklad cmm nezna */
static void error_at_place (string msg, string file_name, int line, int column)
{
   error (msg, file_name, line, column);
}

/* cecko: class X; po definici tridy - jmeno dal oznacuje definici */
void CmmCompiler::on_stop_class (CmmClass * cls)
{
   attr_class = nullptr;
   // cecko: konverzni operator (operator T ()) cte jen import.bin (allow_conversion)
   if (cls->members != nullptr && ! allow_conversion)
      for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
         if (CmmConstructorDecl * c = item->toConstructorDecl ())
            if (is_conversion_decl (c))
            {
               error_at_place ("conversion operator (operator T ()) is not supported",   // misto clenu, ne konec tridy
                               recallFileName (c->src_file), c->src_line, c->src_col);
               break;
            }
   // cecko: T () = default; T & operator= (const T &) = delete; - clen se vynecha (implicitni
   // konstruktor, kopie jako v C++; smazana metoda se nevola)
   if (cls->members != nullptr)
   {
      CmmItem * item = cls->members->first;
      while (item != nullptr)
      {
         CmmItem * next = item->next;
         bool special = false;
         if (CmmConstructorDecl * c = item->toConstructorDecl ())
         {
            special = c->a_default || c->a_delete;
            // a class of a library header with other constructors: T () = default; is remembered
            // (vector () = default; of libstdc++ - the implicit constructor is the one to call)
            if (c->a_default && cmm_lib_main != "" && cmm_lib_file (cls->src_file) && ! is_dtor_decl (c))
            {
               bool no_params = false;
               for (CmmDeclarator * dd = c->declarator; dd != nullptr; dd = dd->inner_declarator)
               {
                  if (CmmFunctionDeclarator * fd = dd->toFunctionDeclarator ())
                     no_params = fd->parameters == nullptr || fd->parameters->first == nullptr;
                  if (CmmConstructorDeclarator * cd = dd->toConstructorDeclarator ())
                     no_params = cd->parameters == nullptr || cd->parameters->first == nullptr;
               }
               if (no_params) cmm_lib_defaulted_ctor.store (cls, true);
            }
         }
         else if (CmmSimpleDecl * d = item->toSimpleDecl ())
         {
            special = d->init != nullptr && (d->init->a_default || d->init->a_delete);
            // (in a class template the constructor is read as a declaration)
            if (special && d->init->a_default && cmm_lib_main != "" && cmm_lib_file (cls->src_file) && d->item_name == cls->item_name)
            {
               bool no_params = false;
               for (CmmDeclarator * dd = d->declarator; dd != nullptr; dd = dd->inner_declarator)
                  if (CmmFunctionDeclarator * fd = dd->toFunctionDeclarator ())
                     no_params = fd->parameters == nullptr || fd->parameters->first == nullptr;
               if (no_params) cmm_lib_defaulted_ctor.store (cls, true);
            }
         }
         if (special) item->remove ();
         item = next;
      }
   }
   if (cls->members == nullptr && cls->full_class != nullptr && cls->full_class->members != nullptr &&
       cls->item_context != nullptr)
      cls->item_context->item_dict.store (cls->item_name, cls->full_class);
   custom_stop_class (cls);   // CmmQtCompiler: Qt properties from class attributes (qt-comp.cc)
}

void CmmCompiler::on_member_initializer (CmmMemberInitializer * initializer)
{
   // --lib-headers: a qualified base class, QPdfPage::QPdfPage () : QPdf::ByteStream (& data)
   // (qprintengine_pdf.cpp): the qualifiers are read here, the last name is the class
   if (cmm_lib_main != "")
   {
      CmmDecl * qual = lookup (initializer->simp_name->id);
      bool qualified = false;
      while (isSymbol (SCOPE))
      {
         InputItem * pos = mark ();
         checkSymbol (symbol);
         if (! isIdentToken ()) { rewind (pos); break; }
         string name = tokenTxt;
         checkSymbol (symbol);
         initializer->simp_name->id = name;
         CmmScope * qs = qual != nullptr ? qual->toScope () : nullptr;
         if (qs != nullptr)
            if (CmmClass * qc = qs->toClass ()) qs = complete_class (qc);
         qual = qs != nullptr ? searchScope (qs, name) : nullptr;
         qualified = true;
      }
      if (qualified && qual != nullptr) { initializer->simp_name->item_decl = qual; return; }
   }
   CmmDecl * item = lookup (initializer->simp_name->id);
   if (item != nullptr)
      initializer->simp_name->item_decl = item;
}

/**************************** ENUMERATION TYPE ****************************/

void CmmCompiler::on_enum (CmmEnum * decl)
{
   if (decl->item_name == "")
      decl->item_name = decl->name; // cecko: jinak se vycet zapise bez jmena (Sequence <Color>)
   if (decl->item_name == "")
      return;   // cecko: typedef enum { ... } E; - jmeno a zapis v on_typedef
   if (cmm_lib_main != "")
   {
      tpl_enum_names.store (decl->item_name, true);   // (dump.cc: a scalar argument of a template)
      if (decl->name != "") tpl_enum_names.store (decl->name, true);
      // (with the names of its scopes: Qt::Key, QEvent::Type - QFontCache::Key is a class)
      string path = decl->item_name;
      for (int i = display.size () - 1; i >= 0; i --)
      {
         CmmScope * sc = display.get (i);
         if (sc == nullptr || (sc->toClass () == nullptr && sc->toNamespace () == nullptr) || sc->item_name == "") break;
         path = sc->item_name + "::" + path;
         tpl_enum_names.store (path, true);
      }
   }
   enter (decl);
   selectColor (decl, "enumColors");
   selectIcon (decl, "enum");
   markDefn (decl);
}

void CmmCompiler::on_start_enum (CmmEnum * decl)
{
   enum_typedef = recent_token (0) == "typedef" || recent_token (1) == "typedef";
}

void CmmCompiler::on_open_enum (CmmEnum * decl)
{
   openScope (decl);
   openCompletion (decl);
}

void CmmCompiler::on_enum_item (CmmEnumItem * decl)
{
   if (decl->item_name == "")
      decl->item_name = decl->name;   // cecko: jmeno pro rozsah (jako on_enum)
   enter (decl);
   selectColor (decl, "variableColors");
   selectIcon (decl, "enum");
   markDefn (decl);
}

void CmmCompiler::on_close_enum (CmmEnum * decl)
{
   // --lib-headers: enum Mode { Plain, In } mode; (a member of QPictureHandler, QLibraryPrivate,
   // QSpanData) - the name after } is a variable of the enum: getToken reads it as ; Mode mode
   // (an enum without a name: int state)
   if (cmm_lib_main != "" && ! enum_typedef && isSymbol (RBRACE))
   {
      enum_tail = 1;
      enum_tail_name = decl->item_name;
   }
   closeCompletion (decl);
   closeScope ();
   // cecko: polozky vyctu jsou videt i v obklopujicim rozsahu (A::X, N::P, QEvent::EnabledChange)
   CmmScope * outer = nullptr;
   for (int inx = display.size () - 1; inx >= 0 && outer == nullptr; inx --)
      if (! display.get (inx)->search_only)
         outer = display.get (inx);
   // cecko: enum class - polozky jen kvalifikovane (E::x); v C (c2c) jmena E_x
   if (decl->a_scoped)
      for (int i = 0; i < decl->item_list.size (); i++)
      {
         CmmDecl * item = decl->item_list.get (i);
         if (item->toEnumItem () != nullptr) item->mod_rename = decl->item_name + "_" + item->item_name;
      }
   if (outer != nullptr && outer != decl && ! decl->a_scoped)
      for (int i = 0; i < decl->item_list.size (); i++)
      {
         CmmDecl * item = decl->item_list.get (i);
         if (item->toEnumItem () != nullptr && ! outer->item_dict.contains (item->item_name))
            outer->item_dict.store (item->item_name, item);
      }
}

/********************************* TYPEDEF *********************************/

/* int (T::*mf) (int) => int (*mf) (T * cm_this, int) - ukazatel na metodu je obycejny
   ukazatel na funkci s objektem jako prvnim parametrem (metoda T_f (T * this, int));
   volani (s.*mf) (x) => mf (&s, x), (p->*mf) (x) => mf (p, x) v lower_operators */
CmmDeclarator * CmmCompiler::fix_member_pointer (CmmDeclarator * top)
{
   CmmFunctionDeclarator * func = nullptr;
   CmmDeclarator * parent = nullptr;
   for (CmmDeclarator * d = top; d != nullptr; d = d->inner_declarator)
   {
      if (CmmFunctionDeclarator * f = d->toFunctionDeclarator ()) func = f;
      CmmBasicDeclarator * b = d->toBasicDeclarator ();
      if (b != nullptr && b->member_pointer)
      {
         CmmPointerDeclarator * p = new CmmPointerDeclarator;
         p->kind = pointerDeclarator;
         copy_location (p, b);
         p->cv_spec = b->cv_spec;
         p->inner_declarator = b->inner_declarator;
         if (parent == nullptr) top = p; else parent->inner_declarator = p;
         CmmClass * cls = b->qual_name != nullptr ? convClass (b->qual_name->item_decl) : nullptr;
         if (func != nullptr && cls != nullptr && func->parameters != nullptr)
         {
            CmmSimpleName * tn = new CmmSimpleName;
            tn->kind = simpleName;
            copy_location (tn, b);
            tn->id = cls->item_name;
            tn->item_decl = cls;
            tn->item_type = cls;
            tn->type_flag = true;
            CmmSimpleName * pn = new CmmSimpleName;
            pn->kind = simpleName;
            copy_location (pn, b);
            pn->id = "cm_this";
            CmmBasicDeclarator * bd = new CmmBasicDeclarator;
            bd->kind = basicDeclarator;
            copy_location (bd, b);
            bd->qual_name = pn;
            CmmPointerDeclarator * pd = new CmmPointerDeclarator;
            pd->kind = pointerDeclarator;
            copy_location (pd, b);
            pd->cv_spec = new CmmCvSpecifier;
            pd->cv_spec->kind = cvSpecifier;
            pd->inner_declarator = bd;
            CmmSimpleDecl * prm = new CmmSimpleDecl;
            prm->kind = simpleDecl;
            copy_location (prm, b);
            prm->type_spec = tn;
            prm->declarator = pd;
            prm->item_name = "cm_this";
            prm->item_type = declared_type (tn, pd);
            CmmItem * first = func->parameters->first;
            if (first != nullptr && first->toSimpleDecl () != nullptr && is_void_param (first->toSimpleDecl ()))
            {
               first->remove ();       // (void)
               first = func->parameters->first;
            }
            if (first != nullptr) first->insertBefore (prm);
            else func->parameters->add (prm);
         }
         d = p;
      }
      parent = d;
   }
   return top;
}

CmmType * int_literal_type (string text);   // comp-passes.cc

void CmmCompiler::on_typedef (CmmTypedef * decl)
{
   typedef_one (decl);
   // typedef struct _XOC * XOC, * XFontSet; (Xlib.h) - more names in one typedef: the rule of
   // the grammar has one declarator, the others are read here (each a typedef of its own)
   while (isSymbol (COMMA))
   {
      checkSymbol (COMMA);
      CmmTypedef * more = new CmmTypedef;
      more->kind = typedefDecl;
      storeLocation (more);
      more->type_spec = decl->type_spec;
      typedef_pending = true;
      more->declarator = parse_simple_declarator ();
      stack_pop ();
      typedef_one (more);
   }
}

void CmmCompiler::typedef_one (CmmTypedef * decl)
{
   typedef_pending = false;
   if (lib_decl_depth == 0)   // (library header: the pointer to a member stays, cpp-lib.cc)
      decl->declarator = fix_member_pointer (decl->declarator);   // typedef int (T::*MF) (int)
   copy_declarator_name (decl, decl->declarator);
   copy_declarator_location (decl, decl->declarator);

   // cecko: typedef struct { ... } X;  typedef struct X { ... } X;  typedef enum { ... } E;
   CmmScope * inner = nullptr;
   if (decl->type_spec != nullptr)
   {
      if (decl->type_spec->toClass () != nullptr) inner = decl->type_spec->toClass ();
      else if (decl->type_spec->toEnum () != nullptr) inner = decl->type_spec->toEnum ();
   }
   if (inner != nullptr && inner->item_name == "")
   {
      inner->item_name = decl->item_name;      // anonymni struktura dostane jmeno typedef
      if (CmmClass * c = inner->toClass ()) c->name = decl->item_name;
      if (CmmEnum * en = inner->toEnum ()) en->name = decl->item_name;
      enter (inner);
   }
   if (inner != nullptr && inner->item_name == decl->item_name)
   {
      decl->item_type = inner;   // typedef se jmenem tridy - jmeno dal oznacuje tridu
      return;
   }

   enter (decl);
   selectColor (decl, "typedefColors");
   selectIcon (decl, "type");
   
   markDefn (decl);
   markOutline (decl);
   custom_attributes (decl);

   // cecko: typedef struct X Y;  typedef struct X { ... } Y;  typedef struct X * P;
   // - typ je trida X (type_from_expr deklaraci tridy nezna); dopredna deklarace
   // se dohleda k definici (complete_class)
   if (inner != nullptr)
      decl->item_type = get_declarator_type (inner, decl->declarator);
   else
      decl->item_type = declared_type (decl->type_spec, decl->declarator);   // typedef const char * P;

   // Qt 4 (qglobal.h): typedef QUintForType <void *>::Type quintptr; - the member of the
   // specialization QUintForSize <8>, chosen by sizeof (T), which is not evaluated here: the
   // primary template gave void (qvariant_cast <quintptr> was an instance for void)
   if (cmm_lib_main != "" && (decl->item_name == "quintptr" || decl->item_name == "qptrdiff") &&
       decl->type_spec != nullptr && decl->type_spec->kind == compoundName && decl->declarator != nullptr &&
       decl->declarator->kind != pointerDeclarator)
      decl->item_type = int_literal_type (decl->item_name == "quintptr" ? "0ul" : "0l");

   decl->template_instance = get_template_instance (decl->type_spec);
}

/* using */

void CmmCompiler::on_using (CmmUsing * using_declaration)
{
   // cecko: using X = T; - typedef T X; (deklarator s jmenem misto prazdneho)
   if (using_declaration->alias_type != nullptr)
   {
      CmmTypeid * at = using_declaration->alias_type;
      CmmBasicDeclarator * named = new CmmBasicDeclarator;
      named->qual_name = using_declaration->qual_name;
      CmmDeclarator * top = at->declarator;
      if (top == nullptr || top->toEmptyDeclarator () != nullptr)
         top = named;
      else
      {
         CmmDeclarator * d = top;
         for (int guard = 0; d->inner_declarator != nullptr && guard < 100; guard ++)
         {
            if (d->inner_declarator->toEmptyDeclarator () != nullptr)
            {
               d->inner_declarator = named;
               break;
            }
            d = d->inner_declarator;
         }
      }
      CmmTypedef * td = new CmmTypedef;
      td->type_spec = at->type_spec;
      td->declarator = top;
      td->src_file = using_declaration->src_file;
      td->src_line = using_declaration->src_line;
      td->src_col = using_declaration->src_col;
      td->item_name = get_simple_name (using_declaration->qual_name);
      td->item_type = declared_type (td->type_spec, top);
      if (lib_decl_depth > 0 && pending_template != nullptr)
      {
         // library header: template <class T> using X = ...; - X <...> is a template name
         td->template_decl = pending_template;
         pending_template = nullptr;
      }
      enter (td);
      using_declaration->qual_name->item_decl = td;
      return;
   }
   if (using_declaration->a_namespace)
   {
      CmmNamespace * decl = convNamespace (using_declaration->qual_name->item_decl);
      if (decl == nullptr)
      {
         // cecko: jmeno v using namespace N; neni vyhledano (item_decl == nullptr)
         CmmDecl * found = nullptr;
         CmmScope * owner = nullptr;
         lookupItemAndOwner (get_simple_name (using_declaration->qual_name), found, owner);
         decl = convNamespace (found);
      }
      if (decl != nullptr)
      {
         display.top()->using_list.add (decl);
      }
      else if (get_simple_name (using_declaration->qual_name) == "std")
      {
         // cecko: using namespace std; - standardni knihovna neni deklarovana
         // (#include se preskakuje), string, Sequence, ... zna c2c primo
      }
      else
      {
         error ("Namespace name expected");
      }
   }
   // --lib-headers: using ::mbstate_t; using N::name; in a namespace of a library header - the
   // type is known there under that name too (std::mbstate_t of libstdc++ is the one of glibc)
   else if (cmm_lib_main != "" && using_declaration->qual_name != nullptr && display.size () > 0 &&
            (display.top ()->toNamespace () != nullptr ? (cmm_lib_file (getTokenFileInx ()) || cmm_imacros != "") :
             (cmm_imacros != "" && func_depth > 0)))   // (the real libstdc++: also using std::string; in the source and in a function)
   {
      CmmName * qn = using_declaration->qual_name;
      CmmDecl * decl = qn->item_decl;
      CmmExpr * last = qn;
      if (CmmGlobalName * gn = qn->toGlobalName ()) { if (gn->inner_name != nullptr) last = gn->inner_name; }
      if (CmmCompoundName * cn = last->toCompoundName ()) { if (cn->right != nullptr) last = cn->right; }
      if (decl == nullptr) decl = last->item_decl;
      string name = last->kind == simpleName ? get_simple_name (last) : string ("");
      if (decl == nullptr && name != "" && qn->toGlobalName () != nullptr)
      {
         CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
         if (root->global_scope != nullptr) decl = searchScope (root->global_scope, name);
      }
      if (decl != nullptr && name != "" && (decl->toTypedef () != nullptr || decl->toClass () != nullptr || decl->toEnum () != nullptr) &&
          searchScope (display.top (), name) == nullptr)
         display.top ()->item_dict.store (name, decl);
   }
}

/************************** SIMPLE DECLARATION ***************************/

void CmmCompiler::on_simple_declaration (CmmSimpleDecl * simple_decl_base)
{
   // grm: parametr je spolecny predek (CmmBasic), hook se pouziva i pro CmmConstructorDecl;
   // vsechna volani jsou z pravidel typu CmmSimpleDecl
   CmmSimpleDecl * simple_decl = simple_decl_base->toSimpleDecl ();
   copy_location (simple_decl, simple_decl->type_spec);
   
}

void CmmCompiler::on_added_declaration (CmmDeclSect * decl_list)
{
   // library header: classes, enums and operators for the calls of C++ (cpp-common.cc)
   if (cmm_import_classes && cmm_lib_dirs.size () > 0 && class_stack.size () == 0 && func_depth == 0 &&
       decl_list != nullptr && decl_list->last != nullptr && cmm_lib_file (decl_list->last->src_file))
      cpp_collect_lib_item (decl_list->last);
    // uplna specializace (template <> ...): v seznamu jen vnitrni deklarace
    if (CmmTemplate * t = decl_list->last != nullptr ? decl_list->last->toTemplate () : nullptr)
       if (tpl_explicit_spec (t) && t->inner_declaration != nullptr && t->inner_declaration->template_decl == nullptr &&
           use_ast_templates ())
       {
          CmmItem * inner = t->inner_declaration;
          t->insertAfter (inner);
          t->remove ();
       }
    CmmSimpleDecl * simple_decl = decl_list->last->toSimpleDecl ();
    if (simple_decl != nullptr)
    {
        CmmDeclSect * list = simple_decl->continue_block;
        
        if (list != nullptr)
        {
            if (list->first != nullptr && simple_decl->body != nullptr)
               error ("Multiple declaration with function body");
            
            CmmItem * item = list->first;
            CmmItem * place = simple_decl;   // int a, b, c; - in this order (a, c, b before)
            while (item != nullptr)
            {
               CmmItem * next = item->next;
               item->remove ();
               place->insertAfter (item);
               place = item;
               // simple_decl must be already in declaration list
               
               CmmSimpleDecl * simple_item = item->toSimpleDecl();
               if (simple_item != nullptr)
               {
                  simple_item->type_spec = simple_decl->type_spec;
                  simple_item->continue_item = true;
               }
               
               item = next;
           }
        }
    }
}

void CmmCompiler::on_simple_declarator (CmmDeclarator * declarator)
{
   declarator = get_basic_declarator (declarator);
   if (declarator->kind == emptyDeclarator)
      warning ("Empty declarator");
}

/* parametry definice metody mimo tridu  void P::get (TT * & spec)  - jmena typu
   ze tridy P (typedef ve tride, vnorene tridy): rozsah tridy otevreny uz pri cteni
   parametru (jinak se  TT * & spec  precte jako vyraz a parametr chybi) */
void CmmCompiler::on_open_function_params (CmmFunctionDeclarator * decl)
{
   open_params_scope (get_declarator_name (decl->inner_declarator));
   param_depth ++;
}

/* the parameters of a function or of a constructor defined outside of its class: the scope of the
   class (and of the class around it) - A::B::f (const B & b), A::B::B (const B & b) */
void CmmCompiler::open_params_scope (CmmName * name)
{
   bool opened = false;
   int outer = 0;
   if (name != nullptr && name->kind == compoundName)
   {
      CmmName * qual = name->toCompoundName ()->left;
      CmmDecl * context = qual->item_decl;
      // A::B::f (const B & b) - a method of a nested class (QRegExpEngine::Box::operator= (const
      // Box & b) of qregexp.cpp): the qualifier is the name A::B, its class is B; the types of
      // B and of the class A around it are visible in the parameters
      if (context == nullptr)
         if (CmmCompoundName * qn = qual->toCompoundName ())
            if (qn->right != nullptr) context = qn->right->item_decl;
      CmmClass * cls = context != nullptr ? context->toClass () : nullptr;
      CmmClass * around = cls != nullptr && qual->kind == compoundName && cls->item_context != nullptr ? cls->item_context->toClass () : nullptr;
      if (around != nullptr && around != get_class () && cls != get_class ())
      {
         openScope (around);
         outer = 1;
      }
      if (cls != nullptr && cls != get_class ())
      {
         openScope (cls);
         opened = true;
      }
      else if (outer > 0)
      {
         opened = true;   // (only the scope of the class around: closed as the one scope)
         outer = 0;
      }
      // (a function of a namespace defined outside of it: QByteArray QPdf::generatePath (const
      // QPainterPath & path, const QTransform & matrix, PathFlags flags) - the types of the namespace)
      if (! opened && cls == nullptr && cmm_lib_main != "" && context != nullptr)
         if (CmmNamespace * ns = context->toNamespace ())
         {
            bool open = false;
            for (int k = 0; k < display.size (); k ++)
               if (display.get (k) == ns) open = true;
            if (! open)
            {
               openScope (ns);
               opened = true;
            }
         }
   }
   params_scope.add (opened);
   params_scope_outer.add (outer);
}

/* A::B::B (const B & o) - QTextFrame::iterator::iterator (const iterator & other) of
   qtextobject.cpp: the qualified name of the constructor, its parameters see the types of B */
void CmmCompiler::on_open_constructor_declaration (CmmConstructorDecl * item)
{
   CmmItem * ts = item->type_spec;
   if (ts != nullptr && ts->toDeclSpec () != nullptr) ts = ts->toDeclSpec ()->type_spec;
   CmmExpr * e = ts != nullptr ? ts->toExpr () : nullptr;
   ctor_params_name = e != nullptr ? e->toName () : nullptr;
}

void CmmCompiler::on_open_ctor_params (CmmConstructorDeclarator * decl)
{
   CmmName * name = ctor_params_name;
   ctor_params_name = nullptr;
   open_params_scope (name);
   param_depth ++;
}

void CmmCompiler::on_close_ctor_params (CmmConstructorDeclarator * decl)
{
   on_close_function_params (nullptr);
}

void CmmCompiler::on_close_function_params (CmmFunctionDeclarator * decl)
{
   param_depth --;
   if (params_scope.size () == 0) return;
   bool opened = params_scope.last ();
   params_scope.pop ();
   int outer = params_scope_outer.size () > 0 ? params_scope_outer.last () : 0;
   if (params_scope_outer.size () > 0) params_scope_outer.pop ();
   if (opened) closeScope ();
   for (int k = 0; k < outer; k ++) closeScope ();
}

/* operator T () [const] => T operator_conv_<kod> () [const] - obycejna metoda
   (ve tride i A::operator T () mimo ni); volani vklada lower_conv_operators.
   import.bin (allow_conversion) operator cte beze zmeny (vypis rozhrani Qt). */
void CmmCompiler::convert_conversion_decl (CmmSimpleDecl * d)
{
   if (allow_conversion || d->kind != constructorDecl || d->type_spec == nullptr) return;
   CmmDeclSpec * ds = d->type_spec->toDeclSpec ();
   CmmExpr * spec = d->type_spec;
   if (ds != nullptr) spec = ds->type_spec != nullptr ? ds->type_spec->toExpr () : nullptr;
   if (spec == nullptr) return;
   CmmCompoundName * cn = nullptr;
   CmmSpecialFuction * sf = nullptr;
   if (spec->kind == specialName)
      sf = spec->toSpecialFuction ();
   else if (spec->kind == compoundName)
   {
      cn = spec->toCompoundName ();
      if (cn->right != nullptr && cn->right->kind == specialName) sf = cn->right->toSpecialFuction ();
   }
   if (sf == nullptr || sf->conv == nullptr || sf->conv->type_spec == nullptr) return;
   CmmConstructorDeclarator * cd = d->declarator != nullptr ? d->declarator->toConstructorDeclarator () : nullptr;
   if (cd == nullptr) return;

   // jmeno podle typu vysledku: operator int => operator_conv_i, const char * => operator_conv_Pc
   string ptrs = "";
   if (sf->conv->ptr_spec != nullptr)
      for (CmmPtrSpecifier * p = sf->conv->ptr_spec->first; p != nullptr; p = p->next)
         if (! p->ref_sprc) ptrs = ptrs + "P";
   string name = "operator_conv_" + ptrs + ov_code (type_from_expr (sf->conv->type_spec), false);

   CmmSimpleName * sn = new CmmSimpleName;
   sn->kind = simpleName;
   sn->id = name;
   copy_location (sn, sf);
   CmmBasicDeclarator * bd = new CmmBasicDeclarator;
   bd->kind = basicDeclarator;
   copy_location (bd, sf);
   if (cn != nullptr)
   {
      cn->right = sn;        // A::operator_conv_i
      cn->constructor_flag = false;
      bd->qual_name = cn;
   }
   else
      bd->qual_name = sn;

   CmmFunctionDeclarator * fd = new CmmFunctionDeclarator;
   fd->kind = functionDeclarator;
   copy_location (fd, cd);
   fd->inner_declarator = bd;
   fd->parameters = cd->parameters;
   fd->a_const = cd->a_const;
   fd->a_noexcept = cd->a_noexcept;
   fd->noexcept_expr = cd->noexcept_expr;
   fd->exception_spec = cd->exception_spec;
   CmmDeclarator * top = fd;
   if (sf->conv->ptr_spec != nullptr)
      for (CmmPtrSpecifier * p = sf->conv->ptr_spec->first; p != nullptr; p = p->next)
         if (p->ref_sprc)
         {
            CmmReferenceDeclarator * r = new CmmReferenceDeclarator;
            r->kind = referenceDeclarator;
            copy_location (r, p);
            r->cv_spec = p->cv_spec;
            r->inner_declarator = top;
            top = r;
         }
         else
         {
            CmmPointerDeclarator * q = new CmmPointerDeclarator;
            q->kind = pointerDeclarator;
            copy_location (q, p);
            q->cv_spec = p->cv_spec;
            q->inner_declarator = top;
            top = q;
         }

   if (ds != nullptr)
   {
      ds->type_spec = sf->conv->type_spec;
      ds->constructor_flag = false;
   }
   else
      d->type_spec = sf->conv->type_spec->toExpr ();
   d->type_spec->constructor_flag = false;
   d->declarator = top;
   d->kind = simpleDecl;
}

/* names of an expression that are not bound yet and name the declaration decl */
class SelfNames : public TreeIfc
{
public:
   CmmSimpleDecl * decl;
   void add (string name, CmmBasic * value) override { visit (value); }
   void visit (CmmBasic * b)
   {
      if (b == nullptr) return;
      if (CmmSimpleName * n = b->toSimpleName ())
      {
         if (n->item_decl == nullptr && n->id == decl->item_name)
         {
            n->item_decl = decl;
            n->item_type = decl->item_type;
         }
         return;
      }
      b->subitems (this);
   }
};

void CmmCompiler::on_simple_item (CmmSimpleDecl * simple_item_base)
{
   // grm: parametr je spolecny predek (CmmBasic), hook se pouziva i pro CmmConstructorDecl;
   // vsechna volani jsou z pravidel typu CmmSimpleDecl
   CmmSimpleDecl * simple_item = simple_item_base->toSimpleDecl ();
   // cout << "ON SIMPLE ITEM " << endl;
   range_auto_type (simple_item);   // for (x : s) => __cm_auto & cm_r1 = s; - trida podle typu s
   convert_conversion_decl (simple_item);   // operator T () => T operator_conv_<kod> ()
   if (lib_decl_depth == 0)   // (library header: the pointer to a member stays - size of the member, cpp-lib.cc)
      simple_item->declarator = fix_member_pointer (simple_item->declarator);   // int (T::*mf) (int)
   CmmItem * type_spec = simple_item->type_spec;
   
   CmmDeclarator * declarator = simple_item->declarator;

   // a source of C: struct T data [32] = {0}; outside of a function - an array of structures
   // filled with zeros, as without the initializer (the 0 is not the argument of a constructor)
   if (func_depth == 0 && cmm_lib_main.length () > 2 && cmm_lib_main.substr (cmm_lib_main.length () - 2) == ".c" &&
       declarator != nullptr && declarator->toArrayDeclarator () != nullptr &&
       simple_item->init != nullptr && simple_item->init->value != nullptr)
      if (CmmInitList * zl = simple_item->init->value->toInitList ())
         if (zl->first != nullptr && zl->first->next == nullptr)
            if (CmmInitSimple * zs = zl->first->toInitSimple ())
               if (zs->inner_expr != nullptr && zs->inner_expr->kind == intValue && zs->inner_expr->toIntValue () != nullptr &&
                   zs->inner_expr->toIntValue ()->value == "0")
               {
                  bool cls_type = false;
                  if (CmmExpr * te = type_spec != nullptr ? type_spec->toExpr () : nullptr)
                     if (te->item_decl != nullptr && (te->item_decl->toClass () != nullptr ||
                         (te->item_decl->toTypedef () != nullptr && class_of_type (te->item_decl->toTypedef ()->item_type) != nullptr)))
                        cls_type = true;
                  if (cls_type) simple_item->init = nullptr;
               }

   if (declarator->kind != functionDeclarator)
   {
      // type_spec->constructor_flag = false;
      // type_spec->destructor_flag = false;
      // cout << "clear constructor_flag" << endl;
   }
   else if (declarator->toFunctionDeclarator()->inner_declarator->kind == emptyDeclarator)
   {
      // clear constructor_flag when declaration only starts with class name
      // type_spec->constructor_flag = false;
      // type_spec->destructor_flag = false;
      // cout << "clear constructor_flag (2)" << endl;
   }

   // is it function
   CmmFunctionDeclarator * func_spec = get_function_declarator (declarator);

   // cecko: int (* f) (int) - ukazatel na funkci je promenna, ne funkce
   if (func_spec != nullptr && func_spec->inner_declarator != nullptr &&
       func_spec->inner_declarator->kind == nestedDeclarator)
   {
      bool ptr = false;
      for (CmmDeclarator * d = func_spec->inner_declarator; d != nullptr; d = d->inner_declarator)
         if (d->kind == pointerDeclarator || d->kind == referenceDeclarator)
            ptr = true;
      if (ptr)
         func_spec = nullptr;
   }

   if (func_spec != nullptr)
   {
      // cout << "FUNCTION SPEC" << simple_item->item_name << endl;
      if (all_value_parameters (func_spec)) // !?
      {
         // variable with constructor parameters
         simple_item->construction_list = value_parameters (func_spec);
         func_spec->all_values = true;
      }
      else
      {
         // fuction declaration
         // cout << "FUNCTION DECLARATION " << simple_item->item_name << endl;
         simple_item->is_function = true;
         simple_item->func_spec = func_spec;
         simple_item->func_params = func_spec->parameters;
      }
   }
   else
   {
      // variable with initialization block
   }

   // explicitni instance template double sq <double> (double); (bod 7.19) - deklarace zustava vzorem
   if (lib_decl_depth > 0) { }   // library header: no instances
   else
   if (func_spec != nullptr && tpl_function_explicit (simple_item, declarator)) { }
   else
   // uplna specializace template <> int code <double> (double x): funkce instance code_double
   if (func_spec != nullptr && tpl_function_specialization (simple_item, declarator))
      tpl_spec_decl = simple_item;

   // name and source location
   clear_declarator (declarator);
   copy_declarator_name (simple_item, declarator);
   copy_declarator_location (simple_item, declarator);

   CmmName * qual_name = nullptr;
   if (type_spec->constructor_flag || type_spec->destructor_flag)
   {
      qual_name = simple_item->type_spec->toName();
      // inline T::T (...) : ... { } - the name is inside the specifiers. (The definition was not
      // joined with its class and was not compiled: QPenPrivate::QPenPrivate of qpen.cpp.)
      if (qual_name == nullptr)
         if (CmmDeclSpec * ds = simple_item->type_spec->toDeclSpec ())
            if (ds->type_spec != nullptr) qual_name = ds->type_spec->toName ();
   }
   else
   {
      qual_name = get_declarator_name (declarator);
   }

   if (qual_name != nullptr && qual_name->kind == compoundName)
   {
      CmmCompoundName * compound_name = qual_name->toCompoundName(); 
      CmmName * context_name = compound_name->left;
      CmmDecl * context_decl = context_name->item_decl;
      if (context_decl != nullptr && context_decl->kind == classDecl)
      {
         CmmClass * cls = context_decl->toClass ();
         // (--lib-headers: a full specialization declared and then defined - template <> struct
         // QListSpecialMethods <QString>; - the name gives the declaration: its definition)
         if (cls != nullptr && cmm_lib_main != "" && lib_decl_depth > 0 && cls->members == nullptr && cls->full_class != nullptr)
            cls = cls->full_class;
         if (cls != nullptr && cls != get_class ())
         {
            simple_item->item_origin = cls;
            simple_item->item_label = cls->item_name + "::" + get_short_name (compound_name->right);
         }
         if (cls != nullptr)
         {
            cls->implementation_list.add (simple_item);
            simple_item->method_implementation = true;
            simple_item->outer_class = cls;
            // --lib-headers: T::T (..., Flags f), T::f (Mode m) - types of the class named without
            // the class in the parameters (they were read before the class was known): the
            // parameter had no type, the function no symbol and it was not compiled
            if (cmm_lib_main != "")
               lib_member_param_types (simple_item, cls);
            // static jen v deklaraci ve tride (int A::twice (int x) { ... }): definice je take staticka,
            // jinak volani a.twice (0) predava this (2026-12-10)
            if (cls->members != nullptr && ! is_static_decl (simple_item))
               for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
                  if (CmmSimpleDecl * m = item->toSimpleDecl ())
                     if (m->item_name == get_short_name (compound_name->right) && is_static_decl (m) &&
                         (m->is_function || is_func_decl (m)))
                     {
                        cm_static_impls.store (simple_item, true);   // is_static_decl
                        break;
                     }

         }
      }
   }

   // type
   simple_item->item_type = declared_type (simple_item->type_spec, declarator);
   simple_item->template_instance = get_template_instance (simple_item->type_spec);

   // constructor
   // if (type_spec->constructor_flag)
   if (simple_item->kind == constructorDecl)
   {
      simple_item->is_constructor = true;
      simple_item->item_name = "(constructor)" + get_constructor_name (type_spec);
      copy_location (simple_item, type_spec);
   }

   // destructor
   if (type_spec->destructor_flag)
   {
      simple_item->is_destructor = true;
      simple_item->item_name = '~' + get_constructor_name (type_spec);
      copy_location (simple_item, type_spec);
   }
   
   if (CmmDeclSpec * decl_spec = type_spec->toDeclSpec ())
   {
       if (decl_spec->a_virtual) 
          simple_item->is_virtual = true;
   }

   // the declared name is new: an owner found by the lookup of the same identifier
   // (QRadioButton * lower in a QGroupBox block finds QWidget::lower) does not apply
   // (c2cpp printed QRadioButton * group->lower;)
   if (qual_name != nullptr && qual_name->kind == simpleName)
      qual_name->item_owner = nullptr;

   // enter identifier into scope
   if (simple_item->item_origin != nullptr)
      openScope (simple_item->item_origin);
   
   // --lib-headers: a function of a namespace defined outside of it (QByteArray QPdf::generatePath
   // (...) { } of qpdf.cpp) is a function of that namespace - its symbol has the namespace
   CmmScope * ns_scope = nullptr;
   if (! parameter_item && simple_item->item_origin == nullptr && cmm_lib_main != "" && func_depth == 0 &&
       (simple_item->is_function || is_func_decl (simple_item)))
      ns_scope = origin_outer_scope (simple_item);
   if (ns_scope != nullptr) openScope (ns_scope);
   if (! parameter_item)
      enter (simple_item); // cecko: parametr sem ne - prepsal by globalni promennou se stejnym jmenem
   custom_attributes (simple_item);
   if (ns_scope != nullptr) closeScope ();
   
   if (simple_item->item_origin != nullptr)
      closeScope ();

   // color and mark position in source editor
   if (simple_item->is_function)
   {
      selectColor (simple_item, "functionColors");
      selectIcon (simple_item, "function");
   }   
   else
   {
      selectColor (simple_item, "variableColors");
      selectIcon (simple_item, "variable");
   }
   markDefn (simple_item);

   // function parameters
   if (simple_item->is_function)
   {
      // func_spec = get_function_declarator (declarator);
      openScope (simple_item);
      enter_parameters (simple_item);
      closeScope ();
   }
   else if (CmmItemSect * params = constructor_parameters (simple_item))
   {
      // cecko: konstruktor T (int a) - parametry do rozsahu konstruktoru
      openScope (simple_item);
      enter_parameter_list (params);
      closeScope ();
   }

   // CmmClass * cls = simple_item->outer_class;
   CmmClass * cls = convClass (simple_item->item_context);
   // (library header: the virtual tables of C++ classes are computed by cpp-lib.cc; a table of
   // C-- must not be made for them nor for the classes of C-- derived from them)
   if (cls != nullptr && lib_decl_depth == 0)
   {
       search_original_method (cls, simple_item); // check if method is already virtual
       if (simple_item->virtual_method) // already known virtual method
       {
          cls->virtual_methods.change (simple_item->virtual_index, simple_item);
       }
       else if (simple_item->is_virtual && ! simple_item->virtual_method) // new virtual method
       {
          simple_item->virtual_method = true;
          simple_item->virtual_index = cls->virtual_count;
             
          cls->virtual_count = cls->virtual_count + 1;
          cls->virtual_methods.add (simple_item);
       }
   }
            
   #if 0
   // variable initialization
   if (!simple_item->is_function)
   {
      cls = simple_item->item_context;
      if (dynamic_cast <Class * > (CmmClass * cls))
         cls->init_list->append (simple_item);
   }
   #endif

   // (--lib-headers: also extern "C" void qt_addObject (QObject * object) { ... } of the compiled source)
   // (not the members of a class declared inside extern "C" { } - QPNGImageWriter of
   // qpnghandler.cpp: the linkage of C does not apply to them)
   if ((lib_decl_depth > 0 || cmm_lib_main != "") && extern_c_depth > 0 && simple_item->is_function &&
       (get_class () == nullptr || lib_decl_depth > 0) && simple_item->outer_class == nullptr)
      cmm_lib_c_linkage.store (simple_item, true);
   // (the compiled source is a source of C - ../cminirt/cminirt.c: the functions its headers
   // declare are functions of C, also those it defines itself after their first call)
   if (cmm_lib_main.length () > 2 && cmm_lib_main.substr (cmm_lib_main.length () - 2) == ".c" && simple_item->is_function)
      cmm_lib_c_linkage.store (simple_item, true);
   // (--lib-headers: also the built-in headers are library headers - memcpy, isdigit are functions of C)
   if (lib_decl_depth > 0 && cmm_sys_include != "" && simple_item->is_function && get_class () == nullptr)
   {
      string file = recallFileName (simple_item->src_file);
      if (file.length () > cmm_sys_include.length () && file.substr (0, cmm_sys_include.length ()) == cmm_sys_include)
         cmm_lib_c_linkage.store (simple_item, true);
   }
   // TreeItem * node = new TreeItem (node, txt); - a local variable is declared already in its
   // own value (the name was not bound: "Unknown variable node")
   if (func_depth > 0 && lib_decl_depth == 0 && ! simple_item->is_function && simple_item->init != nullptr &&
       simple_item->item_name != "" && ! in_template_pattern ())
   {
      SelfNames self;
      self.decl = simple_item;
      self.visit (simple_item->init);
   }
   // operator+ => operator_add, nepojmenovane parametry metod (bod 7.3, drive pruchod operators)
   if (! in_template_pattern () && ! in_cpp_extern ())
      parser_operator_decl (simple_item);
   // skupina pretizenych funkci (bod 7.4); extern "C" / "C++" - jmeno se nemeni
   if (! in_template_pattern ())
      // (a member of a class of the compiled source inside extern "C" { } is overloaded as
      // any other: QPNGImageWriter::writeImage of qpnghandler.cpp)
      parser_overload_decl (simple_item, in_extern_language () &&
                                         ! (cmm_lib_main != "" && lib_decl_depth == 0 && extern_cpp_depth == 0 &&
                                            (get_class () != nullptr || simple_item->outer_class != nullptr)));
   // implicitni hodnoty mezi deklaracemi, T x (a) s prevodnim konstruktorem (bod 7.5)
   // (--lib-headers: a function of the source with its prototype in a header - string_list
   // gcc_options (string gcc = "", bool defs = false); in opt.h - takes the values of the prototype)
   if (! in_template_pattern () && in_cpp_extern () && cmm_lib_main != "" && lib_decl_depth > 0 &&
       extern_cpp_depth == 0 && class_stack.size () == 0)
      parser_defaults_decl (simple_item);
   if (! in_template_pattern () && ! in_cpp_extern ())
   {
      parser_defaults_decl (simple_item);
      parser_conversion_decl (simple_item);
      sema_conv_node (simple_item);   // int k = a; s operator int () (bod 7.7)
      parser_check_node (simple_item, current_function ());   // typ hodnoty (bod 7.8)
   }
   // --lib-headers: friend T * f (C *); in a class of a header with no other declaration of f
   // (friend QWidgetData * qt_qwidget_data (QWidget * widget); in QWidget, called by
   // qwindowsurface_x11.cpp - C++ finds it by its argument): the name is known in the scope
   // around the class too
   if (cmm_lib_main != "" && lib_decl_depth > 0 && class_stack.size () > 0 && ! in_template_pattern () &&
       pending_template == nullptr && (simple_item->is_function || is_func_decl (simple_item)) &&
       simple_item->item_name != "" && simple_item->body == nullptr && lib_in_friend ())
   {
      CmmScope * outer = simple_item->item_context;
      for (int guard = 0; outer != nullptr && outer->toClass () != nullptr && guard < 20; guard ++) outer = outer->item_context;
      if (outer != nullptr && outer != simple_item->item_context && ! outer->item_dict.contains (simple_item->item_name))
         outer->item_dict.store (simple_item->item_name, simple_item);
   }
   // --lib-headers: a variable of a function of the source that is never named again (static
   // QGlobalStaticDeleter <TYPE> cleanup (this_NAME); of Q_GLOBAL_STATIC): its class is
   // constructed and destroyed - the bodies of its constructors and destructor are read
   if (cmm_lib_main != "" && cmm_imacros != "" && lib_decl_depth == 0 && func_depth > 0 && ! in_template_pattern () &&
       ! simple_item->is_function && simple_item->item_type != nullptr)
      if (CmmClass * vc = class_of_type (simple_item->item_type))
         if (! lib_wanted_class_set.contains (vc))
         {
            lib_wanted_class_set.store (vc, true);
            lib_wanted_classes.add (vc);
         }

   custom_simple_item (simple_item);
}

/* cecko: destruktor (~T (); ve tride: deklarace s typem ~T, bitNotExpr) */
static bool is_dtor_like (CmmItem * item)
{
   CmmSimpleDecl * d = item == nullptr ? nullptr : item->toSimpleDecl ();
   return d != nullptr && (d->is_destructor || (d->item_name != "" && d->item_name [0] == '~') ||
                           (d->type_spec != nullptr && d->type_spec->kind == bitNotExpr));
}

/* cecko: pocet parametru funkce (bez f (void)) - metoda se stejnym jmenem a jinym poctem
   parametru virtualni metodu baze neprekryva (jen zakryva) */
static int method_param_count (CmmSimpleDecl * decl)
{
   if (decl == nullptr || decl->func_spec == nullptr || decl->func_spec->parameters == nullptr) return -1;
   int cnt = 0;
   for (CmmItem * p = decl->func_spec->parameters->first; p != nullptr; p = p->next)
   {
      CmmSimpleDecl * s = p->toSimpleDecl ();
      if (s != nullptr && s->item_name == "" && s->type_spec != nullptr && s->type_spec->toSimpleType () != nullptr &&
          s->type_spec->toSimpleType ()->a_void)
         continue;
      cnt ++;
   }
   return cnt;
}

void CmmCompiler::search_original_method (CmmClass * cls, CmmSimpleDecl * simple_item)
{
   // virtual_methods obsahuje i zdedene virtualni metody: zadna => neni co prekryt (jinak pruchod
   // vsech predchozich clenu tridy i bazi pro kazdou metodu - kvadraticke u velkych trid)
   if (cls->virtual_methods.size () == 0) return;
   // CmmDecl * decl = searchScope (cls, simple_item->item_name);
   CmmDecl * decl = nullptr;
   bool dtor = is_dtor_like (simple_item); // cecko: ~B prekryva virtualni ~A
   if (cls->members != nullptr)
   {
      /* cecko: pretizene metody - virtualni metodu baze prekryva jen metoda se stejnymi
         typy parametru (ov_signature); jinak prvni metoda se stejnym poctem parametru */
      CmmItem * same_count = nullptr;
      for (CmmItem * item = cls->members->first; item != nullptr && item != simple_item; item = item->next)
         if (dtor ? is_dtor_like (item) : item->item_name == simple_item->item_name)
         {
            CmmSimpleDecl * f = convSimpleDecl (item->toDecl ());
            if (dtor || f == nullptr || ov_signature (f) == ov_signature (simple_item))
            {
               decl = item->toDecl ();
               break;
            }
            if (same_count == nullptr && method_param_count (f) == method_param_count (simple_item))
               same_count = item;
         }
      if (decl == nullptr && same_count != nullptr)
         decl = same_count->toDecl ();
   }

   // !? variable - stop search

   CmmSimpleDecl * func = convSimpleDecl (decl);
   if (func != nullptr && (func->is_function || dtor)) // cecko: destruktor nemusi mit is_function
   {
       if (func->is_virtual && (dtor || method_param_count (func) == method_param_count (simple_item)))
       {
          simple_item->virtual_method = true;
          simple_item->virtual_index = func->virtual_index;
          // simple_item->original_method = func;
       }
   }
   
   if (cls->base_list != nullptr)
   {
      CmmBaseItem * base_item = cls->base_list->first; // !? only first
      if (base_item != nullptr)
      {
          CmmClass * base_cls = convClass (base_item->from_cls->item_decl);
          if (base_cls != nullptr)
          {
              search_original_method (base_cls, simple_item);
          }
      }
   }
}

/******************************** FUNCTION ********************************/

/* the class around the nested class of a method defined outside of it, when its scope is not
   open (asked before the scope of the nested class is opened and after it is closed) */
CmmScope * CmmCompiler::origin_outer_scope (CmmSimpleDecl * decl)
{
   if (cmm_lib_main == "") return nullptr;
   if (decl->item_origin == nullptr)
   {
      // a function of a namespace defined outside of it (QByteArray QPdf::generatePath (...,
      // PathFlags flags) { ... case ClipPath: } of qpdf.cpp): the names of the namespace
      CmmName * fname = get_declarator_name (decl->declarator);
      CmmCompoundName * cn = fname != nullptr ? fname->toCompoundName () : nullptr;
      CmmDecl * qd = cn != nullptr && cn->left != nullptr ? cn->left->item_decl : nullptr;
      CmmNamespace * ns = qd != nullptr ? qd->toNamespace () : nullptr;
      if (ns == nullptr) return nullptr;
      for (int k = 0; k < display.size (); k ++)
         if (display.get (k) == ns) return nullptr;
      return ns;
   }
   CmmClass * cls = decl->item_origin->toClass ();
   CmmClass * around = cls != nullptr && cls->item_context != nullptr ? cls->item_context->toClass () : nullptr;
   if (around == nullptr || around->template_decl != nullptr) return nullptr;
   for (int k = 0; k < display.size (); k ++)
      if (display.get (k) == around || display.get (k) == cls) return nullptr;
   return around;
}

void CmmCompiler::on_open_function (CmmSimpleDecl * simple_item_base)
{
   // grm: parametr je spolecny predek (CmmBasic), hook se pouziva i pro CmmConstructorDecl;
   // vsechna volani jsou z pravidel typu CmmSimpleDecl
   CmmSimpleDecl * simple_item = simple_item_base->toSimpleDecl ();
   if ((attr_weak || attr_ctor) && func_depth == 0 && simple_item != nullptr && isSymbol (LBRACE))
   {
      if (attr_weak) cmm_weak_names.store (simple_item->item_name, true);
      if (attr_ctor) cmm_ctor_names.store (simple_item->item_name, true);
      attr_weak = false;
      attr_ctor = false;
   }
   // library header: the body is skipped and never read
   if (lib_decl_depth > 0 && func_depth == 0 && ! lib_keep_body (simple_item) &&
       (isSymbol (LBRACE) || (isSymbol (COLON) && simple_item->toConstructorDecl () != nullptr)))
   {
      deferred_pending.store (simple_item, true);
      lib_skipped_bodies.store (simple_item, true);
      cmm_lib_inline.store (simple_item, true);   // the code is in the header only (cpp-lib.cc)
      lib_lazy_record (simple_item);              // a header of the program: the body can be read later
      bool raw_free = lib_raw_free_template;   // (set by lib_keep_body above)
      if (lib_tpl_body_wanted (simple_item))
      {
         // a method of a class template: the tokens of its body are kept for the texts of the instances
         InputItem * from = mark ();
         skipRewind ();
         skip_body ();
         InputItem * to = mark ();
         skipRewind ();
         Sequence <string> * tokens = new Sequence <string>;
         for (InputItem * it = from; it != nullptr && it != to; it = it->next_token)
            tokens->add (it->kind == separatorToken ? conv (it->symbol) : it->token_text);   // (++ is one symbol)
         cmm_lib_tpl_bodies.store (simple_item, tokens);
         if (raw_free)
         {
            // a function template (not a method): a pattern is a function with a body - an empty
            // one stands for the tokens (dump.cc writes the tokens into the text of an instance)
            cmm_lib_tpl_raw_free.store (simple_item, true);
            CmmCompoundStat * empty = new CmmCompoundStat;
            empty->src_file = simple_item->src_file; empty->src_line = simple_item->src_line; empty->src_col = simple_item->src_col;
            empty->body = new CmmItemSect;
            simple_item->body = empty;
         }
         return;
      }
      skip_body ();
      return;
   }
   if (defer_body (simple_item))
   {
      CmmDeferredBody * d = new CmmDeferredBody;
      d->decl = simple_item;
      d->init = false;
      d->owner = nullptr;
      d->inst = nullptr;
      for (int k = 0; k < class_stack.size (); k ++) d->chain.add (class_stack.get (k));
      d->pos = mark ();
      deferred.add (d);
      deferred_pending.store (simple_item, true);
      skip_body ();
      return;
   }
   // cecko: i konstruktor (parametry jsou v jeho rozsahu - enter_parameter_list)
   if (simple_item->is_function || constructor_parameters (simple_item) != nullptr)
   {
      if (func_depth == 0 && lib_decl_depth > 0 && cmm_lib_main != "" && tpl_root == nullptr && cmm_lib_kept.contains (simple_item) &&
          is_static_decl (simple_item) && cmm_lib_lazy_file (getTokenFileInx ()))
         lib_kept_program_body = true;
      func_depth ++;
      // function, not variable with initialization block

      // method: open class namespace
      // (a method of a nested class defined outside - QRegExpEngine::Box::set (int bref) uses
      // MaxBackRefs of QRegExpEngine: the class around it first)
      if (CmmScope * around = origin_outer_scope (simple_item))
      {
         openScope (around);
         origin_outer_opened.store (simple_item, true);
      }
      if (simple_item->item_origin != nullptr)
         openScope (simple_item->item_origin);

      CmmSimpleDecl * func = simple_item;
      openRegion (func);
      openScope (func);
      openCompletion (func, /* outside = */ true);
      markOutline (func);
      // scope for local declarations

      CmmScope * local_scope = new CmmScope;
      local_scope->hidden_scope = true;
      registerScope (func, "(local)", local_scope);
      openScope (local_scope);
   }
   custom_open_function (simple_item);
}

void CmmCompiler::on_close_function (CmmSimpleDecl * simple_item_base)
{
   // grm: parametr je spolecny predek (CmmBasic), hook se pouziva i pro CmmConstructorDecl;
   // vsechna volani jsou z pravidel typu CmmSimpleDecl
   CmmSimpleDecl * simple_item = simple_item_base->toSimpleDecl ();
   if (lib_body_skipped (simple_item))
   {
      // library header: only the declaration remains
      deferred_pending.store (simple_item, false);
      lib_skipped_bodies.store (simple_item, false);
      simple_item->a_deferred = false;
      return;
   }
   if (deferred_pending.contains (simple_item) && deferred_pending.get (simple_item)) return;   // telo odlozene (parse_deferred)
   if (simple_item->is_function || constructor_parameters (simple_item) != nullptr)
   {
      // function, not variable with initialization block
      func_depth --;
      if (func_depth == 0) lib_kept_program_body = false;

      closeCompletion (simple_item, /* outside = */ true);
      closeScope ();
      closeScope ();
      closeRegion ();
      
      if (simple_item->item_origin != nullptr)
         closeScope ();
      if (origin_outer_opened.contains (simple_item) && origin_outer_opened.get (simple_item))
      {
         origin_outer_opened.store (simple_item, false);
         closeScope ();
      }
      #if 0
         simple_item->end_of_function = CmmBasic ();
         storeLocation (simple_item->end_of_function);
      #endif
   }
   custom_close_function (simple_item);
   custom_statement (simple_item, simple_item->body);
}

/* cecko: parametr je vyraz (T x (a + 1, 2);) - plain_parameter s prazdnym
   deklaratorem, jehoz "typ" neni typ (type_flag); drive se cekal simpleStat,
   ktery gramatika v seznamu parametru nevytvari */
static CmmExpr * value_parameter (CmmItem * param)
{
   if (param->kind == simpleStat)
      return param->toSimpleStat ()->inner_expr;
   if (CmmSimpleDecl * decl = param->toSimpleDecl ())
      if (decl->declarator != nullptr && decl->declarator->kind == emptyDeclarator &&
          decl->init == nullptr && decl->type_spec != nullptr && ! decl->type_spec->type_flag)
      {
         // X * y, X & y s neznamym X (napr. QMouseEvent * event) je deklarace
         CmmExpr * value = decl->type_spec;
         if (value->kind == mulExpr || value->kind == bitAndExpr)
         {
            CmmExpr * left = value->toBinaryExpr ()->left;
            if (left->toName () != nullptr && left->item_decl == nullptr)
               return nullptr;
         }
         return value;
      }
   return nullptr;
}

bool CmmCompiler::all_value_parameters (CmmFunctionDeclarator * func_spec)
{
   bool result = false;
   CmmItem * param = func_spec->parameters->first;
   if (param != nullptr)
   {
      result = true;
      while (param != nullptr)
      {
         if (value_parameter (param) == nullptr)
         {
            result = false;
         }
         param = param->next;
      }
   }
   return result;
}

Sequence <CmmExpr*> CmmCompiler::value_parameters (CmmFunctionDeclarator * func_spec)
{
   Sequence <CmmExpr*> result;
   for (CmmItem * param = func_spec->parameters->first; param != nullptr; param = param->next)
   {
      CmmExpr * value = value_parameter (param);
      // cecko: (a + 1, 2) - parametr se cte jako jeden vyraz s carkou
      Sequence <CmmExpr*> stack;
      while (value != nullptr && value->kind == commaExpr)
      {
         CmmBinaryExpr * comma = value->toBinaryExpr ();
         stack.push (comma->right);
         value = comma->left;
      }
      if (value != nullptr)
         result.add (value);
      while (stack.size () > 0)
      {
         result.add (stack.last ());
         stack.pop ();
      }
   }
   return result;
}

/* cecko: deklarace parametru - jako on_simple_item, ale parametr se nezapise
   do vnejsiho rozsahu (void f (int & a) prepsal globalni int a [N]);
   do rozsahu funkce ho zapise enter_parameters */
void CmmCompiler::on_parameter_item (CmmSimpleDecl * simple_item)
{
   bool save = parameter_item;
   parameter_item = true;
   on_simple_item (simple_item);
   parameter_item = save;
}

/* cecko: parametry konstruktoru (CmmConstructorDeclarator) */
/* konstruktor (i bez parametru - constructor_parameters pak vraci nullptr) */
bool CmmCompiler::constructor_node (CmmSimpleDecl * decl)
{
   if (decl->toConstructorDecl () != nullptr) return true;
   for (CmmDeclarator * d = decl->declarator; d != nullptr; d = d->inner_declarator)
      if (d->toConstructorDeclarator () != nullptr) return true;
   return false;
}

CmmItemSect * CmmCompiler::constructor_parameters (CmmSimpleDecl * decl)
{
   for (CmmDeclarator * d = decl->declarator; d != nullptr; d = d->inner_declarator)
   {
      if (CmmConstructorDeclarator * c = d->toConstructorDeclarator ())
         return c->parameters;
   }
   return nullptr;
}

void CmmCompiler::enter_parameters (CmmSimpleDecl * func)
{
   // cout << "FUNC PARAMETERS" << endl;
   enter_parameter_list (func->func_spec->parameters);
}

void CmmCompiler::enter_parameter_list (CmmItemSect * parameters)
{
   for (CmmItem * param = parameters->first; param != nullptr; param = param->next)
   {
      if (param->kind == simpleDecl)
      {
         CmmSimpleDecl * simple_item = param->toSimpleDecl ();
         clear_declarator (simple_item->declarator);
         copy_declarator_name (simple_item, simple_item->declarator);
         copy_declarator_location (simple_item, simple_item->declarator);
         
         enter (simple_item);
         selectColor (simple_item, "variableColors");
         markDefn (simple_item);
      }
   }
}

/****************************** DECLARATORS ******************************/

CmmDeclarator * CmmCompiler::get_basic_declarator (CmmDeclarator * declarator)
{
   bool stop = false;
   while (! stop)
   {
      CmmKind kind = declarator->kind;

      if (kind == nestedDeclarator ||
          kind == pointerDeclarator || 
          kind == referenceDeclarator ||
          kind == arrayDeclarator ||
          kind == functionDeclarator)
      {
         declarator = declarator->inner_declarator;
      }
      else if (kind == basicDeclarator && declarator->toBasicDeclarator ()->member_pointer &&
               declarator->inner_declarator != nullptr)
      {
         // typedef void (T::*F) (int); - the name is F (qual_name of this declarator is the class T)
         declarator = declarator->inner_declarator;
      }
      else
      {
         stop = true;
      }
   }
   return declarator;
}

CmmFunctionDeclarator * CmmCompiler::get_function_declarator (CmmDeclarator * declarator)
{
   bool stop = false;
   while (! stop)
   {
      CmmKind kind = declarator->kind;

      if (kind == nestedDeclarator ||
          kind == pointerDeclarator || 
          kind == referenceDeclarator ||
          kind == arrayDeclarator )
          // NO functionDeclarator)
      {
         declarator = declarator->inner_declarator;
      }
      else
      {
         stop = true;
      }
   }

   CmmFunctionDeclarator * result = nullptr;
   if (declarator->kind == functionDeclarator)
      result = declarator->toFunctionDeclarator();
   return result;
}

string CmmCompiler::get_constructor_name (CmmItem * type_spec)
{
   string result = "";
   CmmItem * decl = type_spec->item_decl;
   // explicit T (int *); inline T (); - the name is inside the specifiers. (The declaration had
   // the name "(constructor)": a definition T::T (int *) { } outside of the class was not
   // found for it and was not compiled.)
   if (decl == nullptr)
      if (CmmExpr * te = type_spec->toExpr ())
         if (CmmDeclSpec * ds = te->toDeclSpec ())
            if (ds->type_spec != nullptr)
            {
               decl = ds->type_spec->item_decl;
               if (decl == nullptr)
                  if (CmmCompoundName * cn = ds->type_spec->toCompoundName ())
                     if (cn->right != nullptr) decl = cn->right->item_decl;
            }
   if (decl == nullptr)
   {
      #if 0
      if (type_spec->kind == compoundName)
      {
         decl = type_spec->toCompoundName()->left->item_decl;
      }
      #endif
   }
   if (decl != nullptr)
   {
      result = decl->item_name;
   }
   return result;
}

CmmName * CmmCompiler::get_declarator_name (CmmDeclarator * declarator)
{
   CmmName * result = nullptr;
   if (declarator != nullptr)
   {
      declarator = get_basic_declarator (declarator);
      if (declarator->kind == basicDeclarator)
      {
         result = declarator->toBasicDeclarator()->qual_name;
      }
   }
   return result;
}

CmmTemplateInstance * CmmCompiler::get_template_instance (CmmType * type_spec)
{
   // if (type_spec->toName () != nullptr) cout << "get_template_instance " << type_spec->type_name () << endl;
   // if (type_spec->toName () != nullptr) cout << "get_template_instance " << get_short_name (type_spec->toName ())<< endl;
   CmmTemplateInstance * result = nullptr;
   if (type_spec != nullptr)
   {
      result = type_spec->template_instance;
      /*
      CmmTemplateName * template_name = type_spec->toTemplateName ();
      if (template_name != nullptr)
      {
          result = template_name->template_instance;
          // assert (result != nullptr);
          if (result != nullptr) cout << "get_template_instance result" << result->key << endl;
      }
      */
   }
   return result;
}

/*
CmmTemplateInstance * CmmCompiler::get_template_instance (CmmDeclarator * declarator)
{
   CmmTemplateInstance * result = nullptr;
   if (declarator != nullptr)
   {
      declarator = get_basic_declarator (declarator);
      if (declarator->kind == basicDeclarator)
      {
         CmmName * qual_name = declarator->toBasicDeclarator()->qual_name;
         if (qual_name != nullptr && qual_name->kind == templateName)
         {
             result = qual_name->toTemplateName ()->template_instance;
             assert (result != nullptr);
             cout << "get_template_instance " << result->key << endl;
         }
      }
   }
   return result;
}
*/

void CmmCompiler::copy_declarator_name (CmmDecl * target, CmmDeclarator * declarator)
{
   if (declarator != nullptr)
   {
      declarator = get_basic_declarator (declarator);
      if (declarator->kind == basicDeclarator)
      {
         target->item_name = get_short_name (declarator->toBasicDeclarator()->qual_name);
      }
      else
      {
         target->item_name = "";
      }
   }
}

void CmmCompiler::copy_declarator_location (CmmDecl * target, CmmDeclarator * declarator)
{
   if (declarator != nullptr)
   {
      declarator = get_basic_declarator (declarator);
      if (declarator->kind == basicDeclarator)
         copy_name_location (target, declarator->toBasicDeclarator()->qual_name);
   }
}

void CmmCompiler::clear_declarator (CmmDeclarator * declarator)
{
   if (declarator != nullptr)
   {
      declarator = get_basic_declarator (declarator);
      if (declarator->kind == basicDeclarator)
         clear_declaration (declarator->toBasicDeclarator()->qual_name);
   }
}

string CmmCompiler::get_type_description (CmmType * type)
{
    string result = "";
    bool stop = false;
    
    while (! stop && type != nullptr)
    {
       CmmKind kind = type->kind;

       if (kind == nestedDeclarator)
       {
          type = type->toNestedDeclarator()->inner_declarator;
       }
       /*
       else if (kind == basicDeclarator)
       {
          type = type->toBasicDeclarator()->type_from;
       }
       */
       else if (kind == pointerDeclarator)
       {
          type = type->toPointerDeclarator()->inner_declarator;
          result = result + " *";
       }
       else if (kind == referenceDeclarator)
       {
          type = type->toReferenceDeclarator()->inner_declarator;
          result = result + " &";
       }
       else if (kind == arrayDeclarator)
       {
          type = type->toArrayDeclarator()->inner_declarator;
          result = result + " []";
       }
       else if (kind == functionDeclarator)
       {
          type = type->toFunctionDeclarator()->inner_declarator;
          result = result + " ()";
       }
       else if (CmmSimpleType * spec = type->toSimpleType ())
       {
          string text = "simple type";
          
          if (spec->a_int)
             text = "int";
          
          if (spec->a_long)
             text = "long";

          if (spec->a_float)
             text = "float";
          
          if (spec->a_double)
             text = "double";
          
          if (spec->a_bool)
             text = "bool";
          
          if (spec->a_signed)
             text = "signed " + text;
          
          if (spec->a_unsigned)
             text = "unsigned " + text;
          
          if (result == "")
              result = text;
          else
              result = text + " " + result;
          
          stop = true;
       }
       else if (kind == enumDecl)
       {
          CmmEnum * decl = type->toEnum ();
          result = "enum " + decl->item_qual + " " + result;
       }
       else if (kind == classDecl)
       {
          CmmClass * decl = type->toClass ();
          result = "class " + decl->item_qual + " " + result;
          stop = true;
       }
       else if (CmmName * named_type = type->toName ())
       {
          string text = get_name (named_type);
          if (result == "")
             result = text;
          else
             result = text + " " + result;
          stop = true;
       }
       else if (CmmSimpleDecl * decl = type->toSimpleDecl ())
       {
          result = "unknown " + decl->item_qual + " " + result;
          stop = true;
       }
       else if (CmmDecl * decl = type->toDecl ())
       {
          result = "DECLARATION " + decl->item_qual + " " + result;
          stop = true;
       }
       else
       {
          stop = true;
          result = "stop " + kind_to_str (kind) + " " + result;
       }
    }

   return result;
}

/********************************* TYPES **********************************/

void CmmCompiler::on_type_name (CmmTypename * expr)
{
   expr->type_flag = true;
   expr->item_type = expr->qual_name->item_type;
}

void CmmCompiler::on_const_specifier (CmmConstSpecifier * expr)
{
   expr->type_flag = true;

   #if 0
   expr->type = copy->copy (expr->param->item_type);
   expr->type->type_const = true;
   #endif
}

void CmmCompiler::on_volatile_specifier (CmmVolatileSpecifier * expr)
{
   expr->type_flag = true;
   #if 0
   expr->type = copy->copy (expr->param->item_type);
   expr->type->type_volatile = true;
   #endif
}

void CmmCompiler::on_middle_decl_specifier (CmmDeclSpec * expr)
{
   remember_destructor = true;
}

void CmmCompiler::on_decl_specifier (CmmDeclSpec * expr)
{
   expr->type_flag = true;
   expr->constructor_flag = expr->type_spec->constructor_flag;
   expr->destructor_flag = expr->type_spec->destructor_flag;
   // cecko: constexpr int N = 4; => const int (konstanta v C, velikost pole); u funkce
   // (constexpr int f () => const int f () - neskodne); konstruktor (jmeno tridy) beze zmeny
   if (expr->a_constexpr && ! expr->constructor_flag && ! expr->destructor_flag &&
       expr->type_spec->kind != specialName &&   // constexpr operator int () const
       expr->type_spec->toConstSpecifier () == nullptr)
   {
      CmmConstSpecifier * c = new CmmConstSpecifier;
      c->kind = constSpec;
      c->type_spec = expr->type_spec;
      c->type_flag = true;
      copy_location (c, expr->type_spec);
      expr->type_spec = c;
   }
}

void CmmCompiler::on_simple_type (CmmSimpleType * expr)
{
   expr->type_flag = true;
   // cecko: samotne unsigned / signed => unsigned int / signed int
   if ((expr->a_signed || expr->a_unsigned) && ! expr->a_short && ! expr->a_long && ! expr->a_char)
      expr->a_int = true;
   #if 0
   result type = get_type_spec (expr);
   expr->item_type = type;
   copy_location (type, expr);
   copy_style (type, expr);
   custom_type_specifiers (expr, type);
   #endif
}

void CmmCompiler::check_type (CmmBasic * basic)
{
    if (basic != nullptr)
    {
        CmmKind kind = basic->kind;
        bool ok = kind == simpleType ||
                  kind == simpleName ||
                  kind == compoundName ||
                  kind == globalName ||
                  kind == pointerDeclarator ||
                  kind == referenceDeclarator ||
                  kind == functionDeclarator ||
                  kind == arrayDeclarator ||
                  kind == pointerDeclarator ||
                  kind == namespaceDecl || // !?
                  kind == classDecl ||
                  kind == enumDecl ||
                  kind == typedefDecl ||
                  kind == specialName || // cecko: konverzni operator operator T () (import.bin)
                  // library header: std::map <K, V> without a declaration, typename T::iterator
                  ((kind == templateName || kind == typeName) && lib_decl_depth > 0);
        if (! ok) 
        {
            error ("Invalid type: " + kind_to_str  (basic->kind));
        }
    }
}

CmmType * CmmCompiler::type_from_decl (CmmDecl * decl)
{
   CmmType * result = decl;
   
   if (decl != nullptr)
   {
      CmmSimpleDecl * simple_item = decl->toSimpleDecl ();
      if (simple_item != nullptr)
      {
         result = simple_item->item_type; // declaration --> type
      }
      // cecko: polozka vyctu => typ vycet (A::X, QEvent::EnabledChange)
      if (CmmEnumItem * ei = decl->toEnumItem ())
      {
         CmmScope * en = ei->item_context;
         result = en != nullptr && en->toEnum () != nullptr ? (CmmType *) en->toEnum () : nullptr;
      }
   }

   while (result != nullptr && result->kind == typedefDecl)
   {
      result = result->toTypedef ()->item_type; 
   }
   
   check_type (result);
   
   return result;
}

CmmType * CmmCompiler::type_from_expr (CmmItem * expr)
{
   CmmType * result = nullptr;

   // cecko: static T, const T, ... => T (jinak deklarace se specifikatory nemaji typ)
   while (expr != nullptr)
   {
      if (CmmDeclSpec * spec = expr->toDeclSpec ())
         expr = spec->type_spec;
      else if (CmmConstSpecifier * c = expr->toConstSpecifier ())
         expr = c->type_spec;
      else if (CmmVolatileSpecifier * v = expr->toVolatileSpecifier ())
         expr = v->type_spec;
      // typename QVector <QString>::const_iterator it (in an instance: the named type;
      // without it the variable had no type and *it chose a wrong overload)
      else if (expr->toExpr () != nullptr && expr->toExpr ()->toTypename () != nullptr &&
               expr->toExpr ()->toTypename ()->qual_name != nullptr && ! in_template_pattern ())
         expr = expr->toExpr ()->toTypename ()->qual_name;
      else
         break;
   }

   if (expr != nullptr)
   {
      if (CmmName * qual_name = expr->toName ())
      {
         CmmDecl * decl = qual_name->item_decl;
         if (decl != nullptr)
         {
            result = type_from_decl (decl);
         }
         else
         {
            result = qual_name;
         }
      }
      
      else if (CmmSimpleType * type_spec = expr->toSimpleType ())
      {
         result = type_spec;
      }
   }
   
   // --lib-headers: QFlags <E> (Qt::Alignment, ...) is one int with inline operators only -
   // the compiled source works with it as with an int (flags |= x, flags & x)
   if (cmm_lib_main != "" && result != nullptr)
   {
      CmmClass * fc = result->toClass ();
      if (fc == nullptr)
         if (CmmName * rn = result->toName ()) fc = convClass (rn->item_decl);
      if (fc != nullptr && fc->item_name == "QFlags" && cmm_lib_file (fc->src_file))
      {
         cmm_lib_qflags = fc;
         result = intType;
      }
   }

   check_type (result);
   return result;
}

/* cecko: const v typu deklarace (const T, static const T ...) */
static bool type_spec_const (CmmItem * expr)
{
   for (int guard = 0; expr != nullptr && guard < 20; guard ++)
   {
      if (expr->toConstSpecifier () != nullptr) return true;
      if (CmmDeclSpec * spec = expr->toDeclSpec ()) expr = spec->type_spec;
      else if (CmmVolatileSpecifier * v = expr->toVolatileSpecifier ()) expr = v->type_spec;
      else return false;
   }
   return false;
}

/* cecko: deklarator obsahuje ukazatel nebo referenci */
static bool declarator_indirect (CmmDeclarator * d)
{
   for (int guard = 0; d != nullptr && guard < 100; guard ++)
   {
      if (d->kind == pointerDeclarator || d->kind == referenceDeclarator) return true;
      d = d->inner_declarator;
   }
   return false;
}

/* cecko: typ deklarace - const T * p => ukazatel na const T (ConstSpecifier s typem T);
   const T x (bez ukazatele / reference) => T jako drive (const na nejvyssi urovni typ
   nemeni) */
CmmType * CmmCompiler::declared_type (CmmItem * type_spec, CmmDeclarator * declarator)
{
   CmmType * init_type = type_from_expr (type_spec);
   if (init_type != nullptr && declarator_indirect (declarator) && type_spec_const (type_spec))
   {
      CmmConstSpecifier * c = new CmmConstSpecifier;
      c->kind = constSpec;
      c->type_spec = init_type;
      c->type_flag = true;
      copy_location (c, type_spec);
      init_type = c;
   }
   return get_declarator_type (init_type, declarator);
}

CmmType * CmmCompiler::get_declarator_type (CmmType * init_type, CmmDeclarator * declarator)
{
   CmmType * result = init_type;
   if (declarator != nullptr)
   {
      if (declarator->kind == pointerDeclarator)
      {
         CmmPointerDeclarator * compound = declarator->toPointerDeclarator ();
         compound->type_from = init_type;
         result = compound;
      }
      
      if (declarator->kind == referenceDeclarator)
      {
         CmmReferenceDeclarator * compound = declarator->toReferenceDeclarator ();
         compound->type_from = init_type;
         result = compound;
      }

     if (declarator->kind == arrayDeclarator)
     {
        CmmArrayDeclarator * compound = declarator->toArrayDeclarator ();
        compound->type_from = init_type;
        result = compound;
     }
     
     if (declarator->kind == functionDeclarator)
     {
        if (! all_value_parameters (declarator->toFunctionDeclarator()))
        {
           CmmFunctionDeclarator * compound = declarator->toFunctionDeclarator ();
           compound->type_from = init_type;
           result = compound;
        }
     }

      #if 0
      if (last != nullptr)
      {
         result->gpu_global = last->gpu_global;
      }
      #endif

      // set type_from for inner declarators
      // cecko: typ promenne urcuje vnitrni deklarator (u jmena):
      //        T * a [4] => pole ukazatelu, ne ukazatel
      declarator = declarator->inner_declarator;
      if (declarator != nullptr)
         result = get_declarator_type (result, declarator);
   }
   return result;
}

/****************************** STATEMENTS  *******************************/

bool CmmCompiler::is_simple_stat (CmmItem * expr)
{   
    /*
    cout << "IS SIMPLE STAT:" <<endl;
    if (CmmSimpleName * simple_name = expr->toSimpleName ())
    {
        cout << "IS SIMPLE STAT " << simple_name->id << " " <<  expr->type_flag << endl;
    }
    */
 
    return ! expr->type_flag && ! isSymbol (LBRACE);
}

/* cecko: navesti  again:  (jednoduche jmeno a dvojtecka) */
bool CmmCompiler::is_label_stat (CmmItem * expr)
{
    return expr->kind == simpleName && isSymbol (COLON);
}

bool CmmCompiler::is_with_stat (CmmItem * expr)
{
    return ! expr->type_flag; 
}

void CmmCompiler::on_open_with_stat (CmmWithStat * stat)
{
   copy_location (stat, stat->inner_expr);
   custom_open_with_stat (stat);
}

void CmmCompiler::on_close_with_stat (CmmWithStat * stat)
{
   custom_close_with_stat (stat);
}

void CmmCompiler::on_simple_statement (CmmSimpleStat * stat)
{
   copy_location (stat, stat->inner_expr);
   custom_simple_statement (stat);
   if (! in_template_pattern () && ! in_cpp_extern ()) parser_stream_stat (stat);   // cout << x => printf (bod 7.9)
   
   stat->inner_expr->not_propagated = true;
   
   /*
   CmmExpr * expr = stat->inner_expr;
   CmmKind kind = expr->kind;
   
   if (kind == incExpr || kind == decExpr || 
       kind == postIncExpr || kind == postDecExpr ||
       kind == assignExpr ||
       kind == addAssignExpr || kind == subAssignExpr ||
       kind == mulAssignExpr || kind == divAssignExpr || kind == modAssignExpr ||
       kind == shlAssignExpr || kind == shrAssignExpr ||
       kind == andAssignExpr || kind == orAssignExpr || kind == xorAssignExpr )
   {
      expr->not_used = true;
   }
   */
}

void CmmCompiler::on_open_compound_statement (CmmCompoundStat * stat)
{
   openLocalScope ();
}

void CmmCompiler::on_close_compound_statement (CmmCompoundStat * stat)
{
   closeLocalScope ();
}

void CmmCompiler::on_open_if_statement (CmmIfStat * stat)
{
   openLocalScope (stat->cond);
}

void CmmCompiler::on_close_if_statement (CmmIfStat * stat)
{
   sema_conv_node (stat);   // if (a) s konverznim operatorem
   closeLocalScope ();
}

void CmmCompiler::on_open_while_statement (CmmWhileStat * stat)
{
   openLocalScope (stat->cond);
}

void CmmCompiler::on_close_while_statement (CmmWhileStat * stat)
{
   sema_conv_node (stat);   // podminka s konverznim operatorem (bod 7.7)
   closeLocalScope ();
}

void CmmCompiler::on_open_for_statement (CmmForStat * stat)
{
   openLocalScope (stat->from_expr);
}

void CmmCompiler::on_close_for_statement (CmmForStat * stat)
{
   sema_conv_node (stat);   // podminka s konverznim operatorem (bod 7.7)
   closeLocalScope ();
}

void CmmCompiler::on_open_switch_statement (CmmSwitchStat * stat)
{
   openLocalScope (stat->cond);
}

void CmmCompiler::on_close_switch_statement (CmmSwitchStat * stat)
{
   closeLocalScope ();
}

bool CmmCompiler::isScope (CmmDecl * obj)
{
   return (obj != nullptr && (obj->kind == namespaceDecl || obj->kind == classDecl || obj->kind == enumDecl));
}

bool CmmCompiler::isClass (CmmDecl * obj)
{
   return (obj != nullptr && (obj->kind == classDecl));
}

bool CmmCompiler::isNamespaceOrClass (CmmBasic * obj)
{
   return (obj != nullptr && (obj->kind == namespaceDecl || obj->kind == classDecl));
}

bool CmmCompiler::isTypeObject (CmmDecl * obj)
{
   return (obj != nullptr && (obj->kind == typedefDecl || obj->kind == classDecl || obj->kind == enumDecl));
}

/****************************** EXPRESSION *******************************/

bool CmmCompiler::is_expression (CmmItem * expr)
{
   // cout << "is_expression " << get_simple_name (expr) << " type_flag = " << expr->type_flag << endl;
 
   // type cannot be simple statement
   return ! expr->type_flag;
}

bool CmmCompiler::is_binary_expression (CmmExpr * expr)
{
   // X < a, N > - the argument N ends before > (or before the comma)
   if (angle_level () && (isSymbol (GREATER) || isSymbol (COMMA))) return false;
   // type cannot be left operand in binary expression
   return ! expr->type_flag;
}

/* the current token is directly in a template argument list (not in brackets inside it) */
bool CmmCompiler::angle_level ()
{
   return angle_stack.size () > 0 && angle_stack.last () == 0;
}

void CmmCompiler::on_open_template_args (CmmTemplateArgSect * args)
{
   // the current token (first token of the arguments) was read before this list was open
   int inside = 0;
   if (isSymbol (LPAREN) || isSymbol (LBRACKET) || isSymbol (LBRACE)) inside = 1;
   angle_stack.add (inside);
   // X < Y < int >> - the token >> read before the inner list was open
   if (isSymbol (SHR) && angle_stack.size () >= 2)
   {
      symbol = GREATER;
      tokenTxt = ">";
      angle_split = true;
   }
}

void CmmCompiler::on_close_template_args (CmmTemplateArgSect * args)
{
   if (angle_stack.size () > 0) angle_stack.pop ();
}

/* template < ... > - parameters, the same rules as for arguments (default values) */
void CmmCompiler::on_open_template_list (CmmTemplate * decl)
{
   on_open_template_args (nullptr);
}

void CmmCompiler::on_close_template_list (CmmTemplate * decl)
{
   on_close_template_args (nullptr);
}

/* library header, in a body: the name of a type before the current ( follows = or return -
   * dest = qrgb666 (* src); return T (* p); - a temporary object, not a declarator T (* src) */
bool CmmCompiler::lib_value_context ()
{
   if (func_depth == 0) return false;
   int k = 1;
   while (k < 12 && (recent_token (k) == "::" || (recent_token (k) != "" && recent_token (k) != "return" &&
                                                  (isalpha ((unsigned char) recent_token (k) [0]) || recent_token (k) [0] == '_'))))
      k ++;
   string p = recent_token (k);
   return p == "=" || p == "return";
}

/* library header: the current token is ( after a type name - R (* f) (Args), R (T::* m) (Args)
   is a declarator of a pointer to a function or to a method, not a temporary object R (...) */
bool CmmCompiler::lib_declarator_ahead ()
{
   InputItem * pos = mark ();
   checkSymbol (LPAREN);
   bool result = isSymbol (STAR) || isSymbol (SCOPE_STAR);
   if (isSymbol (STAR))
   {
      // (* name), (*), (* const name), (** name) - not a value: * dest ++ = qrgb666 (* src ++); in
      // a body kept in a header (template <> qt_memconvert of qdrawhelper_p.h)
      while (isSymbol (STAR)) checkSymbol (symbol);
      while (isIdentToken () && (tokenTxt == "const" || tokenTxt == "volatile")) checkSymbol (symbol);
      if (isIdentToken ()) checkSymbol (symbol);
      result = isSymbol (RPAREN) || isSymbol (LBRACKET) || isSymbol (LPAREN);
   }
   else if (! result && isIdentToken ())
   {
      checkSymbol (symbol);
      while (isSymbol (SCOPE))
      {
         checkSymbol (symbol);
         if (! isIdentToken ()) break;
         checkSymbol (symbol);
      }
      result = isSymbol (SCOPE_STAR);
   }
   rewind (pos);
   return result;
}

/*
bool CmmCompiler::is_value_parameter (CmmItem * expr)
{
   // parameters without type => value parameter
   return ! expr->type_flag;
}
*/

void CmmCompiler::on_middle_bit_not_expr (CmmBitNotExpr * expr)
{
   if (remember_tilda)
   {
      if (isNameToken ())
      {
         remember_destructor = true;
         remember_tilda = false;
      }
   }
}

void CmmCompiler::on_bit_not_expr (CmmBitNotExpr * expr)
{
   expr->destructor_flag = expr->param->destructor_flag;
   expr->type_flag = expr->param->type_flag;
   expr->item_decl = expr->param->item_decl;
   infer_expr_type (expr);   // ~x (ne ~T destruktoru: type_flag)
}

/* a word of a simple type (unsigned, char, int, ...) */
/* the text of the token: tokenTxt of a separator of more characters is its first character
   only (:: is ":", -> is "-"), the text of its symbol is whole */
string CmmCompiler::token_text ()
{
   if (tokenKind == separatorToken && symbol > IDENT) return conv (symbol);
   return tokenTxt;
}

bool CmmCompiler::simple_type_keyword (int sym)
{
   return sym == KEYWORD_char || sym == KEYWORD_short || sym == KEYWORD_int || sym == KEYWORD_long ||
          sym == KEYWORD_unsigned || sym == KEYWORD_signed || sym == KEYWORD_float || sym == KEYWORD_double ||
          sym == KEYWORD_bool;
}

/* getToken: the token IDENT is the name of a type (a typedef, a class, an enum, a parameter of a
   template) at the place of the type of a declaration - TPos volatile min, quint16 const table [],
   T const & x: const / volatile after it are read before it. Not a name after :: . -> (A::B const)
   or after struct / class / enum / union (struct X const x) */
bool CmmCompiler::type_word_before_cv ()
{
   if (last_symbol == SCOPE || last_symbol == DOT || last_symbol == ARROW || last_symbol == IDENT ||
       last_symbol == KEYWORD_const || last_symbol == KEYWORD_volatile || last_symbol == KEYWORD_typename ||
       last_symbol == KEYWORD_struct || last_symbol == KEYWORD_class || last_symbol == KEYWORD_union ||
       last_symbol == KEYWORD_enum || simple_type_keyword (last_symbol))
      return false;
   CmmDecl * d = lookup (tokenTxt);
   if (d == nullptr) return template_type_params.contains (tokenTxt);   // (template <class X> X const & v)
   return d->toClass () != nullptr || d->toTypedef () != nullptr || d->toEnum () != nullptr ||
          d->toTemplateTypeParam () != nullptr;
}

void CmmCompiler::getToken ()
{
   if (angle_split)
   {
      // the second > of >> that closed two template argument lists
      angle_split = false;
      symbol = GREATER;
      tokenTxt = ">";
      track_token ();
      return;
   }
   if (enum_tail == 1 && pq_pos >= pq_symbol.size ())
   {
      // the token after } of an enum: a name of a variable - ; and the name of the enum before it
      enum_tail = 0;
      raw_token ();
      if (symbol == IDENT)
      {
         int v_symbol = symbol; TokenKind v_kind = tokenKind; string v_txt = tokenTxt; string v_val = tokenVal;
         char v_sym = tokenSym; int v_tag = tokenTag;
         tokenTxt = enum_tail_name; tokenVal = enum_tail_name; tokenTag = -1;
         if (enum_tail_name == "") { symbol = KEYWORD_int; tokenTxt = "int"; tokenVal = "int"; }
         pq_push ();                       // [Mode]
         symbol = v_symbol; tokenKind = v_kind; tokenTxt = v_txt; tokenVal = v_val; tokenSym = v_sym; tokenTag = v_tag;
         pq_push ();                       // [Mode, mode]
         symbol = SEMICOLON; tokenKind = separatorToken; tokenTxt = ";"; tokenVal = ";"; tokenSym = ';'; tokenTag = -1;
      }
      track_token ();
      return;
   }
   enum_tail = 0;
   if (pq_pos < pq_symbol.size ())
   {
      // a token read ahead
      pq_load (pq_pos);
      pq_pos ++;
      if (pq_pos >= pq_symbol.size ())
      {
         pq_symbol.clear (); pq_kind.clear (); pq_txt.clear (); pq_val.clear ();
         pq_sym.clear (); pq_file.clear (); pq_line.clear (); pq_col.clear (); pq_tag.clear ();
         pq_pos = 0;
      }
   }
   else
   {
      raw_token ();
      bool lib = cmm_lib_dirs.size () > 0 && cmm_lib_file (getTokenFileInx ());
      // (--lib-headers: struct timespec ts; also in the compiled source)
      bool lib_src = lib || cmm_lib_main != "";
      // a source of C, in a function: ( T [] ) { a, b } where a value can stand
      if (symbol == LPAREN && func_depth > 0 && cmm_lib_main.length () > 2 && cmm_lib_main.substr (cmm_lib_main.length () - 2) == ".c" &&
          (last_symbol == LPAREN || last_symbol == COMMA || last_symbol == ASSIGN || last_symbol == KEYWORD_return ||
           last_symbol == BIT_AND || last_symbol == QUESTION || last_symbol == COLON))
         compound_literal ();   // (also a cast to a pointer to a function: ( void ( * ) ( void * ) ) f)
      // c ? void (0) : f () - assert (...) of glibc in C++: void (0) is the expression in brackets,
      // (0) - the keyword is left out. (Until 2026-12-14 the brackets were left out too, with one
      // token between them; the assert of glibc 2.44 for C++ with _GNU_SOURCE is
      // (x) ? void (1 ? 1 : bool (x)) : __assert_fail (...).)
      if (lib_src && symbol == KEYWORD_void && last_symbol == QUESTION)
         raw_token ();           // ( - or what follows void
      if (lib_src && symbol == IDENT && tokenTxt == "auto")
      {
         // auto * t = static_cast <T *> (o); (the code of moc: qt_static_metacall): auto is the
         // name T of the cast. Other uses of auto stay as they are (not supported).
         pq_push ();                       // [auto]
         int want [7] = { STAR, IDENT, ASSIGN, 0, LESS, IDENT, STAR };
         bool same = true;
         string type_name = "";
         for (int k = 0; k < 7 && same; k ++)
         {
            raw_token ();
            pq_push ();
            if (k == 3)
               same = symbol == KEYWORD_static_cast || symbol == KEYWORD_reinterpret_cast ||
                      symbol == KEYWORD_dynamic_cast || symbol == KEYWORD_const_cast;
            else same = symbol == want [k];
            if (k == 5 && same) type_name = tokenTxt;
         }
         if (same) pq_txt.change (0, type_name);
         pq_load (0);
         pq_pos = 1;
      }
      else if (lib && symbol == KEYWORD_inline)
      {
         // inline namespace N { ... }: inline is left out
         pq_push ();                       // [inline]
         raw_token ();
         if (symbol == KEYWORD_namespace)
         {
            inline_namespace = true;
            tokenTag = pq_tag.get (0);   // (cmm --dcl: the text of the block starts with inline)
            pq_symbol.clear (); pq_kind.clear (); pq_txt.clear (); pq_val.clear ();
            pq_sym.clear (); pq_file.clear (); pq_line.clear (); pq_col.clear (); pq_tag.clear ();
         }
         else
         {
            pq_push ();                    // [inline, next]
            pq_load (0);
            pq_pos = 1;
         }
      }
      else if (lib_src && symbol == IDENT && tokenTxt == "L" &&
               cmm_lib_main.length () > 2 && cmm_lib_main.substr (cmm_lib_main.length () - 2) == ".c")
      {
         // a source of C: wchar_t table [] = L"..."; - a wide string as the value of an array is the
         // list of its characters (UTF-8 of the source decoded) and a zero
         bool value = last_symbol == ASSIGN;
         pq_push ();                       // [L]
         raw_token ();
         if (tokenKind == charToken)
         {
            // L'x': the number of the character (UTF-8 of the source decoded)
            string text = tokenVal;
            long cp = 0;
            if (text.length () > 0)
            {
               unsigned char c = (unsigned char) text [0];
               int more = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
               cp = more == 3 ? (c & 0x07) : more == 2 ? (c & 0x0F) : more == 1 ? (c & 0x1F) : c;
               for (int q = 1; q <= more && q < (int) text.length (); q ++) cp = (cp << 6) | ((unsigned char) text [q] & 0x3F);
            }
            pq_symbol.clear (); pq_kind.clear (); pq_txt.clear (); pq_val.clear ();
            pq_sym.clear (); pq_file.clear (); pq_line.clear (); pq_col.clear (); pq_tag.clear ();
            pq_pos = 0;
            symbol = NUMBER; tokenKind = numberToken; tokenTxt = IntToStr ((int) cp); tokenVal = tokenTxt; tokenSym = 0; tokenTag = -1;
         }
         else if (tokenKind == stringToken)
         {
            if (! value) error ("A wide string (L\"...\") is supported only as the value of an array");
            string text = tokenVal;
            Sequence <long> chars;
            for (int k = 0; k < (int) text.length (); )
            {
               unsigned char c = (unsigned char) text [k];
               int more = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
               long cp = more == 3 ? (c & 0x07) : more == 2 ? (c & 0x0F) : more == 1 ? (c & 0x1F) : c;
               k ++;
               for (int q = 0; q < more && k < (int) text.length (); q ++, k ++) cp = (cp << 6) | ((unsigned char) text [k] & 0x3F);
               chars.add (cp);
            }
            chars.add (0);
            pq_symbol.clear (); pq_kind.clear (); pq_txt.clear (); pq_val.clear ();
            pq_sym.clear (); pq_file.clear (); pq_line.clear (); pq_col.clear (); pq_tag.clear ();
            for (int k = 0; k < chars.size (); k ++)
            {
               symbol = NUMBER; tokenKind = numberToken; tokenTxt = IntToStr ((int) chars.get (k)); tokenVal = tokenTxt; tokenSym = 0; tokenTag = -1;
               pq_push ();
               if (k + 1 < chars.size ()) { symbol = COMMA; tokenKind = separatorToken; tokenTxt = ","; tokenVal = ","; tokenSym = ','; pq_push (); }
            }
            symbol = RBRACE; tokenKind = separatorToken; tokenTxt = "}"; tokenVal = "}"; tokenSym = '}'; tokenTag = -1;
            pq_push ();
            symbol = LBRACE; tokenKind = separatorToken; tokenTxt = "{"; tokenVal = "{"; tokenSym = '{'; tokenTag = -1;
            pq_pos = 0;
         }
         else
         {
            pq_push ();                    // [L, next]
            pq_load (0);
            pq_pos = 1;
         }
      }
      else if (lib_src && symbol == LBRACKET && (last_symbol == LBRACE || last_symbol == COMMA) &&
               cmm_lib_main.length () > 2 && cmm_lib_main.substr (cmm_lib_main.length () - 2) == ".c")
      {
         // a source of C: { [index] = value, ... } - given to the parser as . __cm_index (index) =
         // (designated_initializer of cmm.g; a [ after { or , is nothing else in C)
         symbol = DOT; tokenKind = separatorToken; tokenTxt = "."; tokenVal = "."; tokenSym = '.';
         pq_push ();                       // [.]
         symbol = IDENT; tokenKind = nameToken; tokenTxt = "__cm_index"; tokenVal = "__cm_index"; tokenSym = 0; tokenTag = -1;
         pq_push ();                       // [., __cm_index]
         symbol = LPAREN; tokenKind = separatorToken; tokenTxt = "("; tokenVal = "("; tokenSym = '('; tokenTag = -1;
         pq_push ();                       // [., __cm_index, (]
         int depth = 0;
         for (int guard = 0; guard < 200; guard ++)
         {
            raw_token ();
            if (symbol == LBRACKET) depth ++;
            if (symbol == RBRACKET)
            {
               if (depth == 0)
               {
                  symbol = RPAREN; tokenTxt = ")"; tokenVal = ")"; tokenSym = ')';
                  pq_push ();
                  break;
               }
               depth --;
            }
            pq_push ();
            if (tokenKind == eofToken) break;
         }
         pq_load (0);
         pq_pos = 1;
      }
      else if (lib_src && symbol == IDENT && cmm_lib_main.length () > 2 && cmm_lib_main.substr (cmm_lib_main.length () - 2) == ".c" &&
               (last_symbol == SEMICOLON || last_symbol == LBRACE || last_symbol == RBRACE || last_symbol == KEYWORD_extern ||
                last_symbol == LPAREN || last_symbol == COMMA) &&   // (a parameter: void f (size_t (* output) (size_t, uint8_t *)))
               type_word_before_cv ())
      {
         // a source of C: size_t (* printf_output) (size_t, uint8_t *) = NULL; at the start of a
         // declaration - a pointer to a function whose result is a typedef. The parser would read
         // T (* p) as an expression; with a word of a declaration before it (volatile, as after
         // static) it reads the declarator. Also T const x (const is read before the name T).
         int v_symbol = symbol; TokenKind v_kind = tokenKind; string v_txt = tokenTxt; string v_val = tokenVal;
         char v_sym = tokenSym; int v_tag = tokenTag;
         symbol = KEYWORD_volatile; tokenTxt = "volatile"; tokenVal = "volatile"; tokenSym = 0; tokenTag = -1;
         pq_push ();                       // [volatile]
         symbol = v_symbol; tokenKind = v_kind; tokenTxt = v_txt; tokenVal = v_val; tokenSym = v_sym; tokenTag = v_tag;
         pq_push ();                       // [volatile, T]
         raw_token ();
         if (symbol == KEYWORD_const || symbol == KEYWORD_volatile)
            pq_pos = 1;                    // const is the token, T follows
         else
         {
            pq_push ();                    // [volatile, T, next]
            bool pointer = false;
            if (symbol == LPAREN)
            {
               raw_token ();
               pq_push ();                 // [volatile, T, (, next]
               pointer = symbol == STAR;
            }
            pq_load (pointer ? 0 : 1);
            pq_pos = pointer ? 1 : 2;
         }
      }
      else if ((simple_type_keyword (symbol) && ! simple_type_keyword (last_symbol) &&
                last_symbol != KEYWORD_const && last_symbol != KEYWORD_volatile) ||
               (symbol == IDENT && type_word_before_cv ()))
      {
         // unsigned char const table [256], char const * * se, int volatile n, TPos volatile min
         // (a typedef, a class), quint16 const table [] - const / volatile after the words of a
         // simple type or after the name of a type: read before them (const unsigned char table [256])
         bool words = symbol != IDENT;
         pq_push ();                       // [unsigned]
         raw_token ();
         while (words && simple_type_keyword (symbol)) { pq_push (); raw_token (); }   // [unsigned, char]
         if (symbol == KEYWORD_const || symbol == KEYWORD_volatile)
            pq_pos = 0;                    // const is the token, the words of the type follow
         else
         {
            pq_push ();                    // [unsigned, char, next]
            pq_load (0);
            pq_pos = 1;
         }
      }
      else if (lib_src && (symbol == KEYWORD_struct || symbol == KEYWORD_class || symbol == KEYWORD_union || symbol == KEYWORD_enum) &&
               (last_symbol == SEMICOLON || last_symbol == LBRACE || last_symbol == RBRACE || last_symbol == COLON))
      {
         // (enum JSON_Type type; - a member or a variable of a known enum: the same)
         bool is_enum = symbol == KEYWORD_enum;
         // struct X * d;  class XPrivate * d;  struct X x; at the start of a declaration: elaborated
         // type of a known class - the keyword is left out (struct X { ... }, struct X; stay)
         pq_push ();                       // [struct]
         raw_token ();
         // (struct stat64 st; - a structure of C with the name of a function: __cm_struct_stat64)
         if (symbol == IDENT && lookup ("__cm_struct_" + tokenTxt) != nullptr && lookup ("__cm_struct_" + tokenTxt)->toClass () != nullptr)
            tokenTxt = "__cm_struct_" + tokenTxt;
         pq_push ();                       // [struct, B]
         bool drop = false;
         if (symbol == IDENT && ! is_enum && lookup (tokenTxt) == nullptr && global_scope != nullptr &&
             (pq_symbol.get (0) == KEYWORD_struct || pq_symbol.get (0) == KEYWORD_union) &&
             cmm_lib_main.length () > 2 && cmm_lib_main.substr (cmm_lib_main.length () - 2) == ".c")
         {
            // a source of C: struct menu_bar * _bar; - a pointer to a struct that is declared
            // nowhere yet (a member of struct MenuList of toaru/menu.h, the struct comes later):
            // C declares it, outside of the struct that is read
            string fwd_name = tokenTxt;
            int fwd_file = getTokenFileInx (), fwd_line = getTokenLine (), fwd_col = getTokenCol ();
            raw_token ();
            pq_push ();                    // [struct, B, C]
            if (symbol == STAR)
            {
               CmmClass * fwd = new CmmClass;
               fwd->kind = classDecl;
               fwd->style = pq_symbol.get (0) == KEYWORD_union ? unionStyle : structStyle;
               fwd->item_name = fwd_name;
               fwd->name = fwd_name;
               fwd->src_file = fwd_file; fwd->src_line = fwd_line; fwd->src_col = fwd_col;
               enterIntoScope (global_scope, fwd);
               drop = true;
            }
         }
         else if (symbol == IDENT && lookup (tokenTxt) != nullptr &&
             (is_enum ? lookup (tokenTxt)->toEnum () != nullptr : lookup (tokenTxt)->toClass () != nullptr))
         {
            raw_token ();
            pq_push ();                    // [struct, B, C]
            drop = symbol == STAR || symbol == BIT_AND || symbol == IDENT;
            // a source of C: struct A { struct B; ... } - the first member is a struct B without
            // a name (-fplan9-extensions of gcc, toaru/menu.h): the members of B are members of A
            // and A starts with B. That is a base class: B becomes the base of A (on_open_class).
            if (! is_enum && symbol == SEMICOLON && last_symbol == LBRACE && embed_pending == nullptr &&
                cmm_lib_main.length () > 2 && cmm_lib_main.substr (cmm_lib_main.length () - 2) == ".c")
               if (CmmClass * bc = lookup (pq_txt.get (1))->toClass ())
                  if (bc->members != nullptr)
                  {
                     embed_pending = bc;
                     pq_symbol.clear (); pq_kind.clear (); pq_txt.clear (); pq_val.clear ();
                     pq_sym.clear (); pq_file.clear (); pq_line.clear (); pq_col.clear (); pq_tag.clear ();
                     pq_pos = 0;
                     int keep = last_symbol;
                     getToken ();            // the token after struct B ;
                     last_symbol = keep == LBRACE ? LBRACE : last_symbol;
                     return;
                  }
         }
         pq_load (drop ? 1 : 0);
         pq_pos = drop ? 2 : 1;
      }
   }
   if (symbol == SHR && angle_stack.size () >= 2 && angle_stack.last () == 0)
   {
      // X < Y < int >> - two closing brackets
      symbol = GREATER;
      tokenTxt = ">";
      angle_split = true;
   }
   // library header: alignas (...) in a class - its layout is not computed (cpp-lib.cc)
   if (symbol == IDENT && tokenTxt == "alignas" && cmm_lib_dirs.size () > 0 && cmm_lib_file (getTokenFileInx ()))
   {
      if (last_symbol == LBRACE) alignas_pending = true;   // first member: the class is opened after this token
      else if (class_stack.size () > 0) cmm_lib_alignas.store (class_stack.last (), true);
   }
   // library header: parameters of a template (template <class A, class B>) - class stays there
   if (lib_tpl_params == 0)
   {
      if (symbol == LESS && last_symbol == KEYWORD_template) lib_tpl_params = 1;
   }
   else if (symbol == LESS) lib_tpl_params ++;
   else if (symbol == GREATER) lib_tpl_params --;
   else if (symbol == SHR) lib_tpl_params = lib_tpl_params >= 2 ? lib_tpl_params - 2 : 0;
   else if (symbol == SEMICOLON || symbol == LBRACE) lib_tpl_params = 0;   // (a < b in a default value)
   // typedef struct stat stat_t; in a source of C - the structure with the name of a function
   // is __cm_struct_stat (the name after the keyword that stays)
   if (symbol == IDENT && last_symbol == KEYWORD_struct && pq_symbol.size () == 0 && recent_token (1) == "typedef" &&
       lookup ("__cm_struct_" + tokenTxt) != nullptr && lookup ("__cm_struct_" + tokenTxt)->toClass () != nullptr)
      tokenTxt = "__cm_struct_" + tokenTxt;
   // library header: elaborated type in a parameter or a result (struct tm * gmtime (const struct tm *)):
   // the keyword is left out, the name is the type
   // (--lib-headers: also in the compiled source - void f (struct timespec * t))
   while ((symbol == KEYWORD_struct || symbol == KEYWORD_class || symbol == KEYWORD_union || symbol == KEYWORD_enum) &&
          lib_tpl_params == 0 && cmm_lib_dirs.size () > 0 && (cmm_lib_file (getTokenFileInx ()) || cmm_lib_main != ""))
   {
      int elab_keyword = symbol;
      string prev = recent_token (0);
      // (new struct sigaction; in the compiled source)
      // (mutable struct stat64 st; in a class - QFSFileEnginePrivate)
      bool drop = prev == "(" || prev == "," || prev == "const" || prev == "extern" || prev == "static" || prev == "mutable" ||
                  prev == "volatile" || prev == "sizeof" || (prev == "new" && cmm_lib_main != "" && symbol != KEYWORD_enum);
      if (! drop) break;
      // static const union { ... } x = ...; - a class with a body stays (decl_class)
      if (pq_symbol.size () == 0 && symbol != KEYWORD_enum && (prev == "const" || prev == "static" || prev == "volatile" || prev == "mutable"))
      {
         pq_push ();                       // [union]
         raw_token ();
         if (symbol == LBRACE)
         {
            pq_push ();                    // [union, {]
            pq_load (0);
            pq_pos = 1;
            break;
         }
         if (symbol == IDENT)
         {
            // mutable struct Icon { ... } tmp; (qitemdelegate.cpp) - a class with a name and a
            // body stays too; otherwise the name is the type (mutable struct stat64 st;)
            pq_push ();                    // [struct, Icon]
            raw_token ();
            pq_push ();                    // [struct, Icon, { or the next token]
            if (symbol == LBRACE)
            {
               pq_load (0);
               pq_pos = 1;
               break;
            }
            pq_load (1);
            pq_pos = 2;
         }
         else
         {
            pq_symbol.clear (); pq_kind.clear (); pq_txt.clear (); pq_val.clear ();
            pq_sym.clear (); pq_file.clear (); pq_line.clear (); pq_col.clear (); pq_tag.clear ();
         }
      }
      else raw_token ();
      if (symbol == IDENT && lookup ("__cm_struct_" + tokenTxt) != nullptr && lookup ("__cm_struct_" + tokenTxt)->toClass () != nullptr)
         tokenTxt = "__cm_struct_" + tokenTxt;   // f (struct stat64 * buf)
      // a source of C: struct TT_Font * in a parameter, with no declaration of the struct before
      // (toaru/text.h names it only in its prototypes) - C declares it there: a struct that is
      // only declared. (Without it the name was no type and the parameter was lost.)
      else if (symbol == IDENT && (elab_keyword == KEYWORD_struct || elab_keyword == KEYWORD_union) && global_scope != nullptr &&
               cmm_lib_main.length () > 2 && cmm_lib_main.substr (cmm_lib_main.length () - 2) == ".c" && lookup (tokenTxt) == nullptr)
      {
         CmmClass * fwd = new CmmClass;
         fwd->kind = classDecl;
         fwd->style = elab_keyword == KEYWORD_union ? unionStyle : structStyle;
         fwd->item_name = tokenTxt;
         fwd->name = tokenTxt;
         fwd->src_file = getTokenFileInx (); fwd->src_line = getTokenLine (); fwd->src_col = getTokenCol ();
         enterIntoScope (global_scope, fwd);
      }
   }
   // library header: typename A::template rebind <T>, p->template f <T> () - the keyword is left out
   if (symbol == KEYWORD_template && cmm_lib_dirs.size () > 0 && cmm_lib_file (getTokenFileInx ()))
   {
      if (last_symbol == SCOPE || last_symbol == DOT || last_symbol == ARROW)
      {
         raw_token ();
         template_keyword = true;
      }
   }
   // library header: class X final, void f () final - final is left out
   while (symbol == IDENT && tokenTxt == "final" && cmm_lib_dirs.size () > 0 && cmm_lib_file (getTokenFileInx ()))
   {
      string prev = recent_token (0);
      string prev2 = recent_token (1);
      bool drop = prev == ")" || prev == ">" || prev == "const" || prev == "override" || prev == "noexcept" ||
                  prev2 == "class" || prev2 == "struct" || prev2 == "union";
      if (! drop) break;
      raw_token ();
   }
   // --uses: alternative tokens
   if (cmm_tolerant && symbol == IDENT)
   {
      if (tokenTxt == "and") symbol = LOG_AND;
      else if (tokenTxt == "or") symbol = LOG_OR;
      else if (tokenTxt == "not") symbol = LOG_NOT;
   }
   // library header: C++ attributes [[nodiscard]], [[deprecated ("...")]] are left out
   while (symbol == ATTR_OPEN && cmm_lib_dirs.size () > 0 && cmm_lib_file (getTokenFileInx ()))
   {
      int inside = 0;
      while (tokenKind != eofToken)
      {
         bool last = false;
         if (symbol == ATTR_OPEN) inside = inside + 2;
         else if (symbol == LBRACKET) inside ++;
         else if (symbol == RBRACKET) { inside --; last = inside <= 0; }
         raw_token ();
         if (last) break;
      }
   }
   // cecko: override jen za deklaratorem funkce (f () const override); jinak jmeno
   //        (Qt 2 qstring.h: signed char override;)
   if (symbol == KEYWORD_override)
   {
      string prev = recent_token (0);
      if (prev != ")" && prev != "const" && prev != "noexcept" && prev != "volatile" && prev != "&" && prev != "&&")
         symbol = IDENT;
   }
   track_token ();
}

void CmmCompiler::pq_push ()
{
   pq_symbol.add (symbol);
   pq_kind.add ((int) tokenKind);
   pq_txt.add (tokenTxt);
   pq_val.add (tokenVal);
   pq_sym.add ((int) tokenSym);
   pq_file.add (getTokenFileInx ());
   pq_line.add (getTokenLine ());
   pq_col.add (getTokenCol ());
   pq_tag.add (tokenTag);
}

void CmmCompiler::pq_load (int inx)
{
   symbol = pq_symbol.get (inx);
   tokenKind = (TokenKind) pq_kind.get (inx);
   tokenTxt = pq_txt.get (inx);
   tokenVal = pq_val.get (inx);
   tokenSym = (char) pq_sym.get (inx);
   setTokenFileInx (pq_file.get (inx));
   setTokenLine (pq_line.get (inx));
   setTokenCol (pq_col.get (inx));
   tokenTag = pq_tag.get (inx);
}

/* raw_token: a keyword of C++ that is not a keyword of C (class, new, this, template, ...) */
bool CmmCompiler::cpp_only_keyword (int sym)
{
   return sym == KEYWORD_class || sym == KEYWORD_new || sym == KEYWORD_delete || sym == KEYWORD_this ||
          sym == KEYWORD_template || sym == KEYWORD_typename || sym == KEYWORD_namespace || sym == KEYWORD_using ||
          sym == KEYWORD_operator || sym == KEYWORD_private || sym == KEYWORD_protected || sym == KEYWORD_public ||
          sym == KEYWORD_virtual || sym == KEYWORD_friend || sym == KEYWORD_explicit || sym == KEYWORD_mutable ||
          sym == KEYWORD_try || sym == KEYWORD_catch || sym == KEYWORD_throw;
}

/* raw_token: the file of the token is a file of C (x.c) or a header in the directory of the
   compiled source of C (harfbuzz-open-private.h of harfbuzz.c) - not the other headers, that are
   read as headers of C++ (__cplusplus) */
bool CmmCompiler::c_source_file (int inx)
{
   if (inx < 0) return false;
   while (c_file_state.size () <= inx) c_file_state.add (0);
   if (c_file_state.get (inx) == 0)
   {
      string name = recallFileName (inx);
      int slash = (int) name.rfind ('/');
      int main_slash = (int) cmm_lib_main.rfind ('/');
      bool own_dir = slash > 0 && main_slash > 0 && name.substr (0, slash) == cmm_lib_main.substr (0, main_slash);
      c_file_state.change (inx, (name.length () > 2 && name.substr (name.length () - 2) == ".c") || own_dir ? 2 : 1);
   }
   return c_file_state.get (inx) == 2;
}

/* one token of the lexer, before the changes of getToken (keywords left out, tokens read ahead);
   cmm --dcl: the tokens of the shared headers are written to the text of their declarations */
void CmmCompiler::raw_token ()
{
   // cmm --dcl: the text of the tokens of the shared headers is kept (cmm-app.cc), tokenTag is
   // the place of the token in that text. A token read again (mark / rewind) has its place.
   if (rq_pos < rq_symbol.size ())
   {
      // a token given back (compound_literal): read once already
      symbol = rq_symbol.get (rq_pos);
      tokenKind = (TokenKind) rq_kind.get (rq_pos);
      tokenTxt = rq_txt.get (rq_pos);
      tokenVal = rq_val.get (rq_pos);
      tokenSym = (char) rq_sym.get (rq_pos);
      setTokenFileInx (rq_file.get (rq_pos));
      setTokenLine (rq_line.get (rq_pos));
      setTokenCol (rq_col.get (rq_pos));
      tokenTag = -1;
      rq_pos ++;
      if (rq_pos >= rq_symbol.size ())
      {
         rq_symbol.clear (); rq_kind.clear (); rq_txt.clear (); rq_val.clear ();
         rq_sym.clear (); rq_file.clear (); rq_line.clear (); rq_col.clear ();
         rq_pos = 0;
      }
      { prev_raw_symbol = symbol; prev_raw_file = getTokenFileInx (); prev_raw_line = getTokenLine (); prev_raw_col = getTokenCol (); }
      return;
   }
   tokenTag = -2;
   CmmParser::getToken ();
   while (symbol == IDENT && tokenTxt == "__cm_attribute__") gcc_attribute ();
   // __cm_redirect__ (symbol, truename) ; - the macro __redirect of toaru-compile/include/_cheader.h
   while (symbol == IDENT && tokenTxt == "__cm_redirect__")
   {
      CmmParser::getToken ();   // (
      CmmParser::getToken ();
      string from = tokenTxt;
      CmmParser::getToken ();   // ,
      CmmParser::getToken ();
      string to = tokenTxt;
      CmmParser::getToken ();   // )
      if (symbol != RPAREN || from == "" || to == "") error ("__redirect (symbol, truename) expected");
      cmm_symbol_redirect.store (from, to);
      CmmParser::getToken ();   // ;
      if (symbol == SEMICOLON) CmmParser::getToken ();
   }
   if (symbol == LBRACKET) attr_brackets ++;
   else if (symbol == RBRACKET) { if (attr_brackets > 0) attr_brackets --; }
   else if (symbol == SEMICOLON)
   {
      attr_brackets = 0;
      if (func_depth == 0) { attr_weak = false; attr_ctor = false; }   // (a declaration only)
   }
   else if (symbol == IDENT && attr_brackets == 0) attr_ident = tokenTxt;
   // __func__ of C99 in a source (--lib-headers): the name of the function being read
   if (symbol == IDENT && cmm_lib_main != "" && tokenTxt == "__func__")
   {
      CmmSimpleDecl * f = current_function ();
      string name = f != nullptr ? f->item_name : string ("");
      symbol = STRING_LITERAL;
      tokenKind = stringToken;
      tokenTxt = "\"" + name + "\"";
      tokenVal = name;
      tokenSym = 0;
   }
   { prev_raw_symbol = symbol; prev_raw_file = getTokenFileInx (); prev_raw_line = getTokenLine (); prev_raw_col = getTokenCol (); }
   // a source of C (harfbuzz.c and the files of C it includes: HB_UShort * class): the words
   // of C++ only are names there
   if (symbol != IDENT && cmm_lib_main.length () > 2 && cmm_lib_main.substr (cmm_lib_main.length () - 2) == ".c" &&
       cpp_only_keyword (symbol) && c_source_file (getTokenFileInx ()))
   {
      // (a variable this - ext2_fs_t * this of modules/ext2.c of ToaruOS: another name, the
      // passes know this as the object of a method)
      if (symbol == KEYWORD_this) { tokenTxt = "__cm_this"; tokenVal = "__cm_this"; }
      symbol = IDENT;
   }
   if (tokenTag != -2) return;   // read again
   tokenTag = -1;
   if (cmm_app_capture && tpl_root == nullptr) cmm_app_token (this);
   if (present != nullptr) present->token_tag = tokenTag;
}

void CmmCompiler::rq_add_current ()
{
   rq_symbol.add (symbol); rq_kind.add ((int) tokenKind); rq_txt.add (tokenTxt); rq_val.add (tokenVal);
   rq_sym.add ((int) tokenSym); rq_file.add (getTokenFileInx ()); rq_line.add (getTokenLine ()); rq_col.add (getTokenCol ());
}

void CmmCompiler::rq_add (int sym, TokenKind kind, string txt, char ch)
{
   rq_symbol.add (sym); rq_kind.add ((int) kind); rq_txt.add (txt); rq_val.add (txt);
   rq_sym.add ((int) ch); rq_file.add (getTokenFileInx ()); rq_line.add (getTokenLine ()); rq_col.add (getTokenCol ());
}

/* a source of C, the current token is ( : a compound literal of C99, ( T [] ) { a, b } or
   ( T ) { a, b } with values that are expressions (no lists or names inside), is given to the
   parser as the call __cm_literal_array ((T) 0, a, b) or __cm_literal_object ((T) 0, a, b) - a
   hidden local variable T cm_tN [] = { a, b }; before the statement (TempObjects of
   comp-passes.cc). The tokens are read ahead and given back to raw_token: anything else that
   starts with ( is read again as it was. Returns true when the current token was changed. */
bool CmmCompiler::compound_literal ()
{
   if (rq_pos < rq_symbol.size ()) return false;   // (tokens given back are not looked through again)
   Sequence <int> t_symbol; Sequence <int> t_kind; Sequence <string> t_txt; Sequence <string> t_val; Sequence <int> t_sym;
   Sequence <int> t_file; Sequence <int> t_line; Sequence <int> t_col;
   int p_file = getTokenFileInx (), p_line = getTokenLine (), p_col = getTokenCol ();
   // the tokens after ( as far as they are read; state: 0 type, 1 after ), 2 values, 3 literal, -1 other
   int state = 0;
   int fp = 0;            // ( T ( * ) ( params ) ) - a cast to a pointer to a function: 1 after (, 2 after *, 3 after ), 4 in params, 5 after them
   int fp_depth = 0;
   bool fp_cast = false;
   int braces = 0;
   int type_end = -1, open = -1, close = -1;
   bool array = false, type_seen = false, plain = true;
   int depth = 0;
   for (int guard = 0; guard < 4000 && state >= 0 && state < 3; guard ++)
   {
      CmmParser::getToken ();
      while (symbol == IDENT && tokenTxt == "__cm_attribute__") gcc_attribute ();
      // (as raw_token: the words of C++ only are names in a source of C - a variable this)
      if (symbol != IDENT && cpp_only_keyword (symbol) && c_source_file (getTokenFileInx ()))
      {
         if (symbol == KEYWORD_this) { tokenTxt = "__cm_this"; tokenVal = "__cm_this"; }
         symbol = IDENT;
      }
      int k = t_symbol.size ();
      t_symbol.add (symbol); t_kind.add ((int) tokenKind); t_txt.add (tokenTxt); t_val.add (tokenVal); t_sym.add ((int) tokenSym);
      t_file.add (getTokenFileInx ()); t_line.add (getTokenLine ()); t_col.add (getTokenCol ());
      if (tokenKind == eofToken) { state = -1; break; }
      if (state == 0 && fp > 0)
      {
         if (fp == 1) fp = symbol == STAR ? 2 : -1;
         else if (fp == 2) fp = symbol == RPAREN ? 3 : symbol == STAR ? 2 : -1;   // ( void ( * * ) ( void ) ) too
         else if (fp == 3) { fp = symbol == LPAREN ? 4 : -1; fp_depth = 0; }
         else if (fp == 4)
         {
            if (symbol == LPAREN) fp_depth ++;
            else if (symbol == RPAREN) { if (fp_depth == 0) fp = 5; else fp_depth --; }
         }
         else if (fp == 5)
         {
            if (symbol == RPAREN) { fp_cast = true; type_end = k; state = 3; }
            else fp = -1;
         }
         if (fp < 0) state = -1;
         if (k > 60) state = -1;
      }
      else if (state == 0)
      {
         if (symbol == LPAREN && type_seen) fp = 1;
         else if (symbol == RPAREN) { type_end = k; state = type_seen ? 1 : -1; }
         else if (symbol == KEYWORD_const || symbol == KEYWORD_struct || symbol == KEYWORD_union || symbol == KEYWORD_void ||
                  simple_type_keyword (symbol)) type_seen = true;
         else if (symbol == IDENT)
         {
            // the name of a type (after struct: any name)
            bool after_tag = k > 0 && (t_symbol.get (k - 1) == KEYWORD_struct || t_symbol.get (k - 1) == KEYWORD_union);
            CmmDecl * d = lookup (tokenTxt);
            if (! after_tag && (d == nullptr || (d->toClass () == nullptr && d->toTypedef () == nullptr))) state = -1;
            type_seen = true;
         }
         else if (symbol == STAR) { if (! type_seen) state = -1; }
         else if (symbol == LBRACKET) array = true;
         else if (symbol == RBRACKET) { if (k == 0 || t_symbol.get (k - 1) != LBRACKET) state = -1; }
         else state = -1;
         if (k > 8 && fp == 0) state = -1;
      }
      else if (state == 1)
      {
         if (symbol == LBRACE) { open = k; state = 2; }
         else state = -1;
      }
      else
      {
         if (symbol == LPAREN || symbol == LBRACKET) depth ++;
         else if (symbol == RPAREN || symbol == RBRACKET) depth --;
         else if (symbol == LBRACE) braces ++;   // { { a, b }, { c, d } }: lists in the list
         else if (symbol == DOT && (t_symbol.get (k - 1) == LBRACE || t_symbol.get (k - 1) == COMMA)) plain = false;
         else if (symbol == RBRACE && braces > 0) braces --;
         else if (symbol == RBRACE && depth == 0) { close = k; state = plain ? 3 : -1; }
         if (! plain) state = -1;
      }
   }
   bool found = state == 3;
   // what follows the current token: the call, or the tokens as they were
   setTokenFileInx (p_file); setTokenLine (p_line); setTokenCol (p_col);
   if (found && fp_cast)
   {
      // ( T ( * ) ( params ) ) value - the value as a pointer: ( void * ) value
      rq_add (KEYWORD_void, nameToken, "void", 0);
      rq_add (STAR, separatorToken, "*", '*');
      rq_add (RPAREN, separatorToken, ")", ')');
      for (int k = type_end + 1; k < t_symbol.size (); k ++)
      {
         rq_symbol.add (t_symbol.get (k)); rq_kind.add (t_kind.get (k)); rq_txt.add (t_txt.get (k)); rq_val.add (t_val.get (k));
         rq_sym.add (t_sym.get (k)); rq_file.add (t_file.get (k)); rq_line.add (t_line.get (k)); rq_col.add (t_col.get (k));
      }
      symbol = LPAREN; tokenKind = separatorToken; tokenTxt = "("; tokenVal = "("; tokenSym = '('; tokenTag = -1;
      return true;
   }
   if (found)
   {
      rq_add (LPAREN, separatorToken, "(", '(');
      rq_add (LPAREN, separatorToken, "(", '(');
      for (int k = 0; k < type_end; k ++)
         if (t_symbol.get (k) != LBRACKET && t_symbol.get (k) != RBRACKET)
            rq_add (t_symbol.get (k), (TokenKind) t_kind.get (k), t_txt.get (k), (char) t_sym.get (k));
      if (array)
         for (int k = open + 1; k < close; k ++)
            if (t_symbol.get (k) == LBRACE) error ("Compound literal: an array without a size with lists as its elements is not supported");
      rq_add (RPAREN, separatorToken, ")", ')');
      rq_add (NUMBER, numberToken, "0", 0);
      int last = close - 1;
      if (last > open && t_symbol.get (last) == COMMA) last --;   // { a, b, }
      if (last > open) rq_add (COMMA, separatorToken, ",", ',');
      bool nested = false;
      for (int k = open + 1; k <= last; k ++)
      {
         if (t_symbol.get (k) == LBRACE)
         {
            // a list in the list: __cm_list ( ... )
            nested = true;
            rq_add (IDENT, nameToken, "__cm_list", 0);
            rq_add (LPAREN, separatorToken, "(", '(');
            continue;
         }
         if (t_symbol.get (k) == RBRACE) { rq_add (RPAREN, separatorToken, ")", ')'); continue; }
         if (t_symbol.get (k) == COMMA && k + 1 <= last && t_symbol.get (k + 1) == RBRACE) continue;   // { a, b, }
         rq_symbol.add (t_symbol.get (k)); rq_kind.add (t_kind.get (k)); rq_txt.add (t_txt.get (k)); rq_val.add (t_val.get (k));
         rq_sym.add (t_sym.get (k)); rq_file.add (t_file.get (k)); rq_line.add (t_line.get (k)); rq_col.add (t_col.get (k));
      }
      if (nested) array = false;   // (a variable of the type with the lists as its value: TempObjects)
      rq_add (RPAREN, separatorToken, ")", ')');
      for (int k = close + 1; k < t_symbol.size (); k ++)
      {
         rq_symbol.add (t_symbol.get (k)); rq_kind.add (t_kind.get (k)); rq_txt.add (t_txt.get (k)); rq_val.add (t_val.get (k));
         rq_sym.add (t_sym.get (k)); rq_file.add (t_file.get (k)); rq_line.add (t_line.get (k)); rq_col.add (t_col.get (k));
      }
      symbol = IDENT; tokenKind = nameToken; tokenSym = 0; tokenTag = -1;
      tokenTxt = array ? "__cm_literal_array" : "__cm_literal_object";
      tokenVal = tokenTxt;
      return true;
   }
   for (int k = 0; k < t_symbol.size (); k ++)
   {
      rq_symbol.add (t_symbol.get (k)); rq_kind.add (t_kind.get (k)); rq_txt.add (t_txt.get (k)); rq_val.add (t_val.get (k));
      rq_sym.add (t_sym.get (k)); rq_file.add (t_file.get (k)); rq_line.add (t_line.get (k)); rq_col.add (t_col.get (k));
   }
   symbol = LPAREN; tokenKind = separatorToken; tokenTxt = "("; tokenVal = "("; tokenSym = '('; tokenTag = -1;
   return false;
}

/* a ?: b of GNU (a source of C: getenv ("PATH") ?: DEFAULT_PATH) - the value of a when it is not
   zero, else b; a is evaluated once. The tree keeps an ordinary conditional expression,
   a ? nullptr : b, marked in cmm_elvis: the generator (instr-asm.cc) takes the value of a
   instead of the middle operand. */
void CmmCompiler::on_cond_middle_expr (CmmExpr * item)
{
   CmmAssignmentExpr * expr = item != nullptr ? item->toAssignmentExpr () : nullptr;
   if (expr == nullptr || expr->middle != nullptr) return;
   CmmSimpleName * none = new CmmSimpleName;
   none->kind = simpleName;
   none->id = "nullptr";
   storeLocation (none);
   expr->middle = none;
   cmm_elvis.store (expr, true);
}

// { .name = value }: the value => the name of the member (on_init_list; read by the generator).
// (Defined in this unit, which uses it: cmm compiling itself - qview - makes the constructor
// of an instance of a template where its methods are used.)
Dictionary <CmmInitItem *, string> cmm_init_field;

/* the end of { ... } of an initializer with .name = value or [index] = value (C99): the nodes
   CmmInitDesignated are taken out, their values stay in the list - the passes and the generators
   see an ordinary list. An array: every value at its index, the places between them are empty
   lists (zeros). A structure: the values in the order of the source, each with the name of its
   member in cmm_init_field - the generator puts them in the order of the members (the type of
   the list is not known here). */
void CmmCompiler::on_init_list (CmmInitList * list)
{
   bool some = false, indexed = false;
   Sequence <CmmInitItem *> items;
   for (CmmInitItem * it = list->first; it != nullptr; it = it->next)
   {
      items.add (it);
      if (CmmInitDesignated * d = it->toInitDesignated ())
      {
         some = true;
         if (d->index != nullptr) indexed = true;
      }
   }
   if (! some) return;
   Sequence <CmmInitItem *> slots;
   long cur = 0;
   for (int k = 0; k < items.size (); k ++)
   {
      CmmInitItem * it = items.get (k);
      it->remove ();
      CmmInitItem * value = it;
      if (CmmInitDesignated * d = it->toInitDesignated ())
      {
         value = d->value;
         if (value == nullptr) error ("Initializer: no value after the name of the member or the index");
         if (d->sub_name != "")
         {
            // .a.b = value  is  .a = { .b = value }
            CmmInitList * inner = new CmmInitList;
            inner->kind = initList;
            inner->add (value);
            cmm_init_field.store (value, d->sub_name);
            value = inner;
         }
         if (indexed)
         {
            long long n = 0;
            if (d->index == nullptr) error ("Initializer: .name and [index] in one list");
            if (! c_const_int (d->index, n) || n < 0 || n > 1000000) error ("Initializer: [index] is not a constant");
            cur = (long) n;
         }
         else cmm_init_field.store (value, d->name);
      }
      if (indexed)
      {
         while (slots.size () <= cur) slots.add (nullptr);
         slots.change ((int) cur, value);
         cur ++;
      }
      else slots.add (value);
   }
   for (int k = 0; k < slots.size (); k ++)
   {
      CmmInitItem * value = slots.get (k);
      if (value == nullptr)
      {
         CmmInitList * zero = new CmmInitList;   // { } - zeros
         zero->kind = initList;
         value = zero;
      }
      list->add (value);
   }
}

/* __attribute__ ((...)) of gcc in a source of C (the macro __attribute__ (x) of -imacros is
   __cm_attribute__ x; without it the attributes are left out by the preprocessor): the token and
   its brackets are skipped. packed and aligned (N) after } of a class are kept for its layout
   (cmm_class_packed, cmm_class_aligned); what would change the code and is not known is an error. */
void CmmCompiler::gcc_attribute ()
{
   CmmClass * cls = prev_raw_symbol == RBRACE ? attr_class : nullptr;
   // struct dct { ... } __attribute__ ((packed)) dct; in a function: the variable was taken out of
   // the declaration (range_lower: struct dct { ... } ; dct __attribute__ ((packed)) dct;) - the
   // attribute follows the name of the class
   if (cls == nullptr && prev_raw_symbol == IDENT && attr_ident != "" && cmm_lib_main != "")
      if (CmmDecl * d = lookup (attr_ident))
         if (d->toClass () != nullptr) cls = d->toClass ();
   Sequence <string> words;
   CmmParser::getToken ();
   int depth = 0;
   while (symbol == LPAREN || depth > 0)
   {
      if (symbol == LPAREN) depth ++;
      else if (symbol == RPAREN) depth --;
      else words.add (token_text ());
      if (depth == 0) break;
      CmmParser::getToken ();
      if (tokenKind == eofToken) error ("__attribute__: missing )");
   }
   CmmParser::getToken ();   // the token after the attribute
   for (int k = 0; k < words.size (); k ++)
   {
      string w = words.get (k);
      if (w.length () > 4 && w.substr (0, 2) == "__" && w.substr (w.length () - 2) == "__") w = w.substr (2, w.length () - 4);
      if (w == "packed")
      {
         if (cls == nullptr && prev_raw_symbol != RBRACE) error ("__attribute__ ((packed)) is supported only after } of a struct or union");
         if (cls != nullptr) cmm_class_packed.store (cls, true);
         else
         {
            // the } was read ahead (a struct in a function, before the parser came to it): kept
            // by the place of that }, on_close_class takes it
            string key = IntToStr (prev_raw_file) + ":" + IntToStr (prev_raw_line) + ":" + IntToStr (prev_raw_col);
            attr_later.store (key, (attr_later.contains (key) ? attr_later.get (key) : 0) | 1);
         }
      }
      else if (w == "aligned")
      {
         long n = 0;
         bool ok = false;
         if (k + 1 < words.size ())
         {
            // 0x10, 4096UL
            string t = words.get (k + 1);
            char * end = nullptr;
            n = strtol (t.c_str (), & end, 0);
            ok = end != t.c_str ();
         }
         if (! ok) error ("__attribute__ ((aligned (N))): N is not a number");
         if (n <= 0 || n > 4096 || (n & (n - 1)) != 0)
            error ("__attribute__ ((aligned (" + words.get (k + 1) + "))): a power of two up to 4096 is supported");
         if (cls != nullptr) cmm_class_aligned.store (cls, n);
         else if (prev_raw_symbol == RBRACE)
         {
            string key = IntToStr (prev_raw_file) + ":" + IntToStr (prev_raw_line) + ":" + IntToStr (prev_raw_col);
            attr_later.store (key, ((attr_later.contains (key) ? attr_later.get (key) : 0) & 1) | (n * 2));
         }
         // a variable: static uint8_t buffer [4096] __attribute__ ((aligned (4096))); - the name
         // before the attribute. A global or static variable is aligned in the data (the
         // generator); a local one over 8 bytes is its error.
         else if (n > 8)
         {
            if (attr_ident == "") error ("__attribute__ ((aligned (N))): the variable is not known");
            cmm_var_aligned.store (attr_ident, n);
         }
      }
      // weak, constructor before the name of a function that is defined (void * __attribute__
      // ((weak)) dlopen (...) { ... }, __attribute__ ((constructor)) static void init (void) { ... }
      // of the libc of ToaruOS): kept for on_open_function. weak after the name of an extern
      // variable (extern uintptr_t __init_array_start __attribute__ ((weak));) changes nothing here.
      else if (w == "weak")
      {
         if (prev_raw_symbol != IDENT && prev_raw_symbol != RPAREN && prev_raw_symbol != RBRACKET) attr_weak = true;
      }
      else if (w == "constructor")
      {
         if (prev_raw_symbol == IDENT || prev_raw_symbol == RPAREN) error ("__attribute__ ((constructor)) after the declarator is not supported");
         attr_ctor = true;
      }
      else if (w == "naked" || w == "section" || w == "destructor" ||
               w == "alias" || w == "cleanup" || w == "mode" || w == "vector_size" || w == "interrupt" || w == "ms_abi" ||
               w == "regparm" || w == "transparent_union" || w == "scalar_storage_order")
         error ("__attribute__ ((" + w + ")) is not supported");
   }
}

string CmmCompiler::queryInclude (const string file_name)
{
   if (! cmm_app_on || tpl_root != nullptr) return file_name;
   return cmm_app_include (this, getFileName (), file_name);
}

bool CmmCompiler::customPragma (const string name)
{
   if (name != "cmm_app" || ! cmm_app_on || tpl_root != nullptr) return false;
   // #pragma cmm_app WORD [NUMBER] - a line of the text made by the driver (cmm-app.cc)
   getSimpleToken ();
   skipSpaces ();
   string word = tokenTxt;
   int number = 0;
   getSimpleToken ();
   skipSpaces ();
   if (tokenKind == numberToken)
   {
      bool ok = false;
      StrToInt (tokenTxt, number, ok);
      getSimpleToken ();
      skipSpaces ();
   }
   checkEndOfLine ();
   cmm_app_pragma (this, word, number);
   return true;
}

/* token z fronty (odlozene telo, RewindInput::rewind) - historie jako u getToken */
void CmmCompiler::on_pick ()
{
   track_token ();
}

/* posledni tokeny (recent_token) a ':' ternarniho operatoru (tok_cond) */
void CmmCompiler::track_token ()
{
   if (tok_hist.size () < 16)
      for (int i = tok_hist.size (); i < 16; i++) tok_hist.add ("");
   tok_hist.change (tok_pos % 16, tokenTxt);
   if (tok_syms.size () < 16)
      for (int i = tok_syms.size (); i < 16; i++) tok_syms.add (0);
   tok_syms.change (tok_pos % 16, symbol);
   last_symbol = symbol;
   // ':' ternarniho operatoru (a ? b : int (x)) - ne navesti, bitove pole, public:, ctor init
   if (tok_cond.size () < 16)
      for (int i = tok_cond.size (); i < 16; i++) tok_cond.add (0);
   if (angle_stack.size () > 0)
   {
      // brackets inside the innermost template argument list
      int inside = angle_stack.last ();
      if (isSymbol (LPAREN) || isSymbol (LBRACKET) || isSymbol (LBRACE)) angle_stack.change (angle_stack.size () - 1, inside + 1);
      else if ((isSymbol (RPAREN) || isSymbol (RBRACKET) || isSymbol (RBRACE)) && inside > 0) angle_stack.change (angle_stack.size () - 1, inside - 1);
   }
   int cond = 0;
   if (tokenTxt == "?") cond_open ++;
   else if (tokenTxt == ":" && cond_open > 0) { cond = 1; cond_open --; }
   else if (tokenTxt == ";" || tokenTxt == "{" || tokenTxt == "}") cond_open = 0;
   tok_cond.change (tok_pos % 16, cond);
   tok_pos ++;
}

int CmmCompiler::recent_symbol (int back)
{
   if (back >= tok_pos || back >= 16) return 0;
   return tok_syms.get ((tok_pos - 1 - back) % 16);
}

string CmmCompiler::recent_token (int back)
{
   if (back >= tok_pos || back >= 16) return "";
   return tok_hist.get ((tok_pos - 1 - back) % 16);
}

static bool simple_type_word (string w)
{
   return w == "int" || w == "char" || w == "short" || w == "long" || w == "unsigned" ||
          w == "signed" || w == "double" || w == "float" || w == "bool" || w == "void" ||
          w == "wchar_t";
}

/* aktualni token '(' za vestavenym typem: int (x) je pretypovani, pokud typ nezacina
   deklaraci (int (* f) (int); static int (x); parametr void g (int (* h) (int))) -
   rozhoduje token pred typem (lower_operators pak int (x) => (int) x) */
bool CmmCompiler::functional_cast_context ()
{
   if (recent_token (1) == "void") return false;   // M (void (*) ()) - parametr, ne pretypovani
   int k = 1;
   while (k < 15 && simple_type_word (recent_token (k))) k ++;
   string p = recent_token (k);
   // s << double (x), a <= int (b): an operator before the type (its text is "<" like a template bracket)
   int ps = recent_symbol (k);
   if (ps == SHL || ps == SHR || ps == LESS_OR_EQUAL || ps == GREATER_OR_EQUAL || ps == SHL_ASSIGN || ps == SHR_ASSIGN ||
       ps == LOG_AND || ps == LOG_OR || ps == EQUAL || ps == UNEQUAL)
      return true;
   // a < int (b), a > int (b): comparisons, when no list of template arguments is open
   if ((ps == LESS || ps == GREATER) && angle_stack.size () == 0 && func_depth > 0)
      return true;
   if (p == ":" && k < tok_pos && tok_cond.get ((tok_pos - 1 - k) % 16) != 0)
      return true;   // a ? b : int (x) (Qt 2 qglobal.h qRound)
   // for (init; int (x) != y; step): the condition or the step of a for statement (a ; in its
   // header - the header begins among the recent tokens, with no block between)
   if (p == ";" && cmm_lib_main != "")
      for (int j = k + 1; j < 15; j ++)
      {
         string q = recent_token (j);
         if (q == "" || q == "{" || q == "}") break;
         if (q == "(" && recent_token (j + 1) == "for") return true;
      }
   // PaperSize p = { int (w), int (h) }; - the first value of a list of initial values
   if (p == "{" && recent_token (k + 1) == "=" && func_depth > 0) return true;
   if (p == "" || p == ";" || p == "{" || p == "}" || p == ":" || p == ")" || p == "<" ||
       p == ">" || p == "::" || p == "~" || p == "]")
      return false;
   // QKeyEvent e (type, code, state, text, autor, int (text.length ())); in a function: the
   // brackets after the name of a local variable are read as parameters - int (x) is a value
   // there, unless a declarator follows (int (* f) (int))
   if ((p == "(" || p == ",") && params_scope.size () > 0 && cmm_lib_main != "" && func_depth > 0 && lib_decl_depth == 0)
      return ! lib_declarator_ahead ();
   if (p == "(" || p == ",")
      return params_scope.size () == 0;   // argument volani, ne parametr deklarace
   if (p == "static" || p == "extern" || p == "const" || p == "volatile" || p == "inline" ||
       p == "virtual" || p == "typedef" || p == "friend" || p == "register" || p == "mutable" ||
       p == "explicit" || p == "constexpr" || p == "typename" || p == "new" || p == "operator" ||
       p == "template" || p == "struct" || p == "class" || p == "enum" || p == "union" ||
       p == "else" || p == "do" || p == "public" || p == "private" || p == "protected" ||
       p == "auto" || p == "using")
      return false;
   if (p == "return" || p == "case" || p == "throw" || p == "sizeof") return true;
   char c = p [0];
   if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_') return false;   // jmeno (makro, typ)
   return true;   // operator, =, ?, [ ...
}

bool CmmCompiler::is_postfix_expression (CmmExpr * expr)
{
   bool result = true;

   // cecko: operator T () const; - konverzni operator ve tride (bez typu jako konstruktor),
   //        A::operator T () const {...} mimo tridu
   if (isSymbol (LPAREN))
   {
      CmmExpr * inner = expr;   // i inline operator T () (decl_specifier)
      if (CmmDeclSpec * ds = expr->toDeclSpec ())
         inner = ds->type_spec != nullptr ? ds->type_spec->toExpr () : nullptr;
      if (inner != nullptr && inner->kind == compoundName)
      {
         CmmCompoundName * cn = inner->toCompoundName ();
         CmmDecl * ctx = cn->left != nullptr ? cn->left->item_decl : nullptr;
         if (cn->right != nullptr && cn->right->kind == specialName && ctx != nullptr && ctx->toClass () != nullptr)
            if (CmmSpecialFuction * sf = cn->right->toSpecialFuction ())
               if (sf->conv != nullptr)
               {
                  inner->constructor_flag = true;
                  expr->constructor_flag = true;
                  return false;
               }
      }
      if (inner != nullptr && inner->kind == specialName && get_class () != nullptr)
         if (CmmSpecialFuction * sf = inner->toSpecialFuction ())
            if (sf->conv != nullptr)
            {
               inner->constructor_flag = true;
               expr->constructor_flag = true;
               return false;
            }
   }
   
   /*
   cout << "is_postfix_expression " << expr->type_flag << " " << kind_to_str (expr->kind);
   if (CmmSimpleName * simple_name = expr->toSimpleName ())
      cout << " " << simple_name->id;
   cout << endl;
   */
   
   if (expr->type_flag)
   {
      result = false;
      if (expr->kind == subexprExpr)
      {
         // after expression in parenthesis, avoid functon call in (int) (double) v

         result = (!expr->type_flag);
      }
      else if (isSymbol (LPAREN) /* cecko: tokenSym je kod symbolu, ne znak */)
      {
         // class name at the beginning of member declaration => constructor

         result = ((!expr->constructor_flag) && (!expr->destructor_flag));

         // cecko: T (a, b) - docasny objekt jen pro jmeno tridy;
         //        int (* f) (int) je deklarace (simpleType, decl_specifier, ...)
         if (expr->kind != simpleName && expr->kind != compoundName && expr->kind != templateName)
            result = false;   // cecko: i QList <int> () (docasny objekt sablony)
         else if (result && lib_decl_depth > 0 && ! lib_value_context () && lib_declarator_ahead ())
            result = false;   // library header: R (T::* m) (Args ...)
         // cecko: x = int (d) - pretypovani ve funkcnim zapisu (lower_operators => (int) d)
         if (expr->kind == simpleType && functional_cast_context ())
            result = true;
      }
      else if (isSymbol (DOT))
      {
         // class name . field name

         result = true;
      }
   }
   return result;
}

bool CmmCompiler::is_cast_expression (CmmExpr * expr)
{
   // is it type in parenthesis
   return (expr->kind == subexprExpr && expr->type_flag);
}

bool CmmCompiler::is_constructor (CmmItem * expr)
{
   // if (expr->constructor_flag)
   //    info ("is_constructor");

   // if (expr->destructor_flag)
   //    info ("is_destructor");
   
   return (expr->constructor_flag || expr->destructor_flag) /* && isSeparator ('(') */;
}

CmmClass * CmmCompiler::get_class ()
{
   return display.top()->toClass();
}

/********************************* NAMES  *********************************/

void CmmCompiler::copy_location (CmmBasic * target, CmmBasic * source)
{
   target->src_file = source->src_file;
   target->src_line = source->src_line;
   target->src_col  = source->src_col;
   // target->src_pos = source->src_pos;
   // target->src_end = source->src_end;
}

void CmmCompiler::copy_name_location (CmmBasic * target, CmmName * qual_name)
{
   CmmName * source = qual_name;
   if (source != nullptr)
   {
      if (source->kind == compoundName)
      {
         source = source->toCompoundName()->right;
      }
      copy_location (target, source);
      #if 0
         source->item_ref = target;
      #endif
   }
}

void CmmCompiler::copy_style (CmmDecl * target, CmmDecl * source)
{
   if (source != nullptr)
   {
      if (target->item_ink == 0)
      {
         target->item_ink = source->item_ink;
      }
      if (target->item_icon == 0)
      {
         target->item_icon = source->item_icon;
      }
   }
}

void CmmCompiler::clear_declaration (CmmName * qual_name)
{
   qual_name->item_decl = nullptr;
}

string get_simple_name (CmmBasic * qual_name)
{
   string result = "";
   if (qual_name != nullptr && qual_name->kind == simpleName)
   {
      result = qual_name->toSimpleName()->id;
   }
   return result;
}

string get_short_name (CmmName * qual_name)
{
   string result = "";
   if (qual_name->kind == simpleName)
   {
      result = qual_name->toSimpleName()->id;
   }
   #if 0
   else if (qual_name->kind == specialName)
   {
      result = qual_name->toSpecialFuction()->spec_func->spec_name;
   }
   #endif
   else if (qual_name->kind == compoundName)
   {
      result = get_short_name (qual_name->toCompoundName()->right);
   }
   else if (qual_name->kind == globalName)
   {
      result = get_short_name (qual_name->toGlobalName()->inner_name);
   }
   else if (qual_name->kind == destructorName)
   {
      result = '~' + get_short_name (qual_name->toDestructorName()->inner_name);
   }
   else if (qual_name->kind == templateName)
   {
      result = get_short_name (qual_name->toTemplateName()->left);
   }
   return result;
}

string get_name (CmmName * qual_name)
{
   string result = "";
   if (qual_name != nullptr)
   {
      if (qual_name->kind == simpleName)
      {
         result = qual_name->toSimpleName()->id;
      }
      #if 0
      else if (qual_name->kind == specialName)
      {
         result = qual_name->toSpecialFuction()->spec_name;
      }
      #endif
      else if (qual_name->kind == compoundName)
      {
         CmmCompoundName * compound_name = qual_name->toCompoundName();
         result = get_name (compound_name->left) + "::" + get_name (compound_name->right);
      }
      else if (qual_name->kind == globalName)
      {
         result = "::" + get_name (qual_name->toGlobalName()->inner_name);
      }
      else if (qual_name->kind == destructorName)
      {
         result = '~' + get_name (qual_name->toDestructorName()->inner_name);
      }
      else if (qual_name->kind == templateName)
      {
         result = get_name (qual_name->toTemplateName()->left) + "< ??? >";
      }
   }
   if (result == "")
   {
      result = "???";
   }
   return result;
}


/************************** NAMES - IDENTIFIERS ***************************/

void CmmCompiler::on_simple_name (CmmSimpleName * simple_name)
{
   string id = simple_name->id;
   if (! in_template_pattern ()) parser_overload_name (simple_name);
   // (a name in the body of a function of a header of the program that is read at once - static
   // inline string ctor_suffix (int inx) { return ... IntToStr (inx); } of c2c-impl.h: the
   // functions it names are needed as those named by the source, lib_lazy_run)
   if (lib_kept_program_body && tpl_root == nullptr && func_depth > 0) lib_kept_name_inx.store (lazy_names.size (), true);
   // (and in the body of an instance of a function template of a header - qMetaTypeId <QColor> ()
   // names QMetaTypeId2 <QColor>::qt_metatype_id, a method of a full specialization)
   if (tpl_root != nullptr && func_depth > 0 && cmm_lib_main != "" && tpl_root->lib_lazy_live < 0)
      tpl_root->lib_kept_name_inx.store (tpl_root->lazy_names.size (), true);
   (tpl_root != nullptr ? tpl_root : this)->lazy_names.add (simple_name);   // telo metody instance na pozadani   // id podle prejmenovane funkce (bod 7.4)
   // cecko: template <class T> - T je uvnitr sablony typ (prvni pruchod sablon, cmm-classes.cc)
   // stack objektu vytvorenych parserem (with_stack): ten umi vygenerovat jen
   // gram v /abc/cecko (C++/CMini), grm v Pythonu ne - proto jen bez PYTHON_GRM
   // (not the namespace of a parameter without a name: template <typename T, typename
   // std::enable_if <...>::type = nullptr> - "std" would hide every argument std::string)
   if (stack.size () >= 2 && stack.get (stack.size () - 2)->kind == templateTypeParam && id != "std" &&
       ! (isSymbol (SCOPE) && lookup (id) != nullptr && lookup (id)->toNamespace () != nullptr))
   {
      template_type_params.store (id, true);
      if (CmmTemplateTypeParam * tp = stack.get (stack.size () - 2)->toTemplateTypeParam ())
         if (tp->params != nullptr) template_tpl_params.store (id, true);
   }
   #if 0
   if (rename_dict.contains (id))
   {
      simple_name->id = rename_dict.get (id);
      // cout << "RENAME " << id << " to " << simple_name->id << endl;
   }
   #endif
}

void CmmCompiler::on_base_name (CmmName * qual_name)
{
   // lookup declaration

   CmmDecl * decl = nullptr;
   CmmScope * owner = nullptr;
   if (qual_name->kind == globalName)
   {
      // cecko: ::N::x, ::operator new - vnitrni jmeno neni jednoduche (hlavicky Qt, import.cc)
      CmmSimpleName * inner = qual_name->toGlobalName()->inner_name->toSimpleName();
      if (inner != nullptr)
         decl = searchScope (global_scope, inner->id);
   }
   else if (qual_name->kind == simpleName)
   {
      CmmSimpleName * simple_name = qual_name->toSimpleName ();
      string id = simple_name->id;
      // cout << "NAME id = " << id << endl;
      #if 1
      lookupItemAndOwner (id, decl, owner);
      #else
      decl = lookup (id);
      #endif
      // a friend function declared in the class (friend void qt_signal_handler (int); of
      // QSegfaultHandler, named by QSegfaultHandler::initialize): a function of the namespace
      // around the class - the name is that function when it is declared there (it was a member
      // of the class for the symbol, or a second function of the same name)
      if (cmm_lib_main != "" && decl != nullptr && owner != nullptr && owner->toClass () != nullptr && func_depth > 0)
         if (CmmSimpleDecl * fd = decl->toSimpleDecl ())
            if (fd->body == nullptr && owner->toClass ()->members != nullptr)
            {
               bool is_friend = false;
               for (CmmItem * item = owner->toClass ()->members->first; item != nullptr && ! is_friend; item = item->next)
                  if (CmmFriend * fr = item->toFriend ())
                     is_friend = fr->inner_declaration == fd;
               if (is_friend)
               {
                  CmmScope * sc = owner->item_context;
                  while (sc != nullptr && sc->toClass () != nullptr) sc = sc->item_context;
                  if (sc == nullptr) sc = global_scope;
                  CmmDecl * outer = searchScope (sc, id);
                  if (outer != nullptr && outer != decl && convSimpleDecl (outer) != nullptr &&
                      (convSimpleDecl (outer)->is_function || is_func_decl (convSimpleDecl (outer))))
                  {
                     decl = outer;
                     owner = sc;
                  }
               }
            }
      // cout << "BASIC " << decl << endl;
      if (decl == nullptr)
          custom_unknown_name (simple_name, decl);
      if (decl == nullptr && template_type_params.contains (id))
          qual_name->type_flag = true;
   }
   else if (qual_name->kind == compoundName)
   {
      CmmCompoundName * compound_name = qual_name->toCompoundName();
      if (compound_name->right->kind == simpleName)
      {
         string right_id = compound_name->right->toSimpleName()->id;
         CmmDecl * left_decl = compound_name->left->item_decl;
         if (isScope (left_decl))
         {
            CmmScope * left_scope = left_decl->toScope ();
            decl = searchScope (left_scope, right_id);
         }
      }
   }
   else if (qual_name->kind == templateName)
   {
      CmmTemplateName * tn = qual_name->toTemplateName ();
      decl = tn->left->item_decl;
      if (tn->item_decl != nullptr && use_ast_templates ()) decl = tn->item_decl;   // instance (tpl_instantiate_class)
   }

   // class, enum or typedef => type
   if (isTypeObject (decl))
   {
      qual_name->type_flag = true;
   }

   // constructor or destructor on the beginning of member declaration
   if (remember_destructor)
   {
      // cecko: i dopredna deklarace class X; (jiny objekt nez trida)
      CmmClass * dcls = get_class ();
      if (decl == dcls || (decl != nullptr && dcls != nullptr && decl->toClass () != nullptr && decl->item_name == dcls->item_name))
      {
         qual_name->destructor_flag = true;
         // info ("destructor_flag : " + get_class ()->item_name);
      }
      remember_destructor = false;
      remember_constructor = false;
   }

   if (remember_constructor)
   {
      CmmClass * cls = get_class ();
      // cecko: i jina deklarace tridy se stejnym jmenem (friend class CmmInitList; v bazi)
      if (decl == cls || (decl != nullptr && cls != nullptr && decl->item_qual == cls->item_qual) ||
          (decl != nullptr && cls != nullptr && decl->toClass () != nullptr && decl->item_name == cls->item_name))
      { 
         qual_name->constructor_flag = true;
         // info ("constructor_flag : " + cls->item_name);
      }
      remember_constructor = false;
   }

   // store item_decl, name_owner
   if (decl != nullptr)
   {
      qual_name->item_decl = decl;
      qual_name->item_type = type_from_decl (decl);
      
      if (qual_name->template_instance == nullptr) 
          qual_name->template_instance = decl->template_instance;
   }
   
   if (decl != nullptr && owner == decl->item_context)
   {
      owner = nullptr;
   }

   if (owner != nullptr)
   {
      qual_name->item_owner = owner;
      // cout  << "NAME " << get_name (qual_name) << " OWNER " << owner->item_qual << endl;
   }
   
   custom_base_name (qual_name);
}

/******************************* IDENTIFIER *******************************/

void CmmCompiler::on_ident_expr (CmmName * expr)
{
   markUsage (expr, expr->item_decl);

   if (expr->kind == simpleName)
   {
      // cout << "IDENT_EXPR " << get_simple_name (expr) << " ... " << expr->type_flag << " " << kind_to_str (expr->kind) << endl;
      #if 0
      if (expr->name_owner != nullptr)
      {
         owner = expr->name_owner;
         string txt = "";
         if (owner->owner_obj != nullptr)
         {
            txt = owner->owner_obj->item_qual;
         }
         if (owner->owner_expr != nullptr)
         {
            expr = owner->owner_expr;
            if (expr->kind == simpleName)
            {
               txt = expr->id;
            }
            else
            {
               txt = "(expression)";
            }
         }
         if (txt == "")
         {
            txt = owner->item_qual;
         }
         markOwner (expr, txt);
      }
      #endif
   }

   // true or false
   #if 0
   if (expr->kind == simpleName)
   {
      string ident = expr->toSimpleName()->id;
      if (ident == "true")
      {
         expr->item_value = true;
      }
      else if (ident == "false")
      {
         expr->item_value = false;
      }
   }
   if (expr->item_decl->item_value)
   {
      expr->item_value = expr->item_decl->item_value;
   }
   #endif
}

/********************************* FIELD *********************************/

void CmmCompiler::field (CmmAccessExpr * expr, bool ptr)
{
   CmmExpr * left = expr->left;
   CmmExpr * right = expr->field_name;

   CmmType * left_type = strip_reference (left->item_type); // cecko: Item * & p => p->x

   // (n = reinterpret_cast <Node *> (p.at (i)))->t () of QList <T>::removeAll: the type of an
   // assignment in parentheses is the type of its left side
   if (left_type == nullptr && cmm_lib_main != "")
   {
      CmmExpr * inner = left;
      int guard = 0;
      while (inner != nullptr && inner->kind == subexprExpr && guard < 20) { inner = inner->toSubexprExpr ()->param; guard ++; }
      if (inner != nullptr && inner != left && inner->kind == assignExpr)
         if (CmmBinaryExpr * be = inner->toBinaryExpr ())
            if (be->left != nullptr && be->left->item_type != nullptr)
            {
               left_type = strip_reference (be->left->item_type);
               left->item_type = be->left->item_type;
            }
   }

   // a member of a temporary object, T (args).f (...): the class named by the call
   // (qWarning (...) of Qt is QMessageLogger (file, line, function).warning (...))
   if (left_type == nullptr && ! ptr && cmm_lib_main != "")
      if (CmmCallExpr * tc = left->toCallExpr ())
         if (tc->left != nullptr && tc->left->kind == simpleName && tc->left->item_decl != nullptr)
            if (CmmClass * tcls = tc->left->item_decl->toClass ())
            {
               left_type = complete_class (tcls);
               left->item_type = left_type;
            }

   if (ptr)
   {
       if (left_type != nullptr && left_type->kind == pointerDeclarator)
       {
           CmmPointerDeclarator * ptr_type = left_type->toPointerDeclarator ();
           left_type = strip_reference (ptr_type->type_from);   // cecko: const T * p => T
       }
   }
   
   CmmScope * scope = nullptr;
   if (isNamespaceOrClass (left_type))
   {
      scope = left_type->toScope ();
      if (CmmClass * c = scope->toClass ())
         scope = complete_class (c);   // cecko: typ z dopredne deklarace
   }
   
   // cecko: p->Base::f () - jmeno baze (obvykle viditelne vsude), pak f v bazi
   CmmExpr * name_expr = right;
   if (scope != nullptr)
      if (CmmCompoundName * cn = right->toCompoundName ())
      {
         string qual = get_simple_name (cn->left);
         CmmDecl * qdecl = searchScope (scope, qual);
         if (qdecl == nullptr) qdecl = lookup (qual);
         if (qdecl != nullptr)
            if (CmmTypedef * td = qdecl->toTypedef ())
               if (td->item_type != nullptr && td->item_type->toClass () != nullptr)
                  qdecl = td->item_type->toClass ();
         CmmClass * qcls = qdecl == nullptr ? nullptr : qdecl->toClass ();
         if (qcls != nullptr)
         {
            qcls = complete_class (qcls);
            cn->left->item_decl = qcls;
            scope = qcls;
            name_expr = cn->right;
         }
      }

   // sablona metody s explicitnimi argumenty: a.conv <double> - jmeno je vlevo
   if (CmmTemplateName * ftn = name_expr->toTemplateName ())
      if (ftn->left != nullptr) name_expr = ftn->left;

   if (scope != nullptr)
   {
       string name = get_simple_name (name_expr);
       
       right->item_decl = searchScope (scope, name);
       if (name_expr != right) name_expr->item_decl = right->item_decl;
       right->item_type = type_from_decl (right->item_decl);
       
       if (right->item_decl != nullptr)
       {
          right->item_owner = scope;
       }

       expr->item_decl = right->item_decl;
       expr->item_type = right->item_type;
       
       expr->template_instance = left->template_instance; 
       
       markUsage (right, right->item_decl);
   }
   
#if 0
   #if 0
   if (right->kind == templateName)
   {
      right->id = right->left->id;
   }
   #endif
   CmmDecl * decl = nullptr;
   if (left->item_type != nullptr)
   {
      CmmType * type = left->item_type;
      if (CmmPointerDeclarator * compound = convPointerDeclarator (type))
      {
         type = compound->type_from;
      }
      decl = type->toDecl ();
   }
   else if (left->item_decl != nullptr)
   {
      decl = left->item_decl;
      if (decl->kind != classDecl && decl->kind != enumDecl && decl->kind != typedefDecl)
      {
         decl = nullptr;
      }
   }
   if (CmmScope * scope = convScope (decl))
   {
      right->item_decl = scope->get (get_simple_name (right)); // ?!
      expr->item_decl = right->item_decl;
      if (right->item_decl->item_type != nullptr)
      {
         expr->item_type = right->item_decl->item_type;
      }
      markUsage (right, right->item_decl);
   }
#endif

}

void CmmCompiler::on_field_expr (CmmFieldExpr * expr)
{
   copy_location (expr, expr->left);
   field (expr, false);
   custom_field (expr);
}

void CmmCompiler::on_ptr_field_expr (CmmPtrFieldExpr * expr)
{
   copy_location (expr, expr->left);
   field (expr, true);
   custom_ptr_field (expr);
}

/******************* TEMPLATE, CONSTRUCTOR, DESTRUCTOR *******************/

bool CmmCompiler::is_template_name (CmmName * qual_name)
{
   // is declaration a template declaration

   CmmDecl * decl = qual_name->item_decl;
   // a.conv <double> (1), h->as <int> (): jmeno za . / -> je sablona metody tridy leve strany
   // zasobnik parseru: ... CmmFieldExpr (field_name zatim prazdne), jmeno (parse_simple_name)
   CmmBasic * under = nullptr;
   if (stack.size () > 1 && stack.get (stack.size () - 1) == qual_name) under = stack.get (stack.size () - 2);
   if (under != nullptr && qual_name->kind == simpleName)
      if (CmmAccessExpr * acc = under->toAccessExpr ())
         if (acc->field_name == nullptr && acc->left != nullptr)
         {
            CmmType * lt = strip_reference (acc->left->item_type);
            if (acc->kind == ptrFieldExpr && lt != nullptr && lt->kind == pointerDeclarator)
               lt = strip_reference (lt->toPointerDeclarator ()->type_from);
            if (isNamespaceOrClass (lt))
            {
               CmmScope * sc = lt->toScope ();
               if (CmmClass * c = sc->toClass ()) sc = complete_class (c);
               if (sc != nullptr)
                  decl = searchScope (sc, qual_name->toSimpleName ()->id);
            }
         }
   bool result = decl!= nullptr && decl->template_decl != nullptr;
   // --lib-headers: the name found as a friend declared in a class (template <typename T> friend
   // T qvariant_cast (const QVariant &); - seen from the text of an instance of a method template
   // of the class): the function templates of that name in the enclosing scopes
   if (! result && cmm_lib_main != "" && decl != nullptr && qual_name->kind == simpleName && isSymbol (LESS))
      if (CmmSimpleDecl * fd = decl->toSimpleDecl ())
         if ((fd->is_function || is_func_decl (fd)) && fd->item_context != nullptr && fd->item_context->toClass () != nullptr)
         {
            CmmScope * sc = fd->item_context;
            for (int guard = 0; sc != nullptr && sc->toClass () != nullptr && guard < 20; guard ++) sc = sc->item_context;
            for (int k = 0; sc != nullptr && k < sc->item_list.size () && ! result; k ++)
               if (CmmSimpleDecl * o = convSimpleDecl (sc->item_list.get (k)))
                  if (o->item_name == fd->item_name && o->template_decl != nullptr) result = true;
         }
   // the name found as an ordinary function that overloads a function template (inline void
   // qt_memconvert (qrgb666 *, const quint32 *, int) after template <class DST, class SRC> void
   // qt_memconvert (DST *, const SRC *, int)): qt_memconvert <DST, SRC> (...) names the template
   if (! result && decl != nullptr && decl->template_decl == nullptr && qual_name->kind == simpleName && isSymbol (LESS))
      if (CmmSimpleDecl * fd = decl->toSimpleDecl ())
         if ((fd->is_function || is_func_decl (fd)) && fd->item_context != nullptr)
         {
            CmmScope * sc = fd->item_context;
            for (int k = 0; k < sc->item_list.size () && ! result; k ++)
               if (CmmSimpleDecl * o = convSimpleDecl (sc->item_list.get (k)))
                  if (o->item_name == fd->item_name && o->template_decl != nullptr) result = true;
         }
   if (template_keyword)
   {
      template_keyword = false;
      if (isSymbol (LESS)) result = true;
   }
   // library header: template template parameter (template <template <class> class F>)
   if (! result && lib_decl_depth > 0 && qual_name->kind == simpleName &&
       template_tpl_params.contains (qual_name->toSimpleName ()->id))
      result = true;

   // cecko: std::x <...> - standardni knihovna se necte (#include se preskakuje)
   if (decl == nullptr && qual_name->kind == compoundName)
   {
      CmmName * left = qual_name->toCompoundName ()->left;
      while (left != nullptr && left->kind == compoundName) left = left->toCompoundName ()->left;
      if (left != nullptr && left->kind == simpleName && left->toSimpleName ()->id == "std")
         result = true;
   }
   // bool result = decl->toClass () != nullptr; // !?
   
   /*
   if (qual_name->kind == simpleName && qual_name->id == "value")
   {
      result = true;
   }
   */
   return result;
}

void CmmCompiler::on_template_declaration (CmmTemplate * decl) 
{
   pending_template = nullptr;
   tpl_extern = false;
   tpl_depth --;
   if (lib_decl_depth > 0)
   {
      // library header: only the pattern (no instances, specializations are plain declarations)
      tpl_spec_decl = nullptr;
      if (decl->inner_declaration != nullptr &&
          ! (decl->inner_declaration->toClass () != nullptr &&
             (tpl_root != nullptr ? tpl_root : this)->lib_spec_used.contains (decl->inner_declaration->toClass ())))
         decl->inner_declaration->template_decl = decl;
      // the definition of a function template after its declaration with default values
      // (template <typename T> T qFindChild (const QObject *, const QString & = QString ());):
      // the values belong to the definition too - calls and instances are made from it
      if (CmmSimpleDecl * def = decl->inner_declaration != nullptr ? decl->inner_declaration->toSimpleDecl () : nullptr)
         if (def->body != nullptr && def->item_name != "" && def->item_context != nullptr)
         {
            CmmScope * sc = def->item_context;
            CmmItemSect * dp = params_of (def);
            for (int k = 0; k < sc->item_list.size () && dp != nullptr; k ++)
            {
               CmmSimpleDecl * other = convSimpleDecl (sc->item_list.get (k));
               if (other == nullptr || other == def || other->item_name != def->item_name ||
                   other->template_decl == nullptr || other->body != nullptr) continue;
               CmmItemSect * op = params_of (other);
               if (op == nullptr) continue;
               int nd = 0, no = 0;
               bool any = false, same = true;
               for (CmmItem * x = dp->first; x != nullptr; x = x->next) nd ++;
               for (CmmItem * x = op->first; x != nullptr; x = x->next) no ++;
               if (nd != no) continue;
               CmmItem * y = op->first;
               for (CmmItem * x = dp->first; x != nullptr && y != nullptr; x = x->next, y = y->next)
               {
                  CmmSimpleDecl * xd = x->toSimpleDecl ();
                  CmmSimpleDecl * yd = y->toSimpleDecl ();
                  if (xd == nullptr || yd == nullptr) { same = false; break; }
                  // (the same types: qFindChildren has variants with a QString and a QRegExp)
                  if (tpl_ast_arg_text (xd->item_type != nullptr ? xd->item_type : declared_type (xd->type_spec, xd->declarator)) !=
                      tpl_ast_arg_text (yd->item_type != nullptr ? yd->item_type : declared_type (yd->type_spec, yd->declarator)))
                  { same = false; break; }
                  if (yd->init != nullptr && xd->init == nullptr) any = true;
               }
               if (! same || ! any) continue;
               y = op->first;
               for (CmmItem * x = dp->first; x != nullptr && y != nullptr; x = x->next, y = y->next)
                  if (y->toSimpleDecl ()->init != nullptr && x->toSimpleDecl ()->init == nullptr)
                     x->toSimpleDecl ()->init = y->toSimpleDecl ()->init;
               break;
            }
         }
      // a method of a class template defined outside of the class, with the tokens of its body
      // (lib_tpl_body_wanted): every instance of the class gets the definition with its arguments
      if (use_ast_templates () && tpl_root == nullptr && tpl_depth == 0)
         if (CmmSimpleDecl * def = decl->inner_declaration != nullptr ? decl->inner_declaration->toSimpleDecl () : nullptr)
            if (cmm_lib_tpl_bodies.contains (def))
               if (CmmClass * cls = tpl_member_class (def))
                  if (! tpl_partial_member (def, decl))
                  {
                     tpl_member_defs.add (def);
                     for (int k = 0; k < tpl_inst_names.size (); k ++)   // the instances made already
                     {
                        string inst = tpl_inst_names.get (k);
                        if (tpl_inst_pattern.contains (inst) && tpl_inst_pattern.get (inst) == cls->item_name &&
                            ! tpl_inst_partial.contains (inst))
                           tpl_member_instance (def, inst);
                     }
                  }
      return;
   }
   // template <class T> template <class U> U Box <T>::add (U x) - sablona metody sablony tridy mimo
   // tridu: pro kazdou instanci Box_int text template <class U> U Box_int::add (U x) (bod 7.23)
   if (use_ast_templates ())
      if (CmmTemplate * inner = decl->inner_declaration != nullptr ? decl->inner_declaration->toTemplate () : nullptr)
         if (CmmSimpleDecl * def = inner->inner_declaration != nullptr ? inner->inner_declaration->toSimpleDecl () : nullptr)
            if (CmmClass * cls = tpl_member_class (def))
            {
               inner->template_decl = decl;
               CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
               root->tpl_member_tpl_defs.add (decl);
               for (int k = 0; k < root->tpl_inst_names.size (); k ++)
               {
                  string inst = root->tpl_inst_names.get (k);
                  if (root->tpl_inst_pattern.contains (inst) && root->tpl_inst_pattern.get (inst) == cls->item_name)
                     tpl_member_tpl_instance (decl, inst);
               }
               return;
            }
   if (tpl_spec_decl != nullptr && decl->inner_declaration == tpl_spec_decl)
   {
      tpl_spec_decl = nullptr;   // uplna specializace je obycejna deklarace (on_added_declaration)
      if (CmmClass * cls = decl->inner_declaration->toClass ())   // .ti: hash specializace
      {
         Sequence <string> none;
         CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
         root->tpl_hash_add (cls->item_name, tpl_instance_text (cls, cls->item_name, cls->item_name, none, none));
         root->tpl_spec_names.add (cls->item_name);
      }
      return;
   }
   // template <> int Box <int>::get () { ... }, template int Box <short>::id (); (bod 7.22)
   if (use_ast_templates () && (tpl_explicit_spec (decl) || tpl_explicit_inst (decl)))
      if (CmmSimpleDecl * def = decl->inner_declaration->toSimpleDecl ())
         if (CmmSimpleDecl * m = tpl_instance_member (def))
         {
            if (tpl_explicit_spec (decl))
            {
               tpl_member_specialization (def, m);
               return;   // obycejna definice metody instance mimo tridu
            }
            decl->inner_declaration->template_decl = decl;   // deklarace se nepreklada
            if (m->template_decl != nullptr)   // template long Box <int>::add <long> (long); (bod 7.27)
            {
               tpl_member_template_explicit (def, m);
               return;
            }
            if (tpl_extern) { (tpl_root != nullptr ? tpl_root : this)->tpl_extern_list.add (m); return; }
            tpl_member_explicit (m);
            return;
         }
   decl->inner_declaration->template_decl = decl;
   if (CmmSimpleDecl * fd = decl->inner_declaration->toSimpleDecl ())   // jmena funkcnich sablon (tpl_call)
   {
      CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
      root->tpl_func_names.store (fd->item_name, true);
   }
   // sablony v AST: metoda sablony tridy mimo tridu (template <class T> void St <T>::push (T x))
   if (use_ast_templates ())
      if (CmmSimpleDecl * def = decl->inner_declaration->toSimpleDecl ())
         if (CmmClass * cls = tpl_member_class (def))
         {
            CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
            if (tpl_depth > 0) return;   // vnitrni template <class U> - zpracuje vnejsi sablona
            if (tpl_partial_member (def, decl))   // template <class T> int Box <T *>::f () (bod 7.26)
            {
               CmmClass * partial = tpl_partial_of_member (def, decl, cls);
               if (partial == nullptr)
               {
                  error ("No partial specialization of " + cls->item_name + " matches this member definition");
                  return;
               }
               root->tpl_partial_member_defs.add (def);
               root->tpl_partial_member_of.store (def, partial);
               for (int k = 0; k < root->tpl_inst_names.size (); k ++)   // instance uz vznikly
               {
                  string inst = root->tpl_inst_names.get (k);
                  if (root->tpl_inst_partial.contains (inst) && root->tpl_inst_partial.get (inst) == partial)
                     tpl_partial_member_instance (def, inst);
               }
               return;
            }
            root->tpl_member_defs.add (def);
            for (int k = 0; k < root->tpl_inst_names.size (); k ++)   // instance uz vznikly
            {
               string inst = root->tpl_inst_names.get (k);
               if (root->tpl_inst_pattern.contains (inst) && root->tpl_inst_pattern.get (inst) == cls->item_name &&
                   ! root->tpl_inst_partial.contains (inst))   // ne instance z castecne specializace
                  tpl_member_instance (def, inst);
            }
         }
}

/* text argumentu obsahuje parametr sablony (Box <U *>, Box <Pair <U, int> >) - neni to instance */
bool CmmCompiler::tpl_uses_param (string text)
{
   // (template_type_params has the names of the parameters of every template read so far. Outside
   // of a pattern no parameter is in scope: there a name that is a class, a typedef or an enum is
   // that type - struct Key in class QFontCache with typedef QMap <Key, QFontEngineData *>
   // EngineDataCache; and template <class Key, class T> class QMap. --lib-headers only.)
   bool real_types = cmm_lib_main != "" && ! in_template_pattern () && tpl_root == nullptr;
   string cur = "";
   for (int k = 0; k <= (int) text.length (); k ++)
   {
      char c = k < (int) text.length () ? text [k] : ' ';
      if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_') { cur = cur + text.substr (k, 1); continue; }
      // (a name after :: is a member of the scope before it - QFontCache::Key - not a parameter)
      int start = k - (int) cur.length ();
      bool qualified = real_types && start >= 2 && text [start - 1] == ':' && text [start - 2] == ':';
      if (cur != "" && template_type_params.contains (cur) && ! qualified)
      {
         CmmDecl * d = real_types ? lookup (cur) : nullptr;
         if (d == nullptr || (d->toClass () == nullptr && d->toTypedef () == nullptr && d->toEnum () == nullptr)) return true;
      }
      cur = "";
   }
   return false;
}

/* ---- castecne specializace (bod 7.21) ---- */

/* text typu na tokeny: jmena, '*', '&', '<', '>', ',' */
static void tpl_tokens (string text, Sequence <string> & out)
{
   string cur = "";
   for (int k = 0; k <= (int) text.length (); k ++)
   {
      char c = k < (int) text.length () ? text [k] : ' ';
      if (c == ' ' || c == '\t' || c == '*' || c == '&' || c == '<' || c == '>' || c == ',')
      {
         if (cur != "") out.add (cur);
         cur = "";
         if (c != ' ' && c != '\t') out.add (text.substr (k, 1));
      }
      else cur = cur + text.substr (k, 1);
   }
}

static string tpl_join (Sequence <string> & toks, int from, int to)
{
   string r = "";
   for (int k = from; k < to; k ++) r = r + (k > from ? " " : "") + toks.get (k);
   return r;
}

/* vzor (tokeny s parametry) proti argumentum (tokeny); parametr vaze neprazdny vyvazeny usek bez
   ',' na nejvyssi urovni; bind: "" = nevazany */
static bool tpl_text_match (Sequence <string> & pat, int pi, Sequence <string> & act, int ai, Dictionary <string, string> & bind)
{
   if (pi == pat.size ()) return ai == act.size ();
   string tok = pat.get (pi);
   if (bind.contains (tok))
   {
      string val = bind.get (tok);
      if (val != "")
      {
         Sequence <string> vt;
         tpl_tokens (val, vt);
         if (ai + vt.size () > act.size ()) return false;
         for (int k = 0; k < vt.size (); k ++) if (vt.get (k) != act.get (ai + k)) return false;
         return tpl_text_match (pat, pi + 1, act, ai + vt.size (), bind);
      }
      int depth = 0;
      for (int end = ai; end < act.size (); end ++)
      {
         string t = act.get (end);
         if (t == "<") depth ++;
         if (t == ">") depth --;
         if (depth < 0 || (depth == 0 && t == ",")) break;
         if (depth != 0) continue;
         bind.store (tok, tpl_join (act, ai, end + 1));
         if (tpl_text_match (pat, pi + 1, act, end + 1, bind)) return true;
         bind.store (tok, "");
      }
      return false;
   }
   if (ai >= act.size () || act.get (ai) != tok) return false;
   return tpl_text_match (pat, pi + 1, act, ai + 1, bind);
}

/* vzory argumentu castecne specializace proti textu argumentu (oddelene " , ") */
static bool tpl_partial_match (string pattern_args, Sequence <string> & params, string actual, Sequence <string> & bound)
{
   Sequence <string> pat;
   Sequence <string> act;
   tpl_tokens (pattern_args, pat);
   tpl_tokens (actual, act);
   Dictionary <string, string> bind;
   for (int k = 0; k < params.size (); k ++) bind.store (params.get (k), "");
   if (! tpl_text_match (pat, 0, act, 0, bind)) return false;
   for (int k = 0; k < params.size (); k ++)
   {
      if (bind.get (params.get (k)) == "") return false;   // parametr neodvozeny
      bound.add (bind.get (params.get (k)));
   }
   return true;
}

/* argument s instanci sablony (Pair_int_int) zpet jako Pair < int , int > - pro vzory
   Box <Pair <T, int> > */
static string tpl_expand_arg (CmmCompiler * root, string arg, int depth)
{
   Sequence <string> toks;
   tpl_tokens (arg, toks);
   string r = "";
   for (int k = 0; k < toks.size (); k ++)
   {
      string t = toks.get (k);
      if (depth < 20 && root->tpl_inst_args.contains (t) && root->tpl_inst_pattern.contains (t))
      {
         string rec = root->tpl_inst_args.get (t);
         string inner = "";
         int start = 0;
         for (int i = 0; i <= (int) rec.length (); i ++)
            if (i == (int) rec.length () || rec [i] == '\t')
            {
               inner = inner + (inner != "" ? " , " : "") + tpl_expand_arg (root, rec.substr (start, i - start), depth + 1);
               start = i + 1;
            }
         t = root->tpl_inst_pattern.get (t) + " < " + inner + " >";
      }
      r = r + (r != "" ? " " : "") + t;
   }
   return r;
}

/* text vzoru argumentu castecne specializace; sablona v argumentu (Box <Pair <T, int> >) ze syntaxe -
   typ je uz trida vzoru Pair bez argumentu */
string CmmCompiler::tpl_partial_text (CmmType * type_spec, CmmDeclarator * declarator)
{
   CmmType * ts = type_spec;
   bool is_const = false;
   while (ts != nullptr)
   {
      if (CmmDeclSpec * ds = ts->toDeclSpec ()) ts = ds->type_spec;
      else if (CmmConstSpecifier * cs = ts->toConstSpecifier ()) { is_const = true; ts = cs->type_spec; }
      else break;
   }
   CmmTemplateName * tn = ts != nullptr ? ts->toTemplateName () : nullptr;
   if (tn == nullptr) return tpl_ast_arg_text (declared_type (type_spec, declarator));
   string r = string (is_const ? "const " : "") + get_simple_name (tn->left) + " <";
   bool any = false;
   for (CmmTemplateArg * a = tn->template_args != nullptr ? tn->template_args->first : nullptr; a != nullptr; a = a->next)
   {
      string t = "";
      if (CmmSimpleDecl * sd = a->value != nullptr ? a->value->toSimpleDecl () : nullptr)
         t = tpl_partial_text (sd->type_spec, sd->declarator);
      else
         t = tpl_arg_value (a);
      if (t == "") return "";
      r = r + (any ? " , " : " ") + t;
      any = true;
   }
   r = r + " >";
   for (CmmDeclarator * d = declarator; d != nullptr; d = d->inner_declarator)
      if (d->toPointerDeclarator () != nullptr || d->toArrayDeclarator () != nullptr) r = r + " *";
   return r;
}

/* template <class T> class Box <T *> { ... }: trida dostane jmeno Box__cm_partial_N (nezakryje
   vzor Box) a zapise se k primarnimu vzoru; zustava vzorem (template_decl, backendy ji preskoci) */
bool CmmCompiler::tpl_class_partial (CmmClass * cls)
{
   if (! use_ast_templates () || pending_template == nullptr || pending_template->params == nullptr ||
       pending_template->params->first == nullptr || cls->template_params == nullptr) return false;
   CmmClass * primary = convClass (lookup (cls->item_name));
   if (primary == nullptr || primary->template_decl == nullptr)
   {
      error ("Partial specialization of non-template " + cls->item_name);
      return false;
   }
   string text = "";
   for (CmmTemplateParam * p = cls->template_params->first; p != nullptr; p = p->next)
   {
      CmmTemplateNormalParam * np = p->toTemplateNormalParam ();
      if (np == nullptr || np->type_spec == nullptr) return false;
      string a = tpl_partial_text (np->type_spec, np->declarator);
      if (a == "") return false;
      text = text + (text != "" ? " , " : "") + a;
   }
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   root->tpl_partial_count ++;
   cls->name = cls->item_name + "__cm_partial_" + IntToStr (root->tpl_partial_count);
   cls->item_name = cls->name;
   root->tpl_partials.add (cls);
   root->tpl_partial_primary.store (cls, primary);
   root->tpl_partial_args.store (cls, text);
   return true;
}

/* nejspecifictejsi castecna specializace pro argumenty (nullptr - primarni vzor); P1 je aspon tak
   specificka jako P2, kdyz vzor P2 odpovida vzoru P1 (parametry P1 jako pevna jmena) */
CmmClass * CmmCompiler::tpl_choose_partial (CmmClass * pattern, Sequence <string> & args, Sequence <string> & bound)
{
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   if (root->tpl_partials.size () == 0) return nullptr;
   string actual = "";
   for (int k = 0; k < args.size (); k ++) actual = actual + (k > 0 ? " , " : "") + tpl_expand_arg (root, args.get (k), 0);
   Sequence <CmmClass *> cands;
   for (int k = 0; k < root->tpl_partials.size (); k ++)
   {
      CmmClass * p = root->tpl_partials.get (k);
      if (root->tpl_partial_primary.get (p) != pattern && complete_class (root->tpl_partial_primary.get (p)) != complete_class (pattern)) continue;
      Sequence <string> params;
      Sequence <string> defaults;
      tpl_template_params (p->template_decl, params, defaults);
      Sequence <string> b;
      if (tpl_partial_match (root->tpl_partial_args.get (p), params, actual, b)) cands.add (p);
   }
   CmmClass * best = nullptr;
   int best_cnt = 0;
   for (int i = 0; i < cands.size (); i ++)
   {
      CmmClass * p1 = cands.get (i);
      bool most = true;
      for (int j = 0; j < cands.size () && most; j ++)
      {
         if (i == j) continue;
         CmmClass * p2 = cands.get (j);
         Sequence <string> pp2;
         Sequence <string> dd2;
         tpl_template_params (p2->template_decl, pp2, dd2);
         Sequence <string> pp1;
         Sequence <string> dd1;
         tpl_template_params (p1->template_decl, pp1, dd1);
         Sequence <string> tmp;
         bool p1_ge_p2 = tpl_partial_match (root->tpl_partial_args.get (p2), pp2, root->tpl_partial_args.get (p1), tmp);
         Sequence <string> tmp2;
         bool p2_ge_p1 = tpl_partial_match (root->tpl_partial_args.get (p1), pp1, root->tpl_partial_args.get (p2), tmp2);
         if (! p1_ge_p2 || p2_ge_p1) most = false;
      }
      if (most) { best = p1; best_cnt ++; }
   }
   if (cands.size () > 0 && best_cnt != 1)
   {
      error ("Ambiguous partial specialization of " + pattern->item_name + " <" + actual + ">");
      return nullptr;
   }
   if (best == nullptr) return nullptr;
   Sequence <string> params;
   Sequence <string> defaults;
   tpl_template_params (best->template_decl, params, defaults);
   tpl_partial_match (root->tpl_partial_args.get (best), params, actual, bound);
   return best;
}

/* template <> (uplna specializace) */
bool CmmCompiler::tpl_explicit_spec (CmmTemplate * t)
{
   return t != nullptr && t->params != nullptr && t->params->first == nullptr;
}

/* template class Box <int>; template int sq <int> (int); (bez <>) - explicitni instance (bod 7.19) */
bool CmmCompiler::tpl_explicit_inst (CmmTemplate * t)
{
   return t != nullptr && t->params == nullptr;
}

/* explicitni instance: v jednotce s template - tela vsech metod, slabe globalni symboly (C weak,
   pasm STB_WEAK, LLVM weak_odr); s extern template - jen deklarace (definice v jine jednotce) */
void CmmCompiler::tpl_explicit_mark (CmmDecl * inst)
{
   if (inst == nullptr) return;
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   if (tpl_extern) root->tpl_extern_list.add (inst);
   else
   {
      root->tpl_explicit_list.add (inst);
      cm_mark_explicit (inst);
   }
}

/* template class Box <int>; - instance Box_int; deklarace sama dostane jmeno cm_explicit_N
   a zustane vzorem (backendy ji preskoci) */
bool CmmCompiler::tpl_class_explicit (CmmClass * cls)
{
   if (! use_ast_templates () || ! tpl_explicit_inst (pending_template) || cls->template_params == nullptr) return false;
   CmmClass * pattern = convClass (lookup (cls->item_name));
   if (pattern == nullptr || pattern->template_decl == nullptr)
   {
      error ("Explicit instantiation of non-template " + cls->item_name);
      return false;
   }
   Sequence <string> params;
   Sequence <string> defaults;
   tpl_template_params (pattern->template_decl, params, defaults);
   Sequence <string> args;
   for (CmmTemplateParam * p = cls->template_params->first; p != nullptr; p = p->next)
   {
      CmmTemplateNormalParam * np = p->toTemplateNormalParam ();
      if (np == nullptr || np->type_spec == nullptr) return false;
      args.add (tpl_ast_arg_text (declared_type (np->type_spec, np->declarator)));
   }
   for (int k = args.size (); k < params.size (); k ++)
      if (defaults.get (k) != "") args.add (defaults.get (k));
   if (args.size () != params.size ())
   {
      error ("Wrong number of template arguments in explicit instantiation of " + cls->item_name);
      return false;
   }
   string alias = tpl_instantiate_class_args (pattern, args);
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   tpl_explicit_mark (root->tpl_inst.contains (alias) ? root->tpl_inst.get (alias) : nullptr);
   tpl_explicit_count ++;
   cls->name = "cm_explicit_" + IntToStr (tpl_explicit_count);
   cls->item_name = cls->name;
   return true;
}

/* template double sq <double> (double); template long sq (long); - instance funkcni sablony
   (argumenty explicitne nebo odvozene z typu parametru); deklarace dostane jmeno cm_explicit_N */
bool CmmCompiler::tpl_function_explicit (CmmSimpleDecl * decl, CmmDeclarator * declarator)
{
   if (! use_ast_templates () || ! tpl_explicit_inst (pending_template)) return false;
   CmmDeclarator * basic = get_basic_declarator (declarator);
   CmmBasicDeclarator * bd = basic != nullptr ? basic->toBasicDeclarator () : nullptr;
   if (bd == nullptr || bd->qual_name == nullptr) return false;
   if (CmmCompoundName * cn = bd->qual_name->toCompoundName ())   // Box <short>::id - metoda (bod 7.22)
      if (cn->left != nullptr && cn->left->toTemplateName () != nullptr) return false;
   CmmTemplateName * tn = bd->qual_name->toTemplateName ();
   CmmExpr * left = tn != nullptr ? tn->left : bd->qual_name;
   CmmSimpleDecl * first = convSimpleDecl (left != nullptr ? left->item_decl : nullptr);
   if (first == nullptr || first->template_decl == nullptr)
   {
      error ("Explicit instantiation of non-template function");
      return false;
   }
   // parametry deklarace jako argumenty volani (typy), vyber vzoru jako pri volani
   CmmFunctionDeclarator * fd = nullptr;
   for (CmmDeclarator * d = declarator; d != nullptr && fd == nullptr; d = d->inner_declarator)
      fd = d->toFunctionDeclarator ();
   CmmSimpleDecl * best = nullptr;
   Sequence <string> best_args;
   int best_spec = -1;
   if (CmmScope * sc = first->item_context)
      for (int k = 0; k < sc->item_list.size (); k ++)
         if (CmmSimpleDecl * pattern = convSimpleDecl (sc->item_list.get (k)))
            if (pattern->item_name == first->item_name && pattern->template_decl != nullptr &&
                ! tpl_explicit_inst (pattern->template_decl) && ! tpl_explicit_spec (pattern->template_decl))
            {
               Sequence <string> args;
               if (! tpl_deduce_decl (pattern, tn, fd, args)) continue;
               int spec = tpl_specificity (pattern);
               if (spec > best_spec) { best = pattern; best_args = args; best_spec = spec; }
            }
   if (best == nullptr)
   {
      error ("No function template matches explicit instantiation of " + first->item_name);
      return false;
   }
   CmmSimpleDecl * inst = tpl_function_instance (best, best_args, nullptr);
   tpl_explicit_mark (inst);
   tpl_explicit_count ++;
   CmmSimpleName * n = new CmmSimpleName;
   n->kind = simpleName;
   n->id = "cm_explicit_" + IntToStr (tpl_explicit_count);
   copy_location (n, bd->qual_name);
   bd->qual_name = n;
   return true;
}

/* template <> class Info <char> { ... }: trida dostane jmeno instance Info_char a zapise se do
   registru instanci - Info <char> pak oznacuje ji (tpl_instantiate_class) */
bool CmmCompiler::tpl_class_specialization (CmmClass * cls)
{
   if (! use_ast_templates () || ! tpl_explicit_spec (pending_template) || cls->template_params == nullptr) return false;
   CmmClass * pattern = convClass (lookup (cls->item_name));
   if (pattern == nullptr || pattern->template_decl == nullptr) return false;
   Sequence <string> args;
   for (CmmTemplateParam * p = cls->template_params->first; p != nullptr; p = p->next)
   {
      CmmTemplateNormalParam * np = p->toTemplateNormalParam ();
      if (np == nullptr) return false;
      if (np->type_spec == nullptr) return false;
      args.add (tpl_ast_arg_text (declared_type (np->type_spec, np->declarator)));
   }
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   string alias = tpl_ast_mangle (pattern->item_name, args);
   if (root->tpl_inst.contains (alias))
   {
      error ("Specialization of " + pattern->item_name + " after its instantiation");
      return false;
   }
   tpl_spec_name = cls->item_name;
   cls->name = alias;
   cls->item_name = alias;
   string joined = "";
   for (int k = 0; k < args.size (); k ++) joined = joined + (k > 0 ? "\t" : "") + args.get (k);
   root->tpl_inst.store (alias, cls);
   root->tpl_inst_args.store (alias, joined);
   return true;
}

/* template <> int code <double> (double x): funkce dostane jmeno instance code_double a zapise se
   do registru instanci pro vzory toho jmena (tpl_function_instance ji pak nevytvori) */
bool CmmCompiler::tpl_function_specialization (CmmSimpleDecl * decl, CmmDeclarator * declarator)
{
   if (! use_ast_templates () || ! tpl_explicit_spec (pending_template)) return false;
   CmmDeclarator * basic = get_basic_declarator (declarator);
   CmmBasicDeclarator * bd = basic != nullptr ? basic->toBasicDeclarator () : nullptr;
   CmmTemplateName * tn = bd != nullptr && bd->qual_name != nullptr ? bd->qual_name->toTemplateName () : nullptr;
   if (tn == nullptr || tn->left == nullptr) return false;
   CmmSimpleDecl * first = convSimpleDecl (tn->left->item_decl);
   if (first == nullptr || first->template_decl == nullptr) return false;
   Sequence <string> args;
   for (CmmTemplateArg * a = tn->template_args != nullptr ? tn->template_args->first : nullptr; a != nullptr; a = a->next)
      args.add (tpl_arg_value (a));
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   string alias = tpl_ast_mangle (first->item_name, args);
   CmmSimpleName * n = new CmmSimpleName;
   n->kind = simpleName;
   n->id = alias;
   copy_location (n, tn);
   bd->qual_name = n;
   if (CmmScope * sc = first->item_context)
      for (int k = 0; k < sc->item_list.size (); k ++)
         if (CmmSimpleDecl * d = convSimpleDecl (sc->item_list.get (k)))
            if (cm_source_name (d) == cm_source_name (first) && d->template_decl != nullptr)
            {
               Sequence <string> params;
               Sequence <string> defaults;
               tpl_template_params (d->template_decl, params, defaults);
               if (params.size () != args.size ()) continue;
               string key = alias + "@" + IntToStr (d->src_file) + ":" + IntToStr (d->src_line) + ":" + IntToStr (d->src_col);
               if (root->tpl_func_inst.contains (key) && root->tpl_func_inst.get (key) != nullptr)
               {
                  error ("Specialization of " + first->item_name + " after its instantiation");
                  return false;
               }
               root->tpl_func_inst.store (key, decl);
            }
   return true;
}

/* Box <int>::get v deklaraci za template <> / template: clen instance Box_int (vybrany podle jmena
   a poctu parametru, u pretizenych i podle signatury); nullptr - neni clen instance sablony */
CmmSimpleDecl * CmmCompiler::tpl_instance_member (CmmSimpleDecl * def)
{
   CmmName * name = get_declarator_name (def->declarator);
   CmmCompoundName * cn = name != nullptr ? name->toCompoundName () : nullptr;
   CmmTemplateName * tn = cn != nullptr && cn->left != nullptr ? cn->left->toTemplateName () : nullptr;
   if (tn == nullptr) return nullptr;
   CmmClass * inst = convClass (tn->item_decl);
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   if (inst == nullptr || ! root->tpl_inst.contains (inst->item_name) || inst->members == nullptr) return nullptr;
   string member = get_simple_name (cn->right);
   int required = 0;
   int cnt = param_count (def, required);
   CmmSimpleDecl * found = nullptr;
   int n = 0;
   for (CmmItem * item = inst->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * d = item->toSimpleDecl ())
      {
         int r2 = 0;
         if (d->item_name != member || ! (d->is_function || is_func_decl (d)) || param_count (d, r2) != cnt) continue;
         if (n > 0 && ov_signature (d) != ov_signature (def)) continue;
         if (found == nullptr || ov_signature (d) == ov_signature (def)) found = d;
         n ++;
      }
   if (found == nullptr) error ("No member " + member + " in " + inst->item_name + " matches");
   return found;
}

/* template <> int Box <int>::get () { return 42; }: telo metody instance se nahradi - clen ve tride
   jen deklarace, definice mimo tridu je tato (i metoda vzoru definovana mimo tridu se zahodi) */
void CmmCompiler::tpl_member_specialization (CmmSimpleDecl * def, CmmSimpleDecl * m)
{
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   if (root->lazy_of.contains (m)) root->lazy_of.store (m, nullptr);
   m->body = nullptr;
   m->a_deferred = false;
   CmmClass * inst = member_class (m);
   for (CmmItem * item = root->global_declarations != nullptr ? root->global_declarations->first : nullptr; item != nullptr; )
   {
      CmmItem * next = item->next;
      if (CmmSimpleDecl * d = item->toSimpleDecl ())
         if (d != def && d->body != nullptr && d->item_name == m->item_name && member_class (d) == inst && ov_signature (d) == ov_signature (m))
            item->remove ();   // instance metody vzoru mimo tridu (tpl_member_instance)
      item = next;
   }
   if (inst != nullptr)   // definice pro backendy (definition) - jen specializace
   {
      Sequence <CmmSimpleDecl *> keep;
      for (int k = 0; k < inst->implementation_list.size (); k ++)
      {
         CmmSimpleDecl * d = inst->implementation_list.get (k);
         if (d == def || d->item_name != m->item_name || ov_signature (d) != ov_signature (m)) keep.add (d);
      }
      inst->implementation_list.clear ();
      for (int k = 0; k < keep.size (); k ++) inst->implementation_list.add (keep.get (k));
   }
   root->tpl_member_spec.store (inst, true);
}

/* template long Box <int>::add <long> (long); - instance sablony metody instance tridy (argumenty
   explicitne nebo z typu parametru), extern template jen deklarace */
void CmmCompiler::tpl_member_template_explicit (CmmSimpleDecl * def, CmmSimpleDecl * m)
{
   CmmName * name = get_declarator_name (def->declarator);
   CmmCompoundName * cn = name != nullptr ? name->toCompoundName () : nullptr;
   CmmTemplateName * tn = cn != nullptr && cn->right != nullptr ? cn->right->toTemplateName () : nullptr;
   CmmFunctionDeclarator * fd = nullptr;
   for (CmmDeclarator * d = def->declarator; d != nullptr && fd == nullptr; d = d->inner_declarator)
      fd = d->toFunctionDeclarator ();
   Sequence <string> args;
   if (! tpl_deduce_decl (m, tn, fd, args))
   {
      error ("No member template " + m->item_name + " matches explicit instantiation");
      return;
   }
   CmmSimpleDecl * inst = tpl_function_instance (m, args, nullptr);
   tpl_explicit_mark (inst);
}

/* template int Box <short>::id (); - metoda instance s telem jako slaby globalni symbol */
void CmmCompiler::tpl_member_explicit (CmmSimpleDecl * m)
{
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   cm_mark_explicit (m);
   root->tpl_explicit_members.add (m);
}

/* template <class U> int Box <U *>::f (): castecna specializace se stejnymi vzory argumentu
   (parametry az na prejmenovani) */
CmmClass * CmmCompiler::tpl_partial_of_member (CmmSimpleDecl * def, CmmTemplate * t, CmmClass * primary)
{
   CmmName * name = get_declarator_name (def->declarator);
   CmmCompoundName * cn = name != nullptr ? name->toCompoundName () : nullptr;
   CmmTemplateName * tn = cn != nullptr && cn->left != nullptr ? cn->left->toTemplateName () : nullptr;
   if (tn == nullptr) return nullptr;
   string text = "";
   for (CmmTemplateArg * a = tn->template_args != nullptr ? tn->template_args->first : nullptr; a != nullptr; a = a->next)
   {
      string at = "";
      if (CmmSimpleDecl * sd = a->value != nullptr ? a->value->toSimpleDecl () : nullptr)
         at = tpl_partial_text (sd->type_spec, sd->declarator);
      else
         at = tpl_arg_value (a);
      if (at == "") return nullptr;
      text = text + (text != "" ? " , " : "") + at;
   }
   Sequence <string> dparams;
   Sequence <string> ddefaults;
   tpl_template_params (t, dparams, ddefaults);
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   for (int k = 0; k < root->tpl_partials.size (); k ++)
   {
      CmmClass * p = root->tpl_partials.get (k);
      if (root->tpl_partial_primary.get (p) != primary) continue;
      Sequence <string> pparams;
      Sequence <string> pdefaults;
      tpl_template_params (p->template_decl, pparams, pdefaults);
      if (pparams.size () != dparams.size ()) continue;
      Sequence <string> bound;
      if (! tpl_partial_match (root->tpl_partial_args.get (p), pparams, text, bound)) continue;
      bool same = true;   // kazdy parametr specializace vazany na parametr definice (v poradi)
      for (int i = 0; i < bound.size (); i ++) if (bound.get (i) != dparams.get (i)) same = false;
      if (same) return p;
   }
   return nullptr;
}

/* metoda castecne specializace mimo tridu pro instanci (Box_int_P): parametry definice => argumenty,
   kterymi se instance vytvorila ze specializace */
void CmmCompiler::tpl_partial_member_instance (CmmSimpleDecl * def, string inst_name)
{
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   CmmClass * primary = tpl_member_class (def);
   if (primary == nullptr || ! root->tpl_inst_partial_args.contains (inst_name)) return;
   Sequence <string> params;
   Sequence <string> defaults;
   tpl_template_params (def->template_decl, params, defaults);
   Sequence <string> args;
   string rec = root->tpl_inst_partial_args.get (inst_name);
   int start = 0;
   for (int k = 0; k <= (int) rec.length (); k ++)
      if (k == (int) rec.length () || rec [k] == '\t') { args.add (rec.substr (start, k - start)); start = k + 1; }
   string text = tpl_instance_text (def, primary->item_name, inst_name, params, args);
   if (getenv ("CMM_TPL_AST_OUT") != nullptr) fprintf (stderr, "---- %s (partial member)\n%s\n", inst_name.c_str (), text.c_str ());
   root->tpl_hash_add (inst_name, text);
   nested_app_unit = def->item_unit != 0 ? def->item_unit : (def->template_decl != nullptr ? cmm_app_unit_of (def->template_decl) : 0);   // cmm --dcl
   CmmDeclSect * list = parse_nested (text, recallFileName (def->src_file));
   while (list != nullptr && list->first != nullptr)
   {
      CmmItem * item = list->first;
      item->remove ();
      add_global (item);
   }
}

/* template <class T> int Box <T *>::f () - argumenty kvalifikace nejsou presne parametry sablony
   (castecna specializace, bod 7.21) */
bool CmmCompiler::tpl_partial_member (CmmSimpleDecl * def, CmmTemplate * t)
{
   CmmName * name = get_declarator_name (def->declarator);
   CmmCompoundName * cn = name != nullptr ? name->toCompoundName () : nullptr;
   CmmTemplateName * tn = cn != nullptr && cn->left != nullptr ? cn->left->toTemplateName () : nullptr;
   if (tn == nullptr) return false;
   Sequence <string> params;
   Sequence <string> defaults;
   tpl_template_params (t, params, defaults);
   int k = 0;
   for (CmmTemplateArg * a = tn->template_args != nullptr ? tn->template_args->first : nullptr; a != nullptr; a = a->next, k ++)
      if (k >= params.size () || tpl_arg_value (a) != params.get (k)) return true;
   return k != params.size ();
}

/* trida vzoru metody definovane mimo tridu: St <T>::push => St (sablona tridy), jinak nullptr */
CmmClass * CmmCompiler::tpl_member_class (CmmSimpleDecl * def)
{
   CmmName * name = get_declarator_name (def->declarator);
   // --lib-headers: template <class T> QList <T>::~QList () { } - the name of a constructor or
   // destructor defined outside of its class is where the type of a declaration is
   if (name == nullptr && cmm_lib_main != "" && def->toConstructorDecl () != nullptr && def->type_spec != nullptr)
   {
      CmmExpr * tn = def->type_spec->toExpr ();
      for (int guard = 0; guard < 5 && tn != nullptr && tn->toDeclSpec () != nullptr; guard ++)
         tn = tn->toDeclSpec ()->type_spec != nullptr ? tn->toDeclSpec ()->type_spec->toExpr () : nullptr;
      name = tn != nullptr ? tn->toName () : nullptr;
   }
   CmmCompoundName * cn = name != nullptr ? name->toCompoundName () : nullptr;
   if (cn == nullptr || cn->left == nullptr) return nullptr;
   CmmExpr * left = cn->left;
   CmmDecl * d = left->item_decl;
   if (CmmTemplateName * tn = left->toTemplateName ())
      d = tn->left != nullptr ? tn->left->item_decl : nullptr;
   CmmClass * cls = convClass (d);
   return cls != nullptr && cls->template_decl != nullptr ? cls : nullptr;
}

/* template <class T> template <class U> U Box <T>::add (U x) pro instanci Box_int: vnitrni sablona
   s dosazenym T a jmenem instance - sablona metody obycejne tridy mimo tridu */
void CmmCompiler::tpl_member_tpl_instance (CmmTemplate * outer, string inst_name)
{
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   CmmTemplate * inner = outer->inner_declaration->toTemplate ();
   CmmSimpleDecl * def = inner->inner_declaration->toSimpleDecl ();
   CmmClass * cls = tpl_member_class (def);
   if (cls == nullptr || ! root->tpl_inst_args.contains (inst_name)) return;
   Sequence <string> params;
   Sequence <string> defaults;
   tpl_template_params (outer, params, defaults);
   Sequence <string> args;
   string rec = root->tpl_inst_args.get (inst_name);
   int start = 0;
   for (int k = 0; k <= (int) rec.length (); k ++)
      if (k == (int) rec.length () || rec [k] == '\t') { args.add (rec.substr (start, k - start)); start = k + 1; }
   CmmTemplate * save = inner->template_decl;
   inner->template_decl = nullptr;
   string text = tpl_instance_text (inner, cls->item_name, inst_name, params, args);
   inner->template_decl = save;
   if (getenv ("CMM_TPL_AST_OUT") != nullptr) fprintf (stderr, "---- %s (member template)\n%s\n", inst_name.c_str (), text.c_str ());
   root->tpl_hash_add (inst_name, text);
   nested_app_unit = def->item_unit != 0 ? def->item_unit : (def->template_decl != nullptr ? cmm_app_unit_of (def->template_decl) : 0);   // cmm --dcl
   CmmDeclSect * list = parse_nested (text, recallFileName (def->src_file));
   while (list != nullptr && list->first != nullptr)
   {
      CmmItem * item = list->first;
      item->remove ();
      add_global (item);
   }
}

/* metoda mimo tridu pro instanci tridy (dosazeni jako u tridy) - za tridou instance */
/* --lib-headers: a method of a class template defined outside of the class in a header whose
   bodies are read on demand (template <class T> void QList <T>::append (const T & t) { ... }).
   Its instance for an instance of the class was made with the class - a parser of its own for
   each of the 100 methods of every QList <T> and QVector <T>, half of the memory of cmm.bin for
   a source with the headers of Qt (2026-12-14). Now it is made when the program uses a method
   of that name (lib_member_demand from lib_lazy_run - the same rule that reads the bodies).
   At once as before: constructors, destructors, operators and virtual methods (found without
   a name, lib_lazy_class), data members, with a file of instances (.ti - the text of the
   methods is a part of the hash of the instance) and with CMM_LIB_EAGER_MEMBERS=1. */
static bool lib_member_now = false;

bool CmmCompiler::lib_member_deferred (CmmSimpleDecl * def, string inst_name)
{
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   if (lib_member_now || cmm_lib_main == "" || cmm_ti_file != "" || def == nullptr) return false;
   static int eager = -1;
   if (eager < 0) eager = getenv ("CMM_LIB_EAGER_MEMBERS") != nullptr ? 1 : 0;
   if (eager == 1) return false;
   if (! cmm_lib_tpl_bodies.contains (def) || ! cmm_lib_lazy_file (def->src_file)) return false;
   if (! (def->is_function || is_func_decl (def))) return false;
   if (is_ctor_decl (def) || is_dtor_decl (def) || constructor_node (def) || lib_is_operator (def)) return false;
   CmmClass * cls = tpl_member_class (def);
   if (cls == nullptr || cls->members == nullptr || def->item_name == "") return false;
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * m = item->toSimpleDecl ())
         if (m->item_name == def->item_name && (m->is_virtual || m->virtual_method)) return false;
   root->lib_pend_defs.add (def);
   root->lib_pend_insts.add (inst_name);
   root->lib_pend_keys.store (inst_name + "\t" + def->item_name, true);
   return true;
}

/* the program uses a method with this name of an instance of a class template: the instances of
   the definitions outside of the class that were put off */
void CmmCompiler::lib_member_demand (CmmClass * inst, string name)
{
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   if (inst == nullptr || name == "") return;
   string key = inst->item_name + "\t" + name;
   if (! root->lib_pend_keys.contains (key) || ! root->lib_pend_keys.get (key)) return;
   root->lib_pend_keys.store (key, false);
   for (int k = 0; k < root->lib_pend_defs.size (); k ++)
   {
      CmmSimpleDecl * def = root->lib_pend_defs.get (k);
      if (def == nullptr || def->item_name != name || root->lib_pend_insts.get (k) != inst->item_name) continue;
      root->lib_pend_defs.change (k, nullptr);
      bool save = lib_member_now;
      lib_member_now = true;
      tpl_member_instance (def, inst->item_name);
      lib_member_now = save;
   }
}

void CmmCompiler::tpl_member_instance (CmmSimpleDecl * def, string inst_name)
{
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   CmmClass * cls = tpl_member_class (def);
   if (cls == nullptr || ! root->tpl_inst_args.contains (inst_name)) return;
   if (lib_member_deferred (def, inst_name)) return;   // --lib-headers: when the program uses the method
   Sequence <string> params;
   Sequence <string> defaults;
   tpl_template_params (def->template_decl, params, defaults);
   Sequence <string> args;
   string rec = root->tpl_inst_args.get (inst_name);
   int start = 0;
   for (int k = 0; k <= (int) rec.length (); k ++)
      if (k == (int) rec.length () || rec [k] == '\t') { args.add (rec.substr (start, k - start)); start = k + 1; }
   string text = tpl_instance_text (def, cls->item_name, inst_name, params, args);
   if (getenv ("CMM_TPL_AST_OUT") != nullptr) fprintf (stderr, "---- %s (member)\n%s\n", inst_name.c_str (), text.c_str ());
   root->tpl_hash_add (inst_name, text);   // .ti: metoda mimo tridu patri k textu instance
   nested_app_unit = def->item_unit != 0 ? def->item_unit : (def->template_decl != nullptr ? cmm_app_unit_of (def->template_decl) : 0);   // cmm --dcl
   CmmDeclSect * list = parse_nested (text, recallFileName (def->src_file));
   while (list != nullptr && list->first != nullptr)
   {
      CmmItem * item = list->first;
      item->remove ();
      add_global (item);
   }
}

void CmmCompiler::on_template_params (CmmTemplate * decl)
{
   pending_template = decl;
   // template <class X> S (const S <X> & other); in a class - constructor is allowed here
   if (class_stack.size () > 0 && func_depth == 0 &&
       (isIdentToken () || isSymbol (KEYWORD_explicit) || isSymbol (KEYWORD_inline) || isSymbol (KEYWORD_constexpr)))
      remember_constructor = true;
   tpl_depth ++;   // vnorene template <class T> template <class U> (bod 7.23)
   tpl_extern = tpl_extern_pending;   // extern template (bod 7.19)
   tpl_extern_pending = false;
}

void CmmCompiler::on_template_name (CmmTemplateName * template_name)
{
   CmmDecl * left_decl = template_name->left->item_decl;
   template_name->item_decl = left_decl;
   
   string key = "";
   bool any = false;
   for (CmmTemplateArg * arg = template_name->template_args->first; arg != nullptr; arg = arg->next)
   {
       if (any)
          key = key + ",";
       else 
          any = true;
       
       if (arg->const_value != nullptr && arg->const_value->toIntValue () != nullptr)
          key = key + arg->const_value->toIntValue ()->value;   // Arr <int, 4>
       else if (CmmSimpleDecl * sim = arg->value != nullptr ? arg->value->toSimpleDecl() : nullptr)
       {
          // key = key + get_name (sim->type_spec->toName ()); // !?
          key = key + get_type_description (sim->type_spec); // !?
       }
   }
   
   key = "<" + key + ">";
   key = get_name (template_name->left) + key;
   
   if (! template_instances.contains (key))
   {
       string alias = replaceChars (key, '<', '_');
       alias = replaceChars (alias, ',', '_');
       alias = replaceChars (alias, ':', '_');
       alias = removeChars (alias, '>');
       
       CmmTemplateInstance * instance = new CmmTemplateInstance;
       instance->key = key;
       instance->template_alias = alias;
       instance->orig_name = template_name;
       
       template_instances.store (key, instance);
       // info ("new template instance " + key);
       
       // (a nested parser of a template instance has no list of its own)
       if (global_declarations != nullptr) global_declarations->add (instance);
       else if (tpl_root != nullptr && tpl_root->global_declarations != nullptr) tpl_root->global_declarations->add (instance);
   }
   
   template_name->template_instance = template_instances.get (key);
   if (use_ast_templates ()) tpl_instantiate_class (template_name);
}

/* jmena typovych parametru sablony (template <class T, class U>) */
void CmmCompiler::tpl_template_params (CmmTemplate * t, Sequence <string> & params, Sequence <string> & defaults)
{
   if (t == nullptr || t->params == nullptr) return;
   for (CmmTemplateParam * p = t->params->first; p != nullptr; p = p->next)
   {
      string name = "";
      string def = "";
      if (CmmTemplateTypeParam * tp = p->toTemplateTypeParam ())
      {
         name = tp->simp_name != nullptr ? tp->simp_name->id : string ("");
         if (tp->default_type != nullptr) def = tpl_ast_arg_text (tp->default_type->type_spec);   // class T = int
      }
      else if (CmmTemplateNormalParam * np = p->toTemplateNormalParam ())
      {
         CmmName * n = get_declarator_name (np->declarator);   // int N
         name = n != nullptr ? get_simple_name (n) : string ("");
         if (np->init != nullptr && np->init->toIntValue () != nullptr) def = np->init->toIntValue ()->value;
         // (--lib-headers) bool = true, bool = __is_pod (T) (_Rb_tree_impl of libstdc++)
         if (def == "" && cmm_lib_main != "" && np->init != nullptr)
         {
            if (np->init->kind == simpleName && (get_simple_name (np->init) == "true" || get_simple_name (np->init) == "false"))
               def = get_simple_name (np->init);
            else if (CmmCallExpr * pc = np->init->toCallExpr ())
               if (pc->left != nullptr && pc->left->kind == simpleName && get_simple_name (pc->left) == "__is_pod" &&
                   pc->param_list != nullptr && pc->param_list->first != nullptr && pc->param_list->first->next == nullptr)
                  if (CmmExpr * pa = pc->param_list->first->toExpr ())
                  {
                     string inner = tpl_ast_arg_text (pa);
                     if (inner == "" && pa->kind == simpleName) inner = get_simple_name (pa);
                     if (inner != "") def = "__is_pod (" + inner + ")";
                  }
         }
      }
      params.add (name);
      defaults.add (def);
   }
}

/* text argumentu sablony: typ (Box <int>, Point *) nebo cislo (Arr <int, 4>) */
string CmmCompiler::tpl_arg_value (CmmTemplateArg * a)
{
   if (a == nullptr) return "";
   if (a->const_value != nullptr && a->const_value->toIntValue () != nullptr) return a->const_value->toIntValue ()->value;
   CmmSimpleDecl * sim = a->value != nullptr ? a->value->toSimpleDecl () : nullptr;
   // --lib-headers: the name of an item of an enum as an argument (FixedColumnMatrix
   // <QFormLayoutItem *, ColumnCount> of qformlayout.cpp): its value
   if (cmm_lib_main != "")
   {
      CmmExpr * ce = a->const_value;
      if (ce == nullptr && sim != nullptr && sim->type_spec != nullptr &&
          (sim->declarator == nullptr || sim->declarator->toEmptyDeclarator () != nullptr))
         ce = sim->type_spec->toExpr ();
      if (ce != nullptr && (ce->kind == simpleName || ce->kind == compoundName))
      {
         CmmDecl * cd = ce->item_decl;
         if (cd == nullptr && ce->toCompoundName () != nullptr && ce->toCompoundName ()->right != nullptr)
            cd = ce->toCompoundName ()->right->item_decl;
         if (cd == nullptr && ce->kind == simpleName) cd = lookup (get_simple_name (ce));
         if (cd != nullptr && cd->toEnumItem () != nullptr)
         {
            long long cv = 0;
            if (c_const_int (ce, cv)) return IntToStr ((int) cv);
         }
      }
   }
   if (sim == nullptr) return "";
   // (--lib-headers) a template whose own arguments are not known yet (Alloc <std::pair <const K,
   // V> > in a pattern): its type is the template itself - the text as written, with the arguments
   if (cmm_lib_main != "" && sim->item_type != nullptr && sim->type_spec != nullptr)
      if (CmmClass * ac = sim->item_type->toClass ())
         if (ac->template_decl != nullptr)
         {
            string text = tpl_ast_arg_text (sim->type_spec);
            if (text != "") return text;
         }
   // (the real libstdc++) an argument that is a typedef of a class (typedef basic_filebuf
   // <char_type, traits_type> __filebuf_type; in the text of std::basic_ifstream <char>): the
   // type it names - the instance is read outside of that class, where the name is not known
   if (cmm_lib_main != "" && cmm_imacros != "" && sim->item_type != nullptr)
   {
      CmmType * t = sim->item_type;
      for (int guard = 0; guard < 20 && t != nullptr; guard ++)
      {
         CmmTypedef * td = t->toTypedef ();
         if (td == nullptr || td->item_type == nullptr || td->item_context == nullptr || td->item_context->toClass () == nullptr) break;
         t = td->item_type;
      }
      if (t != sim->item_type)
      {
         string text = tpl_ast_arg_text (t);
         if (text != "") return text;
      }
   }
   // (the real libstdc++) const T as an argument: pair <const int, int> is another instance than
   // pair <int, int> - another name in the symbols (_Rb_tree_iterator <std::pair <const int, int> >)
   if (cmm_lib_main != "" && cmm_imacros != "" && sim->item_type != nullptr && sim->type_spec != nullptr &&
       sim->type_spec->toConstSpecifier () != nullptr && sim->item_type->toPointerDeclarator () == nullptr &&
       sim->item_type->toReferenceDeclarator () == nullptr && sim->item_type->toArrayDeclarator () == nullptr)
   {
      string text = tpl_ast_arg_text (sim->type_spec);
      if (text != "") return text.substr (0, 6) == "const " ? text : "const " + text;
   }
   string result = tpl_ast_arg_text (sim->item_type != nullptr ? sim->item_type : sim->type_spec);   // Point * (deklarator)
   // --lib-headers: a typedef of a pointer to a function (QList <QtPluginInstanceFunction>) has
   // no text of a type that can stand before a name: the name of the typedef (outside of classes)
   if (result == "" && cmm_lib_main != "" && sim->type_spec != nullptr &&
       (sim->declarator == nullptr || sim->declarator->toEmptyDeclarator () != nullptr))
      if (CmmExpr * te = sim->type_spec->toExpr ())
         if (te->kind == simpleName || te->kind == compoundName)
         {
            CmmDecl * tdecl = te->item_decl != nullptr ? te->item_decl : lookup (get_name (te->toName ()));
            if (CmmTypedef * td = tdecl != nullptr ? tdecl->toTypedef () : nullptr)
               if (td->template_decl == nullptr && (td->item_context == nullptr || td->item_context->toClass () == nullptr))
                  result = get_name (te->toName ());
         }
   // --lib-headers: a pointer to a function written as the argument (QVector <void (*) (void *)>
   // of qthreadstorage.cpp) has no text that can stand before a name either: a hidden typedef
   // of the global scope, one for every type (the key is the text of its parts)
   if (result == "" && cmm_lib_main != "" && sim->type_spec != nullptr && sim->declarator != nullptr &&
       sim->declarator->toEmptyDeclarator () == nullptr && sim->item_type != nullptr && display.size () > 0)
   {
      CmmFunctionDeclarator * fd = nullptr;
      int stars = 0;
      for (CmmDeclarator * dc = sim->declarator; dc != nullptr && fd == nullptr; dc = dc->inner_declarator)
      {
         fd = dc->toFunctionDeclarator ();
         if (dc->toPointerDeclarator () != nullptr) stars ++;
      }
      if (fd != nullptr)
      {
         string key = tpl_ast_arg_text (sim->type_spec) + " (" + IntToStr (stars) + ")";
         bool known = key.substr (0, 2) != " (";
         if (fd->parameters != nullptr)
            for (CmmItem * pi = fd->parameters->first; pi != nullptr; pi = pi->next)
               if (CmmSimpleDecl * pd = pi->toSimpleDecl ())
               {
                  string pt = tpl_ast_arg_text (pd->item_type != nullptr ? pd->item_type : pd->type_spec);
                  if (pt == "") known = false;
                  key = key + " " + pt + ",";
               }
         CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
         if (known && root->tpl_fn_typedefs.contains (key)) result = root->tpl_fn_typedefs.get (key);
         else if (known)
         {
            CmmTypedef * td = new CmmTypedef;
            td->kind = typedefDecl;
            td->type_spec = sim->type_spec;
            td->declarator = sim->declarator;
            td->item_type = sim->item_type;
            td->item_name = "__cm_fn_type_" + IntToStr (root->tpl_fn_typedefs.size () + 1);
            td->item_context = display.get (0);
            td->src_file = sim->src_file; td->src_line = sim->src_line; td->src_col = sim->src_col;
            display.get (0)->item_dict.store (td->item_name, td);
            root->tpl_fn_typedefs.store (key, td->item_name);
            result = td->item_name;
         }
      }
   }
   return result;
}

/* odvozeni: typ parametru vzoru (T, T *, const T &, Box <T>) proti typu argumentu */
bool CmmCompiler::tpl_unify (CmmType * pt, CmmType * at, string at_text, Sequence <string> & params, Dictionary <string, string> & bind, CmmTemplateName * leaf)
{
   while (pt != nullptr)
   {
      if (CmmReferenceDeclarator * r = pt->toReferenceDeclarator ()) pt = r->type_from;
      else if (CmmConstSpecifier * cs = pt->toConstSpecifier ()) pt = cs->type_spec;
      else if (CmmDeclSpec * ds = pt->toDeclSpec ()) pt = ds->type_spec;
      else break;
   }
   while (at != nullptr)
   {
      if (CmmReferenceDeclarator * r = at->toReferenceDeclarator ()) at = r->type_from;
      else if (CmmConstSpecifier * cs = at->toConstSpecifier ()) at = cs->type_spec;
      else if (CmmDeclSpec * ds = at->toDeclSpec ()) at = ds->type_spec;
      else break;
   }
   if (pt == nullptr) return false;
   // Box <T> * b: item_type ma na konci tridu vzoru - argumenty jsou ve jmenu sablony (type_spec)
   if (leaf != nullptr)
   {
      CmmClass * pc = convClass (pt->toDecl ());
      if (pc == nullptr && pt->toExpr () != nullptr) pc = convClass (pt->toExpr ()->item_decl);
      if ((pc != nullptr && pc->template_decl != nullptr) || pt->toTemplateName () != nullptr) pt = leaf;
   }
   if (CmmSimpleName * n = pt->toSimpleName ())
   {
      bool is_param = false;
      for (int k = 0; k < params.size (); k ++) if (params.get (k) == n->id) is_param = true;
      if (! is_param) return true;   // pevny typ parametru - neodvozuje nic
      if (at_text == "") return false;
      if (bind.contains (n->id) && bind.get (n->id) != at_text) return false;
      bind.store (n->id, at_text);
      return true;
   }
   if (CmmPointerDeclarator * p = pt->toPointerDeclarator ())
   {
      CmmType * elem = nullptr;
      if (CmmPointerDeclarator * ap = at != nullptr ? at->toPointerDeclarator () : nullptr) elem = ap->type_from;
      else if (CmmArrayDeclarator * aa = at != nullptr ? at->toArrayDeclarator () : nullptr) elem = aa->type_from;   // pole => ukazatel
      if (elem == nullptr) return false;
      return tpl_unify (p->type_from, elem, tpl_ast_arg_text (elem), params, bind, leaf);
   }
   if (CmmTemplateName * tn = pt->toTemplateName ())
   {
      // Box <T> proti instanci Box_int (registr argumentu instanci)
      CmmClass * ac = at != nullptr ? convClass (at->toDecl ()) : nullptr;
      if (ac == nullptr && at != nullptr && at->toExpr () != nullptr) ac = convClass (at->toExpr ()->item_decl);
      CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
      if (ac == nullptr || ! root->tpl_inst_args.contains (ac->item_name)) return false;
      string rec = root->tpl_inst_args.get (ac->item_name);
      Sequence <string> aargs;
      int start = 0;
      for (int k = 0; k <= (int) rec.length (); k ++)
         if (k == (int) rec.length () || rec [k] == '\t') { aargs.add (rec.substr (start, k - start)); start = k + 1; }
      int k = 0;
      for (CmmTemplateArg * a = tn->template_args != nullptr ? tn->template_args->first : nullptr; a != nullptr; a = a->next, k ++)
      {
         CmmSimpleDecl * sim = a->value != nullptr ? a->value->toSimpleDecl () : nullptr;
         if (sim == nullptr || k >= aargs.size ()) return false;
         CmmType * ptk = sim->item_type != nullptr ? sim->item_type : sim->type_spec;
         if (sim->type_spec != nullptr && sim->type_spec->toTemplateName () != nullptr)
         {
            // Pair <K, Box <V> >: vnoreny argument proti instanci se jmenem z registru
            CmmClass * inner = root->tpl_inst.contains (aargs.get (k)) ? root->tpl_inst.get (aargs.get (k)) : nullptr;
            if (inner == nullptr) return false;
            if (! tpl_unify (sim->type_spec, inner, inner->item_name, params, bind, nullptr)) return false;
            continue;
         }
         if (CmmSimpleName * pn = ptk != nullptr ? ptk->toSimpleName () : nullptr)
         {
            bool is_param = false;
            for (int m = 0; m < params.size (); m ++) if (params.get (m) == pn->id) is_param = true;
            if (is_param)
            {
               if (bind.contains (pn->id) && bind.get (pn->id) != aargs.get (k)) return false;
               bind.store (pn->id, aargs.get (k));
            }
         }
      }
      return true;
   }
   return true;
}

/* instance funkcni sablony (vzor template <class T> T sq (T x)) pred polozkou before */
CmmSimpleDecl * CmmCompiler::tpl_function_instance (CmmSimpleDecl * pattern, Sequence <string> & args, CmmItem * before)
{
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   string alias = tpl_ast_mangle (pattern->item_name, args);
   // --lib-headers: an explicit specialization (template <> T * qobject_cast <T *> (QObject *))
   // has no arguments - its instance must not get the name of the template itself (the name
   // would then be an ordinary function: qobject_cast <X *> (o) later read as a comparison)
   // (without --lib-headers too: two specializations of one template - template <> void
   // qt_memfill (quint32 *, ...) and (quint16 *, ...) - are two functions)
   if (args.size () == 0 && pattern->item_name != "")
      alias = pattern->item_name + "__spec_" + IntToStr (pattern->src_file) + "_" + IntToStr (pattern->src_line);
   // klic i s mistem vzoru: pretizene vzory (pick (T), pick (T, T)) maji instance stejneho jmena
   // pick_int - prejmenuje je pruchod overloads podle parametru
   string key = alias + "@" + IntToStr (pattern->src_file) + ":" + IntToStr (pattern->src_line) + ":" + IntToStr (pattern->src_col);
   // sablona metody mimo tridu pro instance Box_int, Box_double (bod 7.23): stejne misto v textu instance
   CmmName * pname = get_declarator_name (pattern->declarator);
   if (CmmCompoundName * cn = pname != nullptr ? pname->toCompoundName () : nullptr)
      if (CmmClass * pc = convClass (cn->left != nullptr ? cn->left->item_decl : nullptr)) key = key + "@" + pc->item_name;
   if (CmmClass * pc = convClass (pattern->item_context)) key = key + "@" + pc->item_name;
   if (getenv ("CMM_TPL_CALL_DEBUG") != nullptr)
      fprintf (stderr, "tpl instance: %s %s\n", key.c_str (), root->tpl_func_inst.contains (key) ? (root->tpl_func_inst.get (key) != nullptr ? "exists" : "exists as null") : "new");
   if (root->tpl_func_inst.contains (key))
   {
      lib_instance_force (root->tpl_func_inst.get (key));   // made for a declaration of a header, now used by code
      return root->tpl_func_inst.get (key);
   }
   root->tpl_func_inst.store (key, nullptr);
   Sequence <string> params;
   Sequence <string> defaults;
   tpl_template_params (pattern->template_decl, params, defaults);
   string text = tpl_instance_text (pattern, pattern->item_name, alias, params, args);
   // Qt 5: qvariant_cast <T> (v) is QtPrivate::QVariantValueHelperInterface <T>::invoke (v) - a
   // static method chosen by conditions of class templates (TreatAsQObjectBeforeMetaType), which
   // are not evaluated here. For a type that is not a pointer it is the method metaType of
   // QVariantValueHelper <T>: its text (the body of qvariant_cast of Qt 4).
   if (cmm_lib_main != "" && pattern->item_name == "qvariant_cast" && args.size () == 1 && cmm_lib_file (pattern->src_file) &&
       (int) text.find ("QVariantValueHelperInterface") >= 0 && (int) args.get (0).find ("*") < 0)
   {
      string t = args.get (0);
      text = "inline " + t + " " + alias + " (const QVariant & v)\n"
             "{\n"
             "   const int vid = QMetaTypeId2 <" + t + ">::qt_metatype_id ();\n"
             "   if (vid == v.userType ()) return * reinterpret_cast <const " + t + " *> (v.constData ());\n"
             "   " + t + " t;\n"
             "   if (v.convert (vid, & t)) return t;\n"
             "   return " + t + " ();\n"
             "}\n";
   }
   if (getenv ("CMM_TPL_AST_OUT") != nullptr) fprintf (stderr, "---- %s\n%s\n", alias.c_str (), text.c_str ());
   // sablona metody (template <class T> void add (T x) ve tride): instance je metoda tridy
   if (CmmClass * cls = convClass (pattern->item_context))
   {
      CmmItemSect * members = parse_nested_members (text, recallFileName (pattern->src_file), cls);
      CmmSimpleDecl * inst = nullptr;
      while (members != nullptr && members->first != nullptr)
      {
         CmmItem * item = members->first;
         item->remove ();
         if (CmmSimpleDecl * d = item->toSimpleDecl ())
            if (d->item_name == alias) inst = d;
         if (cls->members != nullptr) cls->members->add (item);
      }
      root->tpl_func_inst.store (key, inst);
      cm_mark_instance (inst);   // sablona metody - instance je metoda (--weak-instances)
      if (inst != nullptr)   // .ti (bod 7.29): radka F se jmenem Trida::metoda
      {
         string joined = "";
         for (int k = 0; k < args.size (); k ++) joined = joined + (k > 0 ? "\t" : "") + args.get (k);
         root->tpl_func_insts.add (inst);
         root->tpl_func_pattern_of.store (inst, pattern);
         root->tpl_func_args_of.store (inst, joined);
         root->tpl_func_hash.store (inst, tpl_hash_value (text));
      }
      return inst;
   }
   // --lib-headers: a pattern in a namespace (QAlgorithmsPrivate::qSortHelper) calls its
   // neighbours without the name of the namespace - the instance is read in that namespace
   int ns_depth = 0;
   if (cmm_lib_main != "")
   {
      string open_text = "";
      for (CmmScope * sc = pattern->item_context; sc != nullptr; sc = sc->item_context)
      {
         CmmNamespace * ns = sc->toNamespace ();
         if (ns == nullptr || ns->item_name == "") break;
         open_text = "namespace " + ns->item_name + " { " + open_text;
         ns_depth ++;
      }
      if (ns_depth > 0)
      {
         text = open_text + "\n" + text + "\n";
         for (int k = 0; k < ns_depth; k ++) text = text + "}";
         text = text + "\n";
      }
   }
   // (the text of a pattern of a header was not changed as the text of the source is: local
   // types declared with their variables - union { ... } u; in qFindChildren)
   if (cmm_lib_main != "" && range_check (text))
   {
      string lerr = "";
      int lline = 0, lcol = 0;
      string lowered = range_lower (text, nullptr, lerr, lline, lcol);
      if (lerr == "") text = lowered;
   }
   nested_app_unit = pattern->item_unit != 0 ? pattern->item_unit : (pattern->template_decl != nullptr ? cmm_app_unit_of (pattern->template_decl) : 0);   // cmm --dcl
   CmmDeclSect * list = parse_nested (text, recallFileName (pattern->src_file));
   CmmSimpleDecl * inst = nullptr;
   if (ns_depth > 0)
   {
      // the instance is inside the namespace blocks, which are added to the program
      CmmItemSect * inner = list;
      for (int k = 0; k < ns_depth && inner != nullptr; k ++)
      {
         CmmNamespace * ns = nullptr;
         for (CmmItem * item = inner->first; item != nullptr && ns == nullptr; item = item->next)
            ns = item->toNamespace ();
         inner = ns != nullptr ? ns->members : nullptr;
      }
      for (CmmItem * item = inner != nullptr ? inner->first : nullptr; item != nullptr; item = item->next)
         if (CmmSimpleDecl * d = item->toSimpleDecl ())
         {
            if (d->item_name == alias) inst = d;
            if (pattern->item_name == "" && d->item_name == "" && d->body != nullptr &&
                cpp_decl_op (d) != "" && cpp_decl_op (d) == cpp_decl_op (pattern)) inst = d;
         }
   }
   while (list != nullptr && list->first != nullptr)
   {
      CmmItem * item = list->first;
      item->remove ();
      if (CmmSimpleDecl * d = item->toSimpleDecl ())
      {
         if (d->item_name == alias) inst = d;
         // an operator template of a library header has no name (operator << of QDataStream)
         if (pattern->item_name == "" && d->item_name == "" && d->body != nullptr &&
             cpp_decl_op (d) != "" && cpp_decl_op (d) == cpp_decl_op (pattern)) inst = d;
      }
      if (before != nullptr && before->up != nullptr) before->insertBefore (item);
      else add_global (item);
   }
   root->tpl_func_inst.store (key, inst);
   cm_mark_instance (inst);   // --weak-instances
   if (inst != nullptr)   // .ti (bod 7.20)
   {
      string joined = "";
      for (int k = 0; k < args.size (); k ++) joined = joined + (k > 0 ? "\t" : "") + args.get (k);
      root->tpl_func_insts.add (inst);
      root->tpl_func_pattern_of.store (inst, pattern);
      root->tpl_func_args_of.store (inst, joined);
      root->tpl_func_hash.store (inst, tpl_hash_value (text));
   }
   return inst;
}

/* typ bez reference a const nahore (text pro porovnani) */
static string tpl_plain_text (CmmType * t)
{
   while (t != nullptr)
   {
      if (CmmReferenceDeclarator * r = t->toReferenceDeclarator ()) t = r->type_from;
      else if (CmmConstSpecifier * cs = t->toConstSpecifier ()) t = cs->type_spec;
      else if (CmmDeclSpec * ds = t->toDeclSpec ()) t = ds->type_spec;
      else break;
   }
   return t != nullptr ? tpl_ast_arg_text (t) : string ("");
}

/* obycejna funkce stejneho jmena (i pretizena) presne odpovida typum argumentu - ma prednost pred
   sablonou (C++: pri stejne shode vyhrava ne-sablona; jinak je instance sablony presnejsi) */
/* text of a type with its references, pointers and const (parameters of a function type) */
static string tpl_full_type_text (CmmType * t)
{
   if (t == nullptr) return "";
   if (CmmReferenceDeclarator * r = t->toReferenceDeclarator ())
   {
      string s = tpl_full_type_text (r->type_from);
      return s == "" ? s : s + " &";
   }
   if (CmmPointerDeclarator * p = t->toPointerDeclarator ())
   {
      string s = tpl_full_type_text (p->type_from);
      return s == "" ? s : s + " *";
   }
   if (CmmConstSpecifier * c = t->toConstSpecifier ())
   {
      string s = tpl_full_type_text (c->type_spec);
      return s == "" ? s : "const " + s;
   }
   if (CmmDeclSpec * d = t->toDeclSpec ()) return tpl_full_type_text (d->type_spec);
   return tpl_ast_arg_text (t);
}

/* type of an argument of a call of a function template, for the deduction.
   --lib-headers: also a temporary object (qLess <T> () as the comparison of qSort) - without
   its type the template was not instantiated and the call stayed a call of the pattern */
/* the rank of an arithmetic type by its text (0: not such a type, 1: promoted to int) */
static int tpl_arith_rank (string t)
{
   if (t == "bool" || t == "char" || t == "signed char" || t == "unsigned char" || t == "short" || t == "unsigned short") return 1;
   if (t == "int") return 2;
   if (t == "unsigned" || t == "unsigned int") return 3;
   if (t == "long") return 4;
   if (t == "unsigned long") return 5;
   if (t == "long long") return 6;
   if (t == "unsigned long long") return 7;
   if (t == "float") return 8;
   if (t == "double") return 9;
   return 0;
}

string CmmCompiler::tpl_call_arg_type (CmmExpr * e, CmmType * & at)
{
   // --lib-headers: c.begin () with the overloads T f () and U f () const - the one for the object
   // (the parser knows one declaration of the name: qSort (c) got QList <T>::const_iterator)
   if (cmm_lib_main != "" && e != nullptr)
      if (CmmCallExpr * vc = e->toCallExpr ())
         if (CmmAccessExpr * va = vc->left != nullptr ? vc->left->toAccessExpr () : nullptr)
            if (va->kind == fieldExpr && va->left != nullptr && va->field_name != nullptr && va->left->item_type != nullptr)
            {
               bool obj_const = false;
               CmmType * ot = va->left->item_type;
               for (int guard = 0; ot != nullptr && guard < 10; guard ++)
               {
                  if (CmmReferenceDeclarator * r = ot->toReferenceDeclarator ()) ot = r->type_from;
                  else if (CmmConstSpecifier * c = ot->toConstSpecifier ()) { obj_const = true; ot = c->type_spec; }
                  else if (CmmDeclSpec * ds = ot->toDeclSpec ()) ot = ds->type_spec;
                  else break;
               }
               if (CmmSimpleDecl * od = convSimpleDecl (va->left->item_decl))
                  if (type_spec_const (od->type_spec)) obj_const = true;
               // a member in a const method (cells.begin () in int T::find () const)
               {
                  CmmExpr * root = va->left;
                  for (int guard = 0; root != nullptr && guard < 20; guard ++)
                  {
                     CmmAccessExpr * ra = root->toAccessExpr ();
                     if (ra == nullptr || ra->kind != fieldExpr || ra->left == nullptr) break;
                     root = ra->left;
                  }
                  CmmSimpleDecl * rd = root != nullptr ? convSimpleDecl (root->item_decl) : nullptr;
                  CmmSimpleDecl * cf = current_function ();
                  if (rd != nullptr && cf != nullptr && (root->kind == simpleName || root->kind == thisExpr) &&
                      member_class (rd) != nullptr && ! rd->is_function)
                     for (CmmDeclarator * dc = cf->declarator; dc != nullptr; dc = dc->inner_declarator)
                        if (CmmFunctionDeclarator * fd = dc->toFunctionDeclarator ()) { if (fd->a_const) obj_const = true; break; }
               }
               int cnt_args = 0;
               for (CmmItem * a = vc->param_list != nullptr ? vc->param_list->first : nullptr; a != nullptr; a = a->next)
                  if (a->toExpr () != nullptr) cnt_args ++;
               CmmClass * oc = is_pointer_type (va->left->item_type) ? nullptr : complete_class (class_of_type (va->left->item_type));
               string fname = get_simple_name (va->field_name);
               CmmSimpleDecl * plain = nullptr;
               CmmSimpleDecl * constant = nullptr;
               // (in the class or in its base: QStringList has begin () of QList <QString>)
               for (int depth = 0; oc != nullptr && oc->members != nullptr && fname != "" && depth < 20; depth ++)
               {
                  for (CmmItem * item = oc->members->first; item != nullptr; item = item->next)
                     if (CmmSimpleDecl * m = item->toSimpleDecl ())
                        if (m->is_function && m->item_name == fname && m->template_decl == nullptr)
                        {
                           int required = 0;
                           if (param_count (m, required) != cnt_args) continue;
                           bool is_const = false;
                           for (CmmDeclarator * dc = m->declarator; dc != nullptr; dc = dc->inner_declarator)
                              if (CmmFunctionDeclarator * fd = dc->toFunctionDeclarator ()) { is_const = fd->a_const; break; }
                           if (is_const) constant = m; else plain = m;
                        }
                  if (plain != nullptr || constant != nullptr) break;
                  oc = complete_class (base_class (oc));
               }
               if (plain != nullptr && constant != nullptr)
               {
                  CmmSimpleDecl * chosen = obj_const ? constant : plain;
                  CmmType * rt = decl_result_type (chosen);
                  string rtext = rt != nullptr ? tpl_ast_arg_text (spec_type (rt)) : string ("");
                  if (rtext != "")
                  {
                     at = spec_type (rt);
                     return rtext;
                  }
               }
            }
   // len - i with a long long and an int (qMin (len, qint64 (size) - index) of Qt 4): the parser
   // gives the expression the type of one operand - the usual arithmetic conversions
   if (CmmBinaryExpr * be = e != nullptr ? e->toBinaryExpr () : nullptr)
      if ((be->kind == addExpr || be->kind == subExpr || be->kind == mulExpr || be->kind == divExpr || be->kind == modExpr) &&
          be->left != nullptr && be->right != nullptr)
      {
         CmmType * lt = nullptr;
         CmmType * rt = nullptr;
         string l = tpl_call_arg_type (be->left, lt);
         string r = tpl_call_arg_type (be->right, rt);
         int lr = tpl_arith_rank (l), rr = tpl_arith_rank (r);
         if (lr > 0 && rr > 0 && (lr > 1 || rr > 1))
         {
            at = lr >= rr ? lt : rt;
            return lr >= rr ? l : r;
         }
      }
   string text = tpl_ast_expr_type (e, at);
   if (text != "" || e == nullptr) return text;
   // (always since 2026-12-16: the object of a lambda expression is such a temporary object)
   if (CmmCallExpr * c = e->toCallExpr ())
      if (c->left != nullptr)
      {
         CmmClass * cls = convClass (c->left->item_decl);
         if (cls != nullptr && cls->template_decl == nullptr)
         {
            at = cls;
            return tpl_ast_arg_text (cls);
         }
      }
   if (cmm_lib_main == "") return text;
   // a parameter of such a function type, passed on by an instance (lessThan in qSortHelper)
   if (e->toName () != nullptr)
      if (CmmSimpleDecl * v = convSimpleDecl (e->item_decl))
      {
         CmmItem * ts = v->type_spec;
         for (int guard = 0; ts != nullptr && guard < 10; guard ++)
         {
            if (CmmConstSpecifier * cs = ts->toConstSpecifier ()) ts = cs->type_spec;
            else if (CmmDeclSpec * ds = ts->toDeclSpec ()) ts = ds->type_spec;
            else break;
         }
         CmmExpr * te = ts != nullptr ? ts->toExpr () : nullptr;
         if (te != nullptr && te->toSimpleName () != nullptr && v->declarator != nullptr &&
             v->declarator->toBasicDeclarator () != nullptr &&
             te->toSimpleName ()->id.substr (0, 8) == "__cm_fn_")
            return te->toSimpleName ()->id;
         // a variable of a typedef that has no text of its own (typedef bool (* LessThan) (const
         // T &, const T &); LessThan compare = ...; qStableSort (begin, end, compare)): the name
         // of the typedef. (The call was left as a call of a function of C named qStableSort.)
         if (te != nullptr && te->toSimpleName () != nullptr && v->declarator != nullptr &&
             v->declarator->toBasicDeclarator () != nullptr && te->item_decl != nullptr)
            if (CmmTypedef * td = te->item_decl->toTypedef ())
               if (td->item_context == nullptr || td->item_context->toClass () == nullptr)
                  return te->toSimpleName ()->id;
      }
   // the name of a function (qSort (begin, end, lessThan)): a pointer to the function; the text
   // of an instance needs one name for the type - a typedef is declared for it
   if (e->toName () != nullptr)
      if (CmmSimpleDecl * f = convSimpleDecl (e->item_decl))
         if (f->template_decl == nullptr && is_func_decl (f) && member_class (f) == nullptr)
         {
            CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
            CmmFunctionDeclarator * fd = nullptr;
            for (CmmDeclarator * d = f->declarator; d != nullptr && fd == nullptr; d = d->inner_declarator)
               fd = d->toFunctionDeclarator ();
            string result = tpl_full_type_text (decl_result_type (f));
            if (fd == nullptr || result == "") return text;
            string params = "";
            for (CmmItem * p = fd->parameters != nullptr ? fd->parameters->first : nullptr; p != nullptr; p = p->next)
               if (CmmSimpleDecl * pd = p->toSimpleDecl ())
               {
                  string pt = tpl_full_type_text (pd->item_type != nullptr ? pd->item_type : declared_type (pd->type_spec, pd->declarator));
                  if (pt == "") return text;
                  if (pt == "void" ) continue;
                  params = params + (params != "" ? ", " : "") + pt;
               }
            string sig = result + " (*) (" + params + ")";
            if (! root->tpl_fn_types.contains (sig))
            {
               string name = "__cm_fn_" + IntToStr (root->tpl_fn_types.size () + 1);
               root->tpl_fn_types.store (sig, name);
               CmmDeclSect * list = parse_nested ("typedef " + result + " (* " + name + ") (" + params + ");\n", recallFileName (e->src_file));
               while (list != nullptr && list->first != nullptr)
               {
                  CmmItem * item = list->first;
                  item->remove ();
                  add_global (item);
               }
            }
            return root->tpl_fn_types.get (sig);
         }
   return text;
}

bool CmmCompiler::tpl_exact_plain (CmmSimpleDecl * first, CmmCallExpr * call)
{
   Sequence <string> at;
   for (CmmItem * a = call->param_list != nullptr ? call->param_list->first : nullptr; a != nullptr; a = a->next)
      if (CmmExpr * e = a->toExpr ())
      {
         CmmType * t = nullptr;
         string text = tpl_call_arg_type (e, t);
         if (text == "") return true;   // typ argumentu neznamy - nechat obycejny vyber
         at.add (text);
      }
   CmmScope * sc = first->item_context;
   for (int k = 0; k < sc->item_list.size (); k ++)
   {
      CmmSimpleDecl * d = convSimpleDecl (sc->item_list.get (k));
      if (d == nullptr || d->item_name != first->item_name || d->template_decl != nullptr) continue;
      CmmItemSect * fparams = nullptr;
      for (CmmDeclarator * dc = d->declarator; dc != nullptr && fparams == nullptr; dc = dc->inner_declarator)
         if (CmmFunctionDeclarator * fd = dc->toFunctionDeclarator ()) fparams = fd->parameters;
      int i = 0;
      bool exact = true;
      for (CmmItem * p = fparams != nullptr ? fparams->first : nullptr; p != nullptr && exact; p = p->next)
      {
         CmmSimpleDecl * pd = p->toSimpleDecl ();
         if (pd == nullptr) continue;
         if (pd->type_spec != nullptr && pd->declarator == nullptr && pd->type_spec->toSimpleType () != nullptr &&
             pd->type_spec->toSimpleType ()->a_void) continue;   // f (void)
         if (i >= at.size () || tpl_plain_text (pd->item_type != nullptr ? pd->item_type : pd->type_spec) != at.get (i)) exact = false;
         i ++;
      }
      if (exact && i == at.size ()) return true;
   }
   return false;
}

/* odvozeni argumentu vzoru funkcni sablony z volani (explicitni argumenty sq <int>, typy
   argumentu volani, implicitni argumenty sablony); false - vzor nelze pouzit */
/* the text of a type without const, & and spaces (const KCache::Key & => KCache::Key) */
static string tpl_plain_type_text (string w)
{
   string r = "";
   for (size_t i = 0; i < w.length (); i ++)
   {
      if (w.substr (i, 6) == "const " && (i == 0 || w [i - 1] == ' ')) { i += 5; continue; }
      if (w [i] != ' ' && w [i] != '&') r = r + w.substr (i, 1);
   }
   return r;
}

/* An explicit specialization whose template arguments are not written (template <> void
   qt_memconvert (qrgb666 * dest, const quint32 * src, int count), template <> quint32
   qt_colorConvert (quint32 color, quint32 dummy)) against a call with explicit arguments
   (qt_memconvert <DST, SRC> (...)): its arguments are those that make its parameters from the
   parameters of the general template (DST * dest, const SRC * src => qrgb666, quint32). */
static CmmType * tpl_strip_cv (CmmType * t)
{
   for (int guard = 0; t != nullptr && guard < 10; guard ++)
   {
      if (CmmConstSpecifier * cs = t->toConstSpecifier ()) t = cs->type_spec;
      else if (CmmDeclSpec * ds = t->toDeclSpec ()) t = ds->type_spec;
      else break;
   }
   return t;
}

bool CmmCompiler::tpl_spec_for_args (CmmSimpleDecl * spec, CmmTemplateName * tn)
{
   CmmScope * sc = spec->item_context;
   if (sc == nullptr) return false;
   int required = 0;
   int count = param_count (spec, required);
   CmmSimpleDecl * primary = nullptr;
   for (int k = 0; k < sc->item_list.size () && primary == nullptr; k ++)
      if (CmmSimpleDecl * d = convSimpleDecl (sc->item_list.get (k)))
         if (d != spec && d->template_decl != nullptr && ! tpl_explicit_spec (d->template_decl) && ! tpl_explicit_inst (d->template_decl) &&
             cm_source_name (d) == cm_source_name (spec))
         {
            int r = 0;
            if (param_count (d, r) == count) primary = d;
         }
   if (primary == nullptr) return false;
   Sequence <string> params, defaults;
   tpl_template_params (primary->template_decl, params, defaults);
   Dictionary <string, string> bound;
   CmmItemSect * pp = params_of (primary);
   CmmItemSect * sp = params_of (spec);
   CmmItem * si = sp != nullptr ? sp->first : nullptr;
   for (CmmItem * pi = pp != nullptr ? pp->first : nullptr; pi != nullptr && si != nullptr; pi = pi->next, si = si->next)
   {
      CmmSimpleDecl * pd = pi->toSimpleDecl ();
      CmmSimpleDecl * sd = si->toSimpleDecl ();
      if (pd == nullptr || sd == nullptr) continue;
      CmmType * pt = declared_type (pd->type_spec, pd->declarator);
      CmmType * st = sd->item_type != nullptr ? sd->item_type : declared_type (sd->type_spec, sd->declarator);
      for (int guard = 0; guard < 10; guard ++)
      {
         pt = tpl_strip_cv (pt);
         st = tpl_strip_cv (st);
         if (pt == nullptr || st == nullptr) break;
         if (CmmReferenceDeclarator * r = pt->toReferenceDeclarator ()) { pt = r->type_from; continue; }
         if (CmmReferenceDeclarator * r = st->toReferenceDeclarator ()) { st = r->type_from; continue; }
         CmmPointerDeclarator * p1 = pt->toPointerDeclarator ();
         CmmPointerDeclarator * p2 = st->toPointerDeclarator ();
         if (p1 == nullptr) break;
         if (p2 == nullptr) return false;
         pt = p1->type_from;
         st = p2->type_from;
      }
      if (pt == nullptr || st == nullptr) continue;
      string name = tpl_ast_arg_text (pt);
      bool is_param = false;
      for (int k = 0; k < params.size (); k ++)
         if (params.get (k) == name) is_param = true;
      if (! is_param) continue;
      string text = tpl_plain_type_text (tpl_ast_arg_text (st));
      if (bound.contains (name) && bound.get (name) != text) return false;
      bound.store (name, text);
   }
   int k = 0;
   for (CmmTemplateArg * a = tn->template_args->first; a != nullptr; a = a->next, k ++)
   {
      if (k >= params.size () || ! bound.contains (params.get (k))) return false;
      if (tpl_plain_type_text (tpl_arg_value (a)) != bound.get (params.get (k))) return false;
   }
   return k > 0;
}

bool CmmCompiler::tpl_deduce (CmmSimpleDecl * pattern, CmmTemplateName * tn, CmmCallExpr * call, Sequence <string> & args)
{
   Sequence <string> params;
   Sequence <string> defaults;
   tpl_template_params (pattern->template_decl, params, defaults);
   Dictionary <string, string> bind;
   int k = 0;
   if (params.size () == 0 && tn != nullptr && tn->template_args != nullptr && tn->template_args->first != nullptr)
   {
      // explicit specialization (template <> T * qobject_cast <T *> (QObject *)) for a call with
      // explicit arguments: the arguments must be the same
      CmmTemplateName * sn = nullptr;
      for (CmmDeclarator * d = pattern->declarator; d != nullptr && sn == nullptr; d = d->inner_declarator)
         if (CmmBasicDeclarator * bd = d->toBasicDeclarator ())
         {
            if (bd->qual_name != nullptr) sn = bd->qual_name->toTemplateName ();
            break;
         }
      // (template <> void qt_memconvert (qrgb666 *, const quint32 *, int) of qdrawhelper_p.h, called
      // as qt_memconvert <DST, SRC> (...): its arguments are not written - by the types of the
      // arguments of the call, below)
      if (sn == nullptr || sn->template_args == nullptr)
      {
         if (! tpl_explicit_spec (pattern->template_decl)) return false;
         return tpl_spec_for_args (pattern, tn);
      }
      CmmTemplateArg * x = tn->template_args->first;
      CmmTemplateArg * y = sn->template_args->first;
      for (; x != nullptr && y != nullptr; x = x->next, y = y->next)
      {
         string tx = tpl_arg_value (x), ty = tpl_arg_value (y), cx = "", cy = "";
         for (int i = 0; i < (int) tx.length (); i ++) if (tx [i] != ' ') cx = cx + tx.substr (i, 1);
         for (int i = 0; i < (int) ty.length (); i ++) if (ty [i] != ' ') cy = cy + ty.substr (i, 1);
         if (cx != cy || cx == "") return false;
      }
      if (x != nullptr || y != nullptr) return false;
      return true;
   }
   if (params.size () == 0 && tpl_explicit_spec (pattern->template_decl))
   {
      // explicit specialization without explicit arguments (template <> void qt_memfill
      // (quint32 * dest, quint32 color, int count) of Qt 4): only for arguments of exactly
      // these types; the other calls take the general pattern
      CmmItemSect * fparams = nullptr;
      for (CmmDeclarator * dc = pattern->declarator; dc != nullptr && fparams == nullptr; dc = dc->inner_declarator)
         if (CmmFunctionDeclarator * fd = dc->toFunctionDeclarator ()) fparams = fd->parameters;
      CmmItem * a = call->param_list != nullptr ? call->param_list->first : nullptr;
      for (CmmItem * p = fparams != nullptr ? fparams->first : nullptr; p != nullptr; p = p->next)
      {
         CmmSimpleDecl * pd = p->toSimpleDecl ();
         if (pd == nullptr) continue;
         if (pd->type_spec != nullptr && pd->declarator == nullptr && pd->type_spec->toSimpleType () != nullptr &&
             pd->type_spec->toSimpleType ()->a_void) continue;   // f (void)
         while (a != nullptr && a->toExpr () == nullptr) a = a->next;
         if (a == nullptr) return pd->init != nullptr;
         CmmType * t = nullptr;
         string text = tpl_call_arg_type (a->toExpr (), t);
         // (only the pointers and the classes decide: 0 for a quint32 is the same specialization)
         CmmType * pt = pd->item_type != nullptr ? pd->item_type : declared_type (pd->type_spec, pd->declarator);
         bool decides = pt != nullptr && (pt->kind == pointerDeclarator || pt->kind == referenceDeclarator);
         // (a pointer to T for a parameter const T *: quint32 * src for const quint32 *)
         string ptext = pt != nullptr ? tpl_plain_text (pt) : string ("");
         bool to_const = text != "" && ptext == "const " + text && text [text.length () - 1] == '*';
         if (decides && (text == "" || (ptext != text && ! to_const))) return false;
         a = a->next;
      }
      while (a != nullptr && a->toExpr () == nullptr) a = a->next;
      return a == nullptr;
   }
   if (tn != nullptr)
      for (CmmTemplateArg * a = tn->template_args != nullptr ? tn->template_args->first : nullptr; a != nullptr; a = a->next, k ++)
      {
         if (k >= params.size ()) return false;   // vic explicitnich argumentu nez parametru
         bind.store (params.get (k), tpl_arg_value (a));
      }
   int cnt_args = 0;
   for (CmmItem * a = call->param_list != nullptr ? call->param_list->first : nullptr; a != nullptr; a = a->next)
      if (a->toExpr () != nullptr) cnt_args ++;
   int required = 0;
   int cnt = param_count (pattern, required);
   if (cnt_args < required || (cnt_args > cnt && ! ov_has_dots (pattern))) return false;
   // parametry vzoru proti argumentum volani
   CmmItemSect * fparams = nullptr;
   for (CmmDeclarator * d = pattern->declarator; d != nullptr && fparams == nullptr; d = d->inner_declarator)
      if (CmmFunctionDeclarator * fd = d->toFunctionDeclarator ()) fparams = fd->parameters;
   CmmItem * p = fparams != nullptr ? fparams->first : nullptr;
   for (CmmItem * a = call->param_list != nullptr ? call->param_list->first : nullptr; a != nullptr && p != nullptr; a = a->next, p = p->next)
   {
      CmmSimpleDecl * pd = p->toSimpleDecl ();
      CmmExpr * e = a->toExpr ();
      if (pd == nullptr || e == nullptr) continue;
      CmmType * at = nullptr;
      string at_text = tpl_call_arg_type (e, at);
      // (the real libstdc++ keeps const in the text of a type: the result const int & of qMin
      // <int> as an argument of qMax (a, qMin (b, c)) was "const int" against "int" of a. The
      // const of the argument itself is not a part of the deduced type; const char * stays.)
      if (at_text.length () > 6 && at_text.substr (0, 6) == "const " && at_text [at_text.length () - 1] != '*' &&
          at_text [at_text.length () - 1] != '&' && (int) at_text.find ('<') < 0)
         at_text = at_text.substr (6);
      CmmType * pt = pd->item_type != nullptr ? pd->item_type : pd->type_spec;
      CmmType * ts = pd->type_spec;   // Box <T> &, Box <T> *, const Pt <T> &
      while (ts != nullptr && (ts->toConstSpecifier () != nullptr || ts->toDeclSpec () != nullptr))
         ts = ts->toConstSpecifier () != nullptr ? ts->toConstSpecifier ()->type_spec : ts->toDeclSpec ()->type_spec;
      CmmTemplateName * leaf = ts != nullptr ? ts->toTemplateName () : nullptr;
      // typ argumentu znamy a nesedi => vzor nelze pouzit; s explicitnimi argumenty (code <double> (7))
      // se argument prevede (jako v C++ - explicitne zadany parametr se neodvozuje)
      if (! tpl_unify (pt, at, at_text, params, bind, leaf))
      {
         if ((at != nullptr || at_text != "") && k == 0) return false;
         // explicit arguments (qMapLessThanKey <Key> (a, b) of Qt 4 with the patterns
         // (const Key &, const Key &), (Ptr *, Ptr *), (const Ptr *, const Ptr *)): an argument
         // is converted, but not a value to a pointer and not X * to X * * (Ptr given as X *)
         // (the argument is known only by the text of its type - KCache::Key, const KCache::Key
         // for Ptr given as KCache::Key: an object of the class X is not converted to X *.
         // QMap <QFontCache::Key, V> had the three patterns ambiguous.)
         if (k != 0 && at_text != "")
         {
            CmmType * sp2 = pt;
            for (int guard = 0; sp2 != nullptr && guard < 20; guard ++)
            {
               if (CmmReferenceDeclarator * r = sp2->toReferenceDeclarator ()) sp2 = r->type_from;
               else if (CmmConstSpecifier * cs = sp2->toConstSpecifier ()) sp2 = cs->type_spec;
               else if (CmmDeclSpec * ds = sp2->toDeclSpec ()) sp2 = ds->type_spec;
               else break;
            }
            if (CmmPointerDeclarator * pp2 = sp2 != nullptr ? sp2->toPointerDeclarator () : nullptr)
            {
               CmmType * pe2 = pp2->type_from;
               while (pe2 != nullptr && pe2->toConstSpecifier () != nullptr) pe2 = pe2->toConstSpecifier ()->type_spec;
               if (pe2 != nullptr && pe2->toSimpleName () != nullptr && bind.contains (pe2->toSimpleName ()->id))
               {
                  string ta = tpl_plain_type_text (at_text);
                  string tb = tpl_plain_type_text (bind.get (pe2->toSimpleName ()->id));
                  if (ta != "" && ta == tb) return false;
               }
            }
         }
         if (at != nullptr && k != 0)
         {
            CmmType * sp = pt;
            CmmType * sa = at;
            for (int guard = 0; sp != nullptr && guard < 20; guard ++)
            {
               if (CmmReferenceDeclarator * r = sp->toReferenceDeclarator ()) sp = r->type_from;
               else if (CmmConstSpecifier * cs = sp->toConstSpecifier ()) sp = cs->type_spec;
               else if (CmmDeclSpec * ds = sp->toDeclSpec ()) sp = ds->type_spec;
               else break;
            }
            for (int guard = 0; sa != nullptr && guard < 20; guard ++)
            {
               if (CmmReferenceDeclarator * r = sa->toReferenceDeclarator ()) sa = r->type_from;
               else if (CmmConstSpecifier * cs = sa->toConstSpecifier ()) sa = cs->type_spec;
               else if (CmmDeclSpec * ds = sa->toDeclSpec ()) sa = ds->type_spec;
               else break;
            }
            if (CmmPointerDeclarator * pp = sp != nullptr ? sp->toPointerDeclarator () : nullptr)
            {
               CmmType * elem = nullptr;
               if (sa != nullptr && sa->toPointerDeclarator () != nullptr) elem = sa->toPointerDeclarator ()->type_from;
               else if (sa != nullptr && sa->toArrayDeclarator () != nullptr) elem = sa->toArrayDeclarator ()->type_from;
               // (only a pointer to a parameter of the template; a number or an enum - an object
               // can have a conversion operator: qobject_cast <T *> (pointer) with a QPointer <T>)
               bool known_value = sa != nullptr && (sa->toSimpleType () != nullptr || sa->toEnum () != nullptr);
               CmmType * pe = pp->type_from;
               while (pe != nullptr && pe->toConstSpecifier () != nullptr) pe = pe->toConstSpecifier ()->type_spec;
               while (elem != nullptr && elem->toConstSpecifier () != nullptr) elem = elem->toConstSpecifier ()->type_spec;
               bool of_param = pe != nullptr && pe->toSimpleName () != nullptr && bind.contains (pe->toSimpleName ()->id);
               if (elem == nullptr && known_value && of_param) return false;
               if (elem != nullptr && of_param)
               {
                  string bound = bind.get (pe->toSimpleName ()->id);
                  while (bound != "" && bound [bound.length () - 1] == ' ') bound = bound.substr (0, bound.length () - 1);
                  if (bound != "" && bound [bound.length () - 1] == '*' && elem->toPointerDeclarator () == nullptr) return false;
               }
            }
         }
      }
   }
   for (int m = 0; m < params.size (); m ++)
   {
      if (! bind.contains (params.get (m)) && defaults.get (m) != "") bind.store (params.get (m), defaults.get (m));
      if (! bind.contains (params.get (m))) return false;
      args.add (bind.get (params.get (m)));
   }
   return true;
}

/* explicitni instance (bod 7.19): argumenty vzoru z typu parametru deklarace
   template long sq (long); a z explicitnich argumentu sq <double> */
bool CmmCompiler::tpl_deduce_decl (CmmSimpleDecl * pattern, CmmTemplateName * tn, CmmFunctionDeclarator * fd, Sequence <string> & args)
{
   Sequence <string> params;
   Sequence <string> defaults;
   tpl_template_params (pattern->template_decl, params, defaults);
   Dictionary <string, string> bind;
   int k = 0;
   if (tn != nullptr)
      for (CmmTemplateArg * a = tn->template_args != nullptr ? tn->template_args->first : nullptr; a != nullptr; a = a->next, k ++)
      {
         if (k >= params.size ()) return false;
         bind.store (params.get (k), tpl_arg_value (a));
      }
   CmmItemSect * pparams = nullptr;
   for (CmmDeclarator * d = pattern->declarator; d != nullptr && pparams == nullptr; d = d->inner_declarator)
      if (CmmFunctionDeclarator * pf = d->toFunctionDeclarator ()) pparams = pf->parameters;
   CmmItem * p = pparams != nullptr ? pparams->first : nullptr;
   CmmItem * a = fd != nullptr && fd->parameters != nullptr ? fd->parameters->first : nullptr;
   for (; p != nullptr || a != nullptr; p = p != nullptr ? p->next : nullptr, a = a != nullptr ? a->next : nullptr)
   {
      CmmSimpleDecl * pd = p != nullptr ? p->toSimpleDecl () : nullptr;
      CmmSimpleDecl * ad = a != nullptr ? a->toSimpleDecl () : nullptr;
      if (pd == nullptr || ad == nullptr) return false;   // jiny pocet parametru
      CmmType * at = ad->item_type != nullptr ? ad->item_type : declared_type (ad->type_spec, ad->declarator);
      CmmType * st = at;
      while (st != nullptr)
      {
         if (CmmReferenceDeclarator * r = st->toReferenceDeclarator ()) st = r->type_from;
         else if (CmmConstSpecifier * cs = st->toConstSpecifier ()) st = cs->type_spec;
         else if (CmmDeclSpec * ds = st->toDeclSpec ()) st = ds->type_spec;
         else break;
      }
      CmmType * pt = pd->item_type != nullptr ? pd->item_type : pd->type_spec;
      CmmType * ts = pd->type_spec;
      while (ts != nullptr && (ts->toConstSpecifier () != nullptr || ts->toDeclSpec () != nullptr))
         ts = ts->toConstSpecifier () != nullptr ? ts->toConstSpecifier ()->type_spec : ts->toDeclSpec ()->type_spec;
      CmmTemplateName * leaf = ts != nullptr ? ts->toTemplateName () : nullptr;
      if (! tpl_unify (pt, at, st != nullptr ? tpl_ast_arg_text (st) : string (""), params, bind, leaf)) return false;
   }
   for (int m = 0; m < params.size (); m ++)
   {
      if (! bind.contains (params.get (m)) && defaults.get (m) != "") bind.store (params.get (m), defaults.get (m));
      if (! bind.contains (params.get (m))) return false;
      args.add (bind.get (params.get (m)));
   }
   return true;
}

/* specificnost vzoru pro vyber z pretizenych funkcnich sablon: ukazatele, sablony trid a pevne
   typy v parametrech (T * je specifictejsi nez T, Box <T> nez T) */
/* type with const under its pointers and references (const QObject *, const T &) */
static bool tpl_const_target (CmmType * t)
{
   for (int guard = 0; t != nullptr && guard < 20; guard ++)
   {
      if (t->toConstSpecifier () != nullptr) return true;
      if (CmmReferenceDeclarator * r = t->toReferenceDeclarator ()) t = r->type_from;
      else if (CmmDeclSpec * ds = t->toDeclSpec ()) t = ds->type_spec;
      else if (CmmPointerDeclarator * pp = t->toPointerDeclarator ()) t = pp->type_from;
      else break;
   }
   return false;
}

/* overloaded function templates that differ only in const (qobject_cast <T> (QObject *) and
   (const QObject *)): number of parameters whose const agrees with the argument */
int CmmCompiler::tpl_const_match (CmmSimpleDecl * pattern, CmmCallExpr * call)
{
   int result = 0;
   CmmItemSect * fparams = nullptr;
   for (CmmDeclarator * d = pattern->declarator; d != nullptr && fparams == nullptr; d = d->inner_declarator)
      if (CmmFunctionDeclarator * fd = d->toFunctionDeclarator ()) fparams = fd->parameters;
   CmmItem * p = fparams != nullptr ? fparams->first : nullptr;
   for (CmmItem * a = call->param_list != nullptr ? call->param_list->first : nullptr; a != nullptr && p != nullptr; a = a->next, p = p->next)
   {
      CmmSimpleDecl * pd = p->toSimpleDecl ();
      CmmExpr * e = a->toExpr ();
      if (pd == nullptr || e == nullptr) continue;
      CmmType * at = nullptr;
      string at_text = tpl_call_arg_type (e, at);
      bool arg_const = at != nullptr ? tpl_const_target (at) : at_text.find ("const ") != string::npos;
      bool par_const = tpl_const_target (pd->type_spec) || tpl_const_target (pd->item_type);
      if (arg_const == par_const) result ++;
   }
   return result;
}

/* parameters of a class type (QStyleOption * opt, QString & value) against the arguments:
   -1 = an argument of another class or not an object (the pattern is not usable), otherwise
   2 for the same class and 1 for a derived class */
int CmmCompiler::tpl_class_match (CmmSimpleDecl * pattern, CmmCallExpr * call)
{
   int result = 0;
   CmmItemSect * fparams = nullptr;
   for (CmmDeclarator * d = pattern->declarator; d != nullptr && fparams == nullptr; d = d->inner_declarator)
      if (CmmFunctionDeclarator * fd = d->toFunctionDeclarator ()) fparams = fd->parameters;
   CmmItem * p = fparams != nullptr ? fparams->first : nullptr;
   for (CmmItem * a = call->param_list != nullptr ? call->param_list->first : nullptr; a != nullptr && p != nullptr; a = a->next, p = p->next)
   {
      CmmSimpleDecl * pd = p->toSimpleDecl ();
      CmmExpr * e = a->toExpr ();
      if (pd == nullptr || e == nullptr) continue;
      CmmType * pt = strip_type (pd->item_type);
      while (pt != nullptr && pt->toPointerDeclarator () != nullptr) pt = strip_type (pt->toPointerDeclarator ()->type_from);
      CmmClass * pc = pt != nullptr ? complete_class (pt->toClass ()) : nullptr;
      if (pc == nullptr || pc->template_decl != nullptr) continue;
      CmmType * at = nullptr;
      tpl_call_arg_type (e, at);
      at = strip_type (at);
      while (at != nullptr && (at->toPointerDeclarator () != nullptr || at->toArrayDeclarator () != nullptr))
         at = strip_type (at->toDeclarator ()->type_from);
      if (at == nullptr) continue;   // not known
      CmmClass * ac = complete_class (at->toClass ());
      if (ac == nullptr)
      {
         if (at->toSimpleType () != nullptr || at->toEnum () != nullptr) return -1;
         continue;
      }
      if (ac == pc) { result += 2; continue; }
      bool derived = false;
      for (CmmClass * b = base_class (ac); b != nullptr && ! derived; b = base_class (b))
         derived = complete_class (b) == pc;
      // an object with a conversion operator to a pointer to the class or to a class derived from
      // it (qobject_cast <QStyleSheetStyle *> (d->extra->style) with a QPointer <QStyle>)
      if (! derived && cmm_lib_main != "" && pd->item_type != nullptr && strip_type (pd->item_type) != nullptr &&
          strip_type (pd->item_type)->toPointerDeclarator () != nullptr)
         for (CmmClass * oc = ac; oc != nullptr && oc->members != nullptr && ! derived; oc = complete_class (base_class (oc)))
            for (CmmItem * item = oc->members->first; item != nullptr && ! derived; item = item->next)
               if (CmmSimpleDecl * m = item->toSimpleDecl ())
                  if (m->is_function && m->item_name.substr (0, 14) == "operator_conv_")
                  {
                     CmmType * rt = strip_type (decl_result_type (m));
                     if (rt == nullptr || rt->toPointerDeclarator () == nullptr) continue;
                     rt = strip_type (rt->toPointerDeclarator ()->type_from);
                     for (CmmClass * rc = rt != nullptr ? complete_class (rt->toClass ()) : nullptr; rc != nullptr && ! derived;
                          rc = complete_class (base_class (rc)))
                        derived = rc == pc;
                  }
      if (! derived) return -1;
      result += 1;
   }
   return result;
}

int CmmCompiler::tpl_specificity (CmmSimpleDecl * pattern)
{
   Sequence <string> params;
   Sequence <string> defaults;
   tpl_template_params (pattern->template_decl, params, defaults);
   int result = 0;
   CmmItemSect * fparams = nullptr;
   for (CmmDeclarator * d = pattern->declarator; d != nullptr && fparams == nullptr; d = d->inner_declarator)
      if (CmmFunctionDeclarator * fd = d->toFunctionDeclarator ()) fparams = fd->parameters;
   for (CmmItem * p = fparams != nullptr ? fparams->first : nullptr; p != nullptr; p = p->next)
   {
      CmmSimpleDecl * pd = p->toSimpleDecl ();
      if (pd == nullptr) continue;
      CmmType * t = pd->item_type != nullptr ? pd->item_type : pd->type_spec;
      for (int guard = 0; t != nullptr && guard < 20; guard ++)
      {
         if (CmmReferenceDeclarator * r = t->toReferenceDeclarator ()) t = r->type_from;
         else if (CmmConstSpecifier * cs = t->toConstSpecifier ()) t = cs->type_spec;
         else if (CmmDeclSpec * ds = t->toDeclSpec ()) t = ds->type_spec;
         else if (CmmPointerDeclarator * pp = t->toPointerDeclarator ()) { result ++; t = pp->type_from; }
         else if (CmmArrayDeclarator * aa = t->toArrayDeclarator ()) { result ++; t = aa->type_from; }
         else break;
      }
      CmmTemplateName * leaf = nullptr;
      CmmType * ts = pd->type_spec;
      while (ts != nullptr && (ts->toConstSpecifier () != nullptr || ts->toDeclSpec () != nullptr))
         ts = ts->toConstSpecifier () != nullptr ? ts->toConstSpecifier ()->type_spec : ts->toDeclSpec ()->type_spec;
      if (ts != nullptr) leaf = ts->toTemplateName ();
      if (leaf != nullptr) result += 2;
      else if (CmmSimpleName * n = t != nullptr ? t->toSimpleName () : nullptr)
      {
         bool is_param = false;
         for (int k = 0; k < params.size (); k ++) if (params.get (k) == n->id) is_param = true;
         if (! is_param) result += 2;   // pevny typ
      }
      else if (t != nullptr) result += 2;   // pevny typ (int, trida)
   }
   return result;
}

/* volani funkcni sablony: sq (1.5) (odvozeni), sq <int> (3) - prepoji se na instanci */
static int tpl_rvalue_params (CmmSimpleDecl * f);

bool CmmCompiler::tpl_call (CmmCallExpr * call, CmmItem * top)
{
   CmmExpr * left = call->left;
   CmmTemplateName * tn = left != nullptr ? left->toTemplateName () : nullptr;
   // Box <int> (9) - docasny objekt instance: jmeno tridy jako obycejne jmeno (pruchody T (x))
   if (tn != nullptr)
      if (CmmClass * inst = convClass (tn->item_decl))
         if (inst->template_decl == nullptr)
         {
            CmmSimpleName * n = new CmmSimpleName;
            n->kind = simpleName;
            n->id = inst->item_name;
            n->item_decl = inst;
            n->item_type = inst;
            n->type_flag = true;
            n->src_file = left->src_file; n->src_line = left->src_line; n->src_col = left->src_col;
            call->left = n;
            return false;   // zadna nova instance
         }
   // sablona metody: a.add (2), a.conv <double> (1), p->as <int> ()
   CmmAccessExpr * acc = left != nullptr ? left->toAccessExpr () : nullptr;
   if (acc != nullptr && acc->field_name != nullptr) tn = acc->field_name->toTemplateName ();
   // (v.value) <QColor> (): the template arguments are written after the member expression
   bool tn_over_acc = false;
   if (acc == nullptr && tn != nullptr && tn->left != nullptr && tn->left->toAccessExpr () != nullptr && cmm_lib_main != "")
   {
      acc = tn->left->toAccessExpr ();
      tn_over_acc = true;
   }
   CmmDecl * ld = acc != nullptr ? acc->item_decl :
                  tn != nullptr ? (tn->left != nullptr ? tn->left->item_decl : nullptr) : (left != nullptr ? left->item_decl : nullptr);
   CmmSimpleDecl * first = convSimpleDecl (ld);
   // --lib-headers: v.value <QColor> () - a method template of a library class (the member
   // expression has no declaration): the pattern in the class of the object
   if (first != nullptr && first->template_decl == nullptr && acc != nullptr && tn != nullptr && cmm_lib_main != "") first = nullptr;
   if (first == nullptr && acc != nullptr && tn != nullptr && (tn->left != nullptr || tn_over_acc) && cmm_lib_main != "" &&
       acc->left != nullptr && acc->left->item_type != nullptr)
   {
      CmmType * ot = acc->left->item_type;
      for (int guard = 0; ot != nullptr && guard < 10; guard ++)
      {
         if (CmmReferenceDeclarator * r = ot->toReferenceDeclarator ()) ot = r->type_from;
         else if (CmmConstSpecifier * c = ot->toConstSpecifier ()) ot = c->type_spec;
         else if (CmmDeclSpec * ds = ot->toDeclSpec ()) ot = ds->type_spec;
         else if (CmmPointerDeclarator * pd = ot->toPointerDeclarator ()) { if (acc->kind != ptrFieldExpr) break; ot = pd->type_from; }
         else break;
      }
      string mname = tn_over_acc ? get_simple_name (acc->field_name) : get_simple_name (tn->left);
      for (CmmClass * oc = complete_class (class_of_type (ot)); oc != nullptr && oc->members != nullptr && first == nullptr;
           oc = complete_class (base_class (oc)))
         for (CmmItem * item = oc->members->first; item != nullptr && first == nullptr; item = item->next)
            if (CmmSimpleDecl * m = item->toSimpleDecl ())
               if (m->item_name == mname && mname != "" && m->template_decl != nullptr && m->body != nullptr) first = m;
   }
   if (first == nullptr) return false;
   if (first->template_decl == nullptr)   // obycejna funkce stejneho jmena jako funkcni sablona (bod 7.23)
   {
      CmmCompiler * rt = tpl_root != nullptr ? tpl_root : this;
      // (--lib-headers: the patterns of headers are not in tpl_func_names; the search below decides)
      // (--lib-headers: f <T> (x) with the name bound to a friend declared in a class - template
      // <typename T> friend T qvariant_cast (const QVariant &): the patterns of the enclosing scope)
      bool friend_name = tn != nullptr && cmm_lib_main != "" && first->item_context != nullptr &&
                         first->item_context->toClass () != nullptr;
      // (f <A, B> (x) with the name bound to an ordinary function that overloads the template -
      // qt_memconvert of Qt 4: explicit arguments name the template, the search below finds it)
      if (first->item_context == nullptr ||
          (cmm_lib_main == "" && tn == nullptr && ! rt->tpl_func_names.contains (first->item_name))) return false;
      if (! friend_name && tn == nullptr && tpl_exact_plain (first, call)) return false;
      CmmSimpleDecl * pat = nullptr;
      CmmScope * sc = first->item_context;
      if (friend_name)
         for (int guard = 0; sc != nullptr && sc->toClass () != nullptr && guard < 20; guard ++) sc = sc->item_context;
      if (sc == nullptr) return false;
      for (int k = 0; k < sc->item_list.size () && pat == nullptr; k ++)
         if (CmmSimpleDecl * d = convSimpleDecl (sc->item_list.get (k)))
            if (cm_source_name (d) == cm_source_name (first) && d->template_decl != nullptr && d->body != nullptr &&
                ! tpl_explicit_inst (d->template_decl) && ! tpl_explicit_spec (d->template_decl))
               pat = d;
      // (the name is bound to an instance of an explicit specialization - qSwap <QString> made
      // for an earlier call: its scope is not the scope of the patterns)
      if (pat == nullptr && cmm_lib_main != "" && rt->global_scope != nullptr && rt->global_scope != sc)
      {
         sc = rt->global_scope;
         for (int k = 0; k < sc->item_list.size () && pat == nullptr; k ++)
            if (CmmSimpleDecl * d = convSimpleDecl (sc->item_list.get (k)))
               if (cm_source_name (d) == cm_source_name (first) && d->template_decl != nullptr && d->body != nullptr &&
                   ! tpl_explicit_inst (d->template_decl) && ! tpl_explicit_spec (d->template_decl))
                  pat = d;
      }
      if (pat == nullptr) return false;
      first = pat;
   }
   else if (tn == nullptr && acc == nullptr && first->item_context != nullptr && first != tpl_only_pattern &&
            tpl_exact_plain (first, call))
   {
      // sablona deklarovana az za obycejnou funkci (jmeno ukazuje na sablonu): presna obycejna funkce
      CmmScope * sc = first->item_context;
      for (int k = sc->item_list.size () - 1; k >= 0; k --)
         if (CmmSimpleDecl * d = convSimpleDecl (sc->item_list.get (k)))
            if (cm_source_name (d) == cm_source_name (first) && d->template_decl == nullptr)
            {
               left->item_decl = d;   // vyber varianty (parser_overload_expr) pak mezi obycejnymi funkcemi
               left->item_type = d->item_type;
               call->item_type = decl_result_type (d);   // ne T vzoru
               break;
            }
      return false;
   }
   // QMetaObject::SuperData::link <QTextEdit::staticMetaObject> () (the code of moc, Qt 5.15):
   // the template argument is an object, not a type - an instance named by its type would be
   // one for all objects. No instance: the generator writes the address of the argument
   // (global_init, instr-asm-class.cc).
   if (cmm_lib_main != "" && tn != nullptr && first->item_name == "link" && first->item_context != nullptr &&
       first->item_context->toClass () != nullptr && cmm_lib_file (first->src_file) &&
       first->item_context->item_name.find ("SuperData") != string::npos)
      return false;
   // pretizene funkcni sablony: vsechny vzory stejneho jmena v rozsahu, vybere se
   // pouzitelny (pocet argumentu, odvozeni) a z nich nejspecifictejsi (T * pred T)
   Sequence <CmmSimpleDecl *> cands;
   CmmScope * cand_scope = first->item_context;
   // (the name was found as a friend declared in a class - template <typename T> friend T
   // qvariant_cast (const QVariant &): the patterns are in the enclosing namespace)
   if (cmm_lib_main != "" && call->left != nullptr && call->left->toAccessExpr () == nullptr)
      for (int guard = 0; cand_scope != nullptr && cand_scope->toClass () != nullptr && guard < 20; guard ++)
         cand_scope = cand_scope->item_context;
   if (CmmScope * sc = cand_scope)
      for (int k = 0; k < sc->item_list.size (); k ++)
         if (CmmSimpleDecl * d = convSimpleDecl (sc->item_list.get (k)))
            if (cm_source_name (d) == cm_source_name (first) && d->template_decl != nullptr && d->body != nullptr)
               cands.add (d);
   if (cands.size () == 0) cands.add (first);
   // (an operator template chosen by lib_template_operator: the operators have no name to tell
   // operator== from operator< - only that pattern)
   if (tpl_only_pattern != nullptr && first == tpl_only_pattern)
   {
      cands.clear ();
      cands.add (first);
   }
   CmmSimpleDecl * pattern = nullptr;
   Sequence <string> args;
   int best = -1;
   bool ambiguous = false;
   for (int c = 0; c < cands.size (); c ++)
   {
      Sequence <string> cargs;
      if (! tpl_deduce (cands.get (c), tn, call, cargs)) continue;
      int cm = cmm_lib_main != "" ? tpl_class_match (cands.get (c), call) : 0;
      // (the only pattern, with explicit arguments: the argument of the call is converted -
      // qvariant_cast <quintptr> (tabBar->tabText (i)) of Qt 4, a QString for const QVariant &)
      if (cm < 0 && cands.size () == 1 && tn != nullptr && tn->template_args != nullptr && tn->template_args->first != nullptr &&
          cargs.size () > 0)
         cm = 0;
      if (cm < 0) continue;   // qstyleoption_cast (QStyleHintReturn *), qSwap <QString> for other arguments
      // qFromBigEndian <quint32> (gmapPtr [g]) (qfontengine_qpf.cpp): the pattern T f (const uchar *)
      // and its specializations are not for a number, the pattern T f (T) is
      if (cmm_lib_main != "" && cands.size () > 1 && call->param_list != nullptr)
      {
         bool unfit = false;
         CmmItem * arg = call->param_list->first;
         if (CmmItemSect * plist = params_of (cands.get (c)))
            for (CmmItem * pi = plist->first; pi != nullptr && arg != nullptr; pi = pi->next)
            {
               CmmSimpleDecl * pd = pi->toSimpleDecl ();
               CmmExpr * ax = arg->toExpr ();
               if (pd != nullptr && ax != nullptr && pd->item_type != nullptr && ax->item_type != nullptr &&
                   is_pointer_type (pd->item_type) && ! is_ref_decl (pd) && ! ax->is_imm)
               {
                  CmmType * at = strip_reference (ax->item_type);
                  if (at != nullptr && ! is_pointer_type (at) && ! is_array_type (at) && class_of_type (at) == nullptr &&
                      (at->kind == simpleType || at->toEnum () != nullptr))
                     unfit = true;
               }
               arg = arg->next;
            }
         if (unfit) continue;
      }
      int spec = 100 * tpl_specificity (cands.get (c)) + 10 * cm + tpl_const_match (cands.get (c), call);
      if (cargs.size () == 0 && ((tn != nullptr && tn->template_args != nullptr && tn->template_args->first != nullptr) ||
                                 tpl_explicit_spec (cands.get (c)->template_decl)))
         spec = spec + 1000;   // the explicit specialization for these arguments
      if (spec > best) { best = spec; pattern = cands.get (c); args = cargs; ambiguous = false; }
      // f (T, T) and f (T1, T2) for two arguments of one type: the pattern with fewer parameters
      // is the more specialized one (qYouForgotTheQ_OBJECT_Macro of Q_OBJECT)
      else if (spec == best && cargs.size () < args.size ()) { pattern = cands.get (c); args = cargs; ambiguous = false; }
      else if (spec == best && cargs.size () == args.size ())
      {
         // f (T &) and f (T &&) of a library header (std::getline (istream &, string &) and
         // (istream &&, string &)): cmm has no rvalue references - the one without them
         int r_new = cmm_lib_main != "" ? tpl_rvalue_params (cands.get (c)) : 0;
         int r_old = cmm_lib_main != "" && pattern != nullptr ? tpl_rvalue_params (pattern) : 0;
         if (r_new < r_old) { pattern = cands.get (c); args = cargs; ambiguous = false; }
         else if (r_new == r_old) ambiguous = true;
      }
   }
   if (pattern == nullptr) return false;   // nelze odvodit - zustane (chyba pozdeji)
   // templates of library headers are not instantiated - except function templates whose bodies
   // were kept (--lib-headers: qAbs, qMin, ...)
   if (cmm_lib_file (pattern->src_file) && (pattern->body == nullptr || cmm_lib_main == "")) return false;
   // std::forward <T> (x), std::move (x): two patterns that differ by & and && - the generator
   // takes the argument itself (cpp_lib_move_arg), no instance
   if (cmm_lib_main != "" && (first->item_name == "forward" || first->item_name == "move") && first->item_context != nullptr &&
       first->item_context->toNamespace () != nullptr && first->item_context->toNamespace ()->item_name == "std" &&
       call->param_list != nullptr && call->param_list->first != nullptr && call->param_list->first->next == nullptr)
      return false;
   if (ambiguous)
   {
      error_at_place ("Call of overloaded function template " + first->item_name + " is ambiguous",
                      recallFileName (call->src_file), call->src_line, call->src_col);
      return false;
   }
   CmmSimpleDecl * inst = nullptr;
   if (cmm_lib_main != "" && cmm_imacros != "" && cmm_lib_file (pattern->src_file))
   {
      // the real libstdc++: the text of an instance of a function template of the library that
      // cannot be read (std::__write <...> of the streams: iterators of the locale) - no
      // instance, the call stays a call of the library; not an error of the program
      jmp_buf s_jump;
      memcpy (s_jump, error_jump, sizeof (jmp_buf));
      int s_optional_4 = lib_optional_depth;
      bool s_ready = error_jump_ready;
      disable_error_messages ();
      noMessages ++;
      error_jump_ready = true;
      if (setjmp (error_jump) == 0) inst = tpl_function_instance (pattern, args, top);
      else inst = nullptr;
      memcpy (error_jump, s_jump, sizeof (jmp_buf));
      lib_optional_depth = s_optional_4;
      error_jump_ready = s_ready;
      noMessages --;
      enable_error_messages ();
      if (inst == nullptr && getenv ("CMM_LIB_VERBOSE") != nullptr)
         info ("instance of the function template " + pattern->item_name + " of a header not made (a call of the library): " + last_error_msg);
   }
   else inst = tpl_function_instance (pattern, args, top);
   if (inst == nullptr) return false;
   if (acc != nullptr)
   {
      CmmSimpleName * fn = new CmmSimpleName;
      fn->kind = simpleName;
      fn->id = inst->item_name;
      fn->item_decl = inst;
      fn->item_type = inst->item_type;
      fn->item_owner = acc->field_name->item_owner;
      copy_location (fn, acc->field_name);
      acc->field_name = fn;
      acc->item_decl = inst;
      acc->item_type = inst->item_type;
      if (tn_over_acc) call->left = acc;
      call->item_type = decl_result_type (inst);
      return true;
   }
   CmmSimpleName * n = new CmmSimpleName;
   n->kind = simpleName;
   n->id = inst->item_name;
   n->item_decl = inst;
   n->item_type = inst->item_type;
   n->src_file = left->src_file; n->src_line = left->src_line; n->src_col = left->src_col;
   call->left = n;
   call->item_type = decl_result_type (inst);   // typ vysledku instance (ne T vzoru)
   return true;
}

/* volani funkcnich sablon v programu: instance v kolech (instance muze volat dalsi sablonu) */
class TplAstCalls : public TreeIfc
{
public:
   CmmCompiler * parser;
   CmmItem * top;
   int changed;
   int in_body = 0;   // inside the body of a function
   CmmBasic * call_left = nullptr;   // the name of the function of the call that is visited
   void add (string name, CmmBasic * value) override { visit (value); }
   void visit (CmmBasic * b)
   {
      if (b == nullptr) return;
      if (CmmDecl * d = b->toDecl ())
         if (d->template_decl != nullptr) return;   // vzor sablony (T neni typ)
      if (b->kind == templateDecl) return;
      CmmBasic * s_left = call_left;
      if (CmmCallExpr * c = b->toCallExpr ()) call_left = c->left;
      b->subitems (this);
      call_left = s_left;
      // f <T> that is not called: the address of the instance
      // (and in an initializer of a global variable of the source: a table of functions)
      if (b->kind == templateName && b != call_left &&
          (in_body > 0 || (cmm_lib_main != "" && ! cmm_lib_file (b->src_file))))
         if (parser->tpl_value (b->toTemplateName (), top)) changed ++;
      if (CmmSimpleDecl * d = b->toSimpleDecl ())
         if (d->body != nullptr) { in_body ++; visit (d->body); in_body --; }
      if (CmmClass * cls = b->toClass ())
         if (cls->members != nullptr)
            for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
               visit (item);
      if (CmmCallExpr * c = b->toCallExpr ())
      {
         // --lib-headers: a call in a declaration of a header outside of any function
         bool optional = cmm_lib_main != "" && in_body == 0 && cmm_lib_file (c->src_file);
         int ostart = optional ? lib_optional_begin () : 0;
         bool made = parser->tpl_call (c, top);
         if (optional) lib_optional_end (ostart);
         if (made)
         {
            changed ++;
            parser_overload_expr (c, nullptr);   // jmeno instance (f__i), varianta skupiny (bod 7.4)
            parser->sema_call_args (c);          // implicitni hodnoty, prevody (bod 7.5)
         }
      }
   }
};

/* f <T> as a value - ConstructPtr cptr = qMetaTypeConstructHelper <T>; (qRegisterMetaType of
   Qt 4): the instance of the function template for the explicit arguments is made and the name
   is bound to it (the generator takes the name inside the template name, instr-asm.cc gen). */
bool CmmCompiler::tpl_value (CmmTemplateName * tn, CmmItem * top)
{
   if (tn == nullptr || tn->left == nullptr || tn->template_args == nullptr || tn->template_args->first == nullptr) return false;
   CmmSimpleDecl * first = convSimpleDecl (tn->item_decl);
   if (first == nullptr) first = convSimpleDecl (tn->left->item_decl);
   if (first == nullptr || first->template_decl == nullptr || first->item_context == nullptr) return false;
   if (! (first->is_function || is_func_decl (first))) return false;
   if (first->item_context->toClass () != nullptr) return false;   // (not for method templates)
   Sequence <string> args;
   for (CmmTemplateArg * a = tn->template_args->first; a != nullptr; a = a->next)
      args.add (tpl_arg_value (a));
   // the pattern of this name with a body and this number of parameters
   CmmSimpleDecl * pattern = nullptr;
   CmmScope * sc = first->item_context;
   // an explicit specialization for these arguments (template <> uint fetchPixel
   // <QImage::Format_Mono> (...) of qdrawhelper.cpp, in a table fetchPixel <QImage::Format_Mono>):
   // the parser made it a function of its own, fetchPixel_0 - the name is bound to it
   {
      string want = tpl_ast_mangle (cm_source_name (first), args);
      for (int k = 0; k < sc->item_list.size (); k ++)
         if (CmmSimpleDecl * d = convSimpleDecl (sc->item_list.get (k)))
            if (d->template_decl == nullptr && d->body != nullptr && (d->is_function || is_func_decl (d)) &&
                (d->item_name == want || cm_source_name (d) == want))
            {
               CmmSimpleName * fn = new CmmSimpleName;
               fn->kind = simpleName;
               fn->id = d->item_name;
               fn->item_decl = d;
               fn->item_type = d->item_type;
               copy_location (fn, tn);
               tn->left = fn;
               tn->item_decl = d;
               tn->item_type = d->item_type;
               return true;
            }
   }
   for (int k = 0; k < sc->item_list.size (); k ++)
      if (CmmSimpleDecl * d = convSimpleDecl (sc->item_list.get (k)))
         if (cm_source_name (d) == cm_source_name (first) && d->template_decl != nullptr && d->body != nullptr &&
             ! tpl_explicit_inst (d->template_decl) && ! tpl_explicit_spec (d->template_decl))
         {
            Sequence <string> params;
            Sequence <string> defaults;
            tpl_template_params (d->template_decl, params, defaults);
            if (params.size () != args.size ()) continue;
            if (pattern != nullptr) return false;   // overloaded: the type of the target would decide
            pattern = d;
         }
   if (pattern == nullptr) return false;
   if (cmm_lib_file (pattern->src_file) && cmm_lib_main == "") return false;
   CmmSimpleDecl * inst = tpl_function_instance (pattern, args, top);
   if (inst == nullptr) return false;
   CmmSimpleName * fn = new CmmSimpleName;
   fn->kind = simpleName;
   fn->id = inst->item_name;
   fn->item_decl = inst;
   fn->item_type = inst->item_type;
   copy_location (fn, tn);
   tn->left = fn;
   tn->item_decl = inst;
   tn->item_type = inst->item_type;
   return true;
}

/* f <T> as a value in the bodies read after tpl_instantiate_functions - the bodies of the headers
   read on demand and the instances of function templates they asked for (ConstructPtr cptr =
   qMetaTypeConstructHelper <T>; in qRegisterMetaType <QGraphicsItem *> of the body of
   QMetaTypeId <QGraphicsItem *>::qt_metatype_id): only the names, the calls stay as they are */
class TplAstValues : public TreeIfc
{
public:
   CmmCompiler * parser;
   CmmItem * top;
   int changed = 0;
   int in_body = 0;
   CmmBasic * call_left = nullptr;
   void add (string name, CmmBasic * value) override { visit (value); }
   void visit (CmmBasic * b)
   {
      if (b == nullptr) return;
      if (CmmDecl * d = b->toDecl ())
         if (d->template_decl != nullptr) return;
      if (b->kind == templateDecl) return;
      CmmBasic * s_left = call_left;
      if (CmmCallExpr * c = b->toCallExpr ()) call_left = c->left;
      b->subitems (this);
      call_left = s_left;
      if (b->kind == templateName && b != call_left && in_body > 0)
      {
         CmmTemplateName * tn = b->toTemplateName ();
         bool bound = tn->left != nullptr && tn->item_decl != nullptr && tn->item_decl->template_decl == nullptr &&
                      tn->left->item_decl == tn->item_decl;
         if (! bound && parser->tpl_value (tn, top)) changed ++;
      }
      if (CmmSimpleDecl * d = b->toSimpleDecl ())
         if (d->body != nullptr) { in_body ++; visit (d->body); in_body --; }
      if (CmmClass * cls = b->toClass ())
         if (cls->members != nullptr)
            for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
               visit (item);
   }
};

void CmmCompiler::tpl_bind_values (CmmDeclSect * list)
{
   for (int round = 0; round < 5; round ++)
   {
      TplAstValues t;
      t.parser = this;
      for (CmmItem * item = list != nullptr ? list->first : nullptr; item != nullptr; item = item->next)
      {
         t.top = item;
         t.visit (item);
      }
      if (t.changed == 0) break;
      tpl_parse_lazy ();
   }
}

void CmmCompiler::tpl_instantiate_functions (CmmDeclSect * list)
{
   for (int round = 0; round < 20; round ++)
   {
      TplAstCalls t;
      t.parser = this;
      t.changed = 0;
      for (CmmItem * item = list != nullptr ? list->first : nullptr; item != nullptr; item = item->next)
      {
         t.top = item;
         t.visit (item);
      }
      if (t.changed == 0) break;
   }
}

bool CmmCompiler::use_ast_templates ()
{
   if (ast_templates < 0) ast_templates = getenv ("CMM_TEXT_TEMPLATES") == nullptr ? 1 : 0;   // vychozi: sablony v AST
   return ast_templates == 1;
}

/* text deklarace zparsovany za behu tohoto parseru: vnoreny parser, globalni rozsah spolecny
   (jmena oboustranne), deklarace v novem seznamu (vlozi je volajici) */
/* The text of an instance of a template of a library header is read in the global scope; the
   names of the namespaces and classes around the template are found after the global ones
   (allocator <char> in the text of std::basic_string <char>, the typedef _Node_allocator of
   _Rb_tree <...> in its member template _Rb_tree_impl). For the next call of parse_nested. */
void CmmCompiler::nested_scopes_of (CmmDecl * pattern)
{
   nested_extra_scopes.clear ();
   if (cmm_lib_main == "" || pattern == nullptr) return;
   Sequence <CmmScope *> chain;   // (not std::vector: its methods are code of g++ in a build by cmm)
   CmmScope * sc = pattern->item_context;
   while (sc != nullptr && chain.size () < 30)
   {
      CmmScope * up = sc->item_context;
      if (CmmClass * oc = sc->toClass ())
      {
         if (oc->template_decl != nullptr) break;
         chain.add (oc);
         // (an instance of a class template is itself in the global scope: the namespaces of its template)
         if (cmm_lib_inst_name.contains (oc))
         {
            CmmTemplateName * tn = cmm_lib_inst_name.get (oc);
            CmmExpr * left = tn != nullptr ? tn->left : nullptr;
            if (left != nullptr)
               if (CmmCompoundName * cn = left->toCompoundName ()) left = cn->right;
            CmmClass * op = left != nullptr && left->item_decl != nullptr ? left->item_decl->toClass () : nullptr;
            if (op != nullptr && op->item_context != nullptr) up = op->item_context;
         }
      }
      else if (CmmNamespace * ns = sc->toNamespace ()) { if (ns->item_name == "") break; chain.add (ns); }
      else break;
      sc = up;
   }
   for (size_t k = chain.size (); k > 0; k --) nested_extra_scopes.add (chain [k - 1]);
}

CmmDeclSect * CmmCompiler::parse_nested (string text, string file_name, bool lazy)
{
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   cmm_nested_parent = root;   // (the basic types and the global scope of the root, init_types)
   CmmInitCompiler * sub = new CmmInitCompiler;
   cmm_nested_parent = nullptr;
   sub->tpl_root = root;
   // cmm --dcl: the declarations of the text belong to the declaration of the pattern (the caller
   // gave it), or to the one that is being read
   sub->app_unit = nested_app_unit != 0 ? nested_app_unit : (tpl_root != nullptr ? app_unit : cmm_app_cur_unit);
   nested_app_unit = 0;
   sub->lazy_bodies = lazy && getenv ("CMM_EAGER_BODIES") == nullptr;   // CMM_EAGER_BODIES=1: vsechna tela hned
   sub->ast_templates = 1;
   while (sub->display.size () > 0) sub->display.pop ();
   // (an instance of a member template of a class: the names of that class are found after the
   // global ones - struct _Rb_tree_impl : public _Node_allocator, a typedef of _Rb_tree <...>)
   // (this parser reads the text of an instance itself - an instance asked for by that text: the
   // scopes it was given; the class that is being read has no name of a template yet)
   if (nested_extra_scopes.size () > 0)
      for (int k = 0; k < display.size () && display.get (k) != root->global_scope; k ++)
      {
         bool known = false;
         for (int q = 0; q < nested_extra_scopes.size (); q ++) if (nested_extra_scopes.get (q) == display.get (k)) known = true;
         if (! known) sub->display.push (display.get (k));
      }
   for (int k = 0; k < nested_extra_scopes.size (); k ++) sub->display.push (nested_extra_scopes.get (k));
   nested_extra_scopes.clear ();
   sub->display.push (root->global_scope);
   sub->global_scope = root->global_scope;
   sub->openString (text);
   sub->setFileName (file_name);
   sub->nextToken ();
   CmmDeclSect * list = sub->parse_declaration_list ();
   sub->checkEnd ();
   return list;
}

/* instance sablony metody: text clenu zparsovany v rozsahu tridy (vnoreny parser) */
CmmItemSect * CmmCompiler::parse_nested_members (string text, string file_name, CmmClass * cls)
{
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   cmm_nested_parent = root;
   CmmInitCompiler * sub = new CmmInitCompiler;
   cmm_nested_parent = nullptr;
   sub->tpl_root = root;
   sub->app_unit = cls != nullptr && cls->item_unit != 0 ? cls->item_unit : (tpl_root != nullptr ? app_unit : cmm_app_cur_unit);   // cmm --dcl
   sub->ast_templates = 1;
   while (sub->display.size () > 0) sub->display.pop ();
   sub->display.push (root->global_scope);
   sub->display.push (cls);
   sub->global_scope = root->global_scope;
   sub->openString (text);
   sub->setFileName (file_name);
   sub->nextToken ();
   CmmItemSect * list = sub->parse_member_list ();
   sub->checkEnd ();
   return list;
}

/* number of the parameters of a function that are rvalue references (T &&) */
static int tpl_rvalue_params (CmmSimpleDecl * f)
{
   int n = 0;
   if (f == nullptr) return 0;
   for (CmmDeclarator * d = f->declarator; d != nullptr; d = d->inner_declarator)
      if (CmmFunctionDeclarator * fd = d->toFunctionDeclarator ())
         if (fd->parameters != nullptr)
            for (CmmItem * p = fd->parameters->first; p != nullptr; p = p->next)
               if (CmmSimpleDecl * pd = p->toSimpleDecl ())
                  for (CmmDeclarator * q = pd->declarator; q != nullptr; q = q->inner_declarator)
                     if (CmmReferenceDeclarator * r = q->toReferenceDeclarator ())
                        if (r->a_rrvalue) n ++;
   return n;
}

/* the identifier name in a text replaced by value (whole words only) */
static string tpl_replace_ident (string text, string name, string value)
{
   if (name == "") return text;
   string result = "";
   size_t i = 0;
   while (i < text.length ())
   {
      char c = text [i];
      if (isalpha ((unsigned char) c) || c == '_')
      {
         size_t j = i;
         while (j < text.length () && (isalnum ((unsigned char) text [j]) || text [j] == '_')) j ++;
         string word = text.substr (i, j - i);
         result = result + (word == name ? value : word);
         i = j;
      }
      else { result = result + c; i ++; }
   }
   return result;
}

/* Box <int>: instance tridy ze vzoru (template <class T> class Box) - pred prave ctenou
   deklaraci nejvyssi urovne; jmeno sablony pak oznacuje tridu instance */
void CmmCompiler::tpl_instantiate_class (CmmTemplateName * tn)
{
   CmmClass * pattern = convClass (tn->left != nullptr ? tn->left->item_decl : nullptr);
   // the real libstdc++: an alias template, template <typename P, typename T> using
   // __ptr_rebind = T *; - the type it names with the arguments (a typedef made for this use)
   if (pattern == nullptr && cmm_lib_main != "" && cmm_imacros != "" && tn->left != nullptr && tn->left->item_decl != nullptr)
      if (CmmTypedef * alias = tn->left->item_decl->toTypedef ())
         if (alias->template_decl != nullptr && alias->item_type != nullptr && cmm_lib_file (alias->src_file))
         {
            Sequence <string> aparams;
            Sequence <string> adefaults;
            tpl_template_params (alias->template_decl, aparams, adefaults);
            Sequence <string> aargs;
            for (CmmTemplateArg * a = tn->template_args != nullptr ? tn->template_args->first : nullptr; a != nullptr; a = a->next)
            {
               string text = tpl_arg_value (a);
               if (text == "" || tpl_uses_param (text)) return;
               aargs.add (text);
            }
            if (aargs.size () != aparams.size ()) return;
            string target = tpl_ast_arg_text (alias->item_type);
            if (target == "" && alias->type_spec != nullptr)
            {
               // (the type of T * with a parameter T is not known: as it is written)
               target = tpl_ast_arg_text (alias->type_spec);
               if (target == "" && alias->type_spec->toExpr () != nullptr) target = get_simple_name (alias->type_spec->toExpr ());
               for (CmmDeclarator * ad = alias->declarator; ad != nullptr && target != ""; ad = ad->inner_declarator)
                  if (ad->toPointerDeclarator () != nullptr) target = target + " *";
                  else if (ad->toReferenceDeclarator () != nullptr) target = target + " &";
                  else if (ad->toBasicDeclarator () == nullptr) target = "";
            }
            if (target == "") return;
            // (all the parameters at once: an argument can name another parameter)
            string result = "";
            for (size_t i = 0; i < target.length (); )
            {
               char c = target [i];
               if (isalpha ((unsigned char) c) || c == '_')
               {
                  size_t j = i;
                  while (j < target.length () && (isalnum ((unsigned char) target [j]) || target [j] == '_')) j ++;
                  string word = target.substr (i, j - i);
                  for (int k = 0; k < aparams.size (); k ++)
                     if (aparams.get (k) == word) { word = aargs.get (k); break; }
                  result = result + word;
                  i = j;
               }
               else { result = result + c; i ++; }
            }
            static int alias_count = 0;
            CmmDeclSect * dl = nullptr;
            jmp_buf s_jump;
            memcpy (s_jump, error_jump, sizeof (jmp_buf));
            int s_optional_5 = lib_optional_depth;
            bool s_ready = error_jump_ready;
            disable_error_messages ();
            noMessages ++;
            error_jump_ready = true;
            nested_scopes_of (alias);
            if (setjmp (error_jump) == 0)
               dl = parse_nested ("typedef " + result + " __cm_tpl_alias_" + IntToStr (++ alias_count) + ";", recallFileName (alias->src_file), false);
            memcpy (error_jump, s_jump, sizeof (jmp_buf));
            lib_optional_depth = s_optional_5;
            error_jump_ready = s_ready;
            noMessages --;
            enable_error_messages ();
            while (dl != nullptr && dl->first != nullptr)
            {
               CmmItem * di = dl->first;
               di->remove ();
               if (CmmTypedef * td = di->toTypedef ())
               {
                  tn->item_decl = td;
                  tn->item_type = td->item_type;
               }
               else add_global (di);
            }
            return;
         }
   if (pattern == nullptr || pattern->template_decl == nullptr) return;
   // (template <class T> class QList; repeated after the definition: the definition is the pattern)
   if (cmm_lib_main != "" && cmm_lib_file (pattern->src_file) && pattern->members == nullptr)
      if (CmmClass * full = complete_class (pattern))
         // (not a full specialization, template <> class __basic_file <char> of a template that
         // is only declared: that one is the instance for its arguments, found below)
         if (full->members != nullptr && full->template_decl != nullptr &&
             ! (full->template_decl->params == nullptr || full->template_decl->params->first == nullptr))
            pattern = full;
   // templates of library headers are instantiated only with --lib-headers: the instance is a
   // library class with its layout and with the symbols of the instance (QList <int>::append)
   if (cmm_lib_file (pattern->src_file) && cmm_lib_main == "") return;
   if (cmm_lib_file (pattern->src_file) && pattern->item_name == "QFlags") return;   // QFlags <E>: an int
   CmmTemplate * t = pattern->template_decl;
   Sequence <string> params;
   Sequence <string> defaults;
   tpl_template_params (t, params, defaults);
   Sequence <string> args;
   for (CmmTemplateArg * a = tn->template_args != nullptr ? tn->template_args->first : nullptr; a != nullptr; a = a->next)
   {
      string text = tpl_arg_value (a);
      if (text == "" || tpl_uses_param (text)) return;   // Box <T>, Box <T *> uvnitr vzoru
      // --lib-headers: an argument that names a typedef of a class template (the member
      // _Tp_alloc_type of std::vector <T> in __alloc_traits <_Tp_alloc_type>) depends on the
      // parameters of that template too: no instance while the pattern is read
      if (cmm_lib_main != "")
      {
         string cur = "";
         for (int k = 0; k <= (int) text.length (); k ++)
         {
            char c = k < (int) text.length () ? text [k] : ' ';
            if (isalnum ((unsigned char) c) || c == '_') { cur = cur + text.substr (k, 1); continue; }
            if (cur != "" && ! isdigit ((unsigned char) cur [0]))
               if (CmmDecl * cd = lookup (cur))
                  if (CmmTypedef * td = cd->toTypedef ())
                     if (CmmClass * tc = td->item_context != nullptr ? td->item_context->toClass () : nullptr)
                        if (tc->template_decl != nullptr) return;
            cur = "";
         }
      }
      args.add (text);
   }
   // (the default values can be on another declaration of the template:
   // template <class T, int Prealloc = 256> class QVarLengthArray; in qcontainerfwd.h)
   if (cmm_lib_main != "" && args.size () < params.size () && pattern->item_context != nullptr)
   {
      CmmScope * psc = pattern->item_context;
      for (int q = 0; q < psc->item_list.size (); q ++)
         if (CmmClass * other = convClass (psc->item_list.get (q)))
            if (other != pattern && other->item_name == pattern->item_name && other->template_decl != nullptr)
            {
               Sequence <string> oparams;
               Sequence <string> odefaults;
               tpl_template_params (other->template_decl, oparams, odefaults);
               for (int k = 0; k < defaults.size () && k < odefaults.size (); k ++)
                  if (defaults.get (k) == "" && odefaults.get (k) != "")
                  {
                     // (the other declaration can name the parameters in another way)
                     string d = odefaults.get (k);
                     for (int q2 = 0; q2 < k && q2 < oparams.size () && q2 < params.size (); q2 ++)
                        d = tpl_replace_ident (d, oparams.get (q2), params.get (q2));
                     defaults.change (k, d);
                  }
            }
   }
   string from_defaults = "";
   for (int k = args.size (); k < params.size (); k ++)   // implicitni argumenty (Def <>)
   {
      if (defaults.get (k) == "") return;
      // a default value that names the parameters before it (template <class T, class A =
      // std::allocator <T> > class vector): with their arguments
      string d = defaults.get (k);
      if (cmm_lib_main != "")
         for (int q = 0; q < k; q ++) d = tpl_replace_ident (d, params.get (q), args.get (q));
      // __is_pod (T) of the compiler as a default value (template <typename _Key_compare, bool =
      // __is_pod (_Key_compare)> struct _Rb_tree_impl of libstdc++): true or false, by the layout
      if (cmm_lib_main != "" && d.substr (0, 8) == "__is_pod")
      {
         size_t open = d.find ("(");
         size_t close = d.rfind (")");
         string inner = open != string::npos && close != string::npos && close > open ? d.substr (open + 1, close - open - 1) : string ("");
         bool pod = true;
         CmmDeclSect * dl = nullptr;
         static int pod_count = 0;
         jmp_buf s_jump;
         memcpy (s_jump, error_jump, sizeof (jmp_buf));
         int s_optional_6 = lib_optional_depth;
         bool s_ready = error_jump_ready;
         disable_error_messages ();
         noMessages ++;
         error_jump_ready = true;
         nested_scopes_of (pattern);
         if (inner != "" && setjmp (error_jump) == 0)
            dl = parse_nested ("typedef " + inner + " __cm_tpl_pod_" + IntToStr (++ pod_count) + ";", recallFileName (pattern->src_file), false);
         memcpy (error_jump, s_jump, sizeof (jmp_buf));
         lib_optional_depth = s_optional_6;
         error_jump_ready = s_ready;
         noMessages --;
         enable_error_messages ();
         while (dl != nullptr && dl->first != nullptr)
         {
            CmmItem * di = dl->first;
            di->remove ();
            if (CmmTypedef * td = di->toTypedef ())
            {
               if (CmmClass * pc = td->item_type != nullptr && ! is_pointer_type (td->item_type) ? class_of_type (td->item_type) : nullptr)
               {
                  LibLayout * pl = cpp_lib_layout (complete_class (pc));
                  // (trivial and of a standard layout - an empty base is allowed: std::less <int>)
                  Sequence <CmmSimpleDecl *> ctors;
                  cpp_candidates (complete_class (pc), "", true, ctors);
                  pod = pl != nullptr && pl->state == LL_OK && ! pl->nontrivial && ! pl->polymorphic && ctors.size () == 0;
               }
            }
            else add_global (di);
         }
         d = pod ? "true" : "false";
      }
      from_defaults = from_defaults + (from_defaults != "" ? "\t" : "") + d;
      args.add (d);
      // a default value that is a type (std::allocator <int>): its declaration, for the symbols
      // of the instance (cpp-lib.cc m_template_name)
      bool number = d != "";
      for (int q = 0; q < (int) d.length (); q ++) if (d [q] < '0' || d [q] > '9') number = false;
      if (d == "true" || d == "false") number = true;
      if (cmm_lib_main != "" && cmm_lib_file (pattern->src_file) && ! number && ! cmm_lib_default_types.contains (d))
      {
         static int default_count = 0;
         cmm_lib_default_types.store (d, nullptr);
         jmp_buf s_jump;
         memcpy (s_jump, error_jump, sizeof (jmp_buf));
         int s_optional_7 = lib_optional_depth;
         bool s_ready = error_jump_ready;
         disable_error_messages ();
         noMessages ++;
         error_jump_ready = true;
         nested_scopes_of (pattern);
         if (setjmp (error_jump) == 0)
         {
            CmmDeclSect * dl = parse_nested ("typedef " + d + " __cm_tpl_default_" + IntToStr (++ default_count) + ";",
                                             recallFileName (pattern->src_file), false);
            // (an instance made for the type is in the list before the typedef)
            while (dl != nullptr && dl->first != nullptr)
            {
               CmmItem * di = dl->first;
               di->remove ();
               if (CmmTypedef * td = di->toTypedef ()) cmm_lib_default_types.store (d, td);
               else add_global (di);   // (the instance is a class of the program as any other)
            }
         }
         memcpy (error_jump, s_jump, sizeof (jmp_buf));
         lib_optional_depth = s_optional_7;
         error_jump_ready = s_ready;
         noMessages --;
         enable_error_messages ();
      }
   }
   if (args.size () != params.size ()) return;
   string alias = tpl_instantiate_class_args (pattern, args);
   if (alias == "") return;
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   CmmClass * inst = root->tpl_inst.contains (alias) ? root->tpl_inst.get (alias) : convClass (lookup (alias));
   // an instance that is being made (QList <QWidget *> has QSet <QWidget *> toSet (), and that
   // instance has QList <QWidget *> toList ()): its class is declared already. (The type of
   // toList () stayed the template; with QList declared again after its definition.)
   if (inst == nullptr && cmm_lib_main != "" && root->tpl_inst.contains (alias)) inst = convClass (lookup (alias));
   if (inst != nullptr)
   {
      tn->item_decl = inst;
      tn->item_type = inst;
      // instance of a template of a library header: its symbols have the name with the arguments
      if (cmm_lib_file (pattern->src_file) && ! cmm_lib_inst_name.contains (inst))
      {
         cmm_lib_inst_name.store (inst, tn);
         if (from_defaults != "") cmm_lib_inst_defaults.store (inst, from_defaults);
      }
      // (a full specialization declared and then defined: two classes, one instance)
      if (cmm_lib_file (pattern->src_file))
         if (CmmClass * full = complete_class (inst))
            if (full != inst && ! cmm_lib_inst_name.contains (full))
            {
               cmm_lib_inst_name.store (full, tn);
               if (from_defaults != "") cmm_lib_inst_defaults.store (full, from_defaults);
            }
   }
}

/* instance tridy ze vzoru a uplnych argumentu (i implicitnich) - jmeno instance (Box_int);
   vnejsi sablona bez definice => "" (trida pluginu, viz nize) */
string CmmCompiler::tpl_instantiate_class_args (CmmClass * pattern, Sequence <string> & args)
{
   CmmTemplate * t = pattern->template_decl;
   Sequence <string> params;
   Sequence <string> defaults;
   tpl_template_params (t, params, defaults);
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   // vnejsi sablona bez definice (template <class T0> class QList; z qt-wrap.t): instanci dodava
   // plugin gcc pod jmenem QList_QObject_p (gcc-plugin.cc sanitize, jako TplExpander::ext_reference)
   if (complete_class (pattern) == nullptr || complete_class (pattern)->members == nullptr)
   {
      // library header: template <class T1, class T2> struct QPair; typedef QPair <int, int> TimerInfo;
      // (the template is defined later) - the instance is declared as a class without members
      // under its name (QPair_int_int); the definition of the template completes it
      // (tpl_complete_forward). Without it the type was the template itself, and
      // QList <TimerInfo> and QList <QPair <int, int> > were two classes.
      if (cmm_lib_main != "" && cmm_lib_file (pattern->src_file) && args.size () == params.size ())
      {
         string falias = tpl_ast_mangle (pattern->item_name, args);
         if (! root->tpl_inst.contains (falias))
         {
            string fjoined = "";
            for (int k = 0; k < args.size (); k ++) fjoined = fjoined + (k > 0 ? "\t" : "") + args.get (k);
            CmmDeclSect * flist = parse_nested ("struct " + falias + ";", recallFileName (pattern->src_file), true);
            CmmClass * fcls = nullptr;
            while (flist != nullptr && flist->first != nullptr)
            {
               CmmItem * item = flist->first;
               item->remove ();
               if (CmmClass * c = item->toClass ())
                  if (c->item_name == falias) fcls = c;
               add_global (item);
            }
            if (fcls == nullptr) return "";
            root->tpl_inst.store (falias, fcls);
            root->tpl_inst_args.store (falias, fjoined);
            root->tpl_inst_pattern.store (falias, pattern->item_name);
            root->tpl_fwd.store (falias, fcls);
            root->tpl_fwd_names.add (falias);
         }
         return falias;
      }
      string text = pattern->item_name + "<";
      for (int k = 0; k < args.size (); k ++) text = text + (k > 0 ? "," : "") + args.get (k);
      text = text + ">";
      string r = "";
      for (int k = 0; k < (int) text.length (); k ++)
      {
         char ch = text [k];
         if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == '_') r = r + text.substr (k, 1);
         else if (ch == ' ') continue;
         else if (ch == '*') r = r + "_p";
         else if (ch == '&') r = r + "_r";
         else r = r + "_";
      }
      while (r.length () > 0 && r [r.length () - 1] == '_') r = r.substr (0, r.length () - 1);
      CmmClass * ext = convClass (lookup (r));
      return ext != nullptr ? ext->item_name : string ("");
   }
   string alias = tpl_ast_mangle (pattern->item_name, args);
   // --lib-headers: a full specialization of the template of a header for these arguments is
   // the instance (QListSpecialMethods <QString> with join, the base of QList <QString>)
   if (cmm_lib_main != "" && cmm_lib_file (pattern->src_file) && ! root->tpl_inst.contains (alias))
   {
      string skey = pattern->item_name + "<";
      for (int k = 0; k < args.size (); k ++)
      {
         string a = args.get (k);
         string compact = "";
         for (int q = 0; q < (int) a.length (); q ++)
            if (a [q] != ' ') compact = compact + a.substr (q, 1);
         skey = skey + (k > 0 ? "," : "") + compact;
      }
      skey = skey + ">";
      if (root->lib_full_specs.contains (skey))
      {
         CmmClass * spec = root->lib_full_specs.get (skey);
         if (spec != nullptr)
         {
            string joined = "";
            for (int k = 0; k < args.size (); k ++) joined = joined + (k > 0 ? "\t" : "") + args.get (k);
            spec->template_decl = nullptr;   // a class, not a pattern
            // (asked for while its own definition is read - List <Text> * self (); in template <>
            // struct Special <Text>, the base of List <Text> - or after only its declaration:
            // the end of the template declaration does not make it a pattern again)
            root->lib_spec_used.store (spec, true);
            if (spec->full_class != nullptr)
            {
               spec->full_class->template_decl = nullptr;
               root->lib_spec_used.store (spec->full_class, true);
               if (cmm_lib_file (spec->full_class->src_file) && ! cmm_lib_inst_classes.contains (spec->full_class))
                  cmm_lib_inst_classes.add (spec->full_class);
            }
            root->tpl_inst.store (alias, spec);
            root->tpl_inst_names.add (alias);
            root->tpl_inst_args.store (alias, joined);
            root->tpl_inst_pattern.store (alias, pattern->item_name);
            if (root->global_scope != nullptr) root->global_scope->item_dict.store (alias, spec);
            // (the generator makes the code of its inline methods as of the other instances:
            // static int qt_metatype_id () of template <> struct QMetaTypeId2 <QColor>)
            if (cmm_lib_file (spec->src_file) && ! cmm_lib_inst_classes.contains (spec)) cmm_lib_inst_classes.add (spec);
            return alias;
         }
      }
   }
   CmmClass * forward = nullptr;   // the instance was declared before the definition of the template
   if (root->tpl_fwd.contains (alias) && root->tpl_fwd.get (alias) != nullptr)
   {
      forward = root->tpl_fwd.get (alias);
      root->tpl_fwd.store (alias, nullptr);
   }
   if (! root->tpl_inst.contains (alias) || forward != nullptr)
   {
      root->tpl_inst.store (alias, nullptr);   // rozpracovana (odkaz na sebe)
      root->tpl_inst_names.add (alias);
      string joined = "";
      for (int k = 0; k < args.size (); k ++) joined = joined + (k > 0 ? "\t" : "") + args.get (k);
      root->tpl_inst_args.store (alias, joined);
      root->tpl_inst_pattern.store (alias, pattern->item_name);
      Sequence <string> bound;
      CmmClass * partial = tpl_choose_partial (pattern, args, bound);   // castecna specializace (bod 7.21)
      string text = "";
      if (partial != nullptr)
      {
         Sequence <string> pparams;
         Sequence <string> pdefaults;
         tpl_template_params (partial->template_decl, pparams, pdefaults);
         CmmTemplateParamSect * save = partial->template_params;
         partial->template_params = nullptr;   // bez <T *> za jmenem
         text = tpl_instance_text (partial, pattern->item_name, alias, pparams, bound);
         partial->template_params = save;
         root->tpl_inst_partial.store (alias, partial);
         string joined_b = "";
         for (int k = 0; k < bound.size (); k ++) joined_b = joined_b + (k > 0 ? "\t" : "") + bound.get (k);
         root->tpl_inst_partial_args.store (alias, joined_b);
      }
      else
         text = tpl_instance_text (pattern, pattern->item_name, alias, params, args);
      if (getenv ("CMM_TPL_AST_OUT") != nullptr) fprintf (stderr, "---- %s\n%s\n", alias.c_str (), text.c_str ());
      root->tpl_hash_add (alias, text);   // .ti: kontrola ODR
      nested_scopes_of (pattern);
      nested_app_unit = (partial != nullptr ? partial : pattern)->item_unit;   // cmm --dcl
      if (cmm_app_track && partial != nullptr && pattern->item_unit != 0) cmm_app_hit (pattern->item_unit);
      CmmDeclSect * list = parse_nested (text, recallFileName ((partial != nullptr ? partial : pattern)->src_file), true);   // tela metod na pozadani
      CmmClass * inst = nullptr;
      while (list != nullptr && list->first != nullptr)
      {
         CmmItem * item = list->first;
         item->remove ();
         if (CmmClass * c = item->toClass ())
            if (c->item_name == alias) inst = c;
         add_global (item);
      }
      root->tpl_inst.store (alias, inst);
      if (inst != nullptr && cmm_lib_main != "" && cmm_lib_file (pattern->src_file)) cmm_lib_inst_classes.add (inst);
      if (forward != nullptr && inst != nullptr && forward != inst)
      {
         forward->full_class = inst;
         if (cmm_lib_inst_name.contains (forward) && ! cmm_lib_inst_name.contains (inst))
            cmm_lib_inst_name.store (inst, cmm_lib_inst_name.get (forward));
         if (cmm_lib_inst_defaults.contains (forward) && ! cmm_lib_inst_defaults.contains (inst))
            cmm_lib_inst_defaults.store (inst, cmm_lib_inst_defaults.get (forward));
      }
      cm_mark_instance (inst);   // --weak-instances
      if (partial != nullptr)   // metody castecne specializace mimo tridu (bod 7.26)
         for (int k = 0; k < root->tpl_partial_member_defs.size (); k ++)
            if (root->tpl_partial_member_of.get (root->tpl_partial_member_defs.get (k)) == partial)
               tpl_partial_member_instance (root->tpl_partial_member_defs.get (k), alias);
      if (partial == nullptr)   // metody vzoru mimo tridu (uz prectene) - ne pro castecnou specializaci
      {
         for (int k = 0; k < root->tpl_member_defs.size (); k ++)
            if (tpl_member_class (root->tpl_member_defs.get (k)) == pattern)
               tpl_member_instance (root->tpl_member_defs.get (k), alias);
         for (int k = 0; k < root->tpl_member_tpl_defs.size (); k ++)   // sablony metod mimo tridu (bod 7.23)
         {
            CmmTemplate * outer = root->tpl_member_tpl_defs.get (k);
            CmmSimpleDecl * def = outer->inner_declaration->toTemplate ()->inner_declaration->toSimpleDecl ();
            if (tpl_member_class (def) == pattern) tpl_member_tpl_instance (outer, alias);
         }
      }
   }
   return alias;
}

/* the template pattern has its definition now: the instances that were used while it was only
   declared (tpl_fwd) get their members */
void CmmCompiler::tpl_complete_forward (CmmClass * pattern)
{
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   if (pattern == nullptr || pattern->template_decl == nullptr || pattern->members == nullptr) return;
   Sequence <string> names;
   for (int k = 0; k < root->tpl_fwd_names.size (); k ++)
   {
      string alias = root->tpl_fwd_names.get (k);
      if (root->tpl_fwd.get (alias) != nullptr && root->tpl_inst_pattern.get (alias) == pattern->item_name)
         names.add (alias);
   }
   for (int k = 0; k < names.size (); k ++)
   {
      string rec = root->tpl_inst_args.get (names.get (k));
      Sequence <string> args;
      string one = "";
      for (int i = 0; i < (int) rec.length (); i ++)
      {
         if (rec [i] == '\t') { args.add (one); one = ""; }
         else one = one + rec.substr (i, 1);
      }
      args.add (one);
      tpl_instantiate_class_args (pattern, args);
   }
}

void CmmCompiler::on_cont_name (CmmCompoundName * qual_name)
{
   CmmDecl * left_decl = qual_name->left->item_decl;
   CmmName * right = qual_name->right;


   // cecko: typedef B super;  super::f () - jmeno typu za typedef
   if (left_decl != nullptr)
      if (CmmTypedef * td = left_decl->toTypedef ())
         if (td->item_type != nullptr && td->item_type->toClass () != nullptr)
            left_decl = complete_class (td->item_type->toClass ());

   // search name in scope of name before ::
   if (left_decl != nullptr)
   {
      if (CmmScope * left_scope = left_decl->toScope ())
      {
         if (right->kind == simpleName)
         {
            CmmSimpleName * right_name = right->toSimpleName();
            CmmDecl * decl = searchScope (left_scope, right_name->id);
            qual_name->item_decl = decl;
            if (isTypeObject (decl))
            {
               qual_name->type_flag = true;
            }
            right->item_decl = decl;
            markUsage (right, right->item_decl);
         }
      }
      
      // constructor

      if (left_decl->kind == classDecl)
      {
         if (right->kind == simpleName)
         {
            CmmSimpleName * right_name = right->toSimpleName();
            if (right_name->id == left_decl->item_name)
            {
               qual_name->type_flag = true;
               qual_name->constructor_flag = true;
               qual_name->item_decl = left_decl;
               // info ("compound constructor_flag : " + left_decl->item_name);
            }
         }
      }
      
      // destructor

      if (left_decl->kind == classDecl)
      {
         if (right->kind == destructorName)
         {
            CmmDestructorName * right_name = right->toDestructorName ();
            if (right_name->inner_name->id == left_decl->item_name)
            {
               qual_name->type_flag = true;
               qual_name->destructor_flag = true;
               qual_name->item_decl = left_decl;
               // info ("compound destructor_flag : " + left_decl->item_name);
            }
         }
      }
   }
}

void CmmCompiler::on_start_member_item (CmmDeclSect * param)
{
   // begin of member item - constructor is allowed here

   // cecko: kod klicoveho slova je v tokenu (tokenSym je znak) - explicit A (W * p) je konstruktor
   if (isIdentToken () || isSymbol (KEYWORD_virtual) || isSymbol (KEYWORD_explicit) || isSymbol (KEYWORD_inline) ||
       isSymbol (KEYWORD_constexpr))
   {
      remember_constructor = true;
   }
   if (isSymbol (BIT_NOT)) // cecko: isSeparator ('~') - tokenSym je kod symbolu, ne znak
   {
      remember_tilda = true;
      // info ("remember_tilda");
   }
}

/*************************** POSTFIX EXPRESSION **************************/

void CmmCompiler::mark_lvalue (CmmExpr * expr)
{
    expr->is_lvalue = true; // l-value
    if (CmmAccessExpr * field_expr = expr->toAccessExpr())
       field_expr->field_name->is_lvalue = true;
}

void CmmCompiler::inc_dec_value (CmmExpr * result, CmmExpr * expr, bool pre, bool inc)
{
      Variant * param = expr->item_value;
      if (param != nullptr)
      {
          if (param->kind == longVariant)
          {
              Variant * answer;
              
              if (! pre) // post increment / post decrement
                 answer = Variant::of_long (param->v_long);
           
              if (inc)
                  answer->v_long ++;
              else
                  answer->v_long --;
           
              if (pre) // pre increment / pre decrement
                 answer = Variant::of_long (param->v_long);
              
              result->item_value = answer;
          }
      }
}

void CmmCompiler::on_post_inc_expr (CmmPostIncExpr * expr)
{
   copy_location (expr, expr->left);
   expr->item_type = expr->left->item_type;
   mark_lvalue (expr->left);
   inc_dec_value (expr, expr->left, false, true);
}

void CmmCompiler::on_post_dec_expr (CmmPostDecExpr * expr)
{
   copy_location (expr, expr->left);
   expr->item_type = expr->left->item_type;
   mark_lvalue (expr->left);
   inc_dec_value (expr, expr->left, false, false);
}

void CmmCompiler::on_int_value (CmmIntValue * expr)
{
   expr->item_type = intType;
   infer_expr_type (expr);   // u, l, hodnota
   string text = expr->value;
   #if 0
   if (text->startswith ('0'))
   {
      if (text->startswith ("0x"))
      {
         expr->item_value = int (text[2:], 16);
      }
      else if (text->startswith ("0b"))
      {
         expr->item_value = int (text[2:], 2);
      }
      else if (text->startswith ("0o"))
      {
         expr->item_value = int (text[2:], 8);
      }
      else if (text->startswith ("0q"))
      {
         expr->item_value = int (text[2:], 8);
      }
      else if (len (text) > 1)
      {
         expr->item_value = int (text[1:], 8);
      }
      else
      {
         expr->item_value = 0;
      }
   }
   else
   {
      expr->item_value = int (text);
   }
   #endif
}

void CmmCompiler::on_real_value (CmmRealValue * expr)
{
   expr->item_type = doubleType;
   #if 0
   expr->item_value = Variant::of_double (expr->value);
   #endif
}

void CmmCompiler::on_char_value (CmmCharValue * expr)
{
   expr->item_type = charType;
   #if 0
   expr->item_value = expr->value;
   #endif
}

void CmmCompiler::on_string_value (CmmStringValue * expr)
{
   expr->item_type = stringType;
   string text = expr->value;
   #if 0
   for (CmmStringCont * item : expr->items)
   {
      text = text + item->value;
   }
   #endif
   expr->item_value = Variant::of_string (text);
}

/* cecko: typy vyrazu this, a [i], * p, & x (pro c2c - pristup k polozkam, volani metod) */

/* cecko: int a = 1, b = 2; - pokracujici deklarace dostane typ prvni
   a zapise se do rozsahu (drive jen globalne pres on_added_declaration, bez on_simple_item) */
void CmmCompiler::on_open_simple_declaration (CmmSimpleDecl * item)
{
   last_simple_decl = item;
}

void CmmCompiler::on_continue_declaration (CmmSimpleDecl * item)
{
   if (last_simple_decl != nullptr)
   {
      item->type_spec = last_simple_decl->type_spec;
      item->continue_item = true;
      on_simple_item (item);
   }
}

CmmClass * CmmCompiler::enclosing_class ()
{
   for (int i = display.size () - 1; i >= 0; i--)
      if (CmmClass * cls = display.get (i)->toClass ())
         return cls;
   return nullptr;
}

void CmmCompiler::on_this_expr (CmmThisExpr * expr)
{
   CmmClass * cls = enclosing_class ();
   if (cls != nullptr)
   {
      CmmPointerDeclarator * type = new CmmPointerDeclarator;
      type->type_from = cls;
      expr->item_type = type;
   }
}

/* cecko: typ pretypovani (T *) x - left je (T *) (CmmSubexprExpr: param T, ptr * a &);
   bez nej ((T *) x)->f () nenavaze f (parser pro cast_expr akci nevola) */
static CmmType * cast_type (CmmCompiler * compiler, CmmCastExpr * cast)
{
   CmmSubexprExpr * sub = cast->left == nullptr ? nullptr : cast->left->toSubexprExpr ();
   if (sub == nullptr || sub->param == nullptr) return nullptr;
   CmmType * t = compiler->type_from_expr (sub->param);
   if (t == nullptr) return nullptr;
   if (sub->ptr != nullptr)
      for (CmmPtrSpecifier * p = sub->ptr->first; p != nullptr; p = p->next)
      {
         if (p->ref_sprc)
         {
            CmmReferenceDeclarator * r = new CmmReferenceDeclarator;
            r->type_from = t;
            t = r;
         }
         else
         {
            CmmPointerDeclarator * q = new CmmPointerDeclarator;
            q->type_from = t;
            t = q;
         }
      }
   return t;
}

void CmmCompiler::on_subexpr_expr (CmmSubexprExpr * expr)
{
   if (CmmCastExpr * cast = expr->param->toCastExpr ())
      if (cast->item_type == nullptr)
         cast->item_type = cast_type (this, cast);
   expr->item_type = expr->param->item_type;
   expr->type_flag = expr->param->type_flag;
   infer_expr_type (expr);
}

void CmmCompiler::on_index_expr (CmmIndexExpr * expr)
{
   copy_location (expr, expr->left);
   CmmType * type = strip_reference (expr->left->item_type);
   if (type != nullptr && (type->kind == arrayDeclarator || type->kind == pointerDeclarator))
      expr->item_type = type->toDeclarator ()->type_from;
}

void CmmCompiler::on_call_expr (CmmCallExpr * expr)
{
   copy_location (expr, expr->left);
   
   CmmType * type = expr->left->item_type;
   if (type != nullptr)
      if (CmmFunctionDeclarator * func_type = type->toFunctionDeclarator ())
          expr->item_type = func_type->type_from;

      
   
   #if 0
   expr->left->call_func = true;
   #endif
   custom_call (expr);
}

void CmmCompiler::on_modern_cast_expr (CmmModernCastExpr * expr)
{
   infer_expr_type (expr);
   sema_conv_node (expr);   // static_cast <int> (a) s operator int ()
   // using_modern_cast = true;
}

void CmmCompiler::on_typeid_expr (CmmTypeidExpr * expr)
{
}

/*************************** UNARY EXPRESSION ****************************/

void CmmCompiler::on_inc_expr (CmmIncExpr * expr)
{
   mark_lvalue (expr->param);
   inc_dec_value (expr, expr->param, true, true);
   infer_expr_type (expr);
}

void CmmCompiler::on_dec_expr (CmmDecExpr * expr)
{
   mark_lvalue (expr->param);
   inc_dec_value (expr, expr->param, true, false);
   infer_expr_type (expr);
}

void CmmCompiler::on_deref_expr (CmmDerefExpr * expr)
{
   CmmType * type = strip_reference (expr->param->item_type);
   if (type != nullptr && (type->kind == arrayDeclarator || type->kind == pointerDeclarator))
      expr->item_type = type->toDeclarator ()->type_from;
   infer_expr_type (expr);
}

void CmmCompiler::on_addr_expr (CmmAddrExpr * expr)
{
   CmmType * type = strip_reference (expr->param->item_type);
   if (type != nullptr)
   {
      CmmPointerDeclarator * ptr = new CmmPointerDeclarator;
      ptr->type_from = type;
      expr->item_type = ptr;
   }
}

void CmmCompiler::on_plus_expr (CmmPlusExpr * expr)
{
   infer_expr_type (expr);
}

void CmmCompiler::on_minus_expr (CmmMinusExpr * expr)
{
   infer_expr_type (expr);
}

void CmmCompiler::on_log_not_expr (CmmLogNotExpr * expr)
{
   infer_expr_type (expr);
}

void CmmCompiler::on_sizeof_expr (CmmSizeofExpr * expr)
{
}

void CmmCompiler::on_allocation_expr (CmmNewExpr * expr)
{
   if (! in_template_pattern ()) parser_conversion_node (expr, current_function ());   // new T ("a") (bod 7.5)
}

void CmmCompiler::on_deallocation_expr (CmmDeleteExpr * expr)
{
}

void CmmCompiler::on_throw_expr (CmmThrowExpr * expr)
{
}

#if 0
void CmmCompiler::on_cast_formula (CmmCastExpr * expr)
{
}
#endif

/*************************** BINARY EXPRESSION  **************************/

void CmmCompiler::lib_member_param_types (CmmSimpleDecl * f, CmmClass * cls)
{
   CmmItemSect * plist = params_of (f);
   if (plist == nullptr || cls == nullptr) return;
   for (CmmItem * p = plist->first; p != nullptr; p = p->next)
   {
      CmmSimpleDecl * pd = p->toSimpleDecl ();
      if (pd == nullptr || pd->type_spec == nullptr) continue;
      CmmItem * ts = pd->type_spec;
      for (int guard = 0; ts != nullptr && guard < 10; guard ++)
      {
         if (CmmConstSpecifier * cs = ts->toConstSpecifier ()) ts = cs->type_spec;
         else if (CmmDeclSpec * ds = ts->toDeclSpec ()) ts = ds->type_spec;
         else break;
      }
      CmmSimpleName * sn = ts != nullptr && ts->toExpr () != nullptr ? ts->toExpr ()->toSimpleName () : nullptr;
      if (sn == nullptr || sn->item_decl != nullptr) continue;
      CmmDecl * found = nullptr;
      CmmClass * c = complete_class (cls);
      for (int depth = 0; c != nullptr && c->members != nullptr && found == nullptr && depth < 20; depth ++)
      {
         for (CmmItem * item = c->members->first; item != nullptr && found == nullptr; item = item->next)
            if (CmmDecl * d = item->toDecl ())
               if (d->item_name == sn->id && (d->toTypedef () != nullptr || d->toClass () != nullptr || d->toEnum () != nullptr))
                  found = d;
         c = complete_class (base_class (c));
      }
      if (found == nullptr) continue;
      sn->item_decl = found;
      sn->type_flag = true;
      sn->item_type = type_from_decl (found);
      pd->item_type = declared_type (pd->type_spec, pd->declarator);
   }
}

/* --lib-headers: s << x, s >> x with an instance of a class template on the right (stream <<
   list): the operator can be a function template of a header (template <typename T> QDataStream &
   operator<< (QDataStream &, const QList <T> &)) - its instance is made here, the generator then
   finds it among the operators as any other function */
void CmmCompiler::lib_operator_template (CmmBinaryExpr * b)
{
   if (cmm_lib_main == "" || b == nullptr || b->left == nullptr || b->right == nullptr) return;
   if (b->kind != shlExpr && b->kind != shrExpr) return;
   if (in_template_pattern ()) return;
   CmmType * rt = b->right->item_type;
   CmmType * lt = b->left->item_type;
   if (rt == nullptr || lt == nullptr || is_pointer_type (rt) || is_pointer_type (lt)) return;
   CmmClass * rc = complete_class (class_of_type (rt));
   CmmClass * lc = complete_class (class_of_type (lt));
   if (rc == nullptr || lc == nullptr || ! cmm_lib_inst_name.contains (rc)) return;
   string op = b->kind == shlExpr ? "<<" : ">>";
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   CmmScope * sc = root->global_scope;
   if (sc == nullptr) return;
   // a call with the two operands, for the deduction of the template arguments
   CmmCallExpr * call = new CmmCallExpr;
   call->kind = callExpr;
   call->param_list = new CmmItemSect;
   CmmSubexprExpr * pl = new CmmSubexprExpr;
   pl->kind = subexprExpr;
   pl->param = b->left;
   pl->item_type = b->left->item_type;
   CmmSubexprExpr * pr = new CmmSubexprExpr;
   pr->kind = subexprExpr;
   pr->param = b->right;
   pr->item_type = b->right->item_type;
   call->param_list->add (pl);
   call->param_list->add (pr);
   call->src_file = b->src_file;
   call->src_line = b->src_line;
   call->src_col = b->src_col;
   CmmSimpleDecl * pattern = nullptr;
   Sequence <string> args;
   int best = -1;
   for (int k = 0; k < sc->item_list.size (); k ++)
      if (CmmSimpleDecl * d = convSimpleDecl (sc->item_list.get (k)))
         if (d->template_decl != nullptr && d->body != nullptr && d->item_name == "" && cpp_decl_op (d) == op)
         {
            // the second parameter must be an instance of the same template (QVector <T> & v)
            CmmItemSect * fparams = nullptr;
            for (CmmDeclarator * dd = d->declarator; dd != nullptr && fparams == nullptr; dd = dd->inner_declarator)
               if (CmmFunctionDeclarator * fd = dd->toFunctionDeclarator ()) fparams = fd->parameters;
            CmmSimpleDecl * p2 = fparams != nullptr && fparams->first != nullptr && fparams->first->next != nullptr ?
                                 fparams->first->next->toSimpleDecl () : nullptr;
            if (p2 == nullptr) continue;
            CmmItem * ps = p2->type_spec;
            for (int guard = 0; ps != nullptr && guard < 10; guard ++)
            {
               if (CmmConstSpecifier * cs = ps->toConstSpecifier ()) ps = cs->type_spec;
               else if (CmmDeclSpec * ds = ps->toDeclSpec ()) ps = ds->type_spec;
               else break;
            }
            CmmTemplateName * ptn = ps != nullptr && ps->toExpr () != nullptr ? ps->toExpr ()->toTemplateName () : nullptr;
            if (ptn == nullptr || ptn->left == nullptr) continue;
            if (! root->tpl_inst_pattern.contains (rc->item_name) ||
                root->tpl_inst_pattern.get (rc->item_name) != get_simple_name (ptn->left)) continue;
            Sequence <string> cargs;
            if (! tpl_deduce (d, nullptr, call, cargs)) continue;
            int cm = tpl_class_match (d, call);
            if (cm < 0) continue;
            int spec = 100 * tpl_specificity (d) + 10 * cm;
            if (spec > best) { best = spec; pattern = d; args = cargs; }
         }
   if (pattern == nullptr) return;
   CmmSimpleDecl * inst = tpl_function_instance (pattern, args, nullptr);
   // (made after the operators of the program were collected - for a body read on demand, in >>
   // list of operator>> (QDataStream &, QStringList &): a candidate for the generator)
   // (the operator of the expression can have been chosen before the instance was there - the
   // operator for QStringList itself, by the conversion to the base: it is chosen again)
   if (inst != nullptr && inst != pattern && inst->template_decl == nullptr && inst->body != nullptr)
   {
      if (! cpp_operators.contains (inst)) cpp_operators.add (inst);
      b->cpp_state = 0;
   }
}

/* --lib-headers: a == b, a < b, a + b with an object of a class of a header that has no such
   operator as a member or as a function - the operators of std::basic_string are function
   templates of the header, inline: no library has their code. The class has methods that do
   the same and are in the library:
      a == b   =>   a.compare (b) == 0     (also !=, <, >, <=, >=)
      a + b    =>   T (a).append (b)       (a copy of a, a temporary object; a can be a text) */
/* the class, or one of its bases, is an instance of the class template with this name for char
   (basic_ostream_char_...) */
static bool lib_stream_class (CmmClass * cls, string prefix, int depth)
{
   cls = complete_class (cls);
   if (cls == nullptr || depth > 12) return false;
   if (cls->item_name.substr (0, prefix.length ()) == prefix) return true;
   if (cls->base_list != nullptr)
      for (CmmBaseItem * b = cls->base_list->first; b != nullptr; b = b->next)
         if (b->from_cls != nullptr && b->from_cls->item_decl != nullptr)
            if (CmmClass * bc = b->from_cls->item_decl->toClass ())
               if (bc != cls && lib_stream_class (bc, prefix, depth + 1)) return true;
   return false;
}

/* a call of a function of C declared in bits/cmm-streams.h (an instance of a function template of
   libstdc++ that is in libstdc++.so, under the name of its symbol); nullptr = not declared */
CmmExpr * CmmCompiler::lib_stream_function (string symbol, CmmExpr * a1, CmmExpr * a2, CmmBasic * where, CmmSimpleDecl * func)
{
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   CmmSimpleDecl * fd = root->global_scope != nullptr ? convSimpleDecl (searchScope (root->global_scope, symbol)) : nullptr;
   if (fd == nullptr) fd = convSimpleDecl (lookup (symbol));
   if (fd == nullptr) return nullptr;
   CmmSimpleName * fn = new CmmSimpleName;
   fn->kind = simpleName;
   fn->id = symbol;
   fn->item_decl = fd;
   fn->item_type = fd->item_type;
   CmmCallExpr * call = new CmmCallExpr;
   call->kind = callExpr;
   call->left = fn;
   call->param_list = new CmmItemSect;
   call->param_list->add (a1);
   if (a2 != nullptr) call->param_list->add (a2);
   copy_location (fn, where);
   copy_location (call, where);
   call->item_type = decl_result_type (fd);
   parser_cpp_node (call, func, enclosing_class ());
   if (call->item_type == nullptr) call->item_type = decl_result_type (fd);
   return call;
}

/* the real libstdc++: stream << "text", << 'c', << string, << std::endl, stream >> string. These
   operators are function templates of the headers - not members of the stream (a member would
   be chosen for them: operator << (const void *) for a text, operator << (int) for a character) */
CmmExpr * CmmCompiler::lib_stream_operator (CmmBinaryExpr * b, CmmSimpleDecl * func)
{
   CmmType * lt = b->left->item_type;
   CmmClass * lc = lt != nullptr && ! is_pointer_type (lt) ? complete_class (class_of_type (lt)) : nullptr;
   if (lc == nullptr || ! cmm_lib_file (lc->src_file)) return b;
   CmmExpr * right = b->right;
   CmmType * rt = right->item_type;
   CmmClass * rc = rt != nullptr && ! is_pointer_type (rt) ? complete_class (class_of_type (rt)) : nullptr;
   bool r_string = rc != nullptr && rc->item_name.substr (0, 18) == "basic_string_char_";
   string symbol = "";
   bool one = false;
   if (b->kind == shlExpr && lib_stream_class (lc, "basic_ostream_char_", 0))
   {
      // the name of a manipulator: endl, std::endl, flush
      string rname = "";
      if (right->kind == simpleName) rname = get_simple_name (right);
      else if (CmmCompoundName * cn = right->toCompoundName ())
         if (cn->right != nullptr && cn->right->kind == simpleName && get_simple_name (cn->left) == "std") rname = get_simple_name (cn->right);
      CmmType * st = rt;
      while (st != nullptr && st->toReferenceDeclarator () != nullptr) st = st->toReferenceDeclarator ()->type_from;
      bool r_text = right->kind == stringValue ||
                    (st != nullptr && (is_pointer_type (st) || is_array_type (st)) && tpl_ast_arg_text (st) == "char *") ||
                    (st != nullptr && is_pointer_type (st) && tpl_ast_arg_text (st) == "const char *");
      bool r_char = right->kind == charValue || (st != nullptr && ! is_pointer_type (st) && ! is_array_type (st) && tpl_ast_arg_text (st) == "char");
      if (rname == "endl" && (right->item_decl == nullptr || right->item_decl->toSimpleDecl () == nullptr || ! is_field (right->item_decl)))
         { symbol = "_ZSt4endlIcSt11char_traitsIcEERSt13basic_ostreamIT_T0_ES6_"; one = true; }
      else if (rname == "flush" && right->item_type == nullptr)
         { symbol = "_ZSt5flushIcSt11char_traitsIcEERSt13basic_ostreamIT_T0_ES6_"; one = true; }
      else if (r_string) symbol = "_ZStlsIcSt11char_traitsIcESaIcEERSt13basic_ostreamIT_T0_ES7_RKNSt7__cxx1112basic_stringIS4_S5_T1_EE";
      else if (r_text) symbol = "_ZStlsISt11char_traitsIcEERSt13basic_ostreamIcT_ES5_PKc";
      else if (r_char) symbol = "_ZStlsISt11char_traitsIcEERSt13basic_ostreamIcT_ES5_c";
   }
   else if (b->kind == shrExpr && lib_stream_class (lc, "basic_istream_char_", 0) && r_string)
      symbol = "_ZStrsIcSt11char_traitsIcESaIcEERSt13basic_istreamIT_T0_ES7_RNSt7__cxx1112basic_stringIS4_S5_T1_EE";
   if (symbol == "") return b;
   CmmExpr * call = lib_stream_function (symbol, b->left, one ? nullptr : right, b, func);
   return call != nullptr ? call : b;
}

/* the class of an operand of a + b, a == b that is an object of a class of a library header:
   by its type; T (x) with the name of a class or of its typedef (string ("text"): the call has no
   type yet); (x); c ? x : y with an object in one of the branches (the other one can be a text) */
static CmmClass * lib_operand_class (CmmExpr * e, int depth)
{
   if (e == nullptr || depth > 8) return nullptr;
   CmmType * t = e->item_type;
   if (t != nullptr && ! is_pointer_type (t))
      if (CmmClass * tc = complete_class (class_of_type (t))) return tc;
   if (t != nullptr && e->kind != condExpr && e->toSubexprExpr () == nullptr) return nullptr;
   if (CmmSubexprExpr * se = e->toSubexprExpr ()) return lib_operand_class (se->param, depth + 1);
   if (e->kind == condExpr)
      if (CmmAssignmentExpr * ce = e->toAssignmentExpr ())
      {
         CmmClass * mc = lib_operand_class (ce->middle, depth + 1);
         return mc != nullptr ? mc : lib_operand_class (ce->right, depth + 1);
      }
   if (CmmCallExpr * call = e->toCallExpr ())
      if (call->left != nullptr)
      {
         CmmDecl * d = call->left->item_decl;
         if (d == nullptr)
            if (CmmCompoundName * cn = call->left->toCompoundName ())
               if (cn->right != nullptr) d = cn->right->item_decl;
         if (d == nullptr) return nullptr;
         if (CmmClass * c = d->toClass ()) return complete_class (c);
         if (CmmTypedef * td = d->toTypedef ())
            if (td->item_type != nullptr && ! is_pointer_type (td->item_type)) return complete_class (class_of_type (td->item_type));
      }
   return nullptr;
}

/* c ? x : y with an object of a class of a library header in one branch and a text in the other
   (c ? "" : "_" + IntToStr (i), c ? string ("K") : ""): the text becomes T (text), the expression
   has the class as its type. Done here, before the frames of the functions are counted. */
void CmmCompiler::lib_cond_object (CmmExpr * e, CmmSimpleDecl * func)
{
   if (cmm_lib_main == "" || e == nullptr || e->kind != condExpr || in_template_pattern ()) return;
   CmmAssignmentExpr * ce = e->toAssignmentExpr ();
   if (ce == nullptr || ce->middle == nullptr || ce->right == nullptr) return;
   CmmClass * mc = lib_operand_class (ce->middle, 0);
   CmmClass * rc = lib_operand_class (ce->right, 0);
   CmmClass * cls = mc != nullptr ? mc : rc;
   if (cls == nullptr || ! cmm_lib_file (cls->src_file) || ! is_cpp_class (cls) || cls->members == nullptr) return;
   if (mc != nullptr && rc != nullptr)
   {
      if (mc == rc) e->item_type = cls;
      return;
   }
   CmmExpr * text = mc == nullptr ? ce->middle : ce->right;
   CmmExpr * inner = text;
   while (inner != nullptr && inner->toSubexprExpr () != nullptr) inner = inner->toSubexprExpr ()->param;
   if (inner == nullptr) return;
   CmmType * tt = inner->item_type;
   if (inner->kind != stringValue && ! (tt != nullptr && (is_pointer_type (tt) || is_array_type (tt))))
   {
      // a number for a class that has a constructor for it and no conversion to a number (const
      // QFixed maximumHeight = pd ? pd->contentsHeight : -1; of qtextdocumentlayout.cpp: the
      // number was taken for the address of an object)
      if (tt == nullptr || class_of_type (tt) != nullptr || cpp_classes.size () == 0) return;
      CppArg na = cpp_arg (inner);
      if (na.kind == A_OBJ || na.kind == A_PTR || na.kind == A_STR) return;
      if (cpp_conversion (cls, na) == nullptr || cpp_truth_operator (cls) != nullptr) return;
   }
   CmmSimpleName * cn = new CmmSimpleName;
   cn->kind = simpleName;
   cn->id = cls->item_name;
   cn->item_decl = cls;
   cn->item_type = cls;
   cn->type_flag = true;
   CmmCallExpr * ctor = new CmmCallExpr;
   ctor->kind = callExpr;
   ctor->left = cn;
   ctor->param_list = new CmmItemSect;
   ctor->param_list->add (text);
   ctor->item_type = cls;
   copy_location (cn, text);
   copy_location (ctor, text);
   parser_cpp_node (ctor, func, enclosing_class ());
   ctor->item_type = cls;
   if (mc == nullptr) ce->middle = ctor; else ce->right = ctor;
   e->item_type = cls;
}

/* a == b, a < b with two objects of one instance of a class template of a header that has no
   such operator: an operator template of the scope of the headers - template <class T1, class T2>
   bool operator< (const QPair <T1, T2> & p1, const QPair <T1, T2> & p2) of qpair.h (key1 < key2 in
   qMapLessThanKey <QPair <int, int> >, QVector <QPair <qreal, QColor> >::operator==). The
   instance of the operator is made (tpl_call) and found as an operator that is not a member. */
CmmExpr * CmmCompiler::lib_template_operator (CmmExpr * e, CmmSimpleDecl * func)
{
   CmmBinaryExpr * b = e != nullptr ? e->toBinaryExpr () : nullptr;
   if (cmm_lib_main == "" || b == nullptr || b->left == nullptr || b->right == nullptr || in_template_pattern ()) return e;
   string op = b->kind == eqExpr ? "==" : b->kind == neExpr ? "!=" : b->kind == ltExpr ? "<" : b->kind == gtExpr ? ">" :
               b->kind == leExpr ? "<=" : b->kind == geExpr ? ">=" : "";
   if (op == "" || ! use_ast_templates ()) return e;
   CmmClass * lc = lib_operand_class (b->left, 0);
   CmmClass * rc = lib_operand_class (b->right, 0);
   if (lc == nullptr || lc != rc || ! cmm_lib_file (lc->src_file) || ! is_cpp_class (lc) || ! cmm_lib_inst_name.contains (lc)) return e;
   bool member = false;
   CmmClass * save = cpp_current_class;
   cpp_current_class = enclosing_class ();
   CmmSimpleDecl * have = cpp_resolve_op_common (b, member);
   cpp_current_class = save;
   if (have != nullptr) return e;   // the class has the operator, or a function that is not a template
   // (a class with a conversion operator - QPointer <T>: operator T * () - is compared by its
   // values as before; the body of its operator template is p1.operator-> () == p2.operator-> ())
   if (lc->members != nullptr)
      for (CmmItem * item = lc->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * m = item->toSimpleDecl ())
            if (m->is_function && m->item_name.substr (0, 14) == "operator_conv_") return e;
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   CmmSimpleDecl * pattern = nullptr;
   if (CmmScope * sc = root->global_scope)
      for (int k = 0; k < sc->item_list.size () && pattern == nullptr; k ++)
         if (CmmSimpleDecl * d = convSimpleDecl (sc->item_list.get (k)))
            if (d->template_decl != nullptr && d->body != nullptr && (d->is_function || is_func_decl (d)) &&
                ! tpl_explicit_spec (d->template_decl) && cpp_decl_op (d) == op)
            {
               // (two parameters of the class template of the operands: const QPair <T1, T2> &)
               CmmItemSect * ps = params_of (d);
               int n = 0;
               bool fits = true;
               for (CmmItem * pi = ps != nullptr ? ps->first : nullptr; pi != nullptr; pi = pi->next)
                  if (CmmSimpleDecl * pd = pi->toSimpleDecl ())
                  {
                     n ++;
                     CmmItem * ts = pd->type_spec;
                     if (ts != nullptr && ts->toConstSpecifier () != nullptr) ts = ts->toConstSpecifier ()->type_spec;
                     CmmTemplateName * ptn = ts != nullptr && ts->toExpr () != nullptr ? ts->toExpr ()->toTemplateName () : nullptr;
                     CmmTemplateName * itn = cmm_lib_inst_name.get (lc);
                     if (ptn == nullptr || ptn->left == nullptr || itn == nullptr || itn->left == nullptr ||
                         get_simple_name (ptn->left) != get_simple_name (itn->left))
                        fits = false;
                  }
               if (fits && n == 2) pattern = d;
            }
   if (pattern == nullptr) return e;
   CmmSimpleName * fn = new CmmSimpleName;
   fn->kind = simpleName;
   fn->id = pattern->item_name;
   fn->item_decl = pattern;
   fn->item_type = pattern->item_type;
   copy_location (fn, b);
   CmmCallExpr * call = new CmmCallExpr;
   call->kind = callExpr;
   call->left = fn;
   call->param_list = new CmmItemSect;
   CmmExpr * l = b->left;
   CmmExpr * r = b->right;
   call->param_list->add (l);
   call->param_list->add (r);
   copy_location (call, b);
   // (compiled only when its code is called: the body that names it need not be used - a == b of
   // QPair <int, QCss::StyleRule> in a method of a container, StyleRule has no operator ==)
   int ostart = lib_optional_begin ();
   CmmSimpleDecl * s_only = tpl_only_pattern;
   tpl_only_pattern = pattern;
   tpl_call (call, nullptr);
   tpl_only_pattern = s_only;
   lib_optional_end (ostart);
   CmmSimpleDecl * inst = convSimpleDecl (call->left->item_decl);
   // the expression stays as it was: the instance is a function operator== of the unit now, found
   // as the other operators that are not members (cpp_operators) - the operators have no name
   // that a call could tell them apart by
   l->remove ();
   r->remove ();
   b->left = l;
   b->right = r;
   if (inst != nullptr && inst != pattern && inst->template_decl == nullptr)
   {
      if (! cpp_operators.contains (inst)) cpp_operators.add (inst);
      b->cpp_state = 0;   // (asked again: the instance is there)
   }
   return e;
}

CmmExpr * CmmCompiler::lib_member_operator (CmmExpr * e, CmmSimpleDecl * func)
{
   CmmBinaryExpr * b = e != nullptr ? e->toBinaryExpr () : nullptr;
   if (cmm_lib_main == "" || b == nullptr || b->left == nullptr || b->right == nullptr || in_template_pattern ()) return e;
   CmmKind kind = b->kind;
   if (cmm_imacros != "" && (kind == shlExpr || kind == shrExpr)) return lib_stream_operator (b, func);
   bool compare = kind == eqExpr || kind == neExpr || kind == ltExpr || kind == gtExpr || kind == leExpr || kind == geExpr;
   if (! compare && kind != addExpr) return e;
   CmmType * lt = b->left->item_type;
   CmmType * rt = b->right->item_type;
   CmmClass * lc = lib_operand_class (b->left, 0);
   CmmClass * rc = lib_operand_class (b->right, 0);
   CmmClass * cls = lc != nullptr ? lc : rc;
   if (cls == nullptr || ! cmm_lib_file (cls->src_file) || ! is_cpp_class (cls) || cls->members == nullptr) return e;
   if (compare && lc == nullptr) return e;   // ("text" == s: not here)
   string method = compare ? "compare" : "append";
   CmmDecl * md = searchScope (cls, method);
   if (md == nullptr || convSimpleDecl (md) == nullptr) return e;
   bool member = false;
   CmmClass * save = cpp_current_class;
   cpp_current_class = enclosing_class ();
   CmmSimpleDecl * op = cpp_resolve_op_common (b, member);
   cpp_current_class = save;
   if (op != nullptr) return e;   // the class has the operator

   CmmExpr * object = b->left;
   if (! compare)
   {
      // T (a): a temporary copy of the left operand
      CmmSimpleName * cn = new CmmSimpleName;
      cn->kind = simpleName;
      cn->id = cls->item_name;
      cn->item_decl = cls;
      cn->item_type = cls;
      cn->type_flag = true;
      CmmCallExpr * ctor = new CmmCallExpr;
      ctor->kind = callExpr;
      ctor->left = cn;
      ctor->param_list = new CmmItemSect;
      // ('c' + s: T (1, c) - a text of one character)
      if (lc == nullptr && lt != nullptr && ! is_pointer_type (lt) && ! is_array_type (lt) && c_type_size (lt) == 1)
      {
         CmmIntValue * one = new CmmIntValue;
         one->kind = intValue;
         one->value = "1";
         copy_location (one, b);
         infer_expr_type (one);
         ctor->param_list->add (one);
      }
      ctor->param_list->add (b->left);
      ctor->item_type = cls;
      copy_location (cn, b);
      copy_location (ctor, b);
      parser_cpp_node (ctor, func, enclosing_class ());
      ctor->item_type = cls;
      object = ctor;
   }
   CmmSimpleName * fn = new CmmSimpleName;
   fn->kind = simpleName;
   fn->id = method;
   fn->item_decl = md;
   CmmFieldExpr * acc = new CmmFieldExpr;
   acc->kind = fieldExpr;
   acc->left = object;
   acc->field_name = fn;
   acc->item_decl = md;
   CmmCallExpr * call = new CmmCallExpr;
   call->kind = callExpr;
   call->left = acc;
   call->param_list = new CmmItemSect;
   // (s + 'c': append (1, c) - there is no append (char))
   if (! compare && rc == nullptr && rt != nullptr && ! is_pointer_type (rt) && ! is_array_type (rt) && c_type_size (rt) == 1)
   {
      CmmIntValue * one = new CmmIntValue;
      one->kind = intValue;
      one->value = "1";
      copy_location (one, b);
      infer_expr_type (one);
      call->param_list->add (one);
   }
   call->param_list->add (b->right);
   copy_location (fn, b);
   copy_location (acc, b);
   copy_location (call, b);
   parser_cpp_node (call, func, enclosing_class ());
   if (! compare)
   {
      if (call->item_type == nullptr) call->item_type = cls;
      return call;
   }
   CmmIntValue * zero = new CmmIntValue;
   zero->kind = intValue;
   zero->value = "0";
   copy_location (zero, b);
   infer_expr_type (zero);
   b->left = call;
   b->right = zero;
   return b;
}

void CmmCompiler::on_binary_expr (CmmExpr * e)
{
   CmmBinaryExpr * expr = e->toBinaryExpr ();
   if (expr != nullptr)
   {
      copy_location (expr, expr->left);
      lib_operator_template (expr);
      CmmKind kind = expr->kind;
      // cecko: hook se vola za kazdou urovni priority znovu - typ z on_new_expr (infer_expr_type)
      // se nesmi prepsat hrubym typem nize
      CmmType * known = expr->item_type;
      
      if (kind == commaExpr)
         expr->left->not_propagated = true;

      bool arit = (kind == mulExpr || kind == divExpr || kind == modExpr ||
                   kind == addExpr || kind == subExpr ||
                   kind == shlExpr || kind == shrExpr ||
                   kind == bitAndExpr || kind == bitOrExpr || kind == bitXorExpr);
      
      bool assign = (kind == assignExpr ||
                     kind == addAssignExpr || kind == subAssignExpr ||
                     kind == mulAssignExpr || kind == divAssignExpr || kind == modAssignExpr ||
                     kind == shlAssignExpr || kind == shrAssignExpr ||
                     kind == andAssignExpr || kind == orAssignExpr || kind == xorAssignExpr );
      
      if (arit || assign)
      {
         // result type

         int a = get_type_number (expr->left);
         int b = get_type_number (expr->right);
         int inx = a;
         if (b > inx)
         {
            inx = b;
         }
         // expr->type_number = inx;
         
         if (inx == doubleInx)
         {
            expr->item_type = doubleType;
         }
         if (inx == floatInx)
         {
            expr->item_type = floatType;
         }
         if (inx == unsignedLongInx)
         {
            expr->item_type = unsignedLongType;
         }
         if (inx == longInx)
         {
            expr->item_type = longType;
         }
         if (inx == unsignedIntInx)
         {
            expr->item_type = unsignedIntType;
         }
         if (inx == intInx)
         {
            expr->item_type = intType;
         }
         
         if (kind == addExpr)
            if (inx == stringInx) // cecko: char * + n je aritmetika ukazatelu (ne std::string)
            {
                expr->item_type = stringType;
                expr->allocated_text = true;
            }
         
         if (arit)
         {
            custom_binary (expr, inx);
         }
         
         if (assign)
         {
            mark_lvalue (expr->left);
            custom_assign (expr);
         }
      }
      else if (kind == ltExpr || kind == leExpr ||
               kind == gtExpr || kind == geExpr ||
               kind == eqExpr || kind == neExpr ||
               kind == logAndExpr || kind ==  logOrExpr)
      {
         expr->item_type = boolType;
         custom_relation (expr);
      }
      if (known != nullptr) expr->item_type = known;
   }
}

/* novy uzel vyrazu (binarni, ?:, pretypovani, postfix) - jednou, po on_binary_expr; e je reference
   na promennou parseru (pozdeji nahrada uzlu, bod 7 planu) */
/* Placement new and the explicit call of a destructor as the two primitives of the compiler
   (docs/refactoring.md R11): "construct the object at an address" and "destroy the object at an
   address". The parser makes them calls of two reserved members that every generator knows:
      new (p) T (args)   =>  ((T *) p)->__cm_construct (args)   the value is the address
      p->~T ()           =>  p->__cm_destroy ()                 (also x.~T ())
   (The text of an instance of a template has them as written; dump.cc rewrites only the forms
   with a scalar type, p->~int () and new (p) int (x).) */
static CmmSimpleName * reserved_member (string id, CmmBasic * where)
{
   CmmSimpleName * n = new CmmSimpleName;
   n->id = id;
   n->src_file = where->src_file;
   n->src_line = where->src_line;
   n->src_col = where->src_col;
   return n;
}

static void at_place (CmmBasic * b, CmmBasic * where)
{
   b->src_file = where->src_file;
   b->src_line = where->src_line;
   b->src_col = where->src_col;
}

/* (T *) value for the type of new T (the pointer specifiers of the type and one more) */
static CmmCastExpr * new_type_cast (CmmNewExpr * n, CmmExpr * value)
{
   CmmExpr * tspec = n->type1->type_spec != nullptr ? n->type1->type_spec->toExpr () : nullptr;
   if (tspec == nullptr) return nullptr;
   CmmSubexprExpr * ts = new CmmSubexprExpr;
   ts->param = tspec;
   ts->ptr = n->type1->ptr != nullptr ? n->type1->ptr : new CmmPtrSpecifierSect;
   CmmPtrSpecifier * star = new CmmPtrSpecifier;
   star->cv_spec = new CmmCvSpecifier;
   ts->ptr->add (star);
   CmmType * type = spec_type (n->type1->type_spec);
   if (type != nullptr)
      for (CmmPtrSpecifier * s = ts->ptr->first; s != nullptr; s = s->next)
      {
         CmmPointerDeclarator * q = new CmmPointerDeclarator;
         q->type_from = type;
         type = q;
      }
   CmmCastExpr * c = new CmmCastExpr;
   c->left = ts;
   c->right = value;
   c->item_type = type;
   at_place (ts, n);
   at_place (c, n);
   return c;
}

/* ~T as the name of a member, also when the argument of an instance is a qualified name or a
   template: ~SPriv::Span (~SPriv, then ::Span), ~QList <int> */
static bool destructor_field (CmmName * n)
{
   while (n != nullptr)
   {
      if (n->kind == destructorName) return true;
      if (CmmCompoundName * c = n->toCompoundName ()) n = c->left;
      else if (CmmTemplateName * t = n->toTemplateName ()) n = t->left;
      else return false;
   }
   return false;
}

static CmmExpr * lower_placement (CmmExpr * e)
{
   if (CmmNewExpr * n = e->toNewExpr ())
   {
      if (n->place == nullptr || n->type1 == nullptr || n->type1->first != nullptr) return e;   // (new (p) T [n]: no)
      CmmCastExpr * c = new_type_cast (n, n->place);
      if (c == nullptr) return e;
      CmmType * type = c->item_type;
      CmmPtrFieldExpr * f = new CmmPtrFieldExpr;
      f->left = c;
      f->field_name = reserved_member ("__cm_construct", n);
      CmmCallExpr * call = new CmmCallExpr;
      call->left = f;
      call->param_list = n->init_list != nullptr ? n->init_list : new CmmItemSect;
      call->item_type = type;
      at_place (f, n);
      at_place (call, n);
      return call;
   }
   if (CmmCallExpr * call = e->toCallExpr ())
      if (call->left != nullptr)
         if (CmmAccessExpr * a = call->left->toAccessExpr ())
            if (destructor_field (a->field_name))
            {
               // (the name ~QString was looked up: QString is a class whose constructors would be
               // taken for the member called - the primitive has no declaration)
               a->field_name = reserved_member ("__cm_destroy", a->field_name);
               a->item_decl = nullptr;
               call->item_decl = nullptr;
            }
   return e;
}

/* new T [n] and delete [] p of a class of C-- (or of the source) with a constructor or a
   destructor: calls of the templates of lib/cmm-containers.h (docs/refactoring.md R11)
      new T [n]    =>  cm_new_objects ((T *) 0, n, cookie)   cookie: T has a destructor
      delete [] p  =>  cm_delete_objects (p)                 (only with a destructor)
   The instance is made with the other calls of function templates (TplAstCalls). */
static CmmExpr * template_call (CmmDecl * pattern, string name, CmmBasic * where)
{
   CmmSimpleName * fn = reserved_member (name, where);
   fn->item_decl = pattern;
   fn->item_type = pattern->item_type;
   CmmCallExpr * call = new CmmCallExpr;
   call->left = fn;
   call->param_list = new CmmItemSect;
   at_place (call, where);
   return call;
}

CmmExpr * CmmCompiler::lower_new_array (CmmExpr * e)
{
   if (CmmNewExpr * n = e->toNewExpr ())
   {
      if (n->place != nullptr || n->type1 == nullptr || n->type1->first == nullptr || n->type1->first->next != nullptr) return e;
      if (n->type1->ptr != nullptr && n->type1->ptr->first != nullptr) return e;   // (new T * [n]: pointers)
      CmmClass * cls = complete_class (class_of_type (spec_type (n->type1->type_spec)));
      // (a class of a header of a library too, in a source compiled with --lib-headers: new
      //  QStyleOptionGraphicsItem [numItems] of QGraphicsView::paintEvent was memory filled with
      //  zeros, no constructor ran and delete [] destroyed nothing)
      if (cls == nullptr || (is_cpp_class (cls) && cmm_lib_main == "") || ! (needs_ctor (cls) || needs_dtor (cls))) return e;
      CmmDecl * pattern = lookup ("cm_new_objects");
      if (pattern == nullptr || pattern->template_decl == nullptr) return e;
      CmmIntValue * zero = new CmmIntValue;
      zero->value = "0";
      zero->item_type = int_literal_type ("0");
      at_place (zero, n);
      CmmCastExpr * c = new_type_cast (n, zero);
      if (c == nullptr) return e;
      CmmIntValue * cookie = new CmmIntValue;
      cookie->value = needs_dtor (cls) ? "1" : "0";
      cookie->item_type = int_literal_type ("0");
      at_place (cookie, n);
      CmmExpr * call = template_call (pattern, "cm_new_objects", n);
      call->toCallExpr ()->param_list->add (c);
      call->toCallExpr ()->param_list->add (n->type1->first->value);
      call->toCallExpr ()->param_list->add (cookie);
      return call;
   }
   if (CmmDeleteExpr * d = e->toDeleteExpr ())
   {
      if (! d->a_array || d->param == nullptr) return e;
      CmmClass * cls = complete_class (class_of_ptr (d->param->item_type));
      if (cls == nullptr || (is_cpp_class (cls) && cmm_lib_main == "") || ! needs_dtor (cls)) return e;
      CmmDecl * pattern = lookup ("cm_delete_objects");
      if (pattern == nullptr || pattern->template_decl == nullptr) return e;
      CmmExpr * call = template_call (pattern, "cm_delete_objects", d);
      call->toCallExpr ()->param_list->add (d->param);
      return call;
   }
   return e;
}

/* pointers to data members (docs/refactoring.md R11): the pointer is the offset of the member
      & S::m      =>  & ((S *) 0)->m                  (a non-static field m)
      x .* pm     =>  * cm_member_at (& x, pm)        (lib/cmm-containers.h)
      p ->* pm    =>  * cm_member_at (p, pm)
   (a pointer to a method, (o .* pmf) (args), stays: its type is a pointer to a function) */
CmmExpr * CmmCompiler::lower_member_pointer (CmmExpr * e)
{
   if (CmmAddrExpr * a = e->toAddrExpr ())
   {
      CmmCompoundName * cn = a->param != nullptr ? a->param->toCompoundName () : nullptr;
      if (cn == nullptr || cn->left == nullptr) return e;
      CmmDecl * d = cn->item_decl;
      if (d == nullptr && cn->right != nullptr) d = cn->right->item_decl;
      CmmSimpleDecl * f = d != nullptr ? d->toSimpleDecl () : nullptr;
      if (f == nullptr || f->is_function || ! is_field (f) || is_static_field (f)) return e;
      CmmClass * cls = convClass (cn->left->item_decl);
      if (cls == nullptr) return e;
      // ((S *) 0)
      CmmSubexprExpr * ts = new CmmSubexprExpr;
      ts->param = cn->left;
      ts->ptr = new CmmPtrSpecifierSect;
      CmmPtrSpecifier * star = new CmmPtrSpecifier;
      star->cv_spec = new CmmCvSpecifier;
      ts->ptr->add (star);
      CmmIntValue * zero = new CmmIntValue;
      zero->value = "0";
      zero->item_type = int_literal_type ("0");
      CmmPointerDeclarator * cp = new CmmPointerDeclarator;
      cp->type_from = cls;
      CmmCastExpr * c = new CmmCastExpr;
      c->left = ts;
      c->right = zero;
      c->item_type = cp;
      CmmSubexprExpr * par = new CmmSubexprExpr;   // (the cast in parentheses: ((S *) 0)->m)
      par->param = c;
      par->ptr = new CmmPtrSpecifierSect;
      par->item_type = cp;
      CmmSimpleName * fn = reserved_member (f->item_name, cn);
      fn->item_decl = f;
      fn->item_type = f->item_type;
      CmmPtrFieldExpr * pf = new CmmPtrFieldExpr;
      pf->left = par;
      pf->field_name = fn;
      pf->item_decl = f;
      pf->item_type = f->item_type;
      a->param = pf;
      CmmPointerDeclarator * rt = new CmmPointerDeclarator;
      rt->type_from = f->item_type;
      a->item_type = rt;
      at_place (ts, cn); at_place (zero, cn); at_place (c, cn); at_place (par, cn); at_place (pf, cn);
      return e;
   }
   if (e->kind == dotMemberExpr || e->kind == arrowMemberExpr)
   {
      CmmBinaryExpr * b = e->toBinaryExpr ();
      CmmType * rt = b != nullptr && b->right != nullptr ? strip_type (b->right->item_type) : nullptr;
      CmmPointerDeclarator * pd = rt != nullptr ? rt->toPointerDeclarator () : nullptr;
      if (pd == nullptr || pd->type_from == nullptr || strip_type (pd->type_from)->toFunctionDeclarator () != nullptr) return e;
      CmmDecl * pattern = lookup ("cm_member_at");
      if (pattern == nullptr || pattern->template_decl == nullptr) return e;
      CmmExpr * obj = b->left;
      if (e->kind == dotMemberExpr)
      {
         CmmAddrExpr * ao = new CmmAddrExpr;
         ao->param = b->left;
         CmmPointerDeclarator * ot = new CmmPointerDeclarator;
         ot->type_from = strip_reference (b->left->item_type);   // (v.at (r) .* pm: const LS &)
         ao->item_type = ot;
         at_place (ao, b);
         obj = ao;
      }
      CmmExpr * call = template_call (pattern, "cm_member_at", b);
      call->toCallExpr ()->param_list->add (obj);
      call->toCallExpr ()->param_list->add (b->right);
      call->item_type = pd;
      CmmDerefExpr * de = new CmmDerefExpr;
      de->param = call;
      de->item_type = pd->type_from;
      at_place (de, b);
      return de;
   }
   return e;
}

void CmmCompiler::on_new_expr (CmmExpr * & e)
{
   if (e != nullptr && ! in_template_pattern ())
      e = lower_placement (e);   // new (p) T (args), p->~T ()
   if (e != nullptr && ! in_template_pattern ())
      e = lower_new_array (e);   // new T [n], delete [] p
   if (e != nullptr && ! in_template_pattern ())
      e = lower_member_pointer (e);   // & S::m, x .* pm, p ->* pm
   // Qt 5: connect with the object of a lambda expression
   if (e != nullptr && ! in_template_pattern ())
      if (CmmCallExpr * qc = e->toCallExpr ())
         lambda_qt_connect (qc);
   infer_expr_type (e);
   if (! in_template_pattern ())
   {
      CmmSimpleDecl * func = current_function ();
      // --lib-headers: ::f (x) is a call of the global f (the overloads are chosen as for f (x));
      // the inner name alone can be bound to a member of the same name
      if (CmmCallExpr * call = e->toCallExpr ())
         if (cmm_lib_main != "" && call->left != nullptr)
            if (CmmGlobalName * gn = call->left->toGlobalName ())
               if (gn->inner_name != nullptr && gn->inner_name->toSimpleName () != nullptr && gn->item_decl != nullptr &&
                   convSimpleDecl (gn->item_decl) != nullptr)
               {
                  gn->inner_name->item_decl = gn->item_decl;
                  gn->inner_name->item_type = gn->item_type != nullptr ? gn->item_type : gn->item_decl->item_type;
                  gn->inner_name->item_owner = nullptr;
                  call->left = gn->inner_name;
               }
      // the real libstdc++: std::getline (stream, line) - the instance of the function template
      // that is in libstdc++.so (bits/cmm-streams.h)
      if (cmm_lib_main != "" && cmm_imacros != "")
         if (CmmCallExpr * gc = e->toCallExpr ())
            if (gc->left != nullptr && gc->param_list != nullptr && gc->param_list->first != nullptr &&
                gc->param_list->first->next != nullptr && gc->param_list->first->next->next == nullptr)
            {
               string gname = "";
               if (gc->left->kind == simpleName) gname = get_simple_name (gc->left);
               else if (CmmCompoundName * gcn = gc->left->toCompoundName ())
                  if (gcn->right != nullptr && gcn->right->kind == simpleName && get_simple_name (gcn->left) == "std") gname = get_simple_name (gcn->right);
               CmmExpr * g1 = gc->param_list->first->toExpr ();
               CmmExpr * g2 = gc->param_list->first->next->toExpr ();
               if (gname == "getline" && g1 != nullptr && g2 != nullptr && g1->item_type != nullptr && g2->item_type != nullptr &&
                   ! is_pointer_type (g1->item_type) && ! is_pointer_type (g2->item_type))
               {
                  CmmClass * c1 = complete_class (class_of_type (g1->item_type));
                  CmmClass * c2 = complete_class (class_of_type (g2->item_type));
                  if (c1 != nullptr && c2 != nullptr && lib_stream_class (c1, "basic_istream_char_", 0) &&
                      c2->item_name.substr (0, 18) == "basic_string_char_")
                  {
                     string gsym = "_ZSt7getlineIcSt11char_traitsIcESaIcEERSt13basic_istreamIT_T0_ES7_RNSt7__cxx1112basic_stringIS4_S5_T1_EE";
                     CmmCompiler * groot = tpl_root != nullptr ? tpl_root : this;
                     if (groot->global_scope != nullptr && convSimpleDecl (searchScope (groot->global_scope, gsym)) != nullptr)
                     {
                        g1->remove ();   // (out of the list of the old call)
                        g2->remove ();
                        if (CmmExpr * sc = lib_stream_function (gsym, g1, g2, e, func)) e = sc;
                     }
                  }
               }
            }
      // volani funkcni sablony: instance hned (typy argumentu zname), typ volani pro nadrazeny vyraz
      if (CmmCallExpr * call = e->toCallExpr ())
         if (use_ast_templates ())
         {
            // --lib-headers: a call in a declaration of a header outside of any function
            bool optional = cmm_lib_main != "" && func_depth == 0 && (lib_decl_depth > 0 || class_stack.size () > 0);   // (also in the text of an instance of a class template)
            // (the real libstdc++: also a call in a body kept in a header - std::equal (...) in the
            // friend operator == of _Rb_tree: its instance is compiled only when it is called)
            if (cmm_lib_main != "" && cmm_imacros != "" && func_depth > 0 && cmm_lib_file (getTokenFileInx ())) optional = true;
            int ostart = optional ? lib_optional_begin () : 0;
            tpl_call (call, nullptr);
            if (optional) lib_optional_end (ostart);
         }
      e = parser_operator_expr (e, func);   // a + b => a.operator_add (b), int (x) => (int) x
      parser_overload_expr (e, func);       // vyber pretizene varianty (bod 7.4)
      if (CmmCallExpr * call = e->toCallExpr ())
         sema_call_args (call);
      // a < b of QPair <A, B>: the instance of the operator template (also in a function of a
      // header: key1 < key2 of qMapLessThanKey <QPair <int, int> > made for a method of QMap)
      if (! cmm_tolerant) e = lib_template_operator (e, func);
      if (! in_cpp_extern ())
      {
         lib_cond_object (e, func);             // c ? "" : s + t of std::string => c ? string ("") : s + t
         e = lib_member_operator (e, func);     // a == b of std::string => a.compare (b) == 0
         parser_cpp_node (e, func, enclosing_class ());   // importovane tridy C++: funkce, operator (bod 7.13)
         parser_conv_operator_node (e, func);   // int k = a + 1 s operator int () (bod 7.7)
         infer_expr_type (e);                   // typ po prevodu operandu
         // --lib-headers: an object as the value of an expression in a function (a result, a
         // temporary): its class is constructed and destroyed without a name (lib_lazy_run)
         // (new T; and delete p; name the class only by a pointer: its constructor and destructor)
         CmmType * wanted_type = e->item_type;
         bool by_pointer = e->toNewExpr () != nullptr;
         if (CmmDeleteExpr * de = e->toDeleteExpr ())
            if (de->param != nullptr) { wanted_type = de->param->item_type; by_pointer = true; }
         CmmClass * new_class = nullptr;   // (the expression new T has no type yet: the class it names)
         if (CmmNewExpr * ne = e->toNewExpr ())
            if (cmm_lib_main != "" && func != nullptr && ne->type1 != nullptr && ne->type1->type_spec != nullptr &&
                (ne->type1->ptr == nullptr || ne->type1->ptr->first == nullptr))
               new_class = class_of_type (spec_type (ne->type1->type_spec));
         // (T <A> (...) as a temporary - Q_ARG (bool, on) is QArgument <bool> ("bool", on): the call
         // has no type yet, its name is bound to the instance of the class)
         if (CmmCallExpr * tc = e->toCallExpr ())
            if (cmm_lib_main != "" && func != nullptr && new_class == nullptr && tc->left != nullptr && tc->left->item_decl != nullptr)
               if (CmmClass * cc = tc->left->item_decl->toClass ())
                  new_class = cc;
         if (new_class != nullptr && ! lib_wanted_class_set.contains (new_class))
         {
            lib_wanted_class_set.store (new_class, true);
            lib_wanted_classes.add (new_class);
         }
         if (cmm_lib_main != "" && func != nullptr && wanted_type != nullptr)
            if (CmmClass * vc = by_pointer ? class_of_ptr (wanted_type) : class_of_type (wanted_type))
               if (! lib_wanted_class_set.contains (vc))
               {
                  lib_wanted_class_set.store (vc, true);
                  lib_wanted_classes.add (vc);
               }
         parser_check_node (e, func);           // kontrola operatoru a typu po parsovani (bod 7.8)
      }
      else if (cmm_lib_main != "" && cmm_imacros != "" && lib_decl_depth > 0 && func_depth > 0 && ! cmm_tolerant &&
               extern_cpp_depth == 0 && cmm_lib_lazy_file (getTokenFileInx ()))
      {
         // the body of an inline function of a header of the program (static inline string
         // ctor_suffix (int inx) { return inx == 0 ? "" : "_" + IntToStr (inx); } in c2c-impl.h):
         // the operators of the real std::string as in a source
         lib_cond_object (e, func);
         e = lib_member_operator (e, func);
      }
   }
}

/* uzel s podminkou nebo hodnotou (prikaz, deklarace): konverzni operator (bod 7.7) */
void CmmCompiler::sema_conv_node (CmmBasic * b)
{
   if (! in_template_pattern () && ! in_cpp_extern ()) parser_conv_operator_node (b, current_function ());
}

void CmmCompiler::on_do_stat (CmmDoStat * stat)
{
   sema_conv_node (stat);
}

/* volani po vyberu varianty: implicitni hodnoty, prevodni konstruktory argumentu (bod 7.5) */
void CmmCompiler::sema_call_args (CmmCallExpr * call)
{
   if (in_cpp_extern ()) return;
   parser_defaults_call (call);
   parser_conversion_call (call);
}

void CmmCompiler::on_return_stat (CmmReturnStat * stat)
{
   if (! in_template_pattern ()) parser_conversion_node (stat, current_function ());   // return "x" => T ("x")
   sema_conv_node (stat);   // return a; s operator int ()
   if (! in_template_pattern () && ! in_cpp_extern ()) parser_check_node (stat, current_function ());   // typ vysledku (bod 7.8)
}

void CmmCompiler::on_member_initializer_end (CmmMemberInitializer * initializer)
{
   if (! in_template_pattern ()) parser_conversion_node (initializer, current_function ());   // : x ("a")
}

/* cte se vzor sablony (typy zavisle na T): sablona tridy v rozsahu, nebo template <...> pred
   funkci / metodou mimo tridu (ne uplna specializace template <>) */
bool CmmCompiler::in_template_pattern ()
{
   if (pending_template != nullptr && ! tpl_explicit_spec (pending_template)) return true;
   if (lambda_read > 0) return true;   // a lambda expression is read as a pattern: its class is made of its text
   // odlozene telo sablony metody (parse_deferred po } tridy - pending_template uz neplati)
   if (CmmSimpleDecl * f = current_function ())
      if (f->template_decl != nullptr && ! tpl_explicit_spec (f->template_decl)) return true;
   for (int i = display.size () - 1; i >= 0; i--)
      if (CmmClass * cls = display.get (i)->toClass ())
         if (cls->template_decl != nullptr && ! tpl_explicit_spec (cls->template_decl)) return true;
   return false;
}

/* ======================================================================

   Lambda expressions (2026-12-16; cmm.g lambda_expr, docs/lambda.md)

      [=] (int k) { show (name, k); }          in a method of W, name is its local variable

   The expression is read as a pattern (in_template_pattern: no lowering in its body). Then
   on_lambda_value makes a class of its text, before the declaration that is being read:

      struct cm_lambda_H_N
      {
         W * cm_this;                          // only when the body names this or a member of W
         QString name;                         // captured by copy;  by reference: QString * name
         cm_lambda_H_N (W * cm_this_a, const QString & name_a) : cm_this (cm_this_a), name (name_a) { }
         cm_lambda_H_N (const cm_lambda_H_N & cm_o) : cm_this (cm_o.cm_this), name (cm_o.name) { }
         void operator () (int k) const { cm_this->show (name, k); }
      };

   and the expression is replaced by the construction  cm_lambda_H_N (this, name).  In the text
   of the body a member of W gets cm_this -> (W :: when it is static, a type or a constant), this
   is cm_this, a variable captured by reference is (* name). H is a number of the file name: the
   classes of two sources have different names. The type of the result is the type after ->,
   the type of the first returned value, or void. The rest of the compiler sees a class and a
   call of its constructor only.

   Not done: a capture with an initializer ([x = f ()]), generic lambdas (auto parameters),
   captured arrays, a conversion to a pointer to a function.

   ====================================================================== */

void CmmCompiler::on_open_lambda (CmmLambdaExpr * le)
{
   lambda_read ++;
   lambda_base.add (display.size ());
   CmmScope * scope = createLocalScope ();   // the parameters
   scope->hidden_scope = true;
   openScope (scope);
}

void CmmCompiler::on_lambda_parameters (CmmLambdaExpr * le)
{
   if (le->parameters == nullptr) return;
   for (CmmItem * p = le->parameters->first; p != nullptr; p = p->next)
      if (CmmSimpleDecl * pd = p->toSimpleDecl ())
         if (pd->item_name != "") enterIntoScope (display.top (), pd);
}

void CmmCompiler::on_close_lambda (CmmLambdaExpr * le)
{
   int base = lambda_base.last ();
   lambda_base.pop ();
   while (display.size () > base) closeScope ();
   lambda_read --;
}

/* class a declaration is a member of (an item of an enumeration of a class: that class) */
static CmmClass * lambda_owner (CmmDecl * d)
{
   CmmScope * sc = d != nullptr ? d->item_context : nullptr;
   for (int guard = 0; sc != nullptr && guard < 4; guard ++)
   {
      if (CmmClass * c = sc->toClass ()) return c;
      if (sc->toEnum () == nullptr) return nullptr;
      sc = sc->item_context;
   }
   return nullptr;
}

static bool lambda_is_base (CmmClass * cls, CmmClass * owner)
{
   for (int guard = 0; cls != nullptr && guard < 50; guard ++)
   {
      if (cls == owner) return true;
      if (cls->base_list != nullptr)
         for (CmmBaseItem * b = cls->base_list->first != nullptr ? cls->base_list->first->next : nullptr; b != nullptr; b = b->next)
            if (b->from_cls != nullptr && lambda_is_base (complete_class (convClass (b->from_cls->item_decl)), owner)) return true;
      cls = base_class (cls);
   }
   return false;
}

/* a name of the body: a local variable of the function around (captured), a member of the
   class of the method around (cm_this -> name, W :: name) */
void CmmCompiler::lambda_name (CmmExpr * e)
{
   CmmDecl * d = e->item_decl;
   if (d == nullptr) return;
   CmmSimpleDecl * sd = d->toSimpleDecl ();
   if (sd != nullptr && ! sd->is_function && d->item_context != nullptr && e->kind == simpleName)
      for (int i = lambda_func; i < display.size (); i ++)
         if (display.get (i) == d->item_context)
         {
            if (is_static_decl (sd)) return;
            bool known = false;
            for (int k = 0; k < lambda_vars.size (); k ++) if (lambda_vars.get (k) == sd) known = true;
            if (! known) lambda_vars.add (sd);
            lambda_refs.add (e);   // (its text when the way of the capture is known)
            return;
         }
   CmmClass * owner = lambda_owner (d);
   if (owner == nullptr || lambda_cls == nullptr || ! lambda_is_base (lambda_cls, owner)) return;
   if (sd != nullptr && ! is_static_decl (sd) && sd->toConstructorDecl () == nullptr)
   {
      lambda_uses_this = true;
      lambda_prefix.store (e, "cm_this ->");
   }
   else if (e->kind == simpleName)
      lambda_prefix.store (e, lambda_cls->item_name + " ::");
}

class LambdaItems : public TreeIfc
{
public:
   Sequence <CmmBasic *> nodes;
   void add (string name, CmmBasic * value) override
   {
      if (value != nullptr) nodes.add (value);
   }
};

void CmmCompiler::lambda_scan (CmmBasic * b, int depth)
{
   if (b == nullptr || depth > 500) return;
   CmmBasic * skip = nullptr;
   if (CmmExpr * e = b->toExpr ())
   {
      if (e->kind == thisExpr)
      {
         lambda_uses_this = true;
         lambda_whole.store (e, "cm_this");
         return;
      }
      if (e->kind == simpleName || e->kind == compoundName) { lambda_name (e); return; }
      if (CmmAccessExpr * a = e->toAccessExpr ()) skip = a->field_name;   // x.name: a member of x
   }
   if (CmmReturnStat * r = b->toReturnStat ())
      if (lambda_result == nullptr && r->return_expr != nullptr) lambda_result = r->return_expr;
   if (CmmMemberInitializer * mi = b->toMemberInitializer ()) skip = mi->simp_name;
   LambdaItems items;
   b->subitems (& items);
   for (int k = 0; k < items.nodes.size (); k ++)
      if (items.nodes.get (k) != skip) lambda_scan (items.nodes.get (k), depth + 1);
}

/* an expression given as a text, read in the scopes of this parser */
CmmExpr * CmmCompiler::parse_nested_expr (string text, string file_name)
{
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   cmm_nested_parent = root;
   CmmInitCompiler * sub = new CmmInitCompiler;
   cmm_nested_parent = nullptr;
   sub->tpl_root = root;
   sub->app_unit = tpl_root != nullptr ? app_unit : cmm_app_cur_unit;   // cmm --dcl
   sub->ast_templates = 1;
   while (sub->display.size () > 0) sub->display.pop ();
   for (int k = 0; k < display.size (); k ++) sub->display.push (display.get (k));
   sub->global_scope = root->global_scope;
   sub->func_depth = func_depth;
   sub->openString (text);
   sub->setFileName (file_name);
   sub->nextToken ();
   CmmExpr * e = sub->parse_assignment_expr ();
   sub->checkEnd ();
   return e;
}

static string lambda_strip (string s)
{
   while (s.length () > 0 && s [s.length () - 1] == ' ') s = s.substr (0, s.length () - 1);
   return s;
}

void CmmCompiler::on_lambda_value (CmmExpr * & e)
{
   CmmLambdaExpr * le = e != nullptr ? e->toLambdaExpr () : nullptr;
   if (le == nullptr || le->body == nullptr) return;
   // in a template or in another lambda expression: when the text of the instance is read
   if (in_template_pattern () || cmm_tolerant) return;
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   string file = recallFileName (le->src_file);

   // the names of the body
   lambda_cls = enclosing_class ();
   lambda_func = display.size ();
   for (int i = display.size () - 1; i >= 0; i --)
      if (CmmSimpleDecl * f = display.get (i)->toSimpleDecl ())
         if (f->is_function || constructor_parameters (f) != nullptr) { lambda_func = i; break; }
   if (lambda_func == display.size ()) lambda_cls = nullptr;   // not in a function
   lambda_uses_this = false;
   lambda_vars.clear ();
   lambda_refs.clear ();
   lambda_prefix.clear ();
   lambda_whole.clear ();
   lambda_mode.clear ();
   lambda_result = nullptr;
   lambda_scan (le->body, 0);

   // the way every variable is captured
   int all = 0;
   bool with_this = false;
   if (le->captures != nullptr)
      for (CmmLambdaCapture * c = le->captures->first; c != nullptr; c = c->next)
      {
         if (c->a_this) with_this = true;
         else if (c->name == "") all = c->by_reference ? 2 : 1;
      }
   for (int k = 0; k < lambda_vars.size (); k ++)
   {
      CmmSimpleDecl * v = lambda_vars.get (k);
      int mode = all;
      if (le->captures != nullptr)
         for (CmmLambdaCapture * c = le->captures->first; c != nullptr; c = c->next)
            if (c->name != "" && c->name == v->item_name) mode = c->by_reference ? 2 : 1;
      if (mode == 0)
      {
         error_at_place ("Variable " + v->item_name + " is not captured by the lambda expression", file, le->src_line, le->src_col);
         mode = 1;
      }
      lambda_mode.store (v, mode);
   }
   if (lambda_uses_this && all == 0 && ! with_this)
      error_at_place ("this is not captured by the lambda expression", file, le->src_line, le->src_col);

   // members, parameters of the constructors and their initializers
   unsigned int hash = 2166136261u;
   string hname = file + "\n" + cmm_lib_main;   // (a lambda expression of a header: another class in every source)
   for (int i = 0; i < (int) hname.length (); i ++) hash = (hash ^ (unsigned char) hname [i]) * 16777619u;
   char hex [20];
   snprintf (hex, sizeof (hex), "%08x", hash);
   string name = "cm_lambda_" + string (hex) + "_" + IntToStr (++ root->lambda_count);
   string fields = "";
   string params = "";
   string inits = "";
   string copies = "";
   string args = "";
   if (lambda_uses_this && lambda_cls != nullptr)
   {
      fields = "   " + lambda_cls->item_name + " * cm_this ;\n";
      params = lambda_cls->item_name + " * cm_this_a";
      inits = "cm_this ( cm_this_a )";
      copies = "cm_this ( cm_o . cm_this )";
      args = "this";
   }
   for (int k = 0; k < lambda_vars.size (); k ++)
   {
      CmmSimpleDecl * v = lambda_vars.get (k);
      int mode = lambda_mode.get (v);
      CmmType * t = v->item_type != nullptr ? v->item_type : declared_type (v->type_spec, v->declarator);
      bool is_const = false;
      for (int guard = 0; t != nullptr && guard < 10; guard ++)
      {
         if (CmmReferenceDeclarator * r = t->toReferenceDeclarator ()) t = r->type_from;
         else if (CmmDeclSpec * ds = t->toDeclSpec ()) t = ds->type_spec != nullptr ? ds->type_spec->toType () : nullptr;
         else if (CmmConstSpecifier * cs = t->toConstSpecifier ()) { is_const = true; t = cs->type_spec != nullptr ? cs->type_spec->toType () : nullptr; }
         else break;
      }
      string tt = lambda_strip (tpl_full_type_text (t));
      if (tt == "")
      {
         error_at_place ("Type of the captured variable " + v->item_name + " is not known", file, le->src_line, le->src_col);
         tt = "int";
      }
      string n = v->item_name;
      string comma = params != "" ? " , " : "";
      if (mode == 2)
      {
         string pt = (is_const ? "const " : "") + tt + " *";
         fields = fields + "   " + pt + " " + n + " ;\n";
         params = params + comma + pt + " " + n + "_a";
         args = args + comma + "& " + n;
      }
      else
      {
         bool plain = tt [tt.length () - 1] == '*';   // (a pointer: no reference to it)
         fields = fields + "   " + tt + " " + n + " ;\n";
         params = params + comma + (plain ? tt + " " : "const " + tt + " & ") + n + "_a";
         args = args + comma + n;
      }
      inits = inits + comma + n + " ( " + n + "_a )";
      copies = copies + comma + n + " ( cm_o . " + n + " )";
   }
   // (the names of the body: now the ways are known)
   for (int k = 0; k < lambda_refs.size (); k ++)
   {
      CmmExpr * r = lambda_refs.get (k);
      CmmSimpleDecl * v = r->item_decl->toSimpleDecl ();
      if (lambda_mode.get (v) == 2) lambda_whole.store (r, "( * " + v->item_name + " )");
   }

   // the type of the result
   string result = "void";
   if (le->result_type != nullptr) result = lambda_strip (lambda_part_text (le, 1, lambda_prefix, lambda_whole));
   else if (lambda_result != nullptr)
   {
      CmmType * rt = lambda_result->item_type;
      for (int guard = 0; rt != nullptr && guard < 10; guard ++)
      {
         if (CmmReferenceDeclarator * r = rt->toReferenceDeclarator ()) rt = r->type_from;
         else if (CmmDeclSpec * ds = rt->toDeclSpec ()) rt = ds->type_spec != nullptr ? ds->type_spec->toType () : nullptr;
         else if (CmmConstSpecifier * cs = rt->toConstSpecifier ()) rt = cs->type_spec != nullptr ? cs->type_spec->toType () : nullptr;
         else break;
      }
      result = lambda_strip (tpl_full_type_text (rt));
      if (result == "")
      {
         error_at_place ("Type of the result of the lambda expression is not known (write -> type)", file, le->src_line, le->src_col);
         result = "void";
      }
   }

   // (the constructors outside of the class: public symbols - the object given by value to an
   // instance of a template of a header is copied by a call of the symbol of the constructor)
   string ptext = lambda_part_text (le, 0, lambda_prefix, lambda_whole);
   string text = "struct " + name + "\n{\n" + fields +
                 "   " + name + " ( " + params + " ) ;\n" +
                 "   " + name + " ( const " + name + " & cm_o ) ;\n" +
                 "   " + result + " operator ( ) ( " + ptext + " )" + (le->a_mutable ? "" : " const") + "\n" +
                 lambda_part_text (le, 2, lambda_prefix, lambda_whole) + "\n} ;\n" +
                 name + " :: " + name + " ( " + params + " )" + (inits != "" ? " : " + inits : string ("")) + " { }\n" +
                 name + " :: " + name + " ( const " + name + " & cm_o )" + (copies != "" ? " : " + copies : string ("")) + " { }\n";
   if (getenv ("CMM_LAMBDA_OUT") != nullptr) fprintf (stderr, "---- lambda %s:%d\n%s", file.c_str (), le->src_line, text.c_str ());

   // (types of the parameters: a slot of Qt gets its arguments as pointers, lambda_qt_connect)
   string ptypes = "";
   if (le->parameters != nullptr)
      for (CmmItem * p = le->parameters->first; p != nullptr; p = p->next)
         if (CmmSimpleDecl * pd = p->toSimpleDecl ())
         {
            CmmType * pt = pd->item_type != nullptr ? pd->item_type : declared_type (pd->type_spec, pd->declarator);
            for (int guard = 0; pt != nullptr && guard < 10; guard ++)
            {
               if (CmmReferenceDeclarator * r = pt->toReferenceDeclarator ()) pt = r->type_from;
               else if (CmmDeclSpec * ds = pt->toDeclSpec ()) pt = ds->type_spec != nullptr ? ds->type_spec->toType () : nullptr;
               else if (CmmConstSpecifier * cs = pt->toConstSpecifier ()) pt = cs->type_spec != nullptr ? cs->type_spec->toType () : nullptr;
               else break;
            }
            ptypes = ptypes + lambda_strip (tpl_full_type_text (pt)) + "\t";
         }
   root->lambda_params.store (name, ptypes);

   // the class: the names of the namespaces and classes around the function are known in it
   nested_extra_scopes.clear ();
   for (int i = 0; i < lambda_func && i < display.size (); i ++)
      if (display.get (i) != root->global_scope && (display.get (i)->toNamespace () != nullptr || display.get (i)->toClass () != nullptr))
         nested_extra_scopes.add (display.get (i));
   CmmDeclSect * list = parse_nested (text, file, false);
   while (list != nullptr && list->first != nullptr)
   {
      CmmItem * item = list->first;
      item->remove ();
      if (item->toClass () != nullptr) cmm_lambda_classes.add (item->toClass ());
      add_global (item);
   }

   // the expression: an object of the class
   CmmExpr * value = parse_nested_expr (name + " ( " + args + " )", file);
   if (value != nullptr)
   {
      copy_location (value, le);
      e = value;
   }
}

/* Qt 5: connect (sender, & C::signal, functor), connect (sender, & C::signal, context, functor
   [, type]) with an object of a lambda expression (also in an instance of a template of Qt:
   QMenu::addAction (text, functor)). The templates of QObject::connect for a functor
   (QtPrivate::FunctionPointer, QFunctorSlotObject, parameter packs) are not read by cmm, so
   the call is replaced by a call of a function made here for the class F of the functor and
   the signal:

      struct cm_qt_slot_F                  // the members of QtPrivate::QSlotObjectBase and the functor
      {
         int ref;                          // QAtomicInt m_ref
         void * impl;                      // ImplFn m_impl
         F func;
         static void call (int which, QtPrivate::QSlotObjectBase * self, QObject * r, void * * a, bool * ret)
         {
            if (which == 0) delete (cm_qt_slot_F *) self;                               // Destroy
            else if (which == 1) ((cm_qt_slot_F *) self)->func (* (T1 *) a [1], ...);   // Call
         }
         cm_qt_slot_F (const F & f) : ref (1), impl ((void *) & call), func (f) { }
      };
      (not a class derived from QSlotObjectBase: its inline constructor needs the constructor
      of QBasicAtomicInteger <int>, a function no library has - the build of qview would ask
      g++ for it; the two members are the whole class in Qt 5 and Qt 6)
      void cm_qt_connect_F_N (const QObject * sender, const QObject * context, const F & f, Qt::ConnectionType type)
      {
         void * sig [2];                   // a pointer to a member function of the Itanium ABI
         sig [0] = (void *) & C::signal;   // (the address from the global offset table, a_got_extern)
         sig [1] = nullptr;
         QObject::connectImpl (sender, sig, context != nullptr ? context : sender, nullptr,
                               (QtPrivate::QSlotObjectBase *) new cm_qt_slot_F (f), type, nullptr, & C::staticMetaObject);
      }

   Qt 4 has no connect of this kind. There the same calls are accepted for the signals of
   Qt 4 and the functor is the only slot of a small object, a child of the context (or of the
   sender), connected by the number of the signal (as QSignalSpy does it):

      struct cm_qt_slot_F : public QObject
      {
         F func;
         cm_qt_slot_F (QObject * parent, const F & f) : QObject (parent), func (f) { }
         int qt_metacall (QMetaObject::Call c, int id, void * * a)
         {
            id = QObject::qt_metacall (c, id, a);
            if (id < 0 || c != QMetaObject::InvokeMetaMethod) return id;
            if (id == 0) func (* (T1 *) a [1], ...);
            return id - 1;
         }
      };
      ... QMetaObject::connect (sender, sender->metaObject ()->indexOfSignal ("signal(T1)"), slot,
                                slot->metaObject ()->methodCount (), (int) type, nullptr);

   It is what the templates of Qt make (QObject::connectImpl is the function of the library
   they call). The functor gets the first arguments of the signal, as many as it has
   parameters. The result of connect (QMetaObject::Connection) is not available. */
bool CmmCompiler::lambda_qt_connect (CmmCallExpr * call)
{
   if (cmm_lib_main == "" || call->left == nullptr || call->param_list == nullptr) return false;
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   if (root->lambda_params.size () == 0) return false;
   string fname = "";
   if (call->left->kind == simpleName) fname = get_simple_name (call->left);
   else if (CmmCompoundName * cn = call->left->toCompoundName ()) { if (cn->right != nullptr && cn->right->kind == simpleName) fname = get_simple_name (cn->right); }
   else if (CmmAccessExpr * ae = call->left->toAccessExpr ()) { if (ae->field_name != nullptr) fname = get_simple_name (ae->field_name); }
   if (fname != "connect") return false;
   if (getenv ("CMM_LAMBDA_DEBUG") != nullptr) fprintf (stderr, "connect at line %d\n", call->src_line);
   Sequence <CmmExpr *> args;
   for (CmmItem * p = call->param_list->first; p != nullptr; p = p->next)
   {
      if (p->toExpr () == nullptr) return false;
      args.add (p->toExpr ());
   }
   int n = args.size ();
   if (n < 3 || n > 5) return false;
   // & C::signal
   CmmAddrExpr * sa = args.get (1)->toAddrExpr ();
   CmmSimpleDecl * sig = sa != nullptr && sa->param != nullptr ? convSimpleDecl (sa->param->item_decl) : nullptr;
   CmmClass * sc = sig != nullptr ? member_class (sig) : nullptr;
   if (sc == nullptr) return false;
   // the functor: an object of a class of a lambda expression
   int fi = n == 3 ? 2 : 3;
   // (std::move (slot) in the templates of Qt: slot)
   CmmExpr * functor = args.get (fi);
   if (CmmCallExpr * mc = functor->toCallExpr ())
      if (mc->left != nullptr && mc->param_list != nullptr && mc->param_list->first != nullptr && mc->param_list->first->next == nullptr)
      {
         string mn = "";
         if (mc->left->kind == simpleName) mn = get_simple_name (mc->left);
         else if (CmmCompoundName * mcn = mc->left->toCompoundName ()) { if (mcn->right != nullptr && mcn->right->kind == simpleName) mn = get_simple_name (mcn->right); }
         if ((mn == "move" || mn == "forward") && mc->param_list->first->toExpr () != nullptr)
            functor = mc->param_list->first->toExpr ();
      }
   CmmType * ft = functor->item_type;
   if (ft == nullptr && functor->toName () != nullptr)
      if (CmmSimpleDecl * fv = convSimpleDecl (functor->item_decl))
         ft = fv->item_type != nullptr ? fv->item_type : declared_type (fv->type_spec, fv->declarator);
   for (int guard = 0; ft != nullptr && guard < 10; guard ++)
   {
      if (CmmReferenceDeclarator * r = ft->toReferenceDeclarator ()) ft = r->type_from;
      else if (CmmDeclSpec * ds = ft->toDeclSpec ()) ft = ds->type_spec != nullptr ? ds->type_spec->toType () : nullptr;
      else if (CmmConstSpecifier * cs = ft->toConstSpecifier ()) ft = cs->type_spec != nullptr ? cs->type_spec->toType () : nullptr;
      else break;
   }
   CmmClass * fc = ft != nullptr ? convClass (ft) : nullptr;
   if (fc == nullptr)   // (the construction of the object itself)
      if (CmmCallExpr * oc = functor->toCallExpr ())
         if (oc->left != nullptr) fc = convClass (oc->left->item_decl);
   if (getenv ("CMM_LAMBDA_DEBUG") != nullptr) fprintf (stderr, "   signal %s, functor type %s class %s\n", sig->item_name.c_str (), ft != nullptr ? ft->type_name ().c_str () : "-", fc != nullptr ? fc->item_name.c_str () : "-");
   if (fc == nullptr || ! root->lambda_params.contains (fc->item_name)) return false;
   string f = fc->item_name;
   string file = recallFileName (call->src_file);
   string cname = lambda_strip (tpl_full_type_text (sc));
   if (cname == "") cname = sc->item_name;
   string key = f + " " + cname + "::" + sig->item_name;
   // Qt 4 (no QObject::connectImpl; CMM_QT4_CONNECT=1: this way with Qt 5 too, for the test)
   bool qt4 = getenv ("CMM_QT4_CONNECT") != nullptr;
   if (! qt4)
   {
      CmmClass * qo = convClass (lookup ("QObject"));
      if (qo == nullptr) return false;
      qo = complete_class (qo);
      qt4 = qo != nullptr && ! qo->item_dict.contains ("connectImpl");
   }
   if (! root->lambda_connects.contains (key))
   {
      string text = "";
      string slot = "cm_qt_slot_" + f;
      if (! root->lambda_connects.contains (f))
      {
         root->lambda_connects.store (f, slot);
         string cargs = "";
         string rec = root->lambda_params.get (f);
         string one = "";
         int inx = 0;
         for (int i = 0; i < (int) rec.length (); i ++)
         {
            if (rec [i] != '\t') { one = one + rec.substr (i, 1); continue; }
            inx ++;
            cargs = cargs + (cargs != "" ? " , " : "") + "* ( " + one + " * ) a [ " + IntToStr (inx) + " ]";
            one = "";
         }
         if (qt4)
            text = "struct " + slot + " : public QObject\n{\n" +
                   "   " + f + " func ;\n" +
                   "   " + slot + " ( QObject * parent , const " + f + " & f ) : QObject ( parent ) , func ( f ) { }\n" +
                   "   int qt_metacall ( QMetaObject :: Call c , int id , void * * a )\n   {\n" +
                   "      id = QObject :: qt_metacall ( c , id , a ) ;\n" +
                   "      if ( id < 0 || c != QMetaObject :: InvokeMetaMethod ) return id ;\n" +
                   "      if ( id == 0 ) func ( " + cargs + " ) ;\n" +
                   "      return id - 1 ;\n   }\n} ;\n";
         else
         text = "struct " + slot + "\n{\n" +
                "   int ref ;\n" +
                "   void * impl ;\n" +
                "   " + f + " func ;\n" +
                "   static void call ( int which , QtPrivate :: QSlotObjectBase * self , QObject * r , void * * a , bool * ret )\n   {\n" +
                "      if ( which == 0 ) delete ( " + slot + " * ) self ;\n" +
                "      else if ( which == 1 ) ( ( " + slot + " * ) self ) -> func ( " + cargs + " ) ;\n   }\n" +
                "   " + slot + " ( const " + f + " & f ) : ref ( 1 ) , impl ( ( void * ) & call ) , func ( f ) { }\n} ;\n";
      }
      string func = "cm_qt_connect_" + f + "_" + IntToStr (root->lambda_connects.size ());
      root->lambda_connects.store (key, func);
      if (qt4)
      {
         // the signature of the signal as moc writes it: triggered(bool)
         string sign = sig->item_name + "(";
         bool first = true;
         for (CmmDeclarator * d = sig->declarator; d != nullptr; d = d->inner_declarator)
            if (CmmFunctionDeclarator * fd = d->toFunctionDeclarator ())
            {
               if (fd->parameters != nullptr)
                  for (CmmItem * p = fd->parameters->first; p != nullptr; p = p->next)
                     if (CmmSimpleDecl * pd = p->toSimpleDecl ())
                     {
                        CmmType * pt = pd->item_type != nullptr ? pd->item_type : declared_type (pd->type_spec, pd->declarator);
                        for (int guard = 0; pt != nullptr && guard < 10; guard ++)
                        {
                           if (CmmReferenceDeclarator * r = pt->toReferenceDeclarator ()) pt = r->type_from;
                           else if (CmmDeclSpec * ds = pt->toDeclSpec ()) pt = ds->type_spec != nullptr ? ds->type_spec->toType () : nullptr;
                           else if (CmmConstSpecifier * cs = pt->toConstSpecifier ()) pt = cs->type_spec != nullptr ? cs->type_spec->toType () : nullptr;
                           else break;
                        }
                        string one = tpl_full_type_text (pt);
                        string packed = "";
                        for (int i = 0; i < (int) one.length (); i ++)
                           if (one [i] != ' ') packed = packed + one.substr (i, 1);
                        if (packed.substr (0, 5) == "const") packed = "const " + packed.substr (5);
                        if (packed == "void") continue;
                        sign = sign + (first ? "" : ",") + packed;
                        first = false;
                     }
               break;
            }
         sign = sign + ")";
         text = text + "void " + func + " ( const QObject * sender , const QObject * context , const " + f + " & f , Qt :: ConnectionType type )\n{\n" +
                "   " + slot + " * slot = new " + slot + " ( ( QObject * ) ( context != nullptr ? context : sender ) , f ) ;\n" +
                "   QMetaObject :: connect ( sender , sender -> metaObject ( ) -> indexOfSignal ( \"" + sign + "\" ) , slot , " +
                "slot -> metaObject ( ) -> methodCount ( ) , ( int ) type , nullptr ) ;\n}\n";
      }
      else
      text = text + "void " + func + " ( const QObject * sender , const QObject * context , const " + f + " & f , Qt :: ConnectionType type )\n{\n" +
             "   void * sig [ 2 ] ;\n" +
             "   sig [ 0 ] = ( void * ) & " + cname + " :: " + sig->item_name + " ;\n" +
             "   sig [ 1 ] = nullptr ;\n" +
             "   QObject :: connectImpl ( sender , sig , context != nullptr ? context : sender , nullptr , ( QtPrivate :: QSlotObjectBase * ) new " + slot +
             " ( f ) , type , nullptr , & " + cname + " :: staticMetaObject ) ;\n}\n";
      if (getenv ("CMM_LAMBDA_OUT") != nullptr) fprintf (stderr, "---- connect %s:%d\n%s", file.c_str (), call->src_line, text.c_str ());
      // (a call in an instance of a template of a header: the code belongs to the source, the
      // declarations of a header are declarations of a library)
      nested_extra_scopes.clear ();
      CmmDeclSect * list = parse_nested (text, cmm_lib_file (call->src_file) ? cmm_lib_main : file, false);
      while (list != nullptr && list->first != nullptr)
      {
         CmmItem * item = list->first;
         item->remove ();
         add_global (item);
      }
   }
   // connect (sender, signal, [context,] functor [, type])  =>  cm_qt_connect_F_N (sender, context, functor, type)
   CmmExpr * left = parse_nested_expr (root->lambda_connects.get (key), file);
   CmmExpr * context = n == 3 ? parse_nested_expr ("nullptr", file) : args.get (2);
   CmmExpr * type = n == 5 ? args.get (4) : parse_nested_expr (n == 3 ? "Qt :: DirectConnection" : "Qt :: AutoConnection", file);
   if (left == nullptr || context == nullptr || type == nullptr) return false;
   copy_location (left, call->left);
   if (functor != args.get (fi)) functor->remove ();
   for (int k = 0; k < n; k ++) args.get (k)->remove ();
   call->left = left;
   call->param_list->add (args.get (0));
   call->param_list->add (context);
   call->param_list->add (functor);
   call->param_list->add (type);
   return true;
}

/* funkce, jejiz telo se cte (nullptr mimo funkci) */
CmmSimpleDecl * CmmCompiler::current_function ()
{
   for (int i = display.size () - 1; i >= 0; i--)
      if (CmmSimpleDecl * d = display.get (i)->toSimpleDecl ())
         if (d->is_function || constructor_parameters (d) != nullptr) return d;
   return nullptr;
}

/* uvnitr extern "C" / "C++" (jmena funkci se neprejmenovavaji) */
bool CmmCompiler::in_extern_language ()
{
   return extern_lang_depth > 0 || lib_decl_depth > 0;
}

/* extern "C" { ... }, extern "C++" { ... } (cmm.g on_open_extern / on_close_extern) */
void CmmCompiler::on_open_extern (CmmExtern * ext)
{
   if (ext->language != "") extern_lang_depth ++;
   tpl_extern_pending = ext->language == "";   // extern template ... (bod 7.19)
   if (ext->language == "C++" || ext->language == "\"C++\"") extern_cpp_depth ++;
   if (ext->language == "C" || ext->language == "\"C\"") extern_c_depth ++;
}

void CmmCompiler::on_close_extern (CmmExtern * ext)
{
   parser_cpp_extern (ext);   // tridy C++ pro vyber funkci v parseru (bod 7.13)
   if (ext->language != "") extern_lang_depth --;
   tpl_extern_pending = false;
   if (ext->language == "C++" || ext->language == "\"C++\"") extern_cpp_depth --;
   if (ext->language == "C" || ext->language == "\"C\"") extern_c_depth --;
}

/* uvnitr extern "C++" { ... } (tridy C++ - operatory se neprevadeji) */
bool CmmCompiler::in_cpp_extern ()
{
   return extern_cpp_depth > 0 || lib_decl_depth > 0 || cmm_tolerant;
}

void CmmCompiler::binary_expr_value (CmmBinaryExpr * expr)
{
   Variant * value = nullptr;
   CmmKind kind = expr->kind;
   bool assign = false;

   if (kind == mulExpr || kind == divExpr || kind == modExpr ||
       kind == addExpr || kind == subExpr ||
       kind == shlExpr || kind == shrExpr ||
       kind == bitAndExpr || kind == bitOrExpr || kind == bitXorExpr ||
       kind == ltExpr || kind == leExpr ||
       kind == gtExpr || kind == geExpr ||
       kind == eqExpr || kind == neExpr ||
       kind == logAndExpr || kind ==  logOrExpr ||
       kind == assignExpr ||
       kind == addAssignExpr || kind == subAssignExpr ||
       kind == mulAssignExpr || kind == divAssignExpr || kind == modAssignExpr ||
       kind == shlAssignExpr || kind == shrAssignExpr ||
       kind == andAssignExpr || kind == orAssignExpr || kind == xorAssignExpr)
   {
      Variant * left = expr->left->item_value;
      Variant * right = expr->right->item_value;
      if (left != nullptr && right != nullptr)
      {
         if (left->kind == longVariant && right->kind == longVariant)
         {
             long left_val = left->v_long;
             long right_val = right->v_long;

             if (kind == addExpr)
             {
                value = Variant::of_long (left_val + right_val);
             }
             if (kind == subExpr)
             {
                value = Variant::of_long (left_val - right_val);
             }
             if (kind == mulExpr)
             {
                value = Variant::of_long (left_val * right_val);
             }
             if (kind == divExpr && right_val != 0)
             {
                value = Variant::of_long (left_val / right_val);
             }
             if (kind == modExpr && right_val != 0)
             {
                value = Variant::of_long (left_val % right_val);
             }
             if (kind == shlExpr)
             {
                value = Variant::of_long (left_val << right_val);
             }
             if (kind == shrExpr)
             {
                value = Variant::of_long (left_val >> right_val);
             }
             if (kind == bitAndExpr)
             {
                value = Variant::of_long (left_val & right_val);
             }
             if (kind == bitOrExpr)
             {
                value = Variant::of_long (left_val | right_val);
             }
             if (kind == bitXorExpr)
             {
                value = Variant::of_long (left_val ^ right_val);
             }
             if (kind == ltExpr)
             {
                value = Variant::of_bool (left_val < right_val);
             }
             if (kind == gtExpr)
             {
                value = Variant::of_bool (left_val > right_val);
             }
             if (expr->kind == leExpr)
             {
                value = Variant::of_bool (left_val <= right_val);
             }
             if (expr->kind == geExpr)
             {
                value = Variant::of_bool (left_val >= right_val);
             }
             if (expr->kind == eqExpr)
             {
                value = Variant::of_bool (left_val == right_val);
             }
             if (expr->kind == neExpr)
             {
                value = Variant::of_bool (left_val != right_val);
             }
             
             if (kind == addAssignExpr)
             {
                value = Variant::of_long (left_val + right_val);
                assign = true;
             }
             if (kind == subAssignExpr)
             {
                value = Variant::of_long (left_val - right_val);
                assign = true;
             }
             if (kind == mulAssignExpr)
             {
                value = Variant::of_long (left_val * right_val);
                assign = true;
             }
             if (kind == divAssignExpr && right_val != 0)
             {
                value = Variant::of_long (left_val / right_val);
                assign = true;
             }
             if (kind == modAssignExpr && right_val != 0)
             {
                value = Variant::of_long (left_val % right_val);
                assign = true;
             }
             if (kind == shlAssignExpr)
             {
                value = Variant::of_long (left_val << right_val);
                assign = true;
             }
             if (kind == shrAssignExpr)
             {
                value = Variant::of_long (left_val >> right_val);
                assign = true;
             }
             if (kind == shlAssignExpr)
             {
                value = Variant::of_long (left_val << right_val);
                assign = true;
             }
             if (kind == shrAssignExpr)
             {
                value = Variant::of_long (left_val >> right_val);
                assign = true;
             }
             if (kind == andAssignExpr)
             {
                value = Variant::of_long (left_val & right_val);
                assign = true;
             }
             if (kind == orAssignExpr)
             {
                value = Variant::of_long (left_val | right_val);
                assign = true;
             }
             if (kind == xorAssignExpr)
             {
                value = Variant::of_long (left_val ^ right_val);
                assign = true;
             }

             if (kind == assignExpr)
             {
                value = Variant::of_long (left_val);
                assign = true;
             }
             
             if (assign) 
             {
                left->v_long = value->v_long;
             }
         }

         if (left->kind == boolVariant && right->kind == boolVariant)
         {
             bool left_val = left->v_bool;
             bool right_val = left->v_bool;
         }
      }
   }
   else if (kind == logAndExpr)
   {
      Variant * left = expr->left->item_value;
      if (left != nullptr)
      {
         if (left->is_bool (false))
         {
            value = left; // same pointer
         }
         else
         {
            value = expr->right->item_value;
         }
      }
   }
   else if (expr->kind == logOrExpr)
   {
      Variant * left = expr->left->item_value;
      if (left != nullptr)
      {
         if (left->is_bool (true))
         {
            value = left;
         }
         else
         {
            value = expr->right->item_value;
         }
      }
   }
   
   expr->item_value = value;
}


bool is_string (CmmType * type)
{
    bool result = false;
    if (type != nullptr)
    {
       if (CmmClass * cls = type->toClass ())
       {
           if (cls->name == "string") // !?
              result = true;
       }
       else if (CmmSimpleName * simple_name = type->toSimpleName ())
       {
           if (simple_name->id == "string") // !?
              result = true;
       }
    }
    return result;
}

int get_type_number (CmmExpr * expr)
{
   int inx = unknownInx;
   // assert (expr != nullptr);
   if (expr != nullptr && expr->item_type != nullptr) // !?
   {
      if (CmmSimpleType * type = expr->item_type->toSimpleType ())
      {
         if (type->a_double)
         {
            inx = doubleInx;
         }
         else if (type->a_float)
         {
            inx = floatInx;
         }
         else if (type->a_long)
         {
            if (type->a_unsigned)
            {
               inx = unsignedLongInx;
            }
            else
            {
               inx = longInx;
            }
         }
         else if (type->a_int || type->a_short || type->a_wchar || type->a_char || type->a_bool)
         {
            if (type->a_unsigned)
            {
               inx = unsignedIntInx;
            }
            else
            {
               inx = intInx;
            }
         }
      }
      else if (CmmPointerDeclarator * type = expr->item_type->toPointerDeclarator ())
      {
          inx = pointerInx;
          if (CmmSimpleType * from = type->type_from != nullptr ? type->type_from->toSimpleType () : nullptr)
          {
              if (from->a_char)
                  inx = charPtrInx;
          }
      }
      else if (is_string (expr->item_type))
      {
         inx = stringInx;
      }
   }
   return inx;
}

/*************************** CMM INIT COMPILER ****************************/

CmmScope * CmmInitCompiler::openSearchOnlyScope (CmmDecl * decl)
{
   CmmScope * result = new CmmScope;
   CmmScope * src = decl->toScope ();
   if (src != nullptr)
      result->item_dict = src->item_dict; // !?
   result->search_only = true;
   // cout << "OPENING " << decl->item_qual << endl;
   openScope (result);
   return result;
}

CmmClass * CmmInitCompiler::openAccessScope (CmmSimpleDecl * access_var, CmmExpr * access_expr)
{
   assert (access_var != nullptr || access_expr != nullptr);
   
   CmmType * type;
   if (access_var != nullptr)
      type = access_var->item_type;
   else
      type = access_expr->item_type;
      
   bool arrow = false;
   if (CmmPointerDeclarator * pointer_type = convPointerDeclarator (type))
   {
      type = pointer_type->type_from;
      arrow = true;
   }
   
   CmmClass * result_cls = nullptr;

   if (type != nullptr)
   {
       CmmKind kind = type->kind;
       if (kind == classDecl /* || kind == enumDecl || kind == typedefDecl */ )
       {
          result_cls = type->toClass ();
       }
   }
   
   if (result_cls != nullptr)
   {
      CmmScope * scope = openSearchOnlyScope (result_cls);
      scope->owner_var = access_var;
      scope->owner_expr = access_expr;
      scope->owner_arrow = arrow;
      scope->owner_cls = result_cls;
      
      string name = "";
      if (access_var != nullptr)
         name = result_cls->item_qual;
      name = "(access " + name + ")";
            
      registerScope (display.top (), name, scope); // !?
      openCompletion (result_cls, /* outside = */ true);
   }

   return result_cls;
}

void CmmInitCompiler::custom_simple_item (CmmSimpleDecl * simple_item)
{
   if (!simple_item->is_function)
      variable_initialization (simple_item);
}

void CmmInitCompiler::variable_initialization (CmmSimpleDecl * simple_item)
{
   CmmSimpleDecl * var = simple_item;
   CmmType * type = var->item_type;
   if (type != nullptr)
   {
      if (CmmSimpleType * simple_type = type->toSimpleType ())
      {
         if (simple_type->a_bool)
         {
            var->alt_init = "<false>";
         }
         if (simple_type->a_char || simple_type->a_wchar)
         {
            var->alt_init = "<char_zero>";
         }
         if (simple_type->a_short || simple_type->a_int || simple_type->a_long)
         {
            var->alt_init = "<zero>";
         }
         if (simple_type->a_float)
         {
            var->alt_init = "<float_zero>";
         }
         if (simple_type->a_double)
         {
            var->alt_init = "<double_zero>";
         }
      }
      if (CmmSimpleName * name_type = type->toSimpleName ())
      {
         if (name_type->id == "string")
         {
            var->alt_init = "<empty_string>";
         }
      }

      if (var->alt_init == "")
      {
         if (type->toPointerDeclarator ())
         {
            if (var->init == nullptr)
            {
               var->alt_init = "<null>";
            }
         }
      }
   }
}

void CmmInitCompiler::custom_open_function (CmmSimpleDecl * simple_item)
{
   // konstruktor neni promenna s blokem (odlozene telo: item_type uz je znamy)
   if (!simple_item->is_function && ! constructor_node (simple_item))
   {
      // variable declaration with initialization block
      open_variable_init_block (simple_item);
   }
}

void CmmInitCompiler::custom_close_function (CmmSimpleDecl * simple_item)
{
   if (!simple_item->is_function && ! constructor_node (simple_item))
      close_variable_init_block (simple_item);
}


void CmmInitCompiler::open_variable_init_block (CmmSimpleDecl * simple_item)
{
   simple_item->with_decl = openAccessScope (simple_item, nullptr);
   if (simple_item->with_decl != nullptr)
   {
      openCompletion (simple_item->with_decl, /* outside = */ true);
   }
   else if (simple_item->item_type != nullptr)
   {
      // int box { int inner; } - the block would be an anonymous scope without an owner
      // (docs/owner-blocks.md 3.2)
      error ("Block after variable " + simple_item->item_name + " requires a class type (or a pointer to a class)");
   }
}

void CmmInitCompiler::close_variable_init_block (CmmSimpleDecl * simple_item)
{
   if (simple_item->with_decl != nullptr)
   {
      closeCompletion (simple_item->with_decl, /* outside = */ true);
      closeScope ();
   }
   place_variable (simple_item);
}

void CmmInitCompiler::place_variable (CmmSimpleDecl * var)
{
}

void CmmInitCompiler::custom_open_with_stat (CmmWithStat *stat)
{
   CmmClass * cls = get_class ();
   if (cls != nullptr)
      cls->init_list.add (stat);
   CmmExpr * expr = stat->inner_expr;

   stat->with_decl = openAccessScope (nullptr, expr);
   if (stat->with_decl  != nullptr)
   {
      openCompletion (stat->with_decl, /* outside = */ true);
   }
}

void CmmInitCompiler::custom_close_with_stat (CmmWithStat * stat)
{
   copy_location (stat, stat->inner_expr);
   if (stat->with_decl != nullptr)
   {
      closeScope ();
      closeCompletion (stat->with_decl, /* outside = */ true);
   }
}

CLOSE_NAMESPACE

/* kate: indent-width 1; show-tabs true; replace-tabs true; remove-trailing-spaces all */
