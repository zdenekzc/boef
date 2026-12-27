/* sem-types.cc - semanticke typy: interning a most z AST (sem-types.h) */

#include "sem-types.h"
#include "cmm-classes.h"
#include "conv.h"
#include <stdio.h>
#include <stdlib.h>

OPEN_NAMESPACE

/* ---------------------------------------------------------------------- */

static Dictionary <string, SemType *> sem_table;   // klic => typ
static int sem_count = 0;

static SemType * sem_store (string key, SemType * t)
{
   sem_count ++;
   t->id = sem_count;
   sem_table.store (key, t);
   return t;
}

/* klic typu bez const / volatile teto urovne */
static string sem_cv_key (string base, bool is_const, bool is_volatile)
{
   return base + (is_const ? "K" : "") + (is_volatile ? "V" : "");
}

/* tentyz druh s priznaky cv: novy objekt podle t (unqual) */
static SemType * sem_with_cv (SemType * u, bool is_const, bool is_volatile)
{
   if (! is_const && ! is_volatile) return u;
   string key = sem_cv_key ("q" + IntToStr (u->id) + ":", is_const, is_volatile);
   if (sem_table.contains (key)) return sem_table.get (key);
   SemType * t = new SemType;
   t->kind = u->kind;
   t->is_unsigned = u->is_unsigned;
   t->is_const = is_const;
   t->is_volatile = is_volatile;
   t->of = u->of;
   t->count = u->count;
   for (int i = 0; i < u->params.size (); i++) t->params.add (u->params.get (i));
   t->dots = u->dots;
   t->const_method = u->const_method;
   t->decl = u->decl;
   t->name = u->name;
   t->unqual = u;
   return sem_store (key, t);
}

SemType * sem_qualified (SemType * t, bool is_const, bool is_volatile)
{
   if (t == nullptr) return nullptr;
   SemType * u = t->unqual != nullptr ? t->unqual : t;
   return sem_with_cv (u, is_const || t->is_const, is_volatile || t->is_volatile);
}

static SemType * sem_new (string key, SemKind kind)
{
   if (sem_table.contains (key)) return sem_table.get (key);
   SemType * t = new SemType;
   t->kind = kind;
   return sem_store (key, t);
}

SemType * sem_basic (SemKind kind, bool is_unsigned)
{
   string key = "b" + IntToStr ((int) kind) + (is_unsigned ? "u" : "");
   if (sem_table.contains (key)) return sem_table.get (key);
   SemType * t = new SemType;
   t->kind = kind;
   t->is_unsigned = is_unsigned;
   return sem_store (key, t);
}

SemType * sem_pointer_to (SemType * of)
{
   if (of == nullptr) return nullptr;
   string key = "p" + IntToStr (of->id);
   if (sem_table.contains (key)) return sem_table.get (key);
   SemType * t = new SemType;
   t->kind = SEM_POINTER;
   t->of = of;
   return sem_store (key, t);
}

SemType * sem_reference_to (SemType * of)
{
   if (of == nullptr) return nullptr;
   if (of->kind == SEM_REFERENCE) return of;   // T & & => T &
   string key = "r" + IntToStr (of->id);
   if (sem_table.contains (key)) return sem_table.get (key);
   SemType * t = new SemType;
   t->kind = SEM_REFERENCE;
   t->of = of;
   return sem_store (key, t);
}

SemType * sem_array_of (SemType * of, long count)
{
   if (of == nullptr) return nullptr;
   string key = "a" + IntToStr (of->id) + "_" + LongToStr (count);
   if (sem_table.contains (key)) return sem_table.get (key);
   SemType * t = new SemType;
   t->kind = SEM_ARRAY;
   t->of = of;
   t->count = count;
   return sem_store (key, t);
}

SemType * sem_function (SemType * result, Sequence <SemType *> & params, bool dots, bool const_method)
{
   if (result == nullptr) result = sem_basic (SEM_INT, false);
   string key = "f" + IntToStr (result->id) + "(";
   for (int i = 0; i < params.size (); i++)
      key = key + (i > 0 ? "," : "") + (params.get (i) != nullptr ? IntToStr (params.get (i)->id) : string ("?"));
   key = key + (dots ? ",..." : "") + ")" + (const_method ? "K" : "");
   if (sem_table.contains (key)) return sem_table.get (key);
   SemType * t = new SemType;
   t->kind = SEM_FUNCTION;
   t->of = result;
   for (int i = 0; i < params.size (); i++) t->params.add (params.get (i));
   t->dots = dots;
   t->const_method = const_method;
   return sem_store (key, t);
}

