
/* comp-tpl.cc - templates: file of instances (.ti), specializations, deduction, instances of functions and classes (split from comp.cc, docs/refactoring.md R12) */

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
   if (tpl_depth == 0 && func_depth == 0 && extern_cpp_depth == 0 && ! in_template_pattern ())
      parser_lower_later (decl, 2);   // the pattern: c ? a : b and its constructors, after the parse (S2 - S3)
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
   if (cmm_sw.dbg_tpl_text) fprintf (stderr, "---- %s (partial member)\n%s\n", inst_name.c_str (), text.c_str ());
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
   if (cmm_sw.dbg_tpl_text) fprintf (stderr, "---- %s (member template)\n%s\n", inst_name.c_str (), text.c_str ());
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
   if (cmm_sw.no_lazy_members) return false;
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
   if (cmm_sw.dbg_tpl_text) fprintf (stderr, "---- %s (member)\n%s\n", inst_name.c_str (), text.c_str ());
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

/* the call can have these arguments: not more than the parameters (without ...), not fewer than
   the parameters without a default value */
bool CmmCompiler::tpl_arg_count_fits (CmmSimpleDecl * pattern, CmmCallExpr * call)
{
   int nargs = 0;
   if (call->param_list != nullptr)
      for (CmmItem * a = call->param_list->first; a != nullptr; a = a->next) nargs ++;
   int nparams = 0, required = 0;
   if (CmmItemSect * plist = params_of (pattern))
      for (CmmItem * pi = plist->first; pi != nullptr; pi = pi->next)
         if (CmmSimpleDecl * pd = pi->toSimpleDecl ())
         {
            if (is_void_param (pd)) continue;
            nparams ++;
            if (pd->init == nullptr) required = nparams;
         }
   if (nargs < required) return false;
   if (nargs > nparams && ! ov_has_dots (pattern)) return false;
   return true;
}

/* The body of an instance is opened: the instance is known from its declaration on, as in C++ -
   a recursive call in the body (qSortHelper, qMerge of qalgorithms.h, (::f <T>) (...)) is a call
   of this instance. It stayed a call of the pattern before: the parser asks for an instance only
   when it reads the call. */
void CmmCompiler::tpl_open_instance (CmmSimpleDecl * decl)
{
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   int n = root->tpl_open_keys.size ();
   if (n == 0 || decl == nullptr || decl->item_name == "" || decl->item_name != root->tpl_open_names.get (n - 1)) return;
   string key = root->tpl_open_keys.get (n - 1);
   if (root->tpl_func_inst.contains (key) && root->tpl_func_inst.get (key) == nullptr) root->tpl_func_inst.store (key, decl);
}

int CmmCompiler::tpl_open_size () { return (tpl_root != nullptr ? tpl_root : this)->tpl_open_keys.size (); }

