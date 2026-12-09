/* cpp-common.cc - tridy C++ v C--: analyza nezavisla na generatoru (viz cpp-common.h);
   instrukce: instr-asm.cc (instr-asm-cpp.inc) */

#include "cpp-common.h"
#include "str.h"
#include "conv.h"
#include "inf.h"

OPEN_NAMESPACE

CmmClass * cpp_current_class = nullptr;
Sequence <CmmClass *> cpp_classes;
Dictionary <CmmBasic *, bool> cpp_enums;
Sequence <CmmSimpleDecl *> cpp_operators;

/* ======================================================================

   Atributy [[ ... ]]

   ====================================================================== */

/* atribut "jmeno", "jmeno = hodnota" nebo "jmeno (argumenty)" */
bool attr_match (CmmAttr * a, string name)
{
   CmmExpr * e = a->attr_expr;
   if (e == nullptr) return false;
   if (e->kind == assignExpr)
      if (CmmBinaryExpr * b = e->toBinaryExpr ())
         return get_simple_name (b->left) == name;
   if (CmmCallExpr * c = e->toCallExpr ())
      return get_simple_name (c->left) == name;
   return get_simple_name (e) == name;
}

CmmAttr * find_attr (CmmAttrSect * sect, string name)
{
   if (sect == nullptr) return nullptr;
   for (CmmAttrGroup * g = sect->first; g != nullptr; g = g->next)
      for (CmmAttr * a = g->first; a != nullptr; a = a->next)
         if (attr_match (a, name))
            return a;
   return nullptr;
}

string attr_text (CmmExpr * e)
{
   if (e == nullptr) return "";
   if (CmmIntValue * v = e->toIntValue ()) return v->value;
   return get_simple_name (e);
}

/* hodnota atributu ("" = neni, "1" = atribut bez hodnoty) */
string attr_value (CmmAttrSect * sect, string name)
{
   CmmAttr * a = find_attr (sect, name);
   if (a == nullptr) return "";
   CmmExpr * e = a->attr_expr;
   if (e->kind == assignExpr)
      if (CmmBinaryExpr * b = e->toBinaryExpr ())
         return attr_text (b->right);
   return "1";
}

bool is_cpp_class (CmmClass * cls)
{
   cls = complete_class (cls);
   return cls != nullptr && find_attr (cls->attr, "size") != nullptr;
}

/* index virtualni metody ve vtable (atribut vindex z pluginu gcc), -1 = nevirtualni */
long cpp_vindex (CmmSimpleDecl * f)
{
   string v = f == nullptr ? "" : attr_value (f->attr, "vindex");
   if (v == "") return -1;
   long n = -1;
   bool ok = false;
   StrToLong (v, n, ok);
   return ok ? n : -1;
}


CmmClass * cpp_lookup_class (CmmClass * cls);   // trida C++ nebo baze C++ tridy C--   // jmena pomocnych promennych cm_vo1, cm_vo2, ...

string cpp_symbol (CmmDecl * decl)
{
   CmmSimpleDecl * s = convSimpleDecl (decl);
   return s == nullptr ? "" : attr_value (s->attr, "name");
}

bool cpp_nontrivial (CmmClass * cls)
{
   return attr_value (complete_class (cls)->attr, "nontrivial") != "";
}

/* posun baze "to" v objektu "from" (base (B, posun) v atributech); -1 = neni baze */
long cpp_base_offset (CmmClass * from, CmmClass * to)
{
   from = complete_class (from);
   to = complete_class (to);
   if (from == nullptr || to == nullptr) return -1;
   if (from == to) return 0;
   if (from->base_list == nullptr) return -1;
   for (CmmBaseItem * b = from->base_list->first; b != nullptr; b = b->next)
   {
      CmmClass * base = complete_class (convClass (b->from_cls->item_decl));
      if (base == nullptr) continue;
      long inner = cpp_base_offset (base, to);
      if (inner < 0) continue;
      // posun baze z atributu base (jmeno, posun)
      long off = 0;
      for (CmmAttrGroup * g = from->attr != nullptr ? from->attr->first : nullptr; g != nullptr; g = g->next)
         for (CmmAttr * a = g->first; a != nullptr; a = a->next)
            if (CmmCallExpr * c = a->attr_expr != nullptr ? a->attr_expr->toCallExpr () : nullptr)
               if (get_simple_name (c->left) == "base" && c->param_list != nullptr && c->param_list->first != nullptr)
               {
                  CmmItem * first = c->param_list->first;
                  if (first->toExpr () != nullptr && get_simple_name (first->toExpr ()) == base->item_name &&
                      first->next != nullptr && first->next->toExpr () != nullptr)
                  {
                     bool ok = false;
                     StrToLong (attr_text (first->next->toExpr ()), off, ok);
                  }
               }
      return off + inner;
   }
   return -1;
}

/* ======================================================================

   Typy parametru a vysledku

   ====================================================================== */





/* zakladni typ ze specifikace (int, const QString, ...) */
void cpp_base_type (CmmItem * spec, CppType & t)
{
   int guard = 0;
   while (spec != nullptr && guard++ < 20)
   {
      if (CmmDeclSpec * d = spec->toDeclSpec ()) spec = d->type_spec;
      else if (CmmConstSpecifier * c = spec->toConstSpecifier ()) { t.is_const = true; spec = c->type_spec; }
      else break;
   }
   if (spec == nullptr) return;
   if (CmmSimpleType * st = spec->toSimpleType ())
   {
      if (st->a_void) { t.kind = T_VOID; t.base = "void"; return; }
      if (st->a_bool) { t.kind = T_BOOL; t.base = "bool"; return; }
      if (st->a_float) { t.kind = T_REAL; t.base = "float"; return; }
      if (st->a_double || st->a_long_double) { t.kind = T_REAL; t.base = "double"; return; }
      string u = st->a_unsigned ? "unsigned " : st->a_signed ? "signed " : "";
      if (st->a_char && ! st->a_int) { t.kind = T_CHAR; t.base = u + "char"; return; }
      t.kind = T_INT;
      if (st->a_short) t.base = u + "short";
      else if (st->a_long_long) t.base = u + "long long";
      else if (st->a_long) t.base = u + "long";
      else t.base = u + "int";
      if (st->a_unsigned && t.base == "unsigned ") t.base = "unsigned int";
      return;
   }
   if (CmmName * n = spec->toName ())
   {
      CmmClass * cls = complete_class (convClass (n->item_decl));
      if (cls != nullptr) { t.kind = T_CLASS; t.cls = cls; t.base = cls->item_name; return; }
      t.kind = T_OTHER;
      t.base = get_simple_name (n);
   }
}