/* trida a vycet podle deklarace: klic z poradi prvniho pouziti deklarace */
static Dictionary <CmmDecl *, SemType *> sem_decls;

static SemType * sem_decl_type (CmmDecl * d, SemKind kind)
{
   if (d == nullptr) return nullptr;
   if (sem_decls.contains (d)) return sem_decls.get (d);
   SemType * t = new SemType;
   t->kind = kind;
   t->decl = d;
   t->name = d->item_name;
   sem_count ++;
   t->id = sem_count;
   sem_decls.store (d, t);
   return t;
}

/* how many times a declaration of a class was replaced by its definition: a type made through
   such a step is not remembered for its node (sem_of) - the declaration of a nested class in
   the pattern of a template is pointed to the class of each instance in turn (full_class,
   comp-tpl.cc) */
static long sem_forwarded = 0;

SemType * sem_class (CmmDecl * cls)
{
   if (cls != nullptr)
      if (CmmClass * c = cls->toClass ())
      {
         // a class that is only declared => its definition (as complete_class; a class with a
         // body is itself - an explicit specialization has the pattern in full_class)
         int guard = 0;
         while (c->members == nullptr && c->full_class != nullptr && guard ++ < 100)
         {
            c = c->full_class;
            sem_forwarded ++;
         }
         cls = c;
      }
   return sem_decl_type (cls, SEM_CLASS);
}

SemType * sem_enum (CmmDecl * en) { return sem_decl_type (en, SEM_ENUM); }

SemType * sem_named (string name)
{
   SemType * t = sem_new ("n" + name, SEM_NAMED);
   t->name = name;
   return t;
}

SemType * sem_unknown (string what)
{
   SemType * t = sem_new ("x" + what, SEM_UNKNOWN);
   t->name = what;
   return t;
}

/* ---------------------------------------------------------------------- */

/* CmmSimpleType => zakladni typ */
static SemType * sem_simple (CmmSimpleType * st)
{
   bool u = st->a_unsigned;
   if (st->a_void) return sem_basic (SEM_VOID, false);
   if (st->a_bool) return sem_basic (SEM_BOOL, false);
   if (st->a_wchar) return sem_basic (SEM_WCHAR, false);
   if (st->a_char && ! st->a_int) return sem_basic (SEM_CHAR, u);
   if (st->a_short) return sem_basic (SEM_SHORT, u);
   if (st->a_long_double) return sem_basic (SEM_LDOUBLE, false);
   if (st->a_long_long) return sem_basic (SEM_LLONG, u);
   if (st->a_long) return sem_basic (SEM_LONG, u);
   if (st->a_float) return sem_basic (SEM_FLOAT, false);
   if (st->a_double) return sem_basic (SEM_DOUBLE, false);
   return sem_basic (SEM_INT, u);
}

static long sem_array_count (CmmArrayDeclarator * a)
{
   if (a->lim == nullptr) return -1;
   if (CmmIntValue * v = a->lim->toIntValue ())
      return (long) strtoll (v->value.c_str (), nullptr, 0);
   if (a->lim->item_value != nullptr && a->lim->item_value->kind == longVariant)
      return a->lim->item_value->v_long;
   return -1;
}

static SemType * sem_of_depth (CmmType * type, int depth);

static SemType * sem_function_of (CmmFunctionDeclarator * f, int depth)
{
   Sequence <SemType *> params;
   bool dots = false;
   if (f->parameters != nullptr)
      for (CmmItem * p = f->parameters->first; p != nullptr; p = p->next)
      {
         if (p->toDotsParam () != nullptr) { dots = true; continue; }
         if (CmmSimpleDecl * s = p->toSimpleDecl ())
         {
            if (is_void_param (s)) continue;
            CmmType * pt = s->item_type != nullptr ? s->item_type : s->type_spec;
            SemType * st = sem_of_depth (pt, depth + 1);
            // parametr pole / funkce => ukazatel
            if (st != nullptr && st->kind == SEM_ARRAY) st = sem_pointer_to (st->of);
            else if (st != nullptr && st->kind == SEM_FUNCTION) st = sem_pointer_to (st);
            params.add (st != nullptr ? st : sem_unknown ("param"));
         }
      }
   return sem_function (sem_of_depth (f->type_from, depth + 1), params, dots, f->a_const);
}

