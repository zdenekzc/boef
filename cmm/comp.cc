
/* comp.cc */

#include "comp.h"
#include "c2cpp.h"
#include "cmm-classes.h"   // pozdni pruchody: tridy, kody typu pro pretizeni
#include "cpp-common.h"    // resolve_cpp: vyber funkci trid C++ (Qt)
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

/* --------------------------------------------------------------------- */

#ifndef PYTHON_GRM
/* lexer (z cecko comp.cc): storeLocation, translate - gram CmmLexer.
   PYTHON_GRM (boef): storeLocation a translate generuje grm/cparser.py
   do cmm/cmm_parser.cpp (CmmParser : EnvInput prejima roli lexeru,
   CmmLexer je typedef CmmParser) - tento blok se neskompiluje, zustava
   jako reference na starou-gramovou cestu. */

/********************************* LEXER **********************************/

void CmmLexer::storeLocation (CmmBasic * loc)
{
   loc->src_file = getTokenFileInx ();
   loc->src_line = getTokenLine ();
   loc->src_col = getTokenCol ();
}

/* --------------------------------------------------------------------- */

void CmmLexer::translate ()
{
   switch (tokenKind)
   {
      case nameToken:
         symbol = keyword (tokenTxt);
         if (symbol == NONE)
            symbol = IDENT;
         break;

      case numberToken:
         symbol = NUMBER;
         break;

      case realToken:
         symbol = REAL_NUMBER;
         break;

      case charToken:
         symbol = CHAR_LITERAL;
         break;

      case stringToken:
         symbol = STRING_LITERAL;
         break;

      case separatorToken:
         #if 0
         if (tokenSym == '#')
         {
            symbol = DIRECTIVE; // !?

            string s = tokenTxt;
            // present->prev_comment = present;
            getToken ();

            while (TokenKind == spaceToken)
            {
               // present->prev_comment = present;
               getToken ();
            }
            // skip spaces, do not accumulate spaces into s variable

            while (TokenKind != eolToken && TokenKind != eofToken)
            {
               if (TokenKind == commentToken && ! comments)
                  s += " "; // !?
               else
                  s += tokenTxt;
               // present->prev_comment = present;
               getToken ();
            }

            present->prev_comment = present;

            tokenTxt = trim (s);
            // info ("directive " + s);
         }
         else
         #endif
         #if 0
         if (tokenSym == '`')
         {
            symbol = TEXT_LINE; // !?
            string s = tokenTxt;
            getToken ();

            while (tokenKind != eolToken && tokenKind != eofToken)
            {
               s += tokenTxt;
               getToken ();
            }

            tokenTxt = s;
         }
         else if (tokenSym == '$')
         {
            while (isDigit (inpCh))
            {
               tokenTxt += inpCh;
               nextCh ();
            }
            symbol = IDENT;
         }
         else
         #endif
         {
            symbol = delimiter ();
            if (symbol == NONE)
                error ("Unknown separator");
            tokenSym = 0;
          }
         break;

      #if 0
      case includeDirectiveToken:
         symbol = DIRECTIVE;
         tokenTxt = removeSuffix (tokenTxt, lf);
         // info ("directive " + tokenTxt);
         break ;
      #endif

      case eofToken:
         symbol = NONE;
         break ;

      default: ;
         error ("Unknown token");
   }

   // !?
   // if (symbol > TEXT_LINE)
   //       tokenTxt = ""; // clear identifier variable

   if (opt.showTokens)
      info ("read symbol=" + conv (symbol) + " : tokenKind=" + tokenKindToStr (tokenKind) + " : tokenTxt=" + tokenTxt);
}
#endif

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


void CmmCompiler::init_types ()
{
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
   search_depth = 0;
   allow_conversion = false;
   remember_destructor = false;
   remember_global = false;
   remember_leading = false;

   #if 0
      using_modern_cast = false;
      cast_import = false;
   #endif

   global_scope = new CmmNamespace ();
   global_scope->name =  "";
   display.push (global_scope);

   global_declarations = nullptr; // cecko: on_declaration_list testuje nullptr (CmmCompiler na zasobniku)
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
   }
}

void CmmCompiler::enterIntoScope (CmmScope * scope, CmmDecl * item)
{
   // cout << "ENTER " << item->name << " to " << scope->name << endl;
   scope->item_dict.store (item->item_name, item);
   scope->item_list.add (item);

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
   if (ns->item_name != "" && display.size () > 0)
   {
      CmmDecl * old = searchScope (display.top (), ns->item_name);
      if (old != nullptr && old != ns && old->toNamespace () != nullptr)
         reopened_namespace = old->toNamespace ();
   }
   if (reopened_namespace == nullptr)
      enter (ns);
   selectColor (ns, "namespaceColors");
   selectIcon (ns, "namespace");
   markDefn (ns);
}

void CmmCompiler::on_open_namespace (CmmNamespace * ns)
{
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
   return cls;
}

void CmmCompiler::on_class (CmmClass * cls)
{
   // cout << "ON CLASS " << cls->src_file << ", " << cls->src_line << endl;
   cls->item_name = cls->name;
   if (cls->item_name == "")
      return;   // cecko: typedef struct { ... } X; - jmeno a zapis v on_typedef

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

   // cecko: sablona tridy - Box <T> uz uvnitr jeji deklarace (metody QList <T> mid ())
   if (pending_template != nullptr)
   {
      cls->template_decl = pending_template;
      pending_template = nullptr;
   }
   enter (cls);
   selectColor (cls, "classColors");
   selectIcon (cls, "class");
   markDefn (cls);
}

void CmmCompiler::on_open_class (CmmClass * cls)
{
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
   
   openScope (cls);
   openCompletion (cls);
}

void CmmCompiler::on_close_class (CmmClass * cls)
{
   closeCompletion (cls);
   closeScope ();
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
            special = c->a_default || c->a_delete;
         else if (CmmSimpleDecl * d = item->toSimpleDecl ())
            special = d->init != nullptr && (d->init->a_default || d->init->a_delete);
         if (special) item->remove ();
         item = next;
      }
   }
   if (cls->members == nullptr && cls->full_class != nullptr && cls->full_class->members != nullptr &&
       cls->item_context != nullptr)
      cls->item_context->item_dict.store (cls->item_name, cls->full_class);
}

