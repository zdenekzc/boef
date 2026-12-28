/* comp-lower.cc - lowering passes: conditional lvalues, global initializers, conversions, operators, nested classes, conversion operators, copy constructors, streams (split from comp.cc, docs/refactoring.md R7) */

#include "comp.h"
#include "c2cpp.h"
#include "cmm-classes.h"   // pozdni pruchody: tridy, kody typu pro pretizeni
#include "cpp-common.h"    // resolve_cpp: vyber funkci trid C++ (Qt)
#include "sem-types.h"     // the check of types: SemType in place of the text codes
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
   /* hodnota znameho typu, ktera neni objektem: ukazatel, pole, cislo, znak, vycet (ne parametr
      sablony); c ? "a" : "b" podle obou vetvi (typ podminky urci az resolve_types) */
   static bool plain_value (CmmExpr * x)
   {
      if (x == nullptr) return false;
      if (x->kind == stringValue) return true;
      if (x->kind == subexprExpr && x->toSubexprExpr ()->param != nullptr && x->item_type == nullptr)
         return plain_value (x->toSubexprExpr ()->param);
      if (x->kind == condExpr && x->toAssignmentExpr () != nullptr)
         return plain_value (x->toAssignmentExpr ()->middle) && plain_value (x->toAssignmentExpr ()->right);
      if (x->item_type == nullptr) return false;
      if (class_of_type (x->item_type) != nullptr) return false;   // objekt (i odvozena trida) - bez prevodu
      CmmType * xt = ov_strip (strip_type (x->item_type));
      if (xt == nullptr) return false;
      return xt->toPointerDeclarator () != nullptr || xt->toArrayDeclarator () != nullptr ||
             xt->toSimpleType () != nullptr || xt->toEnum () != nullptr;
   }

   CmmClass * target (CmmType * pt, CmmExpr * x)
   {
      if (pt == nullptr || x == nullptr || is_pointer_type (pt)) return nullptr;
      CmmClass * cls = class_of_type (pt);
      if (cls == nullptr || is_cpp_class (cls)) return nullptr;
      if (! plain_value (x)) return nullptr;
      // jen kdyz hodnota k parametru pasuje (f (1, 2) pro f (int, string) - chyba
      // check_types jako g++, ne string (const char *) z int)
      return converting_ctor_for (cls, x) != nullptr ? cls : nullptr;
   }

   /* argument funkce C-- s parametrem importovane tridy C++ (const QString & s): hodnota, pro
      kterou ma trida prevodni konstruktor ("text" => QString ("text"), cpp_conversion) */
   CmmClass * cpp_target (CmmType * pt, CmmExpr * x)
   {
      if (pt == nullptr || x == nullptr || is_pointer_type (pt)) return nullptr;
      CmmClass * cls = complete_class (class_of_type (pt));
      if (cls == nullptr || ! is_cpp_class (cls)) return nullptr;
      if (x->kind != stringValue && (x->item_type == nullptr || class_of_type (x->item_type) != nullptr)) return nullptr;
      CppArg a = cpp_arg (x);
      if (cpp_conversion (cls, a) == nullptr) return nullptr;
      return cls;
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
      if (cls == nullptr || list == nullptr || is_cpp_class (cls)) return;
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
      if (cls == nullptr || is_cpp_class (cls)) return;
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
            if (cpp_is_function (tc)) return;   // class of a library header: constructor selected by cpp_resolve
            ctor_list (complete_class (tc), call->param_list);
            return;
         }
      CmmSimpleDecl * f = called_decl (call);   // po resolve_overloads uz vybrana varianta
      if (f == nullptr || call->param_list == nullptr) return;
      // function of a library header: overload and conversions of the arguments by cpp_resolve
      // (a parameter Qt::Alignment is not a class of C-- with a converting constructor)
      if (cmm_lib_dirs.size () > 0 && cmm_lib_file (f->src_file)) return;
      // a method of a class of the library defined in the compiled source (the name is bound to
      // one definition - correctContext (item.context, a, w) to correctContext (const
      // QShortcutEntry &)): the same
      if (cmm_lib_main != "" && ((f->outer_class != nullptr && is_cpp_class (f->outer_class)) ||
                                 (member_class (f) != nullptr && is_cpp_class (member_class (f)))))
         return;
      CmmItemSect * params = params_of (f);
      CmmItem * p = params != nullptr ? params->first : nullptr;
      for (CmmItem * a = call->param_list->first; a != nullptr && p != nullptr; a = a->next, p = p->next)
      {
         CmmSimpleDecl * pd = p->toSimpleDecl ();
         CmmExpr * x = a->toExpr ();
         if (pd == nullptr || x == nullptr) continue;
         CmmClass * cls = target (pd->item_type, x);
         if (cls == nullptr && ! cpp_is_function (f)) cls = cpp_target (pd->item_type, x);   // funkce C--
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
         if (n->init_list != nullptr)
            ctor_list (new_class (n), n->init_list);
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

/* prevodni konstruktory v parseru (bod 7.5 planu): argument, T x (a), new T (a), : x (a), return
   hned pri cteni (po vyberu varianty); pruchod conversions zrusen */
void parser_conversion_call (CmmCallExpr * call)
{
   CmmSimpleDecl * f = called_decl (call);
   if (f != nullptr && f->template_decl != nullptr) return;   // vzor funkcni sablony - az instance
   Conversions c;
   c.call_args (call);
}

void parser_conversion_decl (CmmSimpleDecl * d)
{
   Conversions c;
   c.ctor_decl (d);
}

void parser_conversion_node (CmmBasic * b, CmmSimpleDecl * func)
{
   Conversions c;
   c.func = func;
   if (CmmNewExpr * n = b->toNewExpr ())
      if (n->init_list != nullptr)
         c.ctor_list (new_class (n), n->init_list);
   if (CmmMemberInitializer * m = b->toMemberInitializer ())
      if (func != nullptr && m->simp_name != nullptr && m->params != nullptr)
      {
         CmmClass * owner = member_class (func);
         CmmClass * base = owner != nullptr ? base_class (owner) : nullptr;
         if (base != nullptr && base->item_name == m->simp_name->id)
            c.ctor_list (base, m->params);
         else if (owner != nullptr)
            if (CmmSimpleDecl * f = field_by_name (owner, m->simp_name->id))
               if (! is_ref_decl (f) && ! decl_has_pointer (f))
               {
                  CmmClass * fc = class_of_type (f->item_type);
                  if (fc != nullptr) c.ctor_list (fc, m->params);
               }
      }
   if (CmmReturnStat * r = b->toReturnStat ())
      if (func != nullptr && r->return_expr != nullptr)
      {
         CmmType * rt = decl_result_type (func);
         if (rt != nullptr && rt->toReferenceDeclarator () == nullptr)
            if (CmmClass * cls = c.target (rt, r->return_expr))
            {
               CmmCallExpr * w = c.wrap (cls, r->return_expr);
               w->param_list->add (r->return_expr);
               r->return_expr = w;
            }
      }
}


/* ======================================================================

   Pretizene operatory trid C-- (operator+, operator==, operator+=, operator[],
   unarni -x, !x, ~x, ++x, x++ ...)

   Po precteni programu (semanticke pruchody, pred
   resolve_temps a resolve_overloads):
     1. deklarace operatoru (metody i funkce mimo tridy, i T::operator+ mimo tridu)
        dostanou jmeno funkce: operator+ => operator_add, unarni operator- =>
        operator_neg, x++ (operator++ (int)) => operator_postinc ...
     2. vyraz, jehoz operand je objekt tridy C-- (ne ukazatel, ne trida C++,
        std::string), se prepise na volani:
           a + b   =>  a.operator_add (b)      metoda leve strany
                   =>  operator_add (a, b)     funkce mimo tridu
           -a      =>  a.operator_neg ()   /   operator_neg (a)
           a [i]   =>  a.operator_index (i)
           a ++    =>  a.operator_postinc (0)
        metoda nebo funkce - lepsi shoda argumentu (ov_score); pretizene varianty
        (operator+ (const P &), operator+ (int)) pak vybere resolve_overloads.
   Dal uz jsou to obycejna volani - generatory operatory neznaji.
   operator= (T & operator= (const T &)) a konverze (operator int (), lower_conv_operators)
   se podporuji.  Deklarace && || , je chyba (zkracene vyhodnoceni), (), ->, ->*, new,
   delete zatim chyba (op_forbidden); operator<< s cout neni (lower_streams).
   Vyraz s objektem tridy C--, pro ktery operator neni, ohlasi check_operators.

   ====================================================================== */

static string op_special_suffix (CmmSpecialFuction * sf);

/* operator z deklarace (operator+), nullptr = neni operator */
static CmmSpecialFuction * op_decl_special (CmmSimpleDecl * f)
{
   CmmDeclarator * d = f->declarator;
   while (d != nullptr && d->toBasicDeclarator () == nullptr) d = d->inner_declarator;
   if (d == nullptr) return nullptr;
   CmmName * n = d->toBasicDeclarator ()->qual_name;
   if (n != nullptr && n->toCompoundName () != nullptr) n = n->toCompoundName ()->right;
   if (n == nullptr || n->kind != specialName) return nullptr;
   return n->toSpecialFuction ();
}

/* jmeno operatoru z deklarace (operator+ => "add"), "" = neni operator */
static string op_decl_suffix (CmmSimpleDecl * f)
{
   return op_special_suffix (op_decl_special (f));
}

/* operator, ktery trida C-- nesmi deklarovat: chybove hlaseni, "" = povoleny.
   && || , - pretizena verze by ztratila zkracene vyhodnoceni / poradi (zakaz 2026-12-04,
   docs/language-limits.md); ->* new delete - zatim nepodporovane */
static string op_forbidden (CmmSpecialFuction * sf)
{
   if (sf == nullptr) return "";
   string no_overload = " cannot be overloaded in C-- (it would lose short-circuit evaluation)";
   if (sf->spec_log_and) return "operator&&" + no_overload;
   if (sf->spec_log_or) return "operator||" + no_overload;
   if (sf->spec_comma) return "operator, cannot be overloaded in C--";
   string unsupported = " is not supported in C-- classes";
   if (sf->spec_member_deref) return "operator->*" + unsupported;
   if (sf->spec_new) return "operator new" + unsupported;
   if (sf->spec_delete) return "operator delete" + unsupported;
   return "";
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
   if (sf->spec_and_assign) return "and_assign";
   if (sf->spec_or_assign) return "or_assign";
   if (sf->spec_xor_assign) return "xor_assign";
   if (sf->spec_shl_assign) return "shl_assign";
   if (sf->spec_shr_assign) return "shr_assign";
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
   if (sf->spec_call) return "call";     // f (x) => f.operator_call (x)
   if (sf->spec_deref) return "arrow";   // p->k => p.operator_arrow ()->k
   return "";
}

/* jmeno funkce operatoru podle poctu operandu (u metody i objekt), "" = nepodporovany */
static string op_func_name (string suffix, int operands)
{
   if (suffix == "call") return operands >= 1 ? "operator_call" : "";    // libovolny pocet argumentu
   if (suffix == "arrow") return operands == 1 ? "operator_arrow" : "";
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
      case andAssignExpr: return "operator_and_assign";
      case orAssignExpr: return "operator_or_assign";
      case xorAssignExpr: return "operator_xor_assign";
      case shlAssignExpr: return "operator_shl_assign";
      case shrAssignExpr: return "operator_shr_assign";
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

/* objekt tridy C-- (ne ukazatel, trida C++, std::string) */
static CmmClass * op_class (CmmExpr * e)
{
   if (e == nullptr) return nullptr;
   CmmClass * cls = class_of_type (e->item_type);
   if (cls == nullptr && e->item_type == nullptr)
   {
      // (c ? string ("void") : f (x)) - typ podle vetvi (resolve_types bezi pozdeji)
      if (CmmSubexprExpr * se = e->toSubexprExpr ())
         return op_class (se->param);
      if (e->kind == condExpr && e->toAssignmentExpr () != nullptr)
      {
         CmmClass * m = op_class (e->toAssignmentExpr ()->middle);
         return m != nullptr ? m : op_class (e->toAssignmentExpr ()->right);
      }
   }
   if (cls == nullptr)
      if (CmmCallExpr * call = e->toCallExpr ())   // T (x) - docasny objekt (typ zatim neurceny)
         if (call->left != nullptr && call->left->item_decl != nullptr && call->left->item_decl->toClass () != nullptr)
            cls = call->left->item_decl->toClass ();
   if (cls == nullptr || is_cpp_class (cls)) return nullptr;
   return cls;
}

/* --lib-headers: a class of the source with a base class of a library (class QIdnWhitelist :
   public QStringList): the operators of the base are found by the generator */
static bool lib_base_class (CmmClass * cls, int depth)
{
   cls = complete_class (cls);
   if (cls == nullptr || depth > 20) return false;
   if (is_cpp_class (cls)) return true;
   if (cls->base_list != nullptr)
      for (CmmBaseItem * b = cls->base_list->first; b != nullptr; b = b->next)
         if (b->from_cls != nullptr && lib_base_class (convClass (b->from_cls->item_decl), depth + 1)) return true;
   return false;
}

#include "operator-lower.h"   // class OperatorLower

/* ---- methods of OperatorLower ---- */

             // metoda, jejiz telo se prochazi (operator+= (x) bez objektu)
OperatorLower::OperatorLower ()
: count (0), casts (0), cur_func (nullptr)
{ }

/* 1. operator+ => operator_add (deklarace i definice, jmeno i v deklaratoru) */
void OperatorLower::rename_decl (CmmSimpleDecl * d)
{
   if (done.contains (d)) return;
   done.store (d, true);
   string forbidden = op_forbidden (op_decl_special (d));
   if (forbidden != "")
   {
      error (forbidden, recallFileName (d->src_file), d->src_line, d->src_col);
      return;
   }
   string suffix = op_decl_suffix (d);
   if (suffix == "") return;
   bool member = member_class (d) != nullptr;
   string name = op_func_name (suffix, op_param_count (d) + (member ? 1 : 0));
   if (name == "") return;
   d->item_name = name;
   cm_decl_renames ++;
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

/* operator++ (int): nepojmenovany parametr dostane jmeno (basic pocita jen
   pojmenovane parametry, C pred C23 jmeno v definici vyzaduje) */
void OperatorLower::name_dummy (CmmSimpleDecl * d)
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
            cm_decl_renames ++;
            sn->item_decl = s;
         }
}

/* metoda nebo konstruktor s nepojmenovanym parametrem (Qt 2 QMetaObjectInit (void (*) ()),
   virtual Item newItem (Item)) - parametry dostanou jmena cm_p0, cm_p1 (c2c T_new
   a virtualni dispecer T_f_virtual je predavaji dal podle jmena) */
void OperatorLower::name_ctor_params (CmmSimpleDecl * d)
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
            cm_decl_renames ++;
            sn->item_decl = s;
         }
}