/* deklaratory * a & az po zakladni jmeno (parametr) nebo po deklarator funkce (vysledek) */
void cpp_declarators (CmmDeclarator * d, CppType & t)
{
   while (d != nullptr)
   {
      if (d->toPointerDeclarator () != nullptr) t.ptr ++;
      else if (d->toReferenceDeclarator () != nullptr) t.ref = true;
      else if (d->toFunctionDeclarator () != nullptr) break;
      d = d->inner_declarator;
   }
}

CppType cpp_param_type (CmmSimpleDecl * p)
{
   CppType t;
   cpp_base_type (p->type_spec, t);
   cpp_declarators (p->declarator, t);
   return t;
}

CppType cpp_result_type (CmmSimpleDecl * f)
{
   CppType t;
   if (is_ctor_decl (f) || is_dtor_decl (f)) { t.kind = T_VOID; t.base = "void"; return t; }
   cpp_base_type (f->type_spec, t);
   cpp_declarators (f->declarator, t);
   return t;
}

/* typ vyrazu z typu urceneho comp.cc */
void cpp_from_type (CmmType * type, CppType & t)
{
   int guard = 0;
   while (type != nullptr && guard++ < 20)
   {
      if (CmmReferenceDeclarator * r = type->toReferenceDeclarator ()) type = r->type_from;
      else if (CmmPointerDeclarator * p = type->toPointerDeclarator ()) { t.ptr ++; type = p->type_from; }
      else if (CmmConstSpecifier * c = type->toConstSpecifier ()) { t.is_const = true; type = c->type_spec; }
      else break;
   }
   if (type == nullptr) return;
   if (CmmClass * cls = type->toClass ())
   {
      cls = complete_class (cls);
      if (is_string_class (cls)) { t.kind = T_CHAR; t.base = "char"; t.ptr ++; return; }   // cm_string
      t.kind = T_CLASS; t.cls = cls; t.base = cls->item_name;
      return;
   }
   cpp_base_type (type, t);
}

bool cpp_is_object (CppType & t)       // objekt tridy C++ (ne ukazatel)
{
   return t.kind == T_CLASS && t.ptr == 0 && is_cpp_class (t.cls);
}

bool cpp_varargs (CmmSimpleDecl * f)
{
   CmmItemSect * params = params_of (f);
   if (params != nullptr)
      for (CmmItem * p = params->first; p != nullptr; p = p->next)
         if (p->kind == dotsParam)
            return true;
   return false;
}

void cpp_params (CmmSimpleDecl * f, Sequence <CmmSimpleDecl *> & result)
{
   CmmItemSect * params = params_of (f);
   if (params != nullptr)
      for (CmmItem * p = params->first; p != nullptr; p = p->next)
         if (CmmSimpleDecl * s = p->toSimpleDecl ())
            if (! is_void_param (s))
               result.add (s);
}

/* ======================================================================

   Vyber pretizene funkce

   ====================================================================== */





CmmExpr * strip_parens (CmmExpr * e)
{
   while (e != nullptr && e->toSubexprExpr () != nullptr && e->toSubexprExpr ()->param != nullptr &&
          (e->toSubexprExpr ()->ptr == nullptr || e->toSubexprExpr ()->ptr->first == nullptr))
      e = e->toSubexprExpr ()->param;
   return e;
}

/* polozka vyctu tridy C++ (hodnota z pluginu) */
CmmEnumItem * cpp_enum_item (CmmExpr * e)
{
   if (e == nullptr) return nullptr;
   CmmDecl * decl = e->item_decl;
   if (decl == nullptr)
      if (CmmCompoundName * cn = e->toCompoundName ())
         decl = cn->right->item_decl;
   return decl != nullptr ? decl->toEnumItem () : nullptr;
}

/* trida, ktera je primo jmenem ve volani T (...) (docasny objekt) */
CmmClass * cpp_ctor_class (CmmExpr * left)
{
   CmmDecl * decl = left->item_decl;
   if (decl == nullptr)
      if (CmmCompoundName * cn = left->toCompoundName ())
         decl = cn->right->item_decl;
   CmmClass * cls = complete_class (convClass (decl));
   return is_cpp_class (cls) ? cls : nullptr;
}

/* operator deklarace (operator+ => "+"), "" = neni operator */
string cpp_decl_op (CmmSimpleDecl * f)
{
   CmmDeclarator * d = f->declarator;
   while (d != nullptr && d->toBasicDeclarator () == nullptr) d = d->inner_declarator;
   if (d == nullptr) return "";
   CmmName * n = d->toBasicDeclarator ()->qual_name;
   if (n == nullptr || n->kind != specialName) return "";
   CmmSpecialFuction * sf = n->toSpecialFuction ();
   if (sf->spec_add) return "+";
   if (sf->spec_sub) return "-";
   if (sf->spec_mul) return "*";
   if (sf->spec_div) return "/";
   if (sf->spec_mod) return "%";
   if (sf->spec_eq) return "==";
   if (sf->spec_ne) return "!=";
   if (sf->spec_lt) return "<";
   if (sf->spec_gt) return ">";
   if (sf->spec_le) return "<=";
   if (sf->spec_ge) return ">=";
   if (sf->spec_add_assign) return "+=";
   if (sf->spec_sub_assign) return "-=";
   if (sf->spec_mul_assign) return "*=";
   if (sf->spec_div_assign) return "/=";
   if (sf->spec_assign) return "=";
   if (sf->spec_shl) return "<<";
   return "";
}

/* operator binarniho vyrazu (a + b => "+") */
string cpp_kind_op (CmmKind k)
{
   switch (k)
   {
      case addExpr: return "+";
      case subExpr: return "-";
      case mulExpr: return "*";
      case divExpr: return "/";
      case modExpr: return "%";
      case eqExpr:  return "==";
      case neExpr:  return "!=";
      case ltExpr:  return "<";
      case gtExpr:  return ">";
      case leExpr:  return "<=";
      case geExpr:  return ">=";
      case addAssignExpr: return "+=";
      case subAssignExpr: return "-=";
      case mulAssignExpr: return "*=";
      case divAssignExpr: return "/=";
      case assignExpr: return "=";
      case shlExpr: return "<<";   // QStringList << "a" << "b", QTextStream << x
      default: return "";
   }
}

int cpp_score (CppType & p, CppArg & a, bool convert);
CmmSimpleDecl * cpp_conversion (CmmClass * to, CppArg & a);

