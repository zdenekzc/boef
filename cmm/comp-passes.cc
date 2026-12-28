/* comp-passes.cc - semantic passes: late names, overloads, expression types, defaults, C++ classes, constructors, temporaries (split from comp.cc, docs/refactoring.md R7) */

#include "comp.h"
#include "c2cpp.h"
#include "cmm-classes.h"   // pozdni pruchody: tridy, kody typu pro pretizeni
#include "sem-types.h"     // --mangle=itanium: typy parametru
#include "cpp-lib.h"       // cpp_lib_symbol (library headers)
#include "cpp-common.h"    // resolve_cpp: vyber funkci trid C++ (Qt)
#include "cmm-app.h"       // cmm --dcl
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

   Pozdni pruchody prvni faze (cmm_main.cc po precteni programu, pred generatory;
   drive v c2c.cc): jmena v telech metod ve tride, pretizene funkce

   ====================================================================== */

/* jmena v telech metod ve tride: drive pruchod late-names (dohledani podle jmena po
   precteni tridy); od 2026-12-06 zbytecny - tela se parsuji az po } tridy (comp.cc
   parse_deferred) a instance sablon vznikaji pred pouzitim (tpl_instantiate_class) */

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
   Dictionary <CmmName *, bool> not_value;  // jmeno volane funkce, jmeno v deklaratoru
   Dictionary <CmmName *, bool> targeted;   // f / &f - varianta podle ciloveho typu (take_address)
   Dictionary <CmmName *, bool> pending;    // f / &f pretizene funkce, cilovy typ zatim neznamy
   Sequence <CmmSimpleName *> pending_list;
   OverloadCalls () : set (nullptr), cur_func (nullptr) { }
   void add (string name, CmmBasic * value) override { visit (value); }
   void mark_names (CmmBasic * b);
   void take_address (CmmExpr * value, CmmType * target);
   void address_args (CmmSimpleDecl * f, CmmCallExpr * c);
   void report_pending ();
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
      // volne operatory (operator_add) ze vsech prostoru jmen v jedne skupine - C++ je hleda
      // i podle typu argumentu (std::operator+ pro string i ::operator+ pro tridu programu);
      // jmeno varianty ma vlastni prostor jmen (rename)
      if (cls == nullptr && d->item_name.substr (0, 9) == "operator_") key = "::" + d->item_name;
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
      if (attr_value (d->attr, "name") != "") g->fixed = true;   // [[ name = cw_f ]] (wrapper)
      // --lib-headers: a method of a class of a library header defined in the compiled source
      // keeps its name - its symbol is that of C++ (the operators: the declarations of the class
      // are in another group; QDataStream::operator<< (qint16) was renamed and not compiled -
      // only the first of the overloads was)
      if (cmm_lib_main != "" && d->outer_class != nullptr && cmm_lib_file (d->outer_class->src_file)) g->fixed = true;
      // (-fone-class, B5: the same for a method of a class of the compiled source)
      if (cmm_sw.one_class && cmm_lib_main != "" && (cls != nullptr || d->outer_class != nullptr)) g->fixed = true;
      g->decls.add (d);
      group_of.store (d, g);
      string sig = ov_signature_k (d);
      if (! g->sigs.contains (sig))
      {
         g->sigs.add (sig);
         g->repr.add (d);
      }
   }

   /* volna funkce _Z1fi, _ZN1N1fEPKc (prostor jmen) - kazda, i nepretizena */
   void itanium_decl (OverloadGroup * g, CmmSimpleDecl * d)
   {
      string ns = "";
      int parts = 0;
      for (CmmScope * sc = d->item_context; sc != nullptr; sc = sc->item_context)
         if (CmmNamespace * n = sc->toNamespace ())
         {
            if (n->item_name != "") { ns = IntToStr ((int) n->item_name.length ()) + n->item_name + ns; parts ++; }
         }
         else break;
      string id = IntToStr ((int) g->name.length ()) + g->name;
      cm_source_names.store (d, g->name);   // hlaseni chyb se zdrojovym jmenem
      // the symbol of C++ (cpp-lib.cc); a function with a parameter the mangler cannot write:
      // cm_unwritten_params
      string lib = cpp_lib_symbol (d);
      d->item_name = lib != "" ? lib : (parts > 0 ? "_ZN" + ns + id + "E" : "_Z" + id) + cm_unwritten_params (d);
      cm_decl_renames ++;
      for (CmmDeclarator * dc = d->declarator; dc != nullptr; dc = dc->inner_declarator)
         if (CmmBasicDeclarator * b = dc->toBasicDeclarator ())
         {
            CmmName * n = b->qual_name;
            if (n != nullptr && n->toCompoundName () != nullptr) n = n->toCompoundName ()->right;
            if (n != nullptr && n->toSimpleName () != nullptr) n->toSimpleName ()->id = d->item_name;
         }
   }

   /* jmeno varianty podle signatury: f__d, N_f__PKc (i jmeno v deklaratoru - c2c vypisuje deklarator) */
   void name_decl (OverloadGroup * g, CmmSimpleDecl * d)
   {
      d->item_name = (member_class (d) == nullptr ? ns_path (d) : g->prefix) + g->name + "_" + ov_signature_k (d);
      cm_decl_renames ++;
      for (CmmDeclarator * dc = d->declarator; dc != nullptr; dc = dc->inner_declarator)
         if (CmmBasicDeclarator * b = dc->toBasicDeclarator ())
         {
            CmmName * n = b->qual_name;
            if (n != nullptr && n->toCompoundName () != nullptr) n = n->toCompoundName ()->right;
            if (n != nullptr && n->toSimpleName () != nullptr) n->toSimpleName ()->id = d->item_name;
         }
   }

   bool in_extern_c;   // inside extern "C" { } of the compiled source
   OverloadSet () { in_extern_c = false; }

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
            // (a class inside extern "C" { } of the compiled source - QPNGImageWriter of
            // qpnghandler.cpp: the linkage of C does not apply to its members, they are overloaded)
            collect_class (cls, in_extern_c ? false : fixed);
         else if (CmmTypedef * td = item->toTypedef ())
            collect_class (td->type_spec != nullptr ? td->type_spec->toClass () : nullptr, fixed);
         else if (CmmNamespace * ns = item->toNamespace ())
            collect (ns->members, fixed);
         else if (CmmExtern * ext = item->toExtern ())
         {
            // extern "C" (jmena C) i extern "C++" (tridy Qt - pretizeni resi c2c-cpp.cc podle symbolu)
            bool c = fixed || ext->language != "";
            bool saved_c = in_extern_c;
            if (cmm_lib_main != "" && ! fixed && (ext->language == "C" || ext->language == "\"C\"") && ! cmm_lib_file (ext->src_file)) in_extern_c = true;
            collect (ext->members, c);
            in_extern_c = saved_c;
            if (ext->inner_declaration != nullptr)
               if (CmmSimpleDecl * d = ext->inner_declaration->toSimpleDecl ())
                  if (d->is_function || is_func_decl (d)) add_function (d, c);
         }
         else if (CmmSimpleDecl * d = item->toSimpleDecl ())
         {
            if (d->is_function || is_func_decl (d))   // i T::f mimo tridu
               add_function (d, in_extern_c && (d->outer_class != nullptr || member_class (d) != nullptr) ? false : fixed);
         }
   }

   /* pretizene funkce dostanou jmeno podle signatury; prvni deklarovana signatura si jmeno necha
      (the names of the methods inside the compiler; the symbols are those of the Itanium ABI) */
   void rename ()
   {
      for (int i = 0; i < order.size (); i++)
      {
         OverloadGroup * g = order.get (i);
         if (! g->fixed)
         {
            // volne funkce podle Itanium ABI (i nepretizene); metody: cm_method_symbol (jmeno f__i zustava)
            bool members = false;
            for (int k = 0; k < g->decls.size (); k++)
               if (member_class (g->decls.get (k)) == nullptr) itanium_decl (g, g->decls.get (k));
               else members = true;
            if (! members) continue;
         }
         // --lib-headers: a function declared in a header of the library and defined in the
         // compiled source (qFree, operator<<): the definition has the symbol of C++ (the group is
         // fixed by the declaration of the header, which keeps its name for the overloads)
         if (g->fixed && cmm_lib_main != "" && g->name != "main")
         {
            bool c_linkage = false;
            for (int k = 0; k < g->decls.size (); k++)
               if (cmm_lib_c_linkage.contains (g->decls.get (k)) || attr_value (g->decls.get (k)->attr, "name") != "") c_linkage = true;
            if (! c_linkage)
               for (int k = 0; k < g->decls.size (); k++)
               {
                  CmmSimpleDecl * d = g->decls.get (k);
                  if (member_class (d) == nullptr && ! cmm_lib_file (d->src_file) && d->item_name.substr (0, 2) != "_Z")
                     itanium_decl (g, d);
               }
         }
         if (g->fixed || g->repr.size () < 2) continue;
         string first = ov_signature_k (g->repr.get (0));
         for (int k = 0; k < g->decls.size (); k++)
         {
            CmmSimpleDecl * d = g->decls.get (k);
            if (ov_signature_k (d) != first) name_decl (g, d);
         }
      }
   }

   /* nejlepsi funkce skupiny pro argumenty */
   /* want_const: objekt je const (pri shode skore T f () const pred T f ()) */
   /* ambiguous: dve varianty se stejnym nejlepsim skore (ani const je nerozlisi) */
   CmmSimpleDecl * best (OverloadGroup * g, Sequence <CmmExpr *> & args, bool want_const, bool & ambiguous)
   {
      CmmSimpleDecl * result = nullptr;
      int best_score = -1;
      ambiguous = false;
      for (int i = 0; i < g->repr.size (); i++)
      {
         CmmSimpleDecl * d = g->repr.get (i);
         int sc = ov_score (d, args);
         if (sc > best_score) { best_score = sc; result = d; ambiguous = false; }
         else if (sc == best_score && result != nullptr)
         {
            bool dc = const_method (d) == want_const;
            bool rc = const_method (result) == want_const;
            if (dc && ! rc) { result = d; ambiguous = false; }   // QString: QChar at (uint) const / QCharRef at (uint)
            else if (dc == rc) ambiguous = true;
         }
      }
      return result;
   }

   /* varianta se stejnymi typy parametru jako typ funkce (void (* p) (int) = f) */
   CmmSimpleDecl * by_type (OverloadGroup * g, CmmFunctionDeclarator * f)
   {
      string sig = ov_params_signature (f->parameters);
      for (int i = 0; i < g->repr.size (); i++)
         if (ov_signature (g->repr.get (i)) == sig) return g->repr.get (i);
      return nullptr;
   }
};

static void error_at (CmmBasic * where, string msg)
{
   error (msg, recallFileName (where->src_file), where->src_line, where->src_col);
}

/* typ funkce z typu ukazatele na funkci (i reference, typedef, const) */
static CmmFunctionDeclarator * function_type_of (CmmType * t)
{
   for (int guard = 0; t != nullptr && guard < 20; guard ++)
   {
      if (CmmFunctionDeclarator * f = t->toFunctionDeclarator ()) return f;
      CmmType * s = strip_type (t);
      if (s != nullptr && s != t) { t = s; continue; }
      if (CmmPointerDeclarator * p = t->toPointerDeclarator ()) { t = p->type_from; continue; }
      break;
   }
   return nullptr;
}

