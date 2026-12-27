/* cpp-lib.cc - C++ classes and functions of library headers (cmm.bin -isystem, comp.cc lib_parse):
   what the gcc plugin gave as attributes is computed here from the declarations.

   Step 1: names of the symbols by the Itanium C++ ABI (cpp_lib_symbol): nested names,
   constructors (C1) and destructors (D1), operators, const methods, pointers, references,
   cv qualifiers, typedef => its type, template instances (QFlags <Qt::WindowType>),
   substitutions (S_, S0_, ...).  A function whose name cannot be written (type depending on
   a template parameter, alias template, pointer to member) has no symbol (""). */

#include "cpp-lib.h"
#include "cmm-app.h"   // cmm --dcl
#include "str.h"
#include "conv.h"
#include "inf.h"
#include "textio.h"   // recallFileName

OPEN_NAMESPACE

Dictionary <CmmSimpleDecl *, bool> cmm_lib_inline;      // function with a body in the header
Dictionary <CmmSimpleDecl *, bool> cmm_lib_c_linkage;   // declared in extern "C"
Dictionary <CmmSimpleDecl *, int> cmm_lib_special;      // = delete (1), = default (2), = 0 (3)
Dictionary <CmmSimpleDecl *, bool> cmm_lib_friend;      // friend function declared in a class
Dictionary <string, bool> cmm_lib_star_names;           // struct { ... } * p; - place of p
Dictionary <CmmClass *, bool> cmm_lib_alignas;          // class with alignas (...) inside
Dictionary <CmmExpr *, bool> cmm_elvis;                 // a ?: b - the conditional expression made of it (comp.cc on_cond_middle)
Dictionary <CmmClass *, bool> cmm_class_packed;         // struct { ... } __attribute__ ((packed))
Dictionary <string, string> cmm_symbol_redirect;        // T f () __asm__ ("name"): f => the symbol of the linker
Dictionary <string, bool> cmm_weak_names;               // __attribute__ ((weak)) before the definition of a function: its name
Dictionary <string, bool> cmm_ctor_names;               // __attribute__ ((constructor)) ...
Dictionary <string, long> cmm_var_aligned;              // T name [n] __attribute__ ((aligned (N))): name => N
Dictionary <CmmClass *, long> cmm_class_aligned;        // struct { ... } __attribute__ ((aligned (N)))

string cmm_linker_name (string name)
{
   if (cmm_symbol_redirect.contains (name)) return cmm_symbol_redirect.get (name);
   return name;
}

/* instance of a class template of a library header (QList_int) => the name that made it
   (QList <int>: the template and its arguments); arguments taken from the defaults as texts */
Dictionary <CmmClass *, bool> cmm_lib_named_member;   // class of struct { ... } name; in a class
Dictionary <CmmClass *, CmmTemplateName *> cmm_lib_inst_name;
Dictionary <CmmClass *, string> cmm_lib_inst_defaults;   // "\t" between them
Dictionary <CmmClass *, bool> cmm_lib_defaulted_ctor;   // classes of headers with T () = default; (the member is left out)

/* the class, or the template it is an instance of, declares T () = default; */
bool cpp_lib_defaulted_ctor (CmmClass * cls)
{
   cls = complete_class (cls);
   if (cls == nullptr) return false;
   if (cmm_lib_defaulted_ctor.contains (cls)) return true;
   if (cmm_lib_inst_name.contains (cls))
   {
      CmmTemplateName * tn = cmm_lib_inst_name.get (cls);
      CmmExpr * left = tn != nullptr ? tn->left : nullptr;
      if (left != nullptr)
         if (CmmCompoundName * cn = left->toCompoundName ()) left = cn->right;
      CmmClass * pattern = left != nullptr && left->item_decl != nullptr ? left->item_decl->toClass () : nullptr;
      if (pattern != nullptr)
      {
         if (cmm_lib_defaulted_ctor.contains (pattern)) return true;
         CmmClass * full = complete_class (pattern);
         if (full != nullptr && cmm_lib_defaulted_ctor.contains (full)) return true;
      }
   }
   return false;
}

Dictionary <string, CmmTypedef *> cmm_lib_default_types;   // text of a default value that is a type => typedef of it

/* friend bool operator== (...) declared in a class is a function of the enclosing namespace */
static bool m_is_friend (CmmSimpleDecl * f)
{
   if (cmm_lib_friend.contains (f)) return true;
   if (CmmDeclSpec * ds = f->type_spec != nullptr ? f->type_spec->toDeclSpec () : nullptr)
      if (ds->a_friend) return true;
   return false;
}

/* = delete, = default, = 0 of a function of a library header: 1, 2, 3 (0 = none) */
int cpp_lib_special (CmmSimpleDecl * f)
{
   if (cmm_lib_special.contains (f)) return cmm_lib_special.get (f);
   if (CmmConstructorDecl * c = f->toConstructorDecl ())
   {
      if (c->a_delete) return 1;
      if (c->a_default) return 2;
      if (c->a_pure) return 3;
   }
   if (f->init != nullptr)
   {
      if (f->init->a_delete) return 1;
      if (f->init->a_default) return 2;
   }
   return 0;
}

/* ======================================================================

   Tree of a mangled type

   ====================================================================== */

enum MKind { M_BUILTIN, M_PTR, M_REF, M_RREF, M_CONST, M_VOLATILE, M_NAME, M_STD, M_FUNC, M_VALUE, M_LOCAL };

class MNode
{
public:
   MKind kind;
   string text;               // M_BUILTIN: code, M_NAME: identifier, M_VALUE: literal (Li5E),
                              // M_LOCAL: Z <symbol of the function> E (the scope of a class declared in its body)
   MNode * child;             // M_PTR, M_REF, M_RREF, M_CONST, M_VOLATILE; M_FUNC: result
   MNode * prefix;            // M_NAME: enclosing namespace or class (nullptr = global)
   bool has_args;             // M_NAME: template instance
   Sequence <MNode *> kids;   // M_NAME: template arguments, M_FUNC: parameters
   MNode () : kind (M_BUILTIN), text (""), child (nullptr), prefix (nullptr), has_args (false) { }
};

static MNode * m_new (MKind kind, MNode * child)
{
   MNode * n = new MNode;
   n->kind = kind;
   n->child = child;
   return n;
}

static string m_canon (MNode * n);

static string m_source_name (string id)
{
   return IntToStr ((int) id.length ()) + id;
}

static string m_args_canon (MNode * n)
{
   string r = "I";
   for (int i = 0; i < n->kids.size (); i ++) r = r + m_canon (n->kids.get (i));
   return r + "E";
}

/* key of a name without N ... E (prefix and name), noargs: the template itself */
static string m_key (MNode * n, bool noargs)
{
   if (n->kind == M_STD) return "St";
   if (n->kind == M_LOCAL) return n->text;
   string r = n->prefix != nullptr ? m_key (n->prefix, false) : string ("");
   r = r + m_source_name (n->text);
   if (n->has_args && ! noargs) r = r + m_args_canon (n);
   return r;
}

/* mangled type without substitutions (identity of a substitution candidate) */
static string m_canon (MNode * n)
{
   switch (n->kind)
   {
      case M_BUILTIN: return n->text;
      case M_VALUE: return n->text;
      case M_PTR: return "P" + m_canon (n->child);
      case M_REF: return "R" + m_canon (n->child);
      case M_RREF: return "O" + m_canon (n->child);
      case M_CONST: return "K" + m_canon (n->child);
      case M_VOLATILE: return "V" + m_canon (n->child);
      case M_STD: return "St";
      case M_LOCAL: return n->text;
      case M_FUNC:
      {
         string r = "F" + m_canon (n->child);
         for (int i = 0; i < n->kids.size (); i ++) r = r + m_canon (n->kids.get (i));
         if (n->kids.size () == 0) r = r + "v";
         return r + "E";
      }
      case M_NAME:
         if (n->prefix == nullptr) return m_key (n, false);
         if (n->prefix->kind == M_STD || n->prefix->kind == M_LOCAL) return m_key (n, false);
         return "N" + m_key (n, false) + "E";
   }
   return "";
}

/* ======================================================================

   Output with substitutions

   ====================================================================== */

/* A name of a class declared in the body of a function is Z <function> E <name>, and the part
   Z ... E stands before the N of a nested name (_ZZN6Engine3runEiEN7RowData4initEv). Mangler::name
   gives it between the marks \001 and \002 at the start; m_local takes it away from the name. */
static string m_local (string & r)
{
   if (r.length () == 0 || r [0] != '\001') return "";
   int end = (int) r.find ('\002');
   string local = r.substr (1, end - 1);
   r = r.substr (end + 1);
   return local;
}

class Mangler
{
public:
   Sequence <string> subs;

   int find (string key)
   {
      for (int i = 0; i < subs.size (); i ++)
         if (subs.get (i) == key) return i;
      return -1;
   }

   string code (int inx)
   {
      if (inx == 0) return "S_";
      int n = inx - 1;
      string digits = "";
      string chars = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
      if (n == 0) digits = "0";
      while (n > 0)
      {
         digits = chars.substr (n % 36, 1) + digits;
         n = n / 36;
      }
      return "S" + digits + "_";
   }

   void add (string key)
   {
      if (find (key) < 0) subs.add (key);
   }

   string args (MNode * n)
   {
      string r = "I";
      for (int i = 0; i < n->kids.size (); i ++) r = r + type (n->kids.get (i));
      return r + "E";
   }

   /* name with its prefix, without N ... E; nested: the result needs N ... E */
   string name (MNode * n, bool & nested)
   {
      if (n->kind == M_STD) return "St";
      if (n->kind == M_LOCAL) return "\001" + n->text + "\002";
      // std::string: the standard abbreviation Ss (not a candidate of a substitution) - the name
      // g++ writes with the old ABI of the library (-D_GLIBCXX_USE_CXX11_ABI=0), where
      // std::string is one pointer as in cmm (qview/build-cmm.sh)
      if (n->kind == M_NAME && ! n->has_args && n->text == "string" && n->prefix != nullptr && n->prefix->kind == M_STD)
         return "Ss";
      string k = m_key (n, false);
      int inx = find (k);
      if (inx >= 0) return code (inx);
      string r = "";
      if (n->has_args)
      {
         string nk = m_key (n, true);
         int ninx = find (nk);
         // the standard abbreviations of the templates std::allocator and std::basic_string (not
         // candidates of a substitution themselves; the name with its arguments is one)
         bool in_std = n->prefix != nullptr && n->prefix->kind == M_STD;
         // std::ostream, std::istream, std::iostream (basic_ostream <char, char_traits <char> >):
         // the whole name is one abbreviation, not a candidate of a substitution
         if (in_std && (n->text == "basic_ostream" || n->text == "basic_istream" || n->text == "basic_iostream") &&
             m_args_canon (n) == "IcSt11char_traitsIcEE")
            return n->text == "basic_ostream" ? "So" : n->text == "basic_istream" ? "Si" : "Sd";
         if (in_std && n->text == "allocator") r = "Sa";
         else if (in_std && n->text == "basic_string") r = "Sb";
         else if (ninx >= 0) r = code (ninx);
         else
         {
            if (n->prefix != nullptr)
            {
               r = name (n->prefix, nested);
               if (n->prefix->kind != M_STD && n->prefix->kind != M_LOCAL) nested = true;
            }
            r = r + m_source_name (n->text);
            add (nk);
         }
         r = r + args (n);
         add (k);
         return r;
      }
      if (n->prefix != nullptr)
      {
         r = name (n->prefix, nested);
         if (n->prefix->kind != M_STD && n->prefix->kind != M_LOCAL) nested = true;
      }
      r = r + m_source_name (n->text);
      add (k);
      return r;
   }

   string type (MNode * n)
   {
      switch (n->kind)
      {
         case M_BUILTIN: return n->text;
         case M_VALUE: return n->text;
         case M_STD: return "St";
         case M_LOCAL: return "";
         case M_NAME:
         {
            bool nested = false;
            string r = name (n, nested);
            string local = m_local (r);
            return local + (nested ? "N" + r + "E" : r);
         }
         case M_FUNC:
         {
            string k = m_canon (n);
            int inx = find (k);
            if (inx >= 0) return code (inx);
            string r = "F" + type (n->child);   // the result first: its substitutions come before those of the parameters
            r = r + params (n->kids);
            r = r + "E";
            add (k);
            return r;
         }
         default:
         {
            string k = m_canon (n);
            int inx = find (k);
            if (inx >= 0) return code (inx);
            string letter = n->kind == M_PTR ? "P" : n->kind == M_REF ? "R" : n->kind == M_RREF ? "O" :
                            n->kind == M_CONST ? "K" : "V";
            string r = letter + type (n->child);
            add (k);
            return r;
         }
      }
   }

   string params (Sequence <MNode *> & list)
   {
      if (list.size () == 0) return "v";
      string r = "";
      for (int i = 0; i < list.size (); i ++) r = r + type (list.get (i));
      return r;
   }
};

/* ======================================================================

   Declarations => tree

   ====================================================================== */

static MNode * m_type (CmmItem * spec, CmmDeclarator * declarator, int depth);
static CmmDecl * m_name_decl (CmmExpr * e);
static MNode * m_instance_name (CmmDecl * decl);
static string m_class_text (CmmClass * cls);