CppArg cpp_arg_compute (CmmExpr * e);

/* mezipamet cpp_arg behem jednoho vyhodnoceni (vnorene volani): retez a + ":" + b + ...
   by jinak pocital typy podvyrazu znovu pro kazdeho kandidata operatoru (exponencialne) */
static int cpp_arg_depth = 0;
static Sequence <CmmExpr *> cpp_arg_keys;
static Sequence <CppArg *> cpp_arg_values;

/* argument podle typu (vysledek volani: vybrana funkce) */
CppArg cpp_arg (CmmExpr * e)
{
   for (int i = 0; i < cpp_arg_keys.size (); i++)
      if (cpp_arg_keys [i] == e)
         return * cpp_arg_values [i];
   cpp_arg_depth ++;
   CppArg a = cpp_arg_compute (e);
   cpp_arg_depth --;
   CppArg * saved = new CppArg;
   * saved = a;
   cpp_arg_keys.add (e);
   cpp_arg_values.add (saved);
   if (cpp_arg_depth == 0)
   {
      for (int i = 0; i < cpp_arg_values.size (); i++)
         delete cpp_arg_values [i];
      cpp_arg_keys.clear ();
      cpp_arg_values.clear ();
   }
   return a;
}

CppArg cpp_arg_compute (CmmExpr * e)
{
   CppArg a;
   e = strip_parens (e);
   if (e == nullptr) return a;
   string id = get_simple_name (e);
   switch (e->kind)
   {
      case intValue:
         a.kind = A_INT; a.base = "int";
         a.zero = e->toIntValue ()->value == "0";
         return a;
      case charValue:   a.kind = A_INT; a.base = "char"; return a;
      case realValue:   a.kind = A_REAL; return a;
      case stringValue: a.kind = A_STR; return a;
      default: break;
   }
   if (id == "nullptr" || id == "NULL") { a.kind = A_NULL; return a; }
   if (id == "true" || id == "false") { a.kind = A_BOOL; return a; }
   if (cpp_enum_item (e) != nullptr) { a.kind = A_INT; a.base = "int"; return a; }

   CppType t;
   bool known = false;
   if (CmmBinaryExpr * b = e->toBinaryExpr ())
      if (cpp_kind_op (e->kind) != "" && e->kind != assignExpr)
      {
         bool member = false;
         CmmSimpleDecl * f = cpp_resolve_op_common (b, member);
         if (f != nullptr) { t = cpp_result_type (f); known = true; }
      }
   if (known) { }
   else if (CmmCallExpr * call = e->toCallExpr ())
   {
      CmmClass * cc = cpp_ctor_class (call->left);
      if (cc != nullptr) { t.kind = T_CLASS; t.cls = cc; t.base = cc->item_name; known = true; }
      else
      {
         CmmSimpleDecl * f = cpp_resolve_common (call);
         if (f != nullptr) { t = cpp_result_type (f); known = true; }
      }
   }
   else if (CmmNewExpr * n = e->toNewExpr ())
   {
      if (n->type1 != nullptr && n->type1->type_spec != nullptr)
         if (CmmName * nm = n->type1->type_spec->toName ())
            if (CmmClass * cls = complete_class (convClass (nm->item_decl)))
            { t.kind = T_CLASS; t.cls = cls; t.ptr = 1; known = true; }
   }
   if (! known)
   {
      cpp_from_type (e->item_type, t);
      a.lvalue = e->kind == simpleName || e->kind == derefExpr || e->toAccessExpr () != nullptr ||
                 e->kind == indexExpr;
   }
   if (t.kind == T_CLASS && t.ptr == 0) { a.kind = A_OBJ; a.cls = t.cls; return a; }
   if (t.kind == T_CLASS && t.ptr == 1) { a.kind = A_PTR; a.cls = t.cls; return a; }
   if (t.kind == T_CHAR && t.ptr == 1) { a.kind = A_STR; return a; }
   if (t.ptr > 0) { a.kind = A_PTR; return a; }
   if (t.kind == T_INT || t.kind == T_CHAR) { a.kind = A_INT; a.base = t.base; return a; }
   if (t.kind == T_BOOL) { a.kind = A_BOOL; return a; }
   if (t.kind == T_REAL) { a.kind = A_REAL; return a; }
   return a;
}

/* shoda parametru a argumentu: 0 = nelze, vic = lepsi */
int cpp_score (CppType & p, CppArg & a, bool convert)
{
   if (p.kind == T_CLASS && p.ptr == 0)
   {
      if (a.kind == A_OBJ && a.cls != nullptr)
      {
         if (complete_class (a.cls) == complete_class (p.cls)) return 10;
         if (cpp_base_offset (a.cls, p.cls) >= 0) return 8;
      }
      if (a.kind == A_OTHER) return 1;
      if (convert && ! (p.ref && ! p.is_const) && cpp_conversion (p.cls, a) != nullptr) return 3;
      return 0;
   }
   if (p.ptr > 0 || p.ref)
   {
      if (p.ref && p.ptr == 0)
      {
         // int & (argc): l-hodnota stejneho druhu
         if ((p.kind == T_INT || p.kind == T_CHAR) && a.kind == A_INT && (a.lvalue || p.is_const))
            return a.base == p.base ? 10 : 6;
         if (p.kind == T_BOOL && a.kind == A_BOOL) return 10;
         if (p.kind == T_REAL && a.kind == A_REAL) return 10;
         return a.kind == A_OTHER ? 1 : 0;
      }
      if (p.kind == T_CLASS && p.ptr == 1)
      {
         if (a.kind == A_PTR && a.cls != nullptr)
         {
            if (complete_class (a.cls) == complete_class (p.cls)) return 10;
            if (cpp_base_offset (a.cls, p.cls) >= 0) return 8;
            return 0;
         }
         if (a.kind == A_NULL) return 7;
         if (a.kind == A_INT && a.zero) return 6;
         return a.kind == A_OTHER ? 1 : 0;
      }
      if (p.kind == T_CHAR && p.ptr == 1)
      {
         if (a.kind == A_STR) return 10;
         if (a.kind == A_NULL || (a.kind == A_INT && a.zero)) return 7;
         return a.kind == A_OTHER ? 1 : 0;
      }
      if (a.kind == A_PTR || a.kind == A_STR) return p.kind == T_VOID ? 6 : 4;
      if (a.kind == A_NULL || (a.kind == A_INT && a.zero)) return 6;
      return a.kind == A_OTHER ? 1 : 0;
   }
   switch (p.kind)
   {
      case T_INT:
      case T_CHAR:
         if (a.kind == A_INT) return a.base == p.base ? 10 : 8;
         if (a.kind == A_BOOL) return 7;
         if (a.kind == A_REAL) return 4;
         return a.kind == A_OTHER ? 2 : 0;
      case T_BOOL:
         if (a.kind == A_BOOL) return 10;
         if (a.kind == A_INT) return 7;
         if (a.kind == A_PTR) return 3;
         return a.kind == A_OTHER ? 2 : 0;
      case T_REAL:
         if (a.kind == A_REAL) return 10;
         if (a.kind == A_INT) return 6;
         return a.kind == A_OTHER ? 2 : 0;
      default:
         return 1;
   }
}

