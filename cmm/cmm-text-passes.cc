/* cmm-text-passes.cc - passes over the text of the program: templates (tpl_expand), exceptions (try / catch / throw as setjmp / longjmp), range-for over a class (split from cmm-classes.cc, docs/refactoring.md R12) */

#include "cmm-classes.h"
#include "sem-types.h"
#include "cpp-common.h"   // tridy C++: atributy size, align
#include "cpp-lib.h"      // cpp_lib_known_size (QFlags <E>)
#include "str.h"
#include "conv.h"
#include "inf.h"      // error
#include "textio.h"   // recallFileName

#include <cstdlib>   // strtoull, strtol
#include <cctype>    // isxdigit, isdigit, tolower
#include "cmm-text-impl.h"

OPEN_NAMESPACE

/* ======================================================================

   Sablony (2026-11-15) - jednoducha varianta: sablony trid a funkci v hlavnim
   souboru se rozvinou v textu programu (tpl_expand) a pak se preklada obycejny
   C-- bez sablon (vsechny generatory beze zmeny).  Odvozeni argumentu funkcni
   sablony z typu argumentu volani (maxi (1, 2) => maxi_int) dava prvni pruchod
   (parser + resolve_types na puvodnim textu, tpl_deduce_calls).

   ====================================================================== */

/* --- prvni pruchod: volani funkcnich sablon s odvozenymi argumenty --- */

static string tpl_simple_text (CmmSimpleType * st)
{
   string u = st->a_unsigned ? "unsigned " : "";
   if (st->a_void) return "void";
   if (st->a_bool) return "bool";
   if (st->a_char && ! st->a_int) return u + "char";
   if (st->a_short) return u + "short";
   if (st->a_long_long) return u + "long long";
   if (st->a_long) return u + "long";
   if (st->a_float) return "float";
   if (st->a_long_double) return "long double";
   if (st->a_double) return "double";
   return u + "int";
}

/* typ jako text C-- (top: const na nejvyssi urovni se vynecha - parametr hodnotou) */
string tpl_type_text (CmmType * t, bool top)
{
   if (t == nullptr) return "";
   if (CmmReferenceDeclarator * r = t->toReferenceDeclarator ())
   {
      // (the real libstdc++: a reference as an argument of a template stays one -
      // _Deque_iterator <T, T &, T *>: its operator * returns the second argument)
      string s = tpl_type_text (r->type_from, top && ! (cmm_lib_main != "" && cmm_imacros != ""));
      if (! top && s != "" && cmm_lib_main != "" && cmm_imacros != "") return s + " &";
      return s;
   }
   if (CmmPointerDeclarator * p = t->toPointerDeclarator ())
   {
      string s = tpl_type_text (p->type_from, false);
      return s == "" ? string ("") : s + " *";
   }
   if (CmmArrayDeclarator * a = t->toArrayDeclarator ())
   {
      string s = tpl_type_text (a->type_from, false);
      return s == "" ? string ("") : s + " *";
   }
   if (CmmConstSpecifier * c = t->toConstSpecifier ())
   {
      string s = tpl_type_text (c->type_spec, false);
      if (top || s == "") return s;
      return "const " + s;
   }
   if (CmmDeclSpec * d = t->toDeclSpec ()) return tpl_type_text (d->type_spec, top);
   if (CmmSimpleType * st = t->toSimpleType ()) return tpl_simple_text (st);
   if (CmmTemplateName * tn = t->toTemplateName ())
   {
      string result = get_name (tn->left) + " <";
      bool any = false;
      for (CmmTemplateArg * a = tn->template_args != nullptr ? tn->template_args->first : nullptr; a != nullptr; a = a->next)
      {
         string s = "";
         if (CmmSimpleDecl * sd = a->value != nullptr ? a->value->toSimpleDecl () : nullptr)
         {
            CmmType * at = sd->item_type != nullptr ? sd->item_type : sd->type_spec;
            // (--lib-headers) an argument that is a template with arguments not known yet
            // (std::allocator <std::pair <const _Key, _Tp> > in a pattern): its type is the
            // template itself - the text as it is written, with the arguments
            if (cmm_lib_main != "" && sd->item_type != nullptr && sd->type_spec != nullptr)
               if (CmmClass * ac = sd->item_type->toClass ())
                  if (ac->template_decl != nullptr) at = sd->type_spec;
            // (--lib-headers) const T as an argument (std::pair <const Key, T>): the type of the
            // argument is T alone - the text as it is written; pair <const int, int> and
            // pair <int, int> are two instances
            if (cmm_lib_main != "" && sd->item_type != nullptr && sd->type_spec != nullptr && sd->type_spec->toConstSpecifier () != nullptr &&
                sd->item_type->toPointerDeclarator () == nullptr && sd->item_type->toReferenceDeclarator () == nullptr &&
                sd->item_type->toArrayDeclarator () == nullptr)
               at = sd->type_spec;
            s = tpl_type_text (at, false);
         }
         if (s == "") return "";
         result = result + (any ? ", " : " ") + s;
         any = true;
      }
      return result + " >";
   }
   // ns::Pair <const K, V>: the template name after the qualifier, with its arguments
   if (t->kind == compoundName && cmm_lib_main != "")
      if (CmmCompoundName * qn = t->toExpr ()->toCompoundName ())
         if (qn->left != nullptr && qn->right != nullptr && qn->right->toTemplateName () != nullptr)
         {
            string rs = tpl_type_text (qn->right, false);
            return rs == "" ? string ("") : get_name (qn->left) + "::" + rs;
         }
   if (t->kind == simpleName || t->kind == compoundName)
      return get_name (t->toExpr ()->toName ());
   // --lib-headers: the text is read again in the global scope - with the namespaces and the
   // classes of the type (Qt::DropAction, QInputMethodEvent::Attribute)
   if (cmm_lib_main != "" && (t->toClass () != nullptr || t->toEnum () != nullptr))
   {
      CmmDecl * d = t->toClass () != nullptr ? (CmmDecl *) t->toClass () : (CmmDecl *) t->toEnum ();
      string text = d->item_name;
      if (CmmClass * c = t->toClass ())
         if (c->name != "" && c->item_context != nullptr && c->item_context->toClass () != nullptr &&
             c->item_name == c->item_context->toClass ()->item_name + "_" + c->name)
            text = c->name;   // nested class renamed to Outer_Inner
      CmmScope * sc = d->item_context;
      for (int guard = 0; sc != nullptr && guard < 20; guard ++)
      {
         if (CmmClass * oc = sc->toClass ())
         {
            if (oc->template_decl != nullptr || oc->item_name == "") break;
            string on = oc->item_name;
            if (oc->name != "" && oc->item_context != nullptr && oc->item_context->toClass () != nullptr &&
                oc->item_name == oc->item_context->toClass ()->item_name + "_" + oc->name)
               on = oc->name;
            text = on + "::" + text;
         }
         else if (CmmNamespace * ns = sc->toNamespace ())
         {
            if (ns->item_name == "") break;
            text = ns->item_name + "::" + text;
         }
         else break;
         sc = sc->item_context;
      }
      return text;
   }
   if (CmmClass * cls = t->toClass ()) return cls->item_name;
   if (CmmEnum * en = t->toEnum ()) return en->item_name;
   return "";
}

CmmType * int_literal_type (string text);       // comp-passes.cc

/* --- rozvinuti sablon v textu hlavniho souboru --- */

