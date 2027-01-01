/* dump.cc - vypisy vnitrniho stavu cmm (viz dump.h) */

#include "dump.h"
#include "cmm-classes.h"
#include "conv.h"     // IntToStr
#include "textio.h"   // recallFileName
#include "inf.h"      // error
#include "c2cpp.h"    // ToCpp (--dump-lowered)
#include "cpp-lib.h"  // cmm_lib_tpl_bodies
#include <ctype.h>   // isalpha, isalnum (the C of cmm --c needs the declaration)

OPEN_NAMESPACE

/* ======================================================================

   Vystup

   ====================================================================== */

void DumpOutput::line (string text)
{
   string s = "";
   int n = depth;
   if (n > dump_max_indent)
   {
      n = dump_max_indent;
      for (int i = 0; i < n; i ++) s += " ";
      s += "[" + IntToStr (depth) + "] ";
   }
   else
   {
      for (int i = 0; i < n; i ++) s += " ";
   }
   s += text;
   fprintf (f, "%s\n", s.c_str ());
}

void DumpOutput::open (string head)
{
   line (head + " {");
   depth ++;
}

void DumpOutput::close ()
{
   depth --;
   line ("}");
}

/* ======================================================================

   Texty: retezce, poloha, jmena, typy

   ====================================================================== */

string dump_quote (string s)
{
   string r = "\"";
   int n = s.length ();
   for (int i = 0; i < n; i ++)
   {
      char c = s [i];
      if (c == '"') r += "\\\"";
      else if (c == '\\') r += "\\\\";
      else if (c == '\n') r += "\\n";
      else if (c == '\t') r += "\\t";
      else if (c == '\r') r += "\\r";
      else r += c;
   }
   r += "\"";
   return r;
}

string dump_pos (CmmBasic * b)
{
   if (b == nullptr || (b->src_file == 0 && b->src_line == 0)) return "";   // umely uzel bez polohy
   return "@" + recallFileName (b->src_file) + ":" + IntToStr (b->src_line) + ":" + IntToStr (b->src_col);
}

string dump_qual (CmmDecl * d)
{
   if (d == nullptr) return "";
   string q = d->item_qual;
   if (CmmEnumItem * e = d->toEnumItem ())
      if (q == "" || q [q.length () - 1] == '.') q = q + e->name;   // item_qual "Color." bez jmena
   if (q == "") return d->item_name;
   string r = "";
   int n = q.length ();
   for (int i = 0; i < n; i ++)
      if (q [i] == '.') r += "::"; else r += q [i];
   return r;
}

static bool dump_ends (string s, string t)
{
   return s.length () >= t.length () && s.substr (s.length () - t.length ()) == t;
}

/* jmeno ze zdrojaku: resolve_overloads (c2c.cc) prejmenuje pretizene funkce
   (item_name = open__i), item_qual zustava (N.Win.open) */
static string dump_name (CmmDecl * d)
{
   if (CmmEnumItem * e = d->toEnumItem ()) return e->name;   // item_name je prazdne
   string q = d->item_qual;
   if (q == "") return d->item_name;
   int k = q.rfind ('.');
   if (k < 0) return q;
   return q.substr (k + 1);
}

string dump_ref (CmmBasic * b)
{
   if (b == nullptr) return "";
   CmmDecl * d = b->toDecl ();
   if (d != nullptr)
   {
      string r = dump_qual (d) + dump_pos (d);
      if (r == "" && d->toNamespace () != nullptr) r = "(global)";   // globalni rozsah bez jmena a polohy
      else if (r == "") r = d->type_name ();                      // umela deklarace (napr. instance sablony)
      return r;
   }
   return b->type_name () + dump_pos (b);
}

static string dump_simple_type (CmmSimpleType * st)
{
   string s = "";
   if (st->a_unsigned) s += "unsigned ";
   if (st->a_signed) s += "signed ";
   if (st->a_void) s += "void";
   else if (st->a_bool) s += "bool";
   else if (st->a_wchar) s += "wchar_t";
   else if (st->a_char) s += "char";
   else if (st->a_short) s += "short";
   else if (st->a_long_long) s += "long long";
   else if (st->a_long_double) s += "long double";
   else if (st->a_long) s += "long";
   else if (st->a_float) s += "float";
   else if (st->a_double) s += "double";
   else s += "int";
   return s;
}

string dump_decl_type (CmmSimpleDecl * sd);

static string dump_params (CmmItemSect * list)
{
   string s = "";
   if (list == nullptr) return s;
   for (CmmItem * item = list->first; item != nullptr; item = item->next)
   {
      if (s != "") s += ", ";
      if (CmmSimpleDecl * sd = item->toSimpleDecl ()) s += dump_decl_type (sd);
      else s += dump_type (item->item_type);
   }
   return s;
}

/* jmeno ve zdrojaku: f, N::f, ::N::v, Sequence <string> */
static string dump_template_args (CmmTemplateArgSect * args);

static string dump_name_text (CmmBasic * b)
{
   if (b == nullptr) return "";
   if (CmmSimpleName * sn = b->toSimpleName ()) return sn->id;
   if (CmmCompoundName * cn = b->toCompoundName ()) return dump_name_text (cn->left) + "::" + dump_name_text (cn->right);
   if (CmmGlobalName * gn = b->toGlobalName ()) return "::" + dump_name_text (gn->inner_name);
   if (CmmTemplateName * tn = b->toTemplateName ()) return dump_name_text (tn->left) + " <" + dump_template_args (tn->template_args) + ">";
   return get_simple_name (b);
}

static string dump_template_args (CmmTemplateArgSect * args)
{
   string s = "";
   if (args == nullptr) return s;
   for (CmmTemplateArg * a = args->first; a != nullptr; a = a->next)
   {
      if (s != "") s += ", ";
      if (a->value != nullptr && a->value->toSimpleDecl () != nullptr) s += dump_decl_type (a->value->toSimpleDecl ());   // Sequence <string>: argument je deklarace bez jmena
      else if (a->value != nullptr && a->value->toType () != nullptr) s += dump_type (a->value->toType ());
      else s += dump_name_text (a->value);
   }
   return s;
}