/* konstruktor tridy "to" s jednim (povinnym) parametrem pro argument a (implicitni konverze) */
CmmSimpleDecl * cpp_conversion (CmmClass * to, CppArg & a)
{
   to = complete_class (to);
   if (to == nullptr || to->members == nullptr) return nullptr;
   CmmSimpleDecl * best = nullptr;
   int best_score = 0;
   for (CmmItem * item = to->members->first; item != nullptr; item = item->next)
   {
      CmmSimpleDecl * f = item->toSimpleDecl ();
      if (f == nullptr || ! is_ctor_decl (f) || cpp_symbol (f) == "") continue;
      Sequence <CmmSimpleDecl *> params;
      cpp_params (f, params);
      if (params.size () == 0) continue;
      bool ok = true;
      for (int i = 1; i < params.size (); i++)
         if (params [i]->init == nullptr) ok = false;
      if (! ok) continue;
      CppType p = cpp_param_type (params [0]);
      if (p.kind == T_CLASS && complete_class (p.cls) == to) continue;   // kopirovaci konstruktor
      int s = cpp_score (p, a, false);
      if (s >= 8 && s > best_score) { best = f; best_score = s; }
   }
   return best;
}

/* kandidati: funkce se jmenem ve tride, jinak v bazich (skryvani jmen jako C++) */
void cpp_candidates (CmmClass * cls, string name, bool ctors, Sequence <CmmSimpleDecl *> & out)
{
   cls = complete_class (cls);
   if (cls == nullptr || cls->members == nullptr) return;
   bool found = false;
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
   {
      CmmSimpleDecl * f = item->toSimpleDecl ();
      if (f == nullptr || cpp_symbol (f) == "") continue;
      if (ctors ? is_ctor_decl (f) : (! is_ctor_decl (f) && ! is_dtor_decl (f) && f->item_name == name))
      {
         out.add (f);
         found = true;
      }
   }
   if (found || ctors || cls->base_list == nullptr) return;
   for (CmmBaseItem * b = cls->base_list->first; b != nullptr; b = b->next)
      cpp_candidates (convClass (b->from_cls->item_decl), name, false, out);
}

void cpp_args (CmmItemSect * list, Sequence <CmmExpr *> & result)
{
   if (list != nullptr)
      for (CmmItem * item = list->first; item != nullptr; item = item->next)
         if (CmmExpr * e = item->toExpr ())
            result.add (e);
}

/* operatory op ve tride, jinak v bazich */
void cpp_op_candidates (CmmClass * cls, string op, Sequence <CmmSimpleDecl *> & out)
{
   cls = complete_class (cls);
   if (cls == nullptr || cls->members == nullptr) return;
   bool found = false;
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * f = item->toSimpleDecl ())
         if (cpp_symbol (f) != "" && cpp_decl_op (f) == op)
         {
            out.add (f);
            found = true;
         }
   if (found || cls->base_list == nullptr) return;
   for (CmmBaseItem * b = cls->base_list->first; b != nullptr; b = b->next)
      cpp_op_candidates (convClass (b->from_cls->item_decl), op, out);
}

CmmSimpleDecl * cpp_select_score (Sequence <CmmSimpleDecl *> & cands, Sequence <CmmExpr *> & args,
                                         int & result_score);

/* nejlepsi kandidat pro argumenty (nullptr = zadny) */
CmmSimpleDecl * cpp_select (Sequence <CmmSimpleDecl *> & cands, Sequence <CmmExpr *> & args)
{
   int score = 0;
   return cpp_select_score (cands, args, score);
}

CmmSimpleDecl * cpp_select_score (Sequence <CmmSimpleDecl *> & cands, Sequence <CmmExpr *> & args,
                                         int & result_score)
{
   CmmSimpleDecl * best = nullptr;
   int best_score = -1;
   int best_params = 0;
   for (int k = 0; k < cands.size (); k++)
   {
      CmmSimpleDecl * f = cands [k];
      Sequence <CmmSimpleDecl *> params;
      cpp_params (f, params);
      bool dots = cpp_varargs (f);
      if (args.size () > params.size () && ! dots) continue;
      bool ok = true;
      for (int i = args.size (); i < params.size (); i++)
         if (params [i]->init == nullptr) ok = false;   // chybi povinny argument
      if (! ok) continue;
      int score = 0;
      for (int i = 0; i < args.size () && i < params.size () && ok; i++)
      {
         CppType p = cpp_param_type (params [i]);
         CppArg a = cpp_arg (args [i]);
         int s = cpp_score (p, a, true);
         if (s == 0) ok = false;
         score += s;
      }
      if (! ok) continue;
      if (score > best_score || (score == best_score && params.size () < best_params))
      {
         best = f;
         best_score = score;
         best_params = params.size ();
      }
   }
   result_score = best_score;
   return best;
}

/* ======================================================================

   Rozliseni volani

   ====================================================================== */

/* volani funkce C++: metoda (obj, is_ptr), staticka metoda nebo funkce;
   vraci vybranou deklaraci (nullptr = neni C++) */