/* scope of a declaration (namespace, class) as a name; ok = false: cannot be written */
Dictionary <CmmDecl *, string> cmm_lib_inline_ns;   // classes declared in an inline namespace => its name

static MNode * m_scope (CmmScope * scope, bool & ok);

/* the scope of a declaration; a class of an inline namespace (its declarations are in the
   enclosing namespace for cmm) has the name of that namespace before its own */
static MNode * m_decl_prefix (CmmDecl * decl, bool & ok)
{
   MNode * up = m_scope (decl->item_context, ok);
   if (! cmm_lib_inline_ns.contains (decl)) return up;
   MNode * n = m_new (M_NAME, nullptr);
   n->text = cmm_lib_inline_ns.get (decl);
   n->prefix = up;
   return n;
}

static MNode * m_scope (CmmScope * scope, bool & ok)
{
   if (scope == nullptr) return nullptr;
   if (CmmNamespace * ns = scope->toNamespace ())
   {
      if (ns->item_name == "") return nullptr;   // global
      MNode * up = m_scope (ns->item_context, ok);
      if (ns->item_name == "std" && up == nullptr) return m_new (M_STD, nullptr);
      MNode * n = m_new (M_NAME, nullptr);
      n->text = ns->item_name;
      n->prefix = up;
      return n;
   }
   if (CmmClass * cls = scope->toClass ())
   {
      if (cmm_lib_inst_name.contains (cls))
      {
         MNode * in = m_instance_name (cls);
         if (in == nullptr) ok = false;
         return in;
      }
      // a class template (no arguments known here) and a hidden specialization have no name
      if (cls->template_decl != nullptr || cls->item_name == "" ||
          (int) cls->item_name.find ("__cm_lib_spec_") >= 0)
      {
         ok = false;
         return nullptr;
      }
      MNode * n = m_new (M_NAME, nullptr);
      n->text = m_class_text (cls);
      n->prefix = m_decl_prefix (cls, ok);
      return n;
   }
   // the body of a function (a class declared in it): Z <symbol of the function> E
   for (CmmScope * s = scope; s != nullptr; s = s->item_context)
   {
      if (s->toNamespace () != nullptr || s->toClass () != nullptr) break;
      if (CmmSimpleDecl * fn = s->toSimpleDecl ())
         if (fn->is_function || is_ctor_decl (fn) || is_dtor_decl (fn))
         {
            string sym = cpp_lib_symbol (fn);
            if (sym == "") break;
            MNode * n = m_new (M_LOCAL, nullptr);
            n->text = "Z" + (sym.substr (0, 2) == "_Z" ? sym.substr (2) : m_source_name (sym)) + "E";
            return n;
         }
   }
   ok = false;
   return nullptr;
}

static MNode * m_template_name (CmmClass * cls, CmmTemplateName * tpl, string defaults, int depth);

/* an instance of a class template of a library header: QList <int> in place of QList_int */
static MNode * m_instance_name (CmmDecl * decl)
{
   CmmClass * cls = decl != nullptr ? decl->toClass () : nullptr;
   if (cls == nullptr || ! cmm_lib_inst_name.contains (cls)) return nullptr;
   CmmTemplateName * tpl = cmm_lib_inst_name.get (cls);
   CmmClass * pattern = tpl->left != nullptr ? complete_class (convClass (m_name_decl (tpl->left))) : nullptr;
   if (pattern == nullptr) return nullptr;
   return m_template_name (pattern, tpl, cmm_lib_inst_defaults.contains (cls) ? cmm_lib_inst_defaults.get (cls) : string (""), 0);
}

/* name of a class in a symbol: a nested class is renamed later (Outer_Inner, lowering of nested
   classes) - its name in the source */
static string m_class_text (CmmClass * cls)
{
   if (cls->name != "" && cls->name != cls->item_name && cls->item_context != nullptr)
      if (CmmClass * outer = cls->item_context->toClass ())
         if (cls->item_name == outer->item_name + "_" + cls->name) return cls->name;
   return cls->item_name;
}

static MNode * m_decl_name (CmmDecl * decl)
{
   if (decl != nullptr && decl->toClass () != nullptr && cmm_lib_inst_name.contains (decl->toClass ()))
      return m_instance_name (decl);
   bool ok = true;
   MNode * n = m_new (M_NAME, nullptr);
   n->text = decl->toClass () != nullptr ? m_class_text (decl->toClass ()) : decl->item_name;
   n->prefix = m_decl_prefix (decl, ok);
   if (! ok || n->text == "") return nullptr;
   // FILE of the built-in stdio.h: in glibc typedef struct _IO_FILE FILE (QFile::open (FILE *, ...))
   if (n->text == "FILE" && n->prefix == nullptr && decl->toClass () != nullptr) n->text = "_IO_FILE";
   return n;
}

static MNode * m_simple (CmmSimpleType * t)
{
   string c = "";
   if (t->a_void) c = "v";
   else if (t->a_bool) c = "b";
   else if (t->a_wchar) c = "w";
   else if (t->a_float) c = "f";
   else if (t->a_long_double) c = "e";
   else if (t->a_double) c = "d";
   else if (t->a_char) c = t->a_unsigned ? "h" : t->a_signed ? "a" : "c";
   else if (t->a_short) c = t->a_unsigned ? "t" : "s";
   else if (t->a_long_long) c = t->a_unsigned ? "y" : "x";
   else if (t->a_long) c = t->a_unsigned ? "m" : "l";
   else c = t->a_unsigned ? "j" : "i";
   MNode * n = m_new (M_BUILTIN, nullptr);
   n->text = c;
   return n;
}

/* class of the function whose symbol is written: a definition outside of the class names the
   types of the class without the class (QDirIterator::QDirIterator (..., IteratorFlags flags)) */
static CmmClass * m_member_scope = nullptr;

static CmmDecl * m_name_decl (CmmExpr * e)
{
   if (e == nullptr) return nullptr;
   if (e->item_decl != nullptr) return e->item_decl;
   if (CmmCompoundName * cn = e->toCompoundName ())
      if (cn->right != nullptr) return cn->right->item_decl;
   if (CmmGlobalName * gn = e->toGlobalName ())
      if (gn->inner_name != nullptr) return gn->inner_name->item_decl;
   if (CmmSimpleName * sn = e->toSimpleName ())
   {
      CmmClass * cls = complete_class (m_member_scope);
      for (int depth = 0; cls != nullptr && cls->members != nullptr && depth < 20; depth ++)
      {
         for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
            if (CmmDecl * d = item->toDecl ())
               if (d->item_name == sn->id && (d->toTypedef () != nullptr || d->toClass () != nullptr || d->toEnum () != nullptr))
                  return d;
         cls = complete_class (base_class (cls));
      }
   }
   return nullptr;
}

string cpp_lib_known_typedef (string name);

static MNode * m_spec (CmmItem * spec, int depth)
{
   if (spec == nullptr || depth > 40) return nullptr;
   if (CmmDeclSpec * ds = spec->toDeclSpec ()) return m_spec (ds->type_spec, depth + 1);
   if (CmmConstSpecifier * cs = spec->toConstSpecifier ())
   {
      MNode * inner = m_spec (cs->type_spec, depth + 1);
      if (inner == nullptr) return nullptr;
      if (inner->kind == M_CONST) return inner;
      if (inner->kind == M_VOLATILE) return m_new (M_VOLATILE, m_new (M_CONST, inner->child));   // order V K
      return m_new (M_CONST, inner);
   }
   if (CmmVolatileSpecifier * vs = spec->toVolatileSpecifier ())
   {
      MNode * inner = m_spec (vs->type_spec, depth + 1);
      return inner == nullptr ? nullptr : m_new (M_VOLATILE, inner);
   }
   if (CmmSimpleType * st = spec->toSimpleType ()) return m_simple (st);
   if (CmmTypename * tn = spec->toTypename ()) return m_spec (tn->qual_name, depth + 1);
   if (CmmClass * c = spec->toClass ()) return m_decl_name (complete_class (c));   // typedef struct X Y;
   if (CmmEnum * en = spec->toEnum ()) return m_decl_name (en);

   CmmExpr * e = spec->toExpr ();
   if (e == nullptr) return nullptr;
   CmmTemplateName * tpl = e->toTemplateName ();
   // (std::pair <const int, int>: the template name after the qualifier)
   if (tpl == nullptr)
      if (CmmCompoundName * qn = e->toCompoundName ())
         if (qn->right != nullptr) tpl = qn->right->toTemplateName ();
   CmmDecl * d = tpl != nullptr ? m_name_decl (tpl->left) : m_name_decl (e);
   // (an alias template with its arguments: the typedef made for this use, comp.cc)
   if (tpl != nullptr && tpl->item_decl != nullptr)
      if (CmmTypedef * at = tpl->item_decl->toTypedef ())
         if (at->template_decl == nullptr) { d = at; tpl = nullptr; }
   // (the instance this name denotes: with the arguments taken from the defaults -
   // basic_string <char> is basic_string <char, char_traits <char>, allocator <char> >)
   if (tpl != nullptr && tpl->item_decl != nullptr)
      if (CmmClass * ic = tpl->item_decl->toClass ())
         if (ic->template_decl == nullptr && cmm_lib_inst_name.contains (complete_class (ic)))
            return m_decl_name (complete_class (ic));
   if (d == nullptr) return nullptr;

   if (CmmTypedef * td = d->toTypedef ())
   {
      string known = cpp_lib_known_typedef (td->item_name);
      if (known != "")
      {
         MNode * kn = m_new (M_BUILTIN, nullptr);
         kn->text = known;
         return kn;
      }
      if (td->template_decl != nullptr || tpl != nullptr) return nullptr;   // alias template
      if (td->type_spec == nullptr) return nullptr;
      // typedef struct { ... } X; - the name of the typedef is the name of the class
      if (CmmClass * tc = td->type_spec->toClass ())
         if (tc->item_name == "")
         {
            CmmDeclarator * top = td->declarator;
            if (top != nullptr && top->toBasicDeclarator () != nullptr) return m_decl_name (td);
         }
      return m_type (td->type_spec, td->declarator, depth + 1);
   }
   if (CmmClass * cls = d->toClass ())
   {
      cls = complete_class (cls);
      if (tpl != nullptr)
      {
         // template instance: the name of the template and its arguments
         if (cls->template_decl == nullptr) return nullptr;
         return m_template_name (cls, tpl, "", depth);
      }
      return m_decl_name (cls);   // (a class template without arguments: m_scope refuses it)
   }
   if (CmmEnum * en = d->toEnum ()) return m_decl_name (en);
   return nullptr;
}

/* QList <int>: the name of the template cls with the arguments of tpl (and the texts of the
   arguments taken from the defaults: only numbers can be written) */
static MNode * m_template_name (CmmClass * cls, CmmTemplateName * tpl, string defaults, int depth)
{
   if (depth > 40) return nullptr;
   bool ok = true;
   MNode * n = m_new (M_NAME, nullptr);
   n->text = cls->item_name;
   n->prefix = m_decl_prefix (cls, ok);
   if (! ok) return nullptr;
   n->has_args = true;
   for (CmmTemplateArg * a = tpl->template_args != nullptr ? tpl->template_args->first : nullptr; a != nullptr; a = a->next)
   {
      MNode * arg = nullptr;
      if (a->const_value != nullptr && a->const_value->toIntValue () != nullptr)
      {
         arg = m_new (M_VALUE, nullptr);
         arg->text = "Li" + a->const_value->toIntValue ()->value + "E";
      }
      else if (CmmSimpleDecl * sd = a->value != nullptr ? a->value->toSimpleDecl () : nullptr)
         arg = m_type (sd->type_spec, sd->declarator, depth + 1);
      // a value that is not written as a number - the name of an item of an enum, a constant,
      // an expression (Matrix <Item *, ColumnCount>): its value, as a parameter of the type int
      long long cv = 0;
      CmmExpr * ve = a->value != nullptr ? a->value->toExpr () : nullptr;
      if (ve == nullptr && a->value != nullptr)
         if (CmmSimpleDecl * vd = a->value->toSimpleDecl ())   // (a name read as the name of a type)
            if (vd->type_spec != nullptr) ve = vd->type_spec->toExpr ();
      if (arg == nullptr && ve != nullptr && c_const_int (ve, cv))
      {
         arg = m_new (M_VALUE, nullptr);
         arg->text = "Li" + (cv < 0 ? "n" + LongToStr ((long) - cv) : LongToStr ((long) cv)) + "E";
      }
      if (arg == nullptr) return nullptr;
      n->kids.add (arg);
   }
   while (defaults != "")
   {
      int tab = (int) defaults.find ("\t");
      string one = tab >= 0 ? defaults.substr (0, tab) : defaults;
      defaults = tab >= 0 ? defaults.substr (tab + 1) : string ("");
      if (one == "") return nullptr;
      bool number = true;
      for (int i = 0; i < (int) one.length (); i ++)
         if (one [i] < '0' || one [i] > '9') number = false;
      MNode * arg = nullptr;
      if (one == "true" || one == "false")
      {
         arg = m_new (M_VALUE, nullptr);
         arg->text = one == "true" ? "Lb1E" : "Lb0E";
      }
      else if (number)
      {
         arg = m_new (M_VALUE, nullptr);
         arg->text = "Li" + one + "E";
      }
      else
      {
         // a type (template <class T, class A = std::allocator <T> > class vector)
         CmmTypedef * td = cmm_lib_default_types.contains (one) ? cmm_lib_default_types.get (one) : nullptr;
         if (td == nullptr || td->type_spec == nullptr) return nullptr;
         arg = m_type (td->type_spec, td->declarator, depth + 1);
         if (arg == nullptr) return nullptr;
      }
      n->kids.add (arg);
   }
   return n;
}