static bool tpl_alpha (char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
static bool tpl_digit (char c) { return c >= '0' && c <= '9'; }

/* delka interpunkce od i (znaky primo - drive text hodnotou a substr: kopie celeho zdroje u kazdeho
   tokenu, 2026-12-09) */
static int tpl_punct_len (string * text, int i)
{
   int len = text->length ();
   char c0 = (* text) [i];
   char c1 = i + 1 < len ? (* text) [i + 1] : ' ';
   char c2 = i + 2 < len ? (* text) [i + 2] : ' ';
   if ((c0 == '-' && c1 == '>' && c2 == '*') || (c0 == '<' && c1 == '<' && c2 == '=') || (c0 == '.' && c1 == '.' && c2 == '.'))
      return 3;
   if ((c0 == ':' && c1 == ':') || (c0 == '-' && c1 == '>') || (c0 == '+' && c1 == '+') || (c0 == '-' && c1 == '-') ||
       (c0 == '<' && c1 == '<') || (c0 == '<' && c1 == '=') || (c0 == '>' && c1 == '=') || (c0 == '=' && c1 == '=') ||
       (c0 == '!' && c1 == '=') || (c0 == '&' && c1 == '&') || (c0 == '|' && c1 == '|') || (c0 == '.' && c1 == '*') ||
       ((c0 == '+' || c0 == '-' || c0 == '*' || c0 == '/' || c0 == '%' || c0 == '&' || c0 == '|' || c0 == '^') && c1 == '='))
      return 2;
   return 1;   // > vzdy samostatne (Box <Box <int>>), >> a >>= drzi glue
}

void tpl_lex (string text, Sequence <TplTok *> & toks, bool with_pos)
{
   int len = text.length ();
   int i = 0;
   int line = 1;
   int col = 0;
   bool line_start = true;
   int prev_end = -1;
   while (i < len)
   {
      char c = text [i];
      if (c == '\n') { i ++; line ++; col = 0; line_start = true; continue; }
      if (c == ' ' || c == '\t' || c == '\r' || c == '\f' || c == '\v') { i ++; col ++; continue; }
      if (c == '/' && i + 1 < len && text [i + 1] == '/')
      {
         while (i < len && text [i] != '\n') { i ++; col ++; }
         continue;
      }
      if (c == '/' && i + 1 < len && text [i + 1] == '*')
      {
         i += 2;
         col += 2;
         while (i < len && ! (text [i] == '*' && i + 1 < len && text [i + 1] == '/'))
         {
            if (text [i] == '\n') { line ++; col = 0; }
            else col ++;
            i ++;
         }
         i += 2;
         col += 2;
         continue;
      }
      TplTok * t = new TplTok;
      t->line = with_pos ? line : 0;
      t->col = col + 1;
      t->pos = i;
      t->glue = i == prev_end;
      int start = i;
      if (c == '#' && line_start)
      {
         while (i < len && text [i] != '\n')
         {
            if (text [i] == '\\' && i + 1 < len && text [i + 1] == '\n') { i += 2; line ++; col = 0; }
            else { i ++; col ++; }
         }
         t->kind = 4;
      }
      else if (tpl_alpha (c))
      {
         while (i < len && (tpl_alpha (text [i]) || tpl_digit (text [i]))) { i ++; col ++; }
         t->kind = 0;
      }
      else if (tpl_digit (c) || (c == '.' && i + 1 < len && tpl_digit (text [i + 1])))
      {
         while (i < len)
         {
            char d = text [i];
            if (tpl_alpha (d) || tpl_digit (d) || d == '.') { i ++; col ++; }
            else if ((d == '+' || d == '-') && (text [i - 1] == 'e' || text [i - 1] == 'E' ||
                     text [i - 1] == 'p' || text [i - 1] == 'P')) { i ++; col ++; }
            else break;
         }
         t->kind = 1;
      }
      else if (c == '"' || c == '\'')
      {
         i ++;
         col ++;
         while (i < len && text [i] != c && text [i] != '\n')
         {
            if (text [i] == '\\' && i + 1 < len) { i ++; col ++; }
            i ++;
            col ++;
         }
         if (i < len && text [i] == c) { i ++; col ++; }
         t->kind = 2;
      }
      else
      {
         int n = tpl_punct_len (& text, i);
         i += n;
         col += n;
         t->kind = 3;
      }
      t->text = text.substr (start, i - start);
      t->end = i;
      prev_end = i;
      line_start = false;
      toks.add (t);
   }
}

static string tpl_mangle (string arg)
{
   string result = "";
   bool sep = false;
   for (int i = 0; i < (int) arg.length (); i ++)
   {
      char c = arg [i];
      string add = "";
      if (tpl_alpha (c) || tpl_digit (c)) add = arg.substr (i, 1);
      else if (c == '*') add = "P";
      else if (c == '&') add = "R";
      else if (c == '-') add = "m";
      if (add == "") sep = true;
      else
      {
         if (sep && result != "") result = result + "_";
         result = result + add;
         sep = false;
      }
   }
   return result;
}

/* sablony v AST: typ argumentu volani funkcni sablony (text, bez const nahore; jako prvni
   pruchod textoveho rozvinuti) a jeho uzel */
string tpl_ast_expr_type (CmmExpr * e, CmmType * & type)
{
   type = nullptr;
   if (e == nullptr) return "";
   if (e->kind == stringValue) return "const char *";
   // true, false (qt_stroke_side (& fwit, this, false, & t) of qstroker.cpp: an argument of
   // an unknown type left the call as an ordinary call - tpl_exact_plain)
   if (e->kind == simpleName && e->toSimpleName () != nullptr &&
       (e->toSimpleName ()->id == "true" || e->toSimpleName ()->id == "false"))
      return "bool";
   type = exc_expr_type (e);
   return tpl_type_text (type, true);
}

/* sablony v AST (CMM_AST_TEMPLATES, comp.cc tpl_instantiate_class): jmeno instance jako
   textove rozvinuti (Box <int> => Box_int) a text argumentu sablony */
string tpl_ast_mangle (string name, Sequence <string> & args)
{
   string mangled = name;
   for (int k = 0; k < args.size (); k ++)
      mangled = mangled + "_" + tpl_mangle (args.get (k));
   return mangled;
}

string tpl_ast_arg_text (CmmType * t)
{
   return tpl_type_text (t, false);
}


/* ======================================================================

   Vyjimky (2026-11-15) - try / catch / throw prepsane v textu programu (za sablonami)
   na setjmp / longjmp z behove knihovny (../cminirt/cminirt.c, oddil VYJIMKY):

      try { A } catch (E & e) { B } catch (...) { C }
      =>  { if (_setjmp (cm_try_push ("|E|...|")) == 0) { A cm_try_pop (); }
            else if (cm_catch ("E")) { int cm_h1 = cm_exc_begin (); { E & e = * (E *) cm_exc_data ();
                 if (_setjmp (cm_try_push ("")) == 0) { { B } cm_try_pop (); } else cm_h1 = 1; }
                 cm_exc_end (cm_h1); }
            else if (cm_catch ("...")) { ... { C } ... }
            else cm_exc_resume (); }
      throw x;  =>  { T cm_exc_v = x; cm_throw ("|T|Baze|", & cm_exc_v, sizeof (T), drop); }
      throw;    =>  cm_rethrow ();
      return, break, continue z bloku try => nejdriv cm_try_pop () (z obsluhy i cm_exc_end)

   Uklid (2026-11-15, README kap. 94): lokalni promenna s destruktorem (trida, retezec)
   primo v bloku { } - zbytek bloku je blok uklidu (cm_try_push (""));
   vyjimka v nem skoci na konec bloku, ten normalne skonci (generator zavola destruktory)
   a vyjimka se siri dal:

      R a; zbytek  =>  { int cm_u1 = 0; { R a; if (_setjmp (cm_try_push ("")) == 0)
                           { zbytek cm_try_pop (); } else cm_u1 = 1; } if (cm_u1) cm_exc_resume (); }

   Neobslouzenou vyjimku pozna cm_throw predem (seznamy typu obsluh v cm_try_push) =>
   terminate bez uklidu jako g++.  Kopii vyhozeneho objektu s destruktorem rusi pomocna
   funkce static void cm_exc_drop_N (void * p) { delete (T *) p; } (pred deklaraci s throw;
   retezec: prirazeni prazdneho retezce, delete).

   Typ vyrazu za throw a promenne k uklidu urci prvni pruchod (parser a resolve_types).

   ====================================================================== */

/* jmeno typu pro porovnani throw / catch: bez const, "unsigned" => "unsigned int" ... */
static string exc_norm (string t)
{
   Sequence <TplTok *> toks;
   tpl_lex (t, toks, false);
   string result = "";
   for (int i = 0; i < toks.size (); i ++)
   {
      string w = toks.get (i)->text;
      if (w == "const" || w == "volatile" || w == "&" || w == "&&" || w == "struct" || w == "class") continue;
      if (w == "std" && i + 1 < toks.size () && toks.get (i + 1)->text == "::") { i ++; continue; }
      if (result != "") result = result + " ";
      result = result + w;
   }
   if (result == "unsigned") return "unsigned int";
   if (result == "signed" || result == "signed int") return "int";
   if (result == "long int" || result == "signed long") return "long";
   if (result == "unsigned long int") return "unsigned long";
   if (result == "short int") return "short";
   if (result == "unsigned short int") return "unsigned short";
   if (result == "long long int") return "long long";
   return result;
}

/* typ vyrazu za throw - i kdyz ho parser neurcil (i + 1, -x, (x)) */
CmmType * exc_expr_type (CmmExpr * e)
{
   for (int guard = 0; e != nullptr && guard < 100; guard ++)
   {
      if (e->item_type != nullptr) return e->item_type;
      // sizeof (T), alignof (T): unsigned long, not the type T (qMax (sizeof (void *),
      // __alignof__ (Node)) of QMap of Qt 4 was an instance of qMax for the class Node)
      if (e->kind == sizeofExpr) return int_literal_type ("0ul");
      if (CmmCallExpr * ac = e->toCallExpr ())
         if (ac->left != nullptr && ac->left->kind == simpleName && ac->left->item_decl == nullptr &&
             (get_simple_name (ac->left) == "alignof" || get_simple_name (ac->left) == "__alignof__"))
            return int_literal_type ("0ul");
      if (CmmBinaryExpr * b = e->toBinaryExpr ())
      {
         CmmType * lt = exc_expr_type (b->left);
         CmmType * rt = exc_expr_type (b->right);
         if (rt != nullptr && ov_real_type (rt)) return rt;
         return lt;
      }
      if (CmmSubexprExpr * se = e->toSubexprExpr ()) e = se->param;
      else if (CmmUnaryExpr * u = e->toUnaryExpr ()) e = u->param;
      else return nullptr;
   }
   return nullptr;
}

/* pruchod deklaracemi a telem funkci (prvni pruchod vyjimek) */
class ExcVisitor : public TreeIfc
{
public:
   string main_file;
   Sequence <string> * keys;
   Sequence <string> * values;
   CmmSimpleDecl * func;   // funkce, v jejimz tele je uzel
   ExcVisitor () : keys (nullptr), values (nullptr), func (nullptr) { }
   void add (string name, CmmBasic * value) override { visit (value); }
   virtual void node (CmmBasic * b) { }
   void visit (CmmBasic * b)
   {
      if (b == nullptr) return;
      b->subitems (this);
      if (CmmSimpleDecl * d = b->toSimpleDecl ())
         if (d->body != nullptr)
         {
            CmmSimpleDecl * outer = func;
            func = d;
            visit (d->body);
            func = outer;
         }
      if (CmmClass * cls = b->toClass ())
         if (cls->members != nullptr)
            for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
               visit (item);
      node (b);
   }
   void run (CmmItemSect * list)
   {
      for (CmmItem * item = list != nullptr ? list->first : nullptr; item != nullptr; item = item->next)
         visit (item);
   }
};

/* throw x: "radek:sloupec" => typ \t |jmena typu a bazi| \t 1 (kopie potrebuje destruktor) */
class ExcThrows : public ExcVisitor
{
public:
   void node (CmmBasic * b) override
   {
      CmmThrowExpr * t = b->toThrowExpr ();
      if (t == nullptr || t->inner_expr == nullptr || recallFileName (t->src_file) != main_file) return;
      CmmExpr * e = t->inner_expr;
      CmmType * et = exc_expr_type (e);
      string type = e->kind == stringValue ? string ("const char *") : tpl_type_text (et, true);
      CmmType * st = ov_strip (et);
      CmmClass * cls = st != nullptr ? st->toClass () : nullptr;
      /* throw T (args) - docasny objekt (typ volani konstruktoru parser neurci) */
      CmmCallExpr * call = e->toCallExpr ();
      if (call != nullptr && call->left != nullptr && call->left->item_decl != nullptr)
         if (CmmClass * c = call->left->item_decl->toClass ())
         {
            cls = c;
            type = c->item_name;
         }
      bool drop = false;
      string names = "|";
      if (cls != nullptr)
      {
         drop = needs_dtor (cls);
         for (int guard = 0; cls != nullptr && guard < 50; guard ++)
         {
            names = names + cls->item_name + "|";
            cls = base_class (cls);
         }
      }
      else
         names = names + exc_norm (type) + "|";
      if (type != "")
      {
         keys->add (IntToStr (t->src_line) + ":" + IntToStr (t->src_col));
         values->add (type + "\t" + names + "\t" + (drop ? "1" : "0"));
      }
   }
};

void exc_throw_types (CmmItemSect * list, string main_file, Sequence <string> & keys, Sequence <string> & values)
{
   ExcThrows t;
   t.main_file = main_file;
   t.keys = &keys;
   t.values = &values;
   t.run (list);
}

/* lokalni promenna, kterou je pri vyjimce treba uklidit (destruktor) */
static bool exc_needs_cleanup (CmmSimpleDecl * d)
{
   if (d == nullptr || d->body != nullptr || is_func_decl (d) || is_static_decl (d)) return false;
   if (is_ref_decl (d) || decl_has_pointer (d)) return false;
   CmmType * t = d->item_type;
   if (t == nullptr) return false;
   CmmExpr * lim = nullptr;
   CmmClass * cls = class_of_type (t);
   if (cls == nullptr) cls = class_of_array (t, lim);
   return cls != nullptr && needs_dtor (cls);
}

/* typ vysledku funkce pro docasnou promennou return (skalar, ukazatel, reference,
   retezec; "" => bez docasne promenne - objekt tridy by se kopiroval navic) */
static string exc_return_type (CmmSimpleDecl * func)
{
   CmmType * t = decl_result_type (func);
   if (t == nullptr) return "";
   bool ref = false;
   CmmType * base = t;
   if (CmmReferenceDeclarator * r = t->toReferenceDeclarator ()) { ref = true; base = r->type_from; }
   if (! ref && class_of_type (base) != nullptr) return "";
   string text = tpl_type_text (base, ! ref);
   if (text == "" || text == "void" || text.find ('(') != string::npos) return "";
   return ref ? text + " &" : text;
}

/* deklarace v bloku { } s promennou k uklidu: "radek:sloupec" (typ) => "";
   return s hodnotou: "R radek:sloupec" => typ vysledku funkce */
class ExcCleanup : public ExcVisitor
{
public:
   void node (CmmBasic * b) override
   {
      if (CmmReturnStat * r = b->toReturnStat ())
      {
         if (r->return_expr != nullptr && func != nullptr && recallFileName (r->src_file) == main_file)
         {
            string type = exc_return_type (func);
            if (type != "")
            {
               keys->add ("R " + IntToStr (r->src_line) + ":" + IntToStr (r->src_col));
               values->add (type);
            }
         }
         return;
      }
      CmmCompoundStat * c = b->toCompoundStat ();
      if (c == nullptr || c->body == nullptr) return;
      for (CmmItem * item = c->body->first; item != nullptr; item = item->next)
      {
         CmmSimpleDecl * d = item->toSimpleDecl ();
         if (d == nullptr || recallFileName (d->src_file) != main_file) continue;
         bool need = false;
         for (CmmSimpleDecl * v = d; v != nullptr; )
         {
            if (exc_needs_cleanup (v)) need = true;
            /* int a, b; - dalsi deklaratory */
            CmmItem * next = nullptr;
            if (v == d && d->continue_block != nullptr) next = d->continue_block->first;
            else if (v != d) next = v->next;
            v = next != nullptr ? next->toSimpleDecl () : nullptr;
         }
         if (! need) continue;
         CmmBasic * at = d->type_spec != nullptr ? (CmmBasic *) d->type_spec : (CmmBasic *) d;
         keys->add (IntToStr (at->src_line) + ":" + IntToStr (at->src_col));
         values->add ("");   // drive jmena retezcu (cm_exc_keep)
      }
   }
};

void exc_cleanup_decls (CmmItemSect * list, string main_file, Sequence <string> & keys, Sequence <string> & values)
{
   ExcCleanup t;
   t.main_file = main_file;
   t.keys = &keys;
   t.values = &values;
   t.run (list);
   // the types of the values of throw x;, in the same reading: "T line:col" of the text before the
   // rewrite of try / catch (exc_lower finds the throw in the rewritten text by orig_pos -
   // before, the rewritten program was read once more for them)
   Sequence <string> tkeys;
   exc_throw_types (list, main_file, tkeys, values);
   for (int k = 0; k < tkeys.size (); k ++) keys.add ("T " + tkeys.get (k));
}

static const int EXC_AFTER = -1000000000;   // poradi vlozeni na stejne pozici: za predchozim tokenem

#include "exc-lower.h"   // class ExcLower

/* ---- methods of ExcLower ---- */

ExcLower::ExcLower ()
: err_line (0), err_col (0), serial (0), cur (0), structure (true), throw_stat (false)
{ }

void ExcLower::fail (TplTok * t, string msg)
{
   if (err != "") return;
   err = msg;
   if (t != nullptr) { err_line = t->line; err_col = t->col; }
}

bool ExcLower::is (int i, string s)
{
   return i >= 0 && i < toks.size () && toks.get (i)->text == s && toks.get (i)->kind != 2;
}

int ExcLower::match (int i, string open, string close)
{
   int depth = 0;
   for (int k = i; k < toks.size (); k ++)
   {
      TplTok * t = toks.get (k);
      if (t->kind != 3) continue;
      if (t->text == open) depth ++;
      else if (t->text == close) { depth --; if (depth == 0) return k; }
   }
   return toks.size () - 1;
}

/* oblast (blok try, cyklus ...) od aktualniho tokenu do tokenu end */
void ExcLower::region (int kind, int end)
{
   r_kind.push (kind);
   r_end.push (end);
   r_start.push (cur);
}

/* goto do navesti mimo vnitrni blok try / obsluhu / uklid */
bool ExcLower::goto_leaves (int i)
{
   for (int k = r_kind.size () - 1; k >= 0; k --)
   {
      int kind = r_kind.get (k);
      if (kind == 4) return false;
      if (kind == 0 || kind == 3)
      {
         for (int m = r_start.get (k); m + 1 <= r_end.get (k); m ++)
            if (toks.get (m)->kind == 0 && toks.get (m)->text == toks.get (i + 1)->text && is (m + 1, ":") &&
                (is (m - 1, ";") || is (m - 1, "{") || is (m - 1, "}")))
               return false;
         return true;
      }
   }
   return false;
}

/* posledni token prikazu zacinajiciho tokenem k */
int ExcLower::stmt_end (int k)
{
   int n = toks.size ();
   if (k >= n) return n - 1;
   if (is (k, "{")) return match (k, "{", "}");
   if (is (k, "if"))
   {
      int e = stmt_end (match (k + 1, "(", ")") + 1);
      if (is (e + 1, "else")) e = stmt_end (e + 2);
      return e;
   }
   if (is (k, "for") || is (k, "while") || is (k, "switch")) return stmt_end (match (k + 1, "(", ")") + 1);
   if (is (k, "do"))
   {
      int e = stmt_end (k + 1);
      if (is (e + 1, "while")) return match (e + 2, "(", ")") + 1;
      return e;
   }
   if (is (k, "try"))
   {
      int e = match (k + 1, "{", "}");
      while (is (e + 1, "catch")) e = match (match (e + 2, "(", ")") + 1, "{", "}");
      return e;
   }
   int depth = 0;
   for (int m = k; m < n; m ++)
   {
      TplTok * t = toks.get (m);
      if (t->kind != 3) continue;
      if (t->text == "(" || t->text == "{" || t->text == "[") depth ++;
      else if (t->text == ")" || t->text == "}" || t->text == "]") depth --;
      else if (t->text == ";" && depth <= 0) return m;
   }
   return n - 1;
}

void ExcLower::edit (int pos, int end, string value, int rank)
{
   e_pos.add (pos);
   e_end.add (end);
   e_rank.add (rank);
   e_text.add (value);
}

void ExcLower::replace (int i, string value)
{
   edit (toks.get (i)->pos, toks.get (i)->end, value);
}

/* kod pred return (value - s hodnotou), break, continue: konec bloku try a obsluh od
   vnitrni oblasti az po cyklus (loops) / switch (switches) / telo funkce */
string ExcLower::leave_code (bool loops, bool switches, bool value)
{
   string result = "";
   for (int k = r_kind.size () - 1; k >= 0; k --)
   {
      int kind = r_kind.get (k);
      if (kind == 0) result = result + "cm_try_pop ( ) ; ";
      else if (kind == 3) result = result + "cm_try_pop ( ) ; cm_exc_end ( " + (value ? "2" : "0") + " ) ; ";
      else if (kind == 1 && loops) return result;
      else if (kind == 2 && switches) return result;
      else if (kind == 4) return result;
   }
   return result;
}

/* return, break, continue z bloku try (obsluhy) */
void ExcLower::leave (int i, string code)
{
   if (code == "") return;
   int end = stmt_end (i);
   TplTok * t = toks.get (i);
   string at = "R " + IntToStr (t->line) + ":" + IntToStr (t->col);
   if (t->text == "return" && rets.contains (at))
   {
      /* hodnota pred uklidem: { T cm_r1 = x; uklid return cm_r1; } (vyjimka z x patri
         jeste do bloku try, obsluha muze cist ze zachycene vyjimky) */
      string r = "cm_r" + IntToStr (++ serial);
      replace (i, "{ " + rets.get (at) + " " + r + " =");
      replace (end, "; " + leave_code (false, false, false) + "return " + r + " ; }");
      return;
   }
   replace (i, "{ " + code + toks.get (i)->text);
   replace (end, "; }");
}

void ExcLower::handler (int c, int & last, string & catches)
{
   int p = match (c + 1, "(", ")");
   int hb = p + 1;
   if (! is (hb, "{")) { fail (toks.get (c), "{ expected after catch (...)"); return; }
   int he = match (hb, "{", "}");
   Sequence <string> dt;
   for (int k = c + 2; k < p; k ++) dt.add (toks.get (k)->text);
   string type = "...";
   string init = "";
   if (! (dt.size () == 1 && dt.get (0) == "..."))
   {
      int cnt = dt.size ();
      string name = "";
      if (cnt >= 2 && toks.get (p - 1)->kind == 0)
      {
         string w = dt.get (cnt - 1);
         bool rest = false;
         for (int k = 0; k < cnt - 1; k ++)
            if (dt.get (k) != "const" && dt.get (k) != "volatile") rest = true;
         if (rest && w != "int" && w != "char" && w != "long" && w != "short" && w != "double" &&
             w != "float" && w != "unsigned" && w != "signed" && w != "bool")
            name = w;
      }
      if (name != "") cnt --;
      string decl = "";
      string cast = "";
      for (int k = 0; k < cnt; k ++)
      {
         string w = dt.get (k);
         decl = decl + (decl != "" ? " " : "") + w;
         if (w != "&" && w != "&&") cast = cast + (cast != "" ? " " : "") + w;
      }
      type = exc_norm (decl);
      if (name != "") init = decl + " " + name + " = * ( " + cast + " * ) cm_exc_data ( ) ; ";
   }
   catches = catches + type + "|";
   string h = "cm_h" + IntToStr (++ serial);
   edit (toks.get (c)->pos, toks.get (hb)->end,
         "else if ( cm_catch ( \"" + type + "\" ) ) { int " + h + " = cm_exc_begin ( ) ; { " + init +
         "if ( _setjmp ( cm_try_push ( \"\" ) ) == 0 ) { {");
   replace (he, "} cm_try_pop ( ) ; } else " + h + " = 1 ; } cm_exc_end ( " + h + " ) ; }");
   skip.store (IntToStr (c), hb);
   hnd_body.store (IntToStr (hb + 1), he);
   last = he;
}

/* deklarace promenne k uklidu (prvni token typu na indexu i) - zbytek bloku do bloku uklidu */
void ExcLower::pad (int i)
{
   int s = i;
   while (s > 0 && ! is (s - 1, ";") && ! is (s - 1, "{") && ! is (s - 1, "}") && ! is (s - 1, ":") &&
          toks.get (s - 1)->kind != 4)
      s --;
   int e = stmt_end (s);
   int depth = 0;
   int b = -1;
   for (int k = e + 1; k < toks.size () && b < 0; k ++)
   {
      TplTok * t = toks.get (k);
      if (t->kind != 3) continue;
      if (t->text == "{") depth ++;
      else if (t->text == "}") { if (depth == 0) b = k; else depth --; }
   }
   if (b <= e + 1) return;   // posledni prikaz bloku
   for (int k = e + 1; k < b; k ++)
      if (is (k, "goto"))
      {
         /* skok z bloku uklidu ven by porusil zasobnik try (navesti uvnitr nevadi) */
         bool inside = false;
         for (int m = e + 1; m + 1 < b && ! inside; m ++)
            if (toks.get (m)->kind == 0 && toks.get (m)->text == toks.get (k + 1)->text && is (m + 1, ":") &&
                (is (m - 1, ";") || is (m - 1, "{") || is (m - 1, "}")))
               inside = true;
         if (! inside) return;
      }
   string u = "cm_u" + IntToStr (++ serial);
   edit (toks.get (s)->pos, toks.get (s)->pos, "{ int " + u + " = 0 ; { ");
   edit (toks.get (e)->end, toks.get (e)->end, " if ( _setjmp ( cm_try_push ( \"\" ) ) == 0 ) {", EXC_AFTER);
   edit (toks.get (b)->pos, toks.get (b)->pos,
         "cm_try_pop ( ) ; } else " + u + " = 1 ; } if ( " + u + " ) cm_exc_resume ( ) ; } ", - serial);
   region (0, b - 1);
}

/* [ zachyceni ] (parametry) { telo } - return v tele nepatri k okolni funkci */
int ExcLower::lambda_body (int i)
{
   if (! is (i, "[")) return -1;
   if (i > 0)
   {
      TplTok * p = toks.get (i - 1);
      if ((p->kind == 0 && p->text != "return") || p->kind == 1 || p->kind == 2 || is (i - 1, ")") || is (i - 1, "]"))
         return -1;   // indexovani
   }
   int k = match (i, "[", "]") + 1;
   if (is (k, "(")) k = match (k, "(", ")") + 1;
   while (k < toks.size () && ! is (k, "{") && ! is (k, ";") && ! is (k, ")") && ! is (k, ",")) k ++;
   if (! is (k, "{")) return -1;
   return match (k, "{", "}");
}

void ExcLower::run ()
{
   int n = toks.size ();
   for (int i = 0; i < n && err == ""; i ++)
   {
      while (r_end.size () > 0 && r_end.last () < i)
      {
         r_end.pop ();
         r_kind.pop ();
         r_start.pop ();
      }
      string key = IntToStr (i);
      if (skip.contains (key)) { i = skip.get (key); continue; }
      cur = i;
      TplTok * t = toks.get (i);
      if (! structure)
      {
         if (t->kind == 0 && t->text == "throw" && throw_stat) lower_throw (i);
         continue;
      }
      if (hnd_body.contains (key))
      {
         region (3, hnd_body.get (key) - 1);
      }
      string at = IntToStr (t->line) + ":" + IntToStr (t->col);
      if (pads.contains (at)) pad (i);
      if (t->kind == 3 && t->text == "[")
      {
         int lb = lambda_body (i);
         if (lb >= 0) { region (4, lb); }
      }
      if (t->kind != 0) continue;
      string w = t->text;
      if (w == "try" && is (i + 1, "{"))
      {
         int body_end = match (i + 1, "{", "}");
         replace (body_end, "cm_try_pop ( ) ; }");
         int last = body_end;
         if (! is (last + 1, "catch")) { fail (t, "catch expected after try block"); return; }
         string catches = "|";
         while (is (last + 1, "catch") && err == "") handler (last + 1, last, catches);
         replace (i, "{ if ( _setjmp ( cm_try_push ( \"" + catches + "\" ) ) == 0 )");
         TplTok * lt = toks.get (last);
         edit (lt->end, lt->end, " else cm_exc_resume ( ) ; }", EXC_AFTER);
         region (0, body_end);
      }
      else if ((w == "for" || w == "while" || w == "switch") && is (i + 1, "(") && ! do_while.contains (key))
      {
         region (w == "switch" ? 2 : 1, stmt_end (match (i + 1, "(", ")") + 1));
      }
      else if (w == "do")
      {
         int e = stmt_end (i + 1);
         if (is (e + 1, "while")) do_while.store (IntToStr (e + 1), true);
         region (1, e);
      }
      else if (w == "return") leave (i, leave_code (false, false, ! is (i + 1, ";")));
      else if (w == "break") leave (i, leave_code (true, true, false));
      else if (w == "continue") leave (i, leave_code (true, false, false));
      else if (w == "goto" && goto_leaves (i)) { fail (t, "goto inside try block or catch handler is not supported"); return; }
   }
}

/* zacatek deklarace (na urovni souboru nebo prostoru jmen), v niz je token i */
int ExcLower::item_start (int i)
{
   Sequence <bool> ns;   // otevrene { : prostor jmen / extern "C"
   int inner = 0;        // otevrene jine { (trida, funkce)
   int start = 0;
   for (int k = 0; k < i; k ++)
   {
      TplTok * t = toks.get (k);
      if (t->kind == 4) { if (inner == 0) start = k + 1; continue; }
      if (t->kind != 3) continue;
      if (t->text == "{")
      {
         bool is_ns = is (k - 1, "namespace") || is (k - 2, "namespace") ||
                      (k >= 2 && toks.get (k - 1)->kind == 2 && is (k - 2, "extern"));
         if (inner > 0) is_ns = false;
         ns.push (is_ns);
         if (! is_ns) inner ++;
         else start = k + 1;
      }
      else if (t->text == "}")
      {
         if (ns.size () > 0) { if (! ns.last ()) inner --; ns.pop (); }
         if (inner == 0) start = k + 1;
      }
      else if (t->text == ";" && inner == 0) start = k + 1;
   }
   return start;
}

/* static void cm_exc_drop_N (void * p) { delete (T *) p; } pred deklaraci s throw */
string ExcLower::drop_func (int i, string type)
{
   if (drops.contains (type)) return drops.get (type);
   int s = item_start (i);
   if (s >= i) return "0";
   /* throw ve tride, ktera je typem vyjimky (metoda ve tride) - bez ruseni kopie */
   for (int k = s; k < i; k ++)
      if ((is (k, "class") || is (k, "struct")) && is (k + 1, type)) return "0";
   string name = "cm_exc_drop_" + IntToStr (++ serial);
   /* retezec: delete (string *) p retezec neuvolni - prirazeni prazdneho (bez alokace) */
   string body = exc_norm (type) == "string" ? "string * q = ( string * ) p ; string e ; * q = e ; delete q ;" :
                 "delete ( " + type + " * ) p ;";
   edit (toks.get (s)->pos, toks.get (s)->pos, "static void " + name + " ( void * p ) { " + body + " } ");
   drops.store (type, name);
   return name;
}

void ExcLower::lower_throw (int i)
{
   TplTok * t = toks.get (i);
   if (is (i + 1, ";")) { replace (i, "cm_rethrow ( )"); return; }
   TplTok * prev = i > 0 ? toks.get (i - 1) : nullptr;
   if (prev != nullptr && ! (is (i - 1, ";") || is (i - 1, "{") || is (i - 1, "}") || is (i - 1, ")") ||
                             is (i - 1, "else") || is (i - 1, ":") || is (i - 1, "do")))
   {
      fail (t, "throw is supported only as a statement (throw x;)");
      return;
   }
   string k = IntToStr (t->line) + ":" + IntToStr (t->col);
   // --lib-headers: a throw in a part left out by the preprocessor (#ifndef QT_NO_QFUTURE of
   // qtconcurrentexception.cpp - this pass reads the text before the preprocessor): the parsed
   // program has no throw there, the text stays as it is
   if (! throws.contains (k) && cmm_lib_main != "") return;
   if (! throws.contains (k)) { fail (t, "cannot determine type of thrown expression"); return; }
   string rec = throws.get (k);
   int tab = rec.find ('\t');
   string type = rec.substr (0, tab);
   string names = rec.substr (tab + 1);
   string drop = "0";
   int tab2 = names.find ('\t');
   if (tab2 >= 0)
   {
      if (names.substr (tab2 + 1) == "1") drop = drop_func (i, type);
      names = names.substr (0, tab2);
   }
   int end = stmt_end (i);
   replace (i, "{ " + type + " cm_exc_v =");
   replace (end, "; cm_throw ( \"" + names + "\" , & cm_exc_v , sizeof ( " + type + " ) , " + drop + " ) ; }");
}

string ExcLower::result ()
{
   int cnt = e_pos.size ();
   Sequence <int> order;
   for (int k = 0; k < cnt; k ++)
   {
      order.add (k);
      int m = order.size () - 1;
      while (m > 0)
      {
         int a = order.get (m - 1);
         int b = order.get (m);
         if (e_pos.get (a) < e_pos.get (b) || (e_pos.get (a) == e_pos.get (b) && e_rank.get (a) <= e_rank.get (b))) break;
         order.change (m - 1, b);
         order.change (m, a);
         m --;
      }
   }
   string out = "";
   int cur = 0;
   seg_out.clear ();
   seg_orig.clear ();
   seg_len.clear ();
   for (int k = 0; k < cnt; k ++)
   {
      int e = order.get (k);
      int pos = e_pos.get (e);
      if (pos > cur)
      {
         seg_out.add ((int) out.length ()); seg_orig.add (cur); seg_len.add (pos - cur);
         out = out + text.substr (cur, pos - cur);
      }
      out = out + e_text.get (e);
      if (e_end.get (e) > cur) cur = e_end.get (e);
   }
   if (cur < (int) text.length ())
   {
      seg_out.add ((int) out.length ()); seg_orig.add (cur); seg_len.add ((int) text.length () - cur);
      out = out + text.substr (cur);
   }
   return out;
}

/* the position in text of the position p of the output of result (-1: in an inserted text) */
int ExcLower::orig_pos (int p)
{
   int lo = 0;
   int hi = seg_out.size () - 1;
   while (lo <= hi)
   {
      int mid = (lo + hi) / 2;
      if (p < seg_out.get (mid)) hi = mid - 1;
      else if (p >= seg_out.get (mid) + seg_len.get (mid)) lo = mid + 1;
      else return seg_orig.get (mid) + (p - seg_out.get (mid));
   }
   return -1;
}


/* ======================================================================

   Range-for nad tridou se size () a operator [] (2026-11-15, README kap. 99 - napr.
   Sequence <T> z lib/cmm-containers.h (drive volba --plain-containers)):

      for (DECL : EXPR) BODY
      =>  { T & cm_r1 = EXPR; for (int cm_i1 = 0; cm_i1 < cm_r1 . size (); cm_i1 ++)
            { DECL = cm_r1 [cm_i1]; BODY } }

   Typ EXPR urci prvni pruchod (range_fors - parser a resolve_types).

   ====================================================================== */

bool range_class_ok (CmmClass * cls)
{
   if (cls == nullptr || cls->members == nullptr || is_cpp_class (cls)) return false;
   bool size = false;
   bool index = false;
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * d = item->toSimpleDecl ())
      {
         if (d->item_name == "size") size = true;
         if (d->item_name == "operator_index") index = true;   // prejmenovany uz v parseru (bod 7.3)
         for (CmmDeclarator * dd = d->declarator; dd != nullptr; dd = dd->inner_declarator)   // operator [] (jmeno je prazdne)
            if (CmmBasicDeclarator * bd = dd->toBasicDeclarator ())
               if (bd->qual_name != nullptr)
                  if (CmmSpecialFuction * sf = bd->qual_name->toSpecialFuction ())
                     if (sf->spec_index) index = true;
      }
   return size && index;
}

