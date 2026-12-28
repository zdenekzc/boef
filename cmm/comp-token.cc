
/* comp-token.cc - tokens: getToken (tokens read ahead, changes for library headers and sources of C), compound literals, attributes, recent tokens (split from comp.cc, docs/refactoring.md R12) */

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

OPEN_NAMESPACE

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

/* getToken, the current token is auto */
void CmmCompiler::ahead_auto ()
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
   if (same) pq.txt.change (0, type_name);
   pq_load (0);
   pq_pos = 1;
}

/* getToken, the current token is inline in a library header */
void CmmCompiler::ahead_inline_namespace ()
{
   // inline namespace N { ... }: inline is left out
   pq_push ();                       // [inline]
   raw_token ();
   if (symbol == KEYWORD_namespace)
   {
      inline_namespace = true;
      tokenTag = pq.tag.get (0);   // (cmm --dcl: the text of the block starts with inline)
      pq.clear ();
   }
   else
   {
      pq_push ();                    // [inline, next]
      pq_load (0);
      pq_pos = 1;
   }
}

/* getToken, the current token is the name L or U in a source of C */
void CmmCompiler::ahead_wide_literal ()
{
   // a source of C: wchar_t table [] = L"..."; (uint32_t pairs [] = U"..."; too) - a wide string as the value of an array is the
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
      pq.clear ();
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
      pq.clear ();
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

/* getToken, the current token is [ after { or , in a source of C */
void CmmCompiler::ahead_index_designator ()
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

/* getToken, the current token is the name of a type at the start of a declaration in a source of C */
void CmmCompiler::ahead_typedef_declarator ()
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

/* getToken, the current token is a word of a simple type or the name of a type */
void CmmCompiler::ahead_cv_after_type ()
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

/* getToken, the current token is struct, class, union or enum at the start of a declaration; true: the next token is delivered already (getToken returns) */
bool CmmCompiler::ahead_elaborated_type ()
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
       (pq.symbol.get (0) == KEYWORD_struct || pq.symbol.get (0) == KEYWORD_union) &&
       cmm_c_source ())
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
         fwd->style = pq.symbol.get (0) == KEYWORD_union ? unionStyle : structStyle;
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
          cmm_c_source ())
         if (CmmClass * bc = lookup (pq.txt.get (1))->toClass ())
            if (bc->members != nullptr)
            {
               embed_pending = bc;
               pq.clear ();
               pq_pos = 0;
               int keep = last_symbol;
               getToken ();            // the token after struct B ;
               last_symbol = keep == LBRACE ? LBRACE : last_symbol;
               return true;
            }
   }
   pq_load (drop ? 1 : 0);
   pq_pos = drop ? 2 : 1;
   return false;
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
   if (enum_tail == 1 && pq_pos >= pq.size ())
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
   if (pq_pos < pq.size ())
   {
      // a token read ahead
      pq_load (pq_pos);
      pq_pos ++;
      if (pq_pos >= pq.size ())
      {
         pq.clear ();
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
      if (symbol == LPAREN && func_depth > 0 && cmm_c_source () &&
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
         ahead_auto ();                         // auto * t = static_cast <T *> (o): auto is T
      else if (lib && symbol == KEYWORD_inline)
         ahead_inline_namespace ();             // inline namespace N: without inline
      else if (lib_src && symbol == IDENT && (tokenTxt == "L" || tokenTxt == "U") &&   // (U"...": char32_t, bim)
               cmm_c_source ())
         ahead_wide_literal ();                 // L'x', L"..." of a source of C: numbers
      else if (lib_src && symbol == LBRACKET && (last_symbol == LBRACE || last_symbol == COMMA) &&
               cmm_c_source ())
         ahead_index_designator ();             // { [index] = value } of a source of C
      else if (lib_src && symbol == IDENT && cmm_c_source () &&
               (last_symbol == SEMICOLON || last_symbol == LBRACE || last_symbol == RBRACE || last_symbol == KEYWORD_extern ||
                last_symbol == LPAREN || last_symbol == COMMA) &&   // (a parameter: void f (size_t (* output) (size_t, uint8_t *)))
               type_word_before_cv ())
         ahead_typedef_declarator ();           // T (* p) (...) of a source of C; T const x
      else if ((simple_type_keyword (symbol) && ! simple_type_keyword (last_symbol) &&
                last_symbol != KEYWORD_const && last_symbol != KEYWORD_volatile) ||
               (symbol == IDENT && type_word_before_cv ()))
         ahead_cv_after_type ();                // unsigned char const x: const before the type
      // (in a source of C-- too, since 2026-12-26: struct Rec rec = { 7 }; was the declaration
      // struct Rec and the expression rec = { 7 } - an error, and struct Rec rec; declared nothing)
      else if ((symbol == KEYWORD_struct || symbol == KEYWORD_class || symbol == KEYWORD_union || symbol == KEYWORD_enum) &&
               (last_symbol == SEMICOLON || last_symbol == LBRACE || last_symbol == RBRACE || last_symbol == COLON))
         { if (ahead_elaborated_type ()) return; } // struct X * d; of a known class: without struct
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
   if (symbol == IDENT && last_symbol == KEYWORD_struct && pq.size () == 0 && recent_token (1) == "typedef" &&
       lookup ("__cm_struct_" + tokenTxt) != nullptr && lookup ("__cm_struct_" + tokenTxt)->toClass () != nullptr)
      tokenTxt = "__cm_struct_" + tokenTxt;
   // library header: elaborated type in a parameter or a result (struct tm * gmtime (const struct tm *)):
   // the keyword is left out, the name is the type
   // (--lib-headers: also in the compiled source - void f (struct timespec * t))
   while ((symbol == KEYWORD_struct || symbol == KEYWORD_class || symbol == KEYWORD_union || symbol == KEYWORD_enum) &&
          lib_tpl_params == 0 &&
          // (a source of C-- without library headers too, since 2026-12-26: int low (union Num n))
          (cmm_lib_dirs.size () == 0 || cmm_lib_file (getTokenFileInx ()) || cmm_lib_main != ""))
   {
      int elab_keyword = symbol;
      string prev = recent_token (0);
      // (new struct sigaction; in the compiled source)
      // (mutable struct stat64 st; in a class - QFSFileEnginePrivate)
      bool drop = prev == "(" || prev == "," || prev == "const" || prev == "extern" || prev == "static" || prev == "mutable" ||
                  prev == "volatile" || prev == "sizeof" || (prev == "new" && cmm_lib_main != "" && symbol != KEYWORD_enum);
      if (! drop) break;
      // static const union { ... } x = ...; - a class with a body stays (decl_class)
      if (pq.size () == 0 && symbol != KEYWORD_enum && (prev == "const" || prev == "static" || prev == "volatile" || prev == "mutable"))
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
            pq.clear ();
         }
      }
      else raw_token ();
      if (symbol == IDENT && lookup ("__cm_struct_" + tokenTxt) != nullptr && lookup ("__cm_struct_" + tokenTxt)->toClass () != nullptr)
         tokenTxt = "__cm_struct_" + tokenTxt;   // f (struct stat64 * buf)
      // a source of C: struct TT_Font * in a parameter, with no declaration of the struct before
      // (toaru/text.h names it only in its prototypes) - C declares it there: a struct that is
      // only declared. (Without it the name was no type and the parameter was lost.)
      else if (symbol == IDENT && (elab_keyword == KEYWORD_struct || elab_keyword == KEYWORD_union) && global_scope != nullptr &&
               cmm_c_source () && lookup (tokenTxt) == nullptr)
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

void CmmTokenList::clear ()
{
   symbol.clear (); kind.clear (); txt.clear (); val.clear ();
   sym.clear (); file.clear (); line.clear (); col.clear (); tag.clear ();
}

void CmmTokenList::add (int a_symbol, int a_kind, string a_txt, string a_val, int a_sym, int a_file, int a_line, int a_col, int a_tag)
{
   symbol.add (a_symbol); kind.add (a_kind); txt.add (a_txt); val.add (a_val);
   sym.add (a_sym); file.add (a_file); line.add (a_line); col.add (a_col); tag.add (a_tag);
}

void CmmTokenList::add_from (CmmTokenList & from, int k)
{
   add (from.symbol.get (k), from.kind.get (k), from.txt.get (k), from.val.get (k),
        from.sym.get (k), from.file.get (k), from.line.get (k), from.col.get (k), from.tag.get (k));
}

void CmmTokenList::pop ()
{
   symbol.pop (); kind.pop (); txt.pop (); val.pop ();
   sym.pop (); file.pop (); line.pop (); col.pop (); tag.pop ();
}

void CmmCompiler::pq_push ()
{
   pq.add (symbol, (int) tokenKind, tokenTxt, tokenVal, (int) tokenSym, getTokenFileInx (), getTokenLine (), getTokenCol (), tokenTag);
}

void CmmCompiler::pq_load (int inx)
{
   symbol = pq.symbol.get (inx);
   tokenKind = (TokenKind) pq.kind.get (inx);
   tokenTxt = pq.txt.get (inx);
   tokenVal = pq.val.get (inx);
   tokenSym = (char) pq.sym.get (inx);
   setTokenFileInx (pq.file.get (inx));
   setTokenLine (pq.line.get (inx));
   setTokenCol (pq.col.get (inx));
   tokenTag = pq.tag.get (inx);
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
   if (rq_pos < rq.size ())
   {
      // a token given back (compound_literal): read once already
      symbol = rq.symbol.get (rq_pos);
      tokenKind = (TokenKind) rq.kind.get (rq_pos);
      tokenTxt = rq.txt.get (rq_pos);
      tokenVal = rq.val.get (rq_pos);
      tokenSym = (char) rq.sym.get (rq_pos);
      setTokenFileInx (rq.file.get (rq_pos));
      setTokenLine (rq.line.get (rq_pos));
      setTokenCol (rq.col.get (rq_pos));
      tokenTag = -1;
      rq_pos ++;
      if (rq_pos >= rq.size ())
      {
         rq.clear ();
         rq_pos = 0;
      }
      { prev_raw_symbol = symbol; prev_raw_file = getTokenFileInx (); prev_raw_line = getTokenLine (); prev_raw_col = getTokenCol (); }
      return;
   }
   tokenTag = -2;
   CmmParser::getToken ();
   while (symbol == IDENT && (tokenTxt == "__cm_attribute__" || tokenTxt == "__cm_lib_attribute__")) gcc_attribute ();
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
   if (symbol != IDENT && cmm_c_source () &&
       cpp_only_keyword (symbol) && c_source_file (getTokenFileInx ()))
   {
      // (a variable this - ext2_fs_t * this of modules/ext2.c of ToaruOS: another name, the
      // passes know this as the object of a method)
      if (symbol == KEYWORD_this) { tokenTxt = "__cm_this"; tokenVal = "__cm_this"; }
      symbol = IDENT;
   }
   c_builtin_name ();
   if (tokenTag != -2) return;   // read again
   tokenTag = -1;
   if (cmm_app_capture && tpl_root == nullptr) cmm_app_token (this);
   if (present != nullptr) present->token_tag = tokenTag;
}

void CmmCompiler::rq_add_current ()
{
   rq.add (symbol, (int) tokenKind, tokenTxt, tokenVal, (int) tokenSym, getTokenFileInx (), getTokenLine (), getTokenCol (), -1);
}

void CmmCompiler::rq_add (int sym, TokenKind kind, string txt, char ch)
{
   rq.add (sym, (int) kind, txt, txt, (int) ch, getTokenFileInx (), getTokenLine (), getTokenCol (), -1);
}

/* a source of C: __builtin_floor (x) of gcc (obj_numeric.c of Kuroko, without <math.h>) - the
   function of the C library, declared here when the source has not declared it (the current
   token; raw_token and compound_literal) */
void CmmCompiler::c_builtin_name ()
{
   if (symbol == IDENT && tokenTxt.length () > 10 && tokenTxt.substr (0, 10) == "__builtin_" &&
       cmm_c_source ())
   {
      string fn = tokenTxt.substr (10);
      string proto = "";
      if (fn == "floor" || fn == "ceil" || fn == "fabs" || fn == "sqrt" || fn == "trunc" || fn == "round")
         proto = "double " + fn + " (double);";
      else if (fn == "floorf" || fn == "ceilf" || fn == "fabsf" || fn == "sqrtf")
         proto = "float " + fn + " (float);";
      else if (fn == "unreachable" || fn == "trap")
         { fn = "abort"; proto = "void abort (void);"; }
      if (proto != "")
      {
         CmmDecl * known = lookup (fn);
         if (known == nullptr)
         {
            int f_file = getTokenFileInx (), f_line = getTokenLine (), f_col = getTokenCol ();
            CmmDeclSect * list = parse_nested (proto + "\n", recallFileName (getTokenFileInx ()));
            while (list != nullptr && list->first != nullptr)
            {
               CmmItem * item = list->first;
               item->remove ();
               add_global (item);
            }
            setTokenFileInx (f_file); setTokenLine (f_line); setTokenCol (f_col);
         }
         tokenTxt = fn;
         tokenVal = fn;
      }
   }
}

/* a token of a compound literal read ahead (compound_literal) given to the parser */
void CmmCompiler::lit_copy (CmmTokenList & t, int k)
{
   rq.add_from (t, k);
}

/* a compound literal inside the values of another one: ( T ) { ... } at k (T the name of a type,
   struct X, union X, simple types) - the index of its } (else -1), type_end the index of ) */
int CmmCompiler::lit_nested (CmmTokenList & t, int k, int limit, int & type_end)
{
   if (t.symbol.get (k) != LPAREN) return -1;
   int j = k + 1;
   bool seen = false;
   while (j < limit && t.symbol.get (j) != RPAREN)
   {
      int sy = t.symbol.get (j);
      if (sy == KEYWORD_const || sy == KEYWORD_struct || sy == KEYWORD_union || simple_type_keyword (sy)) seen = true;
      else if (sy == IDENT)
      {
         bool after_tag = t.symbol.get (j - 1) == KEYWORD_struct || t.symbol.get (j - 1) == KEYWORD_union;
         CmmDecl * d = lookup (t.txt.get (j));
         if (! after_tag && (d == nullptr || (d->toClass () == nullptr && d->toTypedef () == nullptr))) return -1;
         seen = true;
      }
      else return -1;
      j ++;
   }
   if (! seen || j + 1 >= limit || t.symbol.get (j + 1) != LBRACE) return -1;
   type_end = j;
   int depth = 0;
   for (int q = j + 1; q < limit; q ++)
   {
      if (t.symbol.get (q) == LBRACE) depth ++;
      else if (t.symbol.get (q) == RBRACE) { depth --; if (depth == 0) return q; }
   }
   return -1;
}

/* ( ( T ) 0 , values ) of __cm_literal_object: T the tokens from the ( before type_end (the
   first token of t is after the ( of the literal: index 0, a nested literal: its own ( ), the
   values between open and close - .name = value as __cm_desig ("name", value), a list in the
   list as __cm_list ( ... ), a compound literal among them as __cm_literal_object (...) too.
   Returns true when there were lists in the list. */
bool CmmCompiler::lit_emit (CmmTokenList & t, int type_end, int open, int close, int type_from)
{
   rq_add (LPAREN, separatorToken, "(", '(');
   rq_add (LPAREN, separatorToken, "(", '(');
   for (int k = type_from; k < type_end; k ++)
      if (t.symbol.get (k) != LBRACKET && t.symbol.get (k) != RBRACKET)
         rq_add (t.symbol.get (k), (TokenKind) t.kind.get (k), t.txt.get (k), (char) t.sym.get (k));
   rq_add (RPAREN, separatorToken, ")", ')');
   rq_add (NUMBER, numberToken, "0", 0);
   int last = close - 1;
   if (last > open && t.symbol.get (last) == COMMA) last --;   // { a, b, }
   if (last > open) rq_add (COMMA, separatorToken, ",", ',');
   bool nested = false;
   // (.name = value: the items with a name, at each level of the lists: the parentheses that
   // are open in the item and whether the item is __cm_desig (...))
   Sequence <int> lvl_depth; Sequence <bool> lvl_desig;
   lvl_depth.add (0); lvl_desig.add (false);
   for (int k = open + 1; k <= last; k ++)
   {
      int sym_k = t.symbol.get (k);
      int lv = lvl_depth.size () - 1;
      bool item_start = k == open + 1 || t.symbol.get (k - 1) == COMMA || t.symbol.get (k - 1) == LBRACE;
      if (item_start && lvl_depth.get (lv) == 0 && sym_k == DOT && k + 2 <= last &&
          t.symbol.get (k + 1) == IDENT && t.symbol.get (k + 2) == ASSIGN)
      {
         rq_add (IDENT, nameToken, "__cm_desig", 0);
         rq_add (LPAREN, separatorToken, "(", '(');
         rq_add (STRING_LITERAL, stringToken, "\"" + t.txt.get (k + 1) + "\"", 0);
         rq.val.change (rq.val.size () - 1, t.txt.get (k + 1));
         rq_add (COMMA, separatorToken, ",", ',');
         lvl_desig.change (lv, true);
         k += 2;
         continue;
      }
      if ((sym_k == COMMA || sym_k == RBRACE) && lvl_depth.get (lv) == 0 && lvl_desig.get (lv))
      {
         rq_add (RPAREN, separatorToken, ")", ')');   // the end of __cm_desig (...)
         lvl_desig.change (lv, false);
      }
      int inner_type_end = -1;
      int inner_close = sym_k == LPAREN ? lit_nested (t, k, last + 1, inner_type_end) : -1;
      if (inner_close > 0)
      {
         // ( U ) { ... } among the values: __cm_literal_object (...) - FLOATING_VAL (AS_FLOATING (v) * 2) of Kuroko
         // (an array with lists as its elements: a variable of the type, as compound_literal)
         bool inner_array = false, inner_lists = false;
         for (int q = k + 1; q < inner_type_end; q ++) if (t.symbol.get (q) == LBRACKET) inner_array = true;
         for (int q = inner_type_end + 2; q < inner_close; q ++) if (t.symbol.get (q) == LBRACE) inner_lists = true;
         string fn = inner_array && ! inner_lists ? "__cm_literal_array" : "__cm_literal_object";
         rq_add (IDENT, nameToken, fn, 0);
         lit_emit (t, inner_type_end, inner_type_end + 1, inner_close, k + 1);
         k = inner_close;
         continue;
      }
      if (sym_k == LPAREN || sym_k == LBRACKET) lvl_depth.change (lv, lvl_depth.get (lv) + 1);
      if (sym_k == RPAREN || sym_k == RBRACKET) lvl_depth.change (lv, lvl_depth.get (lv) - 1);
      if (sym_k == LBRACE)
      {
         // a list in the list: __cm_list ( ... )
         nested = true;
         rq_add (IDENT, nameToken, "__cm_list", 0);
         rq_add (LPAREN, separatorToken, "(", '(');
         lvl_depth.add (0); lvl_desig.add (false);
         continue;
      }
      if (sym_k == RBRACE)
      {
         rq_add (RPAREN, separatorToken, ")", ')');
         if (lvl_depth.size () > 1) { lvl_depth.pop (); lvl_desig.pop (); }
         continue;
      }
      if (sym_k == COMMA && k + 1 <= last && t.symbol.get (k + 1) == RBRACE) continue;   // { a, b, }
      lit_copy (t, k);
   }
   if (lvl_desig.get (0)) rq_add (RPAREN, separatorToken, ")", ')');   // (the last item: __cm_desig (...))
   rq_add (RPAREN, separatorToken, ")", ')');
   return nested;
}

/* a source of C, the current token is ( : a compound literal of C99, ( T [] ) { a, b } or
   ( T ) { a, b } with values that are expressions (no lists or names inside), is given to the
   parser as the call __cm_literal_array ((T) 0, a, b) or __cm_literal_object ((T) 0, a, b) - a
   hidden local variable T cm_tN [] = { a, b }; before the statement (TempObjects of
   comp-passes.cc). The tokens are read ahead and given back to raw_token: anything else that
   starts with ( is read again as it was. Returns true when the current token was changed. */
bool CmmCompiler::compound_literal ()
{
   if (rq_pos < rq.size ()) return false;   // (tokens given back are not looked through again)
   CmmTokenList lt;
   int p_file = getTokenFileInx (), p_line = getTokenLine (), p_col = getTokenCol ();
   // the tokens after ( as far as they are read; state: 0 type, 1 after ), 2 values, 3 literal, -1 other
   int state = 0;
   int fp = 0;            // ( T ( * ) ( params ) ) - a cast to a pointer to a function: 1 after (, 2 after *, 3 after ), 4 in params, 5 after them
   int fp_depth = 0;
   bool fp_cast = false;
   int braces = 0;
   int type_end = -1, open = -1, close = -1;
   bool array = false, type_seen = false, plain = true, desig = false;
   int depth = 0;
   for (int guard = 0; guard < 4000 && state >= 0 && state < 3; guard ++)
   {
      CmmParser::getToken ();
      while (symbol == IDENT && (tokenTxt == "__cm_attribute__" || tokenTxt == "__cm_lib_attribute__")) gcc_attribute ();
      c_builtin_name ();   // (__builtin_floor among the values: FLOATING_VAL (__builtin_floor (x)) of Kuroko)
      // (as raw_token: the words of C++ only are names in a source of C - a variable this)
      if (symbol != IDENT && cpp_only_keyword (symbol) && c_source_file (getTokenFileInx ()))
      {
         if (symbol == KEYWORD_this) { tokenTxt = "__cm_this"; tokenVal = "__cm_this"; }
         symbol = IDENT;
      }
      int k = lt.size ();
      lt.add (symbol, (int) tokenKind, tokenTxt, tokenVal, (int) tokenSym, getTokenFileInx (), getTokenLine (), getTokenCol (), -1);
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
            bool after_tag = k > 0 && (lt.symbol.get (k - 1) == KEYWORD_struct || lt.symbol.get (k - 1) == KEYWORD_union);
            CmmDecl * d = lookup (tokenTxt);
            if (! after_tag && (d == nullptr || (d->toClass () == nullptr && d->toTypedef () == nullptr))) state = -1;
            type_seen = true;
         }
         else if (symbol == LBRACE && k >= 2 && lt.symbol.get (k - 1) == IDENT &&
                  (lt.symbol.get (k - 2) == KEYWORD_struct || lt.symbol.get (k - 2) == KEYWORD_union) &&
                  c_source_file (getTokenFileInx ()))
         {
            // ( union Float { double d; uint64_t i; } ) { .d = d } (obj_long.c of Kuroko): the
            // definition of the type is read as a declaration of its own (a global one), the
            // literal names the type
            string text = lt.txt.get (k - 2) + " " + lt.txt.get (k - 1) + " {";
            int inner = 1;
            lt.pop ();
            for (int g2 = 0; g2 < 4000 && inner > 0; g2 ++)
            {
               CmmParser::getToken ();
               if (tokenKind == eofToken) { state = -1; break; }
               if (symbol == LBRACE) inner ++;
               else if (symbol == RBRACE) inner --;
               text = text + " " + tokenTxt;
            }
            if (state >= 0)
            {
               int f_file = getTokenFileInx (), f_line = getTokenLine (), f_col = getTokenCol ();
               CmmDeclSect * list = parse_nested (text + ";\n", recallFileName (getTokenFileInx ()));
               while (list != nullptr && list->first != nullptr)
               {
                  CmmItem * item = list->first;
                  item->remove ();
                  add_global (item);
               }
               setTokenFileInx (f_file); setTokenLine (f_line); setTokenCol (f_col);
            }
         }
         else if (symbol == STAR) { if (! type_seen) state = -1; }
         else if (symbol == LBRACKET) array = true;
         else if (symbol == RBRACKET) { if (k == 0 || lt.symbol.get (k - 1) != LBRACKET) state = -1; }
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
         // .name = value (C99): given as __cm_desig ("name", value); [index] = value is not
         else if (symbol == DOT && (lt.symbol.get (k - 1) == LBRACE || lt.symbol.get (k - 1) == COMMA)) desig = true;
         else if (symbol == LBRACKET && (lt.symbol.get (k - 1) == LBRACE || lt.symbol.get (k - 1) == COMMA)) plain = false;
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
      for (int k = type_end + 1; k < lt.size (); k ++)
      {
         rq.add_from (lt, k);
      }
      symbol = LPAREN; tokenKind = separatorToken; tokenTxt = "("; tokenVal = "("; tokenSym = '('; tokenTag = -1;
      return true;
   }
   if (found)
   {
      if (array)
         for (int k = open + 1; k < close; k ++)
            if (lt.symbol.get (k) == LBRACE) error ("Compound literal: an array without a size with lists as its elements is not supported");
      bool nested = lit_emit (lt, type_end, open, close);
      if (nested) array = false;   // (a variable of the type with the lists as its value: TempObjects)
      for (int k = close + 1; k < lt.size (); k ++) lit_copy (lt, k);
      symbol = IDENT; tokenKind = nameToken; tokenSym = 0; tokenTag = -1;
      tokenTxt = array ? "__cm_literal_array" : "__cm_literal_object";
      tokenVal = tokenTxt;
      return true;
   }
   for (int k = 0; k < lt.size (); k ++)
   {
      rq.add_from (lt, k);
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
   for (CmmInitItem * it = list->first; it != nullptr; it = it->next)
      if (CmmInitSimple * v = it->toInitSimple ()) tpl_value_parts (v);   // { f <A>, f <B> } (S7)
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
   // __cm_lib_attribute__: the macro __attribute__ (x) as cmm defines it itself with
   // --lib-headers (cmm-front.cc), when -imacros gave no other. In a header (every file but the
   // compiled one) an attribute that is not known here is then left out, as all of them were
   // before cmm read the attributes: the headers of libstdc++ and of Qt have typedef int
   // register_t __attribute__ ((__mode__ (__word__))); and aligned (N) with N of a template.
   // In the compiled source, and everywhere with __cm_attribute__ of the predef.h of ToaruOS,
   // it is an error.
   bool header = tokenTxt == "__cm_lib_attribute__" && cmm_lib_file (getTokenFileInx ());
   Sequence <string> words;
   int head_symbol = prev_raw_symbol;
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
   // class __attribute__ ((packed)) T { ... } (class Q_PACKED QPFGlyphMetrics of Qt 4): kept for
   // on_open_class of the class with that name (a declaration without a body opens no class)
   bool head = head_symbol == KEYWORD_class || head_symbol == KEYWORD_struct || head_symbol == KEYWORD_union;
   if (head)
   {
      cls = nullptr;
      attr_head = 0;
      attr_head_name = symbol == IDENT ? token_text () : string ("");
   }
   for (int k = 0; k < words.size (); k ++)
   {
      string w = words.get (k);
      if (w.length () > 4 && w.substr (0, 2) == "__" && w.substr (w.length () - 2) == "__") w = w.substr (2, w.length () - 4);
      if (w == "packed")
      {
         if (head) attr_head |= 1;
         else if (cls == nullptr && prev_raw_symbol != RBRACE)
         {
            if (! header) error ("__attribute__ ((packed)) is supported only after } of a struct or union");
         }
         else if (cls != nullptr) cmm_class_packed.store (cls, true);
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
         if (! ok && ! header) error ("__attribute__ ((aligned (N))): N is not a number");
         if (ok && (n <= 0 || n > 4096 || (n & (n - 1)) != 0))
         {
            if (! header) error ("__attribute__ ((aligned (" + words.get (k + 1) + "))): a power of two up to 4096 is supported");
            ok = false;
         }
         if (! ok) { }
         else if (head) attr_head = (attr_head & 1) | (n * 2);
         else if (cls != nullptr) cmm_class_aligned.store (cls, n);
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
            if (attr_ident == "" && ! header) error ("__attribute__ ((aligned (N))): the variable is not known");
            if (attr_ident != "") cmm_var_aligned.store (attr_ident, n);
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
         if (prev_raw_symbol == IDENT || prev_raw_symbol == RPAREN)
         {
            if (! header) error ("__attribute__ ((constructor)) after the declarator is not supported");
         }
         else attr_ctor = true;
      }
      else if (w == "naked" || w == "section" || w == "destructor" ||
               w == "alias" || w == "cleanup" || w == "mode" || w == "vector_size" || w == "interrupt" || w == "ms_abi" ||
               w == "regparm" || w == "transparent_union" || w == "scalar_storage_order")
      {
         if (! header) error ("__attribute__ ((" + w + ")) is not supported");
      }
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

CLOSE_NAMESPACE