static CmmSimpleDecl * cpp_resolve_compute (CmmCallExpr * call)
{
   CmmExpr * left = call->left;
   Sequence <CmmExpr *> args;
   cpp_args (call->param_list, args);
   Sequence <CmmSimpleDecl *> cands;
   if (CmmAccessExpr * access = left->toAccessExpr ())
   {
      CmmDecl * rd = access->field_name->item_decl;
      if (rd != nullptr && cpp_symbol (rd) == "" && ! is_cpp_class (member_class (rd)))
         return nullptr;   // metoda tridy C-- (i ve tride odvozene od C++)
      CmmClass * cls = cpp_lookup_class (cpp_object_class_common (access->left, access->kind == ptrFieldExpr));
      if (cls == nullptr)
      {
         CmmDecl * decl = access->field_name->item_decl;
         if (cpp_symbol (decl) == "") return nullptr;
         cls = member_class (decl);
      }
      string fname = get_simple_name (access->field_name);
      if (CmmCompoundName * qn = access->field_name->toCompoundName ())
      {
         // p->Base::f () - kandidati ve tride Base (comp.cc: cn->left->item_decl)
         CmmClass * qcls = complete_class (convClass (qn->left->item_decl));
         if (qcls != nullptr) cls = qcls;
         fname = get_simple_name (qn->right);
      }
      if (! is_cpp_class (cls)) return nullptr;
      cpp_candidates (cls, fname, false, cands);
   }
   else if (CmmCompoundName * cn = left->toCompoundName ())
   {
      CmmClass * cls = complete_class (convClass (cn->left->item_decl));
      if (is_cpp_class (cls))
         cpp_candidates (cls, get_simple_name (cn->right), false, cands);
      else if (cpp_symbol (cn->right->item_decl) != "" || cpp_symbol (cn->item_decl) != "")
      {
         CmmDecl * d = cn->item_decl != nullptr ? cn->item_decl : cn->right->item_decl;
         cands.add (convSimpleDecl (d));   // funkce v prostoru jmen (Qt::...)
      }
      else
         return nullptr;
   }
   else if (cpp_symbol (left->item_decl) != "")
   {
      CmmClass * mcls = member_class (left->item_decl);
      if (mcls != nullptr && cpp_current_class != nullptr && cpp_base_class_common (cpp_current_class) != nullptr)
         cpp_candidates (cpp_base_class_common (cpp_current_class), get_simple_name (left), false, cands);   // f () v metode tridy odvozene od C++: vsechna pretizeni
      else
         cands.add (convSimpleDecl (left->item_decl));
   }
   else
      return nullptr;
   return cpp_select (cands, args);
}

/* operator s objektem tridy C++: metoda leve strany (a.operator+= (b)) nebo funkce
   (operator+ (a, b)) - lepsi shoda argumentu; member = metoda */
static CmmSimpleDecl * cpp_resolve_op_compute (CmmBinaryExpr * b, bool & member)
{
   member = false;
   string op = cpp_kind_op (b->kind);
   if (op == "" || cpp_classes.size () == 0) return nullptr;
   CppArg la = cpp_arg (b->left);
   CppArg ra = cpp_arg (b->right);
   bool lobj = la.kind == A_OBJ && is_cpp_class (la.cls);
   bool robj = ra.kind == A_OBJ && is_cpp_class (ra.cls);
   if (! lobj && ! robj) return nullptr;

   CmmSimpleDecl * fm = nullptr;
   int sm = -1;
   if (lobj)
   {
      Sequence <CmmSimpleDecl *> cands;
      cpp_op_candidates (la.cls, op, cands);
      Sequence <CmmExpr *> args;
      args.add (b->right);
      fm = cpp_select_score (cands, args, sm);
   }
   CmmSimpleDecl * fg = nullptr;
   int sg = -1;
   {
      Sequence <CmmSimpleDecl *> cands;
      for (int i = 0; i < cpp_operators.size (); i++)
         if (cpp_decl_op (cpp_operators [i]) == op)
            cands.add (cpp_operators [i]);
      Sequence <CmmExpr *> args;
      args.add (b->left);
      args.add (b->right);
      fg = cpp_select_score (cands, args, sg);
   }
   if (fm != nullptr && (fg == nullptr || 2 * sm >= sg))   // metoda: skore jednoho argumentu
   {
      member = true;
      return fm;
   }
   return fg;
}

/* vyber funkce C++ pro volani / operator: spocita se jednou a ulozi do uzlu (cpp_state,
   cpp_func, cpp_member) - prvni faze (comp.cc - resolve_cpp) ve spravnem kontextu tridy
   (cpp_current_class), generatory vysledek jen ctou */
CmmSimpleDecl * cpp_resolve_common (CmmCallExpr * call)
{
   if (call->cpp_state == 0)
   {
      CmmSimpleDecl * f = cpp_resolve_compute (call);
      call->cpp_func = f;
      call->cpp_member = false;
      call->cpp_state = f != nullptr ? 2 : 1;
   }
   return call->cpp_func;
}

CmmSimpleDecl * cpp_resolve_op_common (CmmBinaryExpr * b, bool & member)
{
   member = false;
   if (cpp_classes.size () == 0) return nullptr;   // tridy C++ jeste nesebrane - neukladat
   if (b->cpp_state == 0)
   {
      bool m = false;
      CmmSimpleDecl * f = cpp_resolve_op_compute (b, m);
      b->cpp_func = f;
      b->cpp_member = m;
      b->cpp_state = f != nullptr ? 2 : 1;
   }
   member = b->cpp_member;
   return b->cpp_func;
}


/* trida objektu (obj je objekt, nebo ukazatel pri ptr) */
CmmClass * cpp_object_class_common (CmmExpr * obj, bool ptr)
{
   CppArg a = cpp_arg (obj);
   if (ptr && a.kind == A_PTR) return complete_class (a.cls);
   if (! ptr && a.kind == A_OBJ) return complete_class (a.cls);
   return nullptr;
}



/* destruktor (symbol) tridy nebo nullptr */
CmmSimpleDecl * cpp_dtor (CmmClass * cls)
{
   cls = complete_class (cls);
   if (cls == nullptr || cls->members == nullptr) return nullptr;
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * f = item->toSimpleDecl ())
         if (is_dtor_decl (f) && cpp_symbol (f) != "")
            return f;
   return nullptr;
}

/* ======================================================================

   Trida C-- odvozena od tridy C++ (class B : public QPushButton)

   objekt: na zacatku objekt baze C++ (cm_base, vptr Qt), za nim polozky C--;
   konstruktor zavola konstruktor baze C++ a nastavi vptr na vlastni kopii
   skupiny tabulek baze (atributy vtable, vtable_bytes z pluginu gcc), v ktere
   jsou prepsane virtualni metody (stejne jmeno a pocet parametru jako metoda
   baze s vindex) nahrazeny metodami C-- (this je na posunu 0 - stejne ABI)
   a destruktory D1 / D0 (dtor_vindex) destruktorem C-- => Qt (rodic mazajici
   potomky, delete pres ukazatel na bazi) zavola i destruktor C--

   ====================================================================== */