/* true => text obsahuje for (... : ...) */
bool range_check (string text)
{
   if (text.find ("for") == string::npos && text.find ("Q_FOREACH") == string::npos && text.find ("extern") == string::npos &&
       text.find ("struct") == string::npos && text.find ("union") == string::npos && text.find ("enum") == string::npos &&
       text.find ("namespace") == string::npos) return false;
   Sequence <TplTok *> toks;
   tpl_lex (text, toks, true);
   // --lib-headers: foreach (T x, container) of Qt, for (int a = 0, b = 0; ...), namespace { },
   // extern declarations in functions (range_lower)
   if (cmm_lib_main != "")
      for (int i = 0; i + 1 < toks.size (); i ++)
         if (toks.get (i)->kind == 0 && (toks.get (i)->text == "foreach" || toks.get (i)->text == "Q_FOREACH" ||
                                         toks.get (i)->text == "for" || toks.get (i)->text == "extern" ||
                                         toks.get (i)->text == "struct" || toks.get (i)->text == "union" || toks.get (i)->text == "enum" ||
                                         toks.get (i)->text == "namespace"))
            return true;
   for (int i = 0; i + 1 < toks.size (); i ++)
      if (toks.get (i)->kind == 0 && toks.get (i)->text == "for" && toks.get (i + 1)->text == "(")
      {
         int depth = 0;
         for (int k = i + 1; k < toks.size (); k ++)
         {
            TplTok * t = toks.get (k);
            if (t->kind != 3) continue;
            if (t->text == "(") depth ++;
            else if (t->text == ")") { depth --; if (depth == 0) break; }
            else if (t->text == ":" && depth == 1) return true;
         }
      }
   return false;
}