static MNode * m_param (CmmItem * item, int depth);

static MNode * m_declarator (CmmDeclarator * d, MNode * base, int depth)
{
   if (base == nullptr || depth > 40) return nullptr;
   if (d == nullptr) return base;
   if (CmmPointerDeclarator * p = d->toPointerDeclarator ())
   {
      MNode * t = m_new (M_PTR, base);
      if (p->cv_spec != nullptr && p->cv_spec->cv_const) t = m_new (M_CONST, t);
      return m_declarator (p->inner_declarator, t, depth + 1);
   }
   if (CmmReferenceDeclarator * r = d->toReferenceDeclarator ())
      return m_declarator (r->inner_declarator, m_new (r->a_rrvalue ? M_RREF : M_REF, base), depth + 1);
   if (CmmArrayDeclarator * a = d->toArrayDeclarator ())
      return m_declarator (a->inner_declarator, m_new (M_PTR, base), depth + 1);   // parameter: array => pointer
   if (CmmFunctionDeclarator * f = d->toFunctionDeclarator ())
   {
      MNode * t = m_new (M_FUNC, base);
      if (f->parameters != nullptr)
         for (CmmItem * item = f->parameters->first; item != nullptr; item = item->next)
         {
            MNode * p = m_param (item, depth + 1);
            if (p == nullptr) return nullptr;
            t->kids.add (p);
         }
      if (t->kids.size () == 1 && t->kids.get (0)->kind == M_BUILTIN && t->kids.get (0)->text == "v") t->kids.clear ();
      return m_declarator (f->inner_declarator, t, depth + 1);
   }
   if (CmmNestedDeclarator * n = d->toNestedDeclarator ())
      return m_declarator (n->inner_declarator, base, depth + 1);
   if (CmmBasicDeclarator * b = d->toBasicDeclarator ())
   {
      if (b->member_pointer) return nullptr;
      return base;
   }
   if (d->toEmptyDeclarator () != nullptr) return base;
   return nullptr;
}

static MNode * m_type (CmmItem * spec, CmmDeclarator * declarator, int depth)
{
   return m_declarator (declarator, m_spec (spec, depth), depth);
}

/* type of a parameter: top level const is not part of the name, ... => z */
static MNode * m_param (CmmItem * item, int depth)
{
   if (item == nullptr) return nullptr;
   if (item->toDotsParam () != nullptr)
   {
      MNode * z = m_new (M_BUILTIN, nullptr);
      z->text = "z";
      return z;
   }
   CmmSimpleDecl * p = item->toSimpleDecl ();
   if (p == nullptr || p->a_pack) return nullptr;
   MNode * t = m_type (p->type_spec, p->declarator, depth);
   if (t != nullptr && t->kind == M_CONST) t = t->child;
   return t;
}

/* ======================================================================

   Functions

   ====================================================================== */

static CmmSpecialFuction * m_operator (CmmSimpleDecl * f)
{
   CmmDeclarator * d = f->declarator;
   for (int guard = 0; d != nullptr && guard < 40; guard ++)
   {
      if (CmmBasicDeclarator * b = d->toBasicDeclarator ())
      {
         CmmName * n = b->qual_name;
         if (n == nullptr) return nullptr;
         if (CmmCompoundName * cn = n->toCompoundName ()) n = cn->right;
         return n != nullptr ? n->toSpecialFuction () : nullptr;
      }
      d = d->inner_declarator;
   }
   return nullptr;
}

/* code of an operator; params: number of parameters with this */
static string m_operator_code (CmmSpecialFuction * s, int params)
{
   if (s->conv != nullptr) return "";
   if (s->spec_new) return s->spec_new_array ? "na" : "nw";
   if (s->spec_delete) return s->spec_delete_array ? "da" : "dl";
   if (s->spec_add) return params == 1 ? "ps" : "pl";
   if (s->spec_sub) return params == 1 ? "ng" : "mi";
   if (s->spec_mul) return params == 1 ? "de" : "ml";
   if (s->spec_and) return params == 1 ? "ad" : "an";
   if (s->spec_div) return "dv";
   if (s->spec_mod) return "rm";
   if (s->spec_xor) return "eo";
   if (s->spec_or) return "or";
   if (s->spec_not) return "co";
   if (s->spec_log_not) return "nt";
   if (s->spec_assign) return "aS";
   if (s->spec_lt) return "lt";
   if (s->spec_gt) return "gt";
   if (s->spec_add_assign) return "pL";
   if (s->spec_sub_assign) return "mI";
   if (s->spec_mul_assign) return "mL";
   if (s->spec_div_assign) return "dV";
   if (s->spec_mod_assign) return "rM";
   if (s->spec_xor_assign) return "eO";
   if (s->spec_and_assign) return "aN";
   if (s->spec_or_assign) return "oR";
   if (s->spec_shl) return "ls";
   if (s->spec_shr) return "rs";
   if (s->spec_shl_assign) return "lS";
   if (s->spec_shr_assign) return "rS";
   if (s->spec_eq) return "eq";
   if (s->spec_ne) return "ne";
   if (s->spec_le) return "le";
   if (s->spec_ge) return "ge";
   if (s->spec_log_and) return "aa";
   if (s->spec_log_or) return "oo";
   if (s->spec_inc) return "pp";
   if (s->spec_dec) return "mm";
   if (s->spec_comma) return "cm";
   if (s->spec_member_deref) return "pm";
   if (s->spec_deref) return "pt";
   if (s->spec_call) return "cl";
   if (s->spec_index) return "ix";
   return "";
}

/* operator function of the main file renamed by the operator lowering of C-- (operator<< =>
   operator_shl, comp-lower.cc): code of the operator in a symbol, "" = not such a name */
static string m_lowered_operator (string suffix)
{
   if (suffix == "add") return "pl";
   if (suffix == "sub") return "mi";
   if (suffix == "mul") return "ml";
   if (suffix == "div") return "dv";
   if (suffix == "mod") return "rm";
   if (suffix == "eq" || suffix == "ne" || suffix == "lt" || suffix == "gt" || suffix == "le" || suffix == "ge") return suffix;
   if (suffix == "assign") return "aS";
   if (suffix == "add_assign") return "pL";
   if (suffix == "sub_assign") return "mI";
   if (suffix == "mul_assign") return "mL";
   if (suffix == "div_assign") return "dV";
   if (suffix == "mod_assign") return "rM";
   if (suffix == "and") return "an";
   if (suffix == "or") return "or";
   if (suffix == "xor") return "eo";
   if (suffix == "and_assign") return "aN";
   if (suffix == "or_assign") return "oR";
   if (suffix == "xor_assign") return "eO";
   if (suffix == "shl") return "ls";
   if (suffix == "shr") return "rs";
   if (suffix == "shl_assign") return "lS";
   if (suffix == "shr_assign") return "rS";
   if (suffix == "compl") return "co";
   if (suffix == "not") return "nt";
   if (suffix == "inc" || suffix == "postinc") return "pp";
   if (suffix == "dec" || suffix == "postdec") return "mm";
   if (suffix == "index") return "ix";
   if (suffix == "call") return "cl";
   if (suffix == "arrow") return "pt";
   if (suffix == "deref") return "de";
   if (suffix == "neg") return "ng";
   if (suffix == "plus") return "ps";
   return "";
}

static CmmItemSect * m_parameters (CmmSimpleDecl * f, bool & is_const, string & ref)
{
   is_const = false;
   ref = "";
   if (f->func_spec != nullptr)
   {
      if (f->func_spec->a_lvalue_this) ref = "R";   // f () const &
      if (f->func_spec->a_rvalue_this) ref = "O";   // f () &&
   }
   for (CmmDeclarator * d = f->declarator; d != nullptr; d = d->inner_declarator)
      if (CmmConstructorDeclarator * c = d->toConstructorDeclarator ())
      {
         is_const = c->a_const;
         return c->parameters;
      }
   if (f->func_spec != nullptr)
   {
      is_const = f->func_spec->a_const;
      return f->func_spec->parameters;
   }
   return nullptr;
}

/* symbol of a function, method, constructor (C1) or destructor (D1) of a library header;
   "" = no symbol can be written */
static string cpp_lib_symbol_text (CmmSimpleDecl * f);

string cpp_lib_symbol (CmmSimpleDecl * f)
{
   if (f == nullptr) return "";
   if (cmm_app_track && f->item_unit != 0) cmm_app_use (f->item_unit);   // cmm --dcl: the function is named by the code
   // the class of the function, for the names of its types in the parameters
   CmmClass * saved = m_member_scope;
   CmmScope * scope = f->item_origin != nullptr ? f->item_origin : f->item_context;
   m_member_scope = scope != nullptr ? scope->toClass () : nullptr;
   string result = cpp_lib_symbol_text (f);
   m_member_scope = saved;
   return result;
}

static string cpp_lib_symbol_text (CmmSimpleDecl * f)
{
   if (f == nullptr) return "";
   bool dtor = f->is_destructor || is_dtor_decl (f);
   bool ctor = ! dtor && (f->is_constructor || is_ctor_decl (f));
   if (! ctor && ! dtor && ! f->is_function) return "";
   // a function template; template <> void f (int *) of the compiled source is named as the
   // function f (int *) (g++ writes the arguments of the template: _Z1fIiEvPT_)
   if (f->template_decl != nullptr)
      if (cmm_lib_file (f->src_file) || f->template_decl->params == nullptr || f->template_decl->params->first != nullptr) return "";
   if (cmm_lib_c_linkage.contains (f)) return f->item_name;
   if (f->item_name.substr (0, 2) == "_Z") return f->item_name;   // already renamed to its symbol (overload pass)

   CmmScope * scope = f->item_context;
   if (f->item_origin != nullptr) scope = f->item_origin;   // method defined outside of the class
   if (m_is_friend (f))
      for (int guard = 0; scope != nullptr && scope->toClass () != nullptr && guard < 20; guard ++)
      {
         // (an instance of a class template is read in the global scope: the namespace of its
         // template - friend bool operator == (...) of std::_Rb_tree_iterator <T> is std::operator ==)
         CmmClass * fc = scope->toClass ();
         CmmScope * up = scope->item_context;
         if (cmm_lib_inst_name.contains (fc))
         {
            CmmTemplateName * tn = cmm_lib_inst_name.get (fc);
            CmmExpr * left = tn != nullptr ? tn->left : nullptr;
            if (left != nullptr)
               if (CmmCompoundName * cn = left->toCompoundName ()) left = cn->right;
            CmmClass * pattern = left != nullptr && left->item_decl != nullptr ? left->item_decl->toClass () : nullptr;
            if (pattern != nullptr && pattern->item_context != nullptr) up = pattern->item_context;
         }
         scope = up;
      }
   CmmClass * cls = scope != nullptr ? scope->toClass () : nullptr;
   bool ok = true;
   MNode * prefix = m_scope (scope, ok);
   if (! ok) return "";
   if (prefix != nullptr && prefix->kind == M_LOCAL) prefix = nullptr;   // void f (); declared in a function

   bool is_const = false;
   string ref = "";
   CmmItemSect * parameters = m_parameters (f, is_const, ref);
   if ((ctor || dtor) && cls == nullptr) return "";   // definition outside of the class without its scope
   Sequence <MNode *> params;
   if (parameters != nullptr)
      for (CmmItem * item = parameters->first; item != nullptr; item = item->next)
      {
         MNode * p = m_param (item, 0);
         if (p == nullptr) return "";
         params.add (p);
      }
   if (params.size () == 1 && params.get (0)->kind == M_BUILTIN && params.get (0)->text == "v") params.clear ();   // f (void)

   // unqualified name
   string id = "";
   MNode * conv_type = nullptr;   // operator T () (read as T operator_conv_... ()): cv and the type
   if (f->item_name.substr (0, 14) == "operator_conv_")
   {
      if (cls == nullptr) return "";
      conv_type = m_type (f->type_spec, f->declarator, 0);
      if (conv_type != nullptr && conv_type->kind == M_FUNC) conv_type = conv_type->child;
      if (conv_type == nullptr) return "";
      id = "cv";
   }
   else if (ctor) id = "C1";
   else if (dtor) id = "D1";
   else if (CmmSpecialFuction * op = m_operator (f))
   {
      int count = params.size ();
      if (cls != nullptr && ! is_static_decl (f)) count ++;
      id = m_operator_code (op, count);
      if (id == "") return "";
   }
   else
   {
      if (f->item_name == "") return "";
      string lowered = f->item_name.substr (0, 9) == "operator_" ? m_lowered_operator (f->item_name.substr (9)) : string ("");
      id = lowered != "" ? lowered : m_source_name (f->item_name);
   }

   // the real libstdc++: the ABI tag of std::__cxx11::basic_string. A function whose result
   // names a class with the tag, when no parameter (and no enclosing class) names one, has the
   // tag after its own name: string LongToStr (long) is _Z9LongToStrB5cxx11l
   if (cmm_imacros != "" && ! ctor && ! dtor && conv_type == nullptr && m_operator (f) == nullptr && f->type_spec != nullptr)
   {
      MNode * rt = m_spec (f->type_spec, 0);
      bool tagged = rt != nullptr && (int) m_canon (rt).find ("7__cxx11") >= 0;
      for (int i = 0; i < params.size () && tagged; i ++)
         if ((int) m_canon (params.get (i)).find ("7__cxx11") >= 0) tagged = false;
      if (tagged && prefix != nullptr && prefix->kind != M_STD && (int) m_key (prefix, false).find ("7__cxx11") >= 0) tagged = false;
      if (tagged) id = id + "B5cxx11";
   }

   Mangler m;
   string r = "_Z";
   if (prefix == nullptr) r = r + id;
   else if (prefix->kind == M_STD) r = r + "St" + id;
   else
   {
      bool nested = false;
      string p = m.name (prefix, nested);
      r = r + m_local (p);
      if (conv_type != nullptr) id = id + m.type (conv_type);
      r = r + "N" + (is_const && cls != nullptr ? string ("K") : string ("")) + (cls != nullptr ? ref : string ("")) + p + id + "E";
   }
   return r + m.params (params);
}