/* typ deklarace ze syntaxe: type_spec + deklaratory (item_type ztraci const) */
static string dump_compose (string base, CmmDeclarator * d)
{
   if (d == nullptr) return base;
   if (d->toPointerDeclarator () != nullptr) return dump_compose (base + " *", d->inner_declarator);
   if (d->toReferenceDeclarator () != nullptr) return dump_compose (base + " &", d->inner_declarator);
   if (d->toArrayDeclarator () != nullptr) return dump_compose (base + " []", d->inner_declarator);
   if (CmmFunctionDeclarator * f = d->toFunctionDeclarator ())
   {
      string s = base + " (" + dump_params (f->parameters) + ")";
      if (f->a_const) s += " const";
      return dump_compose (s, d->inner_declarator);
   }
   return dump_compose (base, d->inner_declarator);   // jmeno, vnoreny deklarator
}

string dump_decl_type (CmmSimpleDecl * sd)
{
   if (sd->type_spec == nullptr) return dump_type (sd->item_type);   // konstruktor, destruktor
   return dump_compose (dump_type (sd->type_spec), sd->declarator);
}

string dump_type (CmmType * t)
{
   if (t == nullptr) return "";
   if (CmmTemplateName * tn = t->toTemplateName ())
      return dump_type (tn->left) + " <" + dump_template_args (tn->template_args) + ">";
   if (CmmFunctionDeclarator * f = t->toFunctionDeclarator ())
   {
      string s = dump_type (f->type_from) + " (" + dump_params (f->parameters) + ")";
      if (f->a_const) s += " const";
      return s;
   }
   if (CmmPointerDeclarator * p = t->toPointerDeclarator ())
      return dump_type (p->type_from) + " *";
   if (CmmReferenceDeclarator * r = t->toReferenceDeclarator ())
      return dump_type (r->type_from) + " &";
   if (CmmArrayDeclarator * a = t->toArrayDeclarator ())
      return dump_type (a->type_from) + " []";
   if (CmmConstSpecifier * c = t->toConstSpecifier ())
      return "const " + dump_type (c->type_spec);
   if (CmmDeclSpec * d = t->toDeclSpec ())
      return dump_type (d->type_spec);
   if (CmmSimpleType * st = t->toSimpleType ())
      return dump_simple_type (st);
   if (t->toClass () != nullptr || t->toEnum () != nullptr || t->toTypedef () != nullptr)
      return dump_qual (t->toDecl ());
   if (CmmExpr * e = t->toExpr ())
   {
      if (e->item_decl != nullptr &&
          (e->item_decl->toClass () != nullptr || e->item_decl->toEnum () != nullptr ||
           e->item_decl->toTypedef () != nullptr))
         return dump_qual (e->item_decl);
      if (e->toName () != nullptr)
         return get_simple_name (e);
   }
   if (CmmDeclarator * dc = t->toDeclarator ())
      return dump_type (dc->type_from);
   return t->type_name ();
}

/* ======================================================================

   Strom deklaraci

   ====================================================================== */

static bool dump_is_system (CmmBasic * b, DumpOptions * opt, string sys_dir)
{
   if (opt->system || sys_dir == "") return false;
   string name = recallFileName (b->src_file);
   if (opt->program)
   {
      /* hlavicky knihoven (-isystem, --lib-headers: Qt) a lib/ vedle cmm.bin */
      if (cmm_lib_file (b->src_file)) return true;
      string lib = sys_dir.substr (0, sys_dir.length () - string ("include").length ()) + "lib/";
      if (name.substr (0, lib.length ()) == lib) return true;
      /* connect (comp-lambda.cc): tridy a funkce vytvorene prekladacem */
      CmmDecl * d = b->toDecl ();
      if (d != nullptr && dump_name (d).substr (0, 6) == "cm_qt_") return true;
      /* zaznam o instanci sablony (bez polohy, prazdny), trida instance se vypise sama */
      if (b->toTemplateInstance () != nullptr) return true;
   }
   return name.length () >= sys_dir.length () && name.substr (0, sys_dir.length ()) == sys_dir;
}

static string dump_decl_props (CmmDecl * d)
{
   string s = "";
   if (CmmClass * cls = d->toClass ())
   {
      if (cls->base_list != nullptr)
      {
         string b = "";
         for (CmmBaseItem * item = cls->base_list->first; item != nullptr; item = item->next)
         {
            if (b != "") b += ",";
            if (item->from_cls != nullptr && item->from_cls->item_decl != nullptr)
               b += dump_qual (item->from_cls->item_decl);
            else if (item->from_cls != nullptr)
               b += get_simple_name (item->from_cls);
         }
         if (b != "") s += "base=" + dump_quote (b) + "; ";
      }
   }
   else if (CmmSimpleDecl * sd = d->toSimpleDecl ())
   {
      s += "type=" + dump_quote (dump_decl_type (sd)) + "; ";
      if (sd->is_function) s += "function; ";
      if (sd->is_virtual || sd->virtual_method) s += "virtual; ";
      if (sd->is_signal) s += "signal; ";
      if (sd->is_slot) s += "slot; ";
      if (sd->func_alias != "") s += "alias=" + dump_quote (sd->func_alias) + "; ";
      if (sd->item_name != dump_name (sd)) s += "overload=" + dump_quote (sd->item_name) + "; ";
   }
   else if (CmmTypedef * td = d->toTypedef ())
   {
      s += "type=" + dump_quote (dump_type (td->item_type)) + "; ";
   }
   return s;
}

static bool dump_decl_children (CmmDecl * d)
{
   /* vnorene deklarace: namespace, trida, vycet (ne parametry a lokalni promenne funkci) */
   return d->toNamespace () != nullptr || d->toClass () != nullptr || d->toEnum () != nullptr;
}