void CmmCompiler::on_member_initializer (CmmMemberInitializer * initializer)
{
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
   enter (decl);
   selectColor (decl, "enumColors");
   selectIcon (decl, "enum");
   markDefn (decl);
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
   closeCompletion (decl);
   closeScope ();
   // cecko: polozky vyctu jsou videt i v obklopujicim rozsahu (A::X, N::P, QEvent::EnabledChange)
   CmmScope * outer = nullptr;
   for (int inx = display.size () - 1; inx >= 0 && outer == nullptr; inx --)
      if (! display.get (inx)->search_only)
         outer = display.get (inx);
   // cecko: enum class - polozky jen kvalifikovane (E::x)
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

void CmmCompiler::on_typedef (CmmTypedef * decl)
{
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
         // (#include se preskakuje), string, Sequence, ... zna generator primo
      }
      else
      {
         error ("Namespace name expected");
      }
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
    CmmSimpleDecl * simple_decl = decl_list->last->toSimpleDecl ();
    if (simple_decl != nullptr)
    {
        CmmDeclSect * list = simple_decl->continue_block;
        
        if (list != nullptr)
        {
            if (list->first != nullptr && simple_decl->body != nullptr)
               error ("Multiple declaration with function body");
            
            CmmItem * item = list->first;
            while (item != nullptr)
            {
               CmmItem * next = item->next;
               item->remove ();
               simple_decl->insertAfter (item);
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
   bool opened = false;
   CmmName * name = get_declarator_name (decl->inner_declarator);
   if (name != nullptr && name->kind == compoundName)
   {
      CmmDecl * context = name->toCompoundName ()->left->item_decl;
      CmmClass * cls = context != nullptr ? context->toClass () : nullptr;
      if (cls != nullptr && cls != get_class ())
      {
         openScope (cls);
         opened = true;
      }
   }
   params_scope.add (opened);
}

void CmmCompiler::on_close_function_params (CmmFunctionDeclarator * decl)
{
   if (params_scope.size () == 0) return;
   bool opened = params_scope.last ();
   params_scope.pop ();
   if (opened) closeScope ();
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

void CmmCompiler::on_simple_item (CmmSimpleDecl * simple_item_base)
{
   // grm: parametr je spolecny predek (CmmBasic), hook se pouziva i pro CmmConstructorDecl;
   // vsechna volani jsou z pravidel typu CmmSimpleDecl
   CmmSimpleDecl * simple_item = simple_item_base->toSimpleDecl ();
   // cout << "ON SIMPLE ITEM " << endl;
   convert_conversion_decl (simple_item);   // operator T () => T operator_conv_<kod> ()
   simple_item->declarator = fix_member_pointer (simple_item->declarator);   // int (T::*mf) (int)
   CmmItem * type_spec = simple_item->type_spec;
   
   CmmDeclarator * declarator = simple_item->declarator;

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

   // name and source location
   clear_declarator (declarator);
   copy_declarator_name (simple_item, declarator);
   copy_declarator_location (simple_item, declarator);

   CmmName * qual_name = nullptr;
   if (type_spec->constructor_flag || type_spec->destructor_flag)
   {
      qual_name = simple_item->type_spec->toName();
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
            
         }
      }
   }

   // type
   simple_item->item_type = declared_type (simple_item->type_spec, declarator);
   if (CmmType * deduced = auto_type (simple_item))
      simple_item->item_type = deduced;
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

   // enter identifier into scope
   if (simple_item->item_origin != nullptr)
      openScope (simple_item->item_origin);
   
   if (! parameter_item)
      enter (simple_item); // cecko: parametr sem ne - prepsal by globalni promennou se stejnym jmenem
   custom_attributes (simple_item);
   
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
   if (cls != nullptr)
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

void CmmCompiler::on_open_function (CmmSimpleDecl * simple_item_base)
{
   // grm: parametr je spolecny predek (CmmBasic), hook se pouziva i pro CmmConstructorDecl;
   // vsechna volani jsou z pravidel typu CmmSimpleDecl
   CmmSimpleDecl * simple_item = simple_item_base->toSimpleDecl ();
   // cecko: i konstruktor (parametry jsou v jeho rozsahu - enter_parameter_list)
   if (simple_item->is_function || constructor_parameters (simple_item) != nullptr)
   {
      // function, not variable with initialization block

      // method: open class namespace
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
   if (simple_item->is_function || constructor_parameters (simple_item) != nullptr)
   {
      // function, not variable with initialization block

      closeCompletion (simple_item, /* outside = */ true);
      closeScope ();
      closeScope ();
      closeRegion ();
      
      if (simple_item->item_origin != nullptr)
         closeScope ();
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
                  kind == specialName; // cecko: konverzni operator operator T () (import.bin)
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

/* cecko: auto x = expr; auto & r = x; auto * p = &x; const auto x = ... => typ
   z inicializatoru (bez reference a const na nejvyssi urovni); bez inicializatoru
   nebo s neznamym typem vyrazu nullptr (zustane drivejsi typ) */
CmmType * CmmCompiler::auto_type (CmmSimpleDecl * decl)
{
   CmmItem * spec = decl->type_spec;
   while (spec != nullptr)
   {
      if (CmmDeclSpec * ds = spec->toDeclSpec ()) spec = ds->type_spec;
      else if (CmmConstSpecifier * c = spec->toConstSpecifier ()) spec = c->type_spec;
      else if (CmmVolatileSpecifier * v = spec->toVolatileSpecifier ()) spec = v->type_spec;
      else break;
   }
   CmmSimpleName * name = spec == nullptr ? nullptr : spec->toSimpleName ();
   if (name == nullptr || name->id != "auto" || name->item_decl != nullptr) return nullptr;
   if (decl->init == nullptr || decl->init->value == nullptr) return nullptr;
   CmmInitSimple * simple = decl->init->value->toInitSimple ();
   if (simple == nullptr || simple->inner_expr == nullptr) return nullptr;
   CmmExpr * value = simple->inner_expr;
   CmmType * t = strip_cv (value->item_type);
   if (CmmCallExpr * call = value->toCallExpr ())
      if (call->left != nullptr && call->left->type_flag)
         t = type_from_expr (call->left);   // auto s = string ("abc"); auto p = P (1, 2);
   if (t == nullptr) return nullptr;
   CmmDeclarator * d = decl->declarator;
   if (d != nullptr && d->kind == pointerDeclarator)
   {
      // auto * p = &x: typ vyrazu T * => auto je T
      CmmPointerDeclarator * p = t->toPointerDeclarator ();
      if (p == nullptr) return nullptr;
      t = p->type_from;
   }
   return get_declarator_type (t, d);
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
   closeLocalScope ();
}

void CmmCompiler::on_open_while_statement (CmmWhileStat * stat)
{
   openLocalScope (stat->cond);
}

void CmmCompiler::on_close_while_statement (CmmWhileStat * stat)
{
   closeLocalScope ();
}

void CmmCompiler::on_open_for_statement (CmmForStat * stat)
{
   openLocalScope (stat->from_expr);
}

void CmmCompiler::on_close_for_statement (CmmForStat * stat)
{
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
   // type cannot be left operand in binary expression
   return ! expr->type_flag;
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
}

void CmmCompiler::getToken ()
{
   CmmParser::getToken ();
   // cecko: override jen za deklaratorem funkce (f () const override); jinak jmeno
   //        (Qt 2 qstring.h: signed char override;)
   if (symbol == KEYWORD_override)
   {
      string prev = recent_token (0);
      if (prev != ")" && prev != "const" && prev != "noexcept" && prev != "volatile" && prev != "&" && prev != "&&")
         symbol = IDENT;
   }
   if (tok_hist.size () < 16)
      for (int i = tok_hist.size (); i < 16; i++) tok_hist.add ("");
   tok_hist.change (tok_pos % 16, tokenTxt);
   // ':' ternarniho operatoru (a ? b : int (x)) - ne navesti, bitove pole, public:, ctor init
   if (tok_cond.size () < 16)
      for (int i = tok_cond.size (); i < 16; i++) tok_cond.add (0);
   int cond = 0;
   if (tokenTxt == "?") cond_open ++;
   else if (tokenTxt == ":" && cond_open > 0) { cond = 1; cond_open --; }
   else if (tokenTxt == ";" || tokenTxt == "{" || tokenTxt == "}") cond_open = 0;
   tok_cond.change (tok_pos % 16, cond);
   tok_pos ++;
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
   if (p == ":" && k < tok_pos && tok_cond.get ((tok_pos - 1 - k) % 16) != 0)
      return true;   // a ? b : int (x) (Qt 2 qglobal.h qRound)
   if (p == "" || p == ";" || p == "{" || p == "}" || p == ":" || p == ")" || p == "<" ||
       p == ">" || p == "::" || p == "~" || p == "]")
      return false;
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
         // cecko: x = int (d) - pretypovani ve funkcnim zapisu (lower_operators => (int) d)
         if (expr->kind == simpleType && functional_cast_context ())
            result = true;
      }
      else if (isSymbol (DOT))
      {
         // class name . field name

         result = true;
      }
      else if (isSymbol (LBRACE) && (expr->kind == simpleName || expr->kind == compoundName ||
                                     expr->kind == templateName || expr->kind == simpleType) &&
               ! expr->constructor_flag && ! expr->destructor_flag)
      {
         // cecko: T {a, b} - docasny objekt (brace_call_expr)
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
   if (expr->constructor_flag)
      info ("is_constructor");

   if (expr->destructor_flag)
      info ("is_destructor");
   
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
   // cecko: template <class T> - T je uvnitr sablony typ (prvni pruchod sablon, cmm-classes.cc)
   #ifndef PYTHON_GRM
   // stack objektu vytvorenych parserem (with_stack): ten umi vygenerovat jen
   // gram v /abc/cecko (C++/CMini), grm v Pythonu ne - proto jen bez PYTHON_GRM
   if (stack.size () >= 2 && stack.get (stack.size () - 2)->kind == templateTypeParam)
      template_type_params.store (id, true);
   #endif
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
      // cout << "BASIC " << decl << endl;
      if (decl == nullptr)
          custom_unknown_name (simple_name, decl);
      if (decl == nullptr && template_type_params.contains (id))
          qual_name->type_flag = true;
      if (decl == nullptr && id == "auto")
          qual_name->type_flag = true;   // cecko: auto x = ...; for (auto i = 0; ...); auto * p (comp.cc auto_type)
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
      decl = qual_name->toTemplateName()->left->item_decl;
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
         info ("destructor_flag : " + get_class ()->item_name);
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
         info ("constructor_flag : " + cls->item_name);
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
   bool result = decl!= nullptr && decl->template_decl != nullptr;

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
   decl->inner_declaration->template_decl = decl;
   pending_template = nullptr;
}

void CmmCompiler::on_template_params (CmmTemplate * decl)
{
   pending_template = decl;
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
       
       if (CmmSimpleDecl * sim = arg->value->toSimpleDecl())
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
       info ("new template instance " + key);
       
       global_declarations->add (instance);
   }
   
   template_name->template_instance = template_instances.get (key);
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
               info ("compound constructor_flag : " + left_decl->item_name);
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
               info ("compound destructor_flag : " + left_decl->item_name);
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
      info ("remember_tilda");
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

/* cecko: typy vyrazu this, a [i], * p, & x (pristup k polozkam, volani metod) */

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
}

/* cecko: typ prvku Sequence <T> (inx 0) / Dictionary <K, V> (inx 1) */
CmmType * CmmCompiler::container_elem_type (CmmExpr * cont)
{
   if (cont == nullptr) return nullptr;
   if (CmmSubexprExpr * sub = cont->toSubexprExpr ()) return container_elem_type (sub->param);
   CmmDecl * decl = cont->item_decl;
   if (CmmAccessExpr * access = cont->toAccessExpr ())
      if (access->field_name->item_decl != nullptr)
         decl = access->field_name->item_decl;
   CmmSimpleDecl * simple = convSimpleDecl (decl);
   if (simple == nullptr) return nullptr;
   CmmItem * type = simple->type_spec;
   while (type != nullptr && (type->toDeclSpec () != nullptr || type->toConstSpecifier () != nullptr))
      type = type->toDeclSpec () != nullptr ? (CmmItem *) type->toDeclSpec ()->type_spec
                                            : (CmmItem *) type->toConstSpecifier ()->type_spec;
   CmmTemplateName * tn = type == nullptr ? nullptr : type->toTemplateName ();
   if (tn == nullptr || tn->template_args == nullptr) return nullptr;
   string name = get_simple_name (tn->left);
   int inx = name == "Sequence" ? 0 : name == "Dictionary" ? 1 : -1;
   if (inx < 0) return nullptr;
   CmmTemplateArg * arg = tn->template_args->first;
   for (int i = 0; i < inx && arg != nullptr; i++) arg = arg->next;
   if (arg == nullptr) return nullptr;
   if (CmmSimpleDecl * s = arg->value->toSimpleDecl ())
   {
      CmmType * t = type_from_expr (s->type_spec);
      if (s->declarator != nullptr && s->declarator->kind != emptyDeclarator)
         t = declared_type (s->type_spec, s->declarator);
      return t;
   }
   return type_from_expr (arg->value);
}

void CmmCompiler::on_index_expr (CmmIndexExpr * expr)
{
   if (CmmType * t = container_elem_type (expr->left))
   {
      copy_location (expr, expr->left);
      expr->item_type = t; // s [i], d [k]
      return;
   }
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

   // cecko: s.get (i), s.last (), d.get (k) - typ prvku kontejneru
   if (CmmAccessExpr * access = expr->left->toAccessExpr ())
   {
      string name = get_simple_name (access->field_name);
      if (name == "get" || name == "last" || name == "top")
         if (CmmType * t = container_elem_type (access->left))
            expr->item_type = t;
   }
      
   
   #if 0
   expr->left->call_func = true;
   #endif
   custom_call (expr);
}

void CmmCompiler::on_modern_cast_expr (CmmModernCastExpr * expr)
{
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
}

void CmmCompiler::on_dec_expr (CmmDecExpr * expr)
{
   mark_lvalue (expr->param);
   inc_dec_value (expr, expr->param, true, false);
}

void CmmCompiler::on_deref_expr (CmmDerefExpr * expr)
{
   CmmType * type = strip_reference (expr->param->item_type);
   if (type != nullptr && (type->kind == arrayDeclarator || type->kind == pointerDeclarator))
      expr->item_type = type->toDeclarator ()->type_from;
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
}

void CmmCompiler::on_minus_expr (CmmMinusExpr * expr)
{
}

void CmmCompiler::on_log_not_expr (CmmLogNotExpr * expr)
{
}

void CmmCompiler::on_sizeof_expr (CmmSizeofExpr * expr)
{
}

void CmmCompiler::on_allocation_expr (CmmNewExpr * expr)
{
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
      CmmKind kind = expr->kind;
      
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
      // !? binary_expr_value (expr);
   }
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
   if (!simple_item->is_function)
   {
      // variable declaration with initialization block
      open_variable_init_block (simple_item);
   }
}

void CmmInitCompiler::custom_close_function (CmmSimpleDecl * simple_item)
{
   if (!simple_item->is_function)
      close_variable_init_block (simple_item);
}


void CmmInitCompiler::open_variable_init_block (CmmSimpleDecl * simple_item)
{
   simple_item->with_decl = openAccessScope (simple_item, nullptr);
   if (simple_item->with_decl != nullptr)
   {
      openCompletion (simple_item->with_decl, /* outside = */ true);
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

/* ======================================================================

   Pozdni pruchody prvni faze (cmm_main.cc po precteni programu, pred generatory):
   jmena v telech metod ve tride, pretizene funkce

   ====================================================================== */

/* telo metody ve tride se cte driv nez pozdeji deklarovane polozky a metody tridy
   (comp.cc je jeste nezna) - nevyresena jmena se doplni podle clenu tridy a bazi */
class LateNames : public TreeIfc
{
public:
   CmmClass * cls;
   void add (string name, CmmBasic * value) override { visit (value); }
   void visit (CmmBasic * b)
   {
      if (b == nullptr) return;
      CmmAccessExpr * acc = b->toAccessExpr ();
      if (acc != nullptr)
         visit (acc->left);   // jmeno za . a -> se hleda ve tride leve strany (nize)
      else if (CmmSimpleName * n = b->toSimpleName ())
         if (n->item_decl == nullptr)
            for (CmmClass * c = cls; c != nullptr && n->item_decl == nullptr; c = base_class (c))
               if (c->members != nullptr)
                  for (CmmItem * item = c->members->first; item != nullptr; item = item->next)
                     if (item->item_name == n->id && item->toSimpleDecl () != nullptr)
                     {
                        n->item_decl = item->toSimpleDecl ();
                        n->item_type = item->toSimpleDecl ()->item_type;
                        break;
                     }
      // E::x, kde vycet / trida E je ve tride deklarovana az pozdeji (P () : side (Side::Left))
      if (CmmCompoundName * cn = b->toCompoundName ())
      {
         CmmSimpleName * ln = cn->left != nullptr ? cn->left->toSimpleName () : nullptr;
         CmmSimpleName * rn = cn->right != nullptr ? cn->right->toSimpleName () : nullptr;
         if (cn->item_decl == nullptr && ln != nullptr && rn != nullptr && ln->item_decl == nullptr)
            for (CmmClass * c = cls; c != nullptr && ln->item_decl == nullptr; c = base_class (c))
               if (c->members != nullptr)
                  for (CmmItem * item = c->members->first; item != nullptr; item = item->next)
                     if (item->item_name == ln->id && (item->toEnum () != nullptr || item->toClass () != nullptr))
                     {
                        CmmScope * scope = item->toScope ();
                        ln->item_decl = item->toDecl ();
                        if (scope->item_dict.contains (rn->id))
                        {
                           CmmDecl * d = scope->item_dict.get (rn->id);
                           rn->item_decl = d;
                           cn->item_decl = d;
                        }
                        break;
                     }
      }
      if (acc == nullptr)
         b->subitems (this);
      // p->x, o.f (): polozka tridy, jejiz typ comp.cc jeste neznal (jako field v comp.cc)
      if (CmmAccessExpr * access = b->toAccessExpr ())
         if (access->field_name != nullptr && access->field_name->item_decl == nullptr && access->left != nullptr)
         {
            CmmType * t = strip_ref (access->left->item_type);
            if (access->kind == ptrFieldExpr && t != nullptr && t->toPointerDeclarator () != nullptr)
               t = strip_ref (t->toPointerDeclarator ()->type_from);   // i const T *
            CmmClass * c = t != nullptr ? complete_class (t->toClass ()) : nullptr;
            string name = get_simple_name (access->field_name);
            for (; c != nullptr && access->field_name->item_decl == nullptr; c = base_class (c))
               if (c->members != nullptr)
                  for (CmmItem * item = c->members->first; item != nullptr; item = item->next)
                     if (item->item_name == name && item->toSimpleDecl () != nullptr)
                     {
                        access->field_name->item_decl = item->toSimpleDecl ();
                        access->field_name->item_type = item->toSimpleDecl ()->item_type;
                        access->item_decl = access->field_name->item_decl;
                        access->item_type = access->field_name->item_type;
                        break;
                     }
         }
      // volani pozdeji deklarovane metody: typ vysledku (jako on_call_expr v comp.cc)
      if (CmmCallExpr * call = b->toCallExpr ())
         if (call->item_type == nullptr && call->left != nullptr && call->left->item_type != nullptr)
            if (CmmFunctionDeclarator * f = call->left->item_type->toFunctionDeclarator ())
               call->item_type = f->type_from;
   }
};

void resolve_late_names (CmmBasic * item, CmmClass * cls)
{
   if (item == nullptr || cls == nullptr) return;
   LateNames late;
   late.cls = cls;
   late.visit (item);
}

/* vsechny tridy programu: tela metod a konstruktoru ve tride (i vnorene tridy) -
   jmena polozek a metod deklarovanych az za telem (comp.cc je jeste neznal);
   cmm_main.cc pred generatory (pasm, c2py, dump) */
static void resolve_class_late_names (CmmClass * cls)
{
   if (cls == nullptr || cls->members == nullptr) return;
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * d = item->toSimpleDecl ())
      {
         if (d->body != nullptr || d->is_constructor)
         {
            resolve_late_names (d->body, cls);   // telo (subitems deklarace ho neobsahuji)
            resolve_late_names (d, cls);         // inicializacni seznam konstruktoru
         }
      }
      else if (CmmClass * inner = item->toClass ())
         resolve_class_late_names (inner);
}

void resolve_program_late_names (CmmItemSect * list)
{
   if (list == nullptr) return;
   for (CmmItem * item = list->first; item != nullptr; item = item->next)
      if (CmmClass * cls = item->toClass ())
         resolve_class_late_names (cls);
      else if (CmmNamespace * ns = item->toNamespace ())
         resolve_program_late_names (ns->members);
      else if (CmmExtern * ext = item->toExtern ())
         resolve_program_late_names (ext->members);
      else if (CmmTypedef * td = item->toTypedef ())
         resolve_class_late_names (td->type_spec != nullptr ? td->type_spec->toClass () : nullptr);
}

/* ======================================================================

   Pretizene funkce (overloading)

   Po precteni programu (cmm_main.cc, pred generatory):
     1. funkce a metody se seskupi podle tridy (nebo prostoru) a jmena; ma-li skupina
        vic ruznych signatur, kazda pretizena funkce dostane jmeno podle typu parametru
        f__i, f__d, f__S, f__PKc ... (deklarace i definice stejne - oddeleny preklad);
        main, funkce z nahradnich hlavicek a z extern "C" se neprejmenovavaji
     2. u kazdeho volani se vybere nejlepsi funkce podle typu argumentu (jmeno
        a deklarace volane funkce se prepisou) - generatory volaji funkci podle jmena
     konstruktory: select_ctor (pocet a typy argumentu, jmena T_ctor, T_ctor_1 ...)

   ====================================================================== */

class OverloadGroup
{
public:
   string name;                          // puvodni jmeno
   string prefix;                        // prostor jmen (N_) - funkce N::f se nesmi stretnout s ::f
   Sequence <CmmSimpleDecl *> decls;     // vsechny deklarace a definice
   Sequence <CmmSimpleDecl *> repr;      // jedna deklarace za kazdou signaturu
   Sequence <string> sigs;
   bool fixed;                           // main, extern "C", nahradni hlavicka - jmeno se nemeni
   OverloadGroup () : fixed (false) { }
};

class OverloadSet;

/* volani pretizenych funkci: vyber podle typu argumentu (po synech - typy vnorenych
   volani jsou uz opravene); jmena odkazujici na prejmenovanou funkci (&f) */
class OverloadCalls : public TreeIfc
{
public:
   OverloadSet * set;
   Dictionary <CmmBasic *, bool> changed;   // vyraz s opravenym typem (volani)
   CmmSimpleDecl * cur_func;                // telo funkce (const metoda => const varianta pro this)
   OverloadCalls () : set (nullptr), cur_func (nullptr) { }
   void add (string name, CmmBasic * value) override { visit (value); }
   void visit (CmmBasic * b);
   void call (CmmCallExpr * call);
};

/* signatura pretizeni i s const metody (QArray: Iterator begin () a ConstIterator begin ()
   const - v C dve funkce T_begin__v a T_begin__v_K) */
static string ov_signature_k (CmmSimpleDecl * d)
{
   string sig = ov_signature (d);
   for (CmmDeclarator * dc = d->declarator; dc != nullptr; dc = dc->inner_declarator)
      if (CmmFunctionDeclarator * f = dc->toFunctionDeclarator ())
      {
         if (f->a_const && member_class (d) != nullptr) sig += "_K";
         break;
      }
   return sig;
}

static bool const_method (CmmSimpleDecl * d)
{
   if (d == nullptr) return false;
   for (CmmDeclarator * dc = d->declarator; dc != nullptr; dc = dc->inner_declarator)
      if (CmmFunctionDeclarator * f = dc->toFunctionDeclarator ()) return f->a_const;
   return false;
}

/* typ objektu je const (const T &, const T) */
static bool const_type (CmmType * t)
{
   for (int guard = 0; t != nullptr && guard < 20; guard ++)
   {
      if (t->toConstSpecifier () != nullptr) return true;
      if (CmmReferenceDeclarator * r = t->toReferenceDeclarator ()) { t = r->type_from; continue; }
      if (CmmDeclSpec * ds = t->toDeclSpec ()) { t = ds->type_spec; continue; }
      break;
   }
   return false;
}

class OverloadSet
{
public:
   Sequence <string> system_dirs;
   Dictionary <string, OverloadGroup *> groups;      // trida :: jmeno
   Sequence <OverloadGroup *> order;
   Dictionary <CmmSimpleDecl *, OverloadGroup *> group_of;

   bool system_item (CmmBasic * item)
   {
      string name = recallFileName (item->src_file);
      for (int i = 0; i < system_dirs.size (); i++)
      {
         string dir = system_dirs.get (i);
         if (name.length () > dir.length () && name.substr (0, dir.length ()) == dir) return true;
      }
      return false;
   }

   /* prostor jmen funkce (N:: nebo N::M::), i definice N::f mimo prostor */
   static string ns_path (CmmSimpleDecl * d)
   {
      string path = "";
      for (CmmScope * sc = d->item_context; sc != nullptr; sc = sc->item_context)
         if (CmmNamespace * ns = sc->toNamespace ())
         {
            if (ns->item_name != "") path = ns->item_name + "_" + path;
         }
         else break;
      return path;
   }

   void add_function (CmmSimpleDecl * d, bool fixed)
   {
      if (is_ctor_decl (d) || is_dtor_decl (d)) return;
      if (d->item_name == "") return;
      if (d->item_name.substr (0, 8) == "operator" && d->item_name.substr (0, 9) != "operator_") return;   // operator_add (lower_operators) se pretezuje
      CmmClass * cls = member_class (d);
      string prefix = cls != nullptr ? string ("") : ns_path (d);
      string key = prefix + (cls != nullptr ? cls->item_name : string ("")) + "::" + d->item_name;
      OverloadGroup * g = groups.get (key);
      if (g == nullptr)
      {
         g = new OverloadGroup;
         g->name = d->item_name;
         g->prefix = prefix;
         groups.store (key, g);
         order.add (g);
      }
      if (fixed || d->item_name == "main" || system_item (d)) g->fixed = true;
      g->decls.add (d);
      group_of.store (d, g);
      string sig = ov_signature_k (d);
      if (! g->sigs.contains (sig))
      {
         g->sigs.add (sig);
         g->repr.add (d);
      }
   }

   void collect_class (CmmClass * cls, bool fixed)
   {
      if (cls == nullptr || cls->members == nullptr) return;
      for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * d = item->toSimpleDecl ())
         {
            if (d->is_function || is_func_decl (d)) add_function (d, fixed);
         }
         else if (CmmClass * inner = item->toClass ())
            collect_class (inner, fixed);
   }

   void collect (CmmItemSect * list, bool fixed)
   {
      if (list == nullptr) return;
      for (CmmItem * item = list->first; item != nullptr; item = item->next)
         if (CmmClass * cls = item->toClass ())
            collect_class (cls, fixed);
         else if (CmmTypedef * td = item->toTypedef ())
            collect_class (td->type_spec != nullptr ? td->type_spec->toClass () : nullptr, fixed);
         else if (CmmNamespace * ns = item->toNamespace ())
            collect (ns->members, fixed);
         else if (CmmExtern * ext = item->toExtern ())
         {
            // extern "C" (jmena C) i extern "C++" (tridy Qt - pretizeni podle symbolu - cpp-common.cc)
            bool c = fixed || ext->language != "";
            collect (ext->members, c);
            if (ext->inner_declaration != nullptr)
               if (CmmSimpleDecl * d = ext->inner_declaration->toSimpleDecl ())
                  if (d->is_function || is_func_decl (d)) add_function (d, c);
         }
         else if (CmmSimpleDecl * d = item->toSimpleDecl ())
         {
            if (d->is_function || is_func_decl (d)) add_function (d, fixed);   // i T::f mimo tridu
         }
   }

   /* pretizene funkce dostanou jmeno podle signatury */
   void rename ()
   {
      for (int i = 0; i < order.size (); i++)
      {
         OverloadGroup * g = order.get (i);
         if (g->fixed || g->repr.size () < 2) continue;
         for (int k = 0; k < g->decls.size (); k++)
         {
            CmmSimpleDecl * d = g->decls.get (k);
            d->item_name = g->prefix + g->name + "_" + ov_signature_k (d);
            // jmeno v deklaratoru: f, T::f
            for (CmmDeclarator * dc = d->declarator; dc != nullptr; dc = dc->inner_declarator)
               if (CmmBasicDeclarator * b = dc->toBasicDeclarator ())
               {
                  CmmName * n = b->qual_name;
                  if (n != nullptr && n->toCompoundName () != nullptr) n = n->toCompoundName ()->right;
                  if (n != nullptr && n->toSimpleName () != nullptr) n->toSimpleName ()->id = d->item_name;
               }
         }
      }
   }

   /* nejlepsi funkce skupiny pro argumenty */
   /* want_const: objekt je const (pri shode skore T f () const pred T f ()) */
   CmmSimpleDecl * best (OverloadGroup * g, Sequence <CmmExpr *> & args, bool want_const = false)
   {
      CmmSimpleDecl * result = nullptr;
      int best_score = -1;
      for (int i = 0; i < g->repr.size (); i++)
      {
         CmmSimpleDecl * d = g->repr.get (i);
         int sc = ov_score (d, args);
         if (sc > best_score) { best_score = sc; result = d; }
         else if (sc == best_score && result != nullptr &&
                  const_method (d) == want_const && const_method (result) != want_const)
            result = d;   // QString: QChar at (uint) const / QCharRef at (uint)
      }
      return result;
   }
};

void OverloadCalls::visit (CmmBasic * b)
{
   if (b == nullptr) return;
   b->subitems (this);
   if (CmmSimpleDecl * d = b->toSimpleDecl ())
      if (d->body != nullptr)
      {
         CmmSimpleDecl * save = cur_func;
         cur_func = d;
         visit (d->body);
         cur_func = save;
      }
   if (CmmClass * cls = b->toClass ())
      if (cls->members != nullptr)
         for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
            visit (item);

   // f jako hodnota (&f, ukazatel na funkci): jmeno prejmenovane deklarace
   if (CmmSimpleName * n = b->toSimpleName ())
      if (CmmSimpleDecl * d = convSimpleDecl (n->item_decl))
         if (set->group_of.contains (d) && n->id != d->item_name && (d->is_function || is_func_decl (d)))
            n->id = d->item_name;

   if (CmmCallExpr * c = b->toCallExpr ())
      call (c);

   // typ aritmetickeho vyrazu s opravenym volanim (twice (1.5) * 2)
   if (CmmExpr * e = b->toExpr ())
   {
      CmmKind k = e->kind;
      if (k == subexprExpr && changed.contains (e->toSubexprExpr ()->param))
      {
         e->item_type = e->toSubexprExpr ()->param->item_type;
         changed.store (e, true);
      }
      else if (k == addExpr || k == subExpr || k == mulExpr || k == divExpr || k == modExpr)
      {
         CmmBinaryExpr * be = e->toBinaryExpr ();
         if (changed.contains (be->left) || changed.contains (be->right))
         {
            CmmType * lt = be->left->item_type;
            CmmType * rt = be->right->item_type;
            e->item_type = (rt != nullptr && ov_real (ov_code (rt, false))) ? rt : lt;
            changed.store (e, true);
         }
      }
   }
}

void OverloadCalls::call (CmmCallExpr * c)
{
   CmmExpr * left = c->left;
   CmmName * name = nullptr;
   CmmDecl * decl = nullptr;
   CmmAccessExpr * acc = left->toAccessExpr ();
   CmmCompoundName * cn = left->toCompoundName ();
   if (left->toSimpleName () != nullptr) { name = left->toSimpleName (); decl = left->item_decl; }
   else if (acc != nullptr)
   {
      name = acc->field_name;
      decl = acc->field_name != nullptr && acc->field_name->item_decl != nullptr ? acc->field_name->item_decl : acc->item_decl;
   }
   else if (cn != nullptr)
   {
      name = cn->right;
      decl = cn->item_decl != nullptr ? cn->item_decl : (cn->right != nullptr ? cn->right->item_decl : nullptr);
   }
   CmmSimpleDecl * d = convSimpleDecl (decl);
   if (d == nullptr || name == nullptr || ! set->group_of.contains (d)) return;
   OverloadGroup * g = set->group_of.get (d);
   if (g->repr.size () < 2 || g->fixed) return;   // extern "C++" (Qt), nahradni hlavicky - beze zmeny

   Sequence <CmmExpr *> args;
   for (CmmItem * a = c->param_list != nullptr ? c->param_list->first : nullptr; a != nullptr; a = a->next)
      if (CmmExpr * x = a->toExpr ())
         args.add (x);
   // objekt const: this v const metode, const T & ...
   bool want_const = false;
   if (acc != nullptr && acc->left != nullptr)
   {
      if (acc->left->kind == thisExpr) want_const = const_method (cur_func);
      else if (acc->kind == ptrFieldExpr)
      {
         CmmType * t = strip_type (acc->left->item_type);
         if (t != nullptr && t->toPointerDeclarator () != nullptr) want_const = const_type (t->toPointerDeclarator ()->type_from);
      }
      else want_const = const_type (acc->left->item_type);
   }
   else if (left->toSimpleName () != nullptr && member_class (d) != nullptr)
      want_const = const_method (cur_func);
   CmmSimpleDecl * best = set->best (g, args, want_const);
   if (best == nullptr) return;

   if (CmmSimpleName * sn = name->toSimpleName ()) sn->id = best->item_name;
   name->item_decl = best;
   name->item_type = best->item_type;
   left->item_decl = best;
   left->item_type = best->item_type;
   if (best->item_type != nullptr)
      if (CmmFunctionDeclarator * f = best->item_type->toFunctionDeclarator ())
      {
         c->item_type = f->type_from;
         changed.store (c, true);
      }
}

/* cmm_main.cc: po precteni programu, pred generatory */
void resolve_overloads (CmmItemSect * list, string system_dir)
{
   if (list == nullptr) return;
   OverloadSet set;
   if (system_dir != "") set.system_dirs.add (system_dir);
   set.collect (list, false);
   set.rename ();
   OverloadCalls calls;
   calls.set = &set;
   for (CmmItem * item = list->first; item != nullptr; item = item->next)
      calls.visit (item);
}

/* ======================================================================

   Typy vyrazu, ktere parser neurcil (drive infer_type v instr-asm.cc):
   (T) x a static_cast <T> (x) - cilovy typ, -x, ~x, ++x, (x) - typ
   operandu, !x - bool, ?: a aritmetika - double, je-li jeden z operandu double,
   o.f u objektu neznameho typu (dynamic_cast <T &> (x).f) - polozka podle jmena,
   volani pres ukazatel na funkci - typ vysledku z typu ukazatele.
   cmm_main.cc po resolve_overloads (typy volani uz opravene)

   ====================================================================== */

/* typ s deklaratory * a & (ptr - seznam z (T * &) x) */
static CmmType * typed_cast (CmmType * t, CmmPtrSpecifierSect * ptr)
{
   if (ptr != nullptr)
      for (CmmPtrSpecifier * p = ptr->first; p != nullptr; p = p->next)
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

/* polozka tridy cls (i baze) podle jmena */
static CmmSimpleDecl * field_by_name (CmmClass * cls, string name)
{
   for (; cls != nullptr; cls = base_class (cls))
      if (cls->members != nullptr)
         for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
            if (CmmSimpleDecl * d = item->toSimpleDecl ())
               if (d->item_name == name && (is_field (d) || is_static_field (d)))
                  return d;
   return nullptr;
}

static CmmSimpleType * bool_type ()
{
   static CmmSimpleType * t = nullptr;
   if (t == nullptr) { t = new CmmSimpleType; t->a_bool = true; }
   return t;
}

/* vsechny polozky vyctu programu podle jmena (i vycty ve tridach a funkcich) */
class EnumNames : public TreeIfc
{
public:
   Dictionary <string, CmmEnumItem *> items;
   void add (string name, CmmBasic * value) override { visit (value); }
   void visit (CmmBasic * b)
   {
      if (b == nullptr) return;
      if (CmmExtern * ext = b->toExtern ())
         if (ext->language == "C++" || ext->language == "\"C++\"")
            return;   // tridy C++ (Qt) - vycty resi cpp-common.cc, jmena by zakryla jmena C--
      if (CmmEnum * en = b->toEnum ())
         if (en->enum_items != nullptr)
            for (CmmEnumItem * it = en->enum_items->first; it != nullptr; it = it->next)
               items.store (it->item_name != "" ? it->item_name : it->name, it);
      b->subitems (this);
      if (CmmSimpleDecl * d = b->toSimpleDecl ())
         if (d->body != nullptr) visit (d->body);
      if (CmmClass * cls = b->toClass ())
         if (cls->members != nullptr)
            for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
               visit (item);
   }
};

class ExprTypes : public TreeIfc
{
public:
   EnumNames * enums;
   void add (string name, CmmBasic * value) override { visit (value); }
   void visit (CmmBasic * b)
   {
      if (b == nullptr) return;
      b->subitems (this);
      if (CmmSimpleDecl * d = b->toSimpleDecl ())
         if (d->body != nullptr) visit (d->body);
      if (CmmClass * cls = b->toClass ())
         if (cls->members != nullptr)
            for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
               visit (item);
      if (CmmExpr * e = b->toExpr ())
         infer (e);
   }
   void infer (CmmExpr * e);
};

/* typ celociselneho literalu jako v C: pripona u / l, jinak podle hodnoty (desitkovy
   int, long; sestnactkovy a osmickovy i unsigned) - parser dava vsem typ int */
static CmmSimpleType * literal_type (bool uns, bool lng)
{
   static CmmSimpleType * types [4] = { nullptr, nullptr, nullptr, nullptr };
   int inx = (uns ? 1 : 0) + (lng ? 2 : 0);
   if (types [inx] == nullptr)
   {
      CmmSimpleType * t = new CmmSimpleType;
      t->kind = simpleType;
      t->a_int = ! lng;
      t->a_long = lng;
      t->a_unsigned = uns;
      types [inx] = t;
   }
   return types [inx];
}

/* celociselny typ (char, short, int, long, bool, vycet): sirka v bajtech a unsigned */
static bool int_kind (CmmType * type, long & size, bool & uns)
{
   CmmType * t = strip_type (type);
   if (t == nullptr) return false;
   if (t->toEnum () != nullptr) { size = 4; uns = false; return true; }
   CmmSimpleType * st = t->toSimpleType ();
   if (st == nullptr || st->a_void || st->a_float || st->a_double || st->a_long_double) return false;
   size = c_type_size (t);
   uns = st->a_unsigned && ! st->a_bool;
   return true;
}

/* povyseni: char, short, bool, vycet => int; int, long beze zmeny (nullptr - neni cele cislo) */
static CmmType * promoted_int (CmmType * type)
{
   long size = 0;
   bool uns = false;
   if (! int_kind (type, size, uns)) return nullptr;
   if (size < 4) return literal_type (false, false);
   return literal_type (uns, size >= 8);
}

/* spolecny typ dvou celociselnych operandu (vetsi sirka; pri stejne sirce unsigned,
   je-li jeden z nich unsigned; long pojme kazdy unsigned int) */
static CmmType * common_int (CmmType * a, CmmType * b)
{
   long sa = 0, sb = 0;
   bool ua = false, ub = false;
   if (! int_kind (a, sa, ua) || ! int_kind (b, sb, ub)) return nullptr;
   if (sa < 4) { sa = 4; ua = false; }
   if (sb < 4) { sb = 4; ub = false; }
   if (sa == sb) return literal_type (ua || ub, sa >= 8);
   return sa > sb ? literal_type (ua, sa >= 8) : literal_type (ub, sb >= 8);
}

static CmmType * int_literal_type (string text)
{
   bool u = false, l = false;
   while (text.length () > 0)
   {
      char c = text [text.length () - 1];
      if (c == 'u' || c == 'U') u = true;
      else if (c == 'l' || c == 'L') l = true;
      else break;
      text = text.substr (0, text.length () - 1);
   }
   bool dec = ! (text.length () > 1 && text [0] == '0');   // 0x.., 0..
   unsigned long long v = strtoull (text.c_str (), nullptr, 0);
   if (! l && v <= 0x7FFFFFFFULL && ! u) return literal_type (false, false);   // int
   if (! l && v <= 0xFFFFFFFFULL && (u || ! dec)) return literal_type (true, false);   // unsigned
   if (v <= 0x7FFFFFFFFFFFFFFFULL && ! u) return literal_type (false, true);   // long
   return literal_type (true, true);   // unsigned long
}

void ExprTypes::infer (CmmExpr * e)
{
   CmmKind kind = e->kind;
   if (kind == intValue)
   {
      e->item_type = int_literal_type (e->toIntValue ()->value);
      return;
   }
   if (kind == simpleName && e->item_decl == nullptr)
   {
      // polozka vyctu, kterou parser nenasel (enum { A = 1, B = A + 1 } - A v inicializaci B)
      string id = e->toSimpleName ()->id;
      if (enums->items.contains (id))
      {
         CmmEnumItem * it = enums->items.get (id);
         e->item_decl = it;
         if (e->item_type == nullptr) e->item_type = it->item_type;
      }
      return;
   }
   if (kind == fieldExpr || kind == ptrFieldExpr)
   {
      // o.f, p->f: polozka, kterou parser nenavazal (dynamic_cast <T &> (x).f, ((T *) p)->f) -
      // podle jmena ve tride objektu
      CmmAccessExpr * access = e->toAccessExpr ();
      if (access->field_name == nullptr || access->left == nullptr) return;
      CmmDecl * decl = access->field_name->item_decl;
      if (decl == nullptr) decl = access->item_decl;
      if (decl == nullptr)
      {
         CmmType * t = access->left->item_type;
         CmmClass * cls = kind == ptrFieldExpr ? class_of_ptr (strip_type (t)) : class_of_type (t);
         if (kind == ptrFieldExpr && cls == nullptr) cls = class_of_ptr (t);
         decl = field_by_name (cls, get_simple_name (access->field_name));
         if (decl != nullptr)
         {
            access->field_name->item_decl = decl;
            access->item_decl = decl;
         }
      }
      if (e->item_type == nullptr)
         if (CmmSimpleDecl * f = convSimpleDecl (decl))
            if (! f->is_function) e->item_type = f->item_type;
      return;
   }
   if (kind == castExpr)
   {
      // (T) x, (T *) x: cilovy typ (i kdyz ho parser odhadl podle operandu)
      CmmCastExpr * c = e->toCastExpr ();
      CmmSubexprExpr * sub = c->left != nullptr ? c->left->toSubexprExpr () : nullptr;
      if (sub != nullptr && sub->param != nullptr)
      {
         CmmType * t = spec_type (sub->param);
         if (t != nullptr) e->item_type = typed_cast (t, sub->ptr);
      }
      return;
   }
   if (kind == modernCastExpr)
   {
      // static_cast <T> (x), dynamic_cast <T *> (p), dynamic_cast <T &> (x)
      CmmModernCastExpr * m = e->toModernCastExpr ();
      if (m->type != nullptr)
      {
         CmmType * t = spec_type (m->type->type_spec);
         for (CmmDeclarator * d = m->type->declarator; d != nullptr && t != nullptr; d = d->inner_declarator)
            if (d->kind == pointerDeclarator)
            {
               CmmPointerDeclarator * q = new CmmPointerDeclarator;
               q->type_from = t;
               t = q;
            }
            else if (d->kind == referenceDeclarator)
            {
               CmmReferenceDeclarator * r = new CmmReferenceDeclarator;
               r->type_from = t;
               t = r;
            }
         if (t != nullptr) e->item_type = t;
      }
      return;
   }
   if ((kind == addExpr || kind == subExpr) && e->item_type == nullptr)
   {
      // cecko: p + n, n + p, p - n - ukazatel (pole => ukazatel na prvek): (p + 1)->x
      CmmBinaryExpr * b = e->toBinaryExpr ();
      CmmType * lt = strip_type (b->left->item_type);
      CmmType * rt = strip_type (b->right->item_type);
      bool lp = lt != nullptr && (lt->toPointerDeclarator () != nullptr || lt->toArrayDeclarator () != nullptr);
      bool rp = rt != nullptr && (rt->toPointerDeclarator () != nullptr || rt->toArrayDeclarator () != nullptr);
      CmmType * pt = lp && ! rp ? lt : (rp && ! lp && kind == addExpr ? rt : nullptr);
      if (pt != nullptr)
      {
         if (CmmArrayDeclarator * a = pt->toArrayDeclarator ())
         {
            CmmPointerDeclarator * q = new CmmPointerDeclarator;
            q->type_from = a->type_from;
            pt = q;
         }
         e->item_type = pt;
         return;
      }
   }
   if (kind == addExpr || kind == subExpr || kind == mulExpr || kind == divExpr || kind == modExpr ||
       kind == bitAndExpr || kind == bitOrExpr || kind == bitXorExpr || kind == shlExpr || kind == shrExpr)
   {
      // cela cisla: obvykle aritmeticke prevody C (1ULL << n je unsigned long, u + 1 unsigned)
      CmmBinaryExpr * b = e->toBinaryExpr ();
      bool shift = kind == shlExpr || kind == shrExpr;
      CmmType * t = shift ? promoted_int (b->left->item_type) : common_int (b->left->item_type, b->right->item_type);
      if (t != nullptr)
      {
         e->item_type = t;
         return;
      }
   }
   if (kind == plusExpr || kind == minusExpr || kind == bitNotExpr)
   {
      // -x, ~x: povyseny typ operandu (~0u je unsigned, -c je int)
      CmmType * t = promoted_int (e->toUnaryExpr ()->param->item_type);
      if (t != nullptr)
      {
         e->item_type = t;
         return;
      }
   }
   if (kind == addExpr || kind == subExpr || kind == mulExpr || kind == divExpr)
   {
      // (double) i / 4: parser neznal typ pretypovani - vysledek double
      CmmBinaryExpr * b = e->toBinaryExpr ();
      if (! is_real_type (e->item_type) && (is_real_type (b->left->item_type) || is_real_type (b->right->item_type)))
      {
         if (is_real_type (b->left->item_type) && ! is_float_type (b->left->item_type)) e->item_type = b->left->item_type;
         else if (is_real_type (b->right->item_type)) e->item_type = b->right->item_type;
         else e->item_type = b->left->item_type;
      }
      return;
   }
   if (kind == condExpr)
   {
      CmmAssignmentExpr * c = e->toAssignmentExpr ();
      if (is_real_type (c->middle->item_type) && ! is_real_type (c->right->item_type)) e->item_type = c->middle->item_type;
      else if (is_real_type (c->right->item_type)) e->item_type = c->right->item_type;
      else if (e->item_type == nullptr) e->item_type = c->middle->item_type;
      return;
   }
   if (kind == derefExpr)
   {
      // * (int *) p: typ prvku podle (opraveneho) typu ukazatele
      CmmType * pt = strip_type (e->toDerefExpr ()->param->item_type);
      if (pt != nullptr && (pt->toPointerDeclarator () != nullptr || pt->toArrayDeclarator () != nullptr))
         e->item_type = pt->toDeclarator ()->type_from;
      return;
   }
   if (kind == subexprExpr)
   {
      // (x): typ vnitrniho vyrazu (i opraveny - (1ULL << n) je unsigned long)
      CmmExpr * p = e->toSubexprExpr ()->param;
      if (p != nullptr && p->item_type != nullptr && (e->toSubexprExpr ()->ptr == nullptr || e->toSubexprExpr ()->ptr->first == nullptr))
         e->item_type = p->item_type;
      else if (e->item_type == nullptr && p != nullptr)
         e->item_type = p->item_type;
      return;
   }
   if (e->item_type != nullptr) return;
   if (kind == plusExpr || kind == minusExpr || kind == bitNotExpr || kind == incExpr || kind == decExpr)
      e->item_type = e->toUnaryExpr ()->param->item_type;
   else if (kind == logNotExpr)
      e->item_type = bool_type ();
   else if (kind == postIncExpr || kind == postDecExpr)
      e->item_type = e->toPostfixExpr ()->left->item_type;
   else if (kind == callExpr)
   {
      // volani pres ukazatel na funkci: typ vysledku z typu ukazatele
      CmmExpr * fp = e->toCallExpr ()->left;
      while (fp != nullptr && (fp->kind == subexprExpr || fp->kind == derefExpr))
         fp = fp->kind == subexprExpr ? fp->toSubexprExpr ()->param : fp->toDerefExpr ()->param;
      if (fp == nullptr) return;
      CmmType * t = strip_type (fp->item_type);
      if (t == nullptr)
         if (CmmSimpleDecl * d = convSimpleDecl (fp->item_decl)) t = strip_type (d->item_type);
      if (t != nullptr && t->toPointerDeclarator () != nullptr) t = strip_type (t->toPointerDeclarator ()->type_from);
      if (t != nullptr && t->toFunctionDeclarator () != nullptr) e->item_type = t->toFunctionDeclarator ()->type_from;
   }
}

/* cmm_main.cc: po resolve_overloads, pred generatory */
void resolve_types (CmmItemSect * list)
{
   if (list == nullptr) return;
   EnumNames enums;
   for (CmmItem * item = list->first; item != nullptr; item = item->next)
      enums.visit (item);
   ExprTypes types;
   types.enums = &enums;
   for (CmmItem * item = list->first; item != nullptr; item = item->next)
      types.visit (item);
}

/* ======================================================================

   Implicitni hodnoty parametru z jine deklarace teze funkce (prototyp
   void f (int x = 1); a definice void f (int x) { ... }): parametr bez hodnoty
   dostane inicializaci z deklarace se stejnou tridou, jmenem a signaturou -
   generatory berou hodnotu jen z parametru volane deklarace (drive default_value
   v instr-asm.cc)

   ====================================================================== */

class FuncDecls : public TreeIfc
{
public:
   Sequence <CmmSimpleDecl *> decls;       // vsechny deklarace funkci
   Sequence <int> next;                    // dalsi deklarace teze skupiny (-1 = konec)
   Sequence <int> heads;                   // prvni deklarace kazde skupiny
   Dictionary <string, int> last;          // posledni deklarace skupiny podle klice
   void add (string name, CmmBasic * value) override { visit (value); }
   void visit (CmmBasic * b)
   {
      if (b == nullptr) return;
      if (CmmSimpleDecl * d = b->toSimpleDecl ())
         if (is_func_decl (d) && params_of (d) != nullptr)
         {
            CmmClass * cls = member_class (d);
            string key = (cls != nullptr ? cls->item_name : string ("")) + "::" + d->item_name + ov_signature (d);
            int inx = decls.size ();
            decls.add (d);
            next.add (-1);
            if (last.contains (key)) next [last.get (key)] = inx;
            else heads.add (inx);
            last.store (key, inx);
            return;   // telo funkce deklarace funkci neobsahuje
         }
      if (CmmClass * cls = b->toClass ())
      {
         if (cls->members != nullptr)
            for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
               visit (item);
         return;
      }
      if (CmmExtern * ext = b->toExtern ())
         if (ext->language == "C++" || ext->language == "\"C++\"")
            return;   // tridy C++ (Qt) - hodnoty maji deklarace z pluginu
      if (b->toNamespace () != nullptr || b->toExtern () != nullptr || b->toTypedef () != nullptr)
         b->subitems (this);
   }
};

static CmmSimpleDecl * nth_param (CmmSimpleDecl * f, int inx)
{
   int k = 0;
   for (CmmItem * p = params_of (f)->first; p != nullptr; p = p->next)
      if (CmmSimpleDecl * s = p->toSimpleDecl ())
      {
         if (is_void_param (s)) continue;
         if (k ++ == inx) return s;
      }
   return nullptr;
}

/* cmm_main.cc: po resolve_overloads (jmena pretizenych funkci uz podle signatury) */
void resolve_defaults (CmmItemSect * list)
{
   if (list == nullptr) return;
   FuncDecls funcs;
   for (CmmItem * item = list->first; item != nullptr; item = item->next)
      funcs.visit (item);
   for (int g = 0; g < funcs.heads.size (); g++)
   {
      int first = funcs.heads [g];
      if (funcs.next [first] < 0) continue;   // jedina deklarace
      int req;
      int cnt = param_count (funcs.decls [first], req);
      for (int i = 0; i < cnt; i++)
      {
         CmmInitializer * init = nullptr;
         for (int k = first; k >= 0 && init == nullptr; k = funcs.next [k])
         {
            CmmSimpleDecl * p = nth_param (funcs.decls [k], i);
            if (p != nullptr && p->init != nullptr) init = p->init;
         }
         if (init == nullptr) continue;
         for (int k = first; k >= 0; k = funcs.next [k])
         {
            CmmSimpleDecl * p = nth_param (funcs.decls [k], i);
            if (p != nullptr && p->init == nullptr) p->init = init;
         }
      }
   }
}

/* ======================================================================

   Tridy C++ (Qt): vyber pretizene funkce a operatoru (cpp-common.cc) pro kazde
   volani a operator - jednou, v kontextu tridy (implicitni this ve tride odvozene
   od Qt); vysledek je v uzlu (cpp_state, cpp_func, cpp_member) a typ vyrazu je typ
   vysledku vybrane funkce. Generator (instr-asm-cpp.inc) vyber jen cte.
   cmm_main.cc po resolve_types (typy argumentu)

   ====================================================================== */

class CppCalls : public TreeIfc
{
public:
   void add (string name, CmmBasic * value) override { visit (value); }
   void visit (CmmBasic * b)
   {
      if (b == nullptr) return;
      if (CmmExtern * ext = b->toExtern ())
         if (ext->language == "C++" || ext->language == "\"C++\"")
            return;   // deklarace trid C++
      if (CmmClass * cls = b->toClass ())
      {
         CmmClass * save = cpp_current_class;
         cpp_current_class = cls;
         if (cls->members != nullptr)
            for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
               visit (item);
         cpp_current_class = save;
         return;
      }
      if (CmmSimpleDecl * d = b->toSimpleDecl ())
         if (d->body != nullptr)
         {
            CmmClass * save = cpp_current_class;
            if (d->method_implementation || member_class (d) != nullptr) cpp_current_class = member_class (d);
            b->subitems (this);   // inicializacni seznam konstruktoru, parametry
            visit (d->body);
            cpp_current_class = save;
            return;
         }
      b->subitems (this);
      if (CmmCallExpr * call = b->toCallExpr ())
      {
         if (CmmSimpleDecl * f = cpp_resolve_common (call))
            if (CmmType * rt = decl_result_type (f)) call->item_type = rt;
      }
      else if (CmmBinaryExpr * be = b->toBinaryExpr ())
      {
         if (cpp_kind_op (be->kind) != "")
         {
            bool member = false;
            if (CmmSimpleDecl * f = cpp_resolve_op_common (be, member))
               if (CmmType * rt = decl_result_type (f)) be->item_type = rt;
         }
      }
   }
};

/* cmm_main.cc: po resolve_types, pred generatory */
void resolve_cpp (CmmItemSect * list)
{
   if (list == nullptr) return;
   cpp_scan_common (list);   // tridy C++ z extern "C++" (blok zustane)
   if (cpp_classes.size () == 0) return;
   CppCalls calls;
   CmmClass * save = cpp_current_class;
   cpp_current_class = nullptr;
   for (CmmItem * item = list->first; item != nullptr; item = item->next)
      calls.visit (item);
   cpp_current_class = save;
}

/* ======================================================================

   Konstruktory trid C--: vyber pretizeneho konstruktoru (find_ctor - pocet a typy
   argumentu) pro mista konstrukce v programu - promenna (T x; T x (a); T x = 5;),
   new T (...), docasny objekt T (...), baze a polozka v inicializacnim seznamu;
   volba je ve stromu (u prvniho argumentu, bez argumentu u tridy) a generatory
   ji ctou pres select_ctor. Mista, kde konstruktor neni, se tu nehlasi - chybu
   ohlasi generator jako drive (napr. T x = y je kopie, ne konstruktor).
   cmm_main.cc po resolve_cpp

   ====================================================================== */

/* trida C-- s konstruktory (ne std::string, kontejner, trida C++) */
static CmmClass * ctor_class_of (CmmType * type)
{
   CmmClass * cls = class_of_type (type);
   if (cls == nullptr || is_cpp_class (cls) || is_string_class (cls) || is_container_class (cls)) return nullptr;
   Sequence <CmmSimpleDecl *> ctors;
   constructors (cls, ctors);
   return ctors.size () > 0 ? cls : nullptr;
}

class CtorSites : public TreeIfc
{
public:
   CmmClass * cur_class;
   bool in_head;   // parametry funkce (implicitni hodnota string s = "x" zustava)
   CtorSites () : cur_class (nullptr), in_head (false) { }
   void add (string name, CmmBasic * value) override { visit (value); }
   void site (CmmClass * cls, Sequence <CmmExpr *> & args)
   {
      if (cls != nullptr) find_ctor (cls, args.size (), & args);
   }
   void visit (CmmBasic * b)
   {
      if (b == nullptr) return;
      if (CmmExtern * ext = b->toExtern ())
         if (ext->language == "C++" || ext->language == "\"C++\"")
            return;   // deklarace trid C++
      if (CmmClass * cls = b->toClass ())
      {
         // implicitni konstrukce (baze bez inicializatoru, polozky, pole, T x;)
         Sequence <CmmExpr *> none;
         site (ctor_class_of (cls), none);
         CmmClass * save = cur_class;
         cur_class = cls;
         if (cls->members != nullptr)
            for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
               visit (item);
         cur_class = save;
         return;
      }
      if (CmmSimpleDecl * d = b->toSimpleDecl ())
      {
         if (d->body != nullptr || d->is_constructor)
         {
            CmmClass * save = cur_class;
            if (d->method_implementation || member_class (d) != nullptr) cur_class = member_class (d);
            in_head = true;
            b->subitems (this);   // inicializacni seznam konstruktoru (a parametry)
            in_head = false;
            visit (d->body);
            cur_class = save;
            return;
         }
         variable (d);
         if (is_func_decl (d) || d->is_function)
         {
            in_head = true;   // prototyp: parametry
            b->subitems (this);
            in_head = false;
            return;
         }
      }
      b->subitems (this);
      if (CmmMemberInitializer * m = b->toMemberInitializer ())
         member (m);
      else if (CmmNewExpr * n = b->toNewExpr ())
      {
         if (n->type1 != nullptr && n->type1->type_spec != nullptr && (n->type1->ptr == nullptr || n->type1->ptr->first == nullptr) &&
             n->type1->first == nullptr)
         {
            Sequence <CmmExpr *> args;
            if (n->init_list != nullptr)
               for (CmmItem * a = n->init_list->first; a != nullptr; a = a->next)
                  if (CmmExpr * x = a->toExpr ()) args.add (x);
            site (ctor_class_of (spec_type (n->type1->type_spec)), args);
         }
      }
      else if (CmmCallExpr * call = b->toCallExpr ())
      {
         CmmExpr * left = call->left;
         if (left->kind == simpleName || left->kind == compoundName)
            if (CmmClass * cls = convClass (left->item_decl))
            {
               Sequence <CmmExpr *> args;
               for (CmmItem * a = call->param_list->first; a != nullptr; a = a->next)
                  if (CmmExpr * x = a->toExpr ()) args.add (x);
               site (ctor_class_of (cls), args);   // T (args) - docasny objekt
            }
      }
   }
   /* T x; T x (a, b); T x = 5; (T x = y a T x = { ... } nejsou volani konstruktoru) */
   void variable (CmmSimpleDecl * d)
   {
      if (d->is_function || is_func_decl (d) || d->item_type == nullptr) return;
      scalar_paren_init (d);
      if (is_ref_decl (d)) return;
      CmmClass * cls = ctor_class_of (d->item_type);
      if (cls == nullptr) return;
      if (d->init != nullptr && d->init->value != nullptr && d->init->value->toInitList () != nullptr) return;
      Sequence <CmmExpr *> args;
      for (int i = 0; i < d->construction_list.size (); i++)
         args.add (d->construction_list.get (i));
      if (CmmExpr * value = simple_init (d))
      {
         if (class_of_type (value->item_type) == cls)
         {
            // T x = y; - kopie; s uzivatelskym T (const T &) a y l-hodnotou => T x (y)
            if (d->construction_list.size () == 0 && is_lvalue_expr (value) && user_copy_ctor (cls) != nullptr)
            {
               d->construction_list.add (value);
               d->init = nullptr;
               args.add (value);
               site (cls, args);
            }
            return;
         }
         // cecko: T x = v; s jinym typem v (string s = "abc") - prevodni konstruktor => T x (v)
         if (d->construction_list.size () == 0 && ! in_head)
         {
            Sequence <CmmSimpleDecl *> ctors;
            constructors (cls, ctors);
            bool one = false;
            for (int i = 0; i < ctors.size (); i++)
            {
               int req;
               int cnt = param_count (ctors.get (i), req);
               if (cnt >= 1 && req <= 1) one = true;
            }
            if (one)
            {
               d->construction_list.add (value);
               d->init = nullptr;
            }
         }
         args.add (value);
      }
      site (cls, args);
   }
   /* trida ma uzivatelsky kopirovaci konstruktor T (const T &) / T (T &) - cmm-classes.cc */
   /* int n (5); bool b (x); T * p (q); T & r (x); - skalar (i ukazatel, reference)
      inicializovany v zavorkach => T x = hodnota (generatory pak resi jen jednu formu) */
   void scalar_paren_init (CmmSimpleDecl * d)
   {
      if (d->construction_list.size () != 1 || (d->init != nullptr && d->init->value != nullptr)) return;
      CmmType * t = d->item_type;
      if (! is_ref_decl (d))
      {
         if (class_of_type (t) != nullptr || is_string_type (t) || c_cont_kind (t) != "" || is_array_type (t)) return;
         CmmType * s = strip_type (t);
         if (s == nullptr || s->toClass () != nullptr) return;
      }
      CmmInitSimple * value = new CmmInitSimple;
      value->inner_expr = d->construction_list.get (0);
      CmmInitializer * init = new CmmInitializer;
      init->value = value;
      d->init = init;
      d->construction_list.clear ();
   }

   /* baze nebo polozka v inicializacnim seznamu konstruktoru */
   void member (CmmMemberInitializer * m)
   {
      if (cur_class == nullptr || m->simp_name == nullptr) return;
      Sequence <CmmExpr *> args;
      if (m->params != nullptr)
         for (CmmItem * a = m->params->first; a != nullptr; a = a->next)
            if (CmmExpr * x = a->toExpr ()) args.add (x);
      CmmClass * base = base_class (cur_class);
      if (base != nullptr && base->item_name == m->simp_name->id)
      {
         site (ctor_class_of (base), args);
         return;
      }
      if (CmmSimpleDecl * f = field_by_name (cur_class, m->simp_name->id))
         if (! is_ref_decl (f))
         {
            CmmClass * fc = ctor_class_of (f->item_type);
            if (fc != nullptr && ! (args.size () == 1 && class_of_type (args.get (0)->item_type) == fc))
               site (fc, args);
         }
   }
};

/* cmm_main.cc: po resolve_cpp, pred generatory */
void resolve_ctors (CmmItemSect * list)
{
   if (list == nullptr) return;
   CtorSites sites;
   for (CmmItem * item = list->first; item != nullptr; item = item->next)
      sites.visit (item);
}

/* ======================================================================

   Docasne objekty trid C-- ve vyrazech (T (args)): skryta promenna v novem bloku
   kolem prikazu - r = P (6); => { P cm_t1 (6); r = cm_t1; }, return P (i); =>
   { P cm_t1 (i); return cm_t1; } - destruktor hned po prikazu (konec celeho vyrazu
   v C++); T x = T (a); => T x (a); v deklaraci s jinym docasnym objektem se
   promenna vlozi pred deklaraci (zivot do konce bloku). Nevyhodnocovane casti
   (?:, prava strana && a ||) a podminky cyklu se neprepisuji.
   cmm_main.cc po resolve_program_late_names, pred resolve_overloads (T (a).m () - pretizena
   metoda), resolve_types a resolve_ctors

   ====================================================================== */

/* docasny objekt T (args) tridy C-- (ne C++, std::string, kontejner) */
static CmmClass * temp_class (CmmExpr * e)
{
   CmmCallExpr * call = e != nullptr ? e->toCallExpr () : nullptr;
   if (call == nullptr || call->left == nullptr) return nullptr;
   if (call->left->kind != simpleName && call->left->kind != compoundName) return nullptr;
   CmmClass * cls = complete_class (convClass (call->left->item_decl));
   if (cls == nullptr || is_cpp_class (cls) || is_string_class (cls) || is_container_class (cls)) return nullptr;
   return cls;
}

/* volani funkce vracejici objekt tridy C-- hodnotou (ne reference, ukazatel) */
static CmmClass * result_class (CmmCallExpr * call)
{
   CmmSimpleDecl * f = called_decl (call);
   if (f == nullptr || ! f->is_function) return nullptr;
   CmmType * rt = decl_result_type (f);
   if (rt == nullptr || rt->toReferenceDeclarator () != nullptr || is_pointer_type (rt)) return nullptr;
   CmmClass * cls = complete_class (class_of_type (rt));
   if (cls == nullptr || is_cpp_class (cls) || is_string_class (cls) || is_container_class (cls)) return nullptr;
   return cls;
}

static int temp_counter = 0;   // cislovani skrytych promennych cm_tN pres vsechny pruchody resolve_temps

class TempObjects
{
public:
   int counter;
   Sequence <CmmSimpleDecl *> pending;   // promenne pro prave zpracovavany prikaz
   TempObjects () : counter (temp_counter) { }
   ~TempObjects () { temp_counter = counter; }   // cecko: dalsi pruchod (resolve_conversions) pokracuje v cislovani

   /* T cm_tN (args); */
   CmmSimpleDecl * temp_var (CmmClass * cls, CmmCallExpr * call)
   {
      counter ++;
      string name = "cm_t" + IntToStr (counter);
      CmmSimpleDecl * d = new CmmSimpleDecl;
      d->item_name = name;
      d->item_type = cls;
      d->src_file = call->src_file; d->src_line = call->src_line; d->src_col = call->src_col;
      CmmSimpleName * ts = new CmmSimpleName;
      ts->id = cls->item_name;
      ts->item_decl = cls;
      ts->item_type = cls;
      ts->type_flag = true;
      d->type_spec = ts;
      CmmBasicDeclarator * bd = new CmmBasicDeclarator;
      CmmSimpleName * qn = new CmmSimpleName;
      qn->id = name;
      bd->qual_name = qn;
      d->declarator = bd;
      if (call->param_list != nullptr)
         for (CmmItem * a = call->param_list->first; a != nullptr; a = a->next)
            if (CmmExpr * x = a->toExpr ())
               d->construction_list.add (x);
      return d;
   }

   /* l-hodnota (promenna, prvek pole, polozka, *p, (x)) */
   static bool lvalue (CmmExpr * e)
   {
      for (int guard = 0; e != nullptr && guard < 100; guard ++)
      {
         CmmKind k = e->kind;
         if (k == simpleName || k == compoundName || k == indexExpr || k == fieldExpr || k == ptrFieldExpr ||
             k == derefExpr || k == thisExpr)
            return true;
         if (k == subexprExpr && e->toSubexprExpr ()->param != nullptr &&
             (e->toSubexprExpr ()->ptr == nullptr || e->toSubexprExpr ()->ptr->first == nullptr))
            e = e->toSubexprExpr ()->param;
         else if (CmmCallExpr * c = e->toCallExpr ())
         {
            CmmSimpleDecl * f = called_decl (c);   // funkce vracejici referenci
            return f != nullptr && returns_ref (f);
         }
         else if (k == assignExpr) return true;
         else return false;
      }
      return false;
   }

   /* f (21) pro f (const int & a): argument, ktery neni l-hodnota, do skryte promenne
      (int cm_tN = 21;) - generator predava adresu */
   void ref_args (CmmCallExpr * call)
   {
      CmmSimpleDecl * f = called_decl (call);
      CmmItemSect * params = f != nullptr ? params_of (f) : nullptr;
      if (params == nullptr || call->param_list == nullptr) return;
      CmmItem * p = params->first;
      for (CmmItem * a = call->param_list->first; a != nullptr && p != nullptr; a = a->next, p = p->next)
      {
         CmmSimpleDecl * pd = p->toSimpleDecl ();
         CmmExpr * x = a->toExpr ();
         if (pd == nullptr || x == nullptr || pd->item_type == nullptr) continue;
         if (pd->item_type->toReferenceDeclarator () == nullptr || lvalue (x)) continue;
         CmmType * t = strip_type (pd->item_type);
         if (t == nullptr) continue;
         bool scalar = t->toSimpleType () != nullptr && ! t->toSimpleType ()->a_void;
         if (! scalar && (t->kind == simpleName || t->kind == compoundName))
         {
            CmmType * st = ov_strip (t);
            scalar = st != nullptr && (st->toEnum () != nullptr || st->toSimpleType () != nullptr);
         }
         if (! scalar)
         {
            // cecko: objekt vraceny hodnotou pro referenci (t = words (2) => operator= (const T &)):
            // T cm_tN = f (); pred prikazem (vysledek se presune, destruktor po prikazu)
            CmmCallExpr * c = x->toCallExpr ();
            CmmClass * rc = c != nullptr ? result_class (c) : nullptr;
            if (rc == nullptr || class_of_type (t) != rc) continue;   // T (args) resi temp_class; string, ukazatele
            CmmSimpleDecl * d = temp_var (rc, c);
            d->construction_list.clear ();
            CmmInitSimple * v = new CmmInitSimple;
            v->inner_expr = x;
            CmmInitializer * init = new CmmInitializer;
            init->value = v;
            d->init = init;
            pending.add (d);
            CmmExpr * n = temp_name (d, x);
            x->insertBefore (n);
            x->remove ();
            a = n;
            continue;
         }
         counter ++;
         string name = "cm_t" + IntToStr (counter);
         CmmSimpleDecl * d = new CmmSimpleDecl;
         d->item_name = name;
         d->item_type = t;
         d->type_spec = t->toExpr ();
         d->src_file = x->src_file; d->src_line = x->src_line; d->src_col = x->src_col;
         CmmBasicDeclarator * bd = new CmmBasicDeclarator;
         CmmSimpleName * qn = new CmmSimpleName;
         qn->id = name;
         bd->qual_name = qn;
         d->declarator = bd;
         CmmInitSimple * v = new CmmInitSimple;
         v->inner_expr = x;
         CmmInitializer * init = new CmmInitializer;
         init->value = v;
         d->init = init;
         pending.add (d);
         CmmExpr * n = temp_name (d, x);
         x->insertBefore (n);
         x->remove ();
         a = n;
      }
   }

   /* jmeno promenne misto docasneho objektu */
   CmmExpr * temp_name (CmmSimpleDecl * d, CmmExpr * old)
   {
      CmmSimpleName * n = new CmmSimpleName;
      n->id = d->item_name;
      n->item_decl = d;
      n->item_type = d->item_type;
      n->src_file = old->src_file; n->src_line = old->src_line; n->src_col = old->src_col;
      return n;
   }

   /* vyraz e: docasne objekty (i vnorene - nejdriv argumenty) nahradit jmeny promennych */
   CmmExpr * expr (CmmExpr * e)
   {
      if (e == nullptr) return e;
      if (CmmCallExpr * call = e->toCallExpr ())
      {
         call->left = expr (call->left);
         list (call->param_list);
         ref_args (call);
         if (CmmClass * cls = temp_class (call))
         {
            CmmSimpleDecl * d = temp_var (cls, call);
            pending.add (d);
            return temp_name (d, call);
         }
         return e;
      }
      if (CmmIndexExpr * ix = e->toIndexExpr ())
      {
         ix->left = expr (ix->left);
         list (ix->param_list);
         return e;
      }
      if (CmmAccessExpr * acc = e->toAccessExpr ())
      {
         CmmExpr * old = acc->left;
         acc->left = expr (acc->left);
         CmmExpr * inner = acc->left;     // (f (...)).m () - i v zavorkach
         while (inner != nullptr && inner->kind == subexprExpr && inner->toSubexprExpr ()->param != nullptr &&
                (inner->toSubexprExpr ()->ptr == nullptr || inner->toSubexprExpr ()->ptr->first == nullptr))
            inner = inner->toSubexprExpr ()->param;
         if (acc->left == old && acc->kind == fieldExpr && inner != nullptr)
            if (CmmCallExpr * fc = inner->toCallExpr ())
               if (CmmClass * rc = result_class (fc))
               {
                  // f (...).m (), f (...).x: vysledek funkce objektem do promenne (adresa objektu)
                  CmmSimpleDecl * d = temp_var (rc, fc);
                  d->construction_list.clear ();
                  CmmInitSimple * v = new CmmInitSimple;
                  v->inner_expr = fc;
                  CmmInitializer * init = new CmmInitializer;
                  init->value = v;
                  d->init = init;
                  pending.add (d);
                  acc->left = temp_name (d, fc);
               }
         if (acc->left != old && acc->field_name != nullptr && acc->field_name->item_decl == nullptr)
         {
            // T (a).f, T (a).m (): clen tridy promenne (polozka i metoda, i v bazi)
            string name = get_simple_name (acc->field_name);
            for (CmmClass * c = complete_class (convClass (acc->left->item_type)); c != nullptr && acc->field_name->item_decl == nullptr;
                 c = base_class (c))
               if (c->members != nullptr)
                  for (CmmItem * item = c->members->first; item != nullptr; item = item->next)
                     if (CmmSimpleDecl * d = item->toSimpleDecl ())
                        if (d->item_name == name && ! is_ctor_decl (d))
                        {
                           acc->field_name->item_decl = d;
                           acc->field_name->item_type = d->item_type;
                           acc->item_decl = d;
                           acc->item_type = d->item_type;
                           break;
                        }
         }
         return e;
      }
      if (CmmPostfixExpr * pf = e->toPostfixExpr ())
      {
         pf->left = expr (pf->left);
         return e;
      }
      if (CmmSubexprExpr * sub = e->toSubexprExpr ())
      {
         if (sub->ptr == nullptr || sub->ptr->first == nullptr) sub->param = expr (sub->param);
         return e;
      }
      if (CmmCastExpr * c = e->toCastExpr ())
      {
         c->right = expr (c->right);
         return e;
      }
      if (e->kind == sizeofExpr || e->kind == newExpr || e->kind == deleteExpr || e->kind == modernCastExpr)
         return e;
      if (CmmUnaryExpr * u = e->toUnaryExpr ())
      {
         u->param = expr (u->param);
         return e;
      }
      if (CmmBinaryExpr * b = e->toBinaryExpr ())
      {
         b->left = expr (b->left);
         // ?: a prava strana && || se nemusi vyhodnotit - beze zmeny
         if (e->kind != condExpr && e->kind != logAndExpr && e->kind != logOrExpr)
            b->right = expr (b->right);
         return e;
      }
      return e;
   }

   void list (CmmItemSect * items)
   {
      if (items == nullptr) return;
      for (CmmItem * a = items->first; a != nullptr; a = a->next)
         if (CmmExpr * x = a->toExpr ())
         {
            CmmExpr * y = expr (x);
            if (y != x)
            {
               x->insertBefore (y);
               x->remove ();
               a = y;
            }
         }
   }

   /* prikaz s promennymi pending => { promenne; prikaz } */
   CmmItem * wrap (CmmItem * stat)
   {
      if (pending.size () == 0) return stat;
      CmmCompoundStat * block = new CmmCompoundStat;
      block->src_file = stat->src_file; block->src_line = stat->src_line; block->src_col = stat->src_col;
      block->body = new CmmItemSect;
      for (int i = 0; i < pending.size (); i++) block->body->add (pending [i]);
      pending.clear ();
      return block;
   }

   /* prikaz (stat v seznamu - in_list); vraci nahradu (blok - prikaz s v seznamu do nej
      prida block (), jinak uz je v nem) */
   CmmItem * stat (CmmItem * s, bool in_list)
   {
      CmmItem * r = stat_inner (s, in_list);
      if (r != s && ! in_list && r->toCompoundStat () != nullptr && s->toSimpleDecl () == nullptr)
         r->toCompoundStat ()->body->add (s);
      return r;
   }

   CmmItem * stat_inner (CmmItem * s, bool in_list)
   {
      if (s == nullptr) return s;
      if (CmmCompoundStat * c = s->toCompoundStat ())
      {
         block (c->body);
         return s;
      }
      if (CmmSimpleDecl * d = s->toSimpleDecl ())
      {
         if (d->is_function || d->body != nullptr) return s;
         // T x = T (a); => T x (a);
         CmmExpr * v = simple_init (d);
         CmmClass * tc = temp_class (v);
         if (tc != nullptr && tc == complete_class (class_of_type (d->item_type)) && ! is_ref_decl (d) &&
             d->construction_list.size () == 0)
         {
            CmmCallExpr * call = v->toCallExpr ();
            if (call->param_list != nullptr)
               for (CmmItem * a = call->param_list->first; a != nullptr; a = a->next)
                  if (CmmExpr * x = a->toExpr ()) d->construction_list.add (x);
            d->init = nullptr;
         }
         if (CmmExpr * value = simple_init (d))
         {
            CmmExpr * nv = expr (value);
            if (nv != value) d->init->value->toInitSimple ()->inner_expr = nv;
         }
         for (int i = 0; i < d->construction_list.size (); i++)
         {
            CmmExpr * x = d->construction_list.get (i);
            CmmExpr * y = expr (x);
            if (y != x) d->construction_list.change (i, y);
         }
         // promenne pred deklaraci (v seznamu), jinak beze zmeny
         if (pending.size () > 0 && in_list)
         {
            for (int i = 0; i < pending.size (); i++) s->insertBefore (pending [i]);
            pending.clear ();
         }
         pending.clear ();
         return s;
      }
      if (CmmSimpleStat * ss = s->toSimpleStat ())
      {
         ss->inner_expr = expr (ss->inner_expr);
         return wrap_stat (s);
      }
      if (CmmReturnStat * r = s->toReturnStat ())
      {
         r->return_expr = expr (r->return_expr);
         return wrap_stat (s);
      }
      if (CmmIfStat * i = s->toIfStat ())
      {
         i->then_stat = stat (i->then_stat, false);
         i->else_stat = stat (i->else_stat, false);
         CmmSimpleStat * cs = i->cond != nullptr ? i->cond->toSimpleStat () : nullptr;
         if (cs == nullptr) return s;
         cs->inner_expr = expr (cs->inner_expr);
         if (pending.size () == 0) return s;
         // docasne objekty se zrusi hned po podmince (pred telem):
         // { bool cm_cN; { T cm_t (...); cm_cN = podminka; } if (cm_cN) ... }
         counter ++;
         string cname = "cm_c" + IntToStr (counter);
         CmmSimpleDecl * cv = new CmmSimpleDecl;
         cv->item_name = cname;
         cv->src_file = s->src_file; cv->src_line = s->src_line; cv->src_col = s->src_col;
         CmmSimpleType * bt = new CmmSimpleType;
         bt->kind = simpleType;
         bt->a_bool = true;
         cv->type_spec = bt;
         cv->item_type = bt;
         CmmBasicDeclarator * bd = new CmmBasicDeclarator;
         CmmSimpleName * qn = new CmmSimpleName;
         qn->id = cname;
         bd->qual_name = qn;
         cv->declarator = bd;
         CmmAssignmentExpr * as = new CmmAssignmentExpr;
         as->kind = assignExpr;
         as->left = temp_name (cv, cs->inner_expr);
         as->right = cs->inner_expr;
         as->item_type = bt;
         CmmSimpleStat * st = new CmmSimpleStat;
         st->inner_expr = as;
         st->src_file = s->src_file; st->src_line = s->src_line; st->src_col = s->src_col;
         CmmItem * inner = wrap (st);   // { T cm_t (...); cm_cN = podminka; }
         inner->toCompoundStat ()->body->add (st);
         cs->inner_expr = temp_name (cv, cs->inner_expr);
         CmmCompoundStat * outer = new CmmCompoundStat;
         outer->src_file = s->src_file; outer->src_line = s->src_line; outer->src_col = s->src_col;
         outer->body = new CmmItemSect;
         outer->body->add (cv);
         outer->body->add (inner);
         return outer;   // block () prida if na konec
      }
      if (CmmWhileStat * w = s->toWhileStat ()) { w->body = stat (w->body, false); return s; }
      if (CmmDoStat * d = s->toDoStat ()) { d->body = stat (d->body, false); return s; }
      if (CmmForStat * f = s->toForStat ()) { f->body = stat (f->body, false); return s; }
      if (CmmSwitchStat * sw = s->toSwitchStat ()) { sw->body = stat (sw->body, false); return s; }
      return s;
   }

   /* { promenne; s } - s se presune do noveho bloku */
   CmmItem * wrap_stat (CmmItem * s)
   {
      if (pending.size () == 0) return s;
      CmmItem * block = wrap (s);
      return block;
   }

   void block (CmmItemSect * items)
   {
      if (items == nullptr) return;
      CmmItem * s = items->first;
      while (s != nullptr)
      {
         CmmItem * next = s->next;
         CmmItem * r = stat (s, true);
         if (r != s)
         {
            // nahrada v seznamu: blok pred s, s do bloku
            s->insertBefore (r);
            s->remove ();
            r->toCompoundStat ()->body->add (s);
         }
         s = next;
      }
   }
};

class TempFunctions : public TreeIfc
{
public:
   TempObjects * temps;
   void add (string name, CmmBasic * value) override { visit (value); }
   void visit (CmmBasic * b)
   {
      if (b == nullptr) return;
      if (CmmExtern * ext = b->toExtern ())
         if (ext->language == "C++" || ext->language == "\"C++\"")
            return;
      if (CmmClass * cls = b->toClass ())
      {
         if (cls->members != nullptr)
            for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
               visit (item);
         return;
      }
      if (CmmSimpleDecl * d = b->toSimpleDecl ())
      {
         if (d->body != nullptr)
            if (CmmCompoundStat * c = d->body->toCompoundStat ())
               temps->block (c->body);
         return;
      }
      if (b->toNamespace () != nullptr || b->toExtern () != nullptr)
         b->subitems (this);
      if (CmmItemSect * list = b->toItemSect ())   // cecko: cleny prostoru jmen (subitems preda seznam)
         for (CmmItem * item = list->first; item != nullptr; item = item->next)
            visit (item);
   }
};

/* cmm_main.cc: po resolve_program_late_names, pred resolve_overloads */
/* ======================================================================

   c ? a : b jako l-hodnota => * (c ? & a : & b): navrat reference (return a < b ? a : b;
   ve funkci vracejici T &), inicializace reference (T & r = c ? a : b;), leva strana
   prirazeni ((c ? a : b) = 1) a argument referencniho parametru - generatory a C
   (& (c ? a : b)) l-hodnotu z ?: neznaji

   ====================================================================== */

class RefConds : public TreeIfc
{
public:
   bool ref_result;    // telo funkce vracejici referenci

   static CmmExpr * inner (CmmExpr * e)
   {
      while (e != nullptr && e->kind == subexprExpr && e->toSubexprExpr ()->param != nullptr &&
             (e->toSubexprExpr ()->ptr == nullptr || e->toSubexprExpr ()->ptr->first == nullptr))
         e = e->toSubexprExpr ()->param;
      return e;
   }

   static bool is_cond (CmmExpr * e)
   {
      e = inner (e);
      return e != nullptr && e->kind == condExpr;
   }

   /* vetev ?: => & vetev (vnorena ?: => ukazatelova ?:) */
   static CmmExpr * addr (CmmExpr * e)
   {
      if (is_cond (e)) return pointer_cond (inner (e));
      CmmAddrExpr * a = new CmmAddrExpr;
      a->param = e;
      a->src_file = e->src_file; a->src_line = e->src_line; a->src_col = e->src_col;
      CmmType * t = strip_ref (e->item_type);
      if (t != nullptr)
      {
         CmmPointerDeclarator * p = new CmmPointerDeclarator;
         p->type_from = t;
         a->item_type = p;
      }
      return a;
   }

   static CmmExpr * pointer_cond (CmmExpr * c)
   {
      CmmAssignmentExpr * ce = c->toAssignmentExpr ();
      ce->middle = addr (ce->middle);
      ce->right = addr (ce->right);
      ce->item_type = ce->middle->item_type;
      return c;
   }

   /* c ? a : b => * (c ? & a : & b) */
   static CmmExpr * lvalue (CmmExpr * e)
   {
      if (! is_cond (e)) return e;
      CmmExpr * c = inner (e);
      CmmType * t = strip_ref (c->toAssignmentExpr ()->middle->item_type);
      pointer_cond (c);
      CmmSubexprExpr * sub = new CmmSubexprExpr;
      sub->param = c;
      sub->ptr = new CmmPtrSpecifierSect;
      sub->ptr->kind = ptrSpecifierSect;
      sub->item_type = c->item_type;
      sub->src_file = c->src_file; sub->src_line = c->src_line; sub->src_col = c->src_col;
      CmmDerefExpr * d = new CmmDerefExpr;
      d->param = sub;
      d->item_type = t;
      d->src_file = c->src_file; d->src_line = c->src_line; d->src_col = c->src_col;
      return d;
   }

   void add (string name, CmmBasic * value) override { visit (value); }

   void visit (CmmBasic * b)
   {
      if (b == nullptr) return;
      if (CmmExtern * ext = b->toExtern ())
         if (ext->language == "C++" || ext->language == "\"C++\"")
            return;
      if (CmmClass * cls = b->toClass ())
      {
         if (cls->members != nullptr)
            for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
               visit (item);
         return;
      }
      if (CmmSimpleDecl * d = b->toSimpleDecl ())
      {
         if (d->body != nullptr)
         {
            bool save = ref_result;
            ref_result = (d->is_function || is_func_decl (d)) && returns_ref (d);
            visit (d->body);
            ref_result = save;
            return;
         }
         if (is_ref_decl (d) && d->init != nullptr)
            if (CmmInitSimple * is = d->init->value != nullptr ? d->init->value->toInitSimple () : nullptr)
               is->inner_expr = lvalue (is->inner_expr);
      }
      b->subitems (this);
      if (CmmReturnStat * r = b->toReturnStat ())
         if (ref_result) r->return_expr = lvalue (r->return_expr);
      if (b->kind == assignExpr)
      {
         CmmBinaryExpr * be = b->toBinaryExpr ();
         be->left = lvalue (be->left);
      }
      if (CmmCallExpr * call = b->toCallExpr ())
      {
         CmmSimpleDecl * f = called_decl (call);
         CmmItemSect * params = f != nullptr ? params_of (f) : nullptr;
         if (params != nullptr && call->param_list != nullptr)
         {
            CmmItem * p = params->first;
            for (CmmItem * a = call->param_list->first; a != nullptr && p != nullptr; a = a->next, p = p->next)
            {
               CmmSimpleDecl * pd = p->toSimpleDecl ();
               CmmExpr * x = a->toExpr ();
               if (pd != nullptr && x != nullptr && pd->item_type != nullptr &&
                   pd->item_type->toReferenceDeclarator () != nullptr && is_cond (x))
               {
                  CmmExpr * y = lvalue (x);
                  x->insertBefore (y);
                  x->remove ();
                  a = y;
               }
            }
         }
      }
   }
};

/* ======================================================================

   int k = f (21); int m = k + 1; (globalni promenne s nekonstantni inicializaci) =>
   int k; int m;  a na zacatku main: k = f (21); m = k + 1;  - generator (data
   v .data) umi u globalnich promennych jen konstantu.  Jen skalarni
   typy (tridy a string inicializuji generatory samy) a jen v souboru s main.

   ====================================================================== */

static bool dynamic_init (CmmExpr * e)
{
   if (e == nullptr) return false;
   CmmKind k = e->kind;
   if (k == sizeofExpr || k == stringValue || k == addrExpr) return false;
   if (CmmCallExpr * call = e->toCallExpr ())
   {
      CmmSimpleDecl * f = called_decl (call);
      if (f != nullptr && (f->is_function || is_func_decl (f))) return true;
   }
   if (k == simpleName || k == compoundName)
   {
      CmmSimpleDecl * v = convSimpleDecl (e->item_decl);
      if (v != nullptr && ! v->is_function && ! is_func_decl (v) && ! is_array_type (v->item_type))
      {
         CmmType * t = v->item_type;
         while (t != nullptr && t->toDeclSpec () != nullptr) t = t->toDeclSpec ()->type_spec;
         bool is_const = t != nullptr && t->toConstSpecifier () != nullptr;
         if (! is_const) return true;           // nekonstantni promenna
         return dynamic_init (simple_init (v));   // const int B = f (1);
      }
      return false;
   }
   if (CmmCallExpr * call = e->toCallExpr ())   // pretypovani, docasny objekt
   {
      for (CmmItem * a = call->param_list != nullptr ? call->param_list->first : nullptr; a != nullptr; a = a->next)
         if (dynamic_init (a->toExpr ())) return true;
      return false;
   }
   if (CmmSubexprExpr * sub = e->toSubexprExpr ()) return dynamic_init (sub->param);
   if (CmmCastExpr * c = e->toCastExpr ()) return dynamic_init (c->right);
   if (CmmAssignmentExpr * ae = e->toAssignmentExpr ())
      if (dynamic_init (ae->middle)) return true;
   if (CmmUnaryExpr * u = e->toUnaryExpr ()) return dynamic_init (u->param);
   if (CmmBinaryExpr * b = e->toBinaryExpr ()) return dynamic_init (b->left) || dynamic_init (b->right);
   return false;
}

/* globalni objekt tridy C-- s inicializaci vyrazem (data ji neobsahuji):
   T g = T (a, b); T g = T {a, b}; => T g (a, b) (konstruktor nebo polozky na zacatku main);
   T g = f (); T g = h; u tridy bez vlastniho kopirovani a prirazeni => g = f (); na zacatku
   main (pres lower_global_inits); jinak zustane a generator ohlasi chybu */
static bool user_assign (CmmClass * cls)
{
   for (CmmItem * m = cls->members != nullptr ? cls->members->first : nullptr; m != nullptr; m = m->next)
      if (CmmSimpleDecl * f = m->toSimpleDecl ())
         if (f->item_name == "operator_assign" || f->item_name == "operator=") return true;
   return false;
}

static bool global_object_init (CmmSimpleDecl * d, CmmExpr * & v)
{
   CmmClass * cls = complete_class (class_of_type (d->item_type));
   if (cls == nullptr || is_cpp_class (cls) || is_string_class (cls) || is_container_class (cls) ||
       is_array_type (d->item_type) || is_pointer_type (d->item_type))
      return false;
   CmmClass * tc = temp_class (v);
   if (tc != nullptr && tc == cls && d->construction_list.size () == 0)
   {
      CmmCallExpr * call = v->toCallExpr ();
      if (call->param_list != nullptr)
         for (CmmItem * a = call->param_list->first; a != nullptr; a = a->next)
            if (CmmExpr * x = a->toExpr ()) d->construction_list.add (x);
      d->init = nullptr;
      return true;
   }
   if (user_copy_ctor (cls) != nullptr || user_assign (cls)) return true;   // chyba v generatoru
   return false;   // prirazeni na zacatku main
}

void lower_global_inits (CmmItemSect * list)
{
   if (list == nullptr) return;
   CmmSimpleDecl * main_func = nullptr;
   for (CmmItem * item = list->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * d = item->toSimpleDecl ())
         if (d->item_name == "main" && d->body != nullptr) main_func = d;
   if (main_func == nullptr || main_func->body == nullptr) return;
   CmmCompoundStat * body = main_func->body->toCompoundStat ();
   if (body == nullptr || body->body == nullptr) return;
   CmmItem * first = body->body->first;
   for (CmmItem * item = list->first; item != nullptr; item = item->next)
   {
      CmmSimpleDecl * d = item->toSimpleDecl ();
      if (d == nullptr || d->is_function || is_func_decl (d) || d->body != nullptr || is_ref_decl (d)) continue;
      CmmExpr * v = simple_init (d);
      if (v == nullptr) continue;
      if (global_object_init (d, v)) continue;
      bool obj_init = class_of_type (d->item_type) != nullptr && ! is_pointer_type (d->item_type);
      if (! dynamic_init (v) && ! obj_init) continue;   // objekt: hodnota vzdy az v main
      CmmType * t = strip_type (d->item_type);
      bool object = class_of_type (d->item_type) != nullptr && ! is_pointer_type (d->item_type);
      if (t == nullptr || is_string_type (d->item_type) || (class_of_type (d->item_type) != nullptr && ! object) ||
          is_array_type (d->item_type) || cont_of_typespec (d->type_spec) != nullptr)
         continue;
      if (object)
      {
         CmmClass * oc = complete_class (class_of_type (d->item_type));
         if (oc == nullptr || is_cpp_class (oc) || is_string_class (oc) || is_container_class (oc)) continue;
      }
      CmmSimpleName * n = new CmmSimpleName;
      n->id = d->item_name;
      n->item_decl = d;
      n->item_type = d->item_type;
      n->src_file = v->src_file; n->src_line = v->src_line; n->src_col = v->src_col;
      CmmAssignmentExpr * a = new CmmAssignmentExpr;
      a->kind = assignExpr;
      a->left = n;
      a->right = v;
      a->item_type = d->item_type;
      a->src_file = v->src_file; a->src_line = v->src_line; a->src_col = v->src_col;
      CmmSimpleStat * st = new CmmSimpleStat;
      st->kind = simpleStat;
      st->inner_expr = a;
      st->src_file = v->src_file; st->src_line = v->src_line; st->src_col = v->src_col;
      if (first != nullptr) first->insertBefore (st);
      else body->body->add (st);
      d->init = nullptr;
   }
}

void resolve_temps (CmmItemSect * list)
{
   if (list == nullptr) return;
   TempObjects temps;
   TempFunctions funcs;
   funcs.temps = &temps;
   for (CmmItem * item = list->first; item != nullptr; item = item->next)
      funcs.visit (item);
   RefConds conds;
   conds.ref_result = false;
   for (CmmItem * item = list->first; item != nullptr; item = item->next)
      conds.visit (item);
}

/* ======================================================================

   Prevodni konstruktor (2026-11-15, README kap. 100): argument jineho typu pro parametr
   tridy T hodnotou nebo const T & (f ("abc") pro f (string s)) a return x ve funkci
   vracejici T => docasny objekt T (x) (pak resolve_temps).  Jen u nepretizenych funkci
   (u pretizenych vybira resolve_overloads presnou variantu) a jen z hodnoty, ktera neni
   objektem tridy.  cmm_main.cc: po resolve_defaults (i implicitni hodnoty parametru),
   pak znovu resolve_temps.

   ====================================================================== */

class Conversions : public TreeIfc
{
public:
   Dictionary <string, int> counts;   // item_qual funkce => pocet deklaraci (pretizeni)
   CmmSimpleDecl * func;
   int changed;
   Conversions () : func (nullptr), changed (0) { }
   void add (string name, CmmBasic * value) override { visit (value); }

   void count (CmmItemSect * list)
   {
      for (CmmItem * item = list != nullptr ? list->first : nullptr; item != nullptr; item = item->next)
      {
         if (CmmSimpleDecl * d = item->toSimpleDecl ())
            if (is_func_decl (d) && ! d->method_implementation)
            {
               string k = d->item_qual != "" ? d->item_qual : d->item_name;
               counts.store (k, (counts.contains (k) ? counts.get (k) : 0) + 1);
            }
         if (CmmClass * c = item->toClass ()) count (c->members);
         if (CmmNamespace * ns = item->toNamespace ()) count (ns->members);
         if (CmmExtern * ext = item->toExtern ()) count (ext->members);
      }
   }

   bool overloaded (CmmSimpleDecl * f)
   {
      string k = f->item_qual != "" ? f->item_qual : f->item_name;
      return counts.contains (k) && counts.get (k) > 1;
   }

   /* trida, na kterou se prevadi hodnota x (prevodni konstruktor s jednim parametrem) */
   CmmClass * target (CmmType * pt, CmmExpr * x)
   {
      if (pt == nullptr || x == nullptr || is_pointer_type (pt)) return nullptr;
      CmmClass * cls = class_of_type (pt);
      if (cls == nullptr || is_cpp_class (cls) || is_string_class (cls) || is_container_class (cls)) return nullptr;
      if (x->item_type == nullptr && x->kind != stringValue) return nullptr;
      if (class_of_type (x->item_type) != nullptr) return nullptr;   // objekt (i odvozena trida) - bez prevodu
      if (x->kind != stringValue)
      {
         // jen hodnota znameho typu: ukazatel, pole, cislo, znak, vycet (ne parametr sablony)
         CmmType * xt = ov_strip (strip_type (x->item_type));
         if (xt == nullptr) return nullptr;
         bool known = xt->toPointerDeclarator () != nullptr || xt->toArrayDeclarator () != nullptr ||
                      xt->toSimpleType () != nullptr || xt->toEnum () != nullptr;
         if (! known) return nullptr;
      }
      Sequence <CmmSimpleDecl *> ctors;
      constructors (cls, ctors);
      for (int i = 0; i < ctors.size (); i++)
      {
         int req;
         CmmSimpleDecl * c = ctors.get (i);
         if (param_count (c, req) >= 1 && req <= 1 && c != user_copy_ctor (cls)) return cls;
      }
      return nullptr;
   }

   /* x => T (x) */
   CmmCallExpr * wrap (CmmClass * cls, CmmExpr * x)
   {
      CmmCallExpr * call = new CmmCallExpr;
      call->kind = callExpr;
      CmmSimpleName * n = new CmmSimpleName;
      n->kind = simpleName;
      n->id = cls->item_name;
      n->item_decl = cls;
      n->item_type = cls;
      n->type_flag = true;
      n->src_file = x->src_file; n->src_line = x->src_line; n->src_col = x->src_col;
      call->left = n;
      call->param_list = new CmmItemSect;
      call->item_type = cls;
      call->src_file = x->src_file; call->src_line = x->src_line; call->src_col = x->src_col;
      changed ++;
      return call;
   }

   /* konstruktor tridy cls pro argumenty (nejlepsi ov_score, i s prevodem) */
   CmmSimpleDecl * pick_ctor (CmmClass * cls, Sequence <CmmExpr *> & args)
   {
      Sequence <CmmSimpleDecl *> ctors;
      constructors (cls, ctors);
      CmmSimpleDecl * best = nullptr;
      int bs = -1;
      for (int i = 0; i < ctors.size (); i++)
      {
         int sc = ov_score (ctors.get (i), args);
         if (sc > bs) { bs = sc; best = ctors.get (i); }
      }
      return best;
   }

   /* argumenty konstruktoru v seznamu (T (a, b), : x (a), new T (a)) */
   void ctor_list (CmmClass * cls, CmmItemSect * list)
   {
      if (cls == nullptr || list == nullptr || is_cpp_class (cls) || is_string_class (cls) || is_container_class (cls)) return;
      Sequence <CmmExpr *> args;
      for (CmmItem * a = list->first; a != nullptr; a = a->next)
         if (CmmExpr * x = a->toExpr ()) args.add (x);
      CmmSimpleDecl * c = pick_ctor (cls, args);
      if (c == nullptr || c == user_copy_ctor (cls)) return;
      CmmItemSect * params = params_of (c);
      CmmItem * p = params != nullptr ? params->first : nullptr;
      for (CmmItem * a = list->first; a != nullptr && p != nullptr; a = a->next, p = p->next)
      {
         CmmSimpleDecl * pd = p->toSimpleDecl ();
         CmmExpr * x = a->toExpr ();
         if (pd == nullptr || x == nullptr) continue;
         CmmClass * tc = target (pd->item_type, x);
         if (tc == nullptr) continue;
         CmmCallExpr * w = wrap (tc, x);
         x->insertBefore (w);
         x->remove ();
         w->param_list->add (x);
         a = w;
      }
   }

   /* T x (a, b); - construction_list */
   void ctor_decl (CmmSimpleDecl * d)
   {
      if (d->construction_list.size () == 0 || is_ref_decl (d)) return;
      CmmClass * cls = class_of_type (d->item_type);
      if (cls == nullptr || is_cpp_class (cls) || is_string_class (cls) || is_container_class (cls)) return;
      CmmSimpleDecl * c = pick_ctor (cls, d->construction_list);
      if (c == nullptr || c == user_copy_ctor (cls)) return;
      CmmItemSect * params = params_of (c);
      CmmItem * p = params != nullptr ? params->first : nullptr;
      for (int i = 0; i < d->construction_list.size () && p != nullptr; i ++, p = p->next)
      {
         CmmSimpleDecl * pd = p->toSimpleDecl ();
         CmmExpr * x = d->construction_list.get (i);
         if (pd == nullptr || x == nullptr) continue;
         CmmClass * tc = target (pd->item_type, x);
         if (tc == nullptr) continue;
         CmmCallExpr * w = wrap (tc, x);
         if (x->up != nullptr)
         {
            x->insertBefore (w);
            x->remove ();
         }
         w->param_list->add (x);
         d->construction_list.change (i, w);
      }
   }

   void call_args (CmmCallExpr * call)
   {
      // T (a, b) - docasny objekt
      if (call->left != nullptr && (call->left->kind == simpleName || call->left->kind == compoundName))
         if (CmmClass * tc = convClass (call->left->item_decl))
         {
            ctor_list (complete_class (tc), call->param_list);
            return;
         }
      CmmSimpleDecl * f = called_decl (call);   // po resolve_overloads uz vybrana varianta
      if (f == nullptr || call->param_list == nullptr) return;
      CmmItemSect * params = params_of (f);
      CmmItem * p = params != nullptr ? params->first : nullptr;
      for (CmmItem * a = call->param_list->first; a != nullptr && p != nullptr; a = a->next, p = p->next)
      {
         CmmSimpleDecl * pd = p->toSimpleDecl ();
         CmmExpr * x = a->toExpr ();
         if (pd == nullptr || x == nullptr) continue;
         CmmClass * cls = target (pd->item_type, x);
         if (cls == nullptr) continue;
         CmmCallExpr * w = wrap (cls, x);
         x->insertBefore (w);
         x->remove ();
         w->param_list->add (x);
         a = w;
      }
   }

   void visit (CmmBasic * b)
   {
      if (b == nullptr) return;
      if (b->toTemplate () != nullptr) return;   // nerozvinuta sablona (typy parametru nejsou zname)
      if (CmmExtern * ext = b->toExtern ())
         if (ext->language == "C++" || ext->language == "\"C++\"")
            return;
      if (CmmSimpleDecl * d = b->toSimpleDecl ())
         if (d->body != nullptr)
         {
            CmmSimpleDecl * save = func;
            func = d;
            visit (d->body);
            func = save;
            return;
         }
      b->subitems (this);   // i polozky CmmItemSect a members tridy - zadna dalsi smycka
                            // (dvoji pruchod = 2^hloubka vnoreni, gram/parsing.cc nedobehl)
      if (CmmCallExpr * call = b->toCallExpr ())
         call_args (call);
      if (CmmSimpleDecl * vd = b->toSimpleDecl ())
         ctor_decl (vd);
      if (CmmNewExpr * n = b->toNewExpr ())
         if (n->type1 != nullptr && n->type1->type_spec != nullptr && n->init_list != nullptr &&
             (n->type1->ptr == nullptr || n->type1->ptr->first == nullptr))
            ctor_list (complete_class (class_of_type (spec_type (n->type1->type_spec))), n->init_list);
      if (CmmMemberInitializer * m = b->toMemberInitializer ())
         if (func != nullptr && m->simp_name != nullptr && m->params != nullptr)
         {
            CmmClass * owner = member_class (func);
            CmmClass * base = owner != nullptr ? base_class (owner) : nullptr;
            if (base != nullptr && base->item_name == m->simp_name->id)
               ctor_list (base, m->params);
            else if (owner != nullptr)
               if (CmmSimpleDecl * f = field_by_name (owner, m->simp_name->id))
                  if (! is_ref_decl (f) && ! decl_has_pointer (f))
                  {
                     CmmClass * fc = class_of_type (f->item_type);
                     if (fc != nullptr) ctor_list (fc, m->params);
                  }
         }
      if (CmmReturnStat * r = b->toReturnStat ())
         if (func != nullptr && r->return_expr != nullptr)
         {
            CmmType * rt = decl_result_type (func);
            if (rt != nullptr && rt->toReferenceDeclarator () == nullptr)
               if (CmmClass * cls = target (rt, r->return_expr))
               {
                  CmmCallExpr * w = wrap (cls, r->return_expr);
                  w->param_list->add (r->return_expr);
                  r->return_expr = w;
               }
         }
   }
};

/* true => nektery argument / return dostal docasny objekt (pak znovu resolve_temps) */
bool resolve_conversions (CmmItemSect * list)
{
   if (list == nullptr) return false;
   Conversions c;
   c.count (list);
   for (CmmItem * item = list->first; item != nullptr; item = item->next)
      c.visit (item);
   return c.changed > 0;
}

/* ======================================================================

   Pretizene operatory trid C-- (operator+, operator==, operator+=, operator[],
   unarni -x, !x, ~x, ++x, x++ ...)

   Po precteni programu (cmm_main.cc za resolve_program_late_names, pred
   resolve_temps a resolve_overloads):
     1. deklarace operatoru (metody i funkce mimo tridy, i T::operator+ mimo tridu)
        dostanou jmeno funkce: operator+ => operator_add, unarni operator- =>
        operator_neg, x++ (operator++ (int)) => operator_postinc ...
     2. vyraz, jehoz operand je objekt tridy C-- (ne ukazatel, ne trida C++,
        std::string, kontejner), se prepise na volani:
           a + b   =>  a.operator_add (b)      metoda leve strany
                   =>  operator_add (a, b)     funkce mimo tridu
           -a      =>  a.operator_neg ()   /   operator_neg (a)
           a [i]   =>  a.operator_index (i)
           f (x)   =>  f.operator_call (x)     (operator (), jen metoda)
           a ++    =>  a.operator_postinc (0)
        metoda nebo funkce - lepsi shoda argumentu (ov_score); pretizene varianty
        (operator+ (const P &), operator+ (int)) pak vybere resolve_overloads.
   Dal uz jsou to obycejna volani - generatory operatory neznaji.
   Nepodporuje se: operator= (prirazeni zustava kopii), operator ->,
   konverze (operator int ()), new / delete, operator<< s cout (lower_streams).

   ====================================================================== */

static string op_special_suffix (CmmSpecialFuction * sf);

/* jmeno operatoru z deklarace (operator+ => "add"), "" = neni operator */
static string op_decl_suffix (CmmSimpleDecl * f)
{
   CmmDeclarator * d = f->declarator;
   while (d != nullptr && d->toBasicDeclarator () == nullptr) d = d->inner_declarator;
   if (d == nullptr) return "";
   CmmName * n = d->toBasicDeclarator ()->qual_name;
   if (n != nullptr && n->toCompoundName () != nullptr) n = n->toCompoundName ()->right;
   if (n == nullptr || n->kind != specialName) return "";
   return op_special_suffix (n->toSpecialFuction ());
}

/* jmeno operatoru z operator+ (CmmSpecialFuction) => "add", "" = neni operator */
static string op_special_suffix (CmmSpecialFuction * sf)
{
   if (sf == nullptr) return "";
   if (sf->spec_add) return "add";
   if (sf->spec_sub) return "sub";
   if (sf->spec_mul) return "mul";
   if (sf->spec_div) return "div";
   if (sf->spec_mod) return "mod";
   if (sf->spec_eq) return "eq";
   if (sf->spec_ne) return "ne";
   if (sf->spec_lt) return "lt";
   if (sf->spec_gt) return "gt";
   if (sf->spec_le) return "le";
   if (sf->spec_ge) return "ge";
   if (sf->spec_assign) return "assign";   // T & operator= (const T &) - x = y (tridy s vlastni kopii)
   if (sf->spec_add_assign) return "add_assign";
   if (sf->spec_sub_assign) return "sub_assign";
   if (sf->spec_mul_assign) return "mul_assign";
   if (sf->spec_div_assign) return "div_assign";
   if (sf->spec_mod_assign) return "mod_assign";
   if (sf->spec_and) return "and";
   if (sf->spec_or) return "or";
   if (sf->spec_xor) return "xor";
   if (sf->spec_shl) return "shl";
   if (sf->spec_shr) return "shr";
   if (sf->spec_not) return "compl";
   if (sf->spec_log_not) return "not";
   if (sf->spec_inc) return "inc";
   if (sf->spec_dec) return "dec";
   if (sf->spec_index) return "index";
   if (sf->spec_call) return "call";
   return "";
}

/* jmeno funkce operatoru podle poctu operandu (u metody i objekt), "" = nepodporovany */
static string op_func_name (string suffix, int operands)
{
   if (suffix == "call") return "operator_call";   // f (a, b) - libovolny pocet parametru
   if (operands == 1)
   {
      if (suffix == "mul") return "operator_deref";   // T & operator* () - iterator (Qt 2 QValueListIterator)
      if (suffix == "sub") return "operator_neg";
      if (suffix == "add") return "operator_plus";
      if (suffix == "compl" || suffix == "not" || suffix == "inc" || suffix == "dec") return "operator_" + suffix;
      return "";
   }
   if (operands == 2)
   {
      if (suffix == "inc" || suffix == "dec") return "operator_post" + suffix;   // x++ - operator++ (int)
      if (suffix == "compl" || suffix == "not") return "";
      return "operator_" + suffix;
   }
   return "";
}

/* jmeno operatoru pro druh vyrazu, "" = neni pretizitelny operator */
static string op_expr_name (CmmKind k)
{
   switch (k)
   {
      case addExpr: return "operator_add";
      case subExpr: return "operator_sub";
      case mulExpr: return "operator_mul";
      case divExpr: return "operator_div";
      case modExpr: return "operator_mod";
      case eqExpr: return "operator_eq";
      case neExpr: return "operator_ne";
      case ltExpr: return "operator_lt";
      case gtExpr: return "operator_gt";
      case leExpr: return "operator_le";
      case geExpr: return "operator_ge";
      case assignExpr: return "operator_assign";
      case addAssignExpr: return "operator_add_assign";
      case subAssignExpr: return "operator_sub_assign";
      case mulAssignExpr: return "operator_mul_assign";
      case divAssignExpr: return "operator_div_assign";
      case modAssignExpr: return "operator_mod_assign";
      case bitAndExpr: return "operator_and";
      case bitOrExpr: return "operator_or";
      case bitXorExpr: return "operator_xor";
      case shlExpr: return "operator_shl";
      case shrExpr: return "operator_shr";
      case minusExpr: return "operator_neg";
      case derefExpr: return "operator_deref";
      case plusExpr: return "operator_plus";
      case bitNotExpr: return "operator_compl";
      case logNotExpr: return "operator_not";
      case incExpr: return "operator_inc";
      case decExpr: return "operator_dec";
      case postIncExpr: return "operator_postinc";
      case postDecExpr: return "operator_postdec";
      case indexExpr: return "operator_index";
      default: return "";
   }
}

static int op_param_count (CmmSimpleDecl * d)
{
   int n = 0;
   if (params_of (d) != nullptr)
      for (CmmItem * p = params_of (d)->first; p != nullptr; p = p->next)
         if (CmmSimpleDecl * s = p->toSimpleDecl ())
            if (! is_void_param (s)) n ++;
   return n;
}

/* typ vysledku funkce */
static CmmType * op_result_type (CmmSimpleDecl * d)
{
   if (d->item_type != nullptr)
      if (CmmFunctionDeclarator * f = d->item_type->toFunctionDeclarator ())
         return f->type_from;
   return nullptr;
}

/* objekt tridy C-- (ne ukazatel, trida C++, std::string, kontejner) */
static CmmClass * op_class (CmmExpr * e)
{
   if (e == nullptr) return nullptr;
   CmmClass * cls = class_of_type (e->item_type);
   if (cls == nullptr || is_cpp_class (cls)) return nullptr;
   return cls;
}

class OperatorLower : public TreeIfc
{
public:
   Sequence <CmmSimpleDecl *> free_ops;     // operatory mimo tridy (operator_add (a, b))
   Dictionary <CmmSimpleDecl *, bool> done;
   int count;                               // prejmenovane operatory (0 => bez prepisu vyrazu)
   int casts;                               // int (x) => (int) x (functional_cast)
   CmmSimpleDecl * cur_func;                // metoda, jejiz telo se prochazi (operator+= (x) bez objektu)
   OperatorLower () : count (0), casts (0), cur_func (nullptr) { }

   /* 1. operator+ => operator_add (deklarace i definice, jmeno i v deklaratoru) */
   void rename_decl (CmmSimpleDecl * d)
   {
      if (done.contains (d)) return;
      done.store (d, true);
      string suffix = op_decl_suffix (d);
      if (suffix == "") return;
      bool member = member_class (d) != nullptr;
      string name = op_func_name (suffix, op_param_count (d) + (member ? 1 : 0));
      if (name == "") return;
      d->item_name = name;
      for (CmmDeclarator * dc = d->declarator; dc != nullptr; dc = dc->inner_declarator)
         if (CmmBasicDeclarator * b = dc->toBasicDeclarator ())
         {
            CmmSimpleName * sn = new CmmSimpleName;
            sn->id = name;
            sn->item_decl = d;
            if (CmmCompoundName * cn = b->qual_name != nullptr ? b->qual_name->toCompoundName () : nullptr)
            {
               sn->src_file = cn->right->src_file; sn->src_line = cn->right->src_line; sn->src_col = cn->right->src_col;
               cn->right = sn;     // T::operator+ mimo tridu
            }
            else if (b->qual_name != nullptr)
            {
               sn->src_file = b->qual_name->src_file; sn->src_line = b->qual_name->src_line; sn->src_col = b->qual_name->src_col;
               b->qual_name = sn;
            }
         }
      if (name == "operator_postinc" || name == "operator_postdec") name_dummy (d);
      if (! member) free_ops.add (d);
      count ++;
   }

   /* operator++ (int): nepojmenovany parametr dostane jmeno (generatory pocitaji
      jen pojmenovane parametry) */
   void name_dummy (CmmSimpleDecl * d)
   {
      if (params_of (d) == nullptr) return;
      for (CmmItem * p = params_of (d)->first; p != nullptr; p = p->next)
         if (CmmSimpleDecl * s = p->toSimpleDecl ())
            if (! is_void_param (s) && s->item_name == "" && s->declarator != nullptr &&
                s->declarator->kind == emptyDeclarator)
            {
               CmmSimpleName * sn = new CmmSimpleName;
               sn->id = "cm_unused";
               place (sn, s);
               CmmBasicDeclarator * bd = new CmmBasicDeclarator;
               place (bd, s);
               bd->qual_name = sn;
               s->declarator = bd;
               s->item_name = sn->id;
               sn->item_decl = s;
            }
   }

   /* metoda nebo konstruktor s nepojmenovanym parametrem (Qt 2 QMetaObjectInit (void (*) ()),
      virtual Item newItem (Item)) - parametry dostanou jmena cm_p0, cm_p1 */
   void name_ctor_params (CmmSimpleDecl * d)
   {
      if (d == nullptr || params_of (d) == nullptr) return;
      if (! is_ctor_decl (d) && ! d->is_function && ! is_func_decl (d)) return;
      int i = 0;
      for (CmmItem * p = params_of (d)->first; p != nullptr; p = p->next, i ++)
         if (CmmSimpleDecl * s = p->toSimpleDecl ())
            if (! is_void_param (s) && s->item_name == "" && s->declarator != nullptr)
            {
               CmmDeclarator * last = s->declarator;
               while (last->inner_declarator != nullptr) last = last->inner_declarator;
               if (last->kind != emptyDeclarator) continue;
               CmmSimpleName * sn = new CmmSimpleName;
               sn->kind = simpleName;
               sn->id = "cm_p" + IntToStr (i);
               place (sn, s);
               CmmBasicDeclarator * bd = new CmmBasicDeclarator;
               bd->kind = basicDeclarator;
               place (bd, s);
               bd->qual_name = sn;
               if (last == s->declarator) s->declarator = bd;
               else
               {
                  CmmDeclarator * up = s->declarator;
                  while (up->inner_declarator != last) up = up->inner_declarator;
                  up->inner_declarator = bd;
               }
               s->item_name = sn->id;
               sn->item_decl = s;
            }
   }

   void collect_class (CmmClass * cls)
   {
      if (cls == nullptr || cls->members == nullptr) return;
      for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * d = item->toSimpleDecl ())
         {
            if (d->is_function || is_func_decl (d)) rename_decl (d);
            name_ctor_params (d);
         }
         else if (CmmClass * inner = item->toClass ())
            collect_class (inner);
      for (int i = 0; i < cls->implementation_list.size (); i++)
      {
         rename_decl (cls->implementation_list.get (i));
         name_ctor_params (cls->implementation_list.get (i));
      }
   }

   void collect (CmmItemSect * list)
   {
      if (list == nullptr) return;
      for (CmmItem * item = list->first; item != nullptr; item = item->next)
         if (CmmClass * cls = item->toClass ())
            collect_class (cls);
         else if (CmmTypedef * td = item->toTypedef ())
            collect_class (td->type_spec != nullptr ? td->type_spec->toClass () : nullptr);
         else if (CmmNamespace * ns = item->toNamespace ())
            collect (ns->members);
         else if (CmmExtern * ext = item->toExtern ())
         {
            if (ext->language == "C++" || ext->language == "\"C++\"") continue;   // tridy C++ (Qt) - cpp-common.cc
            collect (ext->members);
            // extern QDataStream & operator>> (QDataStream &, QStringList &); (Qt 2 qstringlist.h)
            if (ext->inner_declaration != nullptr)
               if (CmmSimpleDecl * d = ext->inner_declaration->toSimpleDecl ())
                  if (d->is_function || is_func_decl (d)) rename_decl (d);
         }
         else if (CmmSimpleDecl * d = item->toSimpleDecl ())
         {
            if (d->is_function || is_func_decl (d)) rename_decl (d);   // i T::operator+ mimo tridu
         }
   }

   /* metody operatoru tridy (i zdedene) s danym poctem parametru */
   void methods (CmmClass * cls, string name, int params, Sequence <CmmSimpleDecl *> & result)
   {
      for (int guard = 0; cls != nullptr && guard < 100; guard ++)
      {
         if (cls->members != nullptr)
            for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
               if (CmmSimpleDecl * d = item->toSimpleDecl ())
                  if (d->item_name == name && op_param_count (d) == params)
                     result.add (d);
         if (result.size () > 0) return;   // metoda odvozene tridy zakryva bazi
         cls = base_class (cls);
      }
   }

   static void place (CmmBasic * node, CmmBasic * from)
   {
      node->src_file = from->src_file;
      node->src_line = from->src_line;
      node->src_col = from->src_col;
   }

   /* 2. vyraz s operandem tridy C-- => volani; jinak beze zmeny */
   /* int (x), double (i), uint (x) (typedef), E (3) (vycet) => (T) x; int () => (int) 0 */
   CmmExpr * functional_cast (CmmExpr * e)
   {
      CmmCallExpr * call = e->toCallExpr ();
      if (call == nullptr || call->left == nullptr) return nullptr;
      CmmExpr * left = call->left;
      bool scalar = left->kind == simpleType;
      if (! scalar && left->kind == simpleName && left->item_decl != nullptr)
      {
         CmmDecl * d = left->item_decl;
         if (d->toEnum () != nullptr) scalar = true;
         else if (d->toTypedef () != nullptr)
         {
            CmmType * t = ov_strip (left);
            scalar = t != nullptr && t->toClass () == nullptr && t->kind != simpleName && t->kind != compoundName;
         }
      }
      if (! scalar) return nullptr;
      CmmExpr * arg = nullptr;
      int n = 0;
      for (CmmItem * a = call->param_list != nullptr ? call->param_list->first : nullptr; a != nullptr; a = a->next)
      {
         arg = a->toExpr ();
         n ++;
      }
      if (n > 1 || (n == 1 && arg == nullptr)) return nullptr;
      if (n == 0)
      {
         CmmIntValue * zero = new CmmIntValue;
         zero->value = "0";
         zero->item_type = int_literal_type ("0");
         place (zero, e);
         arg = zero;
      }
      CmmSubexprExpr * sub = new CmmSubexprExpr;
      sub->kind = subexprExpr;
      sub->param = left;
      sub->ptr = new CmmPtrSpecifierSect;   // (T) bez * (vypis a generatory cekaji seznam)
      sub->ptr->kind = ptrSpecifierSect;
      sub->type_flag = true;
      place (sub, left);
      if (arg->kind != simpleName && arg->kind != intValue && arg->kind != realValue &&
          arg->kind != charValue && arg->kind != subexprExpr)
      {
         // int (d * 2) => (int) (d * 2) - pretypovani ma vyssi prioritu nez operator
         CmmSubexprExpr * par = new CmmSubexprExpr;
         par->kind = subexprExpr;
         par->param = arg;
         par->ptr = new CmmPtrSpecifierSect;
         par->ptr->kind = ptrSpecifierSect;
         par->item_type = arg->item_type;
         place (par, arg);
         arg = par;
      }
      CmmCastExpr * c = new CmmCastExpr;
      c->kind = castExpr;
      c->left = sub;
      c->right = arg;
      c->item_type = spec_type (left);
      place (c, e);
      casts ++;
      return c;
   }

   CmmExpr * lower (CmmExpr * e)
   {
      if (e == nullptr) return e;
      if (CmmExpr * c = functional_cast (e)) return c;
      if (count == 0) return e;
      string name = op_expr_name (e->kind);
      CmmCallExpr * fcall = e->toCallExpr ();
      if (fcall != nullptr && fcall->left != nullptr && ! fcall->left->type_flag &&
          fcall->left->kind != specialName && op_class (fcall->left) != nullptr &&
          (fcall->left->item_decl == nullptr || fcall->left->item_decl->toClass () == nullptr))
         name = "operator_call";   // f (a, b) pro objekt f tridy C-- => f.operator_call (a, b)
      if (name == "") return e;
      CmmExpr * obj = nullptr;
      Sequence <CmmExpr *> rest;     // dalsi argumenty (bez objektu)
      if (name == "operator_call")
      {
         obj = fcall->left;
         if (fcall->param_list != nullptr)
            for (CmmItem * a = fcall->param_list->first; a != nullptr; a = a->next)
               if (CmmExpr * x = a->toExpr ()) rest.add (x);
      }
      else if (CmmIndexExpr * ix = e->toIndexExpr ())
      {
         obj = ix->left;
         if (ix->param_list != nullptr)
            for (CmmItem * a = ix->param_list->first; a != nullptr; a = a->next)
               if (CmmExpr * x = a->toExpr ()) rest.add (x);
         if (rest.size () != 1) return e;
      }
      else if (e->kind == postIncExpr || e->kind == postDecExpr)
      {
         obj = e->toPostfixExpr ()->left;
         CmmIntValue * zero = new CmmIntValue;
         zero->value = "0";
         zero->item_type = int_literal_type ("0");
         place (zero, e);
         rest.add (zero);
      }
      else if (CmmUnaryExpr * u = e->toUnaryExpr ())
         obj = u->param;
      else if (CmmBinaryExpr * be = e->toBinaryExpr ())
      {
         obj = be->left;
         rest.add (be->right);
      }
      else
         return e;
      CmmClass * cls = op_class (obj);
      bool other = false;     // druhy operand je objekt (3 * p => operator_mul (3, p))
      for (int i = 0; i < rest.size (); i++)
         if (op_class (rest.get (i)) != nullptr) other = true;
      if (cls == nullptr && ! other) return e;

      // metoda leve strany
      CmmSimpleDecl * fm = nullptr;
      int sm = -1;
      if (cls != nullptr)
      {
         Sequence <CmmSimpleDecl *> cands;
         methods (cls, name, rest.size (), cands);
         for (int i = 0; i < cands.size (); i++)
         {
            int s = ov_score (cands.get (i), rest) + 10;   // objekt: shoda
            if (s > sm) { sm = s; fm = cands.get (i); }
         }
      }
      // funkce mimo tridu
      CmmSimpleDecl * ff = nullptr;
      int sf = -1;
      if (e->kind != indexExpr && name != "operator_call")
      {
         Sequence <CmmExpr *> all;
         all.add (obj);
         for (int i = 0; i < rest.size (); i++) all.add (rest.get (i));
         for (int i = 0; i < free_ops.size (); i++)
         {
            CmmSimpleDecl * f = free_ops.get (i);
            if (f->item_name != name || op_param_count (f) != all.size ()) continue;
            int s = ov_score (f, all);
            if (s > sf) { sf = s; ff = f; }
         }
      }
      if (fm == nullptr && ff == nullptr) return e;    // operator neni - generator ohlasi chybu

      CmmCallExpr * call = new CmmCallExpr;
      place (call, e);
      call->param_list = new CmmItemSect;
      CmmSimpleDecl * f = nullptr;
      if (fm != nullptr && (ff == nullptr || sm >= sf))
      {
         f = fm;
         CmmFieldExpr * fe = new CmmFieldExpr;     // obj.operator_add (b)
         place (fe, e);
         fe->left = obj;
         CmmSimpleName * fn = new CmmSimpleName;
         place (fn, e);
         fn->id = f->item_name;
         fn->item_decl = f;
         fn->item_type = f->item_type;
         fn->item_owner = member_class (f);
         fe->field_name = fn;
         fe->item_decl = f;
         fe->item_type = f->item_type;
         call->left = fe;
      }
      else
      {
         f = ff;
         CmmSimpleName * fn = new CmmSimpleName;     // operator_add (a, b)
         place (fn, e);
         fn->id = f->item_name;
         fn->item_decl = f;
         fn->item_type = f->item_type;
         call->left = fn;
         if (obj->up != nullptr) obj->remove ();
         call->param_list->add (obj);
      }
      for (int i = 0; i < rest.size (); i++)
      {
         CmmExpr * x = rest.get (i);
         if (x->up != nullptr) x->remove ();     // a [i], f (x) - argument z puvodniho seznamu
         call->param_list->add (x);
      }
      call->item_type = op_result_type (f);
      return call;
   }

   /* a.operator== (b), this->operator= (x) - explicitni volani: jmeno metody
      operator_eq ... (parser navazal jmeno "operator" na libovolny operator tridy) */
   void explicit_call (CmmCallExpr * call)
   {
      if (call->left == nullptr) return;
      if (call->left->kind == specialName)
      {
         // operator+= (s) v metode (Qt 2 QString) - metoda tridy pres this
         CmmSpecialFuction * sf = call->left->toSpecialFuction ();
         string suffix = op_special_suffix (sf);
         CmmSimpleDecl * bound = convSimpleDecl (call->left->item_decl);
         CmmClass * cls = bound != nullptr ? member_class (bound) : nullptr;
         if (cls == nullptr && cur_func != nullptr) cls = member_class (cur_func);
         if (suffix == "" || cls == nullptr) return;
         int args = 0;
         if (call->param_list != nullptr)
            for (CmmItem * a = call->param_list->first; a != nullptr; a = a->next) args ++;
         string name = op_func_name (suffix, args + 1);
         Sequence <CmmSimpleDecl *> cands;
         methods (cls, name, args, cands);
         if (name == "" || cands.size () == 0) return;
         CmmSimpleDecl * f = cands.get (0);
         CmmSimpleName * fn = new CmmSimpleName;
         fn->kind = simpleName;
         place (fn, call->left);
         fn->id = name;
         fn->item_decl = f;
         fn->item_type = f->item_type;
         fn->item_owner = member_class (f);
         call->left = fn;
         call->item_type = op_result_type (f);
         return;
      }
      CmmAccessExpr * acc = call->left->toAccessExpr ();
      if (acc == nullptr || acc->field_name == nullptr || acc->field_name->kind != specialName) return;
      CmmSpecialFuction * sf = acc->field_name->toSpecialFuction ();
      string suffix = op_special_suffix (sf);
      if (suffix == "") return;
      int args = 0;
      if (call->param_list != nullptr)
         for (CmmItem * a = call->param_list->first; a != nullptr; a = a->next) args ++;
      string name = op_func_name (suffix, args + 1);
      if (name == "") return;
      CmmType * t = acc->left != nullptr ? strip_type (acc->left->item_type) : nullptr;
      if (acc->kind == ptrFieldExpr && t != nullptr && t->toPointerDeclarator () != nullptr)
         t = t->toPointerDeclarator ()->type_from;
      CmmClass * cls = complete_class (class_of_type (t));
      Sequence <CmmSimpleDecl *> cands;
      methods (cls, name, args, cands);
      CmmSimpleName * fn = new CmmSimpleName;
      fn->kind = simpleName;
      place (fn, acc->field_name);
      fn->id = name;
      if (cands.size () > 0)
      {
         CmmSimpleDecl * f = cands.get (0);
         fn->item_decl = f;
         fn->item_type = f->item_type;
         fn->item_owner = member_class (f);
         acc->item_decl = f;
         acc->item_type = f->item_type;
         call->item_type = op_result_type (f);
      }
      acc->field_name = fn;
   }

   /* (s.*mf) (x) => mf (&s, x), (p->*mf) (x) => mf (p, x) - ukazatel na metodu je
      ukazatel na funkci s objektem jako prvnim parametrem (fix_member_pointer) */
   void member_call (CmmCallExpr * call)
   {
      CmmExpr * left = call->left;
      while (left != nullptr && left->toSubexprExpr () != nullptr && left->toSubexprExpr ()->param != nullptr)
         left = left->toSubexprExpr ()->param;
      CmmBinaryExpr * be = left != nullptr ? left->toBinaryExpr () : nullptr;
      if (be == nullptr || (be->kind != dotMemberExpr && be->kind != arrowMemberExpr)) return;
      CmmExpr * obj = be->left;
      CmmExpr * mf = be->right;
      if (obj == nullptr || mf == nullptr) return;
      if (be->kind == dotMemberExpr)
      {
         CmmAddrExpr * a = new CmmAddrExpr;
         a->kind = addrExpr;
         place (a, obj);
         a->param = obj;
         CmmType * t = obj->item_type;
         if (t != nullptr)
         {
            CmmPointerDeclarator * pt = new CmmPointerDeclarator;
            pt->kind = pointerDeclarator;
            pt->type_from = t;
            a->item_type = pt;
         }
         obj = a;
      }
      // objekt odvozene tridy => (T *) obj (prvni parametr ukazatele na metodu T::*)
      CmmFunctionDeclarator * fdecl = nullptr;
      for (CmmType * ft = strip_type (mf->item_type); ft != nullptr; )
      {
         if ((fdecl = ft->toFunctionDeclarator ()) != nullptr) break;
         if (CmmPointerDeclarator * p = ft->toPointerDeclarator ()) ft = strip_type (p->type_from);
         else break;
      }
      CmmItem * first_param = fdecl != nullptr && fdecl->parameters != nullptr ? fdecl->parameters->first : nullptr;
      CmmSimpleDecl * this_param = first_param != nullptr ? first_param->toSimpleDecl () : nullptr;
      CmmClass * want = nullptr;
      if (this_param != nullptr)
      {
         CmmType * pt = strip_type (this_param->item_type);
         if (pt != nullptr && pt->toPointerDeclarator () != nullptr)
            want = complete_class (class_of_type (pt->toPointerDeclarator ()->type_from));
      }
      CmmType * ot = strip_type (obj->item_type);
      CmmClass * have = ot != nullptr && ot->toPointerDeclarator () != nullptr ?
                        complete_class (class_of_type (ot->toPointerDeclarator ()->type_from)) : nullptr;
      if (want != nullptr && have != nullptr && want != have)
      {
         CmmSimpleName * tn = new CmmSimpleName;
         tn->kind = simpleName;
         place (tn, obj);
         tn->id = want->item_name;
         tn->item_decl = want;
         tn->item_type = want;
         tn->type_flag = true;
         CmmSubexprExpr * sub = new CmmSubexprExpr;
         sub->kind = subexprExpr;
         sub->param = tn;
         sub->ptr = new CmmPtrSpecifierSect;
         sub->ptr->kind = ptrSpecifierSect;
         CmmPtrSpecifier * star = new CmmPtrSpecifier;
         star->kind = ptrSpecifier;
         star->cv_spec = new CmmCvSpecifier;
         star->cv_spec->kind = cvSpecifier;
         sub->ptr->add (star);
         sub->type_flag = true;
         place (sub, obj);
         CmmCastExpr * c = new CmmCastExpr;
         c->kind = castExpr;
         c->left = sub;
         c->right = obj;
         c->item_type = this_param->item_type;
         place (c, obj);
         obj = c;
      }
      call->left = mf;
      if (call->param_list == nullptr)
      {
         call->param_list = new CmmItemSect;
         call->param_list->kind = itemSect;
      }
      if (call->param_list->first != nullptr) call->param_list->first->insertBefore (obj);
      else call->param_list->add (obj);
      CmmType * ft = strip_type (mf->item_type);
      for (int guard = 0; ft != nullptr && guard < 10; guard ++)
      {
         if (CmmFunctionDeclarator * f = ft->toFunctionDeclarator ()) { call->item_type = f->type_from; break; }
         if (CmmPointerDeclarator * p = ft->toPointerDeclarator ()) ft = strip_type (p->type_from);
         else break;
      }
   }

   /* vyrazy primo pod uzlem b (seznam, operandy, prikazy) */
   CmmItem * lower_item (CmmItem * item)
   {
      if (item == nullptr || item->toExpr () == nullptr) return item;
      return lower (item->toExpr ());
   }

   void fix (CmmBasic * b)
   {
      if (CmmItemSect * sect = b->toItemSect ())
      {
         for (CmmItem * item = sect->first; item != nullptr; item = item->next)
            if (CmmExpr * x = item->toExpr ())
            {
               CmmExpr * y = lower (x);
               if (y != x)
               {
                  x->insertBefore (y);
                  x->remove ();
                  item = y;
               }
            }
         return;
      }
      if (CmmPostfixExpr * p = b->toPostfixExpr ()) p->left = lower (p->left);
      if (CmmUnaryExpr * u = b->toUnaryExpr ()) u->param = lower (u->param);
      if (CmmBinaryExpr * be = b->toBinaryExpr ())
      {
         be->left = lower (be->left);
         be->right = lower (be->right);
      }
      if (CmmAssignmentExpr * ae = b->toAssignmentExpr ()) ae->middle = lower (ae->middle);
      if (CmmSubexprExpr * se = b->toSubexprExpr ()) se->param = lower (se->param);
      if (CmmModernCastExpr * mc = b->toModernCastExpr ()) mc->param = lower (mc->param);
      if (CmmCastExpr * ce = b->toCastExpr ()) ce->right = lower (ce->right);
      if (CmmThrowExpr * te = b->toThrowExpr ()) te->inner_expr = lower (te->inner_expr);
      if (CmmSimpleStat * st = b->toSimpleStat ()) st->inner_expr = lower (st->inner_expr);
      if (CmmReturnStat * rs = b->toReturnStat ()) rs->return_expr = lower (rs->return_expr);
      if (CmmInitSimple * is = b->toInitSimple ()) is->inner_expr = lower (is->inner_expr);
      if (CmmIfStat * ifs = b->toIfStat ()) ifs->cond = lower_item (ifs->cond);
      if (CmmWhileStat * ws = b->toWhileStat ()) ws->cond = lower_item (ws->cond);
      if (CmmSwitchStat * sw = b->toSwitchStat ()) sw->cond = lower_item (sw->cond);
      if (CmmDoStat * ds = b->toDoStat ()) ds->cond_expr = lower (ds->cond_expr);
      if (CmmForStat * fs = b->toForStat ())
      {
         fs->iter_expr = lower (fs->iter_expr);
         fs->cond_expr = lower (fs->cond_expr);
         fs->step_expr = lower (fs->step_expr);
      }
      if (CmmSimpleDecl * d = b->toSimpleDecl ())
         for (int i = 0; i < d->construction_list.size (); i++)
            d->construction_list [i] = lower (d->construction_list.get (i));
   }

   /* (a + b).f (), (a + b).x - parser typ a + b neznal, polozka zustala bez deklarace */
   void member (CmmBasic * b)
   {
      if (CmmSubexprExpr * se = b->toSubexprExpr ())
      {
         if (se->param != nullptr && (se->item_type == nullptr || se->param->toCallExpr () != nullptr))
         {
            se->item_type = se->param->item_type;     // (a + b)
            // (p = q) - typ prirazeni urci az resolve_types => typ leve strany
            if (se->item_type == nullptr)
               if (CmmAssignmentExpr * ae = se->param->toAssignmentExpr ())
                  if (ae->kind != condExpr && ae->left != nullptr) se->item_type = ae->left->item_type;
         }
      }
      else if (CmmAccessExpr * acc = b->toAccessExpr ())
      {
         CmmSimpleName * fn = acc->field_name != nullptr ? acc->field_name->toSimpleName () : nullptr;
         if (fn == nullptr || fn->item_decl != nullptr) return;
         CmmClass * cls = nullptr;
         if (acc->kind == fieldExpr) cls = op_class (acc->left);
         else if (acc->kind == ptrFieldExpr && acc->left != nullptr)
         {
            // (p = q)->f () (Qt 2 QGList) - typ ukazatele z vyrazu v zavorkach
            CmmType * t = strip_type (acc->left->item_type);
            if (t != nullptr && t->toPointerDeclarator () != nullptr)
               cls = complete_class (class_of_type (t->toPointerDeclarator ()->type_from));
            if (cls != nullptr && is_cpp_class (cls)) cls = nullptr;
         }
         for (int guard = 0; cls != nullptr && guard < 100; guard ++)
         {
            if (cls->members != nullptr)
               for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
                  if (CmmSimpleDecl * d = item->toSimpleDecl ())
                     if (d->item_name == fn->id)
                     {
                        fn->item_decl = d;      // pretizenou metodu pak vybere resolve_overloads
                        fn->item_type = d->item_type;
                        fn->item_owner = cls;
                        acc->item_decl = d;
                        acc->item_type = d->item_type;
                        return;
                     }
            cls = base_class (cls);
         }
      }
      else if (CmmCallExpr * call = b->toCallExpr ())
      {
         if (call->item_type != nullptr || call->left == nullptr) return;
         CmmSimpleDecl * d = convSimpleDecl (call->left->item_decl);
         if (d != nullptr && (d->is_function || is_func_decl (d))) call->item_type = op_result_type (d);
      }
   }

   void add (string name, CmmBasic * value) override { visit (value); }

   void visit (CmmBasic * b)
   {
      if (b == nullptr) return;
      if (CmmExtern * ext = b->toExtern ())
         if (ext->language == "C++" || ext->language == "\"C++\"")
            return;   // deklarace trid C++
      if (CmmSimpleDecl * fd = b->toSimpleDecl ())
         if (fd->body != nullptr)
         {
            CmmSimpleDecl * save = cur_func;
            cur_func = fd;
            b->subitems (this);
            visit (fd->body);
            cur_func = save;
            fix (b);
            if (count > 0)
               if (CmmCallExpr * call = b->toCallExpr ()) explicit_call (call);
            member (b);
            return;
         }
      b->subitems (this);      // nejdriv vnorene vyrazy (p + q + r: (p + q) je uz volani)
      if (count > 0)
         if (CmmCallExpr * call = b->toCallExpr ()) explicit_call (call);
      if (CmmCallExpr * call = b->toCallExpr ()) member_call (call);
      if (CmmSimpleDecl * d = b->toSimpleDecl ())
         if (d->body != nullptr) visit (d->body);
      if (CmmClass * cls = b->toClass ())
         if (cls->members != nullptr)
            for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
               visit (item);
      fix (b);
      member (b);   // i bez operatoru: (p = q)->f () (Qt 2)
   }
};


/* ======================================================================

   Vnorene tridy (class G { struct D { ... }; D e; };) - cmm_main.cc hned po
   resolve_program_late_names: trida s definici uvnitr jine tridy se presune na
   uroven vnejsi tridy (pred ni) a dostane jmeno G_D (item_name i mod_rename;
   generator jmena metod G_D_get).
   Jmena uz jsou navazana (item_decl), presun je tedy jen pro generatory, ktere
   prochazeji tridy na nejvyssi urovni (metody vnorene tridy driv chybely -
   "Unknown external function D_get").

   ====================================================================== */

/* vycet ve tride (Qt 2: QTextStream { enum { bin = 0x0002 ... } }, QEvent::Type): v C
   globalni jmena => prefix tridy (T_bin, T_Type) - mod_rename */
static void rename_class_enums (CmmClass * cls)
{
   if (cls == nullptr || cls->members == nullptr || cls->template_decl != nullptr) return;
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmEnum * en = item->toEnum ())
      {
         if (en->name != "" && en->mod_rename == "") en->mod_rename = cls->item_name + "_" + en->name;
         if (en->enum_items != nullptr)
            for (CmmEnumItem * e = en->enum_items->first; e != nullptr; e = e->next)
               e->mod_rename = cls->item_name + "_" + (e->mod_rename != "" ? e->mod_rename : e->name);
      }
}

static void hoist_class (CmmClass * outer, CmmItemSect * list, int depth)
{
   rename_class_enums (outer);
   if (outer == nullptr || outer->members == nullptr || outer->template_decl != nullptr || depth > 20) return;
   // vycty tridy pred ni (i pred vnorene tridy - QPixmap::QPixmapData pouziva QPixmap::Optimization)
   CmmItem * en_item = outer->members->first;
   while (en_item != nullptr)
   {
      CmmItem * next = en_item->next;
      if (CmmEnum * en = en_item->toEnum ())
         if (en->mod_rename != "" || en->name == "")
         {
            en_item->remove ();
            outer->insertBefore (en);
         }
      en_item = next;
   }
   CmmItem * item = outer->members->first;
   while (item != nullptr)
   {
      CmmItem * next = item->next;
      CmmClass * inner = item->toClass ();
      if (inner != nullptr && inner->members != nullptr && inner->template_decl == nullptr && inner->item_name != "")
      {
         inner->item_name = outer->item_name + "_" + inner->item_name;
         inner->mod_rename = inner->item_name;
         item->remove ();
         outer->insertBefore (inner);
         hoist_class (inner, list, depth + 1);
      }
      item = next;
   }
}

void hoist_nested_classes (CmmItemSect * list)
{
   if (list == nullptr) return;
   for (CmmItem * item = list->first; item != nullptr; item = item->next)
   {
      if (CmmClass * cls = item->toClass ())
         hoist_class (cls, list, 0);
      else if (CmmNamespace * ns = item->toNamespace ())
         hoist_nested_classes (ns->members);
      else if (CmmExtern * ext = item->toExtern ())
      {
         if (ext->language == "C++" || ext->language == "\"C++\"") continue;   // tridy C++ (Qt 5) - beze zmeny
         hoist_nested_classes (ext->members);
      }
   }
}

/* cmm_main.cc: po resolve_program_late_names, pred resolve_temps a resolve_overloads */
void lower_operators (CmmItemSect * list)
{
   if (list == nullptr) return;
   OperatorLower ops;
   ops.casts = 0;
   ops.collect (list);
   // cecko: i bez operatoru - int (x) => (int) x (functional_cast)
   for (CmmItem * item = list->first; item != nullptr; item = item->next)
      ops.visit (item);
}

/* ======================================================================

   Konverzni operatory trid C-- (operator int (), operator const char * () const)

   Parser (CmmCompiler::convert_conversion_decl, z on_simple_item): deklarace
   operator T () [const] - ve tride i mimo ni (A::operator T () const {...}) - se
   prepise na obycejnou metodu  T operator_conv_<kod> () [const]  (kod typu ov_code:
   i int, Pc const char *, ...).  Dal je to metoda jako ostatni (generatory,
   resolve_overloads, test-self).

   lower_conv_operators (cmm_main.cc za prvnim resolve_types): objekt tridy C-- (ne
   ukazatel), ktera ma (i zdedeny) konverzni operator, pouzity tam, kde se ceka jiny
   typ nez trida, dostane volani  x.operator_conv_<kod> ():
     - inicializace a prirazeni promenne (int k = a; k = a; p = s),
     - argument funkce podle typu parametru (strlen (s)), return ve funkci,
     - pretypovani (int) a, int (a), static_cast <int> (a),
     - podminka (if (p), while, for, do, !p, p && q, p ? x : y),
     - aritmetika a porovnani s ne-objektem (a + 1, p == 0), kdyz trida nema
       operator (lower_operators uz a + b na volani prepsal),
     - index s [i] bez operator[] (ukazatel).
   Vybere se operator s typem nejblizsim cili: stejny kod typu, pak ukazatel pro
   ukazatel, cislo pro cislo, cokoli pro podminku.

   ====================================================================== */

class ConvOperatorLower : public TreeIfc
{
public:
   CmmSimpleDecl * func;
   int changed;
   ConvOperatorLower () : func (nullptr), changed (0) { }

   static bool is_conv_method (CmmSimpleDecl * d)
   {
      return d != nullptr && d->item_name.substr (0, 14) == "operator_conv_";
   }

   /* konverzni operatory tridy (i zdedene; odvozena trida zakryva stejny kod) */
   void conv_methods (CmmClass * cls, Sequence <CmmSimpleDecl *> & result)
   {
      for (int guard = 0; cls != nullptr && guard < 100; guard ++)
      {
         if (cls->members != nullptr)
            for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
               if (CmmSimpleDecl * d = item->toSimpleDecl ())
                  if (is_conv_method (d))
                  {
                     bool hidden = false;
                     for (int i = 0; i < result.size (); i++)
                        if (result.get (i)->item_name == d->item_name) hidden = true;
                     if (! hidden) result.add (d);
                  }
         cls = base_class (cls);
      }
   }

   static bool code_pointer (string c) { return c.length () > 0 && c [0] == 'P'; }
   static bool code_number (string c)
   {
      return ov_integral (c) || c == "f" || c == "d";
   }

   /* shoda vysledku konverze s cilem: 4 stejny typ, 3 ukazatel / void *, 2 cislo,
      1 podminka (bool), 0 nehodi se */
   int score (CmmSimpleDecl * m, CmmType * target, bool cond)
   {
      string rc = ov_code (op_result_type (m), false);
      if (target == nullptr) return cond && (code_pointer (rc) || code_number (rc)) ? 1 : 0;
      string tc = ov_code (target, false);
      if (rc == tc) return 4;
      if (code_pointer (rc) && code_pointer (tc))
         return (tc == "Pv" || rc == "Pv") ? 3 : 0;
      if (code_number (rc) && code_number (tc)) return 2;
      if (tc == "b" && (code_pointer (rc) || code_number (rc))) return 1;
      return 0;
   }

   static void place (CmmBasic * node, CmmBasic * from)
   {
      node->src_file = from->src_file;
      node->src_line = from->src_line;
      node->src_col = from->src_col;
   }

   /* x => x.operator_conv_<kod> () - target nullptr a cond => podminka */
   CmmExpr * conv (CmmExpr * x, CmmType * target, bool cond)
   {
      if (x == nullptr) return x;
      if (target != nullptr)
      {
         if (class_of_type (target) != nullptr) return x;   // cil je trida (kopie, prevodni konstruktor)
         if (target->toReferenceDeclarator () != nullptr) target = target->toReferenceDeclarator ()->type_from;
      }
      CmmClass * cls = op_class (x);
      if (cls == nullptr || is_string_class (cls) || is_container_class (cls)) return x;
      Sequence <CmmSimpleDecl *> ms;
      conv_methods (cls, ms);
      if (ms.size () == 0) return x;
      CmmSimpleDecl * best = nullptr;
      int bs = 0;
      for (int i = 0; i < ms.size (); i++)
      {
         int s = score (ms.get (i), target, cond);
         if (s > bs) { bs = s; best = ms.get (i); }
      }
      if (best == nullptr) return x;
      CmmCallExpr * call = new CmmCallExpr;
      call->kind = callExpr;
      place (call, x);
      call->param_list = new CmmItemSect;
      CmmFieldExpr * fe = new CmmFieldExpr;      // x.operator_conv_i ()
      fe->kind = fieldExpr;
      place (fe, x);
      if (x->up != nullptr) x->remove ();
      fe->left = x;
      CmmSimpleName * fn = new CmmSimpleName;
      fn->kind = simpleName;
      place (fn, x);
      fn->id = best->item_name;
      fn->item_decl = best;
      fn->item_type = best->item_type;
      fn->item_owner = member_class (best);
      fe->field_name = fn;
      fe->item_decl = best;
      fe->item_type = best->item_type;
      call->left = fe;
      call->item_type = op_result_type (best);
      changed ++;
      return call;
   }

   /* prvek seznamu (argument) */
   void conv_in_list (CmmItem * a, CmmType * target)
   {
      CmmExpr * x = a->toExpr ();
      if (x == nullptr) return;
      CmmItem * next = x->next;
      CmmItemSect * up = x->up != nullptr ? x->up->toItemSect () : nullptr;
      CmmExpr * y = conv (x, target, false);
      if (y == x || up == nullptr) return;
      if (next != nullptr) next->insertBefore (y);
      else up->add (y);
   }

   CmmItem * cond_item (CmmItem * c)
   {
      if (c == nullptr) return c;
      if (CmmSimpleStat * st = c->toSimpleStat ())
      {
         st->inner_expr = conv (st->inner_expr, nullptr, true);
         return c;
      }
      if (CmmExpr * x = c->toExpr ()) return conv (x, nullptr, true);
      return c;
   }

   static bool arith_kind (CmmKind k)
   {
      return k == addExpr || k == subExpr || k == mulExpr || k == divExpr || k == modExpr ||
             k == eqExpr || k == neExpr || k == ltExpr || k == gtExpr || k == leExpr || k == geExpr ||
             k == bitAndExpr || k == bitOrExpr || k == bitXorExpr || k == shlExpr || k == shrExpr;
   }

   void fix (CmmBasic * b)
   {
      if (CmmReturnStat * rs = b->toReturnStat ())
         if (func != nullptr && rs->return_expr != nullptr)
            rs->return_expr = conv (rs->return_expr, decl_result_type (func), false);

      if (CmmSimpleDecl * d = b->toSimpleDecl ())
         if (d->init != nullptr && d->init->value != nullptr && ! d->is_function)
            if (CmmInitSimple * is = d->init->value->toInitSimple ())
               is->inner_expr = conv (is->inner_expr, d->item_type, false);

      if (CmmAssignmentExpr * ae = b->toAssignmentExpr ())
      {
         if (ae->kind == condExpr)
            ae->left = conv (ae->left, nullptr, true);
         else if (ae->left != nullptr && op_class (ae->left) == nullptr)
            ae->right = conv (ae->right, ae->left->item_type, false);
      }
      else if (CmmBinaryExpr * be = b->toBinaryExpr ())
      {
         if (be->kind == logAndExpr || be->kind == logOrExpr)
         {
            be->left = conv (be->left, nullptr, true);
            be->right = conv (be->right, nullptr, true);
         }
         else if (arith_kind (be->kind) && be->left != nullptr && be->right != nullptr)
         {
            bool l = op_class (be->left) != nullptr, r = op_class (be->right) != nullptr;
            if (l && ! r) be->left = conv (be->left, be->right->item_type, false);
            if (r && ! l) be->right = conv (be->right, be->left->item_type, false);
         }
      }

      if (CmmUnaryExpr * u = b->toUnaryExpr ())
         if (u->kind == logNotExpr) u->param = conv (u->param, nullptr, true);

      if (CmmCastExpr * ce = b->toCastExpr ())
         ce->right = conv (ce->right, ce->item_type, false);
      if (CmmModernCastExpr * mc = b->toModernCastExpr ())
         mc->param = conv (mc->param, mc->item_type, false);

      if (CmmIndexExpr * ix = b->toIndexExpr ())
      {
         CmmClass * cls = op_class (ix->left);
         if (cls != nullptr)
         {
            Sequence <CmmSimpleDecl *> ms;
            conv_methods (cls, ms);
            for (int i = 0; i < ms.size (); i++)
               if (code_pointer (ov_code (op_result_type (ms.get (i)), false)))
               {
                  CmmType * rt = op_result_type (ms.get (i));
                  ix->left = conv (ix->left, rt, false);
                  // typ prvku (parser typ s [i] u objektu neurcil) - generatory podle nej ctou bajt
                  CmmType * pt = strip_type (rt);
                  if (pt != nullptr && pt->toPointerDeclarator () != nullptr)
                     ix->item_type = pt->toPointerDeclarator ()->type_from;
                  break;
               }
         }
      }

      if (CmmCallExpr * call = b->toCallExpr ())
      {
         CmmSimpleDecl * f = called_decl (call);
         if (f != nullptr && call->param_list != nullptr)
         {
            CmmItemSect * params = params_of (f);
            CmmItem * p = params != nullptr ? params->first : nullptr;
            CmmItem * a = call->param_list->first;
            while (a != nullptr && p != nullptr)
            {
               CmmItem * next = a->next;
               if (CmmSimpleDecl * pd = p->toSimpleDecl ())
                  if (! is_void_param (pd))
                     conv_in_list (a, pd->item_type);
               a = next;
               p = p->next;
            }
         }
      }

      if (CmmIfStat * ifs = b->toIfStat ()) ifs->cond = cond_item (ifs->cond);
      if (CmmWhileStat * ws = b->toWhileStat ()) ws->cond = cond_item (ws->cond);
      if (CmmDoStat * ds = b->toDoStat ()) ds->cond_expr = conv (ds->cond_expr, nullptr, true);
      if (CmmForStat * fs = b->toForStat ()) fs->cond_expr = conv (fs->cond_expr, nullptr, true);
   }

   void add (string name, CmmBasic * value) override { visit (value); }

   void visit (CmmBasic * b)
   {
      if (b == nullptr) return;
      if (b->toTemplate () != nullptr) return;   // nerozvinuta sablona
      if (CmmExtern * ext = b->toExtern ())
         if (ext->language == "C++" || ext->language == "\"C++\"")
            return;
      if (CmmSimpleDecl * d = b->toSimpleDecl ())
         if (d->body != nullptr)
         {
            b->subitems (this);
            CmmSimpleDecl * save = func;
            func = d;
            visit (d->body);
            func = save;
            fix (b);
            return;
         }
      b->subitems (this);   // nejdriv vnorene vyrazy (i polozky seznamu a members tridy)
      fix (b);
   }
};


/* ======================================================================

   Implicitni kopirovaci konstruktor (Qt 2: QPoint w (v), QSize (s)) - cmm_main.cc
   pred resolve_ctors: trida C-- bez vlastniho T (const T &), argument je objekt
   T (nebo odvozene tridy):
      T w (v);   =>  T w = v;      (kopie jako prirazeni - generatory ji umi)
      T (v)      =>  v             (docasny objekt - hodnota v)
   Driv "Class T has no constructor with 1 arguments".  new T (v) zatim ne.

   ====================================================================== */

static bool copy_ctor_source (CmmClass * c, CmmExpr * e)
{
   if (c == nullptr || e == nullptr || is_cpp_class (c) || is_string_class (c) || is_container_class (c)) return false;
   CmmClass * ec = class_of_type (e->item_type);
   if (ec == nullptr || (ec != c && ! ov_derived (c, ec))) return false;
   CmmType * et = strip_type (e->item_type);
   if (et != nullptr && et->toPointerDeclarator () != nullptr) return false;
   Sequence <CmmSimpleDecl *> list;
   constructors (c, list);
   for (int i = 0; i < list.size (); i++)
   {
      CmmItemSect * ps = params_of (list.get (i));
      CmmSimpleDecl * p = ps != nullptr && ps->first != nullptr ? ps->first->toSimpleDecl () : nullptr;
      if (p != nullptr && class_of_type (p->item_type) == c) return false;   // vlastni T (const T &)
   }
   return true;
}

class CopyCtorLower : public TreeIfc
{
public:
   int changed;
   CopyCtorLower () : changed (0) { }

   CmmExpr * lower (CmmExpr * e)
   {
      if (e == nullptr) return e;
      CmmCallExpr * call = e->toCallExpr ();
      if (call == nullptr || call->left == nullptr || call->param_list == nullptr) return e;
      if (call->left->kind != simpleName && call->left->kind != compoundName) return e;
      CmmClass * c = complete_class (convClass (call->left->item_decl));
      CmmItem * a = call->param_list->first;
      if (c == nullptr || a == nullptr || a->next != nullptr || a->toExpr () == nullptr) return e;
      CmmExpr * x = a->toExpr ();
      if (! copy_ctor_source (c, x)) return e;
      x->remove ();
      changed ++;
      return x;
   }

   void fix (CmmBasic * b)
   {
      if (CmmItemSect * sect = b->toItemSect ())
      {
         for (CmmItem * item = sect->first; item != nullptr; item = item->next)
            if (CmmExpr * x = item->toExpr ())
            {
               CmmExpr * y = lower (x);
               if (y != x)
               {
                  x->insertBefore (y);
                  x->remove ();
                  item = y;
               }
            }
         return;
      }
      if (CmmReturnStat * rs = b->toReturnStat ()) rs->return_expr = lower (rs->return_expr);
      if (CmmInitSimple * is = b->toInitSimple ()) is->inner_expr = lower (is->inner_expr);
      if (CmmSimpleStat * st = b->toSimpleStat ()) st->inner_expr = lower (st->inner_expr);
      if (CmmBinaryExpr * be = b->toBinaryExpr ())
      {
         be->left = lower (be->left);
         be->right = lower (be->right);
      }
      if (CmmSimpleDecl * d = b->toSimpleDecl ())
         if (d->construction_list.size () == 1 && d->init == nullptr && ! d->is_function)
         {
            CmmClass * c = complete_class (class_of_type (d->item_type));
            CmmExpr * x = d->construction_list.get (0);
            CmmType * dt = strip_type (d->item_type);
            if (c != nullptr && dt != nullptr && dt->toPointerDeclarator () == nullptr &&
                dt->toReferenceDeclarator () == nullptr && copy_ctor_source (c, x))
            {
               CmmInitSimple * is = new CmmInitSimple;
               is->kind = initSimple;
               is->src_file = x->src_file; is->src_line = x->src_line; is->src_col = x->src_col;
               if (x->up != nullptr) x->remove ();
               is->inner_expr = x;
               CmmInitializer * in = new CmmInitializer;
               in->kind = initializerKind;
               in->src_file = x->src_file; in->src_line = x->src_line; in->src_col = x->src_col;
               in->value = is;
               d->init = in;
               d->construction_list.clear ();
               if (CmmFunctionDeclarator * fd = d->declarator != nullptr ? d->declarator->toFunctionDeclarator () : nullptr)
                  if (fd->all_values && fd->inner_declarator != nullptr)
                     d->declarator = fd->inner_declarator;      // T w (v) => T w
               changed ++;
            }
         }
   }

   void add (string name, CmmBasic * value) override { visit (value); }

   void visit (CmmBasic * b)
   {
      if (b == nullptr) return;
      if (b->toTemplate () != nullptr) return;
      if (CmmExtern * ext = b->toExtern ())
         if (ext->language == "C++" || ext->language == "\"C++\"")
            return;
      b->subitems (this);
      if (CmmSimpleDecl * d = b->toSimpleDecl ())
         if (d->body != nullptr) visit (d->body);
      fix (b);
   }
};

/* cmm_main.cc: pred resolve_ctors */
void lower_copy_ctors (CmmItemSect * list)
{
   if (list == nullptr) return;
   CopyCtorLower c;
   for (CmmItem * item = list->first; item != nullptr; item = item->next)
      c.visit (item);
}

/* cmm_main.cc: za prvnim resolve_types; true => neco se zmenilo (pak resolve_types) */
bool lower_conv_operators (CmmItemSect * list)
{
   if (list == nullptr) return false;
   ConvOperatorLower c;
   for (CmmItem * item = list->first; item != nullptr; item = item->next)
      c.visit (item);
   return c.changed > 0;
}

/* ======================================================================

   cout << a << b << endl;  (cerr, endl; C++ iostream) => printf / dprintf

   Prikaz  cout << x << "text" << endl;  se prepise na carkovy retezec volani
   printf (fmt, x), printf ("text"), printf ("\n")  - vsechny generatory volani
   printf uz znaji.  Format podle typu operandu (get_type_number).
   cerr: fflush (0) (cerr je v C++ svazany s cout), pak dprintf (2, fmt, ...).
   Prepis je az po resolve_types (typy operandu jsou znamy); pak se typy
   doplni znovu (cmm_main.cc).  Pozn.: jmeno cout / cerr je znacka, pokud
   neni deklarovane (deklarace ma prednost - neni overovano).

   ====================================================================== */

/* posledni jmeno (cout, std::cout, endl, std::endl), jinak "" */
static string stream_name (CmmExpr * e)
{
   CmmName * n = e != nullptr ? e->toName () : nullptr;
   return n != nullptr ? get_short_name (n) : "";
}

/* jmeno koreni retezce << (cout / cerr), jinak "" */
static string stream_root (CmmExpr * e)
{
   CmmBinaryExpr * be = e->toBinaryExpr ();
   while (be != nullptr && be->kind == shlExpr)
   {
      e = be->left;
      be = e->toBinaryExpr ();
   }
   string name = stream_name (e);
   if (name == "cout" || name == "cerr")
      return name;
   return "";
}

/* volani  fname (args)  s argumenty v poradi */
static CmmExpr * stream_call (string fname, CmmExpr * a1, CmmExpr * a2, CmmExpr * a3)
{
   CmmCallExpr * call = new CmmCallExpr;
   CmmSimpleName * fn = new CmmSimpleName;
   fn->id = fname;
   call->left = fn;
   call->param_list = new CmmItemSect;
   if (a1 != nullptr) call->param_list->add (a1);
   if (a2 != nullptr) call->param_list->add (a2);
   if (a3 != nullptr) call->param_list->add (a3);
   return call;
}

static CmmExpr * stream_text (string text)      /* retezec ve tvaru "..." */
{
   CmmStringValue * sv = new CmmStringValue;
   sv->value = "\"" + text + "\"";
   sv->cont = new CmmStringCont;          /* bez dalsich casti (generatory ji ceka) */
   return sv;
}

/* printf (fmt) nebo dprintf (2, fmt) - podle proudu */
static CmmExpr * stream_print (bool err, string fmt, CmmExpr * value)
{
   if (err)
   {
      CmmIntValue * fd = new CmmIntValue;
      fd->value = "2";
      return stream_call ("dprintf", fd, stream_text (fmt), value);
   }
   return stream_call ("printf", stream_text (fmt), value, nullptr);
}

/* carkovy retezec: acc, call */
static CmmExpr * stream_add (CmmExpr * acc, CmmExpr * call)
{
   if (acc == nullptr) return call;
   CmmCommaExpr * ce = new CmmCommaExpr;
   ce->left = acc;
   ce->right = call;
   ce->kind = commaExpr;   /* vychozi kind je binaryExpr - generatory cekaji commaExpr */
   return ce;
}

/* jeden operand za <<, navazany na acc */
static CmmExpr * stream_item (CmmExpr * right, bool err, CmmExpr * acc)
{
   if (err)     /* cerr: nejdriv se vyprazdni stdout (cerr.tie) */
   {
      CmmIntValue * zero = new CmmIntValue;
      zero->value = "0";
      acc = stream_add (acc, stream_call ("fflush", zero, nullptr, nullptr));
   }
   if (stream_name (right) == "endl")
      return stream_add (acc, stream_print (err, "\\n", nullptr));

   if (CmmStringValue * sv = right->toStringValue ())
   {
      /* text: '%' se zdvojuje (printf) - hodnota je uvnitr uvozovek */
      string text = "";
      string v = sv->value;
      for (size_t i = 1; i + 1 < v.size (); i++)
      {
         if (v [i] == '%') text += "%%";
         else text += v [i];
      }
      return stream_add (acc, stream_print (err, text, nullptr));
   }

   string mark = "%d";
   CmmType * t = right->item_type;
   int inx = get_type_number (right);
   if (CmmSimpleType * st = t != nullptr ? t->toSimpleType () : nullptr)
      if (st->a_char && inx == intInx) mark = "%c";
   if (t != nullptr && is_string (t)) mark = "%s";
   else if (CmmArrayDeclarator * arr = t != nullptr ? t->toArrayDeclarator () : nullptr)   /* char pole */
   {
      if (CmmSimpleType * from = arr->type_from != nullptr ? arr->type_from->toSimpleType () : nullptr)
         if (from->a_char) mark = "%s";
   }
   else if (inx == unsignedIntInx) mark = "%u";
   else if (inx == longInx) mark = "%ld";
   else if (inx == unsignedLongInx) mark = "%lu";
   else if (inx == floatInx || inx == doubleInx) mark = "%g";
   else if (inx == pointerInx) mark = "%p";
   else if (inx == charPtrInx || inx == stringInx) mark = "%s";
   return stream_add (acc, stream_print (err, mark, right));
}

/* cout << a << b  =>  carkovy retezec volani (zleva doprava) */
static CmmExpr * stream_chain (CmmExpr * e, bool err, CmmExpr * acc)
{
   CmmBinaryExpr * be = e->toBinaryExpr ();
   if (be != nullptr && be->kind == shlExpr)
   {
      acc = stream_chain (be->left, err, acc);
      return stream_item (be->right, err, acc);
   }
   return acc;     /* koren: cout / cerr */
}

class StreamLower : public TreeIfc
{
public:
   void add (string name, CmmBasic * value) override { visit (value); }
   void visit (CmmBasic * b)
   {
      if (b == nullptr) return;
      if (CmmSimpleStat * st = b->toSimpleStat ())
         if (st->inner_expr != nullptr && st->inner_expr->toBinaryExpr () != nullptr &&
             st->inner_expr->toBinaryExpr ()->kind == shlExpr && stream_root (st->inner_expr) != "")
            st->inner_expr = stream_chain (st->inner_expr, stream_root (st->inner_expr) == "cerr", nullptr);
      b->subitems (this);
   }
};

/* cmm_main.cc: po resolve_types, pred generatory */
void lower_streams (CmmItemSect * list)
{
   if (list == nullptr) return;
   StreamLower lower;
   for (CmmItem * item = list->first; item != nullptr; item = item->next)
      lower.visit (item);
}



CLOSE_NAMESPACE

/* kate: indent-width 1; show-tabs true; replace-tabs true; remove-trailing-spaces all */