/* f nebo &f, kde f je funkce (jmeno, ne volani) */
static CmmSimpleName * function_value (CmmExpr * e)
{
   if (e == nullptr) return nullptr;
   if (e->kind == addrExpr) e = e->toUnaryExpr ()->param;
   if (CmmSimpleName * n = e != nullptr ? e->toSimpleName () : nullptr)
      if (CmmSimpleDecl * d = convSimpleDecl (n->item_decl))
         if (d->is_function || is_func_decl (d)) return n;
   return nullptr;
}

/* jmena, ktera nejsou hodnotou funkce: volana funkce (vybere call), jmeno v deklaratoru */
void OverloadCalls::mark_names (CmmBasic * b)
{
   if (CmmCallExpr * c = b->toCallExpr ())
   {
      CmmExpr * left = c->left;
      if (left == nullptr) return;
      if (left->toSimpleName () != nullptr) not_value.store (left->toSimpleName (), true);
      else if (CmmAccessExpr * acc = left->toAccessExpr ())
      {
         if (acc->field_name != nullptr) not_value.store (acc->field_name, true);
      }
      else if (CmmCompoundName * cn = left->toCompoundName ())
      {
         if (cn->right != nullptr) not_value.store (cn->right, true);
      }
   }
   else if (CmmSimpleDecl * d = b->toSimpleDecl ())
   {
      for (CmmDeclarator * dc = d->declarator; dc != nullptr; dc = dc->inner_declarator)
         if (CmmBasicDeclarator * bd = dc->toBasicDeclarator ())
         {
            CmmName * n = bd->qual_name;
            if (n != nullptr && n->toCompoundName () != nullptr) n = n->toCompoundName ()->right;
            if (n != nullptr) not_value.store (n, true);
         }
      // T * p = f; - varianta podle typu promenne
      if (d->init != nullptr && d->init->value != nullptr)
         if (CmmInitSimple * is = d->init->value->toInitSimple ())
            take_address (is->inner_expr, d->item_type);
   }
   else if (CmmBinaryExpr * be = b->toBinaryExpr ())
   {
      if (be->kind == assignExpr) take_address (be->right, be->left->item_type);   // p = f;
   }
}

/* f / &f pretizene funkce s cilovym typem ukazatele na funkci => varianta podle typu */
void OverloadCalls::take_address (CmmExpr * value, CmmType * target)
{
   CmmSimpleName * n = function_value (value);
   if (n == nullptr) return;
   CmmSimpleDecl * d = convSimpleDecl (n->item_decl);
   if (! set->group_of.contains (d)) return;
   OverloadGroup * g = set->group_of.get (d);
   if (g->repr.size () < 2 || g->fixed) return;
   CmmFunctionDeclarator * f = function_type_of (target);
   if (f == nullptr) return;   // cilovy typ neni ukazatel na funkci - zustane v pending
   CmmSimpleDecl * v = set->by_type (g, f);
   if (v == nullptr)
   {
      error_at (n, "No variant of overloaded function " + g->name + " matches the target type");
      return;
   }
   n->id = v->item_name;
   n->item_decl = v;
   n->item_type = v->item_type;
   targeted.store (n, true);
   pending.store (n, false);
}

/* argument f / &f pretizene funkce: varianta podle typu parametru volane funkce
   (qsort (a, n, s, cmp)) */
void OverloadCalls::address_args (CmmSimpleDecl * f, CmmCallExpr * c)
{
   if (params_of (f) == nullptr || c->param_list == nullptr) return;
   CmmItem * a = c->param_list->first;
   for (CmmItem * p = params_of (f)->first; p != nullptr && a != nullptr; p = p->next)
      if (CmmSimpleDecl * s = p->toSimpleDecl ())
      {
         if (is_void_param (s)) continue;
         if (CmmExpr * x = a->toExpr ()) take_address (x, s->item_type);
         a = a->next;
      }
}

/* f / &f pretizene funkce, u ktere se varianta nedala urcit */
void OverloadCalls::report_pending ()
{
   for (int i = 0; i < pending_list.size (); i++)
   {
      CmmSimpleName * n = pending_list.get (i);
      if (pending.get (n))
      {
         CmmSimpleDecl * d = convSimpleDecl (n->item_decl);
         string name = set->group_of.contains (d) ? set->group_of.get (d)->name : n->id;
         error_at (n, "Address of overloaded function " + name +
                      ": use it where the type of a function pointer selects one variant");
         return;
      }
   }
}

static CmmType * typed_cast (CmmType * t, CmmPtrSpecifierSect * ptr);
static void infer_arg_type (CmmExpr * e);

/* trida hodnoty: typ vyrazu, nebo T (x) - docasny objekt (typ zatim neurceny) */
static CmmClass * value_class (CmmExpr * e)
{
   if (e == nullptr) return nullptr;
   if (CmmClass * c = class_of_type (e->item_type)) return c;
   if (CmmCallExpr * call = e->toCallExpr ())
      if (call->left != nullptr && call->left->item_decl != nullptr)
         return call->left->item_decl->toClass ();
   return nullptr;
}

void OverloadCalls::visit (CmmBasic * b)
{
   if (b == nullptr) return;
   if (b->toTemplate () != nullptr) return;   // nerozvinuta sablona (typy parametru neznamy)
   mark_names (b);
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

   // f jako hodnota (&f, ukazatel na funkci): jmeno prejmenovane deklarace; u pretizene
   // funkce vybere variantu cilovy typ (take_address), jinak chyba (report_pending)
   if (CmmSimpleName * n = b->toSimpleName ())
      if (CmmSimpleDecl * d = convSimpleDecl (n->item_decl))
         if (set->group_of.contains (d) && (d->is_function || is_func_decl (d)) && ! targeted.contains (n))
         {
            OverloadGroup * g = set->group_of.get (d);
            if (g->repr.size () >= 2 && ! g->fixed && ! not_value.contains (n))
            {
               if (! pending.contains (n)) pending_list.add (n);
               pending.store (n, true);
            }
            if (n->id != d->item_name) n->id = d->item_name;
         }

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
            e->item_type = (rt != nullptr && ov_real_type (rt)) ? rt : lt;
            changed.store (e, true);
         }
      }
      else if (k == subexprExpr && e->item_type == nullptr && e->toSubexprExpr ()->param != nullptr &&
               e->toSubexprExpr ()->param->item_type != nullptr)
      {
         e->item_type = e->toSubexprExpr ()->param->item_type;   // (c ? a : b) jako argument
         changed.store (e, true);
      }
      else if (k == condExpr && e->item_type == nullptr && e->toAssignmentExpr () != nullptr)
      {
         // c ? string ("S") : name - objekt tridy v obou vetvich (jinak urci resolve_types)
         CmmAssignmentExpr * ce = e->toAssignmentExpr ();
         CmmClass * mc = value_class (ce->middle);
         CmmClass * rc = value_class (ce->right);
         if (mc != nullptr && mc == rc)
         {
            e->item_type = mc;
            changed.store (e, true);
         }
      }
      else if (k == castExpr && e->item_type == nullptr)
      {
         // (char) x jako argument: cilovy typ (resolve_types typuje az po vyberu varianty)
         CmmCastExpr * ce = e->toCastExpr ();
         CmmSubexprExpr * sub = ce->left != nullptr ? ce->left->toSubexprExpr () : nullptr;
         if (sub != nullptr && sub->param != nullptr)
            if (CmmType * t = spec_type (sub->param))
            {
               e->item_type = typed_cast (t, sub->ptr);
               changed.store (e, true);
            }
      }
   }
}

/* --lib-headers: f (...) where the name is bound to a function defined in the compiled source
   and a header of the library declares more functions of that name (qDrawPlainRect (p, x, y, w,
   h, ...) called in the definition of qDrawPlainRect (p, rect, ...)): the overload for these
   arguments - its definition in the source when there is one. (The group is fixed: the name
   stayed bound to the last definition, and the passes took its parameters for the arguments.) */
static CmmSimpleDecl * lib_header_overload (CmmSimpleDecl * d, CmmCallExpr * c)
{
   if (cmm_lib_main == "" || d == nullptr || ! d->is_function || d->template_decl != nullptr ||
       member_class (d) != nullptr || d->item_context == nullptr || cmm_lib_file (d->src_file))
      return d;
   CmmScope * sc = d->item_context;
   Sequence <CmmSimpleDecl *> cands;
   for (int k = 0; k < sc->item_list.size (); k ++)
      if (CmmSimpleDecl * o = convSimpleDecl (sc->item_list.get (k)))
         if (o->item_name == d->item_name && o->is_function && o->template_decl == nullptr && cmm_lib_file (o->src_file))
            cands.add (o);
   if (cands.size () < 2) return d;
   // and the functions that only the source declares (static inline int pick (bool, const QSize &)
   // of qdockwidget.cpp beside pick (Qt::Orientation, ...) of a header)
   int lib_count = cands.size ();
   for (int k = 0; k < sc->item_list.size (); k ++)
      if (CmmSimpleDecl * o = convSimpleDecl (sc->item_list.get (k)))
         if (o->item_name == d->item_name && o->is_function && o->template_decl == nullptr && ! cmm_lib_file (o->src_file))
         {
            bool known = false;
            for (int m = 0; m < cands.size () && ! known; m ++)
               if (ov_signature_k (cands.get (m)) == ov_signature_k (o)) known = m < lib_count || cands.get (m)->body == nullptr;
            if (! known) cands.add (o);
         }
   Sequence <CmmExpr *> args;
   for (CmmItem * a = c->param_list != nullptr ? c->param_list->first : nullptr; a != nullptr; a = a->next)
      if (CmmExpr * x = a->toExpr ())
         args.add (x);
   CmmSimpleDecl * sel = cpp_select (cands, args);
   if (sel == nullptr) return d;
   if (! cmm_lib_file (sel->src_file)) return sel;
   string sig = ov_signature_k (sel);
   for (int k = 0; k < sc->item_list.size (); k ++)
      if (CmmSimpleDecl * o = convSimpleDecl (sc->item_list.get (k)))
         if (o->item_name == d->item_name && o->is_function && o->template_decl == nullptr && ! cmm_lib_file (o->src_file) &&
             ov_signature_k (o) == sig)
            return o;
   return sel;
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
   if (d == nullptr || name == nullptr) return;
   if (left->toSimpleName () != nullptr)
   {
      CmmSimpleDecl * lo = lib_header_overload (d, c);
      if (lo != d) { d = lo; name->item_decl = lo; }
   }
   if (! set->group_of.contains (d)) { address_args (d, c); return; }
   OverloadGroup * g = set->group_of.get (d);
   if (g->repr.size () < 2 || g->fixed) { address_args (d, c); return; }   // extern "C++" (Qt), nahradni hlavicky - beze zmeny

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
   // argument bez typu (* (c ? &cm_t1 : &name) z podminenych docasnych objektu): typ jako
   // resolve_types (ExprTypes), ktery jinak bezi az po vyberu variant
   for (int i = 0; i < args.size (); i++)
      if (args.get (i)->item_type == nullptr)
         infer_arg_type (args.get (i));
   bool ambiguous = false;
   CmmSimpleDecl * best = set->best (g, args, want_const, ambiguous);
   if (cmm_sw.dbg_overload)
   {
      string dbg = g->name + " ->" + (best ? best->item_name : string ("none"));
      for (int i = 0; i < args.size (); i++) dbg += " [" + kind_to_str (args.get (i)->kind) + ":" + (args.get (i)->item_type != nullptr ? ov_code (args.get (i)->item_type, false) : string ("?")) + "]";
      info ("DBG ov " + dbg);
   }
   if (best == nullptr)
   {
      // jako SubrInfo stareho prevodniku Pascalu: u kazde varianty prvni argument, ktery nesedi
      string types = "";
      for (int i = 0; i < args.size (); i++)
      {
         CmmExpr * x = args.get (i);
         types += (i > 0 ? ", " : "") + (x->item_type != nullptr ? ov_type_text (x->item_type) : string ("?"));
      }
      string why = "";
      for (int k = 0; k < g->repr.size (); k++)
      {
         CmmSimpleDecl * v = g->repr.get (k);
         int req;
         int cnt = param_count (v, req);
         string sig = "";
         string reason = "";
         int inx = 0;
         if (params_of (v) != nullptr)
            for (CmmItem * p = params_of (v)->first; p != nullptr; p = p->next)
               if (CmmSimpleDecl * pd = p->toSimpleDecl ())
               {
                  if (is_void_param (pd)) continue;
                  string pt = ov_type_text (pd->item_type);
                  sig += (inx > 0 ? ", " : "") + pt;
                  if (reason == "" && inx < args.size () && ov_arg_score (pd->item_type, args.get (inx)) < 0)
                     reason = "argument " + IntToStr (inx + 1) + ": " + pt + " <- " +
                              (args.get (inx)->item_type != nullptr ? ov_type_text (args.get (inx)->item_type) : string ("?"));
                  inx ++;
               }
         if (args.size () < req || (args.size () > cnt && ! ov_has_dots (v)))
            reason = IntToStr (args.size ()) + " arguments, expected " + IntToStr (req == cnt ? cnt : req) +
                     (req == cnt ? "" : " to " + IntToStr (cnt));
         why += "; " + g->name + " (" + sig + "): " + reason;
      }
      error_at (c, "No variant of overloaded function " + g->name + " matches the arguments (" + types + ")" + why);
      return;
   }
   if (ambiguous)
   {
      error_at (c, "Call of overloaded function " + g->name + " is ambiguous");
      return;
   }

   if (CmmSimpleName * sn = name->toSimpleName ()) sn->id = best->item_name;
   name->item_decl = best;
   name->item_type = best->item_type;
   left->item_decl = best;
   left->item_type = best->item_type;
   address_args (best, c);
   if (best->item_type != nullptr)
      if (CmmFunctionDeclarator * f = best->item_type->toFunctionDeclarator ())
      {
         c->item_type = f->type_from;
         changed.store (c, true);
      }
}