void dump_declarations (DumpOutput * out, CmmScope * scope, DumpOptions * opt, string sys_dir)
{
   if (scope == nullptr) return;
   int n = scope->item_list.size ();
   for (int i = 0; i < n; i ++)
   {
      CmmDecl * d = scope->item_list.get (i);
      if (d == nullptr || dump_is_system (d, opt, sys_dir)) continue;

      string head = d->type_name ();
      if (dump_name (d) != "") head += " " + dump_name (d);
      head += " " + dump_pos (d);
      string props = dump_decl_props (d);

      CmmScope * inner = d->toScope ();
      if (dump_decl_children (d) && inner != nullptr && inner->item_list.size () > 0)
      {
         /* "Typ jmeno @poloha { vlastnosti" a vnorene deklarace na dalsich radkach */
         out->line (head + " {" + (props != "" ? " " + props.substr (0, props.length () - 1) : string ("")));
         out->depth ++;
         dump_declarations (out, inner, opt, sys_dir);
         out->close ();
      }
      else
      {
         out->line (head + " { " + props + "}");
      }
   }
}

/* ======================================================================

   Pouziti jmen: jmeno @poloha -> navazana deklarace

   ====================================================================== */

class DumpUses : public TreeIfc
{
public:
   DumpOutput * out;
   CmmName * declared;        // jmeno v deklaratoru (misto deklarace, ne pouziti)
   bool body_seen;            // subitems uz predal telo funkce

   DumpUses () : out (nullptr), declared (nullptr), body_seen (false) { }

   void add (string name, CmmBasic * value) override
   {
      if (name == "body") body_seen = true;
      visit (value);
   }

   void use (CmmName * n)
   {
      string target = "unresolved";
      if (n->item_decl != nullptr) target = dump_ref (n->item_decl);
      /* jmeno ze zdrojaku: resolve_overloads prepise i id pouziti (f => f__i, N::f => N::f__i) */
      string name = dump_name_text (n);
      if (n->item_decl != nullptr)
      {
         string renamed = n->item_decl->item_name;
         string orig = dump_name (n->item_decl);
         if (renamed != orig && dump_ends (name, renamed))
            name = name.substr (0, name.length () - renamed.length ()) + orig;
      }
      out->line ("use " + name + " " + dump_pos (n) + " -> " + target + ";");
   }

   void visit (CmmBasic * b)
   {
      if (b == nullptr) return;

      if (CmmName * n = b->toName ())
      {
         if (n != declared && (n->kind == simpleName || n->kind == globalName ||
                               n->kind == compoundName || n->kind == templateName ||
                               n->kind == destructorName))
         {
            use (n);
            if (n->kind == compoundName || n->kind == globalName) return;   // casti N::x zvlast nevypisovat
            if (CmmTemplateName * tn = n->toTemplateName ())
            {
               visit (tn->template_args);   // jmeno sablony uz vypsano, argumenty zvlast
               return;
            }
         }
      }

      CmmName * save_declared = declared;
      if (CmmBasicDeclarator * bd = b->toBasicDeclarator ())
         declared = bd->qual_name;

      bool save_body = body_seen;
      body_seen = false;
      b->subitems (this);
      /* telo metody ve tride: subitems ho nemusi predat (drive resolve_class_late_names) */
      if (CmmSimpleDecl * d = b->toSimpleDecl ())
         if (d->body != nullptr && ! body_seen)
            visit (d->body);
      body_seen = save_body;

      declared = save_declared;
   }
};

void dump_uses (DumpOutput * out, CmmItemSect * decl_list, DumpOptions * opt, string sys_dir)
{
   if (decl_list == nullptr) return;
   DumpUses uses;
   uses.out = out;
   out->open ("Uses");
   for (CmmItem * item = decl_list->first; item != nullptr; item = item->next)
      if (! dump_is_system (item, opt, sys_dir))
         uses.visit (item);
   out->close ();
}

/* ======================================================================

   AST: obecny vypis pres generovane properties () a subitems () (cmm_data.cpp)

   ====================================================================== */

/* vlastnosti, ktere se nevypisuji: poloha je v @soubor:radek:sloupec,
   zbytek jsou udaje generatoru a IDE bez vyznamu pro strom */
bool dump_noise (string name)
{
   if (name.length () >= 6 && name.substr (0, 6) == "clang_") return true;
   return name == "src_file" || name == "src_line" || name == "src_col" ||
          name == "lldb_info" || name == "qt_info" || name == "addr" ||
          name == "item_ink" || name == "item_icon";
}

class DumpProps : public PropertyIfc
{
public:
   string text;
   Sequence <CmmBasic *> * children;   // podrizene uzly - vypisuji se jako uzly, ne jako vlastnost
   bool literal;                       // uzel retezcoveho / znakoveho literalu

   DumpProps () : text (""), children (nullptr), literal (false) { }

   /* token literalu ze zdrojaku ("a\"b\nc", '\'') je uz platny C literal na jedne radce */
   bool is_token (string v)
   {
      int n = v.length ();
      if (n < 2 || (v [0] != '"' && v [0] != '\'') || v [n - 1] != v [0]) return false;
      for (int i = 0; i < n; i ++)
         if (v [i] == '\n' || v [i] == '\r') return false;
      return true;
   }

   bool is_child (CmmBasic * value)
   {
      if (children != nullptr)
         for (int i = 0; i < children->size (); i ++)
            if (children->get (i) == value) return true;
      return false;
   }

   void put (string name, string value)
   {
      if (! dump_noise (name)) text += name + "=" + value + "; ";
   }
   void put_num (string name, long long value)
   {
      if (value != 0) put (name, IntToStr ((int) value));   // nula se vynecha
   }

