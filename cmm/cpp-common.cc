/* cpp-common.cc - tridy C++ v C--: analyza nezavisla na generatoru (viz cpp-common.h);
   vystup C: c2c-cpp.cc, instrukce: instr-asm.cc */

#include "cpp-common.h"
#include "cpp-lib.h"   // classes of library headers: symbol, layout
#include "type-rules.h"   // int_literal_type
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

/* class of a library header (cmm.bin -isystem) with a known layout (cpp-lib.cc) */
static LibLayout * lib_class_layout (CmmClass * cls)
{
   if (! cpp_header_kind (cls)) return nullptr;
   if (cls->template_decl != nullptr) return nullptr;
   LibLayout * l = cpp_lib_layout (cls);
   return l != nullptr && l->state == LL_OK ? l : nullptr;
}

/* A class of C++ is one of two kinds (docs/options-and-classes-plan.md B5):
   - an imported class: the attribute size - its declaration was written by the gcc plugin
     (--import-classes, the wrappers cw_...) or made from the linked symbols (comp-foreign.cc).
     Its size, its bases and its symbols are attributes; this kind stays as it is.
   - a class of a library header (-isystem, --lib-headers) with a layout computed from its
     declaration (cpp-lib.cc). What is asked of it and not of a class of the compiled source
     is to become questions about where the code of the class is and about its ABI.
   A place that can meet only one of them asks that one; is_cpp_class asks both. The generators
   of C and of LLVM know only the imported classes. */
/* The class is treated as one of a library header: it is declared in one, or - the experiment
   -fone-class, B5 - it is a class of the compiled source with --lib-headers. The places that
   asked cmm_lib_file (cls->src_file) for the layout and for the members the compiler makes
   itself (the implicit constructors, operator = and destructor) ask this. */
bool cpp_header_kind (CmmClass * cls)
{
   if (cls == nullptr || cmm_lib_dirs.size () == 0) return false;
   return cmm_lib_file (cls->src_file) || (cmm_sw.one_class && cmm_lib_main != "");
}

bool is_imported_class (CmmClass * cls)
{
   cls = complete_class (cls);
   return cls != nullptr && find_attr (cls->attr, "size") != nullptr;
}

bool is_lib_class (CmmClass * cls)
{
   cls = complete_class (cls);
   return cls != nullptr && find_attr (cls->attr, "size") == nullptr && lib_class_layout (cls) != nullptr;
}

bool is_cpp_class (CmmClass * cls)
{
   return is_imported_class (cls) || is_lib_class (cls);
}

/* bez --import-classes: prvni trida C++ (atribut size) nebo wrapper funkce (name = cw_...)
   z deklaraci pluginu gcc (qt-wrap.t) je chyba prekladu - jazyk je jen C-- (before 2026-12-21
   check_imported_classes, a walk over the whole tree after the parse) - in the parser: a class
   when it is closed, a declaration when it is read; cmm_main.cc turns it on (cmm_check_imported) */
bool cmm_check_imported = false;

void parser_check_imported (CmmBasic * b)
{
   if (! cmm_check_imported || cmm_import_classes || b == nullptr) return;
   if (CmmClass * cls = b->toClass ())
      if (is_cpp_class (cls) && find_attr (cls->attr, "foreign") == nullptr)   // (foreign: made by comp-foreign.cc)
         error ("Imported C++ class " + cls->item_name + " (use --import-classes)",
                recallFileName (cls->src_file), cls->src_line, cls->src_col);
   if (CmmSimpleDecl * d = b->toSimpleDecl ())
      if (attr_value (d->attr, "name").substr (0, 3) == "cw_")
         error ("Imported C++ function " + d->item_name + " (use --import-classes)",
                recallFileName (d->src_file), d->src_line, d->src_col);
}

/* index virtualni metody ve vtable (atribut vindex z pluginu gcc), -1 = nevirtualni */
long cpp_vindex (CmmSimpleDecl * f)
{
   string v = f == nullptr ? "" : attr_value (f->attr, "vindex");
   if (v == "" && f != nullptr && cmm_lib_dirs.size () > 0 &&
       (cmm_lib_file (f->src_file) || (cmm_sw.one_class && cmm_lib_main != "" && member_class (f) != nullptr)))
      return cpp_lib_vindex (f);   // library header: computed virtual table (cpp-lib.cc)
   if (v == "") return -1;
   long n = -1;
   bool ok = false;
   StrToLong (v, n, ok);
   return ok ? n : -1;
}


CmmClass * cpp_root_class_common (CmmClass * cls);
CmmClass * cpp_lookup_class (CmmClass * cls);   // trida C++ nebo baze C++ tridy C--   // jmena pomocnych promennych cm_vo1, cm_vo2, ...

string cpp_symbol (CmmDecl * decl)
{
   CmmSimpleDecl * s = convSimpleDecl (decl);
   if (s == nullptr) return "";
   string name = attr_value (s->attr, "name");
   if (name == "" && cmm_lib_dirs.size () > 0 && cmm_lib_file (s->src_file))
   {
      // library header: the symbol by the Itanium ABI (computed once)
      static Dictionary <CmmSimpleDecl *, string> symbols;
      if (symbols.contains (s)) return symbols.get (s);
      name = cpp_lib_symbol (s);
      symbols.store (s, name);
   }
   // -fone-class: a member function of a class of the compiled source - the symbol its code
   // gets (cm_method_symbol: without the suffix the overloads have inside the compiler)
   else if (name == "" && cmm_sw.one_class && cmm_lib_main != "" && cmm_lib_dirs.size () > 0)
   {
      CmmClass * mc = member_class (s);
      if (mc != nullptr && (s->is_function || is_ctor_decl (s) || is_dtor_decl (s))) name = cm_method_symbol (mc, s);
   }
   return name;
}

/* function of C++, not of C-- (an overloaded function of a library header: the checks of C-- see
   only one of the overloads, the function is selected by cpp_resolve) */
bool cpp_is_function (CmmDecl * decl)
{
   if (decl == nullptr) return false;
   if (cmm_lib_dirs.size () > 0 && cmm_lib_file (decl->src_file)) return true;
   // (method of a library class defined in the main file: QString QChar::decomposition () const { ... })
   if (cmm_lib_dirs.size () > 0 && is_cpp_class (member_class (decl))) return true;
   return cpp_symbol (decl) != "";
}

bool cpp_nontrivial (CmmClass * cls)
{
   if (LibLayout * l = lib_class_layout (complete_class (cls))) return l->nontrivial;
   return attr_value (complete_class (cls)->attr, "nontrivial") != "";
}

string cpp_size (CmmClass * cls)
{
   if (LibLayout * l = lib_class_layout (complete_class (cls))) return IntToStr ((int) l->size);
   return attr_value (complete_class (cls)->attr, "size");
}

string cpp_align (CmmClass * cls)
{
   if (LibLayout * l = lib_class_layout (complete_class (cls))) return IntToStr ((int) l->align);
   return attr_value (complete_class (cls)->attr, "align");
}

/* an object of a class of a library header is used by value (variable, member, new, size): the
   generator must know its layout - otherwise it would treat the class as a class of C-- */
void cpp_lib_require_layout (CmmClass * cls)
{
   cls = complete_class (cls);
   if (cls == nullptr || cmm_lib_dirs.size () == 0 || ! cmm_lib_file (cls->src_file)) return;
   if (lib_class_layout (cls) != nullptr) return;
   if (cpp_lib_known_size (cls) > 0) return;   // QFlags <E>: an int
   if (cls->template_decl != nullptr)
      error ("Object of the class template " + cls->item_name + " of a library header: templates of library " +
             "headers are not instantiated (only pointers and references to them can be used)");
   if (cls->members == nullptr)
      error ("Object of the class " + cls->item_name + " of a library header: the class is only declared");
   LibLayout * l = cpp_lib_layout (cls);
   error ("Object of the class " + cls->item_name + " of a library header: its layout is not known" +
          (l != nullptr && l->why != "" ? " (" + l->why + ")" : string ("")));
}

/* std::move (x) in a function of a header (qMove (copy) of QVector <T>::append): the object x
   itself - cmm has no rvalue references, the copy constructor takes it */
CmmExpr * cpp_lib_move_arg (CmmExpr * e)
{
   CmmCallExpr * call = e != nullptr && cmm_lib_main != "" ? e->toCallExpr () : nullptr;
   if (call == nullptr || call->left == nullptr || call->param_list == nullptr || call->param_list->first == nullptr ||
       call->param_list->first->next != nullptr) return nullptr;
   // (std::forward <T> (x): the name of the template with its arguments, around or after the qualifier)
   CmmExpr * callee = call->left;
   if (CmmTemplateName * tn = callee->toTemplateName ()) callee = tn->left;
   CmmCompoundName * cn = callee != nullptr ? callee->toCompoundName () : nullptr;
   if (cn == nullptr || cn->left == nullptr || cn->right == nullptr || cn->left->kind != simpleName) return nullptr;
   CmmExpr * fname = cn->right;
   if (CmmTemplateName * rn = fname->toTemplateName ()) fname = rn->left;
   if (fname == nullptr || fname->kind != simpleName) return nullptr;
   if (get_simple_name (cn->left) != "std" || (get_simple_name (fname) != "move" && get_simple_name (fname) != "forward")) return nullptr;
   return call->param_list->first->toExpr ();
}

/* operator == (a, b), an operator called as a function by its name in a function of a header:
   the expression a == b (a new node), nullptr = another call */
CmmBinaryExpr * cpp_lib_operator_expr (CmmCallExpr * call)
{
   if (call == nullptr || cmm_lib_main == "" || call->left == nullptr || call->left->kind != specialName || call->param_list == nullptr) return nullptr;
   CmmItem * i1 = call->param_list->first;
   CmmItem * i2 = i1 != nullptr ? i1->next : nullptr;
   CmmExpr * a1 = i1 != nullptr ? i1->toExpr () : nullptr;
   CmmExpr * a2 = i2 != nullptr && i2->next == nullptr ? i2->toExpr () : nullptr;
   string op = cpp_special_op (call->left->toSpecialFuction ());
   CmmKind kind = op == "==" ? eqExpr : op == "!=" ? neExpr : op == "<" ? ltExpr : op == ">" ? gtExpr : op == "<=" ? leExpr :
                  op == ">=" ? geExpr : op == "+" ? addExpr : op == "-" ? subExpr : op == "*" ? mulExpr : op == "/" ? divExpr : callExpr;
   if (a1 == nullptr || a2 == nullptr || kind == callExpr) return nullptr;
   CmmBinaryExpr * b = new CmmBinaryExpr;
   b->kind = kind;
   b->left = a1;
   b->right = a2;
   b->src_file = call->src_file; b->src_line = call->src_line; b->src_col = call->src_col;
   return b;
}

/* symbol of the copy constructor (attribute copy) or of the copy assignment operator (attribute
   assign) of a C++ class; library header: computed (cpp-lib.cc) */
string cpp_copy_symbol (CmmClass * cls, bool assign)
{
   cls = complete_class (cls);
   if (cls == nullptr) return "";
   if (lib_class_layout (cls) != nullptr) return cpp_lib_copy_symbol (cls, assign);
   return attr_value (cls->attr, assign ? "assign" : "copy");
}

/* x = y of a library class without a declared operator = whose members and bases are numbers,
   pointers and classes of the same kind: a copy of the bytes (QModelIndex - not trivial only
   by its copy constructor) */
/* The class of C++ declares operator = itself, or a base or a member object of it does: its
   assignment is not a copy of bytes even when the class is trivial for the calls (no copy
   constructor and no destructor - struct Inner { int id; Inner & operator = (const Inner &); };
   as a member of another class was copied as bytes by the implicit operator = of that class). */
bool cpp_user_assign (CmmClass * cls, int depth)
{
   cls = complete_class (cls);
   if (cls == nullptr || cls->members == nullptr || depth > 20 || cmm_lib_main == "") return false;
   LibLayout * l = lib_class_layout (cls);
   if (l == nullptr) return false;
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * m = item->toSimpleDecl ())
         if (m->is_function && cpp_decl_op (m) == "=") return true;
   for (int i = 0; i < l->bases.size (); i ++)
      if (cpp_user_assign (l->bases.get (i), depth + 1)) return true;
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * f = item->toSimpleDecl ())
         if (is_field (f) && ! is_ref_decl (f))
         {
            CmmType * t = strip_ref (f->item_type);
            while (t != nullptr && t->toArrayDeclarator () != nullptr) t = strip_ref (t->toArrayDeclarator ()->type_from);
            if (t == nullptr || is_pointer_type (t)) continue;
            if (cpp_user_assign (class_of_type (t), depth + 1)) return true;
         }
   return false;
}

/* the assignment of an object of the class is a copy of its bytes */
bool cpp_bytes_assign (CmmClass * cls)
{
   if (! cpp_nontrivial (cls) && ! cpp_user_assign (cls, 0)) return true;
   return cpp_trivial_assign (cls, 0);
}

bool cpp_trivial_assign (CmmClass * cls, int depth)
{
   cls = complete_class (cls);
   if (cls == nullptr || cls->members == nullptr || depth > 20 || cmm_lib_main == "") return false;
   LibLayout * l = lib_class_layout (cls);
   if (l == nullptr || l->polymorphic) return false;
   Sequence <CmmSimpleDecl *> ops;
   cpp_op_candidates (cls, "=", ops);
   for (int i = 0; i < ops.size (); i ++)
      if (member_class (ops.get (i)) == cls) return false;   // declared here
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * m = item->toSimpleDecl ())
         if (m->is_function && cpp_decl_op (m) == "=") return false;   // (also = delete, without a symbol)
   for (int i = 0; i < l->bases.size (); i ++)
      if (! cpp_trivial_assign (l->bases.get (i), depth + 1)) return false;
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * f = item->toSimpleDecl ())
         if (is_field (f))
         {
            if (is_ref_decl (f)) return false;
            CmmType * t = strip_ref (f->item_type);
            while (t != nullptr && t->toArrayDeclarator () != nullptr) t = strip_ref (t->toArrayDeclarator ()->type_from);
            if (t == nullptr || is_pointer_type (t)) continue;
            CmmClass * fc = class_of_type (t);
            if (fc == nullptr) continue;
            if (cpp_lib_known_size (fc) > 0) continue;   // QFlags <E>
            if ((cpp_nontrivial (fc) || cpp_user_assign (fc, depth + 1)) && ! cpp_trivial_assign (fc, depth + 1)) return false;
         }
   return true;
}

/* posun baze "to" v objektu "from" (base (B, posun) v atributech); -1 = neni baze */
long cpp_base_offset (CmmClass * from, CmmClass * to)
{
   from = complete_class (from);
   to = complete_class (to);
   if (from == nullptr || to == nullptr) return -1;
   if (from == to) return 0;
   if (LibLayout * l = lib_class_layout (from))
   {
      // library header: offsets from the computed layout
      // (a virtual base, or a base of one: where it is in the object is known only from the
      // virtual table of the object - CPP_VBASE and the offset inside the virtual base)
      for (int i = 0; i < l->vbases.size (); i ++)
      {
         long inner = cpp_base_offset (l->vbases.get (i), to);
         if (inner >= 0 && inner < CPP_VBASE) return CPP_VBASE + inner;
      }
      for (int i = 0; i < l->bases.size (); i ++)
      {
         long inner = cpp_base_offset (l->bases.get (i), to);
         if (inner >= 0) return l->base_offsets.get (i) + inner;
      }
      return -1;
   }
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
void cpp_declarators (CmmDeclarator * d, CppType & t);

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
   // typedef struct Vec_ { ... } Vec; - the class is written in the typedef
   if (CmmClass * sc = spec->toClass ())
   {
      if (sc->template_decl != nullptr) return;
      t.kind = T_CLASS; t.cls = complete_class (sc); t.base = t.cls->item_name;
      return;
   }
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
   if (CmmTypename * tn = spec->toTypename ()) { cpp_base_type (tn->qual_name, t); return; }
   if (CmmName * n = spec->toName ())
   {
      // declaration of the name (Qt::WindowFlags: the name after ::; QFlags <E>: the template)
      CmmDecl * decl = n->item_decl;
      CmmTemplateName * tpl = n->toTemplateName ();
      CmmClass * inst = tpl != nullptr ? convClass (tpl->item_decl) : nullptr;
      if (inst != nullptr && inst->template_decl == nullptr && cmm_lib_inst_name.contains (inst))
         decl = inst;   // QList <int> of a library header: the class of the instance
      else if (tpl != nullptr && tpl->left != nullptr)
      {
         decl = tpl->left->item_decl;
         if (decl == nullptr)
            if (CmmCompoundName * cn = tpl->left->toCompoundName ())
               if (cn->right != nullptr) decl = cn->right->item_decl;
      }
      if (decl == nullptr)
         if (CmmCompoundName * cn = n->toCompoundName ())
            if (cn->right != nullptr) decl = cn->right->item_decl;
      // a typedef of the source (typedef struct Vec_ { long x, y; } Vec; as the type of a
      // parameter): its type, as in cpp_from_type for the argument
      if (decl != nullptr && cmm_sw.one_class && cmm_lib_main != "" && ! cmm_lib_file (decl->src_file))
         if (CmmTypedef * td = decl->toTypedef ())
         {
            static int source_depth = 0;
            bool td_func = false;
            for (CmmDeclarator * fdc = td->declarator; fdc != nullptr && ! td_func; fdc = fdc->inner_declarator)
               if (fdc->toFunctionDeclarator () != nullptr) td_func = true;
            if (! td_func && td->template_decl == nullptr && td->type_spec != nullptr && source_depth < 20)
            {
               source_depth ++;
               cpp_base_type (td->type_spec, t);
               source_depth --;
               cpp_declarators (td->declarator, t);
               return;
            }
         }
      // library headers: typedef => its type, enum => int, QFlags <E> => int (the same in the ABI)
      if (decl != nullptr && cmm_lib_dirs.size () > 0 && cmm_lib_file (decl->src_file))
      {
         if (CmmTypedef * td = decl->toTypedef ())
         {
            string known = cpp_lib_known_typedef (td->item_name);
            if (known != "")
            {
               t.kind = T_INT;
               t.base = known == "y" ? "unsigned long long" : known == "x" ? "long long" : known == "m" ? "unsigned long" : "long";
               return;
            }
            static int depth = 0;
            // a typedef of a pointer to a function (typedef QObject * (* QtPluginInstanceFunction) ();
            // of qplugin.h): not a pointer to the class of its result
            bool td_func = false;
            if (cmm_lib_main != "")
               for (CmmDeclarator * fdc = td->declarator; fdc != nullptr && ! td_func; fdc = fdc->inner_declarator)
                  if (fdc->toFunctionDeclarator () != nullptr) td_func = true;
            if (td_func)
            {
               t.kind = T_OTHER;
               t.base = td->item_name;
               return;
            }
            if (td->template_decl == nullptr && td->type_spec != nullptr && depth < 20)
            {
               depth ++;
               cpp_base_type (td->type_spec, t);
               cpp_declarators (td->declarator, t);
               depth --;
               return;
            }
         }
         if (decl->toEnum () != nullptr)
         {
            t.kind = T_INT;
            t.base = "int";
            t.is_enum = true;
            t.en = decl->toEnum ();
            return;
         }
         if (CmmClass * tc = decl->toClass ())
            if (tc->template_decl != nullptr && tc->item_name == "QFlags")
            {
               t.kind = T_INT;
               t.base = "int";
               t.is_flags = true;
               return;
            }
      }
      CmmClass * cls = complete_class (convClass (decl));
      if (cls != nullptr && (tpl == nullptr || cls->template_decl == nullptr))
      {
         t.kind = T_CLASS; t.cls = cls; t.base = cls->item_name; return;
      }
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
      // (--lib-headers) an array as a parameter or as an argument is a pointer:
      // void longjmp (struct __jmp_buf_tag env [1], int) of glibc, jmp_buf (a typedef of an array)
      else if (d->toArrayDeclarator () != nullptr && cmm_lib_main != "") t.ptr ++;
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
      // (an array - jmp_buf of glibc, char buf [20]: a pointer to the first element; an array of
      // char was a number: string key = buf; called basic_string (const allocator &))
      else if (type->toArrayDeclarator () != nullptr && cmm_lib_main != "" && ! cmm_sw.no_array_arg)
         { t.ptr ++; type = type->toArrayDeclarator ()->type_from; }
      else break;
   }
   if (type == nullptr) return;
   if (CmmClass * cls = type->toClass ())
   {
      cls = complete_class (cls);
      t.kind = T_CLASS; t.cls = cls; t.base = cls->item_name;
      return;
   }
   // library headers: the type of an expression is a typedef (qreal) or an enum
   if (CmmTypedef * td = type->toTypedef ())
   {
      static int depth = 0;
      string known = cpp_lib_known_typedef (td->item_name);
      if (known != "")
      {
         t.kind = T_INT;
         t.base = known == "y" ? "unsigned long long" : known == "x" ? "long long" : known == "m" ? "unsigned long" : "long";
         return;
      }
      if (td->type_spec != nullptr && td->template_decl == nullptr && depth < 20)
      {
         depth ++;
         cpp_base_type (td->type_spec, t);
         cpp_declarators (td->declarator, t);
         depth --;
         return;
      }
   }
   if (type->toEnum () != nullptr)
   {
      t.kind = T_INT; t.base = "int"; t.is_enum = true; t.en = type->toEnum ();
      return;
   }
   cpp_base_type (type, t);
}