static SemType * sem_of_depth (CmmType * type, int depth)
{
   if (type == nullptr) return nullptr;
   if (depth > 100) return sem_unknown ("depth");

   if (CmmReferenceDeclarator * r = type->toReferenceDeclarator ())
      return sem_reference_to (sem_of_depth (r->type_from, depth + 1));
   if (CmmPointerDeclarator * p = type->toPointerDeclarator ())
   {
      // (a declarator that has no type yet, while its declaration is read: a pointer all the same)
      SemType * to = sem_of_depth (p->type_from, depth + 1);
      SemType * t = sem_pointer_to (to != nullptr ? to : sem_unknown ("none"));
      if (t != nullptr && p->cv_spec != nullptr) t = sem_qualified (t, p->cv_spec->cv_const, p->cv_spec->cv_volatile);
      return t;
   }
   if (CmmArrayDeclarator * a = type->toArrayDeclarator ())
      return sem_array_of (sem_of_depth (a->type_from, depth + 1), sem_array_count (a));
   if (CmmFunctionDeclarator * f = type->toFunctionDeclarator ())
      return sem_function_of (f, depth);
   if (CmmConstSpecifier * c = type->toConstSpecifier ())
      return sem_qualified (sem_of_depth (c->type_spec, depth + 1), true, false);
   if (CmmVolatileSpecifier * v = type->toVolatileSpecifier ())
      return sem_qualified (sem_of_depth (v->type_spec, depth + 1), false, true);
   if (CmmDeclSpec * ds = type->toDeclSpec ())
      return sem_of_depth (ds->type_spec, depth + 1);
   if (CmmTypedef * td = type->toTypedef ())
      return sem_of_depth (td->item_type, depth + 1);
   if (CmmSimpleType * st = type->toSimpleType ())
      return sem_simple (st);
   if (CmmClass * cls = type->toClass ())
      return sem_class (cls);
   if (CmmEnum * en = type->toEnum ())
      return sem_enum (en);
   if (CmmTypename * tn = type->toTypename ())
   {
      if (tn->item_type != nullptr && tn->item_type != type) return sem_of_depth (tn->item_type, depth + 1);
      return sem_named (tn->qual_name != nullptr ? get_simple_name (tn->qual_name) : string ("?"));
   }
   if (CmmTemplateName * tpl = type->toTemplateName ())
   {
      if (tpl->item_type != nullptr && tpl->item_type != type) return sem_of_depth (tpl->item_type, depth + 1);
      if (tpl->item_decl != nullptr && tpl->item_decl != type) return sem_of_depth (tpl->item_decl, depth + 1);
      return sem_named (get_simple_name (tpl->left));
   }
   if (CmmName * n = type->toName ())
   {
      // jmeno typu: deklarace (trida, typedef, vycet); u promenne jeji typ
      CmmDecl * d = n->item_decl;
      if (d != nullptr && d != type)
      {
         if (CmmSimpleDecl * sd = d->toSimpleDecl ()) return sem_of_depth (sd->item_type, depth + 1);
         return sem_of_depth (d, depth + 1);
      }
      if (n->item_type != nullptr && n->item_type != type) return sem_of_depth (n->item_type, depth + 1);
      return sem_named (get_simple_name (n));
   }
   if (CmmSimpleDecl * sd = type->toSimpleDecl ())
      return sem_of_depth (sd->item_type, depth + 1);
   return sem_unknown (kind_to_str (type->kind));
}

