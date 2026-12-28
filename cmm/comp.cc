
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

#include "comp-impl.h"
#include <ctype.h>   // isalpha, isalnum (the C of cmm --c needs the declaration)

OPEN_NAMESPACE

/* cecko: typ za referenci (T & x => T) */
CmmType * strip_reference (CmmType * type)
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
CmmCompiler * cmm_nested_parent = nullptr;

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
   header_parser = false;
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
   attr_head = 0;
   attr_head_name = "";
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
   tpl_root = nullptr;
   tpl_spec_decl = nullptr;
   tpl_extern_pending = false;
   tpl_extern = false;
   tpl_explicit_count = 0;
   tpl_partial_count = 0;
   tpl_depth = 0;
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
   if (cmm_c_source () && item->toSimpleDecl () != nullptr &&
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
   if (cmm_c_source () && item->toClass () != nullptr &&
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

/* the classes among the members of a class (for the anonymous ones of searchScope), kept while
   the list of members ends with the same item (before: every name not found in a class went
   through all its members) - an anonymous class is only added at the end; hoist_class moves
   only classes with a name */
class MemberClasses
{
public:
   CmmItem * last_seen;
   Sequence <CmmClass *> list;
   MemberClasses () : last_seen (nullptr) { }
};

static Dictionary <CmmClass *, MemberClasses *> member_classes_index;

static Sequence <CmmClass *> * member_classes (CmmClass * ac)
{
   MemberClasses * mc = nullptr;
   if (member_classes_index.contains (ac)) mc = member_classes_index.get (ac);
   if (mc == nullptr || mc->last_seen != ac->members->last)
   {
      mc = new MemberClasses;
      mc->last_seen = ac->members->last;
      for (CmmItem * item = ac->members->first; item != nullptr; item = item->next)
         if (CmmClass * inner = item->toClass ()) mc->list.add (inner);
      member_classes_index.store (ac, mc);
   }
   return & mc->list;
}

CmmDecl * CmmCompiler::searchScope (CmmScope * scope, string name)
{
   CmmDecl * result = scope->item_dict.get (name);
  
   // --lib-headers: a member of an anonymous union or struct of the class (union { QListData p;
   // Data * d; }; of QList <T>) is a member of the class
   if (result == nullptr && cmm_lib_main != "" && scope->kind == classDecl && search_depth < 50)
      if (CmmClass * ac = scope->toClass ())
         if (ac->members != nullptr)
         {
            Sequence <CmmClass *> * inners = member_classes (ac);
            for (int k = 0; k < inners->size () && result == nullptr; k ++)
            {
               CmmClass * inner = inners->get (k);
               if (inner->item_name == "" && inner->members != nullptr && ! cmm_lib_named_member.contains (inner))
               {
                  search_depth ++;
                  result = searchScope (inner, name);
                  search_depth --;
               }
            }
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

   // owner block: a member of the class of the owner that the block cannot use (private or
   // protected, QWidget::data) does not hide a name of the class the block is written in
   // (tests/t-examples/window.t: value = data->size; with Item * data in the class)
   if (result != nullptr && scope->search_only && scope->owner_cls != nullptr && search_depth == 0 &&
       ! owner_member_public (result))
      result = nullptr;

   if (cmm_app_track && result != nullptr && result->item_unit != 0) cmm_app_hit (result->item_unit);   // cmm --dcl
   return result;
}

/* is the member a public one: the sections of the class it is declared in are walked (the
   declarations do not remember their access); a declaration that is not found among the
   members (int a, b; a generated one) counts as public */
bool CmmCompiler::owner_member_public (CmmDecl * decl)
{
   CmmClass * cls = decl->item_context != nullptr ? decl->item_context->toClass () : nullptr;
   if (cls == nullptr || cls->members == nullptr) return true;
   bool is_public = (cls->style != classStyle);
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
   {
      if (item->kind == visibilityKind)
         is_public = (item->toMemberVisibility ()->access == publicAccess);
      else if (item == decl)
         return is_public;
   }
   return true;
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
         // (for every library header since 2026-12-26; before only for the headers of libstdc++
         // itself. QHashNode <Key, QHashDummyValue> of QSet <T> has no member value, as in the
         // library of Qt - the general template gave a node 8 bytes longer.)
         if (cmm_lib_main != "" && cmm_imacros != "" && cls->template_decl != nullptr && lib_spec_args.contains (cls) &&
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
      // --basic: a class made from the factory or the symbols, and now its header is read
      // (the definition of the class - not class X; of a header)
      if (prev_cls->members != nullptr && cmm_sw.foreign_symbols && cmm_lib_file (cls->src_file) &&
          prev_cls->item_context == display.top () && (isSymbol (LBRACE) || isSymbol (COLON) || tokenTxt == "final"))
         foreign_forward (prev_cls);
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
   qt_signals_on = false;
   qt_signals_pending = false;
   if (attr_head != 0)
   {
      if (cls->item_name == attr_head_name)
      {
         if (attr_head & 1) cmm_class_packed.store (cls, true);
         if (attr_head / 2 > 0) cmm_class_aligned.store (cls, attr_head / 2);
      }
      attr_head = 0;
   }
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
         if (func_depth == 0 && extern_cpp_depth == 0 && ! in_template_pattern ())
            parser_lower_later (f, 0);   // (a member made here: lowered after the parse, S2 - S3)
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
   parser_check_imported (cls);   // (without --import-classes: no class of C++)
   attr_class = cls;   // (the token is }: __attribute__ ((packed)) may follow it)
   // a class outside of functions and of other classes, not in extern "C++": for the pass
   // nested-classes (docs/single-pass.md S6)
   if (class_stack.size () == 1 && func_depth == 0 && extern_cpp_depth == 0)
      parser_class_read (cls);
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
   if (func_depth == 0 && extern_cpp_depth == 0 && ! in_template_pattern ())
      parser_lower_later (cls, 1);   // the implicit construction, after the parse (S2 - S3)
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
   // (in a function: the class goes to the top level - lowered after the parse with its members,
   //  as the declarations of the top level; outside of functions on_close_class wrote it down)
   if (cls != nullptr && func_depth > 0 && extern_cpp_depth == 0 && ! in_template_pattern ())
   {
      parser_lower_later (cls, 1);
      if (cls->members != nullptr)
         for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
            if (item->toSimpleDecl () != nullptr) parser_lower_later (item, 0);
   }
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
void error_at_place (string msg, string file_name, int line, int column)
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
   if (func_depth == 0 && class_stack.size () == 0)
      parser_global_read (simple_item);   // main and the global variables for global-inits (S6)
   // (not a parameter: on_parameter_item - the walk lowered the parameters with their function)
   if (func_depth == 0 && param_depth == 0 && extern_cpp_depth == 0 && ! in_template_pattern ())
      parser_lower_later (simple_item, 0);   // lowered after the parse, unless its body is lowered (S2 - S3)
   if (simple_item->init != nullptr && simple_item->init->value != nullptr)
      tpl_value_parts (simple_item->init->value);   // T p = f <T>; (S7)
   range_auto_type (simple_item);   // for (x : s) => __cm_auto & cm_r1 = s; - trida podle typu s
   convert_conversion_decl (simple_item);   // operator T () => T operator_conv_<kod> ()
   if (lib_decl_depth == 0)   // (library header: the pointer to a member stays - size of the member, cpp-lib.cc)
      simple_item->declarator = fix_member_pointer (simple_item->declarator);   // int (T::*mf) (int)
   CmmItem * type_spec = simple_item->type_spec;
   
   CmmDeclarator * declarator = simple_item->declarator;

   // a source of C: struct T data [32] = {0}; outside of a function - an array of structures
   // filled with zeros, as without the initializer (the 0 is not the argument of a constructor)
   if (func_depth == 0 && cmm_c_source () &&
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
   parser_check_imported (simple_item);   // (without --import-classes: no wrapper cw_...)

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
   // (-fone-class, B5: nor for a class of the compiled source - its table is the one of C++)
   if (cls != nullptr && lib_decl_depth == 0 && ! (cmm_sw.one_class && cmm_lib_main != ""))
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
   if (cmm_c_source () && simple_item->is_function)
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
   // (a global variable of the source too, when it is not only declared: Dictionary <K, V>
   //  table; that no function of the unit names - the constructor and the destructor of the
   //  instance were missing at the link, cmm_lib_tpl_bodies of comp-lib.cc)
   bool global_object = func_depth == 0 && class_stack.size () == 0 && param_depth == 0 && ! is_func_decl (simple_item);
   if (tpl_extern_pending) global_object = false;   // (extern T x; - on_open_extern)
   if (cmm_lib_main != "" && cmm_imacros != "" && lib_decl_depth == 0 && (func_depth > 0 || global_object) && ! in_template_pattern () &&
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
   hook_open_function (simple_item);
   tpl_open_instance (simple_item);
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
      if (func_depth == 0 && lib_decl_depth > 0 && cmm_lib_main != "" && ! in_instance_text () && cmm_lib_kept.contains (simple_item) &&
          is_static_decl (simple_item) && cmm_lib_lazy_file (getTokenFileInx ()))
         lib_kept_program_body = true;
      // (the conditions of parser_lower_function at the close: the body can be lowered while it is read)
      // (main too: the initializers of the global variables that go to its start after the
      //  parse are lowered when they are put there - lower_global_inits, parser_lower_added)
      if (func_depth == 0 && ! in_template_pattern ())
         hook_stream_function (simple_item, extern_cpp_depth > 0);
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
   hook_close_function (simple_item);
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
   // the lowering of the function now (docs/single-pass.md S2 - S3): not a local function, not a
   // pattern of a template; main waits for the initializers of the global variables (global-inits)
   if ((simple_item->is_function || constructor_parameters (simple_item) != nullptr) && func_depth == 0 &&
       simple_item->body != nullptr && ! in_template_pattern () &&
       ! (simple_item->item_name == "main" && class_stack.size () == 0))
      parser_lower_function (simple_item, extern_cpp_depth > 0);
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
   // a parameter of the type of a function, int callback (void *, int) of krk_unpackIterable of
   // Kuroko: a pointer to the function - int (* callback) (void *, int)
   if (cmm_lib_main != "" && simple_item->declarator != nullptr)
      if (CmmFunctionDeclarator * fd = simple_item->declarator->toFunctionDeclarator ())
         if (fd->inner_declarator != nullptr && fd->inner_declarator->toBasicDeclarator () != nullptr)
         {
            CmmDeclarator * basic = fd->inner_declarator;
            CmmPointerDeclarator * pd = new CmmPointerDeclarator;
            pd->kind = pointerDeclarator;
            pd->src_file = basic->src_file; pd->src_line = basic->src_line; pd->src_col = basic->src_col;
            pd->inner_declarator = basic;
            CmmNestedDeclarator * nd = new CmmNestedDeclarator;
            nd->kind = nestedDeclarator;
            nd->src_file = basic->src_file; nd->src_line = basic->src_line; nd->src_col = basic->src_col;
            nd->inner_declarator = pd;
            fd->inner_declarator = nd;
         }
   // a parameter written as an array, const KrkValue argv [] of Kuroko: a pointer (argv ++ moves it)
   if (cmm_lib_main != "" && simple_item->declarator != nullptr)
      if (CmmArrayDeclarator * ad = simple_item->declarator->toArrayDeclarator ())
         if (ad->inner_declarator != nullptr && ad->inner_declarator->toBasicDeclarator () != nullptr)
         {
            CmmPointerDeclarator * pd = new CmmPointerDeclarator;
            pd->kind = pointerDeclarator;
            pd->src_file = ad->src_file; pd->src_line = ad->src_line; pd->src_col = ad->src_col;
            pd->inner_declarator = ad->inner_declarator;
            simple_item->declarator = pd;
         }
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
bool type_spec_const (CmmItem * expr)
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
   if (cmm_sw.foreign_symbols) parser_plain_expr (stat->inner_expr);   // --basic: a call as a statement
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
   hook_open_block (stat);
}

void CmmCompiler::on_close_compound_statement (CmmCompoundStat * stat)
{
   closeLocalScope ();
   hook_close_block (stat);
}

void CmmCompiler::on_open_if_statement (CmmIfStat * stat)
{
   openLocalScope (stat->cond);
   // if (a) s konverznim operatorem; at the hook of the head (it was at the
   // close): the head is complete before the statements inside are read (docs/lifetime-lowering.md 22.8)
   sema_conv_node (stat);
   hook_open_head (stat, stat_ahead ());
}

void CmmCompiler::on_close_if_statement (CmmIfStat * stat)
{
   closeLocalScope ();
   hook_close_head (stat);
}

void CmmCompiler::on_open_while_statement (CmmWhileStat * stat)
{
   openLocalScope (stat->cond);
   // podminka s konverznim operatorem (bod 7.7); at the hook of the head (it was at the
   // close): the head is complete before the statements inside are read (docs/lifetime-lowering.md 22.8)
   sema_conv_node (stat);
   hook_open_head (stat, stat_ahead ());
}

void CmmCompiler::on_close_while_statement (CmmWhileStat * stat)
{
   closeLocalScope ();
   hook_close_head (stat);
}

void CmmCompiler::on_open_for_statement (CmmForStat * stat)
{
   openLocalScope (stat->from_expr);
   if (cmm_sw.foreign_symbols) parser_plain_expr (stat->step_expr);   // --basic: a call whose result is not used
   // podminka s konverznim operatorem (bod 7.7); at the hook of the head (it was at the
   // close): the head is complete before the statements inside are read (docs/lifetime-lowering.md 22.8)
   sema_conv_node (stat);
   hook_open_head (stat, stat_ahead ());
}

void CmmCompiler::on_close_for_statement (CmmForStat * stat)
{
   closeLocalScope ();
   hook_close_head (stat);
}

void CmmCompiler::on_open_switch_statement (CmmSwitchStat * stat)
{
   openLocalScope (stat->cond);
   hook_open_head (stat, stat_ahead ());
}

void CmmCompiler::on_close_switch_statement (CmmSwitchStat * stat)
{
   closeLocalScope ();
   hook_close_head (stat);
}

/* a statement of a list is going to be read: the one before it is in the list (lower-lifetime.cc) */
void CmmCompiler::on_declaration (CmmItemSect * list)
{
   hook_statement (list, stat_ahead ());
}

void CmmCompiler::on_open_do_statement (CmmDoStat * stat)
{
   hook_open_head (stat, stat_ahead ());
}

void CmmCompiler::on_else_statement (CmmIfStat * stat)
{
   hook_else (stat, stat_ahead ());
}

/* the statement that starts at the current token: 1 a block, 2 a statement with a head that
   has a hook after it (if, while, for, switch; do: after the word), 0 another one */
int CmmCompiler::stat_ahead ()
{
   if (isSymbol (LBRACE)) return 1;
   if (isSymbol (KEYWORD_if) || isSymbol (KEYWORD_while) || isSymbol (KEYWORD_for) || isSymbol (KEYWORD_switch) ||
       isSymbol (KEYWORD_do)) return 2;
   return 0;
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
   bool kept = lib_kept_program_body && tpl_root == nullptr && func_depth > 0;
   // (and in the body of an instance of a function template of a header - qMetaTypeId <QColor> ()
   // names QMetaTypeId2 <QColor>::qt_metatype_id, a method of a full specialization)
   if (tpl_root != nullptr && func_depth > 0 && cmm_lib_main != "" && tpl_root->lib_lazy_live < 0) kept = true;
   CmmCompiler * names_root = tpl_root != nullptr ? tpl_root : this;
   names_root->lazy_names.add (simple_name);   // telo metody instance na pozadani   // id podle prejmenovane funkce (bod 7.4)
   // the names lib_lazy_run looks at, chosen now (before: it went through all the names and
   // skipped those of the headers - in a copy of cmm --dcl all the names of the shared headers)
   if (cmm_lib_main != "" && (kept || names_root->lib_lazy_live >= 0 || ! cmm_lib_file (simple_name->src_file)))
      names_root->lib_names.add (simple_name);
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
      // --basic: a class of the factory (not declared, or declared only by its name)
      if (cmm_sw.foreign_symbols && (decl == nullptr || (decl->toClass () != nullptr && complete_class (decl->toClass ())->members == nullptr)))
         if (CmmDecl * fd = foreign_name (id)) decl = fd;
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

      // ::x - the inner name is the global x too (it was bound alone before, to a local variable
      // or a member of the same name, and the generators write the inner name)
      if (qual_name->kind == globalName)
         if (CmmExpr * in = qual_name->toGlobalName ()->inner_name)
            if (in->kind == simpleName)
            {
               // (a global variable under a local one of the same name: the generator of C needs to know)
               CmmSimpleDecl * gv = decl->toSimpleDecl ();
               if (gv != nullptr && ! gv->is_function && func_depth > 0)
               {
                  CmmDecl * near = lookup (in->toSimpleName ()->id);
                  if (near != nullptr && near != decl && near->toSimpleDecl () != nullptr && ! is_field (near))
                     hidden_globals.store (gv, true);
               }
               in->item_decl = decl;
               in->item_type = qual_name->item_type;
               in->item_owner = nullptr;
            }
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
       if (right->item_decl == nullptr && cmm_sw.foreign_symbols)
          right->item_decl = foreign_member (scope, name, false);   // --basic: from the linked symbols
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
            if (decl == nullptr && cmm_sw.foreign_symbols)
               decl = foreign_member (left_scope, right_name->id, true);   // --basic: Class::f from the linked symbols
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
   tpl_value_parts (expr);   // reinterpret_cast <G> (f <T>) (S7)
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
            // a = b with objects: the value is the left side, an object of its class
            // ((s2 = s1).area () was "Unknown field area", c = b = a had no type to convert)
            if (kind == assignExpr && expr->item_type == nullptr && expr->left->item_type != nullptr &&
                ! is_pointer_type (expr->left->item_type) && class_of_type (expr->left->item_type) != nullptr)
               expr->item_type = expr->left->item_type;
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

CmmExpr * CmmCompiler::foreign_cast (CmmNewExpr * n, CmmExpr * value)
{
   return new_type_cast (n, value);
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
   The instance is made by on_new_expr, as for the other calls of function templates. */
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
      CmmClass * cls = new_class (n);   // (new T * [n]: pointers, no class)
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
      if (use_ast_templates () && tpl_call (call->toCallExpr (), nullptr))   // its instance now (S7)
      {
         // (the call is inside * (...): not the node of on_new_expr - as the walk after the
         //  parse did: the name of the instance, the conversions of the arguments)
         parser_overload_expr (call, nullptr);
         sema_call_args (call->toCallExpr ());
      }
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
      if (cmm_sw.foreign_symbols && e->kind == newExpr) e = foreign_new (e);   // --basic: a class made by a factory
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
      // ::f (x) is a call of the global f (the overloads are chosen as for f (x)); the inner
      // name alone can be bound to a member or a local variable of the same name
      // (until 2026-12-26 only with --lib-headers: --basic and the LLVM back end did not know the call)
      if (CmmCallExpr * call = e->toCallExpr ())
         if (call->left != nullptr)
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
      CmmExpr * before_ops = e;
      e = parser_operator_expr (e, func);   // a + b => a.operator_add (b), int (x) => (int) x
      // x .* pm => cm_member_at <...> (...): a call of a function template made by the rewrite -
      // its instance now, as for a call in the text (docs/single-pass.md S7)
      if (e != before_ops && use_ast_templates ())
         if (CmmCallExpr * call = e->toCallExpr ())
            tpl_call (call, nullptr);
      tpl_value_parts (e);                  // f <T> as a value among the operands (S7)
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
         CmmClass * made_class = nullptr;   // (the expression new T has no type yet: the class it names)
         if (CmmNewExpr * ne = e->toNewExpr ())
            if (cmm_lib_main != "" && func != nullptr)
               made_class = new_class (ne);
         // (T <A> (...) as a temporary - Q_ARG (bool, on) is QArgument <bool> ("bool", on): the call
         // has no type yet, its name is bound to the instance of the class)
         if (CmmCallExpr * tc = e->toCallExpr ())
            if (cmm_lib_main != "" && func != nullptr && made_class == nullptr && tc->left != nullptr && tc->left->item_decl != nullptr)
               if (CmmClass * cc = tc->left->item_decl->toClass ())
                  made_class = cc;
         if (made_class != nullptr && ! lib_wanted_class_set.contains (made_class))
         {
            lib_wanted_class_set.store (made_class, true);
            lib_wanted_classes.add (made_class);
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
   hook_close_head (stat);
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
   tpl_value_parts (stat);   // return f <T>; (S7)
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