   void add_bool (string name, bool value) override { if (value && ! dump_noise (name)) text += name + "; "; }
   void add_schar (string name, signed char value) { put_num (name, value); }
   void add_short (string name, short value) { put_num (name, value); }
   void add_int (string name, int value) override { put_num (name, value); }
   void add_long_long (string name, long long value) override { put_num (name, value); }
   void add_unsigned_char (string name, unsigned char value) override { put_num (name, value); }
   void add_unsigned_short (string name, unsigned short value) override { put_num (name, value); }
   void add_unsigned_int (string name, unsigned int value) { put_num (name, value); }
   void add_unsigned_long_long (string name, unsigned long long value) { put_num (name, (long long) value); }
   void add_memory (string name, Memory value) { }   // pamet (mem) se do vypisu nedava
   void add_string (string name, string value) override
   {
      if (value == "") return;
      if (literal && name == "value" && is_token (value)) put (name, value);   // literal jako ve zdrojaku
      else put (name, dump_quote (value));
   }
   void add_unknown (string name) override { if (! dump_noise (name)) text += name + "?; "; }   // typ vlastnosti nezname
   void add_pointer (string name, CmmBasic * value) override
   {
      if (value == nullptr || is_child (value)) return;
      /* typ (ne deklarace tridy apod.) jako text: item_type="const char *" */
      if (value->toDecl () == nullptr && value->toType () != nullptr)
         put (name, dump_quote (dump_type (value->toType ())));
      else
         put (name, dump_ref (value));
   }
};

class DumpTree : public TreeIfc
{
public:
   Sequence <string> roles;
   Sequence <CmmBasic *> nodes;

   void add (string name, CmmBasic * value) override
   {
      if (value != nullptr)
      {
         roles.add (name);
         nodes.add (value);
      }
   }
};

/* podrizene uzly: subitems () a telo metody ve tride, ktere subitems nemusi
   predat (drive resolve_class_late_names) */
static void dump_children (CmmBasic * node, DumpTree * tree)
{
   node->subitems (tree);
   if (CmmSimpleDecl * d = node->toSimpleDecl ())
      if (d->body != nullptr)
      {
         bool found = false;
         for (int i = 0; i < tree->nodes.size (); i ++)
            if (tree->nodes.get (i) == d->body) found = true;
         if (! found)
            tree->add ("body", d->body);
      }
}

static string dump_node_name (CmmBasic * node)
{
   if (CmmDecl * d = node->toDecl ()) return dump_name (d);
   if (CmmName * n = node->toName ()) return dump_name_text (n);
   return "";
}

void dump_node (DumpOutput * out, string role, CmmBasic * node, DumpOptions * opt)
{
   if (node == nullptr) return;

   string head = role + ": " + node->type_name ();
   string name = dump_node_name (node);
   if (name != "") head += " " + name;
   head += " " + dump_pos (node);

   DumpTree tree;
   dump_children (node, &tree);

   DumpProps props;
   props.children = &tree.nodes;
   props.literal = node->kind == stringValue || node->kind == charValue;
   /* typ deklarace jako text (item_type je casto podrizeny deklarator) */
   if (CmmSimpleDecl * sd = node->toSimpleDecl ())
      props.text += "type=" + dump_quote (dump_decl_type (sd)) + "; ";
   node->properties (&props);

   string p = props.text;
   if (p != "") p = p.substr (0, p.length () - 1);   // bez posledni mezery

   if (tree.nodes.size () == 0)
   {
      out->line (head + " {" + (p != "" ? " " + p + " " : string (" ")) + "}");
   }
   else
   {
      out->line (head + " {" + (p != "" ? " " + p : string ("")));
      out->depth ++;
      for (int i = 0; i < tree.nodes.size (); i ++)
         dump_node (out, tree.roles.get (i), tree.nodes.get (i), opt);
      out->close ();
   }
}

/* filtr: vychozi vypise vse, pri ladeni se upravi (viz dump-filter.inc) */
#include "dump-filter.inc"

/* --dump-ast=jmeno: Window, Window::open, N::Window::open (konec kvalifikovaneho
   jmena), trida i se vsemi deklaracemi uvnitr a mimo ni (Window::open mimo tridu) */
bool dump_name_match (CmmDecl * d, Sequence <string> * names)
{
   string q = dump_qual (d);
   if (q == "") return false;
   for (int i = 0; i < names->size (); i ++)
   {
      string n = names->get (i);
      if (q == n || dump_ends (q, "::" + n)) return true;
      string prefix = n + "::";
      if (q.length () > prefix.length () && q.substr (0, prefix.length ()) == prefix) return true;
      if (q.find ("::" + prefix) != string::npos) return true;
   }
   return false;
}

/* deklarace vhodna pro radku kontextu: pojmenovana, ne lokalni blok "(local)" */
static bool dump_context_decl (CmmDecl * d)
{
   if (d == nullptr) return false;
   string n = dump_name (d);
   return n != "" && n [0] != '(';
}

class DumpWalk
{
public:
   DumpOutput * out;
   DumpOptions * opt;

   DumpWalk () : out (nullptr), opt (nullptr) { }

   void children (CmmBasic * node, int depth, CmmDecl * ctx, bool named)
   {
      DumpTree tree;
      dump_children (node, &tree);
      for (int i = 0; i < tree.nodes.size (); i ++)
         walk (tree.roles.get (i), tree.nodes.get (i), depth + 1, ctx, true, named);
   }

   /* hidden: nektery predek nebyl vypsan => pred nalezem radka kontextu
      named: uzel lezi v podstromu vybranem podle jmena (nebo jmena nezadana) */
   void walk (string role, CmmBasic * node, int depth, CmmDecl * ctx, bool hidden, bool named)
   {
      if (node == nullptr) return;
      CmmDecl * d = node->toDecl ();
      CmmDecl * inner_ctx = dump_context_decl (d) ? d : ctx;

      if (! named)
      {
         if (d != nullptr && dump_name_match (d, &opt->names))
            named = true;
         else
         {
            children (node, depth, inner_ctx, false);
            return;
         }
      }

      int f = dump_filter (node, depth);
      if (f == dumpSkip) return;
      if (f == dumpAll)
      {
         if (hidden && ctx != nullptr)
            out->line ("// v " + dump_qual (ctx) + " " + dump_pos (ctx));
         dump_node (out, role, node, opt);
         return;
      }
      children (node, depth, inner_ctx, true);   // dumpSearch
   }
};