/* the symbol of a variable of a library header declared in a namespace (extern ostream cout; of
   namespace std is _ZSt4cout); a variable of the global namespace has its own name */
string cpp_lib_var_symbol (CmmDecl * decl)
{
   if (decl == nullptr) return "";
   bool ok = true;
   MNode * prefix = m_scope (decl->item_context, ok);
   // the ABI tag of std::__cxx11::basic_string: a variable whose type names a class with the tag
   // has it after its name, and so a symbol of C++ also in the global namespace
   // (string last_error_msg; is _Z14last_error_msgB5cxx11)
   string tag = "";
   if (CmmSimpleDecl * sd = decl->toSimpleDecl ())
      if (sd->type_spec != nullptr)
         if (MNode * vt = m_spec (sd->type_spec, 0))
            if ((int) m_canon (vt).find ("7__cxx11") >= 0) tag = "B5cxx11";
   if (! ok || prefix == nullptr) return tag != "" ? "_Z" + m_source_name (decl->item_name) + tag : decl->item_name;
   if (prefix->kind == M_STD) return "_ZSt" + m_source_name (decl->item_name) + tag;
   Mangler m;
   bool nested = false;
   return "_ZN" + m.name (prefix, nested) + m_source_name (decl->item_name) + tag + "E";
}

/* ======================================================================

   --lib-symbols FILE: symbols of all functions of the library headers

   ====================================================================== */

class LibSymbols
{
public:
   FILE * out;
   int count;
   int unnamed;
   LibSymbols () : out (nullptr), count (0), unnamed (0) { }

   void function (CmmSimpleDecl * f)
   {
      if (! cmm_lib_file (f->src_file)) return;
      bool dtor = f->is_destructor || is_dtor_decl (f);
      bool ctor = ! dtor && (f->is_constructor || is_ctor_decl (f));
      if (! ctor && ! dtor && ! f->is_function) return;
      if (f->template_decl != nullptr) return;
      if (f->method_implementation) return;   // definition outside of the class: listed in the class
      CmmClass * cls = f->item_context != nullptr ? f->item_context->toClass () : nullptr;
      if (cls != nullptr && cls->template_decl != nullptr) return;
      string s = cpp_lib_symbol (f);
      string flags = "";
      if (cmm_lib_inline.contains (f)) flags = flags + "inline ";
      if (f->is_virtual || f->virtual_method) flags = flags + "virtual ";
      if (is_static_decl (f)) flags = flags + "static ";
      int special = cpp_lib_special (f);
      if (special == 1) flags = flags + "delete ";
      if (special == 2) flags = flags + "default ";
      if (special == 3) flags = flags + "pure ";
      if (m_is_friend (f)) flags = flags + "friend ";
      if (flags == "") flags = "-";
      count ++;
      if (s == "") { unnamed ++; s = "?"; }
      string file = recallFileName (f->src_file);
      int slash = (int) file.rfind ('/');
      if (slash >= 0) file = file.substr (slash + 1);
      string qual = f->item_qual != "" ? f->item_qual : f->item_name;
      string line = s + "\t" + qual + "\t" + flags + "\t" + file + ":" + IntToStr (f->src_line) + "\n";
      fputs (line.c_str (), out);
   }

   void list (CmmItemSect * items)
   {
      for (CmmItem * item = items != nullptr ? items->first : nullptr; item != nullptr; item = item->next)
         visit (item);
   }

   void visit (CmmItem * item)
   {
      if (item == nullptr) return;
      if (CmmNamespace * ns = item->toNamespace ()) { list (ns->members); return; }
      if (CmmExtern * ext = item->toExtern ())
      {
         list (ext->members);
         visit (ext->inner_declaration);
         return;
      }
      if (CmmClass * cls = item->toClass ())
      {
         if (cls->template_decl == nullptr) list (cls->members);
         return;
      }
      if (CmmFriend * fr = item->toFriend ())
      {
         if (CmmSimpleDecl * ff = fr->inner_declaration != nullptr ? fr->inner_declaration->toSimpleDecl () : nullptr)
         {
            cmm_lib_friend.store (ff, true);
            function (ff);
         }
         return;
      }
      if (CmmSimpleDecl * f = item->toSimpleDecl ()) function (f);
   }
};

void cpp_lib_symbols_write (CmmItemSect * decl_list, string file_name)
{
   LibSymbols s;
   FILE * f = fopen (file_name.c_str (), "w");
   if (f == nullptr) error ("Cannot write " + file_name);
   s.out = f;
   s.list (decl_list);
   fclose (f);
   err_putln ("library symbols: " + IntToStr (s.count) + " functions, " + IntToStr (s.unnamed) + " without a symbol");
}

/* ======================================================================

   Step 2: layout of the objects (Itanium C++ ABI, classes without virtual bases)

   size and alignment, offsets of the bases, vptr; a class whose layout cannot be computed
   (member of a type depending on a template parameter, virtual base, unknown type) has
   state LL_FAILED and no size.

   ====================================================================== */

static Dictionary <CmmClass *, LibLayout *> lib_layouts;

/* Types whose definition in the headers goes through templates that cmm does not evaluate
   (QIntegerForSizeof <void *>::Unsigned, std::conditional <...>::type, std::atomic <T>):
   typedef names with their builtin type, class templates with the size of an instance
   (0 = size of the first template argument) */
string cpp_lib_known_typedef (string name)
{
   if (name == "quintptr") return "y";       // unsigned long long
   if (name == "qintptr" || name == "qptrdiff" || name == "qsizetype") return "x";   // long long
   if (name == "size_t") return "m";
   if (name == "ptrdiff_t" || name == "ssize_t" || name == "intptr_t") return "l";
   if (name == "uintptr_t") return "m";
   return "";
}

/* -1 = not a known template, 0 = size of the first argument, else the size (and alignment) */
static long ll_known_template (string name)
{
   if (name == "QFlags") return 4;
   if (name == "QBasicAtomicInteger" || name == "QAtomicInteger" || name == "atomic") return 0;
   if (name == "QBasicAtomicPointer" || name == "QAtomicPointer") return 8;
   return -1;
}

static long ll_round (long value, long align)
{
   if (align <= 1) return value;
   return (value + align - 1) / align * align;
}

/* value of a constant expression (array limit, width of a bit field, value of an enum item) */
static bool ll_const (CmmExpr * e, long & value, int depth)
{
   if (e == nullptr || depth > 30) return false;
   if (CmmIntValue * v = e->toIntValue ())
   {
      string t = v->value;
      while (t.length () > 1 && (t [t.length () - 1] == 'u' || t [t.length () - 1] == 'U' ||
                                 t [t.length () - 1] == 'l' || t [t.length () - 1] == 'L'))
         t = t.substr (0, t.length () - 1);
      unsigned long u = 0;
      bool ok = false;
      StrToULong (t, u, ok);
      value = (long) u;
      return ok;
   }
   if (CmmSubexprExpr * sub = e->toSubexprExpr ()) return ll_const (sub->param, value, depth + 1);
   // (int) sizeof (__fd_mask) in the size of fds_bits of fd_set
   if (e->kind == castExpr && e->toCastExpr () != nullptr) return ll_const (e->toCastExpr ()->right, value, depth + 1);
   if (e->kind == sizeofExpr)
   {
      // char array [sizeof (qint64) * ((Prealloc * sizeof (T)) / sizeof (qint64) + 1)];
      long long sv = 0;
      if (! c_const_int (e, sv)) return false;
      value = (long) sv;
      return true;
   }
   if (CmmBinaryExpr * b = e->toBinaryExpr ())
   {
      long x = 0;
      long y = 0;
      if (! ll_const (b->left, x, depth + 1) || ! ll_const (b->right, y, depth + 1)) return false;
      switch (b->kind)
      {
         case addExpr: value = x + y; return true;
         case subExpr: value = x - y; return true;
         case mulExpr: value = x * y; return true;
         case divExpr: if (y == 0) return false; value = x / y; return true;
         case shlExpr: value = x << y; return true;
         case shrExpr: value = x >> y; return true;
         case bitOrExpr: value = x | y; return true;
         case bitAndExpr: value = x & y; return true;
         default: return false;
      }
   }
   if (CmmUnaryExpr * u = e->toUnaryExpr ())
   {
      long x = 0;
      if (u->kind == minusExpr && ll_const (u->param, x, depth + 1)) { value = - x; return true; }
      if (u->kind == plusExpr && ll_const (u->param, x, depth + 1)) { value = x; return true; }
      return false;
   }
   // enum item
   CmmDecl * d = e->item_decl;
   if (d == nullptr)
      if (CmmCompoundName * cn = e->toCompoundName ())
         if (cn->right != nullptr) d = cn->right->item_decl;
   if (CmmEnumItem * item = d != nullptr ? d->toEnumItem () : nullptr)
   {
      if (item->init_value != nullptr) return ll_const (item->init_value, value, depth + 1);
      // the items of the enum from the first one (the links to the previous items are not
      // reliable: enum { A, B, C, N }; T a [N]; gave 1)
      if (CmmEnum * en = item->item_context != nullptr ? item->item_context->toEnum () : nullptr)
         if (en->enum_items != nullptr)
         {
            long cur = -1;
            for (CmmEnumItem * it = en->enum_items->first; it != nullptr; it = it->next)
            {
               if (it->init_value != nullptr)
               {
                  if (it == item) break;
                  if (! ll_const (it->init_value, cur, depth + 1)) return false;
               }
               else cur = cur + 1;
               if (it == item) { value = cur; return true; }
            }
         }
      if (item->prev == nullptr) { value = 0; return true; }
      long before = 0;
      CmmEnumItem * p = item->prev;
      // previous items without a value: count back to an item with a value
      long steps = 1;
      while (p != nullptr && p->init_value == nullptr && p->prev != nullptr) { p = p->prev; steps ++; }
      if (p == nullptr) return false;
      if (p->init_value != nullptr)
      {
         if (! ll_const (p->init_value, before, depth + 1)) return false;
      }
      value = before + steps;
      return true;
   }
   // constant with a value: static const size_t bufSize = 4 * 1024; unsigned char buf [bufSize];
   if (CmmSimpleDecl * sd = d != nullptr ? d->toSimpleDecl () : nullptr)
      if (! sd->is_function)
         if (CmmExpr * init = simple_init (sd))
            return ll_const (init, value, depth + 1);
   return false;
}

class LibField
{
public:
   long size;
   long align;
   bool pod;          // POD for the layout of an enclosing class
   bool nontrivial;   // class with a non-trivial copy or destructor
   bool empty;
   LibField () : size (0), align (1), pod (true), nontrivial (false), empty (false) { }
   // (f.reset (), not f = LibField (): the bootstrap compiler cmini has no temporary objects)
   void reset () { size = 0; align = 1; pod = true; nontrivial = false; empty = false; }
};

static bool ll_type (CmmItem * spec, CmmDeclarator * declarator, LibField & f, int depth);

static bool ll_simple (CmmSimpleType * t, LibField & f)
{
   long n = 4;
   if (t->a_void) return false;
   if (t->a_bool || t->a_char) n = 1;
   else if (t->a_wchar) n = 4;
   else if (t->a_float) n = 4;
   else if (t->a_long_double) n = 16;
   else if (t->a_double) n = 8;
   else if (t->a_short) n = 2;
   else if (t->a_long || t->a_long_long) n = 8;
   f.size = n;
   f.align = n;
   return true;
}

static LibLayout * ll_instance (CmmClass * cls, CmmTemplateName * tpl, int depth);

static CmmClass * ll_current_class = nullptr;   // the class whose layout is being computed (cpp_lib_layout)
// a member of a class that is only declared yet (QVectorTypedData <QColor> with T array [1] made
// by const QVector <QColor> colormap () const; of qcolormap.h after class QColor;): the layout
// is not kept, it is computed again when it is asked for after the definition
static bool ll_incomplete_hit = false;