/* typ v C: reference a objekt netrivialni tridy hodnotou => ukazatel */
string cpp_c_type (CppType & t)
{
   string s = t.base;
   if (t.kind == T_OTHER && s == "") s = "void";
   if (t.is_const && t.kind != T_CLASS && t.ptr > 0) s = "const " + s;
   for (int i = 0; i < t.ptr; i++) s += " *";
   if (t.ref) s += " *";
   else if (t.kind == T_CLASS && t.ptr == 0 && cpp_nontrivial (t.cls)) s += " *";
   return s;
}

bool cpp_is_object (CppType & t)       // objekt tridy C++ (ne ukazatel)
{
   return t.kind == T_CLASS && t.ptr == 0 && is_cpp_class (t.cls);
}

long cpp_class_bytes (CmmClass * cls);
bool cpp_sret (CppType & t)            // vysledek pres skryty ukazatel
{
   // (a trivial class larger than 16 bytes is returned in memory too - QRectF, QLineF)
   return cpp_is_object (t) && ! t.ref && (cpp_nontrivial (t.cls) || cpp_class_bytes (complete_class (t.cls)) > 16);
}

/* vysledek funkce f pres skryty ukazatel: netrivialni trida (ABI), nebo wrapper (cw_...,
   plugin wrapt=1), ktery vraci kazdy objekt pres void * ret - i trivialni QSize, QPoint */
bool cpp_func_sret (CmmSimpleDecl * f)
{
   if (f == nullptr) return false;
   CppType rt = cpp_result_type (f);
   if (cpp_sret (rt)) return true;
   return cpp_is_object (rt) && ! rt.ref && cpp_symbol (f).substr (0, 3) == "cw_";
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





/* --lib-headers: (const T &) x, (T &) x with an object x of the class T of a library - the
   object itself (c ? (const QString &) QString::fromLatin1 ("") : text of qtextlayout.cpp);
   nullptr = another expression */
static CmmExpr * cpp_ref_cast_object (CmmExpr * e)
{
   if (e == nullptr || e->kind != castExpr || cmm_lib_main == "") return nullptr;
   CmmCastExpr * c = e->toCastExpr ();
   if (c == nullptr || c->left == nullptr || c->right == nullptr) return nullptr;
   CmmSubexprExpr * t = c->left->toSubexprExpr ();
   if (t == nullptr || t->param == nullptr || t->ptr == nullptr || t->ptr->first == nullptr) return nullptr;
   if (! t->ptr->first->ref_sprc || t->ptr->first->next != nullptr) return nullptr;
   // (the name of the type, also with const: spec_type as for the type of the cast)
   CmmClass * tc = class_of_type (spec_type (t->param));
   if (tc == nullptr && e->item_type != nullptr) tc = class_of_type (e->item_type);   // (const T &)
   if (tc == nullptr && e->item_type != nullptr)
   {
      CppType ct;
      cpp_from_type (e->item_type, ct);
      if (ct.kind == T_CLASS && ct.ptr == 0) tc = ct.cls;
   }
   tc = complete_class (tc);
   if (tc == nullptr || ! is_cpp_class (tc)) return nullptr;
   CmmType * vt = c->right->item_type;
   if (vt == nullptr || is_pointer_type (vt) || is_array_type (vt)) return nullptr;
   if (complete_class (class_of_type (vt)) != tc) return nullptr;
   return c->right;
}

CmmExpr * strip_parens (CmmExpr * e)
{
   while (e != nullptr)
   {
      if (e->toSubexprExpr () != nullptr && e->toSubexprExpr ()->param != nullptr &&
          (e->toSubexprExpr ()->ptr == nullptr || e->toSubexprExpr ()->ptr->first == nullptr))
         e = e->toSubexprExpr ()->param;
      else if (CmmExpr * inner = cpp_ref_cast_object (e)) e = inner;
      else break;
   }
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
/* T (value) - an object of the class made from a value (a branch of c ? "text" : object) */
static CmmExpr * cpp_text_object (CmmClass * cls, CmmExpr * value)
{
   CmmSimpleName * tn = new CmmSimpleName;
   tn->kind = simpleName;
   tn->id = cls->item_name;
   tn->item_decl = cls;
   tn->type_flag = true;
   CmmCallExpr * call = new CmmCallExpr;
   call->kind = callExpr;
   call->left = tn;
   call->param_list = new CmmItemSect;
   call->param_list->add (value);
   call->item_type = cls;
   call->src_file = value->src_file;
   call->src_line = value->src_line;
   call->src_col = value->src_col;
   tn->src_file = value->src_file;
   tn->src_line = value->src_line;
   tn->src_col = value->src_col;
   return call;
}

CmmClass * cpp_ctor_class (CmmExpr * left)
{
   CmmDecl * decl = left->item_decl;
   if (decl == nullptr)
      if (CmmCompoundName * cn = left->toCompoundName ())
         decl = cn->right->item_decl;
   CmmClass * cls = complete_class (convClass (decl));
   if (cls == nullptr && decl != nullptr)
      if (CmmTypedef * td = decl->toTypedef ())   // QTextDocument::FindFlags (flags) - typedef tridy
         cls = class_of_type (td->item_type);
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
   return cpp_special_op (n->toSpecialFuction ());
}

/* operator of the name "operator+" */
string cpp_special_op (CmmSpecialFuction * sf)
{
   if (sf == nullptr) return "";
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
   if (sf->spec_shr) return ">>";
   if (sf->spec_index) return "[]";
   if (sf->spec_call) return "()";
   if (sf->spec_log_not) return "!";
   if (sf->spec_deref) return "->";
   if (sf->spec_not) return "~";
   if (sf->spec_inc) return "++";
   if (sf->spec_dec) return "--";
   if (sf->spec_and) return "&";
   if (sf->spec_or) return "|";
   if (sf->spec_xor) return "^";
   if (sf->spec_and_assign) return "&=";
   if (sf->spec_or_assign) return "|=";
   if (sf->spec_xor_assign) return "^=";
   if (sf->spec_mod_assign) return "%=";
   if (sf->spec_shl_assign) return "<<=";
   if (sf->spec_shr_assign) return ">>=";
   return "";
}

/* class named by new T: the class, or the class of a typedef (typedef QList <Fn> FnList;
   new FnList - with --lib-headers the instance of a template of a library header) */
CmmClass * cpp_new_class (CmmName * name)
{
   if (name == nullptr) return nullptr;
   CmmClass * cls = complete_class (convClass (name->item_decl));
   if (cls == nullptr && cmm_lib_main != "" && name->item_decl != nullptr && name->item_decl->toTypedef () != nullptr)
   {
      CmmType * t = spec_type (name);
      if (t != nullptr && ! is_pointer_type (t) && ! is_array_type (t)) cls = complete_class (class_of_type (t));
   }
   return cls;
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
      case shrExpr: return ">>";   // QDataStream >> x
      case bitAndExpr: return "&";   // region & mask
      case bitOrExpr: return "|";
      case bitXorExpr: return "^";
      case andAssignExpr: return "&=";
      case orAssignExpr: return "|=";
      case xorAssignExpr: return "^=";
      case modAssignExpr: return "%=";
      case shlAssignExpr: return "<<=";
      case shrAssignExpr: return ">>=";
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

/* QFlags <E> (x): the expression x (nullptr = another expression) */
static CmmExpr * cpp_flags_ctor_value (CmmExpr * x)
{
   x = strip_parens (x);
   if (x == nullptr || x->kind != callExpr) return nullptr;
   CmmCallExpr * call = x->toCallExpr ();
   if (call->left == nullptr) return nullptr;
   bool flags = false;
   if (CmmTemplateName * tn = call->left->toTemplateName ())
      flags = tn->left != nullptr && get_simple_name (tn->left) == "QFlags";
   if (! flags)
      if (CmmClass * lc = convClass (call->left->item_decl))
         flags = lc->item_name.substr (0, 6) == "QFlags";
   if (! flags) return nullptr;
   if (call->param_list == nullptr || call->param_list->first == nullptr || call->param_list->first->next != nullptr) return nullptr;
   return call->param_list->first->toExpr ();
}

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
      case realValue:   a.kind = A_REAL; a.base = "double"; return a;
      case stringValue: a.kind = A_STR; return a;
      default: break;
   }
   if (id == "nullptr" || id == "NULL") { a.kind = A_NULL; return a; }
   if (id == "true" || id == "false") { a.kind = A_BOOL; return a; }
   if (CmmEnumItem * ei = cpp_enum_item (e))
   {
      a.kind = A_INT; a.base = "int"; a.is_enum = true;
      a.en = ei->item_context != nullptr ? ei->item_context->toEnum () : nullptr;
      return a;
   }
   // Qt::AlignLeft | Qt::AlignTop
   if (e->kind == bitOrExpr)
      if (CmmBinaryExpr * be = e->toBinaryExpr ())
      {
         CppArg x = cpp_arg (be->left);
         CppArg y = cpp_arg (be->right);
         if (x.is_enum && y.is_enum) { a.kind = A_INT; a.base = "int"; a.is_enum = true; return a; }
      }

   if (CmmExpr * uc = cpp_unary_call (e)) return cpp_arg (uc);   // *it, ++ it
   if (CmmAccessExpr * ac = e->toAccessExpr ()) cpp_fix_arrow (ac);   // p->x with an object p
   // * p with a pointer to an object (* new QThreadPrivate (data)): the object
   if (e->kind == derefExpr && cmm_lib_main != "")
   {
      CppArg pa = cpp_arg (e->toDerefExpr ()->param);
      if (pa.kind == A_PTR && pa.cls != nullptr)
      {
         a.kind = A_OBJ;
         a.cls = pa.cls;
         a.lvalue = true;
         return a;
      }
   }
   CppType t;
   bool known = false;
   if (CmmBinaryExpr * b = e->toBinaryExpr ())
      if (cpp_kind_op (e->kind) != "" && e->kind != assignExpr)
      {
         bool member = false;
         CmmSimpleDecl * f = cpp_resolve_op_common (b, member);
         if (f != nullptr) { t = cpp_result_type (f); known = true; }
      }
   if (! known)
      if (CmmIndexExpr * ix = e->toIndexExpr ())
         if (CmmSimpleDecl * f = cpp_resolve_index (ix)) { t = cpp_result_type (f); known = true; }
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
            if (CmmClass * cls = cpp_new_class (nm))
            { t.kind = T_CLASS; t.cls = cls; t.ptr = 1; known = true; }
   }
   // c ? "text" : "other" - a text (explain (name, inv ? "ifndef" : "ifdef") with std::string)
   if (! known && e->kind == condExpr && cmm_lib_main != "")
      if (CmmAssignmentExpr * ce = e->toAssignmentExpr ())
         if (ce->middle != nullptr && ce->right != nullptr)
         {
            // c ? QFlags <E> (E::a) : QFlags <E> (0) - flags are whole numbers here: the values
            // inside (recalcAdvances (n, glyphs, flags & x ? QFlags <...> (...) : QFlags <...> (0)))
            {
               CmmExpr * fm = cpp_flags_ctor_value (ce->middle);
               CmmExpr * fr = cpp_flags_ctor_value (ce->right);
               if (fm != nullptr && fr != nullptr)
               {
                  ce->middle = fm;
                  ce->right = fr;
                  e->item_type = fm->kind != intValue && fm->item_type != nullptr ? fm->item_type : fr->item_type;
               }
            }
            CppArg m = cpp_arg (ce->middle);
            CppArg r = cpp_arg (ce->right);
            if (m.kind == A_STR && r.kind == A_STR) { a.kind = A_STR; return a; }
            // c ? 0 : p, c ? p : 0 - the pointer (realloc (size == N ? 0 : b, n), select (n, r, w, 0,
            // timeout < 0 ? 0 : & tv) in the sources of Qt 4)
            bool mz = ce->middle->kind == intValue && ce->middle->toIntValue () != nullptr && ce->middle->toIntValue ()->value == "0";
            bool rz = ce->right->kind == intValue && ce->right->toIntValue () != nullptr && ce->right->toIntValue ()->value == "0";
            if (mz && (r.kind == A_PTR || r.kind == A_STR)) { r.lvalue = false; return r; }
            if (rz && (m.kind == A_PTR || m.kind == A_STR)) { m.lvalue = false; return m; }
            // whole numbers in both branches (c ? QFlags <E> (a) : QFlags <E> (0) - flags are
            // numbers here; the type of the expression itself was the class QFlags <E>)
            if (m.kind == A_INT && r.kind == A_INT)
            {
               if (m.is_enum && ! r.is_enum) { r.lvalue = false; r.zero = false; return r; }
               m.lvalue = false;
               m.zero = false;
               return m;
            }
            // an object of one class in both branches (c ? QFlags <E> (a) : QFlags <E> (0))
            if (m.kind == A_OBJ && r.kind == A_OBJ && m.cls != nullptr && r.cls != nullptr &&
                complete_class (m.cls) == complete_class (r.cls))
            { m.lvalue = false; return m; }
            // c ? string ("unsigned") : string ("int"), c ? "" : "_" + IntToStr (i) with the
            // real std::string - an object of the class in both branches; a text in one branch is
            // the object made from it (the branch becomes T ("text"))
            bool mo = m.kind == A_OBJ && is_cpp_class (m.cls);
            bool ro = r.kind == A_OBJ && is_cpp_class (r.cls);
            CmmClass * cc = nullptr;
            if (mo && ro && complete_class (m.cls) == complete_class (r.cls)) cc = m.cls;
            else if (mo && r.kind == A_STR) { cc = m.cls; ce->right = cpp_text_object (cc, ce->right); }
            else if (ro && m.kind == A_STR) { cc = r.cls; ce->middle = cpp_text_object (cc, ce->middle); }
            if (cc != nullptr)
            {
               e->item_type = cc;
               a.kind = A_OBJ;
               a.cls = cc;
               return a;
            }
         }
   // T (args) with a class of the source (pixmaps += QPixmapIconEngineEntry (pixmap, mode, state);
   // the call of the constructor has no type yet): an object of that class - it was a value of
   // an unknown kind, and operator+= (const QVector <T> &) was taken instead of (const T &)
   if (! known && e->item_type == nullptr && cmm_lib_main != "")
      if (CmmCallExpr * tc = e->toCallExpr ())
         if (tc->left != nullptr && (tc->left->kind == simpleName || tc->left->kind == compoundName))
         {
            CmmDecl * td = tc->left->item_decl;
            if (td == nullptr && tc->left->toCompoundName () != nullptr && tc->left->toCompoundName ()->right != nullptr)
               td = tc->left->toCompoundName ()->right->item_decl;
            CmmClass * tcls = td != nullptr ? td->toClass () : nullptr;
            if (tcls != nullptr && ! is_cpp_class (complete_class (tcls)))
            {
               a.kind = A_OBJ;
               a.cls = complete_class (tcls);
               return a;
            }
         }
   if (! known)
   {
      cpp_from_type (e->item_type, t);
      a.lvalue = e->kind == simpleName || e->kind == derefExpr || e->toAccessExpr () != nullptr ||
                 e->kind == indexExpr;
   }
   // reinterpret_cast <qint8 &> (i), static_cast <T &> (x): a place (* this >> reinterpret_cast
   // <qint8 &> (i) of QDataStream::operator>> (quint8 &))
   // (the type of the expression can be without the reference: the declarator of the cast)
   if (! known && e->kind == modernCastExpr && cmm_lib_main != "" && ! t.is_const)
      if (CmmModernCastExpr * mc = e->toModernCastExpr ())
      {
         bool ref = t.ref;
         if (mc->type != nullptr)
            for (CmmDeclarator * d = mc->type->declarator; d != nullptr; d = d->inner_declarator)
               if (d->kind == referenceDeclarator) ref = true;
         bool cst = mc->type != nullptr && mc->type->type_spec != nullptr && mc->type->type_spec->toConstSpecifier () != nullptr;
         if (ref && ! cst) a.lvalue = true;
      }
   // the result of a function or an operator that is a reference (*it of QList <int>::iterator,
   // list [i]): a place - an argument for a parameter int &
   if (known && t.ref && ! t.is_const) a.lvalue = true;
   if (t.kind == T_CLASS && t.ptr == 0) { a.kind = A_OBJ; a.cls = t.cls; return a; }
   if (t.kind == T_CLASS && t.ptr == 1) { a.kind = A_PTR; a.cls = t.cls; return a; }
   if (t.kind == T_CHAR && t.ptr == 1) { a.kind = A_STR; return a; }
   if (t.ptr > 0) { a.kind = A_PTR; return a; }
   if (t.kind == T_INT || t.kind == T_CHAR) { a.kind = A_INT; a.base = t.base; a.is_enum = t.is_enum || t.is_flags; a.en = t.is_enum ? t.en : nullptr; return a; }
   if (t.kind == T_BOOL) { a.kind = A_BOOL; return a; }
   if (t.kind == T_REAL) { a.kind = A_REAL; a.base = t.base; return a; }
   return a;
}