string range_lower (string text, TplParser * parser, string & err, int & err_line, int & err_col)
{
   // trida kolekce: parser podle typu inicializace (__cm_auto, comp.cc on_simple_item) - bez
   // pomocneho parsovani celeho programu (drive parser->range_fors)
   ExcLower x;   // tokeny, stmt_end, upravy textu
   x.text = text;
   tpl_lex (text, x.toks, true);
   int serial = 0;
   int line_base = 0;   // #line N (cmm_main.cc preprocess_unit): radky jako v parseru prvniho pruchodu
   int line_raw = 0;
   for (int i = 0; i < x.toks.size (); i ++)
   {
      TplTok * t = x.toks.get (i);
      if (t->kind == 4 && t->text.substr (0, 6) == "#line ")
      {
         line_base = atoi (t->text.substr (6).c_str ());
         line_raw = t->line;
         continue;
      }
      int line = line_raw > 0 ? line_base + (t->line - line_raw - 1) : t->line;
      if (cmm_lib_main != "" && t->kind == 0 && (t->text == "foreach" || t->text == "Q_FOREACH") && x.is (i + 1, "("))
      {
         // foreach (T x, container) body  =>  a loop over a copy of the container (as the macro
         // of Qt: the container is evaluated once), elements by at (i):
         //    { const __cm_auto cm_rN = container ; for (__cm_auto cm_iN = cm_rN.begin (); cm_iN != cm_rN.end (); ++ cm_iN) { T x = * cm_iN; body } }
         int fclose = x.match (i + 1, "(", ")");
         int comma = -1;
         int fdepth = 0;
         for (int k = i + 1; k < fclose; k ++)
         {
            TplTok * u = x.toks.get (k);
            if (u->kind != 3) continue;
            if (u->text == "(" || u->text == "[" || u->text == "{") fdepth ++;
            else if (u->text == ")" || u->text == "]" || u->text == "}") fdepth --;
            else if (u->text == "," && fdepth == 1) comma = k;   // the last one: QMap <K, V> x, container
         }
         if (comma < 0) continue;
         // (foreach (item, list) of kernel/list.h of ToaruOS: one name, no type - a macro of the
         // source, left to the preprocessor)
         // (only in a source of C: foreach (indexPair, list) of Qt with a variable declared
         //  before - qstandarditemmodel.cpp - is the loop of Qt)
         if (comma == i + 3 && x.toks.get (i + 2)->kind == 0 &&
             cmm_c_source ()) continue;
         int fbody_end = x.stmt_end (fclose + 1);
         serial ++;
         string fr = "cm_r" + IntToStr (serial);
         string fn = "cm_i" + IntToStr (serial);
         string fdecl = text.substr (x.toks.get (i + 2)->pos, x.toks.get (comma - 1)->end - x.toks.get (i + 2)->pos);
         string fexpr = text.substr (x.toks.get (comma + 1)->pos, x.toks.get (fclose - 1)->end - x.toks.get (comma + 1)->pos);
         // (with the const iterators of the copy, as the macro of Qt: the functions it calls are in
         // the object that g++ makes of the same source; any container with begin () and end ())
         x.edit (t->pos, x.toks.get (fclose)->end,
                 "{ const __cm_auto " + fr + " = " + fexpr + " ; for ( __cm_auto " + fn + " = " + fr + " . begin ( ) ; " +
                 fn + " != " + fr + " . end ( ) ; ++ " + fn + " ) { " + fdecl + " = * " + fn + " ;");
         TplTok * fbe = x.toks.get (fbody_end);
         x.edit (fbe->end, fbe->end, " } }");
         continue;
      }
      if (cmm_lib_main != "" && t->kind == 0 && t->text == "struct" && i > 0 &&
          (x.toks.get (i - 1)->text == "static" || x.toks.get (i - 1)->text == "const"))
      {
         // static const struct [X] { ... } table [] = { ... };
         //    =>  struct X { ... } ; static const X table [] = { ... };
         // (a class and its variable in one declaration: the parser reads the variable as a statement)
         int open = x.is (i + 1, "{") ? i + 1 : (i + 2 < x.toks.size () && x.toks.get (i + 1)->kind == 0 && x.is (i + 2, "{")) ? i + 2 : -1;
         int first = i;
         while (first > 0 && x.toks.get (first - 1)->kind == 0 &&
                (x.toks.get (first - 1)->text == "static" || x.toks.get (first - 1)->text == "const")) first --;
         int sclose = open >= 0 ? x.match (open, "{", "}") : -1;
         bool has_var = sclose > 0 && sclose + 1 < x.toks.size () &&
                        (x.toks.get (sclose + 1)->kind == 0 || x.is (sclose + 1, "*"));
         if (has_var && ! (first > 0 && x.toks.get (first - 1)->text == "typedef"))
         {
            string sname = open == i + 2 ? x.toks.get (i + 1)->text : string ("");
            string prefix = text.substr (x.toks.get (first)->pos, t->pos - x.toks.get (first)->pos);
            x.edit (x.toks.get (first)->pos, t->pos, "");
            if (sname == "")
            {
               serial ++;
               sname = "__cm_table_" + IntToStr (serial);
               x.edit (t->end, t->end, " " + sname);
            }
            x.edit (x.toks.get (sclose)->end, x.toks.get (sclose)->end, " ; " + prefix + " " + sname + " ");
         }
         continue;
      }
      if (cmm_lib_main != "" && t->kind == 0 && t->text == "namespace" && x.is (i + 1, "{"))
      {
         // namespace { ... } of a source: its declarations (they are not made local to the file)
         int nclose = x.match (i + 1, "{", "}");
         x.edit (t->pos, x.toks.get (i + 1)->end, "");
         x.edit (x.toks.get (nclose)->pos, x.toks.get (nclose)->end, "");
         continue;
      }
      if (t->kind != 0 || t->text != "for" || ! x.is (i + 1, "(")) continue;
      int close = x.match (i + 1, "(", ")");
      if (cmm_lib_main != "")
      {
         // for (int i = 0, n = f (); c; s) body  =>  { int i = 0, n = f () ; for ( ; c; s) body }
         int semi = -1, assign = -1, sep = -1;
         int hdepth = 0;
         for (int k = i + 1; k < close && semi < 0; k ++)
         {
            TplTok * u = x.toks.get (k);
            if (u->kind != 3) continue;
            if (u->text == "(" || u->text == "[" || u->text == "{") hdepth ++;
            else if (u->text == ")" || u->text == "]" || u->text == "}") hdepth --;
            else if (hdepth != 1) continue;
            else if (u->text == ";") semi = k;
            else if (u->text == "=" && assign < 0) assign = k;
            else if (u->text == "," && assign >= 0) sep = k;
         }
         if (semi > i + 2 && sep >= 0)
         {
            int hbody_end = x.stmt_end (close + 1);
            string init = text.substr (x.toks.get (i + 2)->pos, x.toks.get (semi - 1)->end - x.toks.get (i + 2)->pos);
            x.edit (t->pos, x.toks.get (semi)->end, "{ " + init + " ; for ( ;");
            TplTok * hbe = x.toks.get (hbody_end);
            x.edit (hbe->end, hbe->end, " }");
            continue;
         }
      }
      int colon = -1;
      int depth = 0;
      for (int k = i + 1; k < close && colon < 0; k ++)
      {
         TplTok * u = x.toks.get (k);
         if (u->kind != 3) continue;
         if (u->text == "(" || u->text == "[" || u->text == "{") depth ++;
         else if (u->text == ")" || u->text == "]" || u->text == "}") depth --;
         else if (u->text == ":" && depth == 1) colon = k;
      }
      // for (p = c ? a : b; ...) - dvojtecka z ?: (range-for nema v zavorkach strednik)
      for (int k = i + 1; k < close && colon >= 0; k ++)
         if (x.toks.get (k)->kind == 3 && x.toks.get (k)->text == ";") colon = -1;
      if (colon < 0) continue;
      int body_end = x.stmt_end (close + 1);
      serial ++;
      string r = "cm_r" + IntToStr (serial);
      string n = "cm_i" + IntToStr (serial);
      string decl = text.substr (x.toks.get (i + 2)->pos, x.toks.get (colon - 1)->end - x.toks.get (i + 2)->pos);
      string expr = text.substr (x.toks.get (colon + 1)->pos, x.toks.get (close - 1)->end - x.toks.get (colon + 1)->pos);
      x.edit (t->pos, x.toks.get (close)->end,
              "{ __cm_auto & " + r + " = " + expr + " ; for ( int " + n + " = 0 ; " + n + " < " + r +
              " . size ( ) ; " + n + " ++ ) { " + decl + " = " + r + " [ " + n + " ] ;");
      TplTok * be = x.toks.get (body_end);
      x.edit (be->end, be->end, " } }");
   }
   if (cmm_lib_main != "")
   {
      // extern T f (...); extern T v; in a function: the declaration is moved before the function
      // (a declaration of the file)
      Sequence <bool> braces;      // true: the brace opens a function body or a statement
      int in_code = 0;
      int top_pos = x.toks.size () > 0 ? x.toks.get (0)->pos : 0;
      for (int i = 0; i < x.toks.size (); i ++)
      {
         TplTok * t = x.toks.get (i);
         if (t->kind == 3 && t->text == "{")
         {
            bool code = in_code > 0;
            if (i > 0)
            {
               TplTok * prev = x.toks.get (i - 1);
               if (prev->text == ")" || prev->text == "const" || prev->text == "else" || prev->text == "do" || prev->text == "try") code = true;
            }
            braces.add (code);
            if (code) in_code ++;
         }
         else if (t->kind == 3 && t->text == "}")
         {
            if (braces.size () > 0)
            {
               if (braces.get (braces.size () - 1)) in_code --;
               braces.pop ();
            }
            if (braces.size () == 0 && i + 1 < x.toks.size ()) top_pos = x.toks.get (i + 1)->pos;
         }
         else if (t->kind == 3 && t->text == ";" && braces.size () == 0)
         {
            if (i + 1 < x.toks.size ()) top_pos = x.toks.get (i + 1)->pos;
         }
         else if (t->kind == 0 && (t->text == "struct" || t->text == "union" || t->text == "enum") && in_code > 0 && i > 0 &&
                  (x.toks.get (i - 1)->text == ";" || x.toks.get (i - 1)->text == "{" || x.toks.get (i - 1)->text == "}"))
         {
            // union { ... } u;  enum { A, B } mode = A;  struct X { ... } x; in a function:
            //    =>  union N { ... } ; N u;   (the type, then its variable)
            int open = x.is (i + 1, "{") ? i + 1 : (i + 2 < x.toks.size () && x.toks.get (i + 1)->kind == 0 && x.is (i + 2, "{")) ? i + 2 : -1;
            int sclose = open >= 0 ? x.match (open, "{", "}") : -1;
            bool has_var = sclose > 0 && sclose + 1 < x.toks.size () &&
                           (x.toks.get (sclose + 1)->kind == 0 || x.is (sclose + 1, "*"));
            if (has_var)
            {
               string sname = open == i + 2 ? x.toks.get (i + 1)->text : string ("");
               if (sname == "")
               {
                  serial ++;
                  sname = "__cm_local_" + IntToStr (serial);
                  x.edit (t->end, t->end, " " + sname);
               }
               x.edit (x.toks.get (sclose)->end, x.toks.get (sclose)->end, " ; " + sname + " ");
            }
            // union { ... } ; u ; - the same in the text of an instance (printed from the tree of
            // the parser, where the variable is a statement after the type)
            else if (open == i + 1 && sclose > 0 && sclose + 3 < x.toks.size () && x.is (sclose + 1, ";") &&
                     x.toks.get (sclose + 2)->kind == 0 && x.is (sclose + 3, ";"))
            {
               serial ++;
               string sname = "__cm_local_" + IntToStr (serial);
               x.edit (t->end, t->end, " " + sname);
               x.edit (x.toks.get (sclose + 2)->pos, x.toks.get (sclose + 2)->pos, sname + " ");
            }
         }
         // (extern T f (); in a function: read by the parser in the global scope - comp.cc
         // parse_stat. It was moved in the text before the function, also into a part of the
         // source left out by #if ... #endif: the function was then called by its plain name.)
      }
   }
   err = "";
   err_line = 0;
   err_col = 0;
   return x.result ();
}