void OperatorLower::collect_class (CmmClass * cls)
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


/* metody operatoru tridy (i zdedene) s danym poctem parametru */
void OperatorLower::methods (CmmClass * cls, string name, int params, Sequence <CmmSimpleDecl *> & result)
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

/* 2. vyraz s operandem tridy C-- => volani; jinak beze zmeny */
/* int (x), double (i), uint (x) (typedef), E (3) (vycet) => (T) x; int () => (int) 0 */
CmmExpr * OperatorLower::functional_cast (CmmExpr * e)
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

/* f.name (args) pro metodu f tridy C-- (operator_call, operator_arrow) */
CmmCallExpr * OperatorLower::method_call (CmmExpr * obj, CmmSimpleDecl * f, CmmBasic * where)
{
   CmmCallExpr * call = new CmmCallExpr;
   call->kind = callExpr;
   place (call, where);
   call->param_list = new CmmItemSect;
   CmmFieldExpr * fe = new CmmFieldExpr;
   fe->kind = fieldExpr;
   place (fe, where);
   fe->left = obj;
   CmmSimpleName * fn = new CmmSimpleName;
   fn->kind = simpleName;
   place (fn, where);
   fn->id = f->item_name;
   fn->item_decl = f;
   fn->item_type = f->item_type;
   fn->item_owner = member_class (f);
   fe->field_name = fn;
   fe->item_decl = f;
   fe->item_type = f->item_type;
   call->left = fe;
   call->item_type = op_result_type (f);
   return call;
}