/* operator T () of a class of a library header (read as T operator_conv_... ()): its type */
static bool cpp_conv_type (CmmSimpleDecl * f, CppType & t)
{
   if (f == nullptr || ! f->is_function || f->item_name.substr (0, 14) == "operator_conv_" == false) return false;
   t = cpp_result_type (f);
   return true;
}

/* conversion operator of the class of an object to the type of a parameter
   (QByteArray::operator const char * () for const char *), nullptr = none */
CmmSimpleDecl * cpp_conv_operator (CmmClass * from, CppType & p)
{
   if (cmm_lib_main == "") return nullptr;
   if (p.kind == T_OTHER || (p.ref && ! p.is_const && p.ptr == 0)) return nullptr;
   for (int guard = 0; from != nullptr && guard < 20; guard ++)
   {
      from = complete_class (from);
      if (from == nullptr || from->members == nullptr || ! is_cpp_class (from)) return nullptr;
      for (CmmItem * item = from->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * f = item->toSimpleDecl ())
         {
            CppType t;
            if (! cpp_conv_type (f, t) || cpp_symbol (f) == "") continue;
            if (t.ptr != p.ptr) continue;
            if (p.kind == T_CLASS)
            {
               if (t.kind != T_CLASS) continue;
               // (operator T * () for a pointer to a base of T - QPointer <QMenu> for QObject *; the
               // base at the start of the object)
               if (complete_class (t.cls) != complete_class (p.cls) &&
                   ! (p.ptr == 1 && cpp_base_offset (t.cls, p.cls) == 0)) continue;
            }
            else if (t.ptr > 0)
            {
               if (t.kind != p.kind && p.kind != T_VOID) continue;   // const char * for const char *, any pointer for void *
            }
            else if (t.kind != p.kind && ! ((t.kind == T_INT || t.kind == T_CHAR) && (p.kind == T_INT || p.kind == T_CHAR)))
               continue;
            return f;
         }
      from = base_class (from);
   }
   return nullptr;
}

/* an object of a library class used as a condition: its conversion operator to bool, to a
   number or to a pointer (QBasicAtomicPointer <T>::operator T * ()), nullptr = none */
CmmSimpleDecl * cpp_truth_operator (CmmClass * from)
{
   CmmSimpleDecl * found = nullptr;
   for (int guard = 0; from != nullptr && guard < 20 && found == nullptr; guard ++)
   {
      from = complete_class (from);
      if (from == nullptr || from->members == nullptr || ! is_cpp_class (from)) return nullptr;
      for (CmmItem * item = from->members->first; item != nullptr; item = item->next)
         if (CmmSimpleDecl * f = item->toSimpleDecl ())
         {
            CppType t;
            if (! cpp_conv_type (f, t) || cpp_symbol (f) == "" || t.ref) continue;
            if (t.kind == T_BOOL && t.ptr == 0) return f;
            if (found == nullptr && (t.ptr > 0 || t.kind == T_INT || t.kind == T_CHAR)) found = f;
         }
      from = base_class (from);
   }
   return found;
}