/* prima baze tridy C-- je trida C++ (jen jedna uroven odvozeni) */
CmmClass * cpp_base_class_common (CmmClass * cls)
{
   cls = complete_class (cls);
   if (cls == nullptr || is_cpp_class (cls)) return nullptr;
   CmmClass * base = complete_class (base_class (cls));
   return is_cpp_class (base) ? base : nullptr;
}

/* trida C++ pro hledani metod: trida sama nebo baze C++ tridy C-- */
CmmClass * cpp_lookup_class (CmmClass * cls)
{
   if (is_cpp_class (cls)) return cls;
   return cpp_base_class_common (cls);
}

string cpp_class_attr (CmmClass * cls, string name)
{
   for (CmmClass * c = complete_class (cls); c != nullptr; c = complete_class (base_class (c)))
   {
      string v = attr_value (c->attr, name);
      if (v != "") return v;
      if (! is_cpp_class (c)) continue;
   }
   return "";
}

/* metoda baze C++ s vindex, kterou metoda m tridy C-- prepisuje */
CmmSimpleDecl * cpp_overridden (CmmClass * base, CmmSimpleDecl * m)
{
   Sequence <CmmSimpleDecl *> mp;
   cpp_params (m, mp);
   for (CmmClass * c = complete_class (base); c != nullptr; c = complete_class (base_class (c)))
   {
      if (c->members == nullptr) break;
      for (CmmItem * item = c->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * f = item->toSimpleDecl ())
            if (f->item_name == m->item_name && cpp_vindex (f) >= 0)
            {
               Sequence <CmmSimpleDecl *> fp;
               cpp_params (f, fp);
               if (fp.size () == mp.size ()) return f;
            }
   }
   return nullptr;
}



/* tridy, vycty a operatory z bloku extern "C++" (hlavicka z pluginu gcc) pro generatory
   instrukci; blok se z programu odebere (deklarace trid C++ se neprekladaji) */
void cpp_collect_common (CmmItemSect * list)
{
   CmmItem * item = list->first;
   while (item != nullptr)
   {
      CmmItem * next = item->next;
      if (CmmExtern * ext = item->toExtern ())
      {
         if ((ext->language == "C++" || ext->language == "\"C++\"") && ext->members != nullptr)
         {
            cpp_collect_items_common (ext->members);
            item->remove ();
         }
      }
      else if (CmmNamespace * ns = item->toNamespace ())
      {
         if (ns->members != nullptr)
            cpp_collect_common (ns->members);
      }
      item = next;
   }
}

/* prvni faze (comp.cc - resolve_cpp): tridy C++ bez odebrani bloku extern "C++"
   (generatory ho odeberou pozdeji - cpp_collect_common; pridani je opakovatelne) */
void cpp_scan_common (CmmItemSect * list)
{
   for (CmmItem * item = list->first; item != nullptr; item = item->next)
      if (CmmExtern * ext = item->toExtern ())
      {
         if ((ext->language == "C++" || ext->language == "\"C++\"") && ext->members != nullptr)
            cpp_collect_items_common (ext->members);
      }
      else if (CmmNamespace * ns = item->toNamespace ())
      {
         if (ns->members != nullptr) cpp_scan_common (ns->members);
      }
}

void cpp_collect_items_common (CmmItemSect * list)
{
   for (CmmItem * item = list->first; item != nullptr; item = item->next)
   {
      if (CmmClass * cls = item->toClass ())
      {
         if (cls->members != nullptr && find_attr (cls->attr, "size") != nullptr && ! cpp_classes.contains (cls))
         {
            cpp_classes.add (cls);
            for (CmmItem * m = cls->members->first; m != nullptr; m = m->next)
               if (CmmEnum * en = m->toEnum ())
                  cpp_enums.store (en, true);
         }
      }
      else if (CmmEnum * en = item->toEnum ())
         cpp_enums.store (en, true);
      else if (CmmNamespace * ns = item->toNamespace ())
      {
         if (ns->members != nullptr)
            cpp_collect_items_common (ns->members);
      }
      else if (CmmSimpleDecl * f = item->toSimpleDecl ())
      {
         if (cpp_symbol (f) != "" && cpp_decl_op (f) != "" && ! cpp_operators.contains (f))
            cpp_operators.add (f);
      }
   }
}

/* ======================================================================

   Plan volani (generator instrukci, instr-asm-cpp.inc)

   ====================================================================== */

long cpp_class_bytes (CmmClass * cls)
{
   string v = attr_value (complete_class (cls)->attr, "size");
   long n = 0;
   bool ok = false;
   StrToLong (v, n, ok);
   return (n + 7) / 8 * 8;
}

static bool cpp_static_method (CmmSimpleDecl * f)
{
   if (f->type_spec != nullptr)
      if (CmmDeclSpec * spec = f->type_spec->toDeclSpec ())
         return spec->a_static;
   return false;
}

static CppNode * cpp_node_value (CmmExpr * e, CppType & p)
{
   CppNode * n = new CppNode;
   n->kind = CN_VALUE;
   n->expr = e;
   n->ptype = p;
   return n;
}

static CppNode * cpp_node_addr (CmmExpr * e, long offset)
{
   CppNode * n = new CppNode;
   n->kind = CN_ADDR;
   n->expr = e;
   n->offset = offset;
   return n;
}

/* druh vysledku funkce */
static void cpp_set_result (CppNode * n, CppType rt)
{
   n->rtype = rt;
   if (rt.kind == T_VOID && rt.ptr == 0 && ! rt.ref) n->res = CR_VOID;
   else if (rt.ref) { n->res = CR_REF; n->cls = rt.cls; }
   else if (cpp_is_object (rt)) { n->res = cpp_nontrivial (rt.cls) ? CR_SRET : CR_TRIVIAL; n->cls = complete_class (rt.cls); }
   else if (rt.kind == T_REAL && rt.ptr == 0) n->res = CR_REAL;
   else n->res = CR_INT;
}