void dump_ast (DumpOutput * out, CmmItemSect * decl_list, DumpOptions * opt, string sys_dir)
{
   if (decl_list == nullptr) return;
   DumpWalk w;
   w.out = out;
   w.opt = opt;
   out->open ("Ast");
   for (CmmItem * item = decl_list->first; item != nullptr; item = item->next)
      if (! dump_is_system (item, opt, sys_dir))
         w.walk ("item", item, 0, nullptr, false, opt->names.size () == 0);
   out->close ();
}

/* ======================================================================

   Vstupni bod (cmm_main.cc)

   ====================================================================== */

void dump_run (CmmCompiler * parser, CmmItemSect * decl_list, DumpOptions * opt, string sys_dir)
{
   DumpOutput out;
   out.f = stdout;
   if (opt->out_name != "")
   {
      out.f = fopen (opt->out_name.c_str (), "w");
      if (out.f == nullptr)
         error ("Cannot write " + opt->out_name);
   }

   if (opt->decl)
      dump_declarations (&out, parser->global_scope, opt, sys_dir);

   if (opt->uses)
      dump_uses (&out, decl_list, opt, sys_dir);

   if (opt->ast)
      dump_ast (&out, decl_list, opt, sys_dir);

   if (out.f != stdout)
      fclose (out.f);
}

/* ======================================================================

   --dump-lowered: program tak, jak ho dostanou backendy (po semantickych pruchodech
   a loweringu), vypsany jako text C-- (ToCpp, product). Jmena podle deklaraci
   (pretizene funkce f__i, operatory operator_add), umele uzly loweringu jako
   pseudoprikazy __destroy, __return_value, __init. Deklarace z nahradnich hlavicek
   (include vedle cmm.bin, lib/) se vynechaji.

   ====================================================================== */

/* the names of the enums of the program (--lib-headers; stored by the parser, on_enum): an
   argument of a template that is an enum has no constructor and no destructor */
Dictionary <string, bool> tpl_enum_names;

class ToLowered : public ToCpp
{
public:
   string sys_dir;

   bool from_system (CmmBasic * item)
   {
      if (item == nullptr || sys_dir == "") return false;
      string name = recallFileName (item->src_file);
      string lib = sys_dir.substr (0, sys_dir.length () - string ("include").length ()) + "lib/";
      return name.substr (0, sys_dir.length () + 1) == sys_dir + "/" ||
             (lib.length () > 4 && name.substr (0, lib.length ()) == lib);
   }

   void send_declaration_list (CmmDeclSect * sect) override
   {
      if (sect != nullptr)
         for (CmmItem * item = sect->first; item != nullptr; item = item->next)
            if (! from_system (item))
               send_declaration (item);
   }

   /* jmeno podle deklarace: pruchody prejmenuji deklaraci (f => f__i, operator+ =>
      operator_add), uzel jmena si nese puvodni text */
   /* skryta promenna s konstruktorem (cm_tN, T (x) z pruchodu temps): argumenty jen
      v construction_list, deklarator je bez nich (Num a (1) ma argumenty v deklaratoru) */
   void custom_variable (CmmSimpleDecl * var) override
   {
      send_expr (var->type_spec);
      simple_item_declarator (var);
      if (var->init != nullptr)
         send_initializer (var->init);
      else if (var->construction_list.size () > 0 && convFunctionDeclarator (var->declarator) == nullptr)
      {
         send ("(");
         for (int k = 0; k < var->construction_list.size (); k ++)
         {
            if (k > 0) send (",");
            send_expr (var->construction_list.get (k));
         }
         send (")");
      }
      // int n = 0, m = 1; - the other declarators (they were lost in the text of an instance)
      if (var->continue_block != nullptr && var->continue_block->first != nullptr)
         send_continue_list (var->continue_block);
      send (";");
   }

   void send_expr (CmmExpr * expr) override
   {
      /* polozka v metode: vlastnik je metoda (konstruktor "(constructor)T") - jen jmeno */
      if (expr != nullptr && expr->kind == simpleName && expr->item_owner != nullptr)
         if (CmmSimpleDecl * od = convSimpleDecl (expr->item_owner->owner_var))
            if (od->is_function || od->is_constructor || is_func_decl (od))
            {
               CmmSimpleDecl * d = convSimpleDecl (expr->item_decl);
               send (d != nullptr && d->item_name != "" ? d->item_name : expr->toSimpleName ()->id);
               return;
            }
      if (expr != nullptr && expr->kind == simpleName)
         if (CmmSimpleDecl * d = convSimpleDecl (expr->item_decl))
            if (d->item_name != "" && d->item_name != expr->toSimpleName ()->id && d->mod_rename == "")
            {
               send (d->item_name);
               return;
            }
      ToCpp::send_expr (expr);
   }

   void send_destroy_stat (CmmDestroyStat * param) override
   {
      send ("__destroy");
      send ("(");
      send (param->var != nullptr ? param->var->item_name : string ("?"));
      send (")");
      send (";");
      style_new_line ();
   }

   void send_return_clean_stat (CmmReturnCleanStat * param) override
   {
      send ("{");
      style_new_line ();
      style_indent ();
      send ("__return_value");
      send ("=");
      send_expr (param->return_expr);
      send (";");
      style_new_line ();
      if (param->cleanup != nullptr)
         for (CmmItem * item = param->cleanup->first; item != nullptr; item = item->next)
            send_stat (item);
      send ("return");
      send ("__return_value");
      send (";");
      style_new_line ();
      style_unindent ();
      send ("}");
      style_new_line ();
   }