/* shoda parametru a argumentu: 0 = nelze, vic = lepsi */
int cpp_score (CppType & p, CppArg & a, bool convert)
{
   // an object of a library class for a parameter of another type: its conversion operator
   if (convert && a.kind == A_OBJ && a.cls != nullptr && cmm_lib_main != "" && ! (p.kind == T_CLASS && p.ptr == 0))
   {
      if (cpp_conv_operator (a.cls, p) != nullptr) return 3;
      // QFlags <E> (x) for a parameter of flags (flags are whole numbers here; the instance of
      // QFlags need not be complete)
      if (p.kind == T_INT && p.ptr == 0 && p.is_flags && a.cls->item_name.substr (0, 6) == "QFlags") return 8;
      // an object for a bool (QBool of QStringList::contains: operator const void * ()): its truth
      if (p.kind == T_BOOL && p.ptr == 0 && ! p.ref && cpp_truth_operator (a.cls) != nullptr) return 2;
      return 0;
   }
   if (p.kind == T_CLASS && p.ptr == 0)
   {
      if (a.kind == A_OBJ && a.cls != nullptr)
      {
         if (complete_class (a.cls) == complete_class (p.cls)) return 10;
         if (cpp_base_offset (a.cls, p.cls) >= 0) return 8;
      }
      if (a.kind == A_OTHER) return 1;
      if (convert && ! (p.ref && ! p.is_const) && cpp_conversion (p.cls, a) != nullptr) return 3;
      // QPersistentModelIndex::operator const QModelIndex & (), QIcon::operator QVariant ()
      if (convert && a.kind == A_OBJ && a.cls != nullptr && cpp_conv_operator (a.cls, p) != nullptr) return 3;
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
         // (double & takes only a double variable: QDataStream::operator>> (float &) / (double &))
         if (p.kind == T_REAL && a.kind == A_REAL)
            return a.base == "" || a.base == p.base ? 10 : p.is_const ? 6 : 0;
         // const double & takes a whole number: a temporary (QGradientStop (0, Qt::black) -
         // QPair (const T1 &, const T2 &) with T1 = qreal)
         if (p.kind == T_REAL && p.is_const && a.kind == A_INT && ! a.is_enum && cmm_lib_main != "") return 5;
         // const Fn & with a typedef of a pointer to a function (node_construct (n, t) of
         // QList <QtPluginInstanceFunction>): a pointer
         if (p.kind == T_OTHER && cmm_lib_main != "" && (a.kind == A_PTR || (p.is_const && a.kind == A_NULL))) return 4;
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
   // library header: an enum parameter takes only values of an enum, QFlags <E> also 0;
   // an enum value given for an int parameter is a promotion (worse than int for int)
   if (p.is_enum)
   {
      if (a.kind == A_INT && a.is_enum)
      {
         // a value of another enum is not accepted (QBrush (Qt::BrushStyle) / QBrush (Qt::GlobalColor))
         // (C: typedef enum ErrTyp ErrTyp; - "enum ErrTyp" of the typedef is a declaration of its
         // own, without values, with the name of the enum - ../asm/def.h)
         if (p.en != nullptr && a.en != nullptr && p.en != a.en && p.en->item_name != "" && p.en->item_name == a.en->item_name &&
             (p.en->enum_items == nullptr || p.en->enum_items->first == nullptr || a.en->enum_items == nullptr || a.en->enum_items->first == nullptr))
            return 10;
         if (p.en != nullptr && a.en != nullptr) return p.en == a.en ? 10 : 0;
         return 9;
      }
      return a.kind == A_OTHER ? 1 : 0;
   }
   if (p.is_flags)
   {
      if (a.kind == A_INT && a.is_enum) return 9;
      if (a.kind == A_INT && a.zero) return 5;
      // (--lib-headers: a variable of the type QFlags <E> is an int in the compiled source)
      if (a.kind == A_INT && cmm_lib_main != "") return 4;
      return a.kind == A_OTHER ? 1 : 0;
   }
   switch (p.kind)
   {
      case T_INT:
      case T_CHAR:
         if (a.kind == A_INT && a.is_enum) return 7;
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
         if (a.kind == A_REAL) return a.base == "" || a.base == p.base ? 10 : 9;   // qIsNull (double) / (float)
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
      // library header: no implicit conversion by an explicit constructor (explicit QLatin1String
      // (const char *): args.join (" ") is join (const QString &)) nor by a constructor template
      // (QStringView: its conditions are not evaluated)
      if (cmm_lib_dirs.size () > 0 && cmm_lib_file (f->src_file))
      {
         if (f->template_decl != nullptr) continue;
         if (f->type_spec != nullptr)
            if (CmmDeclSpec * spec = f->type_spec->toDeclSpec ())
               if (spec->a_explicit) continue;
      }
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
      // (--lib-headers: also a value of an enum for an int parameter - QVariant (Qt::Unchecked))
      // (also 0 for a constructor with a pointer: rowDelegates.value (row, 0) with a QPointer <T>)
      bool null_ptr = cmm_lib_main != "" && s >= 6 && a.kind == A_INT && a.zero && p.ptr > 0;
      if ((s >= 8 || (s == 7 && cmm_lib_main != "" && a.is_enum) || null_ptr) && s > best_score) { best = f; best_score = s; }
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
   if (ctors || cls->base_list == nullptr) return;
   if (found)
   {
      // the name hides the functions of the bases - unless the class has using Base::name;
      bool use = false;
      for (CmmItem * item = cls->members->first; item != nullptr && ! use; item = item->next)
         if (CmmUsing * u = item->toUsing ())
            if (! u->a_namespace && u->alias_type == nullptr && u->qual_name != nullptr)
               if (CmmCompoundName * cn = u->qual_name->toCompoundName ())
                  use = cn->right != nullptr && get_simple_name (cn->right) == name;
      if (! use) return;
   }
   for (CmmBaseItem * b = cls->base_list->first; b != nullptr; b = b->next)
      cpp_candidates (convClass (b->from_cls->item_decl), name, false, out);
}

void cpp_args (CmmItemSect * list, Sequence <CmmExpr *> & result)
{
   if (list != nullptr)
      for (CmmItem * item = list->first; item != nullptr; item = item->next)
         if (CmmExpr * e = item->toExpr ())
         {
            if (CmmExpr * moved = cpp_lib_move_arg (e)) e = moved;   // std::move (x) of a header: x
            result.add (e);
         }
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

/* name of a function for messages (operators of library headers have no item_name) */
static string cpp_decl_name (CmmSimpleDecl * f)
{
   string op = cpp_decl_op (f);
   return f->item_name != "" ? f->item_name : op != "" ? "operator " + op : string ("(function)");
}

static bool cpp_needs_special (CmmClass * cls, bool ctor, int depth)
{
   cls = complete_class (cls);
   if (cls == nullptr || cls->members == nullptr || depth > 20) return false;
   LibLayout * l = lib_class_layout (cls);
   if (l == nullptr) return false;
   if (ctor)
   {
      Sequence <CmmSimpleDecl *> cands;
      cpp_candidates (cls, "", true, cands);
      if (cands.size () > 0 || l->polymorphic) return true;
   }
   else if (cpp_dtor (cls) != nullptr) return true;
   for (int i = 0; i < l->bases.size (); i ++)
      if (cpp_needs_special (l->bases.get (i), ctor, depth + 1)) return true;
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * f = item->toSimpleDecl ())
         if (is_field (f) && ! is_ref_decl (f))
         {
            CmmExpr * lim = nullptr;
            CmmClass * fc = class_of_type (f->item_type);
            if (fc == nullptr) fc = class_of_array (f->item_type, lim);
            // (an array of more dimensions, Counted cells [2] [3]: its elements were not seen -
            //  the implicit destructor of the class was taken for one with nothing to do)
            long long acount = 0;
            if (fc == nullptr && ! is_pointer_type (f->item_type)) fc = cpp_array_class (f->item_type, acount);
            if (fc != nullptr && cpp_needs_special (fc, ctor, depth + 1)) return true;
            // a member with a value in the class (int n = -1; of a header whose values are read,
            // comp.cc lib_member_value): the implicit constructor stores it
            if (ctor && f->init != nullptr && simple_init (f) != nullptr) return true;
         }
   return false;
}

bool cpp_needs_default_ctor (CmmClass * cls) { return cpp_needs_special (cls, true, 0); }
bool cpp_needs_dtor (CmmClass * cls) { return cpp_needs_special (cls, false, 0); }

string cpp_special_symbol (CmmClass * cls, string code)
{
   string vt = cpp_lib_vtable_symbol (cls);   // _ZTV7QWidget, _ZTVN3Foo3BarE
   if (vt.length () <= 4) return "";
   string t = vt.substr (4);
   if (t.substr (0, 1) == "N") return "_ZN" + t.substr (1, t.length () - 2) + code;
   return "_ZN" + t + code;
}

bool cpp_flags_by_ref ()
{
   static int state = 0;   // 1 no, 2 yes
   if (cmm_lib_qflags == nullptr) return false;
   if (state == 0)
   {
      state = 1;
      CmmClass * cls = complete_class (cmm_lib_qflags);
      if (cls != nullptr && cls->members != nullptr)
         for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
            if (CmmSimpleDecl * d = item->toSimpleDecl ())
               if (is_ctor_decl (d))
               {
                  // QFlags (const QFlags & f)
                  Sequence <CmmSimpleDecl *> params;
                  cpp_params (d, params);
                  if (params.size () == 1 && params [0]->type_spec != nullptr)
                  {
                     bool ref = false;
                     for (CmmDeclarator * dc = params [0]->declarator; dc != nullptr; dc = dc->inner_declarator)
                        if (dc->toReferenceDeclarator () != nullptr) ref = true;
                     CmmType * ts = params [0]->type_spec;
                     if (CmmConstSpecifier * c = ts->toConstSpecifier ()) ts = c->type_spec;
                     CmmName * nm = ts != nullptr ? ts->toName () : nullptr;
                     if (ref && nm != nullptr && get_simple_name (nm) == "QFlags") state = 2;
                  }
               }
   }
   return state == 2;
}

bool cpp_flags_param (CmmSimpleDecl * p)
{
   if (p == nullptr || cmm_lib_main == "" || ! cpp_flags_by_ref ()) return false;
   CppType t = cpp_param_type (p);
   return t.is_flags && t.ptr == 0;
}

bool cpp_flags_result (CmmSimpleDecl * f)
{
   if (f == nullptr || cmm_lib_main == "" || ! cpp_flags_by_ref ()) return false;
   CmmClass * cls = member_class (f);
   if (cls == nullptr) cls = f->outer_class;
   if (! is_cpp_class (cls)) return false;
   CppType t = cpp_result_type (f);
   return t.is_flags && t.ptr == 0 && ! t.ref;
}

bool cpp_current_const = false;
/* object of the call being resolved: 1 const, 0 not const, -1 not known (no preference) */
static int cpp_object_const = -1;

bool cpp_const_method (CmmSimpleDecl * f)
{
   if (f == nullptr) return false;
   for (CmmDeclarator * d = f->declarator; d != nullptr; d = d->inner_declarator)
   {
      if (CmmFunctionDeclarator * fd = d->toFunctionDeclarator ()) if (fd->a_const) return true;
      if (CmmConstructorDeclarator * cd = d->toConstructorDeclarator ()) if (cd->a_const) return true;
   }
   return f->func_spec != nullptr && f->func_spec->a_const;
}

/* T f () && - a method for a temporary object */
static bool cpp_rvalue_method (CmmSimpleDecl * f)
{
   return f != nullptr && f->func_spec != nullptr && f->func_spec->a_rvalue_this;
}

/* const under the references and one pointer of the type of an object expression */
static int cpp_const_object (CmmExpr * obj, bool ptr)
{
   // const T x; (a variable or a parameter by value: the type of the name has no const)
   if (obj != nullptr && ! ptr && obj->kind == simpleName && cmm_lib_main != "")
      if (CmmSimpleDecl * d = convSimpleDecl (obj->item_decl))
         if (! d->is_function && d->type_spec != nullptr && d->type_spec->toConstSpecifier () != nullptr)
         {
            bool pointer = false;
            for (CmmDeclarator * dc = d->declarator; dc != nullptr; dc = dc->inner_declarator)
               if (dc->toPointerDeclarator () != nullptr) pointer = true;
            if (! pointer) return 1;
         }
   // a member of this in a const method (usedTabBars - used: operator - () const)
   if (obj != nullptr && ! ptr && obj->kind == simpleName && cmm_lib_main != "" && cpp_current_const &&
       obj->item_decl != nullptr && is_field (obj->item_decl))
      return 1;
   CmmType * t = obj != nullptr ? obj->item_type : nullptr;
   if (t == nullptr) return -1;
   for (int guard = 0; guard < 10 && t != nullptr; guard ++)
   {
      if (t->toConstSpecifier () != nullptr) return 1;
      if (CmmReferenceDeclarator * r = t->toReferenceDeclarator ()) t = r->type_from;
      else if (CmmPointerDeclarator * p = t->toPointerDeclarator ()) { if (! ptr) return 0; ptr = false; t = p->type_from; }
      else if (CmmDeclSpec * ds = t->toDeclSpec ()) t = ds->type_spec;
      else break;
   }
   return 0;
}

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
      // the same arguments: T f () and T f () const differ by the object (d_func (), begin ())
      bool better = score > best_score || (score == best_score && params.size () < best_params);
      // T f () const & and T f () && (QString::toUpper, toLatin1): the one for a temporary object may
      // take the contents of the object away, so it is the last choice - whether the object is a
      // temporary is not looked at. (It was chosen for every object that is not const: s.toUpper ()
      // left s empty.)
      bool rvalue = cpp_rvalue_method (f);
      bool best_rvalue = best != nullptr && cpp_rvalue_method (best);
      if (! better && score == best_score && params.size () == best_params && best != nullptr && rvalue != best_rvalue)
         better = best_rvalue;
      else if (! better && score == best_score && params.size () == best_params && cpp_object_const >= 0 && best != nullptr)
         better = cpp_const_method (f) == (cpp_object_const == 1) && cpp_const_method (best) != (cpp_object_const == 1);
      else if (better && rvalue && best != nullptr && ! best_rvalue && score == best_score)
         better = false;
      if (better)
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

bool cpp_flags_param (CmmSimpleDecl * p);

/* --lib-headers: function of the compiled source with a trivial object of a C++ class as a
   parameter by value (int area (QSize s)) - the object is passed as C++ passes it (registers),
   so the call is planned as a call of a function of C++ */
static bool cpp_source_value_function (CmmDecl * decl)
{
   CmmSimpleDecl * f = convSimpleDecl (decl);
   if (f == nullptr || cmm_lib_main == "" || cmm_lib_file (f->src_file)) return false;
   if (! f->is_function || f->template_decl != nullptr || member_class (f) != nullptr) return false;
   Sequence <CmmSimpleDecl *> params;
   cpp_params (f, params);
   for (int i = 0; i < params.size (); i ++)
   {
      CmmSimpleDecl * p = params [i];
      // (QFlags <E> of Qt 4 by value has a copy constructor: its address is passed)
      if (p != nullptr && ! is_ref_decl (p) && cpp_flags_param (p)) return true;
      if (p == nullptr || p->item_type == nullptr || is_ref_decl (p)) continue;
      if (p->item_type->toPointerDeclarator () != nullptr || p->item_type->toArrayDeclarator () != nullptr) continue;
      CmmClass * pc = class_of_type (p->item_type);
      if (pc != nullptr && is_cpp_class (pc) && ! cpp_nontrivial (complete_class (pc))) return true;
   }
   return false;
}

/* volani funkce C++: metoda (obj, is_ptr), staticka metoda nebo funkce;
   vraci vybranou deklaraci (nullptr = neni C++) */
/* less (a, b) with an object of a C++ class (a function object: qLess <T> in qSort): the class
   of the object, nullptr = an ordinary call */
CmmClass * cpp_called_object (CmmCallExpr * call)
{
   if (call == nullptr || call->left == nullptr || cpp_classes.size () == 0) return nullptr;
   CmmExpr * left = strip_parens (call->left);
   if (left == nullptr || left->toCompoundName () != nullptr) return nullptr;
   if (left->kind == specialName || left->toTemplateName () != nullptr) return nullptr;
   // a.m (x), p->m (x): a method - or a member m that is an object with operator ()
   // (p.m_matrix (1, 1) = x; was "Not an lvalue": the call was taken for one of a method)
   if (CmmAccessExpr * ac = left->toAccessExpr ())
   {
      CmmDecl * fd = ac->field_name != nullptr && ac->field_name->item_decl != nullptr ? ac->field_name->item_decl : ac->item_decl;
      CmmSimpleDecl * f = convSimpleDecl (fd);
      if (f == nullptr || f->is_function || is_func_decl (f) || ! is_field (f) || is_ref_decl (f) || is_pointer_type (f->item_type)) return nullptr;
      CmmClass * fc = class_of_type (f->item_type);
      return fc != nullptr && is_cpp_class (fc) ? complete_class (fc) : nullptr;
   }
   CmmSimpleDecl * v = convSimpleDecl (left->item_decl);
   if (left->toName () != nullptr && (v == nullptr || v->is_function || is_func_decl (v))) return nullptr;
   if (v != nullptr && v->item_type != nullptr && v->item_type->toPointerDeclarator () != nullptr) return nullptr;
   CppArg la = cpp_arg (left);
   if (la.kind != A_OBJ || ! is_cpp_class (la.cls)) return nullptr;
   return complete_class (la.cls);
}

/* o is a function of the name: an inline function of a header that is compiled has its symbol
   for its name (inline uint qHash (quint64 key) { } is _Z5qHashy) - a call resolved after that
   (qHash (reinterpret_cast <quintptr> (key)) in an instance of qHash <T> (const T *), made when
   the code is generated) found only the functions without a body */
static bool cpp_same_function_name (CmmSimpleDecl * o, string name)
{
   if (o->item_name == name) return true;
   if (cmm_lib_main == "" || name == "") return false;
   if (cm_source_name (o) == name) return true;
   string prefix = "_Z" + IntToStr ((int) name.length ()) + name;
   return o->item_name.length () > prefix.length () && o->item_name.substr (0, prefix.length ()) == prefix;
}

/* the name of a declaration as it is written (the called name can be bound to a renamed inline
   function: qHash (akey) to _Z5qHashRK11QModelIndex of qabstractitemmodel.h) */
static string cpp_plain_decl_name (CmmDecl * d)
{
   CmmSimpleDecl * sd = convSimpleDecl (d);
   return sd != nullptr ? cm_source_name (sd) : d->item_name;
}

/* friend functions declared in the class of d with the name of d, when d is one of them
   (before the symbol of d is asked for: a friend is a function of the enclosing namespace) */
static Dictionary <CmmDecl *, bool> cpp_friend_checked;

static void cpp_friends_of (CmmDecl * d, Sequence <CmmSimpleDecl *> & friends)
{
   CmmClass * mcls = d != nullptr ? member_class (d) : nullptr;
   if (mcls == nullptr || cmm_lib_main == "" || mcls->members == nullptr) return;
   if (cpp_friend_checked.contains (d) && ! cpp_friend_checked.get (d)) return;
   bool is_friend = false;
   for (CmmItem * item = mcls->members->first; item != nullptr; item = item->next)
      if (CmmFriend * fr = item->toFriend ())
         if (CmmSimpleDecl * ff = fr->inner_declaration != nullptr ? fr->inner_declaration->toSimpleDecl () : nullptr)
            if (ff->item_name == d->item_name)
            {
               friends.add (ff);
               if (ff == d) is_friend = true;
            }
   if (! is_friend) friends.clear ();
   cpp_friend_checked.store (d, is_friend);
   for (int k = 0; k < friends.size (); k ++) cmm_lib_friend.store (friends.get (k), true);
}

static CmmSimpleDecl * cpp_resolve_compute (CmmCallExpr * call)
{
   CmmExpr * left = call->left;
   Sequence <CmmExpr *> args;
   cpp_args (call->param_list, args);
   Sequence <CmmSimpleDecl *> cands;
   // the name is bound to a friend function declared in a class (friend void qt_syncBackingStore
   // (QWidget *); and two more overloads in qwidget.h): the friends of that name - functions of
   // the enclosing namespace, not methods. (The last declared one was called as a method.)
   Sequence <CmmSimpleDecl *> friends;
   if (left != nullptr && left->kind == simpleName) cpp_friends_of (left->item_decl, friends);
   if (CmmClass * oc = cpp_called_object (call))
   {
      cpp_op_candidates (oc, "()", cands);
      if (cands.size () == 0)
      {
         error ("No operator () of the class " + oc->item_name + " for the call of an object",
                recallFileName (call->src_file), call->src_line, call->src_col);
         return nullptr;
      }
      int saved = cpp_object_const;
      cpp_object_const = cpp_const_object (strip_parens (left), false);
      CmmSimpleDecl * sel = cpp_select (cands, args);
      cpp_object_const = saved;
      if (sel == nullptr)
         error ("No operator () of the class " + oc->item_name + " for these arguments",
                recallFileName (call->src_file), call->src_line, call->src_col);
      return sel;
   }
   if (CmmAccessExpr * access = left->toAccessExpr ())
   {
      cpp_fix_arrow (access);   // p->f () with an object p: its operator ->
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
      // p->operator== (x) - const_cast <const QFileInfo *> (this)->operator== (fileinfo) of the
      // operator that is not const: the operators of the class (the const one for a const object)
      // (the name is operator_eq already: OperatorLower::explicit_call of comp-lower.cc)
      string aop = access->field_name->kind == specialName ? cpp_special_op (access->field_name->toSpecialFuction ()) : string ("");
      if (aop == "" && fname.substr (0, 9) == "operator_")
      {
         static const char * names [] = { "eq", "==", "ne", "!=", "lt", "<", "gt", ">", "le", "<=", "ge", ">=", "assign", "=",
                                          "add", "+", "sub", "-", "mul", "*", "div", "/", "mod", "%", "add_assign", "+=",
                                          "sub_assign", "-=", "mul_assign", "*=", "div_assign", "/=", "mod_assign", "%=",
                                          "and_assign", "&=", "or_assign", "|=", "xor_assign", "^=", "shl_assign", "<<=",
                                          "shr_assign", ">>=", "and", "&", "or", "|", "xor", "^", "shl", "<<", "shr", ">>",
                                          "index", "[]", nullptr };
         string suffix = fname.substr (9);
         for (int k = 0; names [k] != nullptr && aop == ""; k += 2)
            if (suffix == names [k]) aop = names [k + 1];
      }
      // x.operator const QModelIndex & () - a conversion operator called by its name ((* it).first.
      // operator const QModelIndex & () of QAbstractItemViewPrivate::indexForIterator): the
      // conversion operators of the class and of its bases, the one of that type
      if (access->field_name->kind == specialName)
         if (CmmSpecialFuction * sf = access->field_name->toSpecialFuction ())
            if (sf->conv != nullptr && sf->conv->type_spec != nullptr)
            {
               CmmItem * ts = sf->conv->type_spec;
               for (int guard = 0; ts != nullptr && guard < 10; guard ++)
               {
                  if (CmmConstSpecifier * cs = ts->toConstSpecifier ()) ts = cs->type_spec;
                  else if (CmmDeclSpec * ds = ts->toDeclSpec ()) ts = ds->type_spec;
                  else break;
               }
               CmmExpr * te = ts != nullptr ? ts->toExpr () : nullptr;
               CmmClass * target = te != nullptr ? complete_class (convClass (te->item_decl)) : nullptr;
               Sequence <CmmSimpleDecl *> convs;
               Sequence <CmmClass *> todo;
               todo.add (complete_class (cls));
               for (int k = 0; k < todo.size () && k < 50; k ++)
               {
                  CmmClass * c = todo.get (k);
                  if (c == nullptr || c->members == nullptr) continue;
                  for (CmmItem * item = c->members->first; item != nullptr; item = item->next)
                     if (CmmSimpleDecl * m = item->toSimpleDecl ())
                        if (m->is_function && m->item_name.substr (0, 14) == "operator_conv_" && cpp_symbol (m) != "") convs.add (m);
                  if (c->base_list != nullptr)
                     for (CmmBaseItem * bi = c->base_list->first; bi != nullptr; bi = bi->next)
                        if (bi->from_cls != nullptr) todo.add (complete_class (convClass (bi->from_cls->item_decl)));
               }
               for (int k = 0; k < convs.size (); k ++)
               {
                  CmmType * rt = decl_result_type (convs.get (k));
                  CmmClass * rc = rt != nullptr && ! is_pointer_type (rt) ? complete_class (class_of_type (strip_ref (rt))) : nullptr;
                  if (convs.size () == 1 || (target != nullptr && rc == target)) cands.add (convs.get (k));
               }
               aop = "";
            }
      if (cands.size () == 0 && aop != "")
      {
         Sequence <CmmSimpleDecl *> ops;
         cpp_op_candidates (complete_class (cls), aop, ops);
         for (int k = 0; k < ops.size (); k ++)
            if (member_class (ops.get (k)) != nullptr && ! cmm_lib_friend.contains (ops.get (k))) cands.add (ops.get (k));   // (the methods)
      }
      if (cands.size () == 0) cpp_candidates (cls, fname, false, cands);
   }
   else if (CmmCompoundName * cn = left->toCompoundName ())
   {
      CmmClass * cls = complete_class (convClass (cn->left->item_decl));
      // Base::operator= (value) - (void) QBasicAtomicInt::operator= (value); of QAtomicInt::operator=
      // (int): the operators = of the class (all its operators have one name: operator== (int)
      // was called, the value was not stored - the count of the uses of the shared empty QBrush)
      string qop = cn->right != nullptr && cn->right->kind == specialName ? cpp_special_op (cn->right->toSpecialFuction ()) : string ("");
      if (is_cpp_class (cls) && qop != "")
      {
         Sequence <CmmSimpleDecl *> ops;
         cpp_op_candidates (cls, qop, ops);
         for (int k = 0; k < ops.size (); k ++)
            if (member_class (ops.get (k)) != nullptr && ! cmm_lib_friend.contains (ops.get (k))) cands.add (ops.get (k));
      }
      if (cands.size () > 0) { }
      else if (is_cpp_class (cls))
         cpp_candidates (cls, get_simple_name (cn->right), false, cands);
      else if (cpp_symbol (cn->right->item_decl) != "" || cpp_symbol (cn->item_decl) != "")
      {
         CmmDecl * d = cn->item_decl != nullptr ? cn->item_decl : cn->right->item_decl;
         // function in a namespace (Qt::...): all its overloads in the namespace
         // (std::getline (f, line) and std::getline (f, line, delim))
         CmmScope * sc = d != nullptr ? d->item_context : nullptr;
         if (sc != nullptr && convSimpleDecl (d) != nullptr && convSimpleDecl (d)->is_function)
         {
            Sequence <CmmSimpleDecl *> * same = scope_decls_named (sc, d->item_name, 0);
            for (int k = 0; k < same->size (); k ++)
            {
               CmmSimpleDecl * o = same->get (k);
               if (o->item_name == d->item_name && o->is_function && o->template_decl == nullptr)
                  cands.add (o);
            }
         }
         if (cands.size () == 0) cands.add (convSimpleDecl (d));
      }
      else
         return nullptr;
   }
   else if (left->kind == specialName)
   {
      // operator= (other) in a method of a library class compiled here: the operator of this
      string op = cpp_special_op (left->toSpecialFuction ());
      if (op == "" || cpp_current_class == nullptr || ! is_cpp_class (cpp_current_class)) return nullptr;
      cpp_op_candidates (complete_class (cpp_current_class), op, cands);
      if (cands.size () == 0) return nullptr;
   }
   else if (cpp_symbol (left->item_decl) != "" || cpp_source_value_function (left->item_decl) ||
            // f (...) in a method of a library class, the name bound to a definition of the main file:
            // the overloads of the class (the definition itself need not be the called one)
            (cpp_current_class != nullptr && is_cpp_class (cpp_current_class) &&
             convSimpleDecl (left->item_decl) != nullptr && convSimpleDecl (left->item_decl)->is_function &&
             is_cpp_class (member_class (left->item_decl))) ||
            (left->item_decl != nullptr && cmm_lib_dirs.size () > 0 && cmm_lib_file (left->item_decl->src_file) &&
             convSimpleDecl (left->item_decl) != nullptr && convSimpleDecl (left->item_decl)->is_function))
   {
      CmmClass * mcls = member_class (left->item_decl);
      if (friends.size () > 0)
      {
         // (the functions of that name declared in the scope around the class too: qHash (key)
         // with the name bound to friend uint qHash (const QString &) of a class - the overloads
         // for the numbers are functions of qhash.h; a friend declared there again is taken once)
         CmmScope * fsc = mcls != nullptr ? mcls->item_context : nullptr;
         for (int guard = 0; fsc != nullptr && fsc->toClass () != nullptr && guard < 20; guard ++) fsc = fsc->item_context;
         Dictionary <string, bool> fseen;
         string fname = cpp_plain_decl_name (left->item_decl);
         Sequence <CmmSimpleDecl *> * fsame = fsc != nullptr ? scope_decls_named (fsc, fname, 2) : nullptr;
         for (int k = 0; fsame != nullptr && k < fsame->size (); k ++)
            if (CmmSimpleDecl * o = fsame->get (k))
                  if (cpp_same_function_name (o, fname) && o->is_function && o->template_decl == nullptr &&
                      member_class (o) == nullptr)
                  {
                     string osym = cpp_symbol (o);
                     if (osym != "" && fseen.contains (osym)) continue;
                     if (osym != "") fseen.store (osym, true);
                     cands.add (o);
                  }
         for (int k = 0; k < friends.size (); k ++)
         {
            string fsym = cpp_symbol (friends.get (k));
            if (fsym != "" && fseen.contains (fsym)) continue;
            cands.add (friends.get (k));
         }
      }
      else
      if (mcls != nullptr && cpp_current_class != nullptr && cpp_root_class_common (cpp_current_class) != nullptr)
         cpp_candidates (cpp_root_class_common (cpp_current_class), get_simple_name (left), false, cands);   // f () v metode tridy odvozene od C++: vsechna pretizeni
      else if (mcls != nullptr && cpp_current_class != nullptr && is_cpp_class (cpp_current_class))
         cpp_candidates (complete_class (cpp_current_class), get_simple_name (left), false, cands);   // method of a library class compiled here
      else if (mcls == nullptr && cmm_lib_dirs.size () > 0 && cmm_lib_file (left->item_decl->src_file) &&
               left->item_decl->item_context != nullptr)
      {
         // function of a library header: all its overloads in the scope (qIsNull (double), qIsNull (float))
         CmmScope * sc = left->item_decl->item_context;
         string pname = cpp_plain_decl_name (left->item_decl);
         Sequence <CmmSimpleDecl *> * same = scope_decls_named (sc, pname, 2);
         for (int k = 0; k < same->size (); k ++)
         {
            CmmSimpleDecl * o = same->get (k);
            if (cpp_same_function_name (o, pname) && o->is_function && o->template_decl == nullptr)
               cands.add (o);
         }
         if (cands.size () == 0) return nullptr;   // only templates: instances are made by the parser
      }
      else if (mcls != nullptr && cmm_lib_main != "" && is_cpp_class (complete_class (mcls)) && cmm_lib_file (left->item_decl->src_file))
         // a method of a class of a header named in a constructor defined outside of the class and
         // read on demand (inline QColor::QColor (const QString & aname) { setNamedColor (aname); }):
         // all the overloads of its class
         cpp_candidates (complete_class (mcls), get_simple_name (left), false, cands);
      else
         cands.add (convSimpleDecl (left->item_decl));
   }
   else
      return nullptr;
   // the object: o.f (), p->f (), or this of the compiled method
   int saved_const = cpp_object_const;
   cpp_object_const = -1;
   if (CmmAccessExpr * oa = left->toAccessExpr ())
   {
      if (oa->left != nullptr && oa->left->kind == thisExpr) cpp_object_const = cpp_current_const ? 1 : 0;
      else cpp_object_const = cpp_const_object (oa->left, oa->kind == ptrFieldExpr);
   }
   else if (left->toCompoundName () == nullptr && cpp_current_class != nullptr)
      cpp_object_const = cpp_current_const ? 1 : 0;
   CmmSimpleDecl * selected = cpp_select (cands, args);
   cpp_object_const = saved_const;
   // --lib-headers: no overload of a function of the library takes these arguments - an error,
   // not a call of the first declaration
   // (swap (a, b) of two pointers or integers after using std::swap; in qSwap <T>: std::swap, a
   // function template of the C++ library - the generator exchanges the values, lib_scalar_swap)
   if (selected == nullptr && cmm_lib_main != "" && left->kind == simpleName && get_simple_name (left) == "swap" && args.size () == 2 &&
       args.get (0)->item_type != nullptr && args.get (1)->item_type != nullptr &&
       class_of_type (strip_ref (args.get (0)->item_type)) == nullptr && class_of_type (strip_ref (args.get (1)->item_type)) == nullptr)
      return nullptr;
   // a source of C: a function has one declaration and C converts more than C++ does (void * to
   // any pointer: read_fs (file, 0, n, (void *) p) for a uint8_t * of ToaruOS) - that function
   // (more declarations of one function - strlen of two headers: the first one)
   if (selected == nullptr && cands.size () >= 1 && cands.get (0) != nullptr && cmm_c_source ())
      selected = cands.get (0);
   if (selected == nullptr && cands.size () > 0 && cmm_lib_main != "" && cands.get (0) != nullptr)
      error ("No overload of " + cpp_decl_name (cands.get (0)) + " for these arguments (" + IntToStr (cands.size ()) + " candidates)",
             recallFileName (call->src_file), call->src_line, call->src_col);
   return selected;
}

/* The key function of a class (Itanium C++ ABI): the first virtual method declared in the class
   that is not pure and has no body in the class. The compiler that compiles its definition
   makes the virtual tables and the type information of the class. nullptr: the class has none
   (the tables are made wherever they are used). */
CmmSimpleDecl * cpp_lib_key_function (CmmClass * cls)
{
   cls = complete_class (cls);
   if (cls == nullptr || cls->members == nullptr) return nullptr;
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmSimpleDecl * f = item->toSimpleDecl ())
      {
         if (! (f->is_function || is_func_decl (f)) || is_ctor_decl (f) || f->template_decl != nullptr) continue;
         if (is_static_decl (f) || is_pure (f) || f->body != nullptr || cmm_lib_inline.contains (f)) continue;
         if (cpp_lib_special (f) != 0) continue;   // = 0, = default, = delete
         if (cpp_vindex (f) < 0) continue;
         // defined inline after the class, in the header (inline void QDashStroker::begin (void *)
         // of qstroker_p.h: the key function is processCurrentSubpath of qstroker.cpp)
         bool inline_later = false;
         string fsym = cpp_lib_symbol (f);
         for (int k = 0; k < cls->implementation_list.size () && ! inline_later; k ++)
            if (CmmSimpleDecl * d = convSimpleDecl (cls->implementation_list.get (k)))
               if (d != f && cmm_lib_inline.contains (d) && fsym != "" && cpp_lib_symbol (d) == fsym) inline_later = true;
         if (inline_later) continue;
         return f;
      }
   return nullptr;
}

Sequence <CmmSimpleDecl *> cpp_late_functions;   // kept header functions found needed while the code is generated

/* friend operators op declared in the class (and in its bases) */
static void cpp_friend_ops (CmmClass * cls, string op, Sequence <CmmSimpleDecl *> & out, int depth)
{
   cls = complete_class (cls);
   if (cls == nullptr || cls->members == nullptr || depth > 20) return;
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmFriend * fr = item->toFriend ())
         if (CmmSimpleDecl * ff = fr->inner_declaration != nullptr ? fr->inner_declaration->toSimpleDecl () : nullptr)
            if (ff->template_decl == nullptr && cpp_decl_op (ff) == op)
            {
               cmm_lib_friend.store (ff, true);   // a function of the enclosing namespace (its symbol)
               out.add (ff);
            }
   if (cls->base_list != nullptr)
      for (CmmBaseItem * b = cls->base_list->first; b != nullptr; b = b->next)
         if (b->from_cls != nullptr) cpp_friend_ops (convClass (b->from_cls->item_decl), op, out, depth + 1);
}