/* argumenty volani funkce f (vychozi hodnoty, ... za pevnymi parametry) */
static void cpp_plan_args (CmmSimpleDecl * f, Sequence <CmmExpr *> & args, CppNode * n)
{
   Sequence <CmmSimpleDecl *> params;
   cpp_params (f, params);
   for (int i = 0; i < params.size () || i < args.size (); i++)
   {
      if (i >= params.size ())
      {
         CppType none;
         n->args.add (cpp_node_value (args [i], none));   // ... (printf)
         n->varargs = true;
         continue;
      }
      CppType p = cpp_param_type (params [i]);
      if (i < args.size ())
      {
         n->args.add (cpp_plan_arg (p, args [i]));
         continue;
      }
      /* vychozi hodnota parametru */
      CmmSimpleDecl * param = params [i];
      CmmInitItem * init = param->init != nullptr ? param->init->value : nullptr;
      CmmInitSimple * simple = init != nullptr ? init->toInitSimple () : nullptr;
      if (simple != nullptr)
         n->args.add (cpp_plan_arg (p, simple->inner_expr));
      else if (cpp_is_object (p) && cpp_nontrivial (p.cls))
      {
         Sequence <CmmExpr *> none;
         n->args.add (cpp_plan_ctor (complete_class (p.cls), none));   // T () - vychozi konstruktor
      }
      else
      {
         CppNode * z = new CppNode;
         z->kind = CN_ZERO;
         z->ptype = p;
         if (cpp_is_object (p)) { z->cls = complete_class (p.cls); z->by_value = ! p.ref; }
         n->args.add (z);
      }
   }
}

/* volani vybrane funkce: obj - objekt metody (ptr: ukazatel) */
static CppNode * cpp_plan_emit (CmmSimpleDecl * f, CmmExpr * obj, bool ptr, Sequence <CmmExpr *> & args, bool dispatch)
{
   CppNode * n = new CppNode;
   n->kind = CN_CALL;
   n->func = f;
   n->symbol = cpp_symbol (f);
   cpp_set_result (n, cpp_result_type (f));
   CmmClass * cls = member_class (f);
   if (cls != nullptr && ! cpp_static_method (f) && obj != nullptr)
   {
      CmmClass * ocls = cpp_lookup_class (cpp_object_class_common (obj, ptr));
      long off = ocls != nullptr ? cpp_base_offset (ocls, cls) : 0;
      if (off < 0) off = 0;
      if (ptr)
      {
         CppType pt;
         pt.kind = T_CLASS; pt.cls = cls; pt.ptr = 1;
         n->self = cpp_node_value (obj, pt);
         n->self->offset = off;
      }
      else
      {
         n->self = cpp_plan_addr (obj);
         n->self->offset = n->self->offset + off;
      }
      if (dispatch) n->vindex = cpp_vindex (f);
   }
   cpp_plan_args (f, args, n);
   return n;
}

/* docasny objekt tridy cls konstruktorem s argumenty */
CppNode * cpp_plan_ctor (CmmClass * cls, Sequence <CmmExpr *> & args)
{
   Sequence <CmmSimpleDecl *> cands;
   cpp_candidates (cls, "", true, cands);
   CmmSimpleDecl * f = cpp_select (cands, args);
   if (f == nullptr)
      error ("No suitable constructor of C++ class " + cls->item_name + " for " + IntToStr (args.size ()) + " arguments");
   CppNode * n = new CppNode;
   n->kind = CN_CTOR;
   n->func = f;
   n->symbol = cpp_symbol (f);
   n->cls = complete_class (cls);
   cpp_plan_args (f, args, n);
   return n;
}

CppNode * cpp_plan_call (CmmCallExpr * call, bool addr)
{
   Sequence <CmmExpr *> args;
   cpp_args (call->param_list, args);
   CmmClass * tcls = cpp_ctor_class (call->left);
   if (tcls != nullptr)
      return cpp_plan_ctor (tcls, args);   // T (...) - docasny objekt
   CmmSimpleDecl * f = cpp_resolve_common (call);
   if (f == nullptr) return nullptr;
   CmmAccessExpr * access = call->left->toAccessExpr ();
   CmmClass * cls = member_class (f);
   if (cls != nullptr && ! cpp_static_method (f) && access == nullptr)
   {
      if (cpp_current_class != nullptr && cpp_base_class_common (cpp_current_class) != nullptr)
      {
         CmmThisExpr * self = new CmmThisExpr;
         self->kind = thisExpr;
         CmmPointerDeclarator * pt = new CmmPointerDeclarator;
         pt->type_from = cpp_current_class;
         self->item_type = pt;
         return cpp_plan_emit (f, self, true, args, call->left->toCompoundName () == nullptr);
      }
      error ("Call of C++ method " + f->item_name + " without object");
      return nullptr;
   }
   bool dispatch = access != nullptr && access->field_name->toCompoundName () == nullptr;
   return cpp_plan_emit (f, access != nullptr ? access->left : nullptr, access != nullptr && access->kind == ptrFieldExpr,
                         args, dispatch);
}

CppNode * cpp_plan_op (CmmBinaryExpr * b, bool addr)
{
   bool member = false;
   CmmSimpleDecl * f = cpp_resolve_op_common (b, member);
   if (f == nullptr) return nullptr;
   Sequence <CmmExpr *> args;
   if (member)
   {
      args.add (b->right);
      return cpp_plan_emit (f, b->left, false, args, false);
   }
   args.add (b->left);
   args.add (b->right);
   return cpp_plan_emit (f, nullptr, false, args, false);
}

/* adresa objektu (promenna, *p, vysledek volani nebo operatoru, reference) */
CppNode * cpp_plan_addr (CmmExpr * e)
{
   e = strip_parens (e);
   if (CmmCallExpr * call = e->toCallExpr ())
      if (CppNode * n = cpp_plan_call (call, true))
         return n;
   if (CmmBinaryExpr * b = e->toBinaryExpr ())
      if (cpp_kind_op (e->kind) != "" && e->kind != assignExpr)
         if (CppNode * n = cpp_plan_op (b, true))
            return n;
   if (CmmDerefExpr * d = e->toDerefExpr ())
   {
      CppType pt;
      pt.ptr = 1;
      return cpp_node_value (d->param, pt);   // *p - hodnota ukazatele
   }
   return cpp_node_addr (e, 0);   // lvalue (i reference - generator vezme adresu z reference)
}