static bool ll_spec (CmmItem * spec, LibField & f, int depth)
{
   if (spec == nullptr || depth > 40) return false;
   if (CmmDeclSpec * ds = spec->toDeclSpec ()) return ll_spec (ds->type_spec, f, depth + 1);
   if (CmmConstSpecifier * cs = spec->toConstSpecifier ()) return ll_spec (cs->type_spec, f, depth + 1);
   if (CmmVolatileSpecifier * vs = spec->toVolatileSpecifier ()) return ll_spec (vs->type_spec, f, depth + 1);
   if (CmmSimpleType * st = spec->toSimpleType ()) return ll_simple (st, f);
   if (CmmTypename * tn = spec->toTypename ()) return ll_spec (tn->qual_name, f, depth + 1);

   CmmDecl * d = nullptr;
   if (CmmClass * c = spec->toClass ()) d = c;
   else if (CmmEnum * en = spec->toEnum ()) d = en;
   else if (CmmExpr * e = spec->toExpr ())
   {
      CmmTemplateName * tpl = e->toTemplateName ();
      // (--lib-headers: QPair <int, int> x; - the instance, with the types of its members.
      //  Also an instance of a template of the source, Box <int> inner; in a class of the
      //  source: the class Box_int made for it - the template itself has no layout, so the
      //  class with such a member kept the layout of C--, B2 of docs/options-and-classes-plan.md)
      if (tpl != nullptr)
         if (CmmClass * inst = tpl->item_decl != nullptr ? tpl->item_decl->toClass () : nullptr)
            if (inst->template_decl == nullptr && (cmm_lib_inst_name.contains (inst) || ! cmm_lib_file (inst->src_file)))
            {
               LibLayout * il = cpp_lib_layout (complete_class (inst));
               if (il != nullptr && il->state == LL_OK)
               {
                  f.size = il->size;
                  f.align = il->align;
                  f.pod = il->pod;
                  f.nontrivial = il->nontrivial;
                  f.empty = il->empty;
                  return true;
               }
            }
      d = tpl != nullptr ? m_name_decl (tpl->left) : m_name_decl (e);
      // (an alias template with its arguments: the typedef made for this use, comp.cc)
      if (tpl != nullptr && tpl->item_decl != nullptr)
         if (CmmTypedef * at = tpl->item_decl->toTypedef ())
            if (at->template_decl == nullptr) d = at;
      // T::name with a typedef T of a class whose members were not known when the name was read
      // (typedef typename traits_type::state_type __state_type; of std::basic_filebuf <char>,
      // traits_type is the specialization std::char_traits <char>): the member of that class
      if (d == nullptr && tpl == nullptr)
         if (CmmCompoundName * cn = e->toCompoundName ())
            if (cn->left != nullptr && cn->right != nullptr && cn->right->kind == simpleName && cn->left->item_decl != nullptr)
            {
               CmmClass * oc = cn->left->item_decl->toClass ();
               CmmTypedef * lt = cn->left->item_decl->toTypedef ();
               // (the name was bound to the typedef of the template itself, typedef _Traits
               // traits_type: the typedef of the same name of the instance whose layout is computed)
               if (lt != nullptr && ll_current_class != nullptr && ll_current_class->members != nullptr && lt->item_context != nullptr)
                  if (CmmClass * owner = lt->item_context->toClass ())
                     if (owner->template_decl != nullptr)
                        for (CmmItem * item = ll_current_class->members->first; item != nullptr; item = item->next)
                           if (CmmTypedef * it = item->toTypedef ())
                              if (it->item_name == lt->item_name) { lt = it; break; }
               for (int guard = 0; oc == nullptr && lt != nullptr && guard < 10; guard ++)
               {
                  if (lt->item_type != nullptr && ! is_pointer_type (lt->item_type)) oc = class_of_type (lt->item_type);
                  if (oc != nullptr) break;
                  CmmExpr * te = lt->type_spec != nullptr ? lt->type_spec->toExpr () : nullptr;
                  CmmTemplateName * tt = te != nullptr ? te->toTemplateName () : nullptr;
                  CmmDecl * nd = tt != nullptr ? tt->item_decl : (te != nullptr ? m_name_decl (te) : nullptr);
                  if (nd == nullptr) break;
                  oc = nd->toClass ();
                  lt = nd->toTypedef ();
               }
               oc = complete_class (oc);
               string want = get_simple_name (cn->right);
               for (int depth2 = 0; oc != nullptr && oc->members != nullptr && d == nullptr && depth2 < 10; depth2 ++)
               {
                  for (CmmItem * item = oc->members->first; item != nullptr && d == nullptr; item = item->next)
                     if (CmmDecl * md = item->toDecl ())
                        if (md->item_name == want && (md->toTypedef () != nullptr || md->toClass () != nullptr || md->toEnum () != nullptr))
                           d = md;
                  break;
               }
            }
   }
   if (d == nullptr) return false;

   if (CmmTypedef * td = d->toTypedef ())
   {
      if (cpp_lib_known_typedef (td->item_name) != "")
      {
         f.size = 8;
         f.align = 8;
         return true;
      }
      if (td->template_decl != nullptr) return false;
      return ll_type (td->type_spec, td->declarator, f, depth + 1);
   }
   if (CmmEnum * en = d->toEnum ())
   {
      if (en->base_type != nullptr) return ll_spec (en->base_type, f, depth + 1);
      f.size = 4;
      f.align = 4;
      return true;
   }
   if (CmmClass * cls = d->toClass ())
   {
      if (complete_class (cls) == nullptr || complete_class (cls)->members == nullptr) ll_incomplete_hit = true;
      LibLayout * l = ll_instance (cls, spec->toExpr () != nullptr ? spec->toExpr ()->toTemplateName () : nullptr, depth);
      if (l != nullptr && l->incomplete) ll_incomplete_hit = true;
      if (l == nullptr || l->state != LL_OK) return false;
      f.size = l->size;
      f.align = l->align;
      f.pod = l->pod;
      f.nontrivial = l->nontrivial;
      f.empty = l->empty;
      return true;
   }
   return false;
}

/* offset of a data member in an object of its class (computed layout), -1 = not known */
long cpp_lib_field_offset (CmmSimpleDecl * field)
{
   if (field == nullptr || field->item_context == nullptr) return -1;
   LibLayout * l = cpp_lib_layout (field->item_context->toClass ());
   if (l == nullptr || l->state != LL_OK || ! l->field_offsets.contains (field)) return -1;
   return l->field_offsets.get (field);
}

bool cpp_lib_bit_field (CmmSimpleDecl * field, long & unit_offset, long & unit_size, long & shift, long & width)
{
   if (field == nullptr || field->item_context == nullptr) return false;
   LibLayout * l = cpp_lib_layout (field->item_context->toClass ());
   if (l == nullptr || l->state != LL_OK || ! l->bit_starts.contains (field)) return false;
   long start = l->bit_starts.get (field);
   width = l->bit_widths.get (field);
   unit_size = l->bit_units.get (field);
   unit_offset = start / (unit_size * 8) * unit_size;
   shift = start - unit_offset * 8;
   return true;
}

/* size (and alignment) of every instance of a class template of the table (QFlags <E>: 4), -1 = no */
long cpp_lib_known_size (CmmClass * cls)
{
   cls = complete_class (cls);
   if (cls == nullptr || cls->template_decl == nullptr) return -1;
   long n = ll_known_template (cls->item_name);
   return n > 0 ? n : -1;
}

/* layout of a class or of an instance of a class template (tpl: its arguments) */
static LibLayout * ll_instance (CmmClass * cls, CmmTemplateName * tpl, int depth)
{
   cls = complete_class (cls);
   if (cls == nullptr) return nullptr;
   long known = cls->template_decl != nullptr ? ll_known_template (cls->item_name) : -1;
   if (known < 0) return cpp_lib_layout (cls);
   if (known == 0)
   {
      // size of the first template argument
      CmmTemplateArg * a = tpl != nullptr && tpl->template_args != nullptr ? tpl->template_args->first : nullptr;
      CmmSimpleDecl * sd = a != nullptr && a->value != nullptr ? a->value->toSimpleDecl () : nullptr;
      LibField af;
      if (sd == nullptr || ! ll_type (sd->type_spec, sd->declarator, af, depth + 1)) return nullptr;
      known = af.size;
   }
   LibLayout * l = new LibLayout;
   l->state = LL_OK;
   l->size = known;
   l->align = known;
   l->dsize = known;
   l->pod = false;
   l->empty = false;
   return l;
}

static bool ll_declarator (CmmDeclarator * d, LibField & f, int depth)
{
   if (d == nullptr) return true;
   if (depth > 40) return false;
   if (d->toPointerDeclarator () != nullptr || d->toReferenceDeclarator () != nullptr)
   {
      // (the type of the target need not be known)
      bool ref = d->toReferenceDeclarator () != nullptr;
      f.reset ();
      f.size = 8;
      f.align = 8;
      f.pod = ! ref;
      // T * a [n]: an array of pointers (the array is the inner declarator; a pointer to an
      // array - T (* p) [n] - has a nested declarator between them)
      for (CmmDeclarator * in = d->inner_declarator; in != nullptr; in = in->inner_declarator)
      {
         if (in->toNestedDeclarator () != nullptr) break;
         if (CmmArrayDeclarator * ia = in->toArrayDeclarator ())
         {
            long n = 0;
            if (ia->lim == nullptr || ! ll_const (ia->lim, n, 0) || n < 0) return false;
            f.size = f.size * n;
         }
      }
      return true;
   }
   if (CmmArrayDeclarator * a = d->toArrayDeclarator ())
   {
      if (! ll_declarator (a->inner_declarator, f, depth + 1)) return false;
      long n = 0;
      // (char name []; - the flexible member at the end of struct inotify_event: no bytes)
      if (a->lim != nullptr && (! ll_const (a->lim, n, 0) || n < 0)) return false;
      f.size = f.size * n;
      return true;
   }
   if (CmmNestedDeclarator * n = d->toNestedDeclarator ()) return ll_declarator (n->inner_declarator, f, depth + 1);
   if (CmmBasicDeclarator * b = d->toBasicDeclarator ()) return ! b->member_pointer;
   if (d->toEmptyDeclarator () != nullptr) return true;
   return false;   // function
}

/* is the declarator a pointer or a reference (the type of the target need not be known) */
static bool ll_indirect (CmmDeclarator * d)
{
   for (int guard = 0; d != nullptr && guard < 40; guard ++)
   {
      if (d->toPointerDeclarator () != nullptr || d->toReferenceDeclarator () != nullptr) return true;
      if (d->toFunctionDeclarator () != nullptr) return false;
      d = d->inner_declarator;
   }
   return false;
}

/* the declarator declares a function (not a pointer to a function): T f (...), T & operator<< (...)
   - also when the parser took it for a variable (parameter of an unknown type) */
static bool ll_function (CmmDeclarator * d)
{
   for (int guard = 0; d != nullptr && guard < 40; guard ++)
   {
      if (CmmFunctionDeclarator * f = d->toFunctionDeclarator ())
      {
         // void (* p) (int), void (T::* m) (int): a pointer inside the brackets
         for (CmmDeclarator * in = f->inner_declarator; in != nullptr; in = in->inner_declarator)
         {
            if (in->toPointerDeclarator () != nullptr || in->toReferenceDeclarator () != nullptr) return false;
            if (CmmBasicDeclarator * b = in->toBasicDeclarator ())
               if (b->member_pointer) return false;
         }
         return true;
      }
      d = d->inner_declarator;
   }
   return false;
}

static bool ll_type (CmmItem * spec, CmmDeclarator * declarator, LibField & f, int depth)
{
   // void (* p) (int): pointer; void (T::* m) (int): pointer to a method (two words)
   for (CmmDeclarator * d = declarator; d != nullptr; d = d->inner_declarator)
      if (d->toFunctionDeclarator () != nullptr)
      {
         bool member = false;
         for (CmmDeclarator * in = d; in != nullptr; in = in->inner_declarator)
            if (CmmBasicDeclarator * b = in->toBasicDeclarator ())
               if (b->member_pointer) member = true;
         f.reset ();
         f.size = member ? 16 : 8;
         f.align = 8;
         return true;
      }
   if (! ll_indirect (declarator))
      if (! ll_spec (spec, f, depth)) return false;
   return ll_declarator (declarator, f, depth);
}