/* operator s objektem tridy C++: metoda leve strany (a.operator+= (b)) nebo funkce
   (operator+ (a, b)) - lepsi shoda argumentu; member = metoda */
static CmmSimpleDecl * cpp_resolve_op_compute (CmmBinaryExpr * b, bool & member, Sequence <CmmSimpleDecl *> * source = nullptr)
{
   member = false;
   string op = cpp_kind_op (b->kind);
   if (op == "" || (cpp_classes.size () == 0 && source == nullptr)) return nullptr;
   CppArg la = cpp_arg (b->left);
   CppArg ra = cpp_arg (b->right);
   bool lobj = la.kind == A_OBJ && is_cpp_class (la.cls);
   bool robj = ra.kind == A_OBJ && is_cpp_class (ra.cls);
   // --lib-headers: an object of a class of the source with a base class of the library on the
   // left (* this << QLatin1String ("ac") in class QIdnWhitelist : public QStringList): the
   // member operators of the base - the object of the base is at the start of the object
   if (! lobj && cmm_lib_main != "" && b->left != nullptr && b->left->item_type != nullptr &&
       ! is_pointer_type (b->left->item_type) && ! is_array_type (b->left->item_type))
      if (CmmClass * sc = class_of_type (b->left->item_type))
         if (! is_cpp_class (sc))
            if (CmmClass * root = cpp_root_class_common (sc))
            {
               Sequence <CmmSimpleDecl *> own;
               cpp_op_candidates (root, op, own);
               Sequence <CmmExpr *> oargs;
               oargs.add (b->right);
               int os = -1;
               CmmSimpleDecl * of = own.size () > 0 ? cpp_select_score (own, oargs, os) : nullptr;
               if (of != nullptr) { member = true; return of; }
            }
   if (! lobj && ! robj) return nullptr;

   CmmSimpleDecl * fm = nullptr;
   int sm = -1;
   if (lobj)
   {
      Sequence <CmmSimpleDecl *> cands;
      cpp_op_candidates (la.cls, op, cands);
      Sequence <CmmExpr *> args;
      args.add (b->right);
      // (T operator - (x) const and T operator - (x): by the object, as for the methods)
      int saved_const = cpp_object_const;
      CmmExpr * lo = strip_parens (b->left);
      if (lo != nullptr && lo->kind == thisExpr) cpp_object_const = cpp_current_const ? 1 : 0;
      else cpp_object_const = cmm_lib_main != "" ? cpp_const_object (b->left, false) : -1;
      fm = cpp_select_score (cands, args, sm);
      cpp_object_const = saved_const;
   }
   CmmSimpleDecl * fg = nullptr;
   int sg = -1;
   {
      Sequence <CmmSimpleDecl *> cands;
      for (int i = 0; i < cpp_operators.size (); i++)
         if (cpp_decl_op (cpp_operators [i]) == op)
            cands.add (cpp_operators [i]);
      if (source != nullptr)
         for (int i = 0; i < source->size (); i ++) cands.add (source->get (i));
      // operators declared as friends in the classes of the operands (Qt 5: friend bool
      // operator== (const QString & s1, const QString & s2) in QString): functions too
      if (cmm_lib_main != "")
      {
         if (lobj) cpp_friend_ops (la.cls, op, cands, 0);
         if (robj && ! (lobj && complete_class (la.cls) == complete_class (ra.cls))) cpp_friend_ops (ra.cls, op, cands, 0);
      }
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
   // a friend operator defined in its class (friend inline bool operator!= (const QString &,
   // const QString &) { ... } of Qt 5) has no symbol: compiled in this unit, after the functions
   // of the program (the generator: cpp_late_functions)
   // (not an instance of an operator template made for a body that need not be used: the
   // generator asks for it when it finds a call of its symbol)
   if (fg != nullptr && cmm_lib_kept.contains (fg) && fg->body != nullptr && ! cmm_lib_instance (fg) && ! cmm_lib_optional (fg))
   {
      cmm_lib_force (fg);
      cpp_late_functions.add (fg);
   }
   return fg;
}

/* An operator defined outside of classes in the compiled source (bool operator < (const Entry &,
   int)) for the expression e with an object of a class of C++: chosen by the rules of C++ among
   the operators of the class, the ones of the headers and the ones of the source - ops, the
   functions with the operator and the number of operands of e. nullptr: none of the source is
   the best one. (OperatorLower::lower writes the call; the operators of the source are not in
   cpp_operators, they have no symbol of a library.) */
CmmSimpleDecl * cpp_resolve_source_op (CmmExpr * e, Sequence <CmmSimpleDecl *> & ops)
{
   if (e == nullptr || ops.size () == 0) return nullptr;
   CmmSimpleDecl * f = nullptr;
   if (CmmBinaryExpr * b = e->toBinaryExpr ())
   {
      if (cpp_kind_op (b->kind) != "")
      {
         bool member = false;
         f = cpp_resolve_op_compute (b, member, & ops);
         if (member) return nullptr;
      }
      else
      {
         // a && b, a || b
         Sequence <CmmExpr *> args;
         args.add (b->left);
         args.add (b->right);
         f = cpp_select (ops, args);
      }
   }
   else if (CmmUnaryExpr * u = e->toUnaryExpr ())
   {
      if (CmmExpr * uc = cpp_unary_call (e))
         if (uc != e) return nullptr;   // an operator of the class or of a header
      Sequence <CmmExpr *> args;
      args.add (u->param);
      f = cpp_select (ops, args);
   }
   for (int i = 0; i < ops.size (); i ++) if (ops.get (i) == f) return f;
   return nullptr;
}

/* a [i] with an object of a C++ class: its operator [] (chosen by the argument and by const
   of the object) */
CmmSimpleDecl * cpp_resolve_index (CmmIndexExpr * ix)
{
   if (ix == nullptr || cpp_classes.size () == 0 || ix->left == nullptr || ix->param_list == nullptr) return nullptr;
   CppArg la = cpp_arg (ix->left);
   if (la.kind != A_OBJ || ! is_cpp_class (la.cls)) return nullptr;
   Sequence <CmmSimpleDecl *> cands;
   cpp_op_candidates (la.cls, "[]", cands);
   if (cands.size () == 0) return nullptr;
   Sequence <CmmExpr *> args;
   cpp_args (ix->param_list, args);
   int saved_const = cpp_object_const;
   CmmExpr * obj = strip_parens (ix->left);
   if (obj != nullptr && obj->kind == thisExpr) cpp_object_const = cpp_current_const ? 1 : 0;
   else cpp_object_const = cpp_const_object (ix->left, false);
   CmmSimpleDecl * f = cpp_select (cands, args);
   cpp_object_const = saved_const;
   return f;
}

/* ---- operators ->, unary *, ++, -- of objects of library classes (QPointer <T>, iterators) ---- */

/* obj.f (args) with the chosen method f: a call that the plan takes as written in the source */
CmmExpr * cpp_make_call (CmmExpr * obj, CmmSimpleDecl * f, CmmExpr * arg)
{
   CmmSimpleName * fn = new CmmSimpleName;
   fn->kind = simpleName;
   fn->id = f->item_name;
   fn->item_decl = f;
   CmmFieldExpr * acc = new CmmFieldExpr;
   acc->kind = fieldExpr;
   acc->left = obj;
   acc->field_name = fn;
   acc->item_decl = f;
   CmmCallExpr * call = new CmmCallExpr;
   call->kind = callExpr;
   call->left = acc;
   call->param_list = new CmmItemSect;
   if (arg != nullptr) call->param_list->add (arg);
   call->cpp_func = f;
   call->cpp_state = 2;
   call->item_type = decl_result_type (f);
   call->src_file = obj->src_file;
   call->src_line = obj->src_line;
   call->src_col = obj->src_col;
   acc->src_file = obj->src_file;
   acc->src_line = obj->src_line;
   acc->src_col = obj->src_col;
   return call;
}

/* member operator op with nparams parameters of the class of the object (const by the object) */
static CmmSimpleDecl * cpp_member_op (CmmExpr * obj, string op, int nparams)
{
   if (obj == nullptr || cpp_classes.size () == 0 || cmm_lib_main == "") return nullptr;
   CmmType * ot = obj->item_type;
   if (ot != nullptr && is_pointer_type (ot)) return nullptr;
   CppArg a = cpp_arg (obj);
   if (a.kind != A_OBJ || a.cls == nullptr || ! is_cpp_class (a.cls)) return nullptr;
   Sequence <CmmSimpleDecl *> cands;
   cpp_op_candidates (a.cls, op, cands);
   int is_const = cpp_const_object (obj, false);
   CmmSimpleDecl * found = nullptr;
   for (int i = 0; i < cands.size (); i ++)
   {
      Sequence <CmmSimpleDecl *> params;
      cpp_params (cands.get (i), params);
      if (params.size () != nparams) continue;
      bool cm = cpp_const_method (cands.get (i));
      if (is_const == 1 && ! cm) continue;        // a const object: only const methods
      if (found == nullptr || (is_const == 0 && ! cm)) found = cands.get (i);   // a variable: the non-const one
   }
   return found;
}

/* obj->member with an object that has an operator -> (QPointer <T>): the member is chosen later */
bool cpp_has_arrow_op (CmmExpr * obj)
{
   if (obj == nullptr || obj->item_type == nullptr || is_pointer_type (obj->item_type)) return false;
   if (cpp_member_op (obj, "->", 0) != nullptr) return true;
   // (an instance of a class template made by the parser, QPointer <QObject>: its members)
   CmmClass * cls = complete_class (class_of_type (obj->item_type));
   for (int guard = 0; cls != nullptr && guard < 20; guard ++)
   {
      if (cls->members != nullptr)
         for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
            if (CmmSimpleDecl * d = item->toSimpleDecl ())
               if ((d->is_function || is_func_decl (d)) && cpp_decl_op (d) == "->") return true;
      cls = complete_class (base_class (cls));
   }
   return false;
}

static Dictionary <CmmExpr *, CmmExpr *> cpp_unary_calls;

/* *obj, ++ obj, -- obj, obj ++, obj -- with an object of a library class: the call of its operator
   (made once for the expression), nullptr = another expression */
CmmExpr * cpp_unary_call (CmmExpr * e)
{
   if (e == nullptr || cmm_lib_main == "" || cpp_classes.size () == 0) return nullptr;
   CmmKind k = e->kind;
   if (k == minusExpr || k == plusExpr || k == bitNotExpr)
   {
      // - point: a member operator without parameters, or a function operator - (const T &)
      if (cpp_unary_calls.contains (e)) return cpp_unary_calls.get (e);
      CmmExpr * operand = e->toUnaryExpr ()->param;
      string uop = k == minusExpr ? "-" : k == plusExpr ? "+" : "~";
      CmmExpr * ucall = nullptr;
      CmmType * ot = operand != nullptr ? operand->item_type : nullptr;
      CppArg ua;
      if (operand != nullptr && ! (ot != nullptr && is_pointer_type (ot))) ua = cpp_arg (operand);
      if (ua.kind == A_OBJ && ua.cls != nullptr && is_cpp_class (ua.cls))
      {
         if (CmmSimpleDecl * mf = cpp_member_op (operand, uop, 0)) ucall = cpp_make_call (operand, mf, nullptr);
         else
         {
            Sequence <CmmSimpleDecl *> cands;
            for (int i = 0; i < cpp_operators.size (); i ++)
               if (cpp_decl_op (cpp_operators [i]) == uop)
               {
                  Sequence <CmmSimpleDecl *> params;
                  cpp_params (cpp_operators [i], params);
                  if (params.size () == 1) cands.add (cpp_operators [i]);
               }
            Sequence <CmmExpr *> args;
            args.add (operand);
            CmmSimpleDecl * gf = cands.size () > 0 ? cpp_select (cands, args) : nullptr;
            if (gf != nullptr)
            {
               // a call of the function: f (operand)
               CmmSimpleName * fn = new CmmSimpleName;
               fn->kind = simpleName;
               fn->id = gf->item_name;
               fn->item_decl = gf;
               CmmCallExpr * call = new CmmCallExpr;
               call->kind = callExpr;
               call->left = fn;
               call->param_list = new CmmItemSect;
               call->param_list->add (operand);
               call->cpp_func = gf;
               call->cpp_state = 2;
               call->item_type = decl_result_type (gf);
               call->src_file = e->src_file;
               call->src_line = e->src_line;
               call->src_col = e->src_col;
               ucall = call;
            }
         }
      }
      cpp_unary_calls.store (e, ucall);
      return ucall;
   }
   if (k != derefExpr && k != incExpr && k != decExpr && k != postIncExpr && k != postDecExpr) return nullptr;
   if (cpp_unary_calls.contains (e)) return cpp_unary_calls.get (e);
   bool post = k == postIncExpr || k == postDecExpr;
   CmmExpr * operand = post ? e->toPostfixExpr ()->left : e->toUnaryExpr ()->param;
   string op = k == derefExpr ? "*" : (k == incExpr || k == postIncExpr) ? "++" : "--";
   CmmSimpleDecl * f = cpp_member_op (operand, op, post ? 1 : 0);
   CmmExpr * call = nullptr;
   if (f != nullptr)
   {
      CmmExpr * arg = nullptr;
      if (post)
      {
         CmmIntValue * zero = new CmmIntValue;
         zero->kind = intValue;
         zero->value = "0";
         zero->src_file = e->src_file;
         zero->src_line = e->src_line;
         arg = zero;
      }
      call = cpp_make_call (operand, f, arg);
   }
   cpp_unary_calls.store (e, call);
   return call;
}

/* obj->member with an object (QPointer <T> p; p->f ()): (obj.operator-> ())->member */
void cpp_fix_arrow (CmmAccessExpr * access)
{
   if (access == nullptr || access->kind != ptrFieldExpr || access->left == nullptr || cmm_lib_main == "") return;
   CmmSimpleDecl * f = cpp_member_op (access->left, "->", 0);
   if (f == nullptr) return;
   access->left = cpp_make_call (access->left, f, nullptr);
   // the member, when the parser did not know the class
   if (access->field_name != nullptr && access->field_name->item_decl == nullptr && access->item_decl == nullptr)
   {
      CppType rt = cpp_result_type (f);
      CmmClass * cls = rt.kind == T_CLASS ? complete_class (rt.cls) : nullptr;
      string name = get_simple_name (access->field_name);
      for (int guard = 0; cls != nullptr && cls->members != nullptr && guard < 20; guard ++)
      {
         CmmDecl * found = nullptr;
         for (CmmItem * item = cls->members->first; item != nullptr && found == nullptr; item = item->next)
            if (CmmSimpleDecl * d = item->toSimpleDecl ())
               // (also a method of a class of the source: QPointer <QETWidget> widget;
               // widget->raiseOnClick () - the methods of library classes are chosen by cpp_resolve)
               if (d->item_name == name && (! d->is_function || ! is_cpp_class (cls))) found = d;
         if (found != nullptr)
         {
            access->field_name->item_decl = found;
            access->item_decl = found;
            if (access->item_type == nullptr) access->item_type = found->item_type;
            break;
         }
         cls = complete_class (base_class (cls));
      }
   }
}

/* vyber funkce C++ pro volani / operator: spocita se jednou a ulozi do uzlu (cpp_state,
   cpp_func, cpp_member) - prvni faze (comp.cc - resolve_cpp) ve spravnem kontextu tridy
   (cpp_current_class), generatory vysledek jen ctou */
CmmSimpleDecl * cpp_resolve_common (CmmCallExpr * call)
{
   if (call->cpp_state == 0)
   {
      CmmSimpleDecl * f = cpp_resolve_compute (call);
      // f () with an implicit this asked outside of the code generation of the method (checks
      // before it): the class and const of the method are not known yet - not remembered
      if (cpp_current_class == nullptr && call->left != nullptr && call->left->toAccessExpr () == nullptr &&
          call->left->toCompoundName () == nullptr &&
          (member_class (call->left->item_decl) != nullptr || call->left->kind == specialName))
         return f;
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


/* funkce nebo metoda C-- vracejici objekt netrivialni tridy C++ hodnotou (QString f ()) */
CmmSimpleDecl * cpp_user_result_func (CmmCallExpr * call)
{
   CmmExpr * left = call->left;
   CmmDecl * decl = left->item_decl;
   if (CmmAccessExpr * access = left->toAccessExpr ())
   {
      decl = access->field_name->item_decl;
      if (decl == nullptr) decl = access->item_decl;
   }
   else if (CmmCompoundName * cn = left->toCompoundName ())
      if (decl == nullptr) decl = cn->right->item_decl;
   CmmSimpleDecl * f = convSimpleDecl (decl);
   if (f == nullptr || ! f->is_function || cpp_symbol (f) != "" || is_ctor_decl (f)) return nullptr;
   CppType rt = cpp_result_type (f);
   return cpp_sret (rt) ? f : nullptr;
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

/* the nearest base of a class of the source that is a class of C++, over any number of classes
   of the source (class TplPrinter : public ToLowered, class ToLowered : public ToCpp in dump.cc;
   --lib-headers only - the other generators know one level) */
CmmClass * cpp_root_class_common (CmmClass * cls)
{
   cls = complete_class (cls);
   if (cls == nullptr || is_cpp_class (cls)) return nullptr;
   if (cmm_lib_main == "") return cpp_base_class_common (cls);
   int depth = 0;
   for (CmmClass * b = complete_class (base_class (cls)); b != nullptr && depth < 50; b = complete_class (base_class (b)), depth ++)
      if (is_cpp_class (b)) return b;
   return nullptr;
}

/* trida C++ pro hledani metod: trida sama nebo baze C++ tridy C-- */
CmmClass * cpp_lookup_class (CmmClass * cls)
{
   if (is_cpp_class (cls)) return cls;
   return cpp_root_class_common (cls);
}

string cpp_class_attr (CmmClass * cls, string name)
{
   for (CmmClass * c = complete_class (cls); c != nullptr; c = complete_class (base_class (c)))
   {
      if ((name == "vtable" || name == "vtable_bytes") && lib_class_layout (c) != nullptr)
      {
         // library header: group of the virtual tables of the class (cpp-lib.cc)
         long bytes = cpp_lib_vtable_bytes (c);
         string symbol = cpp_lib_vtable_symbol (c);
         if (bytes < 0 || symbol == "") return "";
         return name == "vtable" ? symbol : IntToStr ((int) bytes);
      }
      if (name == "dtor_vindex" && lib_class_layout (c) != nullptr)
      {
         // library header: slot of the destructor D1 in the computed virtual table
         long inx = cpp_lib_dtor_vindex (c);
         return inx >= 0 ? IntToStr ((int) inx) : string ("");
      }
      string v = attr_value (c->attr, name);
      if (v != "") return v;
      if (! is_cpp_class (c)) continue;
   }
   return "";
}

/* metoda baze C++ s vindex, kterou metoda m tridy C-- prepisuje */
/* sekundarni polymorfni baze tridy C++ z atributu vptr (B, posun podobjektu, posun adresniho
   bodu ve skupine tabulek): QWidget - vptr (QPaintDevice, 16, 448); trida C-- odvozena od base
   presmeruje i tyto vptr do sve kopie skupiny (prepsane metody bazi B, napr. metric) */
void cpp_secondary_vptrs (CmmClass * base, Sequence <CmmClass *> & classes, Sequence <int> & offsets,
                          Sequence <int> & points)
{
   base = complete_class (base);
   if (base == nullptr) return;
   if (lib_class_layout (base) != nullptr)
   {
      cpp_lib_secondary_vptrs (base, classes, offsets, points);   // library header: computed
      return;
   }
   for (CmmAttrGroup * g = base->attr != nullptr ? base->attr->first : nullptr; g != nullptr; g = g->next)
      for (CmmAttr * a = g->first; a != nullptr; a = a->next)
         if (CmmCallExpr * c = a->attr_expr != nullptr ? a->attr_expr->toCallExpr () : nullptr)
            if (get_simple_name (c->left) == "vptr" && c->param_list != nullptr)
            {
               Sequence <string> vals;
               for (CmmItem * p = c->param_list->first; p != nullptr; p = p->next)
                  if (CmmExpr * e = p->toExpr ()) vals.add (attr_text (e));
               if (vals.size () != 3) continue;
               CmmClass * bc = nullptr;
               for (int i = 0; i < cpp_classes.size () && bc == nullptr; i++)
                  if (cpp_classes [i]->item_name == vals [0]) bc = complete_class (cpp_classes [i]);
               long off = 0, ap = 0;
               bool ok1 = false, ok2 = false;
               StrToLong (vals [1], off, ok1);
               StrToLong (vals [2], ap, ok2);
               if (bc == nullptr || ! ok1 || ! ok2) continue;
               classes.add (bc);
               offsets.add ((int) off);
               points.add ((int) ap);
            }
}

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



/* functions of a declaration of a library header that are compiled in this unit (cpp-lib.h) */
static void cpp_needed_functions (CmmItem * item, Sequence <CmmSimpleDecl *> & out, int depth)
{
   if (item == nullptr || depth > 20) return;
   if (CmmSimpleDecl * f = item->toSimpleDecl ())
   {
      if (f->body != nullptr && f->template_decl == nullptr && cmm_lib_needed (f)) out.add (f);
      return;
   }
   CmmItemSect * members = nullptr;
   if (CmmNamespace * ns = item->toNamespace ()) members = ns->members;
   else if (CmmExtern * ext = item->toExtern ())
   {
      members = ext->members;
      cpp_needed_functions (ext->inner_declaration, out, depth + 1);
   }
   for (CmmItem * m = members != nullptr ? members->first : nullptr; m != nullptr; m = m->next)
      cpp_needed_functions (m, out, depth + 1);
}

void cpp_collect_list (CmmItemSect * list);

/* tridy, vycty a operatory z bloku extern "C++" (hlavicka z pluginu gcc) pro generatory
   instrukci; blok se z programu odebere (deklarace trid C++ se neprekladaji) */
static Sequence <CmmSimpleDecl *> cpp_needed;   // header functions compiled in this unit
static int cpp_collect_depth = 0;

void cpp_collect_common (CmmItemSect * list)
{
   cpp_collect_depth ++;
   cpp_collect_list (list);
   cpp_collect_depth --;
   if (cpp_collect_depth > 0) return;
   // after the whole program was walked: the kept functions go to the end of the program
   for (int k = 0; k < cpp_needed.size (); k ++)
   {
      if (cpp_needed.get (k)->up != nullptr) cpp_needed.get (k)->remove ();
      list->add (cpp_needed.get (k));
   }
   cpp_needed.clear ();
}

/* the items first .. (the item before after) leave the list: only the links around them are
   changed. Their own links stay as they were (nobody reads them: an item that goes to another
   list is cleared, cpp_collect_list). A copy of cmm --dcl (a process made by fork) took every
   declaration of the shared headers out one by one and wrote into each of them: a page of
   memory copied for nearly every item, 80 of the 110 ms of this walk in a copy of qedit. */
static void cpp_unlink_run (CmmItemSect * list, CmmItem * first, CmmItem * after)
{
   CmmItem * before = first->prev;
   if (before == nullptr) list->first = after; else before->next = after;
   if (after == nullptr) list->last = before; else after->prev = before;
}

void cpp_collect_list (CmmItemSect * list)
{
   CmmItem * item = list->first;
   CmmItem * run = nullptr;            // the first of the declarations of headers read one after another
   Sequence <CmmItem *> kept_items;    // items of such a run that go back to the program (cpp_needed)
   while (item != nullptr)
   {
      CmmItem * next = item->next;
      // (-fone-class, B5: a class of the compiled source is a class of C++ too; it stays in the program)
      if (cmm_sw.one_class && cmm_lib_main != "" && item->toClass () != nullptr && ! cmm_lib_file (item->src_file))
         cpp_collect_lib_item (item);
      if (cmm_lib_dirs.size () > 0 && cmm_lib_file (item->src_file))
      {
         // declaration of a library header: like a member of an extern "C++" block
         cpp_collect_lib_item (item);
         // (--lib-headers: a static inline function or an instance of a function template of
         // a header that the main file uses stays in the program - it is compiled here)
         int n = cpp_needed.size ();
         cpp_needed_functions (item, cpp_needed, 0);
         if (cpp_needed.size () > n && item->toSimpleDecl () != nullptr) kept_items.add (item);
         if (run == nullptr) run = item;   // (taken out with the items after it: cpp_unlink_run)
      }
      else
      {
         if (run != nullptr) cpp_unlink_run (list, run, item);
         run = nullptr;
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
               cpp_collect_list (ns->members);
         }
      }
      item = next;
   }
   if (run != nullptr) cpp_unlink_run (list, run, nullptr);
   for (int i = 0; i < kept_items.size (); i ++)   // (cpp_collect_common adds them to the program again)
   {
      kept_items.get (i)->prev = nullptr;
      kept_items.get (i)->next = nullptr;
      kept_items.get (i)->up = nullptr;
   }
}

/* prvni faze (comp.cc - resolve_cpp): tridy C++ bez odebrani bloku extern "C++"
   (generatory ho odeberou pozdeji - cpp_collect_common; pridani je opakovatelne) */
void cpp_scan_common (CmmItemSect * list)
{
   for (CmmItem * item = list->first; item != nullptr; item = item->next)
      if (cmm_lib_dirs.size () > 0 && cmm_lib_file (item->src_file))
         cpp_collect_lib_item (item);
      else if (cmm_sw.one_class && cmm_lib_main != "" && item->toClass () != nullptr)
         cpp_collect_lib_item (item);
      else if (CmmExtern * ext = item->toExtern ())
      {
         if ((ext->language == "C++" || ext->language == "\"C++\"") && ext->members != nullptr)
            cpp_collect_items_common (ext->members);
      }
      else if (CmmNamespace * ns = item->toNamespace ())
      {
         if (ns->members != nullptr) cpp_scan_common (ns->members);
      }
}

/* one declaration of a library header (class, enum, namespace, extern "C" block, operator) */
static Dictionary <CmmItem *, bool> cpp_lib_collected;

/* before the parsing of the program: forget the classes, enums and operators collected by
   an auxiliary parsing of the same text (range for, exceptions - cmm-front.cc). Their trees are
   not compiled: a method of a library class defined in the source was taken from such a tree
   (code_lib_methods), and the variables of the source it uses were unknown. */
void cpp_collect_reset ()
{
   cpp_classes.clear ();
   cpp_enums.clear ();
   cpp_operators.clear ();
   cpp_lib_collected.clear ();
}

void cpp_collect_lib_item (CmmItem * item)
{
   if (item == nullptr) return;
   // (an instance of a template in the list has nothing to collect: 20 000 of the 35 000
   //  declarations of the headers of qedit - written down as collected they were 20 000 new
   //  keys, and 10 000 page faults, in every copy of cmm --dcl)
   if (item->toTemplateInstance () != nullptr) return;
   if (cpp_lib_collected.contains (item)) return;
   if (CmmNamespace * ns = item->toNamespace ())
   {
      // (a namespace is collected again when it is reopened; its members only once)
      if (ns->members != nullptr)
         for (CmmItem * m = ns->members->first; m != nullptr; m = m->next) cpp_collect_lib_item (m);
      return;
   }
   cpp_lib_collected.store (item, true);
   if (CmmExtern * ext = item->toExtern ())
   {
      if (ext->members != nullptr)
         for (CmmItem * m = ext->members->first; m != nullptr; m = m->next) cpp_collect_lib_item (m);
      cpp_collect_lib_item (ext->inner_declaration);
      return;
   }
   if (CmmClass * cls = item->toClass ())
   {
      if (cls->members == nullptr || cls->template_decl != nullptr) return;
      if (is_cpp_class (cls)) cpp_classes.add (cls);
      for (CmmItem * m = cls->members->first; m != nullptr; m = m->next)
      {
         if (CmmEnum * en = m->toEnum ()) cpp_enums.store (en, true);
         else if (m->toClass () != nullptr) cpp_collect_lib_item (m);   // nested class
      }
      return;
   }
   if (CmmEnum * en = item->toEnum ()) { cpp_enums.store (en, true); return; }
   // typedef struct { int quot; int rem; } div_t; (headers of C): the class of the typedef
   // (it was not among the classes: return of a div_t by value had no place for the result)
   if (CmmTypedef * td = item->toTypedef ())
   {
      if (td->type_spec != nullptr && td->type_spec->toClass () != nullptr) cpp_collect_lib_item (td->type_spec->toClass ());
      return;
   }
   if (CmmSimpleDecl * f = item->toSimpleDecl ())
      if (f->is_function && f->template_decl == nullptr && cpp_decl_op (f) != "" && cpp_symbol (f) != "")
         cpp_operators.add (f);
}

/* a class made from the symbols of the linked libraries (comp-foreign.cc, cmm.bin --basic) */
void cpp_foreign_class (CmmClass * cls)
{
   if (cls != nullptr && ! cpp_classes.contains (cls)) cpp_classes.add (cls);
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

   Plan volani (generatory instrukci) - stejna rozhodnuti jako vystup C v c2c-cpp.cc
   (cpp_call, cpp_emit, cpp_arg_value, cpp_addr, cpp_operator, cpp_assign)

   ====================================================================== */

/* exact size of an object (a copy must not write behind it: QColor::ct.argb has 10 bytes) */
long cpp_class_exact (CmmClass * cls)
{
   string v = cpp_size (cls);
   long n = 0;
   bool ok = false;
   StrToLong (v, n, ok);
   return n;
}

long cpp_class_bytes (CmmClass * cls)
{
   // (a struct of the source as the result of a method of a class of a header: cpp_set_result)
   if (cls != nullptr && cmm_lib_main != "" && ! is_cpp_class (cls) && ! cmm_lib_file (cls->src_file))
      return (c_type_size (cls) + 7) / 8 * 8;
   string v = cpp_size (cls);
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
static void cpp_set_result (CppNode * n, CmmSimpleDecl * f)
{
   CppType rt = cpp_result_type (f);
   n->rtype = rt;
   if (rt.is_flags && rt.ptr == 0 && ! rt.ref && cpp_flags_by_ref ()) n->res = CR_FLAGS;
   else if (rt.kind == T_VOID && rt.ptr == 0 && ! rt.ref) n->res = CR_VOID;
   else if (rt.ref) { n->res = CR_REF; n->cls = rt.cls; }
   else if (cpp_is_object (rt)) { n->res = cpp_func_sret (f) ? CR_SRET : CR_TRIVIAL; n->cls = complete_class (rt.cls); }
   // a struct of the source returned by value by a method of a class of a header compiled in
   // this unit (Sequence <PasmCfiGroup>::last ()): the function is code of cmm - a hidden pointer
   // for a result of any size (AsmModule::returns_object)
   else if (cmm_lib_main != "" && rt.kind == T_CLASS && rt.ptr == 0 && rt.cls != nullptr && ! is_cpp_class (rt.cls) &&
            ! cmm_lib_file (rt.cls->src_file))
   // (also a class with a destructor - QRenderRule of QStyleSheetStyle::renderRule: the place of
   // the result was not passed and the arguments were one register too early)
   { n->res = CR_SRET; n->cls = complete_class (rt.cls); }
   else if (rt.kind == T_REAL && rt.ptr == 0) n->res = CR_REAL;
   else n->res = CR_INT;
}

/* the result of f goes to a place whose address is the first, hidden argument (this is the
   second one, in rsi): an object returned in memory, QFlags <E> of Qt 4 here */
bool cpp_result_hidden (CmmSimpleDecl * f)
{
   if (f == nullptr) return false;
   CppNode n;
   cpp_set_result (& n, f);
   return n.res == CR_SRET || n.res == CR_FLAGS;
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
      // T () as a default value (Qt::WindowFlags f = Qt::WindowFlags ()): default constructor or zero
      if (simple != nullptr && simple->inner_expr != nullptr)
         if (CmmCallExpr * dc = simple->inner_expr->toCallExpr ())
            if (dc->left != nullptr && dc->left->type_flag && (dc->param_list == nullptr || dc->param_list->first == nullptr))
               simple = nullptr;
      // (a class that is copied as bytes but has constructors: const QRect & rect = QRect () of
      // QImage::copy - QRect () is 0, 0, -1, -1, not memory filled with zeros)
      bool has_ctor = false;
      if (simple == nullptr && cpp_is_object (p) && ! cpp_nontrivial (p.cls) && cmm_lib_main != "")
      {
         Sequence <CmmSimpleDecl *> cl;
         constructors (complete_class (p.cls), cl);
         for (int k = 0; k < cl.size (); k ++)
         {
            Sequence <CmmSimpleDecl *> cp;
            cpp_params (cl [k], cp);
            bool all_default = true;
            for (int q = 0; q < cp.size (); q ++) if (cp [q]->init == nullptr) all_default = false;
            if (all_default) has_ctor = true;   // a constructor that takes no argument
         }
      }
      if (simple != nullptr)
         n->args.add (cpp_plan_arg (p, simple->inner_expr));
      else if (cpp_is_object (p) && (cpp_nontrivial (p.cls) || has_ctor))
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
   if (n->symbol == "" && cpp_source_value_function (f)) n->symbol = f->item_name;   // the label of the function
   cpp_set_result (n, f);
   CmmClass * cls = member_class (f);
   if (cmm_lib_friend.contains (f)) cls = nullptr;   // a friend declared in the class: no object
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

/* symbols of implicit default constructors (C1, C2; the class declares no constructor) => the
   class: the generator makes the constructor itself (lib_implicit_ctor) */
Dictionary <string, CmmClass *> cpp_lib_implicit_ctor;

/* docasny objekt tridy cls konstruktorem s argumenty */
CppNode * cpp_plan_ctor (CmmClass * cls, Sequence <CmmExpr *> & args)
{
   Sequence <CmmSimpleDecl *> cands;
   cpp_candidates (cls, "", true, cands);
   if ((cands.size () == 0 || (cmm_lib_main != "" && cpp_lib_defaulted_ctor (cls))) && args.size () == 0)
   {
      // class without constructors (struct, union), or with T () = default; next to the others
      // (vector <T> of libstdc++): the object is not initialized;
      // members or bases with constructors: the implicit constructor (made by the C++ compiler)
      CppNode * none = new CppNode;
      none->kind = CN_CTOR;
      none->symbol = cpp_needs_default_ctor (cls) ? cpp_special_symbol (cls, "C1Ev") : string ("");
      none->cls = complete_class (cls);
      if (none->symbol != "" && ! cpp_lib_implicit_ctor.contains (none->symbol))
      {
         cpp_lib_implicit_ctor.store (none->symbol, none->cls);
         cpp_lib_implicit_ctor.store (cpp_special_symbol (cls, "C2Ev"), none->cls);
      }
      return none;
   }
   CmmSimpleDecl * f = cpp_select (cands, args);
   if (f == nullptr && args.size () == 1 && cmm_lib_main != "")
   {
      // T (other) of a class without a declared copy constructor: the implicit one (a copy of
      // the bytes, or the constructor made by the C++ compiler)
      CppArg a = cpp_arg (args.get (0));
      if (a.kind == A_OBJ && a.cls != nullptr && cpp_base_offset (a.cls, complete_class (cls)) >= 0)
      {
         CppNode * n = new CppNode;
         n->kind = CN_CTOR;
         n->cls = complete_class (cls);
         n->symbol = cpp_nontrivial (n->cls) ? cpp_copy_symbol (n->cls, false) : string ("");
         CppType p;
         p.kind = T_CLASS; p.cls = n->cls; p.ref = true; p.is_const = true;
         n->args.add (cpp_plan_arg (p, args.get (0)));
         return n;
      }
   }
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

/* T (x), T v = x; with an object x of another class that has operator T () (QPointF (path.elementAt (0)),
   QPointF cp = path->elementAt (i); with QPainterPath::Element of qtransform.cpp and
   qpainterpath.cpp): the call of the conversion operator of x, nullptr = another value */
CppNode * cpp_plan_conv_object (CmmClass * tcls, CmmExpr * value)
{
   tcls = complete_class (tcls);
   if (cmm_lib_main == "" || tcls == nullptr || value == nullptr || ! is_cpp_class (tcls)) return nullptr;
   CppArg a = cpp_arg (value);
   if (a.kind != A_OBJ || a.cls == nullptr || complete_class (a.cls) == tcls || cpp_base_offset (a.cls, tcls) >= 0)
      return nullptr;
   CppType p;
   p.kind = T_CLASS; p.cls = tcls;
   CmmSimpleDecl * cop = cpp_conv_operator (a.cls, p);
   if (cop == nullptr) return nullptr;
   CppType rt = cpp_result_type (cop);
   if (rt.kind != T_CLASS || rt.ptr != 0 || rt.ref || complete_class (rt.cls) != tcls) return nullptr;
   Sequence <CmmExpr *> none;
   return cpp_plan_emit (cop, value, false, none, false);
}

CppNode * cpp_plan_call (CmmCallExpr * call, bool addr)
{
   Sequence <CmmExpr *> args;
   cpp_args (call->param_list, args);
   CmmClass * tcls = cpp_ctor_class (call->left);
   if (tcls != nullptr && args.size () == 1)
      if (CppNode * cv = cpp_plan_conv_object (tcls, args.get (0)))
         return cv;
   if (tcls != nullptr)
      return cpp_plan_ctor (tcls, args);   // T (...) - docasny objekt
   CmmSimpleDecl * f = cpp_resolve_common (call);
   if (f == nullptr) return nullptr;
   if (cpp_called_object (call) != nullptr)
      return cpp_plan_emit (f, strip_parens (call->left), false, args, false);   // obj (args): operator ()
   CmmAccessExpr * access = call->left->toAccessExpr ();
   CmmClass * cls = member_class (f);
   if (cls != nullptr && ! cpp_static_method (f) && access == nullptr)
   {
      // (also a method of a C++ class of a library header compiled from the main file)
      if (cpp_current_class != nullptr &&
          (cpp_root_class_common (cpp_current_class) != nullptr || is_cpp_class (cpp_current_class)))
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

CppNode * cpp_plan_index (CmmIndexExpr * ix)
{
   CmmSimpleDecl * f = cpp_resolve_index (ix);
   if (f == nullptr) return nullptr;
   Sequence <CmmExpr *> args;
   cpp_args (ix->param_list, args);
   return cpp_plan_emit (f, ix->left, false, args, false);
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
   if (CmmIndexExpr * ix = e->toIndexExpr ())
      if (CppNode * n = cpp_plan_index (ix))
         return n;
   if (CmmExpr * uc = cpp_unary_call (e))
      if (CppNode * n = cpp_plan_call (uc->toCallExpr (), true))
         return n;
   if (CmmDerefExpr * d = e->toDerefExpr ())
   {
      CppType pt;
      pt.ptr = 1;
      return cpp_node_value (d->param, pt);   // *p - hodnota ukazatele
   }
   return cpp_node_addr (e, 0);   // lvalue (i reference - generator vezme adresu z reference)
}

/* argument pro parametr p (cpp_arg_value v c2c-cpp.cc) */
CppNode * cpp_plan_arg (CppType & p, CmmExpr * e)
{
   CppArg a = cpp_arg (e);
   if (p.is_flags && p.ptr == 0 && cpp_flags_by_ref ())
   {
      // QFlags <E> & (not const) with a variable: its address - the function changes the flags
      // (adjustFlags (data.window_flags, q) of qwidget.cpp changed a temporary)
      if (p.ref && ! p.is_const && a.lvalue && a.kind != A_OBJ && cmm_lib_main != "")
         return cpp_node_addr (e, 0);
      // QFlags <E> of Qt 4 (also const QFlags <E> &): the address of a temporary with the int
      CppType v = p;
      v.ref = false;
      // (an object for the flags - QFlag (n): its operator int ())
      if (a.kind == A_OBJ && a.cls != nullptr && cmm_lib_main != "")
      {
         CppType ip;
         ip.kind = T_INT; ip.base = "int";
         CmmSimpleDecl * cop = cpp_conv_operator (a.cls, ip);
         if (cop == nullptr) error ("Object of the class " + a.cls->item_name + " given for flags: the class has no operator int ()");
         Sequence <CmmExpr *> none;
         CppNode * cn = cpp_plan_emit (cop, e, false, none, false);
         cn->spill = true;
         return cn;
      }
      CppNode * n = cpp_node_value (e, v);
      n->spill = true;
      return n;
   }
   // an object for a parameter of another type: its conversion operator (b.operator const char * ())
   if (a.kind == A_OBJ && a.cls != nullptr && cmm_lib_main != "" && ! cpp_is_object (p) && ! p.ref)
      if (CmmSimpleDecl * cop = cpp_conv_operator (a.cls, p))
      {
         Sequence <CmmExpr *> none;
         return cpp_plan_emit (cop, e, false, none, false);
      }
   // an object for a bool parameter (setEffectEnabled (Qt::UI_General, effects.contains (name)) with
   // a QBool): !! object - the generator calls its operator ! or its conversion operator
   if (a.kind == A_OBJ && a.cls != nullptr && cmm_lib_main != "" && p.kind == T_BOOL && p.ptr == 0 && ! p.ref &&
       cpp_truth_operator (a.cls) != nullptr)
   {
      CmmExpr * value = e;
      for (int k = 0; k < 2; k ++)
      {
         CmmLogNotExpr * n = new CmmLogNotExpr;
         n->kind = logNotExpr;
         n->param = value;
         n->item_type = int_literal_type ("0");
         n->src_file = e->src_file;
         n->src_line = e->src_line;
         n->src_col = e->src_col;
         value = n;
      }
      return cpp_node_value (value, p);
   }
   if (cpp_is_object (p))
   {
      bool by_addr = p.ref || cpp_nontrivial (p.cls);
      CppNode * n = nullptr;
      if (a.kind == A_OBJ && a.cls != nullptr && cpp_base_offset (a.cls, p.cls) >= 0)
      {
         n = cpp_plan_addr (e);
         n->offset = n->offset + cpp_base_offset (a.cls, p.cls);
         // an object by value (void f (QString s); f (name);): a temporary made by the copy
         // constructor, as C++ passes it - the function can change its parameter. (The address
         // of the variable was passed: the function changed the variable of the caller.) A
         // result of a call or a temporary object is passed as it is.
         bool temporary = n->kind == CN_CTOR || (n->kind == CN_CALL && (n->res == CR_SRET || n->res == CR_TRIVIAL));
         if (! p.ref && cmm_lib_main != "" && cpp_nontrivial (p.cls) && ! temporary)
         {
            CppNode * c = new CppNode;
            c->kind = CN_CTOR;
            c->cls = complete_class (p.cls);
            c->symbol = cpp_copy_symbol (c->cls, false);
            CppType rp;
            rp.kind = T_CLASS; rp.cls = c->cls; rp.ref = true; rp.is_const = true;
            n->ptype = rp;
            c->args.add (n);
            n = c;
         }
      }
      else
      {
         CmmSimpleDecl * conv = cpp_conversion (p.cls, a);
         CmmSimpleDecl * cop = conv == nullptr && a.kind == A_OBJ && a.cls != nullptr ? cpp_conv_operator (a.cls, p) : nullptr;
         if (cop != nullptr)
         {
            Sequence <CmmExpr *> none;
            n = cpp_plan_emit (cop, e, false, none, false);   // the object (its address) returned by the operator
         }
         else if (conv != nullptr)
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
   if (p.ref && cmm_lib_main != "")
   {
      // an object of a class of the source for a reference (other.insert (i.key (), ...) with the
      // key QSettingsKey of qsettings.cpp, the result const Key & of a call): its address - the
      // result was stored into a temporary as a number and the address of that one was given
      if (p.ptr == 0 && e != nullptr && e->item_type != nullptr)
      {
         CmmType * et = strip_ref (e->item_type);
         CmmClass * sc = et != nullptr && ! is_pointer_type (et) && ! is_array_type (et) ? complete_class (class_of_type (et)) : nullptr;
         if (sc != nullptr && ! is_cpp_class (sc)) return cpp_node_addr (e, 0);
      }
      // reference to a number or to a pointer (const int &, T * const &): the address of the
      // variable, or of a temporary with the value (3, a + b, a pointer to a derived class)
      bool same = a.lvalue;
      if (p.kind == T_CLASS && p.ptr == 1 && a.cls != nullptr && is_cpp_class (p.cls) && cpp_base_offset (a.cls, p.cls) > 0)
         same = false;
      // a variable of another type of numbers (an int for a const double &, a char for a
      // const int &): a temporary with the converted value, not the address of the variable
      if (p.ptr == 0 && p.is_const && p.kind != T_CLASS)
      {
         if ((p.kind == T_REAL) != (a.kind == A_REAL)) same = false;
         else if (a.base != "" && p.base != "" && a.base != p.base) same = false;
      }
      // the name of a function for a reference to a pointer to a function (list.append (func)
      // with const T &): a temporary with its address
      if (same && p.kind == T_OTHER)
      {
         CmmExpr * fe = strip_parens (e);
         CmmDecl * fd = fe != nullptr ? fe->item_decl : nullptr;
         if (fd == nullptr && fe != nullptr && fe->toCompoundName () != nullptr && fe->toCompoundName ()->right != nullptr)
            fd = fe->toCompoundName ()->right->item_decl;
         if (CmmSimpleDecl * fs = fd != nullptr ? fd->toSimpleDecl () : nullptr)
            if (fs->is_function || is_func_decl (fs)) same = false;
      }
      if (same || ! (p.is_const || p.ptr > 0))
         return cpp_node_addr (e, 0);
      CppType v = p;
      v.ref = false;
      CppNode * n = cpp_plan_arg (v, e);
      n->spill = true;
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
   if (cpp_bytes_assign (cls))
      n->symbol = "";            // trivialni: kopie bajtu (generator)
   else
   {
      n->symbol = cpp_copy_symbol (cls, true);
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
      n->symbol = cpp_nontrivial (cls) ? cpp_copy_symbol (cls, false) : "";
      n->cls = cls;
      CppType p;
      p.kind = T_CLASS; p.cls = cls; p.ref = true;
      n->args.add (cpp_plan_arg (p, value));
      return n;
   }
   if (CppNode * cv = cpp_plan_conv_object (cls, value))
      if (cv->kind == CN_CALL && (cv->res == CR_SRET || cv->res == CR_TRIVIAL) && cv->cls == cls)
         return cv;                       // T x = other; with operator T () of the other class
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
   if (CmmIndexExpr * ix = s->toIndexExpr ())
      return cpp_plan_index (ix);
   if (CmmExpr * uc = cpp_unary_call (s))
      return cpp_plan_call (uc->toCallExpr (), addr);
   return nullptr;
}

bool cpp_is_cpp_expr (CmmExpr * e)
{
   if (e == nullptr || cpp_classes.size () == 0) return false;
   CmmExpr * s = strip_parens (e);
   if (CmmIndexExpr * ix = s->toIndexExpr ())
      return cpp_resolve_index (ix) != nullptr;
   if (cpp_unary_call (s) != nullptr) return true;   // *it, ++ it, it ++ with an object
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
   if (n->spill) total = total + 8;
   if (n->kind == CN_CALL && n->res == CR_FLAGS) total = total + 8;
   total = total + cpp_plan_temp_bytes (n->self);
   for (int i = 0; i < n->args.size (); i++)
      total = total + cpp_plan_temp_bytes (n->args [i]);
   return total;
}


/* ---- QTypeInfo <T> of Qt ----

   QTypeInfo <T>::isLarge, isStatic, isComplex decide how a container stores items of the type T
   (QList <T>: in its array, or a pointer to a copy). The values are in specializations made by
   macros (Q_DECLARE_TYPEINFO (QString, Q_MOVABLE_TYPE)), in a partial specialization for pointers
   and in the general template, with std::is_trivial <T> inside. An instance made by cmm can come
   from the wrong pattern (the general one, used before the specialization was declared), so the
   values for a class and for a pointer are computed here by the rules of Qt 5:
      pointer            not static, not complex, not large
      declared class     isStatic and the first operand of isComplex are constants of the
                         specialization; isComplex = that && ! trivial
      other class        static; isComplex = ! trivial  (not an instance of a template: there are
                         partial specializations for the containers - not known)
   trivial: no constructor, no destructor, copied as bytes. */
Dictionary <string, CmmClass *> cmm_lib_typeinfo_specs;
Dictionary <CmmClass *, string> cmm_lib_typeinfo_arg;

static string cpp_qualified_name (CmmClass * cls)
{
   string name = cls->item_name;
   CmmScope * sc = cls->item_context;
   for (int guard = 0; sc != nullptr && guard < 20; guard ++)
   {
      if (sc->item_name != "" && (sc->toClass () != nullptr || sc->toNamespace () != nullptr)) name = sc->item_name + "::" + name;
      sc = sc->item_context;
   }
   return name;
}

/* the constant of this name in an enum of the class (isStatic, isDummy of QTypeInfo <T>) */
static CmmEnumItem * typeinfo_item (CmmClass * cls, string name)
{
   if (cls == nullptr || cls->members == nullptr) return nullptr;
   for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
      if (CmmEnum * en = item->toEnum ())
         if (en->enum_items != nullptr)
            for (CmmEnumItem * it = en->enum_items->first; it != nullptr; it = it->next)
               if (it->name == name) return it;
   return nullptr;
}

static int typeinfo_unknown (int line)
{
   if (cmm_sw.dbg_typeinfo) fprintf (stderr, "QTypeInfo: not known at line %d of cpp-common.cc\n", line);
   return 2;
}

int cpp_lib_typeinfo (CmmExpr * e, long long & value)
{
   CmmCompoundName * cn = e != nullptr ? e->toCompoundName () : nullptr;
   if (cn == nullptr || cn->left == nullptr || cn->right == nullptr || cn->right->kind != simpleName) return 0;
   string name = cn->right->toSimpleName ()->id;
   // std::is_void <T>::value (if (! std::is_void <T>::value) (* node)->value = avalue; of QHash <K, T>)
   if (name == "value")
   {
      CmmTemplateName * vt = cn->left->toTemplateName ();
      if (vt == nullptr)
         if (CmmCompoundName * lc = cn->left->toCompoundName ())   // std::is_void <T>
            if (lc->right != nullptr) vt = lc->right->toTemplateName ();
      if (vt != nullptr)
      {
         string tname = "";
         if (vt->left != nullptr)
         {
            if (CmmCompoundName * vc = vt->left->toCompoundName ()) tname = vc->right != nullptr ? get_simple_name (vc->right) : string ("");
            else tname = get_simple_name (vt->left);
         }
         // std::is_same <T, QHashDummyValue>::value: a class against a class or against another
         // kind of type; two types that are not classes are not compared here
         if (tname == "is_same")
         {
            CmmTemplateArg * a1 = vt->template_args != nullptr ? vt->template_args->first : nullptr;
            CmmTemplateArg * a2 = a1 != nullptr ? a1->next : nullptr;
            if (a1 == nullptr || a2 == nullptr || a2->next != nullptr) return typeinfo_unknown (__LINE__);
            CmmClass * cls [2] = { nullptr, nullptr };
            int ptrs [2] = { 0, 0 };
            CmmTemplateArg * arg [2] = { a1, a2 };
            for (int k = 0; k < 2; k ++)
            {
               CmmSimpleDecl * sim = arg [k]->value != nullptr ? arg [k]->value->toSimpleDecl () : nullptr;
               if (sim == nullptr) return typeinfo_unknown (__LINE__);
               for (CmmDeclarator * d = sim->declarator; d != nullptr; d = d->inner_declarator)
                  if (d->toPointerDeclarator () != nullptr) ptrs [k] ++;
               CmmDecl * td = sim->type_spec != nullptr && sim->type_spec->toExpr () != nullptr ? sim->type_spec->toExpr ()->item_decl : nullptr;
               if (td == nullptr && sim->type_spec != nullptr)
                  if (CmmCompoundName * tc = sim->type_spec->toCompoundName ())
                     if (tc->right != nullptr) td = tc->right->item_decl;
               if (CmmTypedef * tdef = td != nullptr ? td->toTypedef () : nullptr)
               {
                  if (tdef->item_type == nullptr || tdef->item_type->toClass () == nullptr) { ptrs [k] = -1; continue; }   // a typedef of another type
                  td = tdef->item_type->toClass ();
               }
               if (td != nullptr && td->toClass () != nullptr) cls [k] = complete_class (td->toClass ());
            }
            if (cls [0] != nullptr && cls [1] != nullptr) { value = cls [0] == cls [1] && ptrs [0] == ptrs [1] ? 1 : 0; return 1; }
            if ((cls [0] != nullptr) != (cls [1] != nullptr) && ptrs [0] >= 0 && ptrs [1] >= 0) { value = 0; return 1; }
            return typeinfo_unknown (__LINE__);
         }
         // (cmm has no rvalue references: std::move (x) is x, a move is a copy - the branch that
         // copies is taken in QVector <T>::realloc)
         if (tname == "is_nothrow_move_constructible") { value = 0; return 1; }
         if (tname != "is_void") return 0;
         CmmTemplateArg * a = vt->template_args != nullptr ? vt->template_args->first : nullptr;
         CmmSimpleDecl * sim = a != nullptr && a->next == nullptr && a->value != nullptr ? a->value->toSimpleDecl () : nullptr;
         if (sim == nullptr) return typeinfo_unknown (__LINE__);
         bool pointer = false;
         for (CmmDeclarator * d = sim->declarator; d != nullptr; d = d->inner_declarator)
            if (d->toPointerDeclarator () != nullptr) pointer = true;
         string spec = sim->type_spec != nullptr && sim->type_spec->toExpr () != nullptr ? get_simple_name (sim->type_spec->toExpr ()) : string ("");
         CmmSimpleType * st = sim->type_spec != nullptr ? sim->type_spec->toSimpleType () : nullptr;
         bool is_void = ! pointer && (spec == "void" || (st != nullptr && st->a_void));
         value = is_void ? 1 : 0;
         return 1;
      }
   }
   if (name != "isLarge" && name != "isStatic" && name != "isComplex" && name != "isPointer" && name != "isIntegral" &&
       name != "isRelocatable" && name != "isSpecialized" && name != "isDummy" && name != "sizeOf") return 0;
   CmmDecl * ld = cn->left->item_decl;
   CmmTemplateName * tn = cn->left->toTemplateName ();
   if (ld == nullptr && tn != nullptr && tn->left != nullptr) ld = tn->left->item_decl;
   CmmClass * owner = ld != nullptr ? ld->toClass () : nullptr;
   if (owner == nullptr) return 0;
   // the type T: of a specialization its text, of an instance the argument of its name
   string text = "";
   CmmClass * cls = nullptr;
   bool pointer = false;
   bool found = false;
   if (cmm_lib_typeinfo_arg.contains (owner)) { text = cmm_lib_typeinfo_arg.get (owner); found = true; }
   else if (owner->full_class != nullptr && cmm_lib_typeinfo_arg.contains (owner->full_class)) { text = cmm_lib_typeinfo_arg.get (owner->full_class); found = true; }
   if (! found)
   {
      // (QTypeInfoQuery <T>: the values of QTypeInfo <T>)
      if (tn == nullptr || tn->left == nullptr || (get_simple_name (tn->left) != "QTypeInfo" && get_simple_name (tn->left) != "QTypeInfoQuery"))
         tn = cmm_lib_inst_name.contains (owner) ? cmm_lib_inst_name.get (owner) : nullptr;
      if (tn == nullptr || tn->left == nullptr || (get_simple_name (tn->left) != "QTypeInfo" && get_simple_name (tn->left) != "QTypeInfoQuery")) return 0;
      CmmTemplateArg * a = tn->template_args != nullptr ? tn->template_args->first : nullptr;
      CmmSimpleDecl * sim = a != nullptr && a->next == nullptr && a->value != nullptr ? a->value->toSimpleDecl () : nullptr;
      if (sim == nullptr) return typeinfo_unknown (__LINE__);
      for (CmmDeclarator * d = sim->declarator; d != nullptr; d = d->inner_declarator)
         if (d->toPointerDeclarator () != nullptr) pointer = true;
      CmmType * type = sim->item_type;
      if (type != nullptr && is_pointer_type (type)) pointer = true;
      if (! pointer)
      {
         CmmDecl * td = sim->type_spec != nullptr && sim->type_spec->toExpr () != nullptr ? sim->type_spec->toExpr ()->item_decl : nullptr;
         if (td == nullptr && sim->type_spec != nullptr)
            if (CmmCompoundName * tc = sim->type_spec->toCompoundName ())
               if (tc->right != nullptr) td = tc->right->item_decl;
         if (CmmTypedef * tdef = td != nullptr ? td->toTypedef () : nullptr)
         {
            if (tdef->item_type != nullptr && is_pointer_type (tdef->item_type)) pointer = true;
            td = tdef->item_type != nullptr ? tdef->item_type->toClass () : nullptr;
         }
         bool is_enum = td != nullptr && td->toEnum () != nullptr;
         cls = td != nullptr ? td->toClass () : nullptr;
         if (cls == nullptr && type != nullptr) cls = class_of_type (type);
         if (cls == nullptr && ! pointer)
         {
            // a builtin type (all of them are Q_PRIMITIVE_TYPE in Qt: the instance can be made from
            // the general template - QTypeInfo <unsigned int> next to the declared QTypeInfo <uint>)
            // or an enum (the general template: static)
            long bsize = type != nullptr ? c_type_size (type) : 0;
            if (bsize <= 0 || bsize > 16) return typeinfo_unknown (__LINE__);
            if (name == "isLarge") value = bsize > 8 ? 1 : 0;
            else if (name == "isStatic") value = is_enum ? 1 : 0;
            else if (name == "isComplex") value = 0;
            else if (name == "isPointer") value = 0;
            else if (name == "isRelocatable") value = 1;
            else if (name == "sizeOf") value = bsize;
            else if (name == "isDummy") value = 0;   // (Qt 4)
            else return typeinfo_unknown (__LINE__);
            return 1;
         }
      }
   }
   else
   {
      pointer = text != "" && text [text.length () - 1] == '*';
      if (! pointer)
      {
         // the class with this name (the text of the macro: QString, QTextEdit::ExtraSelection)
         static Dictionary <string, CmmClass *> by_name;
         static int scanned = 0;
         for (; scanned < cpp_classes.size (); scanned ++)
         {
            CmmClass * c = cpp_classes [scanned];
            if (c == nullptr || c->item_name == "" || c->template_decl != nullptr) continue;
            string q = cpp_qualified_name (c);
            if (! by_name.contains (q) || (c->members != nullptr && by_name.get (q)->members == nullptr)) by_name.store (q, c);
         }
         cls = by_name.contains (text) ? by_name.get (text) : nullptr;
         if (cls == nullptr)
         {
            // a builtin type (Q_DECLARE_TYPEINFO (int, Q_PRIMITIVE_TYPE)): trivial, its size by its name
            long bsize = 0;
            if (text == "bool" || text == "char" || text == "signedchar" || text == "unsignedchar" || text == "uchar" || text == "schar") bsize = 1;
            else if (text == "short" || text == "unsignedshort" || text == "ushort" || text == "char16_t" || text == "wchar_t") bsize = text == "wchar_t" ? 4 : 2;
            else if (text == "int" || text == "unsignedint" || text == "uint" || text == "unsigned" || text == "float" || text == "char32_t") bsize = 4;
            else if (text == "long" || text == "unsignedlong" || text == "ulong" || text == "longlong" || text == "unsignedlonglong" ||
                     text == "qint64" || text == "quint64" || text == "double") bsize = 8;
            else if (text == "longdouble") bsize = 16;
            if (bsize == 0) return 0;   // (another name: the constants of the specialization, as before)
            bool b_static = false;   // (every builtin type is Q_PRIMITIVE_TYPE in Qt)
            if (name == "isLarge") value = bsize > 8 ? 1 : 0;
            else if (name == "isStatic") value = b_static ? 1 : 0;
            else if (name == "isComplex") value = 0;
            else if (name == "isPointer") value = 0;
            else if (name == "isSpecialized") value = 1;
            else if (name == "isRelocatable") value = 1;
            else if (name == "sizeOf") value = bsize;
            else if (name == "isDummy") value = 0;   // (Qt 4)
            else return 0;
            return 1;
         }
      }
   }
   bool declared = false;
   bool is_static = false;
   bool is_complex = false;
   bool relocatable = true;   // (a pointer)
   long size = 8;
   // Qt 4: isComplex of a declared type is a constant (not ... && ! std::is_trivial <T>; that is
   // how Qt 4 is recognized), there are no partial specializations for the containers
   // (an instance of a template is of the general template: static, complex), and the general
   // template is isComplex = true
   static int qt4_known = 0;
   if (qt4_known == 0)
   {
      // (a declared type that every program has: Q_DECLARE_TYPEINFO (int, Q_PRIMITIVE_TYPE))
      const char * known [4] = { "int", "bool", "QString", "QChar" };
      for (int k = 0; k < 4 && qt4_known == 0; k ++)
         if (cmm_lib_typeinfo_specs.contains (known [k]))
         {
            CmmClass * c = cmm_lib_typeinfo_specs.get (known [k]);
            if (c != nullptr && c->members == nullptr && c->full_class != nullptr) c = c->full_class;
            if (c != nullptr && c->members != nullptr)
            {
               // (Qt 5 has isDummy too; its isComplex is (...) && ! std::is_trivial <T>::value)
               CmmEnumItem * kc = typeinfo_item (c, "isComplex");
               bool constant = kc != nullptr && kc->init_value != nullptr && kc->init_value->kind != logAndExpr;
               qt4_known = constant && typeinfo_item (c, "isDummy") != nullptr ? 1 : 2;
            }
         }
   }
   bool qt4 = qt4_known == 1;
   bool is_dummy = false;
   if (! pointer)
   {
      cls = complete_class (cls);
      if (cls == nullptr || cls->members == nullptr) return typeinfo_unknown (__LINE__);
      LibLayout * l = cpp_lib_layout (cls);
      if (l == nullptr || l->state != LL_OK) return typeinfo_unknown (__LINE__);
      size = l->size;
      bool trivial = ! cpp_needs_default_ctor (cls) && ! cpp_nontrivial (cls);
      if (text == "") text = cpp_qualified_name (cls);
      CmmClass * spec = cmm_lib_typeinfo_specs.contains (text) ? cmm_lib_typeinfo_specs.get (text) : nullptr;
      if (spec == nullptr && cmm_lib_typeinfo_specs.contains (cls->item_name)) spec = cmm_lib_typeinfo_specs.get (cls->item_name);
      if (spec != nullptr && spec->members == nullptr && spec->full_class != nullptr) spec = spec->full_class;
      if (spec != nullptr && spec->members != nullptr)
      {
         CmmEnumItem * st = nullptr;
         CmmEnumItem * cx = nullptr;
         CmmEnumItem * rl = nullptr;
         for (CmmItem * item = spec->members->first; item != nullptr; item = item->next)
            if (CmmEnum * en = item->toEnum ())
               if (en->enum_items != nullptr)
                  for (CmmEnumItem * it = en->enum_items->first; it != nullptr; it = it->next)
                  {
                     if (it->name == "isStatic") st = it;
                     if (it->name == "isComplex") cx = it;
                     if (it->name == "isRelocatable") rl = it;
                  }
         long long v = 0;
         if (st == nullptr || cx == nullptr || st->init_value == nullptr || cx->init_value == nullptr) return typeinfo_unknown (__LINE__);
         if (! c_const_int (st->init_value, v)) return typeinfo_unknown (__LINE__);
         is_static = v != 0;
         CmmBinaryExpr * both = cx->init_value->toBinaryExpr ();
         if (both != nullptr && both->kind == logAndExpr && both->left != nullptr && c_const_int (both->left, v)) is_complex = v != 0 && ! trivial;
         else if (c_const_int (cx->init_value, v)) is_complex = v != 0;   // Qt 4
         else return typeinfo_unknown (__LINE__);
         if (CmmEnumItem * dm = typeinfo_item (spec, "isDummy"))
            if (dm->init_value != nullptr && c_const_int (dm->init_value, v)) is_dummy = v != 0;
         // isRelocatable = ! isStatic || (FLAGS & Q_RELOCATABLE_TYPE) || qIsRelocatable <T> (): the
         // constant part, then trivially copied and destroyed
         relocatable = ! is_static || ! cpp_nontrivial (cls);
         if (! relocatable && rl != nullptr && rl->init_value != nullptr)
            if (CmmBinaryExpr * any = rl->init_value->toBinaryExpr ())
               if (any->kind == logOrExpr && any->left != nullptr && c_const_int (any->left, v) && v != 0) relocatable = true;
         declared = true;
      }
      else if (cmm_lib_inst_name.contains (cls) && cmm_lib_file (cls->src_file) && ! qt4) return typeinfo_unknown (__LINE__);
      else
      {
         is_static = true;
         is_complex = qt4 || ! trivial;
         relocatable = ! cpp_nontrivial (cls);   // (the general template: trivially copied and destroyed)
      }
   }
   if (name == "isLarge") value = size > 8 ? 1 : 0;
   else if (name == "isStatic") value = is_static ? 1 : 0;
   else if (name == "isComplex") value = is_complex ? 1 : 0;
   else if (name == "isPointer") value = pointer ? 1 : 0;
   else if (name == "isIntegral") value = 0;
   else if (name == "isSpecialized") value = pointer || declared ? 1 : 0;
   else if (name == "sizeOf") value = size;
   else if (name == "isRelocatable") value = relocatable ? 1 : 0;
   else if (name == "isDummy" && qt4) value = is_dummy ? 1 : 0;
   else return typeinfo_unknown (__LINE__);
   return 1;
}

CLOSE_NAMESPACE