/* argument pro parametr p */
CppNode * cpp_plan_arg (CppType & p, CmmExpr * e)
{
   CppArg a = cpp_arg (e);
   if (cpp_is_object (p))
   {
      bool by_addr = p.ref || cpp_nontrivial (p.cls);
      CppNode * n = nullptr;
      if (a.kind == A_OBJ && a.cls != nullptr && cpp_base_offset (a.cls, p.cls) >= 0)
      {
         n = cpp_plan_addr (e);
         n->offset = n->offset + cpp_base_offset (a.cls, p.cls);
      }
      else
      {
         CmmSimpleDecl * conv = cpp_conversion (p.cls, a);
         if (conv != nullptr)
         {
            Sequence <CmmExpr *> one;
            one.add (e);
            n = new CppNode;
            n->kind = CN_CTOR;
            n->func = conv;
            n->symbol = cpp_symbol (conv);
            n->cls = complete_class (p.cls);
            cpp_plan_args (conv, one, n);
         }
         else
            n = cpp_plan_addr (e);
      }
      n->ptype = p;
      n->by_value = ! by_addr;   // trivialni objekt hodnotou: generator nacte z adresy do registru
      return n;
   }
   if (p.kind == T_CLASS && p.ptr == 1 && a.kind == A_PTR && a.cls != nullptr && is_cpp_class (p.cls))
   {
      long off = cpp_base_offset (a.cls, p.cls);
      CppNode * n = cpp_node_value (e, p);
      n->offset = off > 0 ? off : 0;
      return n;
   }
   if (p.ref && p.ptr == 0)
      return cpp_node_addr (e, 0);   // int & argc => & argc
   return cpp_node_value (e, p);
}

/* x = y pro objekt tridy C++ (nullptr - neni C++ prirazeni) */
CppNode * cpp_plan_assign (CmmBinaryExpr * b)
{
   CppArg a = cpp_arg (b->left);
   if (a.kind != A_OBJ || ! is_cpp_class (a.cls)) return nullptr;
   CmmClass * cls = complete_class (a.cls);
   CppType p;
   p.kind = T_CLASS; p.cls = cls; p.base = cls->item_name; p.ref = true; p.is_const = true;
   CppArg ra = cpp_arg (b->right);
   if (! (ra.kind == A_OBJ && ra.cls != nullptr && cpp_base_offset (ra.cls, cls) >= 0))
   {
      Sequence <CmmSimpleDecl *> cands;
      cpp_op_candidates (cls, "=", cands);
      Sequence <CmmExpr *> args;
      args.add (b->right);
      CmmSimpleDecl * f = cpp_select (cands, args);
      if (f != nullptr)
         return cpp_plan_emit (f, b->left, false, args, false);   // QString::operator= (const char *)
   }
   CppNode * n = new CppNode;
   n->kind = CN_CALL;
   n->self = cpp_plan_addr (b->left);
   n->args.add (cpp_plan_arg (p, b->right));
   n->res = CR_INT;
   if (! cpp_nontrivial (cls))
      n->symbol = "";            // trivialni: kopie bajtu (generator)
   else
   {
      n->symbol = attr_value (cls->attr, "assign");
      if (n->symbol == "") error ("C++ class " + cls->item_name + " has no assignment operator");
   }
   n->cls = cls;
   return n;
}

/* T x = value;  T x (args);  T x; - inicializace objektu (cil doda generator jako self) */
CppNode * cpp_plan_init (CmmClass * cls, CmmExpr * value, Sequence <CmmExpr *> & construction)
{
   cls = complete_class (cls);
   if (value == nullptr || construction.size () > 0)
      return cpp_plan_ctor (cls, construction);
   CmmCallExpr * call = strip_parens (value)->toCallExpr ();
   if (call != nullptr && cpp_ctor_class (call->left) == cls)
   {
      Sequence <CmmExpr *> args;
      cpp_args (call->param_list, args);
      return cpp_plan_ctor (cls, args);   // T x = T (a);
   }
   CppNode * v = cpp_plan_expr (value, true);
   if (v != nullptr && v->kind == CN_CALL && (v->res == CR_SRET || v->res == CR_TRIVIAL) && v->cls == cls)
      return v;                           // T x = f (); - vysledek primo do x
   CppArg a = cpp_arg (value);
   if (a.kind == A_OBJ && complete_class (a.cls) == cls)
   {
      // kopirovaci konstruktor (atribut copy), trivialni - kopie bajtu
      CppNode * n = new CppNode;
      n->kind = CN_CTOR;
      n->symbol = cpp_nontrivial (cls) ? attr_value (cls->attr, "copy") : "";
      n->cls = cls;
      CppType p;
      p.kind = T_CLASS; p.cls = cls; p.ref = true;
      n->args.add (cpp_plan_arg (p, value));
      return n;
   }
   Sequence <CmmExpr *> one;
   one.add (value);
   return cpp_plan_ctor (cls, one);       // T x = "text";
}

/* vyraz s tridou C++ (volani, operator, prirazeni objektu) => plan */
CppNode * cpp_plan_expr (CmmExpr * e, bool addr)
{
   if (e == nullptr || cpp_classes.size () == 0) return nullptr;
   CmmExpr * s = strip_parens (e);
   if (CmmCallExpr * call = s->toCallExpr ())
      if (cpp_ctor_class (call->left) != nullptr || cpp_resolve_common (call) != nullptr)
         return cpp_plan_call (call, addr);
   if (s->kind == assignExpr)
      return cpp_plan_assign (s->toBinaryExpr ());
   if (CmmBinaryExpr * b = s->toBinaryExpr ())
      if (cpp_kind_op (s->kind) != "")
         return cpp_plan_op (b, addr);
   return nullptr;
}

bool cpp_is_cpp_expr (CmmExpr * e)
{
   if (e == nullptr || cpp_classes.size () == 0) return false;
   CmmExpr * s = strip_parens (e);
   if (CmmCallExpr * call = s->toCallExpr ())
      return cpp_ctor_class (call->left) != nullptr || cpp_resolve_common (call) != nullptr;
   if (s->kind == assignExpr)
   {
      CppArg a = cpp_arg (s->toBinaryExpr ()->left);
      return a.kind == A_OBJ && is_cpp_class (a.cls);
   }
   if (CmmBinaryExpr * b = s->toBinaryExpr ())
      if (cpp_kind_op (s->kind) != "")
      {
         bool member = false;
         return cpp_resolve_op_common (b, member) != nullptr;
      }
   return false;
}

/* misto pro docasne objekty planu (konstruktor, vysledek objektem) */
long cpp_plan_temp_bytes (CppNode * n)
{
   if (n == nullptr) return 0;
   long total = 0;
   if (n->kind == CN_CTOR || (n->kind == CN_ZERO && n->cls != nullptr) ||
       (n->kind == CN_CALL && (n->res == CR_SRET || n->res == CR_TRIVIAL)))
      if (n->cls != nullptr) total = total + cpp_class_bytes (n->cls);
   total = total + cpp_plan_temp_bytes (n->self);
   for (int i = 0; i < n->args.size (); i++)
      total = total + cpp_plan_temp_bytes (n->args [i]);
   return total;
}


CLOSE_NAMESPACE