/* class of a base specifier (B, B <T> - the pattern) */
static CmmClass * ll_base_class (CmmBaseItem * b)
{
   if (b == nullptr || b->from_cls == nullptr) return nullptr;
   CmmExpr * e = b->from_cls;
   CmmTemplateName * tpl = e->toTemplateName ();
   // (--lib-headers: class QStringList : public QList <QString> - the instance, with its members)
   if (tpl != nullptr)
      if (CmmClass * inst = tpl->item_decl != nullptr ? tpl->item_decl->toClass () : nullptr)
         if (inst->template_decl == nullptr && cmm_lib_inst_name.contains (inst)) return complete_class (inst);
   CmmDecl * d = tpl != nullptr ? m_name_decl (tpl->left) : m_name_decl (e);
   for (int guard = 0; d != nullptr && guard < 20; guard ++)
   {
      CmmTypedef * td = d->toTypedef ();
      if (td == nullptr || td->type_spec == nullptr) break;
      if (td->declarator != nullptr && td->declarator->toBasicDeclarator () == nullptr) return nullptr;
      // a typedef of an instance of a template (struct _Alloc_hider : allocator_type of
      // std::basic_string, allocator_type is std::allocator <char>): the instance
      if (td->item_type != nullptr)
         if (CmmClass * tc = class_of_type (td->item_type))
            if (tc->template_decl == nullptr && ! is_pointer_type (td->item_type)) return complete_class (tc);
      CmmExpr * te = td->type_spec->toExpr ();
      if (te == nullptr) return nullptr;
      CmmTemplateName * tt = te->toTemplateName ();
      if (tt != nullptr && tt->item_decl != nullptr)
         if (CmmClass * ic = tt->item_decl->toClass ())
            if (ic->template_decl == nullptr) return complete_class (ic);
      d = tt != nullptr ? m_name_decl (tt->left) : m_name_decl (te);
   }
   return d != nullptr ? complete_class (d->toClass ()) : nullptr;
}

class LibLayoutBuilder
{
public:
   LibLayout * l;
   long dsize;        // data size so far (bytes)
   long bits;         // open bit field: bit offset from the start of the object, -1 = none
   bool fail;
   bool incomplete = false;   // a base is only declared yet
   bool packed = false;       // __attribute__ ((packed)) after } of the class
   string why;

   void field (CmmSimpleDecl * owner, CmmItem * spec, CmmDeclarator * declarator, CmmExpr * width, bool is_public)
   {
      LibField f;
      ll_incomplete_hit = false;
      if (! ll_type (spec, declarator, f, 0))
      {
         fail = true;
         if (ll_incomplete_hit) incomplete = true;
         if (why == "") why = "member " + owner->item_name;
         return;
      }
      if (! is_public || ! f.pod) l->pod = false;
      if (f.nontrivial) l->nontrivial = true;
      l->empty = false;
      long unit_align = f.align;
      if (packed)
      {
         // __attribute__ ((packed)): no padding before a member
         f.align = 1;
      }
      if (width != nullptr)
      {
         long w = 0;
         if (! ll_const (width, w, 0)) { fail = true; if (why == "") why = "bit field " + owner->item_name; return; }
         if (bits < 0) bits = dsize * 8;
         long unit = f.size * 8;
         if (w == 0) { bits = ll_round (bits, f.align * 8); return; }
         // a packed class: the bits follow each other - supported when a bit field stays in an
         // aligned unit of its type, as it is read through it (char_t of bim: 4 + 7 + 21 bits)
         if (packed && (bits % (unit_align * 8) + w > unit))
         {
            fail = true;
            if (why == "") why = "bit field " + owner->item_name + " of a packed class across its unit";
            return;
         }
         if (bits / unit != (bits + w - 1) / unit) bits = ll_round (bits, f.align * 8);
         l->bit_starts.store (owner, bits);
         l->bit_widths.store (owner, w);
         l->bit_units.store (owner, f.size);
         bits = bits + w;
         dsize = (bits + 7) / 8;
         if (f.align > l->align) l->align = f.align;
         l->field_offsets.store (owner, -1);   // bit field: no byte offset
         return;
      }
      bits = -1;
      long size = f.size;
      if (f.empty) size = 1;
      if (l->is_union)
      {
         if (size > dsize) dsize = size;
         l->field_offsets.store (owner, 0);
      }
      else
      {
         long offset = ll_round (dsize, f.align);
         l->field_offsets.store (owner, offset);
         dsize = offset + size;
      }
      if (f.align > l->align) l->align = f.align;
   }

   void run (CmmClass * cls)
   {
      dsize = 0;
      bits = -1;
      fail = false;
      why = "";
      l->is_union = cls->style == unionStyle;
      packed = cmm_class_packed.contains (cls);
      if (cmm_lib_alignas.contains (cls))
      {
         fail = true;
         why = "alignas";
         return;
      }

      // bases: the primary base (first polymorphic one) shares the vptr at offset 0
      CmmClass * primary = nullptr;
      LibLayout * primary_layout = nullptr;
      bool has_vbase = false;
      Sequence <LibLayout *> base_layouts;
      if (cls->base_list != nullptr)
         for (CmmBaseItem * b = cls->base_list->first; b != nullptr; b = b->next)
         {
            CmmClass * bc = ll_base_class (b);
            LibLayout * bl = bc != nullptr ? ll_instance (bc, b->from_cls->toTemplateName (), 0) : nullptr;
            base_layouts.add (bl);
            if (bl == nullptr || bl->state != LL_OK)
            {
               fail = true;
               string bname = get_simple_name (b->from_cls);
               // (a base that is only declared: template <> struct QListSpecialMethods <QString>;
               // defined after the first use of QList <QString> - the layout is computed again)
               if (! b->a_virtual && (bl == nullptr || bl->incomplete)) incomplete = true;
               if (bname == "" && bc != nullptr) bname = bc->item_name;   // base written with template arguments
               why = b->a_virtual ? string ("virtual base") : "base " + bname;
               if (! b->a_virtual && bl != nullptr && bl->why != "") why = why + ": " + bl->why;
               return;
            }
            if (b->a_virtual) has_vbase = true;
            if (bl->vbases.size () > 0) has_vbase = true;
            if (primary == nullptr && bl->polymorphic && ! b->a_virtual) { primary = bc; primary_layout = bl; }
            l->pod = false;
            if (bl->nontrivial) l->nontrivial = true;
         }
      bool own_virtual = has_vbase;   // (a class with a virtual base has a pointer to its virtual table)
      if (cls->members != nullptr)
         for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
            if (CmmSimpleDecl * m = item->toSimpleDecl ())
               if (m->is_virtual || m->virtual_method) own_virtual = true;
      if (primary != nullptr)
      {
         LibLayout * pl = primary_layout;
         l->polymorphic = true;
         l->bases.add (primary);
         l->base_offsets.add (0);
         dsize = pl->nvsize >= 0 ? pl->nvsize : pl->dsize;
         l->align = pl->align;
         l->empty = false;
      }
      else if (own_virtual)
      {
         l->polymorphic = true;
         dsize = 8;
         l->align = 8;
         l->empty = false;
      }
      if (l->polymorphic) { l->pod = false; l->nontrivial = true; }
      int base_inx = 0;
      if (cls->base_list != nullptr)
         for (CmmBaseItem * b = cls->base_list->first; b != nullptr; b = b->next)
         {
            CmmClass * bc = ll_base_class (b);
            LibLayout * bl = base_layouts.get (base_inx);
            base_inx ++;
            if (bc == primary) continue;
            if (b->a_virtual) continue;   // (at the end of the object, after the members)
            // (a class derived from a class with a destructor or a copy constructor has them
            // too: QStringList : QList <QString>)
            if (bl->nontrivial) l->nontrivial = true;
            long offset = 0;
            if (! bl->empty)
            {
               offset = ll_round (dsize, bl->align);
               dsize = offset + (bl->nvsize >= 0 ? bl->nvsize : bl->dsize);
               if (bl->align > l->align) l->align = bl->align;
               l->empty = false;
            }
            l->bases.add (bc);
            l->base_offsets.add (offset);
         }

      // members
      bool is_public = cls->style != classStyle;
      if (cls->members != nullptr)
         for (CmmItem * item = cls->members->first; item != nullptr && ! fail; item = item->next)
         {
            if (CmmMemberVisibility * v = item->toMemberVisibility ()) { is_public = v->access == publicAccess; continue; }
            // class XPrivate * d; (unknown class), enum E : uchar { ... } tag; - the parser reads the
            // declarator as a statement after the class or the enum: a member of that type
            if (item->toClass () != nullptr || item->toEnum () != nullptr)
               if (CmmSimpleStat * st = item->next != nullptr ? item->next->toSimpleStat () : nullptr)
                  if (st->inner_expr != nullptr && st->inner_expr->kind == simpleName)
                  {
                     LibField ef;
                     ef.size = 8;
                     ef.align = 8;
                     CmmClass * ic = item->toClass ();
                     CmmExpr * name = st->inner_expr;
                     bool star = cmm_lib_star_names.contains (IntToStr (name->src_file) + ":" + IntToStr (name->src_line) + ":" +
                                                              IntToStr (name->src_col));
                     bool pointer = star || (ic != nullptr && ic->members == nullptr);
                     if (! pointer)
                     {
                        // struct { ... } x;  union U { ... } u;  enum E { ... } e;
                        LibLayout * il = ic != nullptr ? cpp_lib_layout (ic) : nullptr;
                        if (ic != nullptr && (il == nullptr || il->state != LL_OK)) { fail = true; why = "member " + get_simple_name (name); break; }
                        if (ic != nullptr)
                        {
                           ef.size = il->size;
                           ef.align = il->align;
                           if (! il->pod) l->pod = false;
                           if (il->nontrivial) l->nontrivial = true;
                        }
                        else if (! ll_spec (item, ef, 0)) { fail = true; why = "member after enum"; break; }
                     }
                     bits = -1;
                     if (l->is_union) { if (ef.size > dsize) dsize = ef.size; }
                     else dsize = ll_round (dsize, ef.align) + ef.size;
                     if (ef.align > l->align) l->align = ef.align;
                     if (! is_public) l->pod = false;
                     l->empty = false;
                     continue;
                  }
            if (CmmClass * inner = item->toClass ())
            {
               // anonymous union or struct is a member
               // (not the class of struct { ... } name; - the member name follows, comp.cc)
               if (inner->item_name == "" && inner->members != nullptr && ! cmm_lib_named_member.contains (inner))
               {
                  LibLayout * il = cpp_lib_layout (inner);
                  if (il == nullptr || il->state != LL_OK) { fail = true; why = "anonymous member"; break; }
                  bits = -1;
                  l->anon_offsets.store (inner, l->is_union ? 0 : ll_round (dsize, il->align));
                  if (l->is_union) { if (il->size > dsize) dsize = il->size; }
                  else dsize = ll_round (dsize, il->align) + il->size;
                  if (il->align > l->align) l->align = il->align;
                  if (! il->pod) l->pod = false;
                  l->empty = false;
               }
               continue;
            }
            CmmSimpleDecl * m = item->toSimpleDecl ();
            if (m == nullptr) continue;
            bool dtor = m->is_destructor || is_dtor_decl (m);
            bool ctor = ! dtor && (m->is_constructor || is_ctor_decl (m));
            if (ctor || dtor)
            {
               int special = cpp_lib_special (m);
               l->pod = false;
               if (dtor && special != 2) l->nontrivial = true;
               if (ctor && special != 2)
               {
                  // copy or move constructor: one parameter of the class type by reference
                  bool is_const = false;
                  string ref = "";
                  CmmItemSect * ps = m_parameters (m, is_const, ref);
                  if (ps != nullptr && ps->first != nullptr && ps->first->next == nullptr)
                     if (CmmSimpleDecl * p = ps->first->toSimpleDecl ())
                        if (p->declarator != nullptr && p->declarator->toReferenceDeclarator () != nullptr)
                        {
                           CmmItem * ts = p->type_spec;
                           if (CmmConstSpecifier * cs = ts != nullptr ? ts->toConstSpecifier () : nullptr) ts = cs->type_spec;
                           CmmExpr * te = ts != nullptr ? ts->toExpr () : nullptr;
                           CmmDecl * pd = te != nullptr ? m_name_decl (te->toTemplateName () != nullptr ? te->toTemplateName ()->left : te) : nullptr;
                           if (pd != nullptr && complete_class (pd->toClass ()) == cls) l->nontrivial = true;
                        }
               }
               continue;
            }
            if (m->is_function || is_func_decl (m) || ll_function (m->declarator)) continue;
            if (is_static_decl (m)) continue;
            // friend class ::tst_X; is read as a declaration without a name - not a member
            if (m->item_name == "" && m->width == nullptr) continue;
            if (m->type_spec != nullptr)
               if (CmmDeclSpec * ds = m->type_spec->toDeclSpec ())
                  if (ds->a_friend) continue;
            field (m, m->type_spec, m->declarator, m->width, is_public);
            if (m->continue_block != nullptr)
               for (CmmItem * c = m->continue_block->first; c != nullptr && ! fail; c = c->next)
                  if (CmmSimpleDecl * cd = c->toSimpleDecl ())
                     field (cd, m->type_spec, cd->declarator, cd->width, is_public);
         }
      if (fail) return;
      // virtual bases: those of the bases (in the order of the bases) and the direct ones, each
      // once, after the non-virtual part
      if (has_vbase && cls->base_list != nullptr)
      {
         l->nvsize = dsize;
         int bi = 0;
         for (CmmBaseItem * b = cls->base_list->first; b != nullptr; b = b->next, bi ++)
         {
            CmmClass * bc = ll_base_class (b);
            LibLayout * bl = base_layouts.get (bi);
            Sequence <CmmClass *> add;
            for (int k = 0; k < bl->vbases.size (); k ++) add.add (bl->vbases.get (k));
            if (b->a_virtual) add.add (bc);
            for (int k = 0; k < add.size (); k ++)
            {
               CmmClass * vc = complete_class (add.get (k));
               bool known = false;
               for (int q = 0; q < l->vbases.size (); q ++) if (l->vbases.get (q) == vc) known = true;
               if (known) continue;
               LibLayout * vl = cpp_lib_layout (vc);
               if (vl == nullptr || vl->state != LL_OK) { fail = true; why = "virtual base " + vc->item_name; return; }
               long voff = ll_round (dsize, vl->align);
               dsize = voff + (vl->nvsize >= 0 ? vl->nvsize : vl->dsize);
               if (vl->align > l->align) l->align = vl->align;
               l->vbases.add (vc);
               l->vbase_offsets.add (voff);
            }
         }
         l->empty = false;
      }
      if (cmm_class_aligned.contains (cls) && cmm_class_aligned.get (cls) > l->align) l->align = cmm_class_aligned.get (cls);
      l->dsize = l->pod ? ll_round (dsize > 0 ? dsize : 1, l->align) : dsize;
      l->size = ll_round (dsize > 0 ? dsize : 1, l->align);
      if (l->empty) { l->dsize = 0; l->size = 1; }
   }
};