   void send_temp_init_stat (CmmTempInitStat * param) override
   {
      send ("__init");
      send ("(");
      send (param->var != nullptr ? param->var->item_name : string ("?"));
      if (param->elem > 0)
      {
         send ("[");
         send (IntToStr (param->elem - 1));
         send ("]");
      }
      CmmSimpleDecl * from = param->from;
      if (from != nullptr)
      {
         CmmExpr * v = from->init != nullptr && from->init->value != nullptr && from->init->value->toInitSimple () != nullptr ?
                       from->init->value->toInitSimple ()->inner_expr : nullptr;
         if (v != nullptr)
         {
            send (",");
            send_expr (v);
         }
         if (from->construction_list.size () > 0)
         {
            send (",");
            send_expr (from->type_spec);   // T (args)
            send ("(");
            for (int k = 0; k < from->construction_list.size (); k ++)
            {
               if (k > 0) send (",");
               send_expr (from->construction_list.get (k));
            }
            send (")");
         }
      }
      send (")");
      send (";");
      style_new_line ();
   }
};

/* sablony v AST (CMM_AST_TEMPLATES): vzor tridy vypsany s dosazenymi argumenty - jmeno
   parametru => text argumentu, jmeno sablony (Box, Box <T>) => jmeno instance (Box_int) */
class TplPrinter : public ToLowered
{
public:
   Dictionary <string, string> subst;
   string tpl_name;
   string alias;
   bool func_pattern = false;   // pattern of a function: only its own name (the first one) is the
   bool name_done = false;      // instance; f (...) in its body is a call of any overload of f

   /* T low = a, high = b; with T = int *: the text int * low = a, high = b declares high as an
      int - every declarator gets its own declaration */
   void custom_variable (CmmSimpleDecl * var) override
   {
      bool split = false;
      if (var->continue_block != nullptr && var->continue_block->first != nullptr)
      {
         CmmItem * ts = var->type_spec;
         for (int guard = 0; ts != nullptr && guard < 10; guard ++)
         {
            if (CmmConstSpecifier * cs = ts->toConstSpecifier ()) ts = cs->type_spec;
            else if (CmmDeclSpec * ds = ts->toDeclSpec ()) ts = ds->type_spec;
            else break;
         }
         CmmExpr * te = ts != nullptr ? ts->toExpr () : nullptr;
         if (te != nullptr && te->kind == simpleName && subst.contains (te->toSimpleName ()->id))
         {
            string a = subst.get (te->toSimpleName ()->id);
            while (a.length () > 0 && a [a.length () - 1] == ' ') a = a.substr (0, a.length () - 1);
            split = a.length () > 0 && (a [a.length () - 1] == '*' || a [a.length () - 1] == '&');
         }
      }
      if (! split)
      {
         ToLowered::custom_variable (var);
         return;
      }
      CmmDeclSect * rest = var->continue_block;
      var->continue_block = nullptr;
      ToLowered::custom_variable (var);
      var->continue_block = rest;
      for (CmmItem * c = rest->first; c != nullptr; c = c->next)
         if (CmmSimpleDecl * cd = c->toSimpleDecl ())
         {
            style_new_line ();
            send_expr (var->type_spec);
            send_continue_declaration (cd);
            send (";");
         }
   }

   /* --lib-headers: a method of a class template of a header has no body in the pattern, only
      its tokens (comp.cc cmm_lib_tpl_bodies): written after the declaration, the arguments in
      place of the parameters; the name of the template alone is the instance */
   /* the argument of a template is a type without a constructor and a destructor (int, a pointer) */
   static bool scalar_arg (string a)
   {
      if (a == "") return false;
      if (a [a.length () - 1] == '*') return true;
      // (an enum - Sequence <OutputStyle>: by its name, with or without the names of its scopes)
      if (tpl_enum_names.contains (a)) return true;
      // (a name with its scopes is an enum only with those scopes: QFontCache::Key is a class,
      // Qt::Key an enum - new (p) Key (akey) of QMap <QFontCache::Key, T>::node_create was written
      // as an assignment to the memory of the new node)
      size_t colons = a.rfind ("::");
      if (colons != string::npos && a.find ('<') == string::npos && a.find (' ') == string::npos) return false;
      if (colons != string::npos && tpl_enum_names.contains (a.substr (colons + 2))) return true;
      string first = a;
      size_t sp = first.find (' ');
      if (sp != string::npos) first = first.substr (0, sp);
      return first == "int" || first == "unsigned" || first == "signed" || first == "long" || first == "short" ||
             first == "char" || first == "bool" || first == "double" || first == "float";
   }

   static bool ends_with_star (string a)
   {
      return a.length () > 0 && a [a.length () - 1] == '*';
   }

   static int matching_paren (Sequence <string> & t, int open)
   {
      int depth = 0;
      for (int k = open; k < t.size (); k ++)
      {
         if (t.get (k) == "(") depth ++;
         else if (t.get (k) == ")") { depth --; if (depth == 0) return k; }
      }
      return -1;
   }