/* f (x, y) s objektem f tridy C-- => f.operator_call (x, y) (pretizeni podle argumentu) */
CmmExpr * OperatorLower::lower_call_op (CmmCallExpr * call)
{
   CmmExpr * obj = call->left;
   if (obj == nullptr) return call;
   if (CmmDecl * d = obj->item_decl)
      if (d->toClass () != nullptr || d->toTypedef () != nullptr) return call;   // T (x) - docasny objekt
   if (CmmSimpleDecl * sd = convSimpleDecl (obj->item_decl))
      if (sd->is_function || is_func_decl (sd)) return call;
   CmmClass * cls = op_class (obj);
   if (cls == nullptr) return call;
   Sequence <CmmExpr *> args;
   if (call->param_list != nullptr)
      for (CmmItem * a = call->param_list->first; a != nullptr; a = a->next)
         if (CmmExpr * x = a->toExpr ()) args.add (x);
   Sequence <CmmSimpleDecl *> cands;
   methods (cls, "operator_call", args.size (), cands);
   CmmSimpleDecl * best = nullptr;
   int bs = -1;
   for (int i = 0; i < cands.size (); i++)
   {
      int s = ov_score (cands.get (i), args);
      if (s > bs) { bs = s; best = cands.get (i); }
   }
   if (best == nullptr) return call;   // operator () neni - ohlasi check_operators
   CmmCallExpr * mc = method_call (obj, best, call);
   for (int i = 0; i < args.size (); i++)
   {
      CmmExpr * x = args.get (i);
      if (x->up != nullptr) x->remove ();
      mc->param_list->add (x);
   }
   return mc;
}

/* p->k s objektem p tridy C-- => p.operator_arrow ()->k; vysledek objektem s vlastnim
   operator -> se rozvine znovu (jako v C++), az vznikne ukazatel */
CmmExpr * OperatorLower::lower_arrow (CmmAccessExpr * acc)
{
   CmmExpr * left = acc->left;
   bool changed = false;
   for (int guard = 0; guard < 20; guard ++)
   {
      CmmClass * cls = op_class (left);
      if (cls == nullptr) break;
      Sequence <CmmSimpleDecl *> cands;
      methods (cls, "operator_arrow", 0, cands);
      if (cands.size () == 0) break;   // operator -> neni - ohlasi check_operators
      left = method_call (left, cands.get (0), acc);
      changed = true;
   }
   if (! changed) return acc;
   acc->left = left;
   member (acc);   // polozka k podle tridy ukazatele
   return acc;
}

/* f is an operator function defined in the compiled source (not declared in a header) and
   every parameter is a class of a library header that is the class of its argument (or its
   base class) */
static bool lib_source_operator (CmmSimpleDecl * f, Sequence <CmmExpr *> & args)
{
   if (f == nullptr || cmm_lib_file (f->src_file) || f->template_decl != nullptr) return false;
   CmmItemSect * params = nullptr;
   for (CmmDeclarator * d = f->declarator; d != nullptr && params == nullptr; d = d->inner_declarator)
      if (CmmFunctionDeclarator * fd = d->toFunctionDeclarator ()) params = fd->parameters;
   CmmItem * p = params != nullptr ? params->first : nullptr;
   for (int i = 0; i < args.size (); i ++, p = p->next)
   {
      CmmSimpleDecl * pd = p != nullptr ? p->toSimpleDecl () : nullptr;
      if (pd == nullptr || pd->item_type == nullptr || is_pointer_type (pd->item_type)) return false;
      CmmClass * pc = complete_class (class_of_type (pd->item_type));
      CmmType * at = args.get (i) != nullptr ? args.get (i)->item_type : nullptr;
      if (pc == nullptr || ! is_cpp_class (pc) || at == nullptr || is_pointer_type (at) || is_array_type (at)) return false;
      CmmClass * ac = complete_class (class_of_type (at));
      if (ac == nullptr) return false;
      bool same = false;
      for (int guard = 0; ac != nullptr && guard < 30 && ! same; guard ++)
      {
         if (ac == pc) same = true;
         ac = complete_class (base_class (ac));
      }
      if (! same) return false;
   }
   return p == nullptr;
}

/* an object of a class of C++ (of a header, or of the source with -fone-class), not a pointer */
static bool cpp_object_operand (CmmExpr * e)
{
   if (e == nullptr) return false;
   CmmType * t = e->item_type;
   if (t != nullptr && (is_pointer_type (t) || is_array_type (t))) return false;
   CmmClass * cls = t != nullptr ? class_of_type (t) : cpp_object_class_common (e, false);
   return cls != nullptr && is_cpp_class (cls);
}