/* layout of a class of a library header (nullptr = no definition) */
LibLayout * cpp_lib_layout (CmmClass * cls)
{
   cls = complete_class (cls);
   if (cls == nullptr || cls->members == nullptr) return nullptr;
   if (lib_layouts.contains (cls) && lib_layouts.get (cls) != nullptr) return lib_layouts.get (cls);
   // an instance of QBasicAtomicInteger <T> or QBasicAtomicPointer <T> made as a class (the base
   // of QAtomicInt, the member ref of QBrushData): its member is a std::atomic <T>, nothing cmm
   // can read - the object is the integer itself, its size is the one of its typedef Type
   if (cls->item_name.substr (0, 20) == "QBasicAtomicInteger_" || cls->item_name.substr (0, 20) == "QBasicAtomicPointer_")
   {
      long known = -1;
      for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
         if (CmmTypedef * td = item->toTypedef ())
            if (td->item_name == "Type" && td->item_type != nullptr)
               known = is_pointer_type (td->item_type) ? 8 : c_type_size (td->item_type);
      if (known == 1 || known == 2 || known == 4 || known == 8)
      {
         LibLayout * k = new LibLayout;
         k->state = LL_OK;
         k->size = known;
         k->align = known;
         k->dsize = known;
         k->pod = false;
         k->empty = false;
         lib_layouts.store (cls, k);
         return k;
      }
   }
   LibLayout * l = new LibLayout;
   lib_layouts.store (cls, l);
   l->state = LL_FAILED;   // (a class that contains itself)
   LibLayoutBuilder b;
   b.l = l;
   CmmClass * ll_save = ll_current_class;
   ll_current_class = cls;
   b.run (cls);
   ll_current_class = ll_save;
   l->state = b.fail ? LL_FAILED : LL_OK;
   l->why = b.why;
   if (b.fail && b.incomplete)
   {
      l->incomplete = true;
      lib_layouts.store (cls, nullptr);   // not kept: asked again when the base is defined
   }
   return l;
}

/* ======================================================================

   Step 4: virtual tables (Itanium C++ ABI, primary virtual table of a class)

   The table of a class starts with the table of its primary base; a method that overrides a
   slot (the same name, parameters and const) replaces it, another virtual method gets a new
   slot in the order of the declarations; a virtual destructor has two slots (D1, D0).
   The index of a slot is counted from the address the vptr points to.

   ====================================================================== */

/* name, parameter types and const of a method - what decides about overriding */
string cpp_lib_signature (CmmSimpleDecl * f)
{
   if (f == nullptr) return "";
   bool dtor = f->is_destructor || is_dtor_decl (f);
   bool ctor = ! dtor && (f->is_constructor || is_ctor_decl (f));
   if (ctor) return "";
   if (dtor) return "~";
   if (! f->is_function || f->template_decl != nullptr) return "";
   bool is_const = false;
   string ref = "";
   CmmItemSect * parameters = m_parameters (f, is_const, ref);
   string r = "";
   if (CmmSpecialFuction * op = m_operator (f))
   {
      int count = 1;
      if (parameters != nullptr)
         for (CmmItem * item = parameters->first; item != nullptr; item = item->next) count ++;
      r = "operator " + m_operator_code (op, count);
   }
   else r = f->item_name;
   if (r == "") return "";
   r = r + " (";
   if (parameters != nullptr)
      for (CmmItem * item = parameters->first; item != nullptr; item = item->next)
      {
         MNode * p = m_param (item, 0);
         if (p == nullptr) return "";
         string c = m_canon (p);
         if (c != "v") r = r + c + " ";
      }
   return r + ")" + (is_const ? " const" : "") + ref;
}

class LibVtable
{
public:
   bool ok;
   Sequence <CmmSimpleDecl *> slots;     // method of each slot (a destructor twice)
   Sequence <string> keys;               // signature of each slot
   LibVtable () : ok (false) { }
};

static Dictionary <CmmClass *, LibVtable *> lib_vtables;

static LibVtable * ll_vtable (CmmClass * cls);

/* is the signature virtual in a base of the class (any base, also not the primary one) */
static bool ll_virtual_in_bases (CmmClass * cls, string key, int depth)
{
   LibLayout * l = cpp_lib_layout (cls);
   if (l == nullptr || l->state != LL_OK || depth > 30) return false;
   for (int i = 0; i < l->bases.size (); i ++)
   {
      CmmClass * b = l->bases.get (i);
      if (LibVtable * vt = ll_vtable (b))
         for (int k = 0; k < vt->keys.size (); k ++)
            if (vt->keys.get (k) == key) return true;
      if (ll_virtual_in_bases (b, key, depth + 1)) return true;
   }
   return false;
}

static LibVtable * ll_vtable (CmmClass * cls)
{
   cls = complete_class (cls);
   if (cls == nullptr) return nullptr;
   if (lib_vtables.contains (cls)) return lib_vtables.get (cls);
   LibVtable * vt = new LibVtable;
   lib_vtables.store (cls, vt);
   LibLayout * l = cpp_lib_layout (cls);
   if (l == nullptr || l->state != LL_OK || ! l->polymorphic) return vt;
   // table of the primary base (the first base of the layout when it is polymorphic)
   if (l->bases.size () > 0 && l->base_offsets.get (0) == 0)
   {
      LibLayout * bl = cpp_lib_layout (l->bases.get (0));
      if (bl != nullptr && bl->state == LL_OK && bl->polymorphic)
      {
         LibVtable * base = ll_vtable (l->bases.get (0));
         if (base == nullptr || ! base->ok) return vt;
         for (int i = 0; i < base->slots.size (); i ++)
         {
            vt->slots.add (base->slots.get (i));
            vt->keys.add (base->keys.get (i));
         }
      }
   }
   if (cls->members != nullptr)
      for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      {
         CmmSimpleDecl * m = item->toSimpleDecl ();
         if (m == nullptr) continue;
         string key = cpp_lib_signature (m);
         if (key == "")
         {
            // a virtual method whose signature cannot be written: the table is not known
            if (m->is_virtual && (m->is_function || is_func_decl (m))) return vt;
            continue;
         }
         if (is_static_decl (m)) continue;
         bool found = false;
         for (int k = 0; k < vt->keys.size (); k ++)
            if (vt->keys.get (k) == key) { vt->slots.change (k, m); found = true; }
         if (found) continue;
         if (! (m->is_virtual || m->virtual_method) && ! ll_virtual_in_bases (cls, key, 0)) continue;
         vt->slots.add (m);
         vt->keys.add (key);
         if (key == "~") { vt->slots.add (m); vt->keys.add (key); }
      }
   vt->ok = true;
   return vt;
}

/* index of a virtual method in the virtual table of its class (-1 = not virtual or not known);
   a destructor: index of D1 (D0 is the next one) */
long cpp_lib_vindex (CmmSimpleDecl * f)
{
   if (f == nullptr) return -1;
   CmmClass * cls = f->item_context != nullptr ? f->item_context->toClass () : nullptr;
   LibVtable * vt = ll_vtable (cls);
   if (vt == nullptr || ! vt->ok) return -1;
   for (int k = 0; k < vt->slots.size (); k ++)
      if (vt->slots.get (k) == f) return k;
   return -1;
}

/* index of the destructor D1 in the table of the class (also inherited), -1 = none */
long cpp_lib_dtor_vindex (CmmClass * cls)
{
   LibVtable * vt = ll_vtable (cls);
   if (vt == nullptr || ! vt->ok) return -1;
   for (int k = 0; k < vt->keys.size (); k ++)
      if (vt->keys.get (k) == "~") return k;
   return -1;
}

/* number of slots of the primary table, -1 = not known */
long cpp_lib_vtable_size (CmmClass * cls)
{
   LibVtable * vt = ll_vtable (cls);
   return vt != nullptr && vt->ok ? vt->slots.size () : -1;
}

/* Group of the virtual tables of a class (symbol _ZTV...): the primary table (offset to top,
   type info, slots) and the tables of the polymorphic base subobjects that are not primary,
   in the order of the inheritance graph.  A class of C-- derived from the class copies the
   group and replaces the slots of the methods it overrides. */

/* tables of the non-primary polymorphic bases of cls (recursively); offset: of cls in the object */
static void ll_secondary (CmmClass * cls, long offset, Sequence <CmmClass *> & classes, Sequence <long> & offsets, int depth)
{
   LibLayout * l = cpp_lib_layout (cls);
   if (l == nullptr || l->state != LL_OK || depth > 30) return;
   for (int i = 0; i < l->bases.size (); i ++)
   {
      CmmClass * b = l->bases.get (i);
      LibLayout * bl = cpp_lib_layout (b);
      if (bl == nullptr || bl->state != LL_OK || ! bl->polymorphic) continue;
      long off = offset + l->base_offsets.get (i);
      bool primary = i == 0 && l->base_offsets.get (0) == 0 && l->polymorphic;
      if (! primary)
      {
         classes.add (b);
         offsets.add (off);
      }
      ll_secondary (b, off, classes, offsets, depth + 1);
   }
}

/* secondary vptrs of an object of cls: class of the base, offset of the subobject, offset of the
   address point of its table in the group (bytes) */
void cpp_lib_secondary_vptrs (CmmClass * cls, Sequence <CmmClass *> & classes, Sequence <int> & offsets, Sequence <int> & points)
{
   cls = complete_class (cls);
   long slots = cpp_lib_vtable_size (cls);
   if (slots < 0) return;
   Sequence <CmmClass *> sc;
   Sequence <long> so;
   ll_secondary (cls, 0, sc, so, 0);
   long entry = 2 + slots;
   for (int i = 0; i < sc.size (); i ++)
   {
      long n = cpp_lib_vtable_size (sc.get (i));
      if (n < 0) return;
      classes.add (sc.get (i));
      offsets.add ((int) so.get (i));
      points.add ((int) ((entry + 2) * 8));
      entry = entry + 2 + n;
   }
}

/* size of the group of virtual tables in bytes, -1 = not known */
long cpp_lib_vtable_bytes (CmmClass * cls)
{
   cls = complete_class (cls);
   long slots = cpp_lib_vtable_size (cls);
   if (slots < 0) return -1;
   Sequence <CmmClass *> sc;
   Sequence <long> so;
   ll_secondary (cls, 0, sc, so, 0);
   long entries = 2 + slots;
   for (int i = 0; i < sc.size (); i ++)
   {
      long n = cpp_lib_vtable_size (sc.get (i));
      if (n < 0) return -1;
      entries = entries + 2 + n;
   }
   return entries * 8;
}

/* symbol of the group of virtual tables (_ZTV7QWidget), "" = the name cannot be written */
string cpp_lib_vtable_symbol (CmmClass * cls)
{
   cls = complete_class (cls);
   if (cls == nullptr) return "";
   MNode * n = m_decl_name (cls);
   if (n == nullptr) return "";
   Mangler m;
   return "_ZTV" + m.type (n);
}

/* The anonymous union or struct anon is a member of the class cls, of one of its anonymous
   members or of one of its bases: its offset in an object of cls (an anonymous class has no
   context and no name to find it by) */
static bool ll_anon_offset (CmmClass * cls, CmmClass * anon, long & offset, int depth)
{
   LibLayout * l = cls != nullptr ? cpp_lib_layout (cls) : nullptr;
   if (l == nullptr || l->state != LL_OK || cls->members == nullptr || depth > 20) return false;
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmClass * inner = item->toClass ())
         if (inner->item_name == "" && l->anon_offsets.contains (inner))
         {
            long sub = 0;
            if (inner == anon) { offset = l->anon_offsets.get (inner); return true; }
            if (ll_anon_offset (inner, anon, sub, depth + 1)) { offset = l->anon_offsets.get (inner) + sub; return true; }
         }
   for (int i = 0; i < l->bases.size (); i ++)
   {
      long sub = 0;
      if (ll_anon_offset (complete_class (l->bases.get (i)), anon, sub, depth + 1)) { offset = l->base_offsets.get (i) + sub; return true; }
   }
   return false;
}

bool cpp_lib_anon_offset (CmmClass * obj, CmmClass * anon, long & offset)
{
   offset = 0;
   return ll_anon_offset (complete_class (obj), anon, offset, 0);
}