/* the texts of instances over size are read; failed: left by an error, they have no instance */
void CmmCompiler::tpl_open_cut (int size, bool failed)
{
   if (tpl_root != nullptr) { tpl_root->tpl_open_cut (size, failed); return; }
   if (tpl_open_keys.size () <= size) return;
   Sequence <string> keys;
   Sequence <string> names;
   for (int k = 0; k < tpl_open_keys.size (); k ++)
      if (k < size) { keys.add (tpl_open_keys.get (k)); names.add (tpl_open_names.get (k)); }
      else if (failed) tpl_func_inst.store (tpl_open_keys.get (k), nullptr);
   tpl_open_keys.clear ();
   tpl_open_names.clear ();
   for (int k = 0; k < keys.size (); k ++) { tpl_open_keys.add (keys.get (k)); tpl_open_names.add (names.get (k)); }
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
   if (cmm_sw.dbg_tpl_call)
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
   if (cmm_sw.dbg_tpl_text) fprintf (stderr, "---- %s\n%s\n", alias.c_str (), text.c_str ());
   // sablona metody (template <class T> void add (T x) ve tride): instance je metoda tridy
   if (CmmClass * cls = convClass (pattern->item_context))
   {
      int open_size = root->tpl_open_keys.size ();
      root->tpl_open_keys.add (key);
      root->tpl_open_names.add (alias);
      CmmItemSect * members = parse_nested_members (text, recallFileName (pattern->src_file), cls);
      root->tpl_open_cut (open_size, false);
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
      cm_mark_instance (inst);   // sablona metody - instance je metoda (a weak symbol)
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
   int open_size = root->tpl_open_keys.size ();
   root->tpl_open_keys.add (key);
   root->tpl_open_names.add (alias);
   CmmDeclSect * list = parse_nested (text, recallFileName (pattern->src_file));
   root->tpl_open_cut (open_size, false);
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
   cm_mark_instance (inst);   // a weak symbol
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
string tpl_full_type_text (CmmType * t)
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
   // a source of C: struct S - the name of the structure can be the name of a variable too
   // (static KrkClass * MenuEntry; and struct MenuEntry of _yutani2.c of ToaruOS)
   if (CmmClass * cls = t->toClass ())
      if (cmm_c_source () &&
          (cls->style == structStyle || cls->style == unionStyle))
         return string (cls->style == unionStyle ? "union " : "struct ") + tpl_ast_arg_text (t);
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
   Sequence <CmmSimpleDecl *> * same = scope_decls_named (sc, first->item_name, 0);
   for (int k = 0; k < same->size (); k ++)
   {
      CmmSimpleDecl * d = same->get (k);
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
      string first_name = cm_source_name (first);
      Sequence <CmmSimpleDecl *> * same = scope_decls_named (sc, first_name, 1);
      for (int k = 0; k < same->size () && pat == nullptr; k ++)
      {
         CmmSimpleDecl * d = same->get (k);
         if (cm_source_name (d) == first_name && d->template_decl != nullptr && d->body != nullptr &&
             ! tpl_explicit_inst (d->template_decl) && ! tpl_explicit_spec (d->template_decl))
            pat = d;
      }
      // (the name is bound to an instance of an explicit specialization - qSwap <QString> made
      // for an earlier call: its scope is not the scope of the patterns)
      if (pat == nullptr && cmm_lib_main != "" && rt->global_scope != nullptr && rt->global_scope != sc)
      {
         sc = rt->global_scope;
         Sequence <CmmSimpleDecl *> * gsame = scope_decls_named (sc, first_name, 1);
         for (int k = 0; k < gsame->size () && pat == nullptr; k ++)
         {
            CmmSimpleDecl * d = gsame->get (k);
            if (cm_source_name (d) == first_name && d->template_decl != nullptr && d->body != nullptr &&
                ! tpl_explicit_inst (d->template_decl) && ! tpl_explicit_spec (d->template_decl))
               pat = d;
         }
      }
      if (pat == nullptr) return false;
      first = pat;
   }
   else if (tn == nullptr && acc == nullptr && first->item_context != nullptr && first != tpl_only_pattern &&
            tpl_exact_plain (first, call))
   {
      // sablona deklarovana az za obycejnou funkci (jmeno ukazuje na sablonu): presna obycejna funkce
      CmmScope * sc = first->item_context;
      string first_name = cm_source_name (first);
      Sequence <CmmSimpleDecl *> * same = scope_decls_named (sc, first_name, 1);   // (the last one)
      for (int k = same->size () - 1; k >= 0; k --)
         if (CmmSimpleDecl * d = same->get (k))
            if (cm_source_name (d) == first_name && d->template_decl == nullptr)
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
   {
      string first_name = cm_source_name (first);
      Sequence <CmmSimpleDecl *> * same = scope_decls_named (sc, first_name, 1);
      for (int k = 0; k < same->size (); k ++)
         if (CmmSimpleDecl * d = same->get (k))
            if (cm_source_name (d) == first_name && d->template_decl != nullptr && d->body != nullptr)
               cands.add (d);
   }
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
      // the number of the arguments: qbswap <T> (src, dest) of qendian.h is the pattern
      // void qbswap (const T, uchar *), not the specialization quint32 qbswap <quint32> (quint32)
      if (! tpl_arg_count_fits (cands.get (c), call)) continue;
      // an explicit specialization whose arguments are not written (template <> quint16
      // eff_alpha_2 (quint16, const qrgb565 *) of qdrawhelper.cpp) is only for the arguments of its
      // parameters: eff_alpha_2 (a, dummy) with a const qrgb444 * is not the one of qrgb565
      if (tpl_explicit_spec (cands.get (c)->template_decl) && cargs.size () == 0 && call->param_list != nullptr &&
          ! (tn != nullptr && tn->template_args != nullptr && tn->template_args->first != nullptr))
      {
         bool unfit = false;
         CmmItem * arg = call->param_list->first;
         if (CmmItemSect * plist = params_of (cands.get (c)))
            for (CmmItem * pi = plist->first; pi != nullptr && arg != nullptr; pi = pi->next)
               if (CmmSimpleDecl * pd = pi->toSimpleDecl ())
               {
                  if (is_void_param (pd)) continue;
                  CmmExpr * ax = arg->toExpr ();
                  if (ax != nullptr && ax->item_type != nullptr && pd->item_type != nullptr && ov_arg_score (pd->item_type, ax) < 0)
                     unfit = true;
                  arg = arg->next;
               }
         if (unfit) continue;
      }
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
      int s_open_4 = tpl_open_size ();
      bool s_ready = error_jump_ready;
      disable_error_messages ();
      noMessages ++;
      error_jump_ready = true;
      int s_hooks = hook_depth ();
      if (setjmp (error_jump) == 0) inst = tpl_function_instance (pattern, args, top);
      else { inst = nullptr; hook_cut (s_hooks); }
      memcpy (error_jump, s_jump, sizeof (jmp_buf));
      lib_optional_depth = s_optional_4;
      tpl_open_cut (s_open_4, true);   // (nothing is left there after a read that ended)
      error_jump_ready = s_ready;
      noMessages --;
      enable_error_messages ();
      if (inst == nullptr && cmm_sw.verbose)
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
   // (a simple name is bound in its place: the parser keeps it in its list of the names of
   // functions - a name left out of the tree, of an overloaded function, was reported as the
   // address of an overloaded function: eff_alpha_2 (a, dummy) of qdrawhelper.cpp with two
   // explicit specializations)
   CmmSimpleName * n = left != nullptr && left->kind == simpleName ? left->toSimpleName () : nullptr;
   if (n == nullptr)
   {
      n = new CmmSimpleName;
      n->kind = simpleName;
      n->src_file = left->src_file; n->src_line = left->src_line; n->src_col = left->src_col;
   }
   n->id = inst->item_name;
   n->item_decl = inst;
   n->item_type = inst->item_type;
   call->left = n;
   call->item_type = decl_result_type (inst);   // typ vysledku instance (ne T vzoru)
   return true;
}

/* volani funkcnich sablon v programu: instance v kolech (instance muze volat dalsi sablonu) */
/* the direct parts of a node that the parser finished (an expression, a value of a declaration,
   an item of { ... }, return): f <T> of a function template that is not called is its instance
   as a value (docs/single-pass.md S7 - before, a walk over the declarations after the parse);
   as the walk did, in a body of a function, and with --lib-headers in a declaration of the
   source outside of functions (a table of functions) */
class TplValueParts : public TreeIfc
{
public:
   CmmCompiler * parser;
   CmmBasic * call_left = nullptr;
   void add (string name, CmmBasic * value) override
   {
      if (value == nullptr || value == call_left || value->kind != templateName) return;
      CmmTemplateName * tn = value->toTemplateName ();
      bool bound = tn->left != nullptr && tn->item_decl != nullptr && tn->item_decl->template_decl == nullptr &&
                   tn->left->item_decl == tn->item_decl;
      if (bound) return;
      CmmCompiler * root = parser->tpl_root != nullptr ? parser->tpl_root : parser;
      if (root->tpl_values_later)
      {
         // a body of a header read on demand (lib_lazy_run): bound after all of them are read,
         // as the walk did before (the instance is put before the declaration of the body)
         root->tpl_later_values.add (tn);
         root->tpl_later_funcs.add (parser->current_function ());
      }
      else parser->tpl_value (tn, nullptr);
   }
};

/* the values of the bodies read by lib_lazy_run: the instance before the declaration of the
   top level that has the body (the function, or its class) - then the bodies they ask for */
void CmmCompiler::tpl_later_values_bind ()
{
   tpl_values_later = false;
   for (int round = 0; round < 5 && tpl_later_values.size () > 0; round ++)
   {
      Sequence <CmmTemplateName *> values;
      Sequence <CmmSimpleDecl *> funcs;
      for (int i = 0; i < tpl_later_values.size (); i ++) { values.add (tpl_later_values.get (i)); funcs.add (tpl_later_funcs.get (i)); }
      tpl_later_values.clear ();
      tpl_later_funcs.clear ();
      for (int i = 0; i < values.size (); i ++)
      {
         CmmTemplateName * tn = values.get (i);
         CmmSimpleDecl * f = funcs.get (i);
         CmmItem * top = nullptr;
         if (f != nullptr)
         {
            if (f->up != nullptr && f->up == global_declarations) top = f;
            else if (CmmClass * c = member_class (f))
               if (c->up != nullptr && c->up == global_declarations) top = c;
         }
         bool bound = tn->left != nullptr && tn->item_decl != nullptr && tn->item_decl->template_decl == nullptr &&
                      tn->left->item_decl == tn->item_decl;
         if (! bound) tpl_value (tn, top);
      }
      tpl_values_later = true;   // (the bodies asked for by these instances: their values again)
      tpl_parse_lazy ();
      tpl_values_later = false;
   }
}

void CmmCompiler::tpl_value_parts (CmmBasic * node)
{
   if (node == nullptr || ! use_ast_templates () || in_template_pattern ()) return;
   if (! (func_depth > 0 || (cmm_lib_main != "" && ! cmm_lib_file (getTokenFileInx ())))) return;
   TplValueParts t;
   t.parser = this;
   if (CmmCallExpr * c = node->toCallExpr ()) t.call_left = c->left;
   node->subitems (& t);
}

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

bool CmmCompiler::use_ast_templates ()
{
   // always since 2026-12-23: the templates as text (CMM_TEXT_TEMPLATES) did not pass the tests
   // any more and the switch was removed; the calls of this function and the text path
   // are left to be cleaned (docs/options-and-classes-plan.md part E)
   return true;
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
   sub->lazy_bodies = lazy && ! cmm_sw.no_lazy_bodies;   // -fno-lazy-bodies: every body at once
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

/* a header read in the middle of the program (comp-foreign.cc: the header named as a class
   that the program did not declare): a parser of its own in the global scope, with the macros,
   the directories and the options of the parser of the program - the macros the header
   defines (its guards) are given back, so no header is read twice */
CmmDeclSect * CmmCompiler::parse_nested_header (string header, string file_name)
{
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   cmm_nested_parent = root;
   CmmInitCompiler * sub = new CmmInitCompiler;
   cmm_nested_parent = nullptr;
   sub->tpl_root = root;
   sub->app_unit = tpl_root != nullptr ? app_unit : cmm_app_cur_unit;
   sub->header_parser = true;
   while (sub->display.size () > 0) sub->display.pop ();
   sub->display.push (root->global_scope);
   sub->global_scope = root->global_scope;
   sub->symbols = root->symbols;
   sub->incl_directories = root->incl_directories;
   sub->opt = root->opt;
   sub->openString ("");
   sub->setFileName (file_name);
   sub->include (header);
   sub->nextToken ();
   CmmDeclSect * list = sub->parse_declaration_list ();
   sub->checkEnd ();
   root->symbols = sub->symbols;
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
            int s_open_5 = tpl_open_size ();
            bool s_ready = error_jump_ready;
            disable_error_messages ();
            noMessages ++;
            error_jump_ready = true;
            nested_scopes_of (alias);
            if (setjmp (error_jump) == 0)
               dl = parse_nested ("typedef " + result + " __cm_tpl_alias_" + IntToStr (++ alias_count) + ";", recallFileName (alias->src_file), false);
            memcpy (error_jump, s_jump, sizeof (jmp_buf));
            lib_optional_depth = s_optional_5;
            tpl_open_cut (s_open_5, true);   // (nothing is left there after a read that ended)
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
         int s_open_6 = tpl_open_size ();
         bool s_ready = error_jump_ready;
         disable_error_messages ();
         noMessages ++;
         error_jump_ready = true;
         nested_scopes_of (pattern);
         if (inner != "" && setjmp (error_jump) == 0)
            dl = parse_nested ("typedef " + inner + " __cm_tpl_pod_" + IntToStr (++ pod_count) + ";", recallFileName (pattern->src_file), false);
         memcpy (error_jump, s_jump, sizeof (jmp_buf));
         lib_optional_depth = s_optional_6;
         tpl_open_cut (s_open_6, true);   // (nothing is left there after a read that ended)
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
         int s_open_7 = tpl_open_size ();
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
         tpl_open_cut (s_open_7, true);   // (nothing is left there after a read that ended)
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
      // instance of a template (of a library header or of the source): its symbols have the
      // name with the arguments - Sequence <int>, not Sequence_int
      if (! cmm_lib_inst_name.contains (inst))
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
      if (cmm_sw.dbg_tpl_text) fprintf (stderr, "---- %s\n%s\n", alias.c_str (), text.c_str ());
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
      cm_mark_instance (inst);   // a weak symbol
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

CLOSE_NAMESPACE