/* pretizene funkce v parseru (bod 7.4 planu): skupiny z on_simple_item, vyber varianty v on_new_expr
   (viditelne deklarace jako v C++), jmena f__i a prepis jmen az po parsovani (parser_overloads_finish -
   jen deklarace a zapamatovana jmena, bez pruchodu stromem); pruchod overloads zrusen */
static OverloadSet * parser_ov = nullptr;
static OverloadCalls * parser_calls = nullptr;
static Sequence <CmmSimpleName *> * parser_fn_names = nullptr;   // jmena odkazujici na funkce

void parser_overloads_reset (string system_dir)
{
   parser_ov = new OverloadSet;
   if (system_dir != "") parser_ov->system_dirs.add (system_dir);
   parser_calls = new OverloadCalls;
   parser_calls->set = parser_ov;
   parser_fn_names = new Sequence <CmmSimpleName *>;
}

static bool parser_ov_ready ()
{
   if (parser_ov == nullptr) parser_overloads_reset ("");
   return true;
}

/* deklarace funkce (fixed: extern "C" / "C++"); jmena v deklaratoru nejsou hodnotou funkce;
   T * p = f; - varianta podle typu promenne */
void parser_overload_decl (CmmSimpleDecl * d, bool fixed)
{
   if (d == nullptr || ! parser_ov_ready ()) return;
   if (d->is_function || is_func_decl (d)) parser_ov->add_function (d, fixed);
   parser_calls->mark_names (d);
}

/* jmeno ve vyrazu (pozdeji id podle prejmenovane deklarace) */
void parser_overload_name (CmmSimpleName * n)
{
   if (n == nullptr || ! parser_ov_ready ()) return;
   parser_fn_names->add (n);
}

/* novy uzel vyrazu: volani (vyber varianty), p = f (varianta podle typu) */
void parser_overload_expr (CmmExpr * e, CmmSimpleDecl * cur_func)
{
   if (e == nullptr || ! parser_ov_ready ()) return;
   if (CmmCallExpr * c = e->toCallExpr ())
   {
      parser_calls->mark_names (c);
      // jmeno volane funkce (i vytvorene parserem - operator_add) pro prepis id
      CmmExpr * left = c->left;
      if (left != nullptr)
      {
         if (CmmSimpleName * sn = left->toSimpleName ()) parser_fn_names->add (sn);
         else if (CmmAccessExpr * acc = left->toAccessExpr ())
         {
            if (acc->field_name != nullptr && acc->field_name->toSimpleName () != nullptr)
               parser_fn_names->add (acc->field_name->toSimpleName ());
         }
         else if (CmmCompoundName * cn = left->toCompoundName ())
         {
            if (cn->right != nullptr && cn->right->toSimpleName () != nullptr)
               parser_fn_names->add (cn->right->toSimpleName ());
         }
      }
      parser_calls->cur_func = cur_func;
      parser_calls->call (c);
   }
   else if (CmmBinaryExpr * be = e->toBinaryExpr ())
   {
      if (be->kind == assignExpr) parser_calls->mark_names (be);
   }
   // c ? string ("S") : name - objekt tridy v obou vetvich (jako OverloadCalls::visit; jinak resolve_types)
   if (e->kind == condExpr && e->item_type == nullptr)
      if (CmmAssignmentExpr * ce = e->toAssignmentExpr ())
      {
         CmmClass * mc = value_class (ce->middle);
         CmmClass * rc = value_class (ce->right);
         if (mc != nullptr && mc == rc) e->item_type = mc;
      }
}

/* po parsovani: jmena f__i (jen deklarace), id jmen podle deklarace, f / &f bez cilu => chyba */
void parser_overloads_finish ()
{
   if (! parser_ov_ready ()) return;
   // jmena az ted: operatory, sablony metod ... hledaji metody podle item_name
   parser_ov->rename ();
   for (int i = 0; i < parser_fn_names->size (); i++)
   {
      CmmSimpleName * n = parser_fn_names->get (i);
      CmmSimpleDecl * d = convSimpleDecl (n->item_decl);
      if (d == nullptr || ! parser_ov->group_of.contains (d) || ! (d->is_function || is_func_decl (d))) continue;
      OverloadGroup * g = parser_ov->group_of.get (d);
      if (g->repr.size () >= 2 && ! g->fixed && ! parser_calls->not_value.contains (n) && ! parser_calls->targeted.contains (n))
      {
         if (! parser_calls->pending.contains (n)) parser_calls->pending_list.add (n);
         parser_calls->pending.store (n, true);
      }
      if (n->id != d->item_name) n->id = d->item_name;
   }
   parser_calls->report_pending ();
}

/* ======================================================================

   Typy vyrazu, ktere parser neurcil (drive infer_type v instr-asm.cc a type_of
   v basic.cc): (T) x a static_cast <T> (x) - cilovy typ, -x, ~x, ++x, (x) - typ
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
CmmSimpleDecl * field_by_name (CmmClass * cls, string name)   // also comp-lower.cc
{
   // (guard: the bases of an instance of a template of a library header can lead back to the
   // class - a base named by a typedef that the instance resolves to itself)
   CmmClass * start = cls;
   for (int guard = 0; cls != nullptr && guard < 64; guard ++, cls = base_class (cls))
   {
      if (guard > 0 && cls == start) break;
      if (cls->members != nullptr)
         for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
            if (CmmSimpleDecl * d = item->toSimpleDecl ())
               if (d->item_name == name && (is_field (d) || is_static_field (d)))
                  return d;
   }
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

/* typ jednoho vyrazu (i podvyrazu) - resolve_overloads pro argument bez typu */
static void infer_arg_type (CmmExpr * e)
{
   EnumNames enums;
   ExprTypes types;
   types.enums = &enums;
   types.visit (e);
}

/* operator op with nparams parameters declared in a class of a library header, or of the source
   with --lib-headers (cpp_header_kind), or in its bases */
static CmmSimpleDecl * lib_member_operator (CmmClass * cls, string op, int nparams)
{
   for (int guard = 0; cls != nullptr && guard < 20; guard ++)
   {
      if (cls->members == nullptr || ! cpp_header_kind (cls)) return nullptr;
      for (CmmItem * m = cls->members->first; m != nullptr; m = m->next)
         if (CmmSimpleDecl * f = m->toSimpleDecl ())
            if (f->is_function && cpp_decl_op (f) == op)
            {
               Sequence <CmmSimpleDecl *> params;
               cpp_params (f, params);
               if (params.size () == nparams) return f;
            }
      cls = complete_class (base_class (cls));
   }
   return nullptr;
}