   /* Two forms that have a meaning only for classes, written for a parameter T that is a scalar
      type in this instance (QList <int>, QList <Item *>):
         p->~T ()            nothing is called: the expression p alone
         new (p) T (x)       no constructor: * reinterpret_cast <T *> (p) = (x)
      With a class they stay as they are: the parser reads them (lower_placement of comp.cc). */
   void scalar_forms (Sequence <string> & in, Sequence <string> & out)
   {
      for (int k = 0; k < in.size (); k ++)
      {
         string t = in.get (k);
         // T * j, * i; with T a pointer (QVector <QFormLayoutItem *>::realloc): the text would declare
         // QFormLayoutItem * * j, * i - i with one star less; every declarator gets its own T
         if (subst.contains (t) && ends_with_star (subst.get (t)) &&
             (k == 0 || in.get (k - 1) == ";" || in.get (k - 1) == "{" || in.get (k - 1) == "}") &&
             k + 1 < in.size () && in.get (k + 1) != "(" && in.get (k + 1) != "::" && in.get (k + 1) != "<")
         {
            int depth = 0;
            int end = -1;
            bool comma = false;
            for (int i = k + 1; i < in.size () && end < 0; i ++)
            {
               string u = in.get (i);
               if (u == "(" || u == "[" || u == "{") depth ++;
               else if (u == ")" || u == "]" || u == "}") { depth --; if (depth < 0) break; }
               else if (depth == 0 && u == ";") end = i;
               else if (depth == 0 && u == ",") comma = true;
            }
            if (end > 0 && comma)
            {
               Sequence <string> part, part_out;
               depth = 0;
               for (int i = k + 1; i <= end; i ++)
               {
                  string u = in.get (i);
                  if (u == "(" || u == "[" || u == "{") depth ++;
                  else if (u == ")" || u == "]" || u == "}") depth --;
                  if (depth == 0 && (u == "," || u == ";"))
                  {
                     out.add (t);
                     scalar_forms (part, part_out);
                     for (int j = 0; j < part_out.size (); j ++) out.add (part_out.get (j));
                     out.add (";");
                     part.clear ();
                     part_out.clear ();
                  }
                  else part.add (u);
               }
               k = end;
               continue;
            }
         }
         if ((t == "->" || t == ".") && k + 4 < in.size () && in.get (k + 1) == "~" && subst.contains (in.get (k + 2)) &&
             scalar_arg (subst.get (in.get (k + 2))) && in.get (k + 3) == "(" && in.get (k + 4) == ")")
         {
            k += 4;
            continue;
         }
         // typename A::B (x) in an expression (if (typename QHash <Key, Node>::const_iterator (i) ==
         // hash.constEnd ()) of QCache <K, T>::remove): read as a declaration in a condition -
         // written as static_cast < typename A::B > (x), the same conversion for a class
         if (t == "typename" && k > 0)
         {
            string before = in.get (k - 1);
            bool expression = before == "(" || before == "!" || before == "==" || before == "!=" || before == "&&" ||
                              before == "||" || before == "," || before == "=" || before == "return" || before == "?" || before == ":";
            int angle = 0;
            int open = -1;
            for (int i = k + 1; expression && i < in.size () && open < 0; i ++)
            {
               string u = in.get (i);
               if (u == "<") angle ++;
               else if (u == ">") angle --;
               else if (u == ">>") angle -= 2;
               else if (u == "(" && angle == 0) open = i;
               else if (angle == 0 && u != "::" && ! (u.length () > 0 && (isalnum ((unsigned char) u [0]) || u [0] == '_'))) break;
               else if (angle > 0 && (u == ";" || u == "{" || u == "}")) break;
            }
            if (open > k + 1)
            {
               out.add ("static_cast"); out.add ("<");
               for (int i = k; i < open; i ++) out.add (in.get (i));
               out.add (">");
               k = open - 1;   // (the parenthesis and the argument: the next tokens)
               continue;
            }
         }
         // T () with a scalar type (createNode (h, akey, T (), node) of QHash <K, V> with a pointer:
         // int * () cannot be read): the zero of the type
         if (subst.contains (t) && scalar_arg (subst.get (t)) && k + 2 < in.size () && in.get (k + 1) == "(" && in.get (k + 2) == ")" &&
             ! (k > 0 && in.get (k - 1) == "operator"))
         {
            out.add ("("); out.add ("("); out.add (t); out.add (")"); out.add ("0"); out.add (")");
            k += 2;
            continue;
         }
         if (t == "new" && k + 1 < in.size () && in.get (k + 1) == "(")
         {
            int close = matching_paren (in, k + 1);
            if (close > 0 && close + 2 < in.size () && subst.contains (in.get (close + 1)) &&
                scalar_arg (subst.get (in.get (close + 1))) && in.get (close + 2) == "(")
            {
               int close2 = matching_paren (in, close + 2);
               if (close2 > 0)
               {
                  string arg = subst.get (in.get (close + 1));
                  Sequence <string> place, value, place_out, value_out;
                  for (int i = k + 2; i < close; i ++) place.add (in.get (i));
                  for (int i = close + 3; i < close2; i ++) value.add (in.get (i));
                  scalar_forms (place, place_out);
                  scalar_forms (value, value_out);
                  out.add ("("); out.add ("*"); out.add ("reinterpret_cast"); out.add ("<"); out.add (arg + " *"); out.add (">"); out.add ("(");
                  for (int i = 0; i < place_out.size (); i ++) out.add (place_out.get (i));
                  out.add (")"); out.add ("=");
                  if (value_out.size () == 0) out.add ("0");
                  else
                  {
                     out.add ("(");
                     for (int i = 0; i < value_out.size (); i ++) out.add (value_out.get (i));
                     out.add (")");
                  }
                  out.add (")");
                  k = close2;
                  continue;
               }
            }
            // new (p) T; without arguments (QVector <T>::realloc of Qt 4: new (pNew ++) T;) with a
            // scalar: the zero of the type
            else if (close > 0 && close + 2 < in.size () && subst.contains (in.get (close + 1)) &&
                     scalar_arg (subst.get (in.get (close + 1))) && (in.get (close + 2) == ";" || in.get (close + 2) == ")" || in.get (close + 2) == ","))
            {
               string arg = subst.get (in.get (close + 1));
               Sequence <string> place, place_out;
               for (int i = k + 2; i < close; i ++) place.add (in.get (i));
               scalar_forms (place, place_out);
               out.add ("("); out.add ("*"); out.add ("reinterpret_cast"); out.add ("<"); out.add (arg + " *"); out.add (">"); out.add ("(");
               for (int i = 0; i < place_out.size (); i ++) out.add (place_out.get (i));
               out.add (")"); out.add ("="); out.add ("0"); out.add (")");
               k = close + 1;
               continue;
            }
         }
         out.add (t);
      }
   }