/* The type of a node is remembered (docs/sem-types-plan.md step 1), so that the questions about
   types can go through sem_of without computing it again: a table node => type.
   Remembered only when nothing can change it later:
   - no SEM_NAMED and no SEM_UNKNOWN inside (a name that is bound later, a parameter of a template),
   - no array of an unknown count (the value of the limit may be computed later),
   - a class only with its body: the type of a class that is only declared is replaced by the
     type of its definition when the definition is read (sem_class, full_class),
   - no step from a declaration of a class to its definition on the way (sem_forwarded). */
static Dictionary <CmmType *, SemType *> sem_nodes;

static bool sem_final (SemType * t, int depth)
{
   if (t == nullptr || depth > 50) return false;
   switch (t->kind)
   {
      case SEM_UNKNOWN: case SEM_NAMED: return false;
      case SEM_POINTER: case SEM_REFERENCE: return sem_final (t->of, depth + 1);
      case SEM_ARRAY: return t->count >= 0 && sem_final (t->of, depth + 1);
      case SEM_FUNCTION:
         if (t->of != nullptr && ! sem_final (t->of, depth + 1)) return false;
         for (int i = 0; i < t->params.size (); i ++)
            if (! sem_final (t->params.get (i), depth + 1)) return false;
         return true;
      case SEM_CLASS:
      {
         CmmClass * c = t->decl != nullptr ? t->decl->toClass () : nullptr;
         return c != nullptr && c->members != nullptr;
      }
      default: return true;
   }
}

SemType * sem_of (CmmType * type)
{
   if (type == nullptr) return nullptr;
   if (sem_nodes.contains (type)) return sem_nodes.get (type);
   long forwarded = sem_forwarded;
   SemType * t = sem_of_depth (type, 0);
   if (forwarded == sem_forwarded && sem_final (t, 0)) sem_nodes.store (type, t);
   return t;
}

/* ---------------------------------------------------------------------- */

static string sem_basic_text (SemType * t)
{
   string u = t->is_unsigned ? "unsigned " : "";
   switch (t->kind)
   {
      case SEM_VOID: return "void";
      case SEM_BOOL: return "bool";
      case SEM_CHAR: return u + "char";
      case SEM_WCHAR: return "wchar_t";
      case SEM_SHORT: return u + "short";
      case SEM_INT: return t->is_unsigned ? string ("unsigned") : string ("int");
      case SEM_LONG: return u + "long";
      case SEM_LLONG: return u + "long long";
      case SEM_FLOAT: return "float";
      case SEM_DOUBLE: return "double";
      case SEM_LDOUBLE: return "long double";
      case SEM_CLASS: return t->name;
      case SEM_ENUM: return t->name;
      case SEM_NAMED: return t->name;
      case SEM_UNKNOWN: return "<" + t->name + ">";
      default: return "?";
   }
}

static string sem_cv_text (SemType * t)
{
   return string (t->is_const ? " const" : "") + (t->is_volatile ? " volatile" : "");
}

/* zapis jako v C: inner je text deklaratoru (zevnitr) */
static string sem_decl_text (SemType * t, string inner, int depth)
{
   if (t == nullptr) return "?" + inner;
   if (depth > 50) return "..." + inner;
   switch (t->kind)
   {
      case SEM_POINTER:
      {
         string s = " *" + sem_cv_text (t) + inner;
         if (t->of != nullptr && (t->of->kind == SEM_ARRAY || t->of->kind == SEM_FUNCTION)) s = " (" + s.substr (1) + ")";
         return sem_decl_text (t->of, s, depth + 1);
      }
      case SEM_REFERENCE:
      {
         string s = " &" + inner;
         if (t->of != nullptr && (t->of->kind == SEM_ARRAY || t->of->kind == SEM_FUNCTION)) s = " (" + s.substr (1) + ")";
         return sem_decl_text (t->of, s, depth + 1);
      }
      case SEM_ARRAY:
         return sem_decl_text (t->of, inner + " [" + (t->count >= 0 ? LongToStr (t->count) : string ("")) + "]", depth + 1);
      case SEM_FUNCTION:
      {
         string ps = "";
         for (int i = 0; i < t->params.size (); i++)
            ps = ps + (i > 0 ? ", " : "") + sem_text (t->params.get (i));
         if (t->dots) ps = ps + (t->params.size () > 0 ? ", ..." : "...");
         return sem_decl_text (t->of, inner + " (" + ps + ")" + (t->const_method ? " const" : ""), depth + 1);
      }
      default:
         return (t->is_const ? "const " : "") + string (t->is_volatile ? "volatile " : "") + sem_basic_text (t) + inner;
   }
}