void ExprTypes::infer (CmmExpr * e)
{
   CmmKind kind = e->kind;
   // a, b: the type of b (* (t.val = v, & t) of a compound literal in a branch of ?:, TempObjects)
   if (kind == commaExpr && e->item_type == nullptr &&
       cmm_c_source ())
      if (CmmBinaryExpr * cb = e->toBinaryExpr ())
         if (cb->right != nullptr) e->item_type = cb->right->item_type;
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
   if (kind == indexExpr && e->item_type == nullptr)
   {
      // a [i] with an object of a C++ class: the result of its operator [] (list [i].length ())
      CmmIndexExpr * ix = e->toIndexExpr ();
      CmmType * lt = ix->left != nullptr ? ix->left->item_type : nullptr;
      // (c ? "0123456789ABCDEF" : "0123456789abcdef") [n] (print_hex of ToaruOS), "abc" [n]: a
      // character - without a type the generator took an element of 8 bytes
      {
         CmmExpr * base = ix->left;
         while (base != nullptr && base->kind == subexprExpr) base = base->toSubexprExpr ()->param;
         bool text = base != nullptr && base->kind == stringValue;
         if (base != nullptr && base->kind == condExpr)
            if (CmmAssignmentExpr * ce = base->toAssignmentExpr ())
            {
               CmmExpr * m = ce->middle;
               CmmExpr * r = ce->right;
               while (m != nullptr && m->kind == subexprExpr) m = m->toSubexprExpr ()->param;
               while (r != nullptr && r->kind == subexprExpr) r = r->toSubexprExpr ()->param;
               text = m != nullptr && r != nullptr && m->kind == stringValue && r->kind == stringValue;
            }
         if (text)
         {
            static CmmSimpleType * char_type = nullptr;
            if (char_type == nullptr)
            {
               char_type = new CmmSimpleType;
               char_type->kind = simpleType;
               char_type->a_char = true;
            }
            e->item_type = char_type;
            return;
         }
      }
      // (also an operator of a base: list [i] of a QStringList is QList <QString>::operator [] -
      // without a type d << list [i] of qdumper.cpp was ambiguous)
      if (lt != nullptr && ! is_pointer_type (lt))
         if (CmmClass * cls = complete_class (class_of_type (lt)))
            if (CmmSimpleDecl * f = lib_member_operator (cls, "[]", 1))
               e->item_type = spec_type (decl_result_type (f));
      return;
   }
   if (kind == derefExpr && e->item_type == nullptr)
   {
      // *it with an object of a library class: the result of its operator * ((*it).name)
      CmmExpr * op = e->toDerefExpr ()->param;
      CmmType * ot = op != nullptr ? op->item_type : nullptr;
      if (ot != nullptr && ! is_pointer_type (ot))
      {
         string star = "*";
         CmmSimpleDecl * f = lib_member_operator (complete_class (class_of_type (ot)), star, 0);
         if (f != nullptr)
         {
            e->item_type = spec_type (decl_result_type (f));
            return;
         }
      }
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
         // p->x with an array p (typedef KrkLong krk_long [1]; of Kuroko, a parameter krk_long val): its element
         if (kind == ptrFieldExpr && cls == nullptr && is_array_type (t)) cls = complete_class (class_of_type (elem_type (t)));
         // p->x with an object p of a library class (QPointer <T>, an iterator): the class its
         // operator -> points to
         string arrow = "->";
         CmmSimpleDecl * af = nullptr;
         if (kind == ptrFieldExpr && t != nullptr && ! is_pointer_type (t))
            af = lib_member_operator (complete_class (class_of_type (t)), arrow, 0);
         if (af != nullptr)
            {
               CmmType * rt = spec_type (decl_result_type (af));
               CmmClass * pc = class_of_ptr (rt);
               if (pc == nullptr && rt != nullptr && rt->toPointerDeclarator () != nullptr)
                  pc = complete_class (class_of_type (spec_type (rt->toPointerDeclarator ()->type_from)));
               if (pc != nullptr) cls = pc;
            }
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
         CmmType * ts = m->type->type_spec;
         CmmType * t = spec_type (ts);
         if (ts != nullptr)
            if (CmmConstSpecifier * cs = ts->toConstSpecifier ())
            {
               // static_cast <const T *> (p): const of the resolved type
               CmmType * inner = spec_type (cs->type_spec);
               if (inner != nullptr && inner != cs->type_spec)
               {
                  CmmConstSpecifier * nc = new CmmConstSpecifier;
                  nc->kind = cs->kind;
                  nc->type_spec = inner;
                  t = nc;
               }
            }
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
   if (kind == dotMemberExpr || kind == arrowMemberExpr)
   {
      // x .* pm, p ->* pm with a pointer to a data member (declared as a pointer to the type of
      // the member, fix_member_pointer): the type of the member
      CmmBinaryExpr * mb = e->toBinaryExpr ();
      CmmType * rt = mb->right != nullptr ? strip_type (mb->right->item_type) : nullptr;
      if (rt != nullptr && rt->toPointerDeclarator () != nullptr && rt->toPointerDeclarator ()->type_from != nullptr &&
          strip_type (rt->toPointerDeclarator ()->type_from)->toFunctionDeclarator () == nullptr)
         e->item_type = rt->toPointerDeclarator ()->type_from;
      return;
   }
   if ((kind == addExpr || kind == subExpr) && e->item_type == nullptr && cmm_lib_main != "")
   {
      // it + n, it - n, it - other with an object of a library class: the result of its operator
      // (qSwap (* begin, * (begin + 1)) of qMerge: the type of the second argument was not known
      // and the call was bound to the last specialization of qSwap)
      CmmBinaryExpr * b = e->toBinaryExpr ();
      CmmType * lt = b->left != nullptr ? b->left->item_type : nullptr;
      if (lt != nullptr && ! is_pointer_type (lt) && ! is_array_type (lt))
      {
         CmmClass * rc = b->right != nullptr && b->right->item_type != nullptr && ! is_pointer_type (b->right->item_type) ?
                         class_of_type (b->right->item_type) : nullptr;
         string op = kind == addExpr ? "+" : "-";
         CmmSimpleDecl * found = nullptr;
         CmmClass * cls = complete_class (class_of_type (lt));
         for (int guard = 0; cls != nullptr && guard < 20 && found == nullptr; guard ++)
         {
            if (cls->members == nullptr || ! cpp_header_kind (cls)) break;
            for (CmmItem * m = cls->members->first; m != nullptr && found == nullptr; m = m->next)
               if (CmmSimpleDecl * f = m->toSimpleDecl ())
                  if (f->is_function && cpp_decl_op (f) == op)
                  {
                     Sequence <CmmSimpleDecl *> params;
                     cpp_params (f, params);
                     if (params.size () != 1) continue;
                     bool pc = params [0]->item_type != nullptr && ! is_pointer_type (params [0]->item_type) &&
                               class_of_type (params [0]->item_type) != nullptr;
                     if (pc == (rc != nullptr)) found = f;   // (it - n: operator- (int), it - other: operator- (iterator))
                  }
            cls = complete_class (base_class (cls));
         }
         if (found != nullptr)
         {
            e->item_type = spec_type (decl_result_type (found));
            return;
         }
      }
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
      // cela cisla: obvykle aritmeticke prevody C (type-rules.cc)
      CmmBinaryExpr * b = e->toBinaryExpr ();
      CmmType * t = binary_int_type (kind, b->left->item_type, b->right->item_type);
      if (t != nullptr)
      {
         e->item_type = t;
         return;
      }
   }
   if (kind == plusExpr || kind == minusExpr || kind == bitNotExpr)
   {
      // -x, ~x: povyseny typ operandu (~0u je unsigned, -c je int)
      CmmType * t = unary_int_type (e->toUnaryExpr ()->param->item_type);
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
      if (! is_real_type (e->item_type))
         if (CmmType * t = binary_real_type (b->left->item_type, b->right->item_type))
            e->item_type = t;
      return;
   }
   if (kind == condExpr)
   {
      CmmAssignmentExpr * c = e->toAssignmentExpr ();
      if (is_real_type (c->middle->item_type) && ! is_real_type (c->right->item_type)) e->item_type = c->middle->item_type;
      else if (is_real_type (c->right->item_type)) e->item_type = c->right->item_type;
      else if (e->item_type == nullptr) e->item_type = c->middle->item_type;
      if (e->item_type == nullptr) e->item_type = c->right->item_type;   // &cm_t1 bez typu : &name
      // c ? "text" : name (name tridy C-- s prevodnim konstruktorem): typ je trida, vetev bez
      // objektu se prevede (lower_cond_temps)
      CmmClass * mc = c->middle->item_type != nullptr && ! is_pointer_type (c->middle->item_type) ? class_of_type (c->middle->item_type) : nullptr;
      CmmClass * rc = c->right->item_type != nullptr && ! is_pointer_type (c->right->item_type) ? class_of_type (c->right->item_type) : nullptr;
      if (mc != nullptr && rc == nullptr && ! is_cpp_class (mc) && converting_ctor (mc) != nullptr) e->item_type = c->middle->item_type;
      if (rc != nullptr && mc == nullptr && ! is_cpp_class (rc) && converting_ctor (rc) != nullptr) e->item_type = c->right->item_type;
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
      // __cm_literal_object ((T) 0, ...): a compound literal of C99 (comp.cc compound_literal) is
      // of the type T - ((U) { .val = v }).dbl, AS_FLOATING of Kuroko: the member of U
      CmmCallExpr * lc = e->toCallExpr ();
      if (lc->left != nullptr && lc->left->kind == simpleName && lc->left->item_decl == nullptr &&
          lc->param_list != nullptr && lc->param_list->first != nullptr &&
          get_simple_name (lc->left) == "__cm_literal_object")
      {
         if (CmmCastExpr * ce = lc->param_list->first->toCastExpr ())
            if (CmmSubexprExpr * sub = ce->left != nullptr ? ce->left->toSubexprExpr () : nullptr)
               if (sub->param != nullptr && (sub->ptr == nullptr || sub->ptr->first == nullptr))
               {
                  CmmType * t = spec_type (sub->param);
                  if (t != nullptr && t->toPointerDeclarator () == nullptr) e->item_type = t;
               }
         return;
      }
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

/* typ jednoho noveho uzlu z hooku parseru (synove uz maji typ) - bod 7 planu: typy v parseru;
   polozky vyctu bez deklarace dohledava az resolve_types */
static EnumNames * parser_enums = nullptr;

void infer_expr_type (CmmExpr * e)
{
   if (e == nullptr || e->type_flag) return;
   if (parser_enums == nullptr) parser_enums = new EnumNames;
   ExprTypes types;
   types.enums = parser_enums;
   types.infer (e);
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
   v instr-asm.cc a basic.cc, default_param v c2c.cc a llvm-ir.cc)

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

/* kopie jednoduche implicitni hodnoty parametru (literal, -1, jmeno konstanty); nullptr = jina */
static CmmExpr * copy_default_value (CmmExpr * e)
{
   if (e == nullptr) return nullptr;
   CmmExpr * r = nullptr;
   if (CmmIntValue * v = e->toIntValue ()) { CmmIntValue * c = new CmmIntValue; c->value = v->value; r = c; }
   else if (CmmRealValue * v = e->toRealValue ()) { CmmRealValue * c = new CmmRealValue; c->value = v->value; r = c; }
   else if (CmmCharValue * v = e->toCharValue ()) { CmmCharValue * c = new CmmCharValue; c->value = v->value; r = c; }
   else if (CmmStringValue * v = e->toStringValue ())
   {
      if (v->cont != nullptr && v->cont->first != nullptr) return nullptr;   // "a" "b"
      CmmStringValue * c = new CmmStringValue;
      c->value = v->value;
      c->cont = new CmmStringCont;
      r = c;
   }
   else if (CmmSimpleName * v = e->toSimpleName ())
   {
      CmmSimpleName * c = new CmmSimpleName;
      c->id = v->id;
      c->item_decl = v->item_decl;
      parser_overload_name (c);   // f jako implicitni hodnota: id podle jmena funkce po parsovani
      r = c;
   }
   else if (e->kind == minusExpr && e->toUnaryExpr ()->param != nullptr && e->toUnaryExpr ()->param->kind == intValue)
   {
      CmmMinusExpr * c = new CmmMinusExpr;
      c->param = copy_default_value (e->toUnaryExpr ()->param);
      r = c;
   }
   if (r == nullptr) return nullptr;
   r->kind = e->kind;
   r->item_type = e->item_type;
   return r;
}

/* volani funkce C-- bez poslednich argumentu: jednoduche implicitni hodnoty se doplni do
   volani (f () => f (""), dal je to bezny argument - prevod na objekt, docasna promenna
   v miste volani); ostatni hodnoty pocitaji generatory (default_value) */
class DefaultArgs : public TreeIfc
{
public:
   int added;
   DefaultArgs () : added (0) { }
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
      if (CmmClass * cls = b->toClass ())
         if (cls->members != nullptr)
            for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
               visit (item);
      if (CmmCallExpr * c = b->toCallExpr ()) call (c);
   }
   void call (CmmCallExpr * c)
   {
      if (c->param_list == nullptr) return;
      CmmSimpleDecl * f = called_decl (c);
      if (f == nullptr || params_of (f) == nullptr || ov_has_dots (f)) return;
      CmmClass * cls = member_class (f);
      if (cls != nullptr && is_cpp_class (cls)) return;
      int n = 0;
      for (CmmItem * a = c->param_list->first; a != nullptr; a = a->next) n ++;
      int k = 0;
      for (CmmItem * p = params_of (f)->first; p != nullptr; p = p->next)
         if (CmmSimpleDecl * pd = p->toSimpleDecl ())
         {
            if (pd->item_name == "" || is_void_param (pd)) continue;
            if (k ++ < n) continue;
            CmmExpr * v = copy_default_value (simple_init (pd));
            if (v == nullptr) return;
            v->src_file = c->src_file; v->src_line = c->src_line; v->src_col = c->src_col;
            c->param_list->add (v);
            added ++;
         }
   }
};

/* implicitni hodnoty v parseru (bod 7.5 planu): deklarace teze funkce (trida, jmeno, signatura) si
   predaji hodnoty parametru pri cteni deklarace, volani dostane jednoduche hodnoty hned po vyberu
   varianty; pruchod defaults zrusen */
static Dictionary <string, Sequence <CmmSimpleDecl *> *> * parser_func_decls = nullptr;

void parser_defaults_reset ()
{
   parser_func_decls = new Dictionary <string, Sequence <CmmSimpleDecl *> *>;
}

void parser_defaults_decl (CmmSimpleDecl * d)
{
   if (d == nullptr || ! is_func_decl (d) || params_of (d) == nullptr) return;
   if (parser_func_decls == nullptr) parser_defaults_reset ();
   CmmClass * cls = member_class (d);
   string key = (cls != nullptr ? cls->item_name : string ("")) + "::" + d->item_name + ov_signature (d);
   Sequence <CmmSimpleDecl *> * group = parser_func_decls->contains (key) ? parser_func_decls->get (key) : nullptr;
   if (group == nullptr)
   {
      group = new Sequence <CmmSimpleDecl *>;
      parser_func_decls->store (key, group);
   }
   group->add (d);
   if (group->size () < 2) return;
   int req;
   int cnt = param_count (group->get (0), req);
   for (int i = 0; i < cnt; i++)
   {
      CmmInitializer * init = nullptr;
      for (int k = 0; k < group->size () && init == nullptr; k++)
      {
         CmmSimpleDecl * p = nth_param (group->get (k), i);
         if (p != nullptr && p->init != nullptr) init = p->init;
      }
      if (init == nullptr) continue;
      for (int k = 0; k < group->size (); k++)
      {
         CmmSimpleDecl * p = nth_param (group->get (k), i);
         if (p != nullptr && p->init == nullptr) p->init = init;
      }
   }
}

void parser_defaults_call (CmmCallExpr * c)
{
   CmmSimpleDecl * f = c != nullptr ? called_decl (c) : nullptr;
   if (f == nullptr || f->template_decl != nullptr) return;   // vzor funkcni sablony - az instance
   DefaultArgs args;
   args.call (c);
}


/* ======================================================================

   Tridy C++ (Qt): vyber pretizene funkce a operatoru (cpp-common.cc) pro kazde
   volani a operator - jednou, v kontextu tridy (implicitni this ve tride odvozene
   od Qt); vysledek je v uzlu (cpp_state, cpp_func, cpp_member) a typ vyrazu je typ
   vysledku vybrane funkce. Generatory (c2c-cpp.cc, instr-asm-cpp.inc,
   llvm-ir-cpp.inc, basic-cpp.inc) vyber jen ctou.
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
            bool save_const = cpp_current_const;
            if (d->method_implementation || member_class (d) != nullptr) cpp_current_class = member_class (d);
            cpp_current_const = cpp_const_method (d);
            b->subitems (this);   // inicializacni seznam konstruktoru, parametry
            visit (d->body);
            cpp_current_class = save;
            cpp_current_const = save_const;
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

/* importovane tridy C++ v parseru (bod 7.13 planu): tridy z extern "C++" po jeho precteni, vyber
   funkce a operatoru u noveho uzlu (jako CppCalls); pruchod cpp zrusen */
void parser_cpp_extern (CmmExtern * ext)
{
   if (! cmm_import_classes || ext == nullptr || ext->members == nullptr) return;
   if (ext->language == "C++" || ext->language == "\"C++\"") cpp_collect_items_common (ext->members);
}

void parser_cpp_node (CmmExpr * e, CmmSimpleDecl * func, CmmClass * cls)
{
   if (! cmm_import_classes || cpp_classes.size () == 0 || e == nullptr) return;
   CmmClass * save = cpp_current_class;
   cpp_current_class = func != nullptr && (func->method_implementation || member_class (func) != nullptr) ? member_class (func) : cls;
   bool save_const = cpp_current_const;
   cpp_current_const = cpp_const_method (func);
   if (CmmBinaryExpr * oe = cpp_lib_operator_expr (e->toCallExpr ()))
   {
      // operator == (a, b): the operator of the expression a == b - its type, its body on demand
      bool member = false;
      if (CmmSimpleDecl * f = cpp_resolve_op_common (oe, member))
      {
         if (CmmType * rt = decl_result_type (f)) e->item_type = rt;
         if (func != nullptr && cmm_lib_main != "") cmm_lib_wanted.add (f);
         if (cmm_app_track && f->item_unit != 0) cmm_app_use (f->item_unit);   // cmm --dcl: the function that was selected
      }
   }
   else if (CmmExpr * moved = cpp_lib_move_arg (e))
   {
      if (moved->item_type != nullptr) e->item_type = moved->item_type;   // std::move (x): the object x
   }
   else if (CmmCallExpr * call = e->toCallExpr ())
   {
      if (CmmSimpleDecl * f = cpp_resolve_common (call))
      {
         if (CmmType * rt = decl_result_type (f)) call->item_type = rt;
         if (func != nullptr && cmm_lib_main != "") cmm_lib_wanted.add (f);   // its body, when a header has it (comp.cc lib_lazy_run)
         if (cmm_app_track && f->item_unit != 0) cmm_app_use (f->item_unit);   // cmm --dcl: the function that was selected
      }
   }
   else if (CmmBinaryExpr * be = e->toBinaryExpr ())
   {
      if (cpp_kind_op (be->kind) != "")
      {
         bool member = false;
         if (CmmSimpleDecl * f = cpp_resolve_op_common (be, member))
         {
            if (CmmType * rt = decl_result_type (f)) be->item_type = rt;
            if (func != nullptr && cmm_lib_main != "") cmm_lib_wanted.add (f);
            if (cmm_app_track && f->item_unit != 0) cmm_app_use (f->item_unit);   // cmm --dcl: the function that was selected
         }
      }
   }
   else if (e->kind == minusExpr || e->kind == plusExpr || e->kind == bitNotExpr)
   {
      // - point: the operator - (const QPoint &) of a header - its body on demand (lib_lazy_run)
      if (func != nullptr && cmm_lib_main != "")
         if (CmmExpr * uc = cpp_unary_call (e))
            if (CmmCallExpr * c = uc->toCallExpr ())
               if (c->cpp_func != nullptr) cmm_lib_wanted.add (c->cpp_func);
   }
   cpp_current_const = save_const;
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

/* trida C-- s konstruktory (ne std::string, trida C++) */
static CmmClass * ctor_class_of (CmmType * type)
{
   CmmClass * cls = class_of_type (type);
   if (cls == nullptr || is_cpp_class (cls)) return nullptr;
   Sequence <CmmSimpleDecl *> ctors;
   constructors (cls, ctors);
   return ctors.size () > 0 ? cls : nullptr;
}

static void ref_cond_decl (CmmSimpleDecl * d);
static void ref_cond_node (CmmBasic * b, bool ref_result);

class CtorSites : public TreeIfc
{
public:
   CmmClass * cur_class;
   bool in_head;   // parametry funkce (implicitni hodnota string s = "x" zustava)
   bool with_copy;   // copy_ctor_node at each node after its children, before its constructors
                     // (lower_ctors_decl - one walk for copy-ctors and ctors); not in a template
   bool with_ref;    // c ? a : b as an l-value (RefConds) at each node before its parts
   bool ref_on;      //   not in the head of a function with a body
   bool ref_result;  //   the body of a function that returns a reference
   CmmBasic * skip_body;   // the body of the function: its statements are visited one by one (lower_ctors_stat)
   bool ref_after;   // c ? a : b as an l-value at a node after its parts and after copy_ctor_node (lower_ctors_stat)
   CtorSites () : cur_class (nullptr), in_head (false), with_copy (false), with_ref (false), ref_on (true), ref_result (false),
                  skip_body (nullptr), ref_after (false) { }
   void add (string name, CmmBasic * value) override { visit (value); }
   void site (CmmClass * cls, Sequence <CmmExpr *> & args)
   {
      if (cls != nullptr) find_ctor (cls, args.size (), & args);
   }
   void visit (CmmBasic * b)
   {
      if (b == nullptr) return;
      if (b == skip_body) return;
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
      bool s_copy = with_copy;
      if (b->toTemplate () != nullptr) with_copy = false;   // (copy-ctors did not go into a template)
      if (CmmSimpleDecl * d = b->toSimpleDecl ())
      {
         if (d->body != nullptr || d->is_constructor)
         {
            CmmClass * save = cur_class;
            if (d->method_implementation || member_class (d) != nullptr) cur_class = member_class (d);
            bool s_ref_on = ref_on;
            bool s_ref_result = ref_result;
            if (d->body != nullptr) ref_on = false;   // (RefConds went only through the body)
            in_head = true;
            b->subitems (this);   // inicializacni seznam konstruktoru (a parametry)
            in_head = false;
            ref_on = s_ref_on;
            if (d->body != nullptr) ref_result = (d->is_function || is_func_decl (d)) && returns_ref (d);
            visit (d->body);
            ref_result = s_ref_result;
            cur_class = save;
            if (with_copy) copy_ctor_node (d);
            with_copy = s_copy;
            return;
         }
         if (with_ref && ref_on && ! ref_after) ref_cond_decl (d);
         if (with_copy)
         {
            // (one walk: the children first, then T w (v) => T w = v of the declaration, then
            //  its constructor - as when copy-ctors went through the whole function before)
            bool proto = is_func_decl (d) || d->is_function;
            bool s_head = in_head;
            if (proto) in_head = true;
            b->subitems (this);
            in_head = s_head;
            copy_ctor_node (d);
            if (with_ref && ref_on && ref_after) ref_cond_decl (d);
            variable (d);
            with_copy = s_copy;
            return;
         }
         variable (d);
         if (is_func_decl (d) || d->is_function)
         {
            in_head = true;   // prototyp: parametry
            b->subitems (this);
            in_head = false;
            with_copy = s_copy;
            return;
         }
      }
      if (with_ref && ref_on && ! ref_after) ref_cond_node (b, ref_result);
      b->subitems (this);
      if (with_copy) copy_ctor_node (b);
      if (with_ref && ref_on && ref_after) ref_cond_node (b, ref_result);
      with_copy = s_copy;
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
         if (class_of_type (t) != nullptr || is_array_type (t)) return;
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

/* the constructors chosen at the places of construction of one declaration (a function with
   its head, a variable, a prototype, a template) - cmm-passes.cc; cls: the class the declaration
   is a member of (the bases and fields of the initializer list of a constructor) */
void resolve_ctors_decl (CmmBasic * decl, CmmClass * cls)
{
   if (decl == nullptr) return;
   CtorSites sites;
   sites.cur_class = cls;
   sites.visit (decl);
}

/* the same with c ? a : b as an l-value (RefConds) at each node before its parts, and with
   T w (v) => T w = v and T (v) => v of an implicit copy constructor (copy_ctor_node) at each
   node before its constructors: one walk in place of three */
void lower_ctors_decl (CmmBasic * decl, CmmClass * cls)
{
   if (decl == nullptr) return;
   CtorSites sites;
   sites.cur_class = cls;
   sites.with_copy = true;
   sites.with_ref = true;
   sites.visit (decl);
}

/* The same for a function whose body is lowered statement by statement (the walk of
   lower_body_function, docs/options-and-classes-plan.md B3 step 3): lower_ctors_head for the
   head (the parameters, the initializer list of a constructor), lower_ctors_stat for one
   statement of the body without the statements inside it. */
void lower_ctors_head (CmmSimpleDecl * f, CmmClass * cls)
{
   if (f == nullptr) return;
   CtorSites sites;
   sites.cur_class = cls;
   sites.with_copy = true;
   sites.with_ref = true;
   sites.skip_body = f->body;
   sites.visit (f);
}

/* s: a statement of the body of f (cls as for lower_ctors_decl). One visit. The walk over a
   whole function went over its body twice - with the head (as a part of the declaration: only
   T (v) => v and the constructors) and then as the body, with c ? a : b as an l-value at each
   node before its parts; so every T (v) => v was done before any c ? a : b was looked for
   (f (T (c ? a : b)) for a reference parameter). Here a node does c ? a : b after its parts
   and after its T (v) => v (ref_after), which gives the same in one visit. */
void lower_ctors_stat (CmmBasic * s, CmmSimpleDecl * f, CmmClass * cls)
{
   if (s == nullptr || f == nullptr) return;
   CtorSites sites;
   sites.cur_class = cls;
   if (f->method_implementation || member_class (f) != nullptr) sites.cur_class = member_class (f);
   sites.with_copy = true;
   sites.with_ref = true;
   sites.ref_after = true;
   sites.ref_result = (f->is_function || is_func_decl (f)) && returns_ref (f);
   sites.visit (s);
}

/* a pattern of a template: c ? a : b and the constructors, no copy-ctors (as before) */
void lower_pattern_decl (CmmBasic * decl)
{
   if (decl == nullptr) return;
   CtorSites sites;
   sites.with_ref = true;
   sites.visit (decl);
}

/* the implicit construction of a class (bases without an initializer, fields, T x;) - the
   members are declarations of their own (resolve_ctors_decl) */
void resolve_ctors_class (CmmClass * cls)
{
   if (cls == nullptr) return;
   CtorSites sites;
   Sequence <CmmExpr *> none;
   sites.site (ctor_class_of (cls), none);
}

/* ======================================================================

   Docasne objekty trid C-- ve vyrazech (T (args)): skryta promenna v novem bloku
   kolem prikazu - r = P (6); => { P cm_t1 (6); r = cm_t1; }, return P (i); =>
   { P cm_t1 (i); return cm_t1; } - destruktor hned po prikazu (konec celeho vyrazu
   v C++); T x = T (a); => T x (a); v deklaraci s jinym docasnym objektem se
   promenna vlozi pred deklaraci (zivot do konce bloku). Nevyhodnocovane casti
   (?:, prava strana && a ||) a podminky cyklu se neprepisuji.
   cmm_main.cc pred resolve_overloads (T (a).m () - pretizena
   metoda), resolve_types a resolve_ctors

   ====================================================================== */

/* docasny objekt T (args) tridy C-- (ne C++, std::string) */
static CmmClass * temp_class (CmmExpr * e)
{
   CmmCallExpr * call = e != nullptr ? e->toCallExpr () : nullptr;
   if (call == nullptr || call->left == nullptr) return nullptr;
   if (call->left->kind != simpleName && call->left->kind != compoundName) return nullptr;
   CmmClass * cls = complete_class (convClass (call->left->item_decl));
   if (cls == nullptr || is_cpp_class (cls)) return nullptr;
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
   if (cls == nullptr || is_cpp_class (cls)) return nullptr;
   return cls;
}

static int temp_counter = 0;   // cislovani skrytych promennych cm_tN pres vsechny pruchody resolve_temps

#include "temp-objects.h"   // class TempObjects

/* ---- methods of TempObjects ---- */

// promenne pro prave zpracovavany prikaz
TempObjects::TempObjects ()
: counter (temp_counter), cond_depth (0)
{ }

TempObjects::~TempObjects ()
{ temp_counter = counter; }

/* T cm_tN (args); */
CmmSimpleDecl * TempObjects::temp_var (CmmClass * cls, CmmCallExpr * call)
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

/* f (21) pro f (const int & a): argument, ktery neni l-hodnota, do skryte promenne
   (int cm_tN = 21;) - generatory predavaji adresu (c2c & (21) nejde) */
/* skryta promenna typu t (T cm_tN, T * cm_tN - deklarator pro kazdou uroven *; trida,
   vycet: jmeno typu); nullptr = typ neumi */
CmmSimpleDecl * typed_decl (string name, CmmType * t, CmmBasic * where)
{
   CmmSimpleDecl * d = new CmmSimpleDecl;
   d->item_name = name;
   d->item_type = t;
   d->src_file = where->src_file; d->src_line = where->src_line; d->src_col = where->src_col;
   CmmBasicDeclarator * bd = new CmmBasicDeclarator;
   CmmSimpleName * qn = new CmmSimpleName;
   qn->id = name;
   bd->qual_name = qn;
   // typ promenne: T cm_tN, u ukazatele T * cm_tN (deklarator pro kazdou uroven *)
   CmmDeclarator * outer = bd;
   CmmType * base = t;
   while (base != nullptr && base->toPointerDeclarator () != nullptr)
   {
      CmmPointerDeclarator * pd2 = new CmmPointerDeclarator;
      pd2->kind = pointerDeclarator;
      pd2->cv_spec = new CmmCvSpecifier;   // tisk deklaratoru (send_cv_specifier_list)
      pd2->type_from = base->toPointerDeclarator ()->type_from;
      pd2->inner_declarator = outer;
      outer = pd2;
      base = base->toPointerDeclarator ()->type_from;
   }
   d->type_spec = base != nullptr ? base->toExpr () : nullptr;
   if (d->type_spec == nullptr && base != nullptr && (base->toClass () != nullptr || base->toEnum () != nullptr))
   {
      // trida nebo vycet (Color cm_tN = blue): jmeno typu
      CmmDecl * bd2 = base->toDecl ();
      CmmSimpleName * ts = new CmmSimpleName;
      ts->id = bd2->item_name;
      ts->item_decl = bd2;
      ts->item_type = base;
      ts->type_flag = true;
      d->type_spec = ts;
   }
   if (d->type_spec == nullptr) return nullptr;
   d->declarator = outer;
   return d;
}

void TempObjects::ref_args (CmmCallExpr * call)
{
   CmmSimpleDecl * f = called_decl (call);
   CmmItemSect * params = f != nullptr ? params_of (f) : nullptr;
   if (params == nullptr || call->param_list == nullptr) return;
   CmmItem * p = params->first;
   int inx = 0;
   for (CmmItem * a = call->param_list->first; a != nullptr && p != nullptr; a = a->next, p = p->next)
   {
      CmmSimpleDecl * pd = p->toSimpleDecl ();
      CmmExpr * x = a->toExpr ();
      inx ++;
      if (pd == nullptr || x == nullptr || pd->item_type == nullptr) continue;
      if (pd->item_type->toReferenceDeclarator () == nullptr) continue;
      CmmType * t = strip_type (pd->item_type);
      if (t == nullptr) continue;
      // reference bez const (int & x): argument musi byt promenna (C++; drive docasna promenna
      // cm_tN - zmena parametru se ztratila); check_types (comp-lower.cc), docs/language-limits.md
      // (ne reference na ukazatel: sablona const T & s T = Item * je Item * & - TplExpander
      //  vynecha const, parser nezna Item * const &)
      if (! lvalue (x) && ! const_type (pd->item_type) && ! cpp_is_function (f) &&
          t->toPointerDeclarator () == nullptr)
         error ("Incompatible argument " + IntToStr (inx) + " of " + cm_source_name (f) + ": parameter " +
                pd->item_name + ": a variable is required (reference)",
                recallFileName (x->src_file), x->src_line, x->src_col);
      if (lvalue (x))
      {
         // l-hodnota jineho typu nez parametr: jako v C++ docasna promenna typu parametru
         // (CmmNamespace * ns pro CmmScope * const &, char * pro const string &)
         CmmType * at = strip_type (x->item_type);
         bool other = false;
         if (at != nullptr && t->toPointerDeclarator () != nullptr && at->toPointerDeclarator () != nullptr)
         {
            CmmClass * pc = class_of_ptr (t);
            CmmClass * ac = class_of_ptr (at);
            other = pc != nullptr && ac != nullptr && pc != ac;
         }
         else if (at != nullptr)
         {
            // a number of another type (int for const long &): C++ makes a temporary of the
            // type of the parameter - the address of the int would be read as a long
            CmmType * ps = ov_strip (t);
            CmmType * as = ov_strip (at);
            if (ps != nullptr && as != nullptr && ps->toSimpleType () != nullptr && as->toSimpleType () != nullptr &&
                ! ps->toSimpleType ()->a_void && ! as->toSimpleType ()->a_void)
               other = ov_code (ps, false) != ov_code (as, false);
         }
         if (! other) continue;
      }
      bool scalar = (t->toSimpleType () != nullptr && ! t->toSimpleType ()->a_void) || t->toEnum () != nullptr;
      if (! scalar && (t->kind == simpleName || t->kind == compoundName))
      {
         CmmType * st = ov_strip (t);
         scalar = st != nullptr && (st->toEnum () != nullptr || st->toSimpleType () != nullptr);
      }
      bool ptr_t = t->toPointerDeclarator () != nullptr;   // s.add (new X), s.add (nullptr) (Sequence <X *>)
      if (! scalar && ! ptr_t)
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
      CmmSimpleDecl * d = typed_decl ("cm_t" + IntToStr (counter), t, x);
      if (d == nullptr) { counter --; continue; }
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

/* the values of a compound literal (the arguments of __cm_literal_object from the index first;
   a list in the list is the call __cm_list (...)) as an initializer list */
CmmInitList * TempObjects::literal_list (Sequence <CmmExpr *> & args, int first)
{
   CmmInitList * values = new CmmInitList;
   values->kind = initList;
   for (int k = first; k < args.size (); k ++)
   {
      CmmExpr * x = args.get (k);
      CmmCallExpr * c = x->toCallExpr ();
      if (c != nullptr && c->left != nullptr && c->left->kind == simpleName && c->left->item_decl == nullptr &&
          get_simple_name (c->left) == "__cm_list")
      {
         Sequence <CmmExpr *> inner;
         if (c->param_list != nullptr)
            for (CmmItem * a = c->param_list->first; a != nullptr; a = a->next)
               if (CmmExpr * ax = a->toExpr ()) inner.add (ax);
         values->add (literal_list (inner, 0));
         continue;
      }
      // __cm_desig ("name", value): .name = value of C99 (comp.cc compound_literal) - the value
      // with the name of its member (cmm_init_field, as an initializer { .name = value })
      if (c != nullptr && c->left != nullptr && c->left->kind == simpleName && c->left->item_decl == nullptr &&
          get_simple_name (c->left) == "__cm_desig" && c->param_list != nullptr && c->param_list->first != nullptr &&
          c->param_list->first->next != nullptr)
      {
         CmmStringValue * nm = c->param_list->first->toStringValue ();
         CmmExpr * value = c->param_list->first->next->toExpr ();
         string field = nm != nullptr ? nm->value : string ("");
         if (field.length () >= 2 && field [0] == '"') field = field.substr (1, field.length () - 2);   // ("name")
         CmmInitItem * item = nullptr;
         CmmCallExpr * vc = value != nullptr ? value->toCallExpr () : nullptr;
         if (vc != nullptr && vc->left != nullptr && vc->left->kind == simpleName && vc->left->item_decl == nullptr &&
             get_simple_name (vc->left) == "__cm_list")
         {
            Sequence <CmmExpr *> inner;
            if (vc->param_list != nullptr)
               for (CmmItem * a = vc->param_list->first; a != nullptr; a = a->next)
                  if (CmmExpr * ax = a->toExpr ()) inner.add (ax);
            item = literal_list (inner, 0);
         }
         else if (value != nullptr)
         {
            value->remove ();
            CmmInitSimple * v = new CmmInitSimple;
            v->kind = initSimple;
            v->inner_expr = value;
            item = v;
         }
         if (item != nullptr)
         {
            values->add (item);
            if (field != "") cmm_init_field.store (item, field);
         }
         continue;
      }
      x->remove ();
      CmmInitSimple * v = new CmmInitSimple;
      v->kind = initSimple;
      v->inner_expr = x;
      values->add (v);
   }
   return values;
}

/* jmeno promenne misto docasneho objektu */
CmmExpr * TempObjects::temp_name (CmmSimpleDecl * d, CmmExpr * old)
{
   CmmSimpleName * n = new CmmSimpleName;
   n->id = d->item_name;
   n->item_decl = d;
   n->item_type = d->item_type;
   n->src_file = old->src_file; n->src_line = old->src_line; n->src_col = old->src_col;
   return n;
}

/* vyraz e: docasne objekty (i vnorene - nejdriv argumenty) nahradit jmeny promennych */
CmmExpr * TempObjects::expr (CmmExpr * e)
{
   if (e == nullptr) return e;
   if (CmmCallExpr * call = e->toCallExpr ())
   {
      call->left = expr (call->left);
      list (call->param_list);
      // __cm_literal_object ((T) 0, a, b): a compound literal of C99 (comp.cc compound_literal) -
      // the hidden variable T cm_tN = { a, b }; before the statement, its name in the place of the call
      if (call->left != nullptr && call->left->kind == simpleName && call->left->item_decl == nullptr && call->param_list != nullptr &&
          get_simple_name (call->left) == "__cm_literal_object")
      {
         // (an array, __cm_literal_array: a place in the frame, filled where the value is asked -
         // the generator, instr-asm.cc; it can stand in a condition of a loop or after ||)
         bool array = false;
         Sequence <CmmExpr *> args;
         for (CmmItem * a = call->param_list->first; a != nullptr; a = a->next)
            if (CmmExpr * x = a->toExpr ()) args.add (x);
         CmmType * t = nullptr;
         CmmExpr * type_name = nullptr;
         if (args.size () > 0)
            if (CmmCastExpr * ce = args.get (0)->toCastExpr ())
               if (CmmSubexprExpr * sub = ce->left != nullptr ? ce->left->toSubexprExpr () : nullptr)
                  if (sub->param != nullptr && (sub->ptr == nullptr || sub->ptr->first == nullptr))
                  {
                     type_name = sub->param;
                     t = spec_type (sub->param);
                  }
         if (t == nullptr || t->toPointerDeclarator () != nullptr)
            error ("Compound literal: the type is not supported (the name of a type)",
                   recallFileName (call->src_file), call->src_line, call->src_col);
         // T cm_tN = { ... }; with the name of the type as it was written (a struct, a typedef of
         // an array - gfx_matrix_t is double [2][3])
         counter ++;
         CmmSimpleDecl * d = new CmmSimpleDecl;
         d->item_name = "cm_t" + IntToStr (counter);
         d->item_type = t;
         d->src_file = call->src_file; d->src_line = call->src_line; d->src_col = call->src_col;
         d->type_spec = type_name;
         CmmBasicDeclarator * bd = new CmmBasicDeclarator;
         CmmSimpleName * qn = new CmmSimpleName;
         qn->id = d->item_name;
         bd->qual_name = qn;
         d->declarator = bd;
         CmmInitList * values = literal_list (args, 1);
         CmmInitializer * init = new CmmInitializer;
         if (cond_depth > 0) return cond_literal (d, values, init, call);
         init->value = values;
         d->init = init;
         pending.add (d);
         return temp_name (d, call);
      }
      if (cond_depth > 0) return e;   // (a branch of ?:, after && ||: only compound literals)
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
      if (acc->left == old && acc->kind == fieldExpr && inner != nullptr && cond_depth == 0)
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
   // --lib-headers: new QRegExpPrivate (QRegExpEngineKey (pattern, syntax, cs)) of qregexp.cpp -
   // a temporary object among the arguments of the constructor
   if (e->kind == newExpr && cmm_lib_main != "" && cond_depth == 0)
      if (CmmNewExpr * n = e->toNewExpr ())
         if (n->init_list != nullptr) list (n->init_list);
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
      else if (cmm_c_source ())
      {
         // (a source of C: the compound literals there, evaluated in their place - cond_literal)
         cond_depth ++;
         b->right = expr (b->right);
         if (CmmAssignmentExpr * ce = e->kind == condExpr ? e->toAssignmentExpr () : nullptr)
            if (ce->middle != nullptr && ! cmm_elvis.contains (ce)) ce->middle = expr (ce->middle);
         cond_depth --;
      }
      return e;
   }
   return e;
}

void TempObjects::list (CmmItemSect * items)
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
CmmItem * TempObjects::wrap (CmmItem * stat)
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
CmmItem * TempObjects::stat (CmmItem * s, bool in_list)
{
   CmmItem * r = stat_inner (s, in_list);
   if (r != s && ! in_list && r->toCompoundStat () != nullptr && s->toSimpleDecl () == nullptr)
      r->toCompoundStat ()->body->add (s);
   return r;
}

CmmItem * TempObjects::stat_inner (CmmItem * s, bool in_list)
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
      decl_value (d);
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
   if (CmmTempInitStat * t = s->toTempInitStat ())
   {
      // lower_cond_temps: vetev c ? A : B - docasne objekty v hodnote (f (T (1)))
      CmmSimpleDecl * d = t->from;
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
      if (CmmSimpleDecl * d = i->cond != nullptr ? i->cond->toSimpleDecl () : nullptr)
         return cond_decl (s, d, i->cond);
      CmmSimpleStat * cs = i->cond != nullptr ? i->cond->toSimpleStat () : nullptr;
      if (cs == nullptr) return s;
      return cond_value (s, cs, nullptr);
   }
   if (CmmWhileStat * w = s->toWhileStat ()) { w->body = stat (w->body, false); return s; }
   if (CmmDoStat * d = s->toDoStat ()) { d->body = stat (d->body, false); return s; }
   if (CmmForStat * f = s->toForStat ()) { f->body = stat (f->body, false); return s; }
   if (CmmSwitchStat * sw = s->toSwitchStat ())
   {
      sw->body = stat (sw->body, false);
      if (CmmSimpleDecl * d = sw->cond != nullptr ? sw->cond->toSimpleDecl () : nullptr)
         return cond_decl (s, d, sw->cond);
      // switch (f (T (x))): as the condition of if, the variable of the type of the value
      CmmSimpleStat * cs = sw->cond != nullptr ? sw->cond->toSimpleStat () : nullptr;
      if (cs == nullptr || cs->inner_expr == nullptr || cs->inner_expr->item_type == nullptr) return s;
      return cond_value (s, cs, strip_type (cs->inner_expr->item_type));
   }
   return s;
}

/* the temporary objects of the condition of if or switch (cs) are destroyed at once after it
   (before the body):  { bool cm_cN; { T cm_t (...); cm_cN = condition; } if (cm_cN) ... }
   type: the type of cm_cN (nullptr: bool, the condition of if) */
CmmItem * TempObjects::cond_value (CmmItem * s, CmmSimpleStat * cs, CmmType * type)
{
   cs->inner_expr = expr (cs->inner_expr);
   if (pending.size () == 0) return s;
   counter ++;
   string cname = "cm_c" + IntToStr (counter);
   CmmSimpleDecl * cv = nullptr;
   CmmType * vt = type;
   if (type != nullptr)
   {
      cv = typed_decl (cname, type, s);
      if (cv == nullptr) { counter --; pending.clear (); return s; }
   }
   else
   {
      cv = new CmmSimpleDecl;
      cv->item_name = cname;
      cv->src_file = s->src_file; cv->src_line = s->src_line; cv->src_col = s->src_col;
      CmmSimpleType * bt = new CmmSimpleType;
      bt->kind = simpleType;
      bt->a_bool = true;
      cv->type_spec = bt;
      cv->item_type = bt;
      vt = bt;
      CmmBasicDeclarator * bd = new CmmBasicDeclarator;
      CmmSimpleName * qn = new CmmSimpleName;
      qn->id = cname;
      bd->qual_name = qn;
      cv->declarator = bd;
   }
   CmmAssignmentExpr * as = new CmmAssignmentExpr;
   as->kind = assignExpr;
   as->left = temp_name (cv, cs->inner_expr);
   as->right = cs->inner_expr;
   as->item_type = vt;
   CmmSimpleStat * st = new CmmSimpleStat;
   st->inner_expr = as;
   st->src_file = s->src_file; st->src_line = s->src_line; st->src_col = s->src_col;
   CmmItem * inner = wrap (st);   // { T cm_t (...); cm_cN = condition; }
   inner->toCompoundStat ()->body->add (st);
   cs->inner_expr = temp_name (cv, cs->inner_expr);
   CmmCompoundStat * outer = new CmmCompoundStat;
   outer->src_file = s->src_file; outer->src_line = s->src_line; outer->src_col = s->src_col;
   outer->body = new CmmItemSect;
   outer->body->add (cv);
   outer->body->add (inner);
   return outer;   // block () adds the statement at the end
}

/* the value of a declaration: its temporary objects to pending */
/* the values of an initializer list of a local variable: the compound literals among them */
void TempObjects::init_values (CmmInitList * list)
{
   // (only the compound literals - as in a branch of ?:, cond_literal; the temporary objects
   //  of C++ in a list stay as they were)
   cond_depth ++;
   for (CmmInitItem * it = list->first; it != nullptr; it = it->next)
   {
      if (CmmInitSimple * v = it->toInitSimple ()) v->inner_expr = expr (v->inner_expr);
      else if (CmmInitList * inner = it->toInitList ()) init_values (inner);
   }
   cond_depth --;
}

/* a compound literal where it may not be evaluated (a branch of ?:, after && ||): the variable
   T cm_tN = { }; before the statement, in the place of the literal
   * (cm_tN.a = x, cm_tN.b = y, & cm_tN) - the values stored where the literal is evaluated
   (a value without .name: the members in their order) */
CmmExpr * TempObjects::cond_literal (CmmSimpleDecl * d, CmmInitList * values, CmmInitializer * init, CmmCallExpr * call)
{
   CmmClass * cls = complete_class (class_of_type (d->item_type));
   if (cls == nullptr || cls->members == nullptr)
      error ("Compound literal in a branch of ?: (or after && ||): only a structure or a union is supported",
             recallFileName (call->src_file), call->src_line, call->src_col);
   CmmInitList * zero = new CmmInitList;
   zero->kind = initList;
   init->value = zero;
   d->init = init;
   pending.add (d);
   CmmExpr * acc = nullptr;
   CmmItem * next_member = cls->members->first;
   for (CmmInitItem * it = values->first; it != nullptr; it = it->next)
   {
      CmmInitSimple * v = it->toInitSimple ();
      if (v == nullptr)
         error ("Compound literal in a branch of ?: (or after && ||): a list in the list is not supported",
                recallFileName (call->src_file), call->src_line, call->src_col);
      CmmSimpleDecl * field = nullptr;
      if (cmm_init_field.contains (it))
      {
         string name = cmm_init_field.get (it);
         for (CmmItem * m = cls->members->first; m != nullptr && field == nullptr; m = m->next)
            if (CmmSimpleDecl * f = m->toSimpleDecl ())
               if (is_field (f) && f->item_name == name) { field = f; next_member = m->next; }
      }
      else
         for (; next_member != nullptr && field == nullptr; next_member = next_member->next)
            if (CmmSimpleDecl * f = next_member->toSimpleDecl ())
               if (is_field (f)) field = f;
      if (field == nullptr)
         error ("Compound literal in a branch of ?: (or after && ||): no member for a value",
                recallFileName (call->src_file), call->src_line, call->src_col);
      CmmFieldExpr * fe = new CmmFieldExpr;
      fe->kind = fieldExpr;
      fe->left = temp_name (d, call);
      CmmSimpleName * fn = new CmmSimpleName;
      fn->id = field->item_name;
      fn->item_decl = field;
      fn->item_type = field->item_type;
      fe->field_name = fn;
      fe->item_decl = field;
      fe->item_type = field->item_type;
      CmmAssignmentExpr * as = new CmmAssignmentExpr;
      as->kind = assignExpr;
      as->left = fe;
      as->right = v->inner_expr;
      as->item_type = field->item_type;
      CmmExpr * parts [3] = { fe, as, fn };
      for (int q = 0; q < 3; q ++) { parts [q]->src_file = call->src_file; parts [q]->src_line = call->src_line; parts [q]->src_col = call->src_col; }
      if (acc == nullptr) acc = as;
      else
      {
         CmmCommaExpr * ce = new CmmCommaExpr;
         ce->kind = commaExpr;
         ce->left = acc;
         ce->right = as;
         ce->src_file = call->src_file; ce->src_line = call->src_line; ce->src_col = call->src_col;
         acc = ce;
      }
   }
   CmmAddrExpr * ad = new CmmAddrExpr;
   ad->kind = addrExpr;
   ad->param = temp_name (d, call);
   ad->src_file = call->src_file; ad->src_line = call->src_line; ad->src_col = call->src_col;
   CmmExpr * ptr = ad;
   if (acc != nullptr)
   {
      CmmCommaExpr * ce = new CmmCommaExpr;
      ce->kind = commaExpr;
      ce->left = acc;
      ce->right = ad;
      ce->src_file = call->src_file; ce->src_line = call->src_line; ce->src_col = call->src_col;
      ptr = ce;
   }
   CmmSubexprExpr * paren = new CmmSubexprExpr;
   paren->kind = subexprExpr;
   paren->param = ptr;
   paren->src_file = call->src_file; paren->src_line = call->src_line; paren->src_col = call->src_col;
   CmmDerefExpr * de = new CmmDerefExpr;
   de->kind = derefExpr;
   de->param = paren;
   de->item_type = d->item_type;
   de->src_file = call->src_file; de->src_line = call->src_line; de->src_col = call->src_col;
   infer_arg_type (de);
   return de;
}

void TempObjects::decl_value (CmmSimpleDecl * d)
{
   if (CmmExpr * value = simple_init (d))
   {
      CmmExpr * nv = expr (value);
      if (nv != value) d->init->value->toInitSimple ()->inner_expr = nv;
   }
   else if (cmm_c_source () &&
            d->init != nullptr && d->init->value != nullptr && d->init->value->toInitList () != nullptr)
      init_values (d->init->value->toInitList ());   // T t = { .d = AS_FLOATING (v) * 2 };
   for (int i = 0; i < d->construction_list.size (); i++)
   {
      CmmExpr * x = d->construction_list.get (i);
      CmmExpr * y = expr (x);
      if (y != x) d->construction_list.change (i, y);
   }
}

/* the declared variable as a condition (as LifetimeLowering::cond_use) */
CmmSimpleStat * TempObjects::cond_use (CmmSimpleDecl * d)
{
   CmmSimpleName * use = new CmmSimpleName;
   use->id = d->item_name;
   use->item_decl = d;
   use->item_type = d->item_type;
   use->src_file = d->src_file; use->src_line = d->src_line; use->src_col = d->src_col;
   CmmSimpleStat * c = new CmmSimpleStat;
   c->inner_expr = use;
   c->src_file = d->src_file; c->src_line = d->src_line; c->src_col = d->src_col;
   return c;
}

/* if (T * p = f (U (a))) A  =>  { U cm_t (a); T * p = f (cm_t); if (p) A } (also switch):
   the temporary objects of the declaration in the condition before the statement - the
   declaration goes there too (lower-lifetime.cc would move it only later, after this pass,
   and U (a) would stay a call of a function named U) */
CmmItem * TempObjects::cond_decl (CmmItem * s, CmmSimpleDecl * d, CmmItem * & cond)
{
   decl_value (d);
   if (pending.size () == 0) return s;
   CmmItem * block = wrap (s);   // the variables; block () / stat () add s at the end
   d->prev = nullptr; d->next = nullptr; d->up = nullptr;
   block->toCompoundStat ()->body->add (d);
   cond = cond_use (d);
   return block;
}

/* { promenne; s } - s se presune do noveho bloku */
CmmItem * TempObjects::wrap_stat (CmmItem * s)
{
   if (pending.size () == 0) return s;
   CmmItem * block = wrap (s);
   return block;
}

void TempObjects::block (CmmItemSect * items)
{
   if (items == nullptr) return;
   CmmItem * s = items->first;
   while (s != nullptr)
   {
      CmmItem * next = s->next;
      CmmItem * r = stat (s, true);
      if (r != s)
      {
         // a block in the place of s in the list, s goes into it
         s->insertBefore (r);
         s->remove ();
         r->toCompoundStat ()->body->add (s);
      }
      s = next;
   }
}


/* cmm_main.cc: pred resolve_overloads */
/* ======================================================================

   c ? a : b jako l-hodnota => * (c ? & a : & b): navrat reference (return a < b ? a : b;
   ve funkci vracejici T &), inicializace reference (T & r = c ? a : b;), leva strana
   prirazeni ((c ? a : b) = 1) a argument referencniho parametru - generatory a C
   (& (c ? a : b)) l-hodnotu z ?: neznaji

   ====================================================================== */

class RefConds
{
public:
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

   /* obe vetve (i vnorenych ?:) jsou l-hodnoty */
   static bool both_lvalues (CmmAssignmentExpr * ce)
   {
      if (ce == nullptr) return false;
      CmmExpr * branches [2] = { ce->middle, ce->right };
      for (int i = 0; i < 2; i++)
      {
         CmmExpr * b = inner (branches [i]);
         if (is_cond (b)) { if (! both_lvalues (b->toAssignmentExpr ())) return false; }
         else if (! TempObjects::lvalue (b)) return false;
      }
      return true;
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

   /* nova hodnota tridy C-- (T (x), vysledek funkce hodnotou) - adresu nema; c ? T (x) : a
      prepise lower_cond_temps (skryta promenna) */
   static bool class_prvalue (CmmExpr * e)
   {
      e = inner (e);
      if (e == nullptr) return false;
      if (e->kind == condExpr && e->toAssignmentExpr () != nullptr)
         return class_prvalue (e->toAssignmentExpr ()->middle) || class_prvalue (e->toAssignmentExpr ()->right);
      CmmCallExpr * call = e->toCallExpr ();
      if (call == nullptr || call->left == nullptr) return false;
      CmmClass * cls = nullptr;
      if (call->left->item_decl != nullptr && call->left->item_decl->toClass () != nullptr)
         cls = call->left->item_decl->toClass ();   // T (x)
      else if (CmmSimpleDecl * f = called_decl (call))
         if (! returns_ref (f))
            cls = class_of_type (decl_result_type (f));
      return cls != nullptr && ! is_cpp_class (cls);
   }

   /* c ? a : b => * (c ? & a : & b) */
   static CmmExpr * lvalue (CmmExpr * e)
   {
      if (! is_cond (e)) return e;
      if (class_prvalue (e)) return e;   // lower_cond_temps
      CmmAssignmentExpr * ce = inner (e)->toAssignmentExpr ();
      if (! both_lvalues (ce)) return e;   // c ? ", " : "" - hodnoty, ne l-hodnoty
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

   /* T & r = c ? a : b; - a declaration without a body, before its parts */
   static void decl (CmmSimpleDecl * d)
   {
      if (is_ref_decl (d) && d->init != nullptr)
         if (CmmInitSimple * is = d->init->value != nullptr ? d->init->value->toInitSimple () : nullptr)
            is->inner_expr = lvalue (is->inner_expr);
   }

   /* one node: return of a function that returns a reference (ref_result), the left side of
      an assignment, an argument for a reference parameter */
   static void node (CmmBasic * b, bool ref_result)
   {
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
                  if (y != x)
                  {
                     x->insertBefore (y);
                     x->remove ();
                     a = y;
                  }
               }
            }
         }
      }
   }
};

/* (the walk of the constructors, CtorSites, calls them at each node before its parts - before
   2026-12-21 RefConds was a walk of its own, resolve_ref_conds_decl) */
static void ref_cond_decl (CmmSimpleDecl * d) { RefConds::decl (d); }
static void ref_cond_node (CmmBasic * b, bool ref_result) { RefConds::node (b, ref_result); }

/* ======================================================================

   int k = f (21); int m = k + 1; (globalni promenne s nekonstantni inicializaci) =>
   int k; int m;  a na zacatku main: k = f (21); m = k + 1;  - generatory (C, data
   v .data, LLVM konstanty) umi u globalnich promennych jen konstantu.  Jen skalarni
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
         // (static const size_type npos of an instance of a template: const is in the specifiers)
         if (! is_const && v->type_spec != nullptr && is_const_spec (v->type_spec)) is_const = true;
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

/* the declarations read outside of functions and classes (written by the parser,
   docs/single-pass.md S6): main and the global variables, without a walk over the list */
static Sequence <CmmSimpleDecl *> parser_globals;

void parser_globals_reset ()
{
   parser_globals.clear ();
}

void parser_global_read (CmmSimpleDecl * d)
{
   parser_globals.add (d);
}

void lower_global_inits (CmmItemSect * list)
{
   if (list == nullptr) return;
   CmmSimpleDecl * main_func = nullptr;
   for (int i = 0; i < parser_globals.size (); i ++)
   {
      CmmSimpleDecl * d = parser_globals.get (i);
      if (d->up == list && d->item_name == "main" && d->body != nullptr) main_func = d;
   }
   if (main_func == nullptr || main_func->body == nullptr) return;
   CmmCompoundStat * body = main_func->body->toCompoundStat ();
   if (body == nullptr || body->body == nullptr) return;
   CmmItem * first = body->body->first;
   for (int i = 0; i < parser_globals.size (); i ++)
   {
      CmmSimpleDecl * d = parser_globals.get (i);
      if (d->up != list) continue;   // (in a namespace, or no longer in the list)
      if (d->is_function || is_func_decl (d) || d->body != nullptr || is_ref_decl (d)) continue;
      CmmExpr * v = simple_init (d);
      if (v == nullptr || ! dynamic_init (v)) continue;
      CmmType * t = strip_type (d->item_type);
      if (t == nullptr || class_of_type (d->item_type) != nullptr ||
          is_array_type (d->item_type))
         continue;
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
      parser_lower_added (main_func, st);   // (main was lowered while it was read)
   }
}

/* lower_cond_temps (lower-lifetime.cc): docasne objekty T (x) v novem prikazu vetve ?: nebo
   prave strany && || - skryte promenne (prikaz s mimo seznam: vraci blok { promenne; s }) */
CmmItem * lower_temps_stat (CmmItem * s)
{
   TempObjects temps;
   return temps.stat (s, false);
}

/* the temporary objects of one statement of a list, without the statements inside it
   (they are not there then: slots_detach) - the walk of lower_body_function, lower-lifetime.cc: the hidden variables
   go before a declaration, another statement goes into a block with them; gives the statement
   or the block in its place (the numbers of the hidden variables go on through the unit:
   temp_counter) */
CmmItem * lower_temps_item (CmmItem * s)
{
   TempObjects temps;
   CmmItem * r = temps.stat (s, true);
   if (r != s)
   {
      s->insertBefore (r);
      s->remove ();
      r->toCompoundStat ()->body->add (s);
   }
   return r;
}


CLOSE_NAMESPACE

/* kate: indent-width 1; show-tabs true; replace-tabs true; remove-trailing-spaces all */