   void send_raw_body (CmmSimpleDecl * decl)
   {
      Sequence <string> * source = cmm_lib_tpl_bodies.get (decl);
      Sequence <string> rewritten;
      scalar_forms (* source, rewritten);
      Sequence <string> * tokens = & rewritten;
      style_new_line ();
      for (int k = 0; k < tokens->size (); k ++)
      {
         string t = tokens->get (k);
         if (subst.contains (t)) send (subst.get (t));
         else if (t == tpl_name && ! (k + 1 < tokens->size () && tokens->get (k + 1) == "<")) send (alias);
         else send (t);
         if (t == ";" || t == "{" || t == "}") style_new_line ();
      }
   }

   void custom_function (CmmSimpleDecl * func) override
   {
      if (func == nullptr || (func->body != nullptr && ! cmm_lib_tpl_raw_free.contains (func)) || ! cmm_lib_tpl_bodies.contains (func))
      {
         ToLowered::custom_function (func);
         return;
      }
      send_expr (func->type_spec);
      simple_item_declarator (func);
      send_raw_body (func);
   }

   void send_constructor_declaration (CmmConstructorDecl * param) override
   {
      if (param == nullptr || ! cmm_lib_tpl_bodies.contains (param)) { ToLowered::send_constructor_declaration (param); return; }
      bool save = param->a_deferred;
      param->a_deferred = true;
      ToLowered::send_constructor_declaration (param);
      param->a_deferred = save;
      send_raw_body (param);
   }

   void send_expr (CmmExpr * expr) override
   {
      // const T s T = Item *: ukazatel je konstantni (Item * const), ne Item (jako v C++)
      if (CmmConstSpecifier * cs = expr != nullptr ? expr->toConstSpecifier () : nullptr)
         if (CmmSimpleName * n = cs->type_spec != nullptr ? cs->type_spec->toSimpleName () : nullptr)
            if (subst.contains (n->id))
            {
               string a = subst.get (n->id);
               if (a.length () > 0 && a [a.length () - 1] == '*')
               {
                  send (a);
                  send ("const");
                  return;
               }
            }
      if (expr != nullptr && expr->kind == simpleName)
      {
         string id = expr->toSimpleName ()->id;
         if (subst.contains (id)) { send (subst.get (id)); return; }
         if (id == tpl_name && ! (func_pattern && name_done)) { name_done = true; send (alias); return; }
      }
      // T () and T (x) with T = a pointer (return T (); in qvariant_cast <QGraphicsItem *> of
      // Qt 4): QGraphicsItem * () cannot be read - the zero of the type, a cast
      if (CmmCallExpr * call = expr != nullptr ? expr->toCallExpr () : nullptr)
         if (call->left != nullptr && call->left->kind == simpleName && subst.contains (call->left->toSimpleName ()->id))
         {
            string a = subst.get (call->left->toSimpleName ()->id);
            while (a.length () > 0 && a [a.length () - 1] == ' ') a = a.substr (0, a.length () - 1);
            CmmItem * p1 = call->param_list != nullptr ? call->param_list->first : nullptr;
            if (a.length () > 0 && a [a.length () - 1] == '*' && (p1 == nullptr || (p1->next == nullptr && p1->toExpr () != nullptr)))
            {
               send ("("); send ("("); send (a); send (")");
               if (p1 == nullptr) send ("0");
               else { send ("("); send_expr (p1->toExpr ()); send (")"); }
               send (")");
               return;
            }
         }
      if (CmmTemplateName * tn = expr != nullptr ? expr->toTemplateName () : nullptr)
         if (get_simple_name (tn->left) == tpl_name)
         {
            send (alias);   // Box <T> uvnitr vzoru
            return;
         }
      ToCpp::send_expr (expr);
   }
};

/* Text of a part of a lambda expression for the class made of it (comp.cc on_lambda_value):
   a name of the body gets the text of prefix before it (cm_this -> for a member of the class
   of the method the expression is in) or is replaced by the text of whole ((* x) for a
   variable captured by reference, cm_this for this). */
class LambdaPrinter : public ToLowered
{
public:
   Dictionary <CmmBasic *, string> * prefix;
   Dictionary <CmmBasic *, string> * whole;

   void send_expr (CmmExpr * expr) override
   {
      if (expr != nullptr)
      {
         if (whole->contains (expr)) { send (whole->get (expr)); return; }
         if (prefix->contains (expr)) send (prefix->get (expr));
      }
      ToLowered::send_expr (expr);
   }
};

string lambda_part_text (CmmLambdaExpr * le, int part, Dictionary <CmmBasic *, string> & prefix, Dictionary <CmmBasic *, string> & whole)
{
   LambdaPrinter out;
   out.prefix = & prefix;
   out.whole = & whole;
   if (part == 0 && le->parameters != nullptr) out.send_parameter_declaration_list (le->parameters);
   if (part == 1 && le->result_type != nullptr) out.send_type_id (le->result_type);
   if (part == 2 && le->body != nullptr) out.send_compound_stat (le->body);
   return out.toString ();
}

string tpl_instance_text (CmmDecl * inner, string tpl_name, string alias, Sequence <string> & params, Sequence <string> & args)
{
   TplPrinter out;
   out.tpl_name = tpl_name;
   out.alias = alias;
   for (int k = 0; k < params.size () && k < args.size (); k ++)
      out.subst.store (params.get (k), args.get (k));
   CmmClass * cls = inner->toClass ();
   // (--lib-headers: qDeleteAll (const Container & c) { qDeleteAll (c.begin (), c.end ()); })
   out.func_pattern = cls == nullptr && cmm_lib_main != "" && inner->toSimpleDecl () != nullptr;
   string save_name = cls != nullptr ? cls->name : string ("");
   string save_item = cls != nullptr ? cls->item_name : string ("");
   if (cls != nullptr) { cls->name = alias; cls->item_name = alias; }
   out.send_stat (inner);
   if (cls != nullptr) { cls->name = save_name; cls->item_name = save_item; }
   return out.toString ();
}

void dump_lowered (CmmDeclSect * decl_list, string file_name, string sys_dir)
{
   ToLowered out;
   out.sys_dir = sys_dir;
   out.open (file_name);
   out.send_program (decl_list);
   out.close ();
   out.store ();
}

CLOSE_NAMESPACE
