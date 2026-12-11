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

SemType * sem_class (CmmDecl * cls)
{
   if (cls != nullptr)
      if (CmmClass * c = cls->toClass ())
         if (c->full_class != nullptr) cls = c->full_class;   // dopredna deklarace => definice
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
      SemType * t = sem_pointer_to (sem_of_depth (p->type_from, depth + 1));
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

SemType * sem_of (CmmType * type)
{
   return sem_of_depth (type, 0);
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

/* typ parametru podle Itanium C++ ABI (--mangle=itanium, varianta a) planu): bez substituci S_
   (jmeno je jednoznacne i bez nich), trida jmenem instance (Box_int) */
static string sem_itanium_depth (SemType * t, int depth)
{
   if (t == nullptr || depth > 50) return "v";
   string cv = string (t->is_const ? "K" : "") + (t->is_volatile ? "V" : "");
   string u = t->is_unsigned ? "u" : "";
   string base;
   switch (t->kind)
   {
      case SEM_VOID: base = "v"; break;
      case SEM_BOOL: base = "b"; break;
      case SEM_CHAR: base = t->is_unsigned ? "h" : "c"; break;
      case SEM_WCHAR: base = "w"; break;
      case SEM_SHORT: base = t->is_unsigned ? "t" : "s"; break;
      case SEM_INT: base = t->is_unsigned ? "j" : "i"; break;
      case SEM_LONG: base = t->is_unsigned ? "m" : "l"; break;
      case SEM_LLONG: base = t->is_unsigned ? "y" : "x"; break;
      case SEM_FLOAT: base = "f"; break;
      case SEM_DOUBLE: base = "d"; break;
      case SEM_LDOUBLE: base = "e"; break;
      case SEM_POINTER: base = "P" + sem_itanium_depth (t->of, depth + 1); break;
      case SEM_REFERENCE: base = "R" + sem_itanium_depth (t->of, depth + 1); break;
      case SEM_ARRAY: base = "P" + sem_itanium_depth (t->of, depth + 1); break;   // parametr pole = ukazatel
      case SEM_FUNCTION:
      {
         base = "F" + sem_itanium_depth (t->of, depth + 1);
         for (int i = 0; i < t->params.size (); i++) base = base + sem_itanium_depth (t->params.get (i), depth + 1);
         if (t->dots) base = base + "z";
         if (t->params.size () == 0 && ! t->dots) base = base + "v";
         base = base + "E";
         break;
      }
      default:
         base = IntToStr ((int) t->name.length ()) + t->name;   // trida, vycet, jmeno
   }
   return cv + base;
}

string sem_itanium (SemType * t)
{
   return sem_itanium_depth (t, 0);
}

/* parametry funkce (bez horniho const hodnoty - jako Itanium); f () => v, ... => z */
string sem_itanium_params (CmmSimpleDecl * d)
{
   string r = "";
   int n = 0;
   bool dots = false;
   CmmItemSect * params = params_of (d);
   if (params != nullptr)
      for (CmmItem * p = params->first; p != nullptr; p = p->next)
      {
         if (p->toDotsParam () != nullptr) { dots = true; continue; }
         if (CmmSimpleDecl * s = p->toSimpleDecl ())
         {
            if (is_void_param (s)) continue;
            SemType * t = sem_of (s->item_type != nullptr ? s->item_type : s->type_spec);
            if (t != nullptr && t->kind == SEM_ARRAY) t = sem_pointer_to (t->of);
            if (t != nullptr && t->kind == SEM_FUNCTION) t = sem_pointer_to (t);
            if (t != nullptr && t->unqual != nullptr && t->kind != SEM_REFERENCE) t = t->unqual;   // const int x => i
            r = r + sem_itanium (t);
            n ++;
         }
      }
   if (dots) r = r + "z";
   if (n == 0 && ! dots) r = "v";
   return r;
}

/* CMM_CHECK_TYPES=1: typy vyrazu z parseru proti pruchodu resolve_types (prechod na typy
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