/* true => text obsahuje try nebo throw */
bool exc_check (string text)
{
   if (text.find ("try") == string::npos && text.find ("throw") == string::npos) return false;
   Sequence <TplTok *> toks;
   tpl_lex (text, toks, true);
   for (int i = 0; i < toks.size (); i ++)
      if (toks.get (i)->kind == 0 && (toks.get (i)->text == "try" || toks.get (i)->text == "throw")) return true;
   return false;
}

/* --lib-headers (a source of a library compiled together with objects of g++): exceptions of
   C++ cannot pass through the code of cmm, and its own exceptions (setjmp / longjmp of
   cminirt) are not the exceptions of the library. The source is compiled as with
   g++ -fno-exceptions would be: try { A } catch (...) { B } is the block { A }, the handlers
   are left out (blanked - the lines keep their numbers). A throw outside of a handler stays
   and is lowered as before. */
string exc_strip (string text)
{
   Sequence <TplTok *> toks;
   tpl_lex (text, toks, true);
   string out = text;
   bool changed = false;
   int n = toks.size ();
   for (int i = 0; i + 1 < n; i ++)
   {
      TplTok * t = toks.get (i);
      if (t->kind != 0) continue;
      int from = -1;
      int to = -1;
      // (directives between try and its block: try / #endif / { - the try that stayed sent the
      // whole source with its headers through two more parsers of exc_lower, 2026-12-14)
      int after_try = i + 1;
      while (after_try + 1 < n && toks.get (after_try)->kind == 4) after_try ++;
      if (t->text == "try" && toks.get (after_try)->text == "{")
      {
         from = t->pos;
         to = t->end;
      }
      else if (t->text == "catch" && toks.get (i + 1)->text == "(")
      {
         int k = i + 1;
         int depth = 0;
         for ( ; k < n; k ++)   // ( ... )
         {
            if (toks.get (k)->text == "(") depth ++;
            else if (toks.get (k)->text == ")") { depth --; if (depth == 0) break; }
         }
         if (k + 1 >= n || toks.get (k + 1)->text != "{") continue;
         k ++;
         depth = 0;
         for ( ; k < n; k ++)   // { ... }
         {
            if (toks.get (k)->kind != 3) continue;
            if (toks.get (k)->text == "{") depth ++;
            else if (toks.get (k)->text == "}") { depth --; if (depth == 0) break; }
         }
         if (k >= n) continue;
         from = t->pos;
         to = toks.get (k)->end;
         i = k;
      }
      if (from < 0) continue;
      string blank = "";
      for (int p = from; p < to; p ++)
         blank = blank + (text [p] == '\n' ? "\n" : " ");
      out = out.substr (0, from) + blank + out.substr (to);
      changed = true;
   }
   return changed ? out : text;
}