CmmExpr * OperatorLower::lower (CmmExpr * e)
{
   if (e == nullptr) return e;
   if (CmmExpr * c = functional_cast (e)) return c;
   if (count == 0) return e;
   if (CmmCallExpr * call = e->toCallExpr ()) return lower_call_op (call);
   if (e->kind == ptrFieldExpr && e->toAccessExpr () != nullptr) return lower_arrow (e->toAccessExpr ());
   string name = op_expr_name (e->kind);
   if (name == "") return e;
   CmmExpr * obj = nullptr;
   Sequence <CmmExpr *> rest;     // dalsi argumenty (bez objektu)
   if (CmmIndexExpr * ix = e->toIndexExpr ())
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
   // --lib-headers: an operator defined in the source for two objects of classes of headers
   // (QDataStream & operator<< (QDataStream & s, const BMP_FILEHDR & bf) of qbmphandler.cpp,
   // with no declaration in a header): the function of the source with these classes
   bool lib_free = false;
   CmmSimpleDecl * source_op = nullptr;
   // the classes of the source are classes of C++ (-fone-class): an operator of the source with
   // such an object, e < 4, 2 * s, - s, s + "text"
   if (cls == nullptr && ! other && cmm_sw.one_class && cmm_lib_main != "" && e->kind != indexExpr &&
       e->kind != postIncExpr && e->kind != postDecExpr && name != "operator_assign" &&
       (cpp_object_operand (obj) || (rest.size () == 1 && cpp_object_operand (rest.get (0)))))
   {
      Sequence <CmmSimpleDecl *> ops;
      for (int i = 0; i < free_ops.size (); i ++)
      {
         CmmSimpleDecl * f = free_ops.get (i);
         if (f->item_name == name && op_param_count (f) == rest.size () + 1 && ! cmm_lib_file (f->src_file) && f->template_decl == nullptr)
            ops.add (f);
      }
      source_op = cpp_resolve_source_op (e, ops);
   }
   if (source_op == nullptr && cls == nullptr && ! other && cmm_lib_main != "" && e->toBinaryExpr () != nullptr && rest.size () == 1)
   {
      Sequence <CmmExpr *> both;
      both.add (obj);
      both.add (rest.get (0));
      for (int i = 0; i < free_ops.size () && ! lib_free; i++)
      {
         CmmSimpleDecl * f = free_ops.get (i);
         if (f->item_name == name && op_param_count (f) == 2 && lib_source_operator (f, both)) lib_free = true;
      }
   }
   if (cls == nullptr && ! other && ! lib_free && source_op == nullptr) return e;

   // metoda leve strany
   CmmSimpleDecl * fm = nullptr;
   int sm = -1;
   if (cls != nullptr)
   {
      Sequence <CmmSimpleDecl *> cands;
      methods (cls, name, rest.size (), cands);
      for (int i = 0; i < cands.size (); i++)
      {
         // (an operator = of a base is hidden by the one of the class, the implicit one too:
         //  d = e with struct Derived : Base and Base::operator = called only the operator of
         //  the base - the members of Derived were not assigned)
         if (name == "operator_assign" && complete_class (member_class (cands.get (i))) != complete_class (cls)) continue;
         int s = ov_score (cands.get (i), rest) + 10;   // objekt: shoda
         if (s > sm) { sm = s; fm = cands.get (i); }
      }
   }
   // funkce mimo tridu
   CmmSimpleDecl * ff = nullptr;
   int sf = -1;
   if (source_op != nullptr) { ff = source_op; sf = 0; }
   else if (e->kind != indexExpr)
   {
      Sequence <CmmExpr *> all;
      all.add (obj);
      for (int i = 0; i < rest.size (); i++) all.add (rest.get (i));
      for (int i = 0; i < free_ops.size (); i++)
      {
         CmmSimpleDecl * f = free_ops.get (i);
         if (f->item_name != name || op_param_count (f) != all.size ()) continue;
         if (lib_free && ! lib_source_operator (f, all)) continue;
         int s = lib_free ? 5 : ov_score (f, all);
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
      if (x->up != nullptr) x->remove ();     // a [i] - argument ze seznamu indexu
      call->param_list->add (x);
   }
   call->item_type = op_result_type (f);
   return call;
}

/* a.operator== (b), this->operator= (x) - explicitni volani: jmeno metody
   operator_eq ... (parser navazal jmeno "operator" na libovolny operator tridy) */
void OperatorLower::explicit_call (CmmCallExpr * call)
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
void OperatorLower::member_call (CmmCallExpr * call)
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
CmmItem * OperatorLower::lower_item (CmmItem * item)
{
   if (item == nullptr || item->toExpr () == nullptr) return item;
   return lower (item->toExpr ());
}

void OperatorLower::fix (CmmBasic * b)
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
   {
      // T x (a + b): vyraz je i v parametrech deklaratoru x (...) - ostatni pruchody ho vidi
      // tam (subitems), proto se nahradi na obou mistech (parametr: CmmSimpleStat s vyrazem
      // nebo CmmSimpleDecl s type_spec - comp.cc value_parameter)
      CmmFunctionDeclarator * fd = d->declarator != nullptr ? d->declarator->toFunctionDeclarator () : nullptr;
      CmmItem * param = fd != nullptr && fd->all_values && fd->parameters != nullptr ? fd->parameters->first : nullptr;
      for (int i = 0; i < d->construction_list.size (); i++)
      {
         CmmExpr * x = d->construction_list.get (i);
         CmmExpr * y = lower (x);
         if (y != x && param != nullptr)
         {
            if (CmmSimpleStat * st = param->toSimpleStat ())
            {
               if (st->inner_expr == x) st->inner_expr = y;
            }
            else if (CmmSimpleDecl * pd = param->toSimpleDecl ())
            {
               if (pd->type_spec == x) pd->type_spec = y;
            }
         }
         d->construction_list [i] = y;
         if (param != nullptr) param = param->next;
      }
   }
}

/* (a + b).f (), (a + b).x - parser typ a + b neznal, polozka zustala bez deklarace */
void OperatorLower::member (CmmBasic * b)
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

void OperatorLower::add (string name, CmmBasic * value)
{ visit (value); }

void OperatorLower::visit (CmmBasic * b)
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



/* ======================================================================

   Vnorene tridy (class G { struct D { ... }; D e; };) - cmm_main.cc hned po
   prvni pruchod: trida s definici uvnitr jine tridy se presune na
   uroven vnejsi tridy (pred ni) a dostane jmeno G_D (item_name i mod_rename -
   c2c vypisuje jmeno typu z mod_rename, ostatni generatory jmena metod G_D_get).
   Jmena uz jsou navazana (item_decl), presun je tedy jen pro generatory, ktere
   prochazeji tridy na nejvyssi urovni (metody vnorene tridy driv chybely - asm64
   "Unknown external function D_get", c2c strukturu D nevypsal).

   ====================================================================== */

/* vycet ve tride (Qt 2: QTextStream { enum { bin = 0x0002 ... } }, QEvent::Type): v C
   globalni jmena => prefix tridy (T_bin, T_Type) - c2c je vypise pres mod_rename */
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

/* the classes read outside of functions and of other classes, not in extern "C++" (the classes
   of C++ of Qt 5 stay) - written by the parser when they are read (docs/single-pass.md S6), so
   the pass does not go through all the declarations */
static Sequence <CmmClass *> parser_top_classes;

void parser_classes_reset ()
{
   parser_top_classes.clear ();
}

void parser_class_read (CmmClass * cls)
{
   parser_top_classes.add (cls);
}

void hoist_nested_classes (CmmItemSect * list)
{
   if (list == nullptr) return;
   for (int i = 0; i < parser_top_classes.size (); i ++)
   {
      CmmClass * cls = parser_top_classes.get (i);
      // (only a class that is an item of a list: not struct S { ... } in a declaration of a
      //  variable or a typedef, not a pattern of a template - its item is the template)
      if (cls->up != nullptr) hoist_class (cls, list, 0);
   }
}

/* operatory v parseru (bod 7.3 planu): deklarace v on_simple_item, vyraz v on_new_expr
   (synove uz jsou prevedene - stejne poradi jako fix v pruchodu); pruchod operators zrusen */
static OperatorLower * parser_ops = nullptr;

void parser_operators_reset ()
{
   parser_ops = new OperatorLower;
   parser_ops->casts = 0;
}

void parser_operator_decl (CmmSimpleDecl * d)
{
   if (parser_ops == nullptr) parser_operators_reset ();
   // -fone-class (B5): an operator of a class of the compiled source keeps its name of C++, as
   // one of a header does - the generator finds it by the rules of C++ (cpp_op_candidates)
   bool keep = cmm_sw.one_class && cmm_lib_main != "" && (member_class (d) != nullptr || d->method_implementation);
   if ((d->is_function || is_func_decl (d)) && ! keep) parser_ops->rename_decl (d);
   if (member_class (d) != nullptr || d->method_implementation) parser_ops->name_ctor_params (d);
}

/* --lib-headers: operator<< (debug, vec.toList ()) - an operator called by its name with two
   arguments (operator<< (QDebug, const QVector <T> &) of qdebug.h) is the expression a << b;
   nullptr = another expression */
static CmmExpr * lib_operator_call_expr (CmmExpr * e)
{
   CmmCallExpr * call = e->toCallExpr ();
   if (cmm_lib_main == "" || call == nullptr || call->left == nullptr || call->left->kind != specialName) return nullptr;
   string op = cpp_special_op (call->left->toSpecialFuction ());
   if (op == "") return nullptr;
   const CmmKind kinds [] = { shlExpr, shrExpr, eqExpr, neExpr, ltExpr, gtExpr, leExpr, geExpr, addExpr, subExpr, mulExpr, divExpr };
   int found = -1;
   for (int i = 0; i < 12 && found < 0; i ++)
      if (cpp_kind_op (kinds [i]) == op) found = i;
   if (found < 0) return nullptr;
   CmmExpr * a = nullptr;
   CmmExpr * b = nullptr;
   int n = 0;
   for (CmmItem * item = call->param_list != nullptr ? call->param_list->first : nullptr; item != nullptr; item = item->next, n ++)
      if (n == 0) a = item->toExpr (); else if (n == 1) b = item->toExpr ();
   if (n != 2 || a == nullptr || b == nullptr) return nullptr;
   a->remove ();
   b->remove ();
   CmmBinaryExpr * be = new CmmBinaryExpr;
   be->kind = kinds [found];
   be->src_file = e->src_file; be->src_line = e->src_line; be->src_col = e->src_col;
   be->left = a;
   be->right = b;
   return be;
}