string sem_text (SemType * t)
{
   if (t == nullptr) return "(none)";
   return sem_decl_text (t, "", 0);
}

bool sem_integral (SemType * t)
{
   if (t == nullptr) return false;
   SemKind k = t->kind;
   return k == SEM_BOOL || k == SEM_CHAR || k == SEM_WCHAR || k == SEM_SHORT || k == SEM_INT ||
          k == SEM_LONG || k == SEM_LLONG || k == SEM_ENUM;
}

bool sem_real (SemType * t)
{
   if (t == nullptr) return false;
   return t->kind == SEM_FLOAT || t->kind == SEM_DOUBLE || t->kind == SEM_LDOUBLE;
}

/* ---------------------------------------------------------------------- */

/* The type of a target or of a value for the check: its SemType (docs/sem-types-plan.md step 2;
   it was the text code of ov_code - Pc, i, the name of a class - and a class named PlainBase
   was a pointer) without the reference, without const and volatile at every level, an array
   as a pointer to its element. As the codes did: long double is double, wchar_t is int. */
static SemType * sem_plain_depth (SemType * t, int depth)
{
   if (t == nullptr || depth > 50) return t;
   if (t->unqual != nullptr) t = t->unqual;
   switch (t->kind)
   {
      case SEM_REFERENCE: return sem_plain_depth (t->of, depth + 1);
      case SEM_POINTER: case SEM_ARRAY: return sem_pointer_to (sem_plain_depth (t->of, depth + 1));
      case SEM_LDOUBLE: return sem_basic (SEM_DOUBLE, false);
      case SEM_WCHAR: return sem_basic (SEM_INT, false);
      default: return t;
   }
}

SemType * sem_plain (CmmType * t)
{
   return sem_plain_depth (sem_of (t), 0);
}

/* the type in a message: int, unsigned char, Box *, int * * (the texts the codes of types had in the messages) */
string sem_plain_text (SemType * t)
{
   string stars = "";
   for (int guard = 0; t != nullptr && t->kind == SEM_POINTER && guard < 50; guard ++) { stars += " *"; t = t->of; }
   if (t == nullptr) return "void" + stars;
   string u = t->is_unsigned ? "unsigned " : "";
   string name = t->name;
   switch (t->kind)
   {
      case SEM_VOID: name = "void"; break;
      case SEM_BOOL: name = "bool"; break;
      case SEM_CHAR: name = u + "char"; break;
      case SEM_SHORT: name = u + "short"; break;
      case SEM_INT: name = u + "int"; break;
      case SEM_LONG: name = u + "long"; break;
      case SEM_LLONG: name = u + "long long"; break;
      case SEM_FLOAT: name = "float"; break;
      case SEM_DOUBLE: name = "double"; break;
      default: break;
   }
   return name + stars;
}

/* a class with its body, a number, a pointer to them: nothing read later changes the type */
bool sem_settled (SemType * t)
{
   for (int guard = 0; t != nullptr && t->kind == SEM_POINTER && guard < 50; guard ++) t = t->of;
   if (t == nullptr) return true;
   if (t->kind == SEM_UNKNOWN || t->kind == SEM_NAMED || t->kind == SEM_FUNCTION) return false;
   if (t->kind == SEM_CLASS)
   {
      CmmClass * c = t->decl != nullptr ? t->decl->toClass () : nullptr;
      return c != nullptr && c->members != nullptr;
   }
   return true;
}

/* the same type; two types that are not settled (a class that is only declared, a name
   without a declaration) are the same by their texts, as the codes were */
bool sem_same (SemType * a, SemType * b)
{
   if (a == b) return true;
   if (a == nullptr || b == nullptr) return false;
   if (sem_settled (a) && sem_settled (b)) return false;
   return sem_plain_text (a) == sem_plain_text (b);
}

/* ---------------------------------------------------------------------- */