/* ---- the group of virtual tables of a class as data (the generator writes it itself) ---- */

string cpp_special_symbol (CmmClass * cls, string code);   // cpp-common.cc

/* the method with the signature key in the class c (at the offset c_off of the object) or in its
   bases - only in classes that contain the subobject at the offset target */
static bool ll_overrider (CmmClass * c, long c_off, string key, long target, CmmSimpleDecl * & decl, long & decl_off, CmmClass * & decl_cls, int depth)
{
   c = complete_class (c);
   LibLayout * l = cpp_lib_layout (c);
   if (c == nullptr || l == nullptr || l->state != LL_OK || depth > 30) return false;
   if (target < c_off || target >= c_off + (l->size > 0 ? l->size : 1)) return false;
   if (c->members != nullptr)
      for (CmmItem * item = c->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * m = item->toSimpleDecl ())
            if (m->is_function && m->template_decl == nullptr && ! is_static_decl (m) && cpp_lib_signature (m) == key)
            {
               decl = m;
               decl_off = c_off;
               decl_cls = c;
               return true;
            }
   for (int i = 0; i < l->bases.size (); i ++)
      if (ll_overrider (l->bases.get (i), c_off + l->base_offsets.get (i), key, target, decl, decl_off, decl_cls, depth + 1)) return true;
   return false;
}

static bool ll_declares_dtor (CmmClass * cls)
{
   if (cls->members != nullptr)
      for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * m = item->toSimpleDecl ())
            if (cpp_lib_signature (m) == "~") return true;
   return false;
}

/* Items of the group of virtual tables of cls (Itanium C++ ABI, no virtual bases): the primary
   table (offset to top, type information, slots) and the tables of the other polymorphic bases,
   whose slots of methods overridden in a class at another offset are thunks (_ZThn16_...).
   thunks: those whose method belongs to cls itself (written with the tables).
   implicit_dtor: the tables name the destructor of cls and the class does not declare it. */
static LibVtItem * lib_vt_item (int kind, long value, string symbol)
{
   LibVtItem * p = new LibVtItem;
   p->kind = kind; p->value = value; p->symbol = symbol;
   return p;
}

bool cpp_lib_vtable_items (CmmClass * cls, Sequence <LibVtItem *> & items, Sequence <LibThunk *> & thunks, bool & implicit_dtor)
{
   cls = complete_class (cls);
   LibVtable * vt = ll_vtable (cls);
   if (cls == nullptr || vt == nullptr || ! vt->ok) return false;
   implicit_dtor = false;
   LibVtItem it;
   it.kind = LV_NUMBER; it.value = 0; it.symbol = "";
   items.add (lib_vt_item (it.kind, it.value, it.symbol));
   it.kind = LV_TYPEINFO;
   items.add (lib_vt_item (it.kind, it.value, it.symbol));
   for (int k = 0; k < vt->slots.size (); k ++)
   {
      CmmSimpleDecl * m = vt->slots.get (k);
      it.kind = LV_SYMBOL;
      it.value = 0;
      if (vt->keys.get (k) == "~")
      {
         bool second = k > 0 && vt->keys.get (k - 1) == "~";
         it.symbol = cpp_special_symbol (cls, second ? "D0Ev" : "D1Ev");
         if (! ll_declares_dtor (cls)) implicit_dtor = true;
      }
      else if (is_pure (m) || cpp_lib_special (m) == 3) it.symbol = "__cxa_pure_virtual";
      else it.symbol = cpp_lib_symbol (m);
      if (it.symbol == "") return false;
      items.add (lib_vt_item (it.kind, it.value, it.symbol));
   }
   Sequence <CmmClass *> sc;
   Sequence <long> so;
   ll_secondary (cls, 0, sc, so, 0);
   for (int i = 0; i < sc.size (); i ++)
   {
      LibVtable * bt = ll_vtable (sc.get (i));
      long off = so.get (i);
      if (bt == nullptr || ! bt->ok) return false;
      it.kind = LV_NUMBER; it.value = - off; it.symbol = "";
      items.add (lib_vt_item (it.kind, it.value, it.symbol));
      it.kind = LV_TYPEINFO; it.value = 0;
      items.add (lib_vt_item (it.kind, it.value, it.symbol));
      for (int k = 0; k < bt->slots.size (); k ++)
      {
         string key = bt->keys.get (k);
         string target = "";
         long delta = 0;
         bool own = false;
         CmmSimpleDecl * own_decl = nullptr;   // (nullptr: the destructor)
         if (key == "~")
         {
            bool second = k > 0 && bt->keys.get (k - 1) == "~";
            target = cpp_special_symbol (cls, second ? "D0Ev" : "D1Ev");
            delta = off;
            own = true;
            if (! ll_declares_dtor (cls)) implicit_dtor = true;
         }
         else
         {
            CmmSimpleDecl * decl = nullptr;
            long decl_off = 0;
            CmmClass * decl_cls = nullptr;
            if (! ll_overrider (cls, 0, key, off, decl, decl_off, decl_cls, 0)) decl = bt->slots.get (k), decl_off = off;
            if (is_pure (decl) || cpp_lib_special (decl) == 3) target = "__cxa_pure_virtual";
            else
            {
               target = cpp_lib_symbol (decl);
               delta = off - decl_off;
               own = decl_cls == cls;
               own_decl = decl;
            }
         }
         if (target == "" || delta < 0) return false;
         it.kind = LV_SYMBOL;
         it.value = 0;
         it.symbol = target;
         if (delta > 0)
         {
            it.symbol = "_ZThn" + IntToStr ((int) delta) + "_" + target.substr (2);
            if (own)
            {
               LibThunk * th = new LibThunk;
               th->symbol = it.symbol;
               th->target = target;
               th->delta = delta;
               th->decl = own_decl;
               thunks.add (th);
            }
         }
         items.add (lib_vt_item (it.kind, it.value, it.symbol));
      }
   }
   return true;
}

/* symbol of the copy constructor (assign = false: _ZN6QColorC1ERKS_) or of the copy assignment
   operator (assign = true: _ZN6QColoraSERKS_) of a class; when the class declares it, the symbol
   of the declaration, otherwise the symbol of the implicit one; "" = deleted or no name */
/* symbols of implicit copy constructors (no declaration in the class) => the class: the
   generator makes the constructor itself, a C++ compiler emits it only where it is used */
Dictionary <string, CmmClass *> cpp_lib_implicit_copy;
Dictionary <string, CmmClass *> cpp_lib_implicit_assign;   // the same for implicit copy assignment operators

string cpp_lib_copy_symbol (CmmClass * cls, bool assign)
{
   cls = complete_class (cls);
   if (cls == nullptr || cls->members == nullptr) return "";
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
   {
      CmmSimpleDecl * m = item->toSimpleDecl ();
      if (m == nullptr || m->template_decl != nullptr) continue;
      bool dtor = m->is_destructor || is_dtor_decl (m);
      bool ctor = ! dtor && (m->is_constructor || is_ctor_decl (m));
      if (assign)
      {
         CmmSpecialFuction * op = m->is_function ? m_operator (m) : nullptr;
         if (op == nullptr || ! op->spec_assign) continue;
      }
      else if (! ctor) continue;
      // one parameter: const T &
      bool is_const = false;
      string ref = "";
      CmmItemSect * ps = m_parameters (m, is_const, ref);
      if (ps == nullptr || ps->first == nullptr || ps->first->next != nullptr) continue;
      CmmSimpleDecl * p = ps->first->toSimpleDecl ();
      if (p == nullptr || p->declarator == nullptr) continue;
      CmmReferenceDeclarator * rd = p->declarator->toReferenceDeclarator ();
      if (rd == nullptr || rd->a_rrvalue) continue;
      CmmItem * ts = p->type_spec;
      if (CmmConstSpecifier * cs = ts != nullptr ? ts->toConstSpecifier () : nullptr) ts = cs->type_spec;
      CmmExpr * te = ts != nullptr ? ts->toExpr () : nullptr;
      CmmDecl * pd = te != nullptr ? m_name_decl (te) : nullptr;
      if (pd == nullptr || complete_class (pd->toClass ()) != cls) continue;
      if (cpp_lib_special (m) == 1) return "";   // = delete
      return cpp_lib_symbol (m);
   }
   // implicit
   MNode * n = m_decl_name (cls);
   if (n == nullptr) return "";
   Mangler mg;
   bool nested = false;
   string name = mg.name (n, nested);
   string result = "_ZN" + name + (assign ? "aS" : "C1") + "ERKS" + (nested ? IntToStr (mg.subs.size () - 2) : string ("")) + "_";
   if (! assign && ! cpp_lib_implicit_copy.contains (result)) cpp_lib_implicit_copy.store (result, cls);
   if (assign && ! cpp_lib_implicit_assign.contains (result)) cpp_lib_implicit_assign.store (result, cls);
   return result;
}

/* --lib-classes FILE: classes of the library headers with their layout */
class LibClasses
{
public:
   FILE * out;
   int count;
   int failed;
   bool vtables;
   LibClasses () : out (nullptr), count (0), failed (0), vtables (false) { }

   void list (CmmItemSect * items, string prefix, bool reachable)
   {
      for (CmmItem * item = items != nullptr ? items->first : nullptr; item != nullptr; item = item->next)
         visit (item, prefix, reachable);
   }

   void visit (CmmItem * item, string prefix, bool reachable)
   {
      if (item == nullptr) return;
      if (CmmNamespace * ns = item->toNamespace ())
      {
         list (ns->members, ns->item_name == "" ? prefix : prefix + ns->item_name + "::", reachable);
         return;
      }
      if (CmmExtern * ext = item->toExtern ())
      {
         list (ext->members, prefix, reachable);
         visit (ext->inner_declaration, prefix, reachable);
         return;
      }
      CmmClass * cls = item->toClass ();
      if (cls == nullptr || cls->members == nullptr || cls->template_decl != nullptr || cls->item_name == "") return;
      if (! cmm_lib_file (cls->src_file)) return;
      if ((int) cls->item_name.find ("__cm_lib_spec_") >= 0) return;
      LibLayout * l = cpp_lib_layout (cls);
      count ++;
      // class Outer::Inner { ... } outside of Outer: the name comes from the declaration
      if (cls->item_context != nullptr && cls->item_context->toClass () != nullptr && reachable)
      {
         prefix = prefix + cls->item_context->item_name + "::";
         reachable = false;
      }
      string name = prefix + cls->item_name;
      string line = name + "\t";
      if (l == nullptr || l->state != LL_OK)
      {
         failed ++;
         line = line + "?\t?\t" + (reachable ? "-" : "nested ") + "\t" + (l != nullptr ? l->why : string (""));
      }
      else
      {
         line = line + IntToStr ((int) l->size) + "\t" + IntToStr ((int) l->align) + "\t";
         string flags = "";
         if (l->polymorphic) flags = flags + "polymorphic ";
         if (l->nontrivial) flags = flags + "nontrivial ";
         if (l->pod) flags = flags + "pod ";
         if (l->empty) flags = flags + "empty ";
         if (! reachable) flags = flags + "nested ";
         if (flags == "") flags = "-";
         line = line + flags + "\t";
         for (int i = 0; i < l->bases.size (); i ++)
            line = line + (i > 0 ? " " : "") + l->bases.get (i)->item_name + "@" + IntToStr ((int) l->base_offsets.get (i));
      }
      line = line + "\n";
      fputs (line.c_str (), out);
      if (vtables && l != nullptr && l->state == LL_OK && l->polymorphic)
      {
         // virtual table: V class index method (class::name or class::~)
         LibVtable * vt = ll_vtable (cls);
         // group of the tables: G class symbol entries
         string gline = "G\t" + name + "\t" + cpp_lib_vtable_symbol (cls) + "\t" + IntToStr ((int) (cpp_lib_vtable_bytes (cls) / 8)) + "\n";
         fputs (gline.c_str (), out);
         if (vt == nullptr || ! vt->ok)
         {
            string none = "V\t" + name + "\t?\n";
            fputs (none.c_str (), out);
         }
         else
            for (int k = 0; k < vt->slots.size (); k ++)
            {
               CmmSimpleDecl * m = vt->slots.get (k);
               string owner = m->item_context != nullptr ? m->item_context->item_name : string ("");
               string mname = vt->keys.get (k) == "~" ? "~" + owner : m->item_name;
               string vline = "V\t" + name + "\t" + IntToStr (k) + "\t" + owner + "::" + mname + "\n";
               fputs (vline.c_str (), out);
            }
      }
      // nested classes (their names are reachable only when they are public - not known here)
      list (cls->members, name + "::", false);
   }
};

void cpp_lib_classes_write (CmmItemSect * decl_list, string file_name)
{
   LibClasses c;
   c.vtables = cmm_sw.lib_vtables;   // also the virtual tables (lines V)
   FILE * f = fopen (file_name.c_str (), "w");
   if (f == nullptr) error ("Cannot write " + file_name);
   c.out = f;
   c.list (decl_list, "", true);
   fclose (f);
   err_putln ("library classes: " + IntToStr (c.count) + " classes, " + IntToStr (c.failed) + " without a layout");
}

CLOSE_NAMESPACE