CmmExpr * parser_operator_expr (CmmExpr * e, CmmSimpleDecl * cur_func)
{
   if (e == nullptr) return e;
   if (parser_ops == nullptr) parser_operators_reset ();
   parser_ops->cur_func = cur_func;
   if (CmmExpr * be = lib_operator_call_expr (e)) e = be;
   if (CmmCallExpr * call = e->toCallExpr ())
   {
      if (parser_ops->count > 0) parser_ops->explicit_call (call);
      parser_ops->member_call (call);
   }
   parser_ops->member (e);
   return parser_ops->lower (e);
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

   // (the types as the choice of an overload takes them: ov_sem, docs/sem-types-plan.md step 3;
   // by the text codes a class named Price was a pointer)
   static bool sem_pointer (SemType * t) { return t != nullptr && t->kind == SEM_POINTER; }
   static bool sem_number (SemType * t) { return sem_integral (t) || sem_real (t); }
   static bool sem_void_pointer (SemType * t) { return sem_pointer (t) && t->of != nullptr && t->of->kind == SEM_VOID; }

   /* shoda vysledku konverze s cilem: 4 stejny typ, 3 ukazatel / void *, 2 cislo,
      1 podminka (bool), 0 nehodi se */
   int score (CmmSimpleDecl * m, CmmType * target, bool cond)
   {
      SemType * rs = ov_sem (op_result_type (m));
      if (target == nullptr) return cond && (sem_pointer (rs) || sem_number (rs)) ? 1 : 0;
      SemType * ts = ov_sem (target);
      if (sem_same (rs, ts)) return 4;
      if (sem_pointer (rs) && sem_pointer (ts))
         return (sem_void_pointer (ts) || sem_void_pointer (rs)) ? 3 : 0;
      if (sem_number (rs) && sem_number (ts)) return 2;
      if (ts != nullptr && ts->kind == SEM_BOOL && (sem_pointer (rs) || sem_number (rs))) return 1;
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
      if (cls == nullptr) return x;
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
               if (sem_pointer (ov_sem (op_result_type (ms.get (i)))))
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
   if (c == nullptr || e == nullptr || is_cpp_class (c)) return false;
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

/* one node, after its children (the walk of the constructors, CtorSites of comp-passes.cc, does
   it for each node before it chooses the constructors of the node - before 2026-12-21 a walk of
   its own, lower_copy_ctors_decl) */
void copy_ctor_node (CmmBasic * b)
{
   if (b == nullptr) return;
   CopyCtorLower c;
   c.fix (b);
}

/* konverzni operatory v parseru (bod 7.7 planu): uzel po svych synech (vyraz, deklarace s hodnotou,
   return, podminka) - stejne jako fix v pruchodu; pruchod conv-operators zrusen */
void parser_conv_operator_node (CmmBasic * b, CmmSimpleDecl * func)
{
   if (b == nullptr) return;
   ConvOperatorLower c;
   c.func = func;
   c.fix (b);
}


/* ======================================================================

   Kontrola operatoru (cmm_main.cc za lower_conv_operators a lower_streams):
   vyraz, jehoz operandem zustal objekt tridy C-- (lower_operators ani
   lower_conv_operators ho neprepsaly), je chyba - drive ho generatory prelozily
   tise spatne (basic) nebo az s chybou prekladace C:
     a + b bez operator+ (i vynechana sablona operatoru), a && b bez konverze,
     f (x) a p->k s objektem (operator () a operator-> se nepodporuji).
   Prirazeni (kopie), & a carka objekt pripousteji.

   ====================================================================== */

/* zapis operatoru pro hlaseni, "" = vyraz se nekontroluje */
static string op_symbol (CmmKind k)
{
   switch (k)
   {
      case addExpr: return "+";
      case subExpr: return "-";
      case mulExpr: return "*";
      case divExpr: return "/";
      case modExpr: return "%";
      case eqExpr: return "==";
      case neExpr: return "!=";
      case ltExpr: return "<";
      case gtExpr: return ">";
      case leExpr: return "<=";
      case geExpr: return ">=";
      case addAssignExpr: return "+=";
      case subAssignExpr: return "-=";
      case mulAssignExpr: return "*=";
      case divAssignExpr: return "/=";
      case modAssignExpr: return "%=";
      case andAssignExpr: return "&=";
      case orAssignExpr: return "|=";
      case xorAssignExpr: return "^=";
      case shlAssignExpr: return "<<=";
      case shrAssignExpr: return ">>=";
      case bitAndExpr: return "&";
      case bitOrExpr: return "|";
      case bitXorExpr: return "^";
      case shlExpr: return "<<";
      case shrExpr: return ">>";
      case logAndExpr: return "&&";
      case logOrExpr: return "||";
      case minusExpr: return "-";
      case plusExpr: return "+";
      case derefExpr: return "*";
      case bitNotExpr: return "~";
      case logNotExpr: return "!";
      case incExpr: return "++";
      case decExpr: return "--";
      case postIncExpr: return "++";
      case postDecExpr: return "--";
      case indexExpr: return "[]";
      default: return "";
   }
}

class OperatorCheck : public TreeIfc
{
public:
   /* jmeno tridy nebo typu, ne hodnota: ~T () v deklaraci destruktoru je pro parser vyraz ~T */
   static bool type_name (CmmExpr * e)
   {
      if (e == nullptr) return false;
      CmmDecl * d = e->item_decl;
      if (d == nullptr && e->toCompoundName () != nullptr && e->toCompoundName ()->right != nullptr)
         d = e->toCompoundName ()->right->item_decl;
      return d != nullptr && (d->toClass () != nullptr || d->toTypedef () != nullptr);
   }

   void report (CmmBasic * where, string msg)
   {
      error (msg, recallFileName (where->src_file), where->src_line, where->src_col);
   }

   void check (CmmExpr * e)
   {
      if (CmmCallExpr * call = e->toCallExpr ())
      {
         if (CmmClass * cls = type_name (call->left) ? nullptr : op_class (call->left))   // T (x) - docasny objekt
            report (e, "Object of class " + cls->item_name + " is not a function (no operator ())");
         return;
      }
      if (e->kind == ptrFieldExpr)
      {
         if (CmmClass * cls = op_class (e->toAccessExpr ()->left))
            report (e, "No operator -> for class " + cls->item_name);
         return;
      }
      string sym = op_symbol (e->kind);
      if (sym == "") return;
      Sequence <CmmExpr *> ops;
      if (CmmIndexExpr * ix = e->toIndexExpr ()) ops.add (ix->left);
      else if (e->kind == postIncExpr || e->kind == postDecExpr) ops.add (e->toPostfixExpr ()->left);
      else if (CmmUnaryExpr * u = e->toUnaryExpr ()) ops.add (u->param);
      else if (CmmBinaryExpr * be = e->toBinaryExpr ())
      {
         // --lib-headers: list << entry, list += entry with a list of a library class and an
         // object of a class of the source - the operator of the library class (cpp_resolve)
         if (cmm_lib_main != "" && be->left != nullptr)
         {
            CmmClass * lc = class_of_type (be->left->item_type);
            if (lc != nullptr && is_cpp_class (lc)) return;
         }
         ops.add (be->left); ops.add (be->right);
      }
      for (int i = 0; i < ops.size (); i++)
         if (CmmClass * cls = type_name (ops.get (i)) ? nullptr : op_class (ops.get (i)))
         {
            if (cmm_lib_main != "" && lib_base_class (cls, 0)) continue;
            string msg = "No operator " + sym + " for class " + cls->item_name;
            if (e->kind == logAndExpr || e->kind == logOrExpr || e->kind == logNotExpr)
               msg += " (operator" + sym + " cannot be overloaded, declare a conversion operator bool ())";
            report (e, msg);
            return;
         }
   }

   void add (string name, CmmBasic * value) override { visit (value); }

   void visit (CmmBasic * b)
   {
      if (b == nullptr) return;
      if (b->toTemplate () != nullptr) return;   // nerozvinuta sablona
      if (CmmExtern * ext = b->toExtern ())
         if (ext->language == "C++" || ext->language == "\"C++\"")
            return;
      b->subitems (this);
      if (CmmSimpleDecl * d = b->toSimpleDecl ())
         if (d->body != nullptr) { CMM_LIB_TRY (d, visit (d->body)) }
      if (CmmExpr * e = b->toExpr ()) check (e);
   }
};


/* ======================================================================

   Kontrola typu (cmm_main.cc za vsemi pruchody, docs/language-limits.md; podle kontrol
   stareho prevodniku Pascalu /abc/gibbon/other/conv/pro/exprevl.pas: CompatibleParams,
   AssignmentCompatible, SubrInfo):
     - pocet argumentu volani funkce C-- (i s implicitnimi hodnotami, ... ) - drive jen
       za behu v --basic ("Wrong number of arguments")
     - typy: prirazeni, inicializace promenne, return, argumenty (parametr reference bez
       const: promenna - kontroluje resolve_temps, ref_args); hlaseni jako SubrInfo: "Incompatible argument 2 of f:
       parameter s: string <- int". Pravidla jako C++, shovivave k C (void * obema smery,
       cislo do cisla); neznamy typ a tridy C++ (Qt) se nekontroluji.

   Volani pres ukazatel na funkci, konstruktory T (...) (resolve_ctors) a funkce trid
   C++ (cpp_resolve) se nekontroluji.

   ====================================================================== */

enum CheckCat { CC_UNKNOWN, CC_NUMBER, CC_POINTER, CC_NULL, CC_CLASS, CC_FUNC };

/* the type for the check, its text and the test of the same type: sem_plain, sem_plain_text,
   sem_same (sem-types.cc; docs/sem-types-plan.md step 2 - before, the text code of ov_code) */

/* kategorie typu cile (sem: its type for the check) */
static CheckCat check_cat (CmmType * t, CmmClass * & cls, SemType * & sem)
{
   cls = nullptr;
   sem = nullptr;
   if (t == nullptr) return CC_UNKNOWN;
   sem = sem_plain (t);
   if (sem == nullptr) return CC_UNKNOWN;
   // a function, a pointer to a function
   SemType * inner = sem;
   for (int guard = 0; inner != nullptr && inner->kind == SEM_POINTER && guard < 50; guard ++) inner = inner->of;
   if (inner != nullptr && inner->kind == SEM_FUNCTION) return CC_FUNC;
   switch (sem->kind)
   {
      case SEM_VOID: case SEM_UNKNOWN: return CC_UNKNOWN;   // void / typ neurceny
      case SEM_POINTER: return CC_POINTER;
      case SEM_FUNCTION: return CC_FUNC;
      case SEM_CLASS: case SEM_NAMED: break;
      default: return CC_NUMBER;   // the numbers, bool, an enumeration
   }
   cls = class_of_type (t);
   if (cls == nullptr || is_cpp_class (cls)) return CC_UNKNOWN;
   return CC_CLASS;
}

/* kategorie hodnoty vyrazu (literaly: 0 a nullptr jsou ukazatel null, "abc" je char *) */
static CheckCat check_expr_cat (CmmExpr * e, CmmClass * & cls, SemType * & sem)
{
   cls = nullptr;
   sem = nullptr;
   if (e == nullptr) return CC_UNKNOWN;
   while (e->kind == subexprExpr && e->toSubexprExpr ()->param != nullptr) e = e->toSubexprExpr ()->param;
   if (e->kind == intValue)
   {
      sem = sem_basic (SEM_INT, false);
      if (e->toIntValue () != nullptr && e->toIntValue ()->value == "0") return CC_NULL;
      return CC_NUMBER;
   }
   if (e->kind == stringValue) { sem = sem_pointer_to (sem_basic (SEM_CHAR, false)); return CC_POINTER; }
   if (e->kind == condExpr)
   {
      // c ? "a" : "b" - podle vetvi (resolve_types mu muze dat typ string); ruzne => neznamo
      CmmAssignmentExpr * ce = e->toAssignmentExpr ();
      CmmClass * c2 = nullptr;
      SemType * sem2 = nullptr;
      CheckCat a = check_expr_cat (ce->middle, cls, sem);
      CheckCat b = check_expr_cat (ce->right, c2, sem2);
      if (a == CC_NULL) { a = b; sem = sem2; cls = c2; }
      else if (b == CC_NULL) { b = a; sem2 = sem; c2 = cls; }
      if (a == b && sem_same (sem, sem2) && cls == c2) return a;
      cls = nullptr;
      sem = nullptr;
      return CC_UNKNOWN;
   }
   if (e->kind == charValue || e->kind == realValue)
   {
      sem = sem_basic (e->kind == charValue ? SEM_CHAR : SEM_DOUBLE, false);
      return CC_NUMBER;
   }
   if (e->kind == simpleName)
   {
      string n = get_simple_name (e);
      if (n == "nullptr" || n == "NULL") return CC_NULL;
      if (n == "true" || n == "false") { sem = sem_basic (SEM_BOOL, false); return CC_NUMBER; }
   }
   if (e->item_decl != nullptr)
      if (CmmSimpleDecl * d = e->item_decl->toSimpleDecl ())
         if ((d->is_function || is_func_decl (d)) && e->kind == simpleName) return CC_FUNC;   // f jako hodnota
   CheckCat r = check_cat (e->item_type, cls, sem);
   if (r == CC_UNKNOWN) sem = nullptr;
   return r;
}

/* the calls whose result is not used: the expression of a statement, the third part of for,
   the parts of a comma expression there (the parser tells, on_simple_statement). Kept only for
   --basic with the functions found among the linked symbols (TypeCheck::foreign_check). */
static Dictionary <CmmBasic *, bool> parser_plain_calls;

void parser_plain_expr (CmmExpr * e)
{
   int guard = 0;
   bool more = true;
   while (e != nullptr && more && guard < 1000)
   {
      guard ++;
      more = false;
      if (e->kind == subexprExpr && e->toSubexprExpr ()->param != nullptr) { e = e->toSubexprExpr ()->param; more = true; }
      else if (e->kind == commaExpr)
         if (CmmBinaryExpr * be = e->toBinaryExpr ())
         {
            parser_plain_expr (be->right);
            e = be->left;
            more = true;
         }
   }
   if (e != nullptr && e->toCallExpr () != nullptr) parser_plain_calls.store (e, true);
}

class TypeCheck : public TreeIfc
{
public:
   CmmSimpleDecl * cur_func;
   TypeCheck () : cur_func (nullptr) { }

   void report (CmmBasic * where, string msg)
   {
      error (msg, recallFileName (where->src_file), where->src_line, where->src_col);
   }

   /* hodnota e do cile typu t: "" = v poradku, jinak "cil <- zdroj" */
   string mismatch (CmmType * t, CmmExpr * e)
   {
      CmmClass * lc = nullptr;
      CmmClass * rc = nullptr;
      SemType * ls = nullptr;
      SemType * rs = nullptr;
      CheckCat l = check_cat (t, lc, ls);
      CheckCat r = check_expr_cat (e, rc, rs);
      if (l == CC_UNKNOWN || r == CC_UNKNOWN || l == CC_FUNC) return "";
      bool ok = true;
      switch (l)
      {
         case CC_NUMBER:
            ok = r == CC_NUMBER || r == CC_NULL || (ls->kind == SEM_BOOL && (r == CC_POINTER || r == CC_FUNC));
            break;
         case CC_POINTER:
            if (r == CC_NULL || r == CC_FUNC) ok = true;
            else if (r != CC_POINTER) ok = false;
            else if (sem_same (ls, rs) || (ls->of != nullptr && ls->of->kind == SEM_VOID) ||
                     (rs != nullptr && rs->of != nullptr && rs->of->kind == SEM_VOID)) ok = true;     // void * jako v C
            else
            {
               CmmClass * lp = class_of_ptr (strip_type (t));
               CmmClass * rp = e->item_type != nullptr ? class_of_ptr (strip_type (e->item_type)) : nullptr;
               ok = lp != nullptr && rp != nullptr && ov_derived (lp, rp);      // potomek => baze
               if (lp != nullptr && is_cpp_class (lp)) ok = true;
               if (rp != nullptr && is_cpp_class (rp)) ok = true;
            }
            break;
         case CC_CLASS:
            if (r == CC_CLASS && (lc == rc || ov_derived (lc, rc))) ok = true;
            else ok = converting_ctor_for (lc, e) != nullptr;   // T x = hodnota: prevodni konstruktor, ktery ji prijme
            break;
         default:
            break;
      }
      if (ok) return "";
      string from = r == CC_NULL ? string ("0") :
                    r == CC_CLASS && rc != nullptr ? rc->item_name : sem_plain_text (rs);
      string to = l == CC_CLASS && lc != nullptr ? lc->item_name : sem_plain_text (ls);
      return to + " <- " + from;
   }

   void check_assign (CmmBinaryExpr * a)
   {
      string m = mismatch (a->left->item_type, a->right);
      if (m != "") report (a, "Incompatible types in assignment: " + m);
   }

   /* --basic, a class and its functions found among the symbols of the linked libraries
      (comp-foreign.cc; docs/basic-foreign-names.md): the symbols give neither the size of the
      class nor the result type of a function - an object of the class cannot be made here, and
      a function can only be called as a statement (the attributes foreign, procedure) */
   CmmClass * foreign_class (CmmClass * cls)
   {
      // (size 0: not known; a factory may have told the size - comp-foreign.cc)
      cls = complete_class (cls);
      return cls != nullptr && find_attr (cls->attr, "foreign") != nullptr && attr_value (cls->attr, "size") == "0" ? cls : nullptr;
   }

   void foreign_check (CmmBasic * b)
   {
      if (CmmCallExpr * call = b->toCallExpr ())
      {
         /* an argument that is left out (decided by the user on 2026-12-25): a symbol does not
            give the default values of the parameters, so no value is invented - the function of
            the symbols is not used for such a call (with the headers of the library the class
            is read from its header before this check, see foreign_header in comp-foreign.cc) */
         if (CmmSimpleDecl * f = called_decl (call))
            if (find_attr (f->attr, "name") != nullptr)
            {
               CmmClass * mc = member_class (f) != nullptr ? member_class (f) : f->outer_class;
               int args = 0;
               if (call->param_list != nullptr)
                  for (CmmItem * a = call->param_list->first; a != nullptr; a = a->next) args ++;
               if (mc != nullptr && find_attr (mc->attr, "foreign") != nullptr)
               {
                  // (the overload is chosen later, by the plan of the call: any function of the
                  // name with that number of parameters will do)
                  Sequence <CmmSimpleDecl *> list;
                  cpp_candidates (mc, f->item_name, false, list);
                  bool fits = list.size () == 0;
                  int least = -1;
                  for (int i = 0; i < (int) list.size () && ! fits; i++)
                  {
                     Sequence <CmmSimpleDecl *> params;
                     bool vararg = false;
                     param_list (list [i], params, vararg);
                     int n = params.size ();
                     if (n == args || (vararg && n <= args)) fits = true;
                     if (n > args && (least < 0 || n < least)) least = n;
                  }
                  if (! fits && least >= 0)
                     report (call, f->item_name + " with " + IntToStr (args) + " of " + IntToStr (least) +
                                   " arguments: the function was found among the symbols of the linked libraries, " +
                                   "which do not give the default values of arguments (give all the arguments, or the " +
                                   "directories of the headers: -isystem)");
               }
            }
         if (call->left != nullptr && ! parser_plain_calls.contains (call))
            if (CmmSimpleDecl * f = called_decl (call))
               if (find_attr (f->attr, "procedure") != nullptr)
                  report (call, "The result of " + f->item_name + " is used: the function was found among the symbols of " +
                                "the linked libraries, which do not give its result type (declare the function)");
      }
      else if (CmmSimpleDecl * d = b->toSimpleDecl ())
      {
         if (d->is_function || is_func_decl (d) || is_ref_decl (d) || d->item_type == nullptr) return;
         CmmType * t = strip_type (d->item_type);
         if (t != nullptr && t->toClass () != nullptr)
            if (CmmClass * c = foreign_class (t->toClass ()))
               report (d, "Object of the class " + c->item_name + ": the class was found among the symbols of the linked " +
                          "libraries, which do not give its size (only pointers and references to it can be used)");
      }
      else if (b->kind == newExpr)
      {
         // (the class the expression names: new T and new T (args), not new T * [n])
         CmmNewExpr * n = b->toNewExpr ();
         CmmClass * pc = new_class (n);
         if (pc != nullptr)
            if (CmmClass * c = foreign_class (pc))
               report (b, "new " + c->item_name + ": the class was found among the symbols of the linked libraries, " +
                          "which do not give its size");
      }
   }

   void check_decl (CmmSimpleDecl * d)
   {
      if (d->init == nullptr || d->init->value == nullptr || is_ref_decl (d)) return;
      CmmInitSimple * is = d->init->value->toInitSimple ();
      if (is == nullptr || is->inner_expr == nullptr) return;
      if (d->is_function || is_func_decl (d)) return;
      // unsigned char data [13] = "NETSCAPE2.0"; - an array of characters of any sign from a text
      if (is->inner_expr->kind == stringValue && is_array_type (d->item_type)) return;
      string m = mismatch (d->item_type, is->inner_expr);
      if (m != "") report (is->inner_expr, "Incompatible initialization of " + d->item_name + ": " + m);
   }

   void check_return (CmmBasic * stat, CmmExpr * value)
   {
      if (cur_func == nullptr || value == nullptr) return;
      if (is_ctor_decl (cur_func) || is_dtor_decl (cur_func)) return;
      CmmType * rt = decl_result_type (cur_func);
      if (rt == nullptr || rt->toReferenceDeclarator () != nullptr) return;
      string m = mismatch (rt, value);
      if (m != "") report (value, "Incompatible return value of " + cur_func->item_name + ": " + m);
   }

   /* argumenty: typ parametru, reference bez const - promenna */
   void check_args (CmmCallExpr * call, CmmSimpleDecl * f)
   {
      if (params_of (f) == nullptr || call->param_list == nullptr) return;
      CmmItem * a = call->param_list->first;
      int inx = 0;
      for (CmmItem * p = params_of (f)->first; p != nullptr && a != nullptr; p = p->next)
         if (CmmSimpleDecl * pd = p->toSimpleDecl ())
         {
            if (is_void_param (pd)) continue;
            CmmExpr * x = a->toExpr ();
            a = a->next;
            inx ++;
            if (x == nullptr) continue;
            string where = "Incompatible argument " + IntToStr (inx) + " of " + f->item_name + ": parameter " +
                           pd->item_name + ": ";
            if (is_ref_decl (pd))
            {
               // reference bez const s argumentem, ktery neni promenna: resolve_temps (ref_args)
               string m = mismatch (strip_ref (pd->item_type), x);
               if (m != "") report (x, where + m);
            }
            else
            {
               string m = mismatch (pd->item_type, x);
               if (m != "") report (x, where + m);
            }
         }
   }

   void check_call (CmmCallExpr * call)
   {
      if (call->left == nullptr) return;
      if ((call->left->kind == simpleName || call->left->kind == compoundName) &&
          convClass (call->left->item_decl) != nullptr)
         return;   // T (a, b) - konstruktor
      CmmSimpleDecl * f = called_decl (call);
      if (f == nullptr || ! (f->is_function || is_func_decl (f)) || is_ctor_decl (f)) return;
      if (cpp_is_function (f)) return;   // trida C++ (Qt): cpp_resolve
      // the definition of a function with more overloads declared in a header of the library:
      // the overload is chosen later (cpp-common.cc cpp_resolve_common)
      if (cmm_lib_main != "" && member_class (f) == nullptr && f->item_context != nullptr && ! cmm_lib_file (f->src_file))
      {
         int others = 0;
         for (int k = 0; k < f->item_context->item_list.size (); k ++)
            if (CmmSimpleDecl * o = convSimpleDecl (f->item_context->item_list.get (k)))
               if (o->item_name == f->item_name && o->is_function && o->template_decl == nullptr && cmm_lib_file (o->src_file))
                  others ++;
         if (others > 1) return;
      }
      int args = 0;
      if (call->param_list != nullptr)
         for (CmmItem * a = call->param_list->first; a != nullptr; a = a->next)
            if (a->toExpr () != nullptr) args ++;
      int required = 0;
      int cnt = param_count (f, required);
      if (args < required)
         report (call, "Too few arguments in call of " + f->item_name + ": " + IntToStr (args) +
                       ", expected " + (required == cnt ? string ("") : string ("at least ")) + IntToStr (required));
      else if (args > cnt && ! ov_has_dots (f))
         report (call, "Too many arguments in call of " + f->item_name + ": " + IntToStr (args) +
                       ", expected " + IntToStr (cnt));
      else
         check_args (call, f);
   }

   void check (CmmBasic * b)
   {
      if (cmm_sw.foreign_symbols) foreign_check (b);
      if (CmmCallExpr * call = b->toCallExpr ()) check_call (call);
      else if (CmmBinaryExpr * be = b->toBinaryExpr ())
      {
         if (be->kind == assignExpr) check_assign (be);
      }
      else if (CmmSimpleDecl * d = b->toSimpleDecl ()) check_decl (d);
      else if (CmmReturnStat * r = b->toReturnStat ()) check_return (r, r->return_expr);
      else if (CmmReturnCleanStat * r = b->toReturnCleanStat ()) check_return (r, r->return_expr);
   }

   void add (string name, CmmBasic * value) override { visit (value); }

   void visit (CmmBasic * b)
   {
      if (b == nullptr) return;
      if (b->toTemplate () != nullptr) return;   // nerozvinuta sablona
      if (CmmExtern * ext = b->toExtern ())
         if (ext->language == "C++" || ext->language == "\"C++\"")
            return;
      b->subitems (this);
      if (CmmSimpleDecl * d = b->toSimpleDecl ())
         if (d->body != nullptr)
         {
            CmmSimpleDecl * save = cur_func;
            cur_func = d;
            CMM_LIB_TRY (d, visit (d->body))
            cur_func = save;
         }
      check (b);
   }
};


/* ======================================================================

   cout << a << b << endl;  (cerr, endl; C++ iostream) => printf / dprintf

   Prikaz  cout << x << "text" << endl;  se prepise na carkovy retezec volani
   printf (fmt, x), printf ("text"), printf ("\n")  - vsechny generatory volani
   printf uz znaji.  Format podle typu operandu (get_type_number, jako driv c2c).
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

static void stream_place (CmmBasic * node, CmmBasic * from)
{
   node->src_file = from->src_file; node->src_line = from->src_line; node->src_col = from->src_col;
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

   /* objekt tridy C-- s metodou c_str () (string as a class, lib/cmm-string-rc.h): %s, x.c_str () */
   CmmClass * oc = class_of_type (right->item_type);
   // (--lib-headers: std::string is a class of the library - also the result of a call,
   // cout << name.toStdString (): the address of the temporary object was printed)
   if (oc != nullptr && (! is_cpp_class (oc) || cmm_lib_main != "") && ! is_pointer_type (right->item_type) && oc->members != nullptr)
      for (CmmItem * item = oc->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * m = item->toSimpleDecl ())
            if (m->item_name == "c_str" && (m->is_function || is_func_decl (m)) && op_param_count (m) == 0)
            {
               CmmCallExpr * call = new CmmCallExpr;
               call->kind = callExpr;
               stream_place (call, right);
               call->param_list = new CmmItemSect;
               CmmFieldExpr * fe = new CmmFieldExpr;
               fe->kind = fieldExpr;
               stream_place (fe, right);
               if (right->up != nullptr) right->remove ();
               fe->left = right;
               CmmSimpleName * fn = new CmmSimpleName;
               fn->kind = simpleName;
               stream_place (fn, right);
               fn->id = m->item_name;
               fn->item_decl = m;
               fn->item_type = m->item_type;
               fn->item_owner = oc;
               fe->field_name = fn;
               fe->item_decl = m;
               fe->item_type = m->item_type;
               call->left = fe;
               call->item_type = op_result_type (m);
               return stream_add (acc, stream_print (err, "%s", call));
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

/* cout << a << endl; v parseru (bod 7.9 planu): prikaz hned po precteni (typy operandu zname);
   pruchod streams zrusen */
void parser_stream_stat (CmmSimpleStat * st)
{
   if (st != nullptr && st->inner_expr != nullptr && st->inner_expr->toBinaryExpr () != nullptr &&
       st->inner_expr->toBinaryExpr ()->kind == shlExpr && stream_root (st->inner_expr) != "")
      st->inner_expr = stream_chain (st->inner_expr, stream_root (st->inner_expr) == "cerr", nullptr);
}

/* kontroly v parseru (bod 7.8 planu): uzly se zapamatuji pri cteni (vyraz po prevodech, deklarace,
   return) a zkontroluji po parsovani - tela nepouzitych metod instanci sablon (nectou se)
   se nekontroluji; jen seznam, bez pruchodu stromem. Pruchody check-operators a check-types zruseny. */
static Sequence <CmmBasic *> * parser_check_nodes = nullptr;
static Sequence <CmmSimpleDecl *> * parser_check_funcs = nullptr;

void parser_checks_reset ()
{
   parser_check_nodes = new Sequence <CmmBasic *>;
   parser_check_funcs = new Sequence <CmmSimpleDecl *>;
}

void parser_check_node (CmmBasic * b, CmmSimpleDecl * func)
{
   if (b == nullptr) return;
   if (parser_check_nodes == nullptr) parser_checks_reset ();
   parser_check_nodes->add (b);
   parser_check_funcs->add (func);
}

void parser_checks_finish ()
{
   if (parser_check_nodes == nullptr) return;
   TypeCheck types;
   OperatorCheck ops;
   for (int i = 0; i < parser_check_nodes->size (); i++)
   {
      CmmBasic * b = parser_check_nodes->get (i);
      CmmSimpleDecl * func = parser_check_funcs->get (i);
      if (func != nullptr && func->body == nullptr) continue;   // telo zahozene (nepouzita metoda instance)
      // (a function of a header read on demand: an error drops its body, cmm-classes.h)
      CMM_LIB_TRY (func,
      {
         if (CmmExpr * e = b->toExpr ())
            if (stream_root (e) == "")   // cout << x - az lower_streams
               ops.check (e);
         types.cur_func = func;
         types.check (b);
      })
   }
}



/* --------------------------------------------------------------------- */

/* lexer (z cecko comp.cc): storeLocation, translate - gram CmmLexer */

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

CLOSE_NAMESPACE

/* kate: indent-width 1; show-tabs true; replace-tabs true; remove-trailing-spaces all */