/* The text code of a type (docs/sem-types-plan.md step 4): i int, l long, x long long, s short,
   c char, b bool, f float, d double, e long double, v void, u... unsigned, P a pointer (an array too),
   R a reference (with_ref), S the text of the compiler, E... an enumeration, otherwise the
   name of the class. The one place that writes the code: it is a part of the simple names of
   overloaded functions (f__d) and of the conversion operators (operator_conv_Pc), and the key
   that pairs a definition with its declaration. const and volatile are not in it. */
string sem_code (SemType * t, bool with_ref)
{
   string prefix = "";
   for (int guard = 0; t != nullptr && guard < 100; guard ++)
   {
      if (t->kind == SEM_REFERENCE) { if (with_ref) prefix += "R"; t = t->of; }
      else if (t->kind == SEM_POINTER || t->kind == SEM_ARRAY) { prefix += "P"; t = t->of; }
      else break;
   }
   if (t == nullptr) return prefix + "v";
   string u = t->is_unsigned ? "u" : "";
   switch (t->kind)
   {
      case SEM_BOOL: return prefix + "b";
      case SEM_CHAR: return prefix + u + "c";
      case SEM_SHORT: return prefix + u + "s";
      case SEM_INT: case SEM_WCHAR: return prefix + u + "i";
      case SEM_LONG: return prefix + u + "l";
      case SEM_LLONG: return prefix + u + "x";
      case SEM_FLOAT: return prefix + "f";
      case SEM_DOUBLE: return prefix + "d";
      case SEM_LDOUBLE: return prefix + "e";   // (the walk of the nodes wrote l, the code of long)
      case SEM_CLASS:
         if (t->decl != nullptr && t->decl->toClass () != nullptr) return prefix + t->decl->toClass ()->item_name;
         return prefix + t->name;
      case SEM_ENUM:
         if (t->decl != nullptr && t->decl->toEnum () != nullptr) return prefix + "E" + t->decl->toEnum ()->item_name;
         return prefix + "E" + t->name;
      case SEM_NAMED: return prefix + (t->name == "string" ? string ("S") : t->name);
      default: return prefix + "v";   // void, a function, a type that is not known
   }
}

/* --check-types: typy vyrazu z parseru proti pruchodu resolve_types (prechod na typy
   v hoocich parseru, bod 7 planu). Vypise rozdily na stderr, vraci jejich pocet. */

class SemTypeSnapshot : public TreeIfc
{
public:
   Sequence <CmmExpr *> exprs;
   Sequence <SemType *> types;
   void add (string name, CmmBasic * value) override { visit (value); }
   void visit (CmmBasic * b)
   {
      if (b == nullptr) return;
      if (b->toTemplate () != nullptr) return;   // vzor sablony (typy zavisle na T)
      b->subitems (this);
      if (CmmSimpleDecl * d = b->toSimpleDecl ())
         if (d->body != nullptr) visit (d->body);
      if (CmmClass * cls = b->toClass ())
         if (cls->members != nullptr)
            for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
               visit (item);
      if (CmmExpr * e = b->toExpr ())
         if (! e->type_flag)   // jen vyrazy, ne zapis typu
         {
            exprs.add (e);
            types.add (sem_of (e->item_type));
         }
   }
};

int check_parser_types (CmmItemSect * list)
{
   SemTypeSnapshot snap;
   for (CmmItem * item = list != nullptr ? list->first : nullptr; item != nullptr; item = item->next)
      snap.visit (item);
   resolve_types (list);
   int diffs = 0;
   for (int i = 0; i < snap.exprs.size (); i++)
   {
      CmmExpr * e = snap.exprs.get (i);
      SemType * before = snap.types.get (i);
      SemType * after = sem_of (e->item_type);
      if (before == after) continue;
      diffs ++;
      fprintf (stderr, "%s:%d:%d: types: %s parser %s, resolve_types %s\n",
               recallFileName (e->src_file).c_str (), e->src_line, e->src_col,
               kind_to_str (e->kind).c_str (), sem_text (before).c_str (), sem_text (after).c_str ());
   }
   fprintf (stderr, "types: %d expressions, %d differences\n", snap.exprs.size (), diffs);
   return diffs;
}

CLOSE_NAMESPACE

/* kate: indent-width 3; show-tabs true; replace-tabs true; remove-trailing-spaces all */