string exc_lower (string text, TplParser * parser, string & err, int & err_line, int & err_col)
{
   /* 1. try / catch, bloky uklidu (obsluhy jsou pak obycejne deklarace - prvni pruchod
      zna catch (int i)) */
   ExcLower x;
   x.text = text;
   tpl_lex (text, x.toks, true);
   {
      Sequence <string> keys;
      Sequence <string> values;
      parser->cleanup_decls (text, keys, values);
      for (int k = 0; k < keys.size (); k ++)
         if (keys.get (k).substr (0, 2) == "R ") x.rets.store (keys.get (k), values.get (k));
         else if (keys.get (k).substr (0, 2) == "T ") x.throws.store (keys.get (k).substr (2), values.get (k));
         else x.pads.store (keys.get (k), values.get (k));
   }
   x.run ();
   string out = text;
   if (x.err == "")
   {
      out = x.result ();
      /* 2. throw x; podle typu z prvniho pruchodu */
      ExcLower y;
      y.structure = false;
      y.throw_stat = true;
      y.serial = x.serial;
      y.text = out;
      tpl_lex (out, y.toks, true);
      // (the types of the thrown values: from the reading of step 1 - a throw of the rewritten
      //  text is found in the text before it; the rewrite of try / catch does not change a throw)
      Dictionary <int, string> x_at;   // position of a token of text => "line:col"
      for (int k = 0; k < x.toks.size (); k ++)
         if (x.toks.get (k)->kind == 0 && x.toks.get (k)->text == "throw")
            x_at.store (x.toks.get (k)->pos, IntToStr (x.toks.get (k)->line) + ":" + IntToStr (x.toks.get (k)->col));
      for (int k = 0; k < y.toks.size (); k ++)
      {
         TplTok * yt = y.toks.get (k);
         if (yt->kind != 0 || yt->text != "throw") continue;
         int q = x.orig_pos (yt->pos);
         if (q < 0 || ! x_at.contains (q) || ! x.throws.contains (x_at.get (q))) continue;
         y.throws.store (IntToStr (yt->line) + ":" + IntToStr (yt->col), x.throws.get (x_at.get (q)));
      }
      y.run ();
      if (y.err != "") x.err = y.err;
      if (y.err != "") { x.err_line = y.err_line; x.err_col = y.err_col; }
      else out = y.result ();
   }
   err = x.err;
   err_line = x.err_line;
   err_col = x.err_col;
   if (err != "") return text;
   return out;
}

CLOSE_NAMESPACE
