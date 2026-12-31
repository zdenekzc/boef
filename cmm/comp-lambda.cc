
/* comp-lambda.cc - lambda expressions (split from comp.cc, docs/refactoring.md R12) */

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

OPEN_NAMESPACE

/* ======================================================================

   Lambda expressions (2026-12-16; cmm.g lambda_expr, docs/lambda.md)

      [=] (int k) { show (name, k); }          in a method of W, name is its local variable

   The expression is read as a pattern (in_template_pattern: no lowering in its body). Then
   on_lambda_value makes a class of its text, before the declaration that is being read:

      struct cm_lambda_H_N
      {
         W * cm_this;                          // only when the body names this or a member of W
         QString name;                         // captured by copy;  by reference: QString * name
         cm_lambda_H_N (W * cm_this_a, const QString & name_a) : cm_this (cm_this_a), name (name_a) { }
         cm_lambda_H_N (const cm_lambda_H_N & cm_o) : cm_this (cm_o.cm_this), name (cm_o.name) { }
         void operator () (int k) const { cm_this->show (name, k); }
      };

   and the expression is replaced by the construction  cm_lambda_H_N (this, name).  In the text
   of the body a member of W gets cm_this -> (W :: when it is static, a type or a constant), this
   is cm_this, a variable captured by reference is (* name). H is a number of the file name: the
   classes of two sources have different names. The type of the result is the type after ->,
   the type of the first returned value, or void. The rest of the compiler sees a class and a
   call of its constructor only.

   Not done: a capture with an initializer ([x = f ()]), generic lambdas (auto parameters),
   captured arrays, a conversion to a pointer to a function.

   ====================================================================== */

void CmmCompiler::on_open_lambda (CmmLambdaExpr * le)
{
   lambda_read ++;
   hook_open_function (nullptr);   // (the statements of its body are not statements of the function around it)
   lambda_base.add (display.size ());
   CmmScope * scope = createLocalScope ();   // the parameters
   scope->hidden_scope = true;
   openScope (scope);
}

void CmmCompiler::on_lambda_parameters (CmmLambdaExpr * le)
{
   if (le->parameters == nullptr) return;
   for (CmmItem * p = le->parameters->first; p != nullptr; p = p->next)
      if (CmmSimpleDecl * pd = p->toSimpleDecl ())
         if (pd->item_name != "") enterIntoScope (display.top (), pd);
}

void CmmCompiler::on_close_lambda (CmmLambdaExpr * le)
{
   int base = lambda_base.last ();
   lambda_base.pop ();
   while (display.size () > base) closeScope ();
   lambda_read --;
   hook_close_function (nullptr);
}

/* class a declaration is a member of (an item of an enumeration of a class: that class) */
static CmmClass * lambda_owner (CmmDecl * d)
{
   CmmScope * sc = d != nullptr ? d->item_context : nullptr;
   for (int guard = 0; sc != nullptr && guard < 4; guard ++)
   {
      if (CmmClass * c = sc->toClass ()) return c;
      if (sc->toEnum () == nullptr) return nullptr;
      sc = sc->item_context;
   }
   return nullptr;
}

static bool lambda_is_base (CmmClass * cls, CmmClass * owner)
{
   for (int guard = 0; cls != nullptr && guard < 50; guard ++)
   {
      if (cls == owner) return true;
      if (cls->base_list != nullptr)
         for (CmmBaseItem * b = cls->base_list->first != nullptr ? cls->base_list->first->next : nullptr; b != nullptr; b = b->next)
            if (b->from_cls != nullptr && lambda_is_base (complete_class (convClass (b->from_cls->item_decl)), owner)) return true;
      cls = base_class (cls);
   }
   return false;
}

/* a name of the body: a local variable of the function around (captured), a member of the
   class of the method around (cm_this -> name, W :: name) */
void CmmCompiler::lambda_name (CmmExpr * e)
{
   CmmDecl * d = e->item_decl;
   if (d == nullptr) return;
   CmmSimpleDecl * sd = d->toSimpleDecl ();
   if (sd != nullptr && ! sd->is_function && d->item_context != nullptr && e->kind == simpleName)
      for (int i = lambda_func; i < display.size (); i ++)
         if (display.get (i) == d->item_context)
         {
            if (is_static_decl (sd)) return;
            bool known = false;
            for (int k = 0; k < lambda_vars.size (); k ++) if (lambda_vars.get (k) == sd) known = true;
            if (! known) lambda_vars.add (sd);
            lambda_refs.add (e);   // (its text when the way of the capture is known)
            return;
         }
   CmmClass * owner = lambda_owner (d);
   if (owner == nullptr || lambda_cls == nullptr || ! lambda_is_base (lambda_cls, owner)) return;
   if (sd != nullptr && ! is_static_decl (sd) && sd->toConstructorDecl () == nullptr)
   {
      lambda_uses_this = true;
      lambda_prefix.store (e, "cm_this ->");
   }
   else if (e->kind == simpleName)
      lambda_prefix.store (e, lambda_cls->item_name + " ::");
}

class LambdaItems : public TreeIfc
{
public:
   Sequence <CmmBasic *> nodes;
   void add (string name, CmmBasic * value) override
   {
      if (value != nullptr) nodes.add (value);
   }
};

void CmmCompiler::lambda_scan (CmmBasic * b, int depth)
{
   if (b == nullptr || depth > 500) return;
   CmmBasic * skip = nullptr;
   if (CmmExpr * e = b->toExpr ())
   {
      if (e->kind == thisExpr)
      {
         lambda_uses_this = true;
         lambda_whole.store (e, "cm_this");
         return;
      }
      if (e->kind == simpleName || e->kind == compoundName) { lambda_name (e); return; }
      if (CmmAccessExpr * a = e->toAccessExpr ()) skip = a->field_name;   // x.name: a member of x
   }
   if (CmmReturnStat * r = b->toReturnStat ())
      if (lambda_result == nullptr && r->return_expr != nullptr) lambda_result = r->return_expr;
   if (CmmMemberInitializer * mi = b->toMemberInitializer ()) skip = mi->simp_name;
   LambdaItems items;
   b->subitems (& items);
   for (int k = 0; k < items.nodes.size (); k ++)
      if (items.nodes.get (k) != skip) lambda_scan (items.nodes.get (k), depth + 1);
}

/* an expression given as a text, read in the scopes of this parser */
CmmExpr * CmmCompiler::parse_nested_expr (string text, string file_name)
{
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   cmm_nested_parent = root;
   CmmInitCompiler * sub = new CmmInitCompiler;
   cmm_nested_parent = nullptr;
   sub->tpl_root = root;
   sub->app_unit = tpl_root != nullptr ? app_unit : cmm_app_cur_unit;   // cmm --dcl
   while (sub->display.size () > 0) sub->display.pop ();
   for (int k = 0; k < display.size (); k ++) sub->display.push (display.get (k));
   sub->global_scope = root->global_scope;
   sub->func_depth = func_depth;
   sub->openString (text);
   sub->setFileName (file_name);
   sub->nextToken ();
   CmmExpr * e = sub->parse_assignment_expr ();
   sub->checkEnd ();
   return e;
}

static string lambda_strip (string s)
{
   while (s.length () > 0 && s [s.length () - 1] == ' ') s = s.substr (0, s.length () - 1);
   return s;
}

void CmmCompiler::on_lambda_value (CmmExpr * & e)
{
   CmmLambdaExpr * le = e != nullptr ? e->toLambdaExpr () : nullptr;
   if (le == nullptr || le->body == nullptr) return;
   // in a template or in another lambda expression: when the text of the instance is read
   if (in_template_pattern () || cmm_tolerant) return;
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   string file = recallFileName (le->src_file);

   // the names of the body
   lambda_cls = enclosing_class ();
   lambda_func = display.size ();
   for (int i = display.size () - 1; i >= 0; i --)
      if (CmmSimpleDecl * f = display.get (i)->toSimpleDecl ())
         if (f->is_function || constructor_parameters (f) != nullptr) { lambda_func = i; break; }
   if (lambda_func == display.size ()) lambda_cls = nullptr;   // not in a function
   lambda_uses_this = false;
   lambda_vars.clear ();
   lambda_refs.clear ();
   lambda_prefix.clear ();
   lambda_whole.clear ();
   lambda_mode.clear ();
   lambda_result = nullptr;
   lambda_scan (le->body, 0);

   // the way every variable is captured
   int all = 0;
   bool with_this = false;
   if (le->captures != nullptr)
      for (CmmLambdaCapture * c = le->captures->first; c != nullptr; c = c->next)
      {
         if (c->a_this) with_this = true;
         else if (c->name == "") all = c->by_reference ? 2 : 1;
      }
   for (int k = 0; k < lambda_vars.size (); k ++)
   {
      CmmSimpleDecl * v = lambda_vars.get (k);
      int mode = all;
      if (le->captures != nullptr)
         for (CmmLambdaCapture * c = le->captures->first; c != nullptr; c = c->next)
            if (c->name != "" && c->name == v->item_name) mode = c->by_reference ? 2 : 1;
      if (mode == 0)
      {
         error_at_place ("Variable " + v->item_name + " is not captured by the lambda expression", file, le->src_line, le->src_col);
         mode = 1;
      }
      lambda_mode.store (v, mode);
   }
   if (lambda_uses_this && all == 0 && ! with_this)
      error_at_place ("this is not captured by the lambda expression", file, le->src_line, le->src_col);

   // members, parameters of the constructors and their initializers
   unsigned int hash = 2166136261u;
   string hname = file + "\n" + cmm_lib_main;   // (a lambda expression of a header: another class in every source)
   for (int i = 0; i < (int) hname.length (); i ++) hash = (hash ^ (unsigned char) hname [i]) * 16777619u;
   char hex [20];
   snprintf (hex, sizeof (hex), "%08x", hash);
   string name = "cm_lambda_" + string (hex) + "_" + IntToStr (++ root->lambda_count);
   string fields = "";
   string params = "";
   string inits = "";
   string copies = "";
   string args = "";
   if (lambda_uses_this && lambda_cls != nullptr)
   {
      fields = "   " + lambda_cls->item_name + " * cm_this ;\n";
      params = lambda_cls->item_name + " * cm_this_a";
      inits = "cm_this ( cm_this_a )";
      copies = "cm_this ( cm_o . cm_this )";
      args = "this";
   }
   for (int k = 0; k < lambda_vars.size (); k ++)
   {
      CmmSimpleDecl * v = lambda_vars.get (k);
      int mode = lambda_mode.get (v);
      CmmType * t = v->item_type != nullptr ? v->item_type : declared_type (v->type_spec, v->declarator);
      bool is_const = false;
      for (int guard = 0; t != nullptr && guard < 10; guard ++)
      {
         if (CmmReferenceDeclarator * r = t->toReferenceDeclarator ()) t = r->type_from;
         else if (CmmDeclSpec * ds = t->toDeclSpec ()) t = ds->type_spec != nullptr ? ds->type_spec->toType () : nullptr;
         else if (CmmConstSpecifier * cs = t->toConstSpecifier ()) { is_const = true; t = cs->type_spec != nullptr ? cs->type_spec->toType () : nullptr; }
         else break;
      }
      string tt = lambda_strip (tpl_full_type_text (t));
      if (tt == "")
      {
         error_at_place ("Type of the captured variable " + v->item_name + " is not known", file, le->src_line, le->src_col);
         tt = "int";
      }
      string n = v->item_name;
      string comma = params != "" ? " , " : "";
      if (mode == 2)
      {
         string pt = (is_const ? "const " : "") + tt + " *";
         fields = fields + "   " + pt + " " + n + " ;\n";
         params = params + comma + pt + " " + n + "_a";
         args = args + comma + "& " + n;
      }
      else
      {
         bool plain = tt [tt.length () - 1] == '*';   // (a pointer: no reference to it)
         fields = fields + "   " + tt + " " + n + " ;\n";
         params = params + comma + (plain ? tt + " " : "const " + tt + " & ") + n + "_a";
         args = args + comma + n;
      }
      inits = inits + comma + n + " ( " + n + "_a )";
      copies = copies + comma + n + " ( cm_o . " + n + " )";
   }
   // (the names of the body: now the ways are known)
   for (int k = 0; k < lambda_refs.size (); k ++)
   {
      CmmExpr * r = lambda_refs.get (k);
      CmmSimpleDecl * v = r->item_decl->toSimpleDecl ();
      if (lambda_mode.get (v) == 2) lambda_whole.store (r, "( * " + v->item_name + " )");
   }

   // the type of the result
   string result = "void";
   if (le->result_type != nullptr) result = lambda_strip (lambda_part_text (le, 1, lambda_prefix, lambda_whole));
   else if (lambda_result != nullptr)
   {
      CmmType * rt = lambda_result->item_type;
      for (int guard = 0; rt != nullptr && guard < 10; guard ++)
      {
         if (CmmReferenceDeclarator * r = rt->toReferenceDeclarator ()) rt = r->type_from;
         else if (CmmDeclSpec * ds = rt->toDeclSpec ()) rt = ds->type_spec != nullptr ? ds->type_spec->toType () : nullptr;
         else if (CmmConstSpecifier * cs = rt->toConstSpecifier ()) rt = cs->type_spec != nullptr ? cs->type_spec->toType () : nullptr;
         else break;
      }
      result = lambda_strip (tpl_full_type_text (rt));
      if (result == "")
      {
         error_at_place ("Type of the result of the lambda expression is not known (write -> type)", file, le->src_line, le->src_col);
         result = "void";
      }
   }

   // (the constructors outside of the class: public symbols - the object given by value to an
   // instance of a template of a header is copied by a call of the symbol of the constructor)
   string ptext = lambda_part_text (le, 0, lambda_prefix, lambda_whole);
   string text = "struct " + name + "\n{\n" + fields +
                 "   " + name + " ( " + params + " ) ;\n" +
                 "   " + name + " ( const " + name + " & cm_o ) ;\n" +
                 "   " + result + " operator ( ) ( " + ptext + " )" + (le->a_mutable ? "" : " const") + "\n" +
                 lambda_part_text (le, 2, lambda_prefix, lambda_whole) + "\n} ;\n" +
                 name + " :: " + name + " ( " + params + " )" + (inits != "" ? " : " + inits : string ("")) + " { }\n" +
                 name + " :: " + name + " ( const " + name + " & cm_o )" + (copies != "" ? " : " + copies : string ("")) + " { }\n";
   if (cmm_sw.dbg_lambda_text) fprintf (stderr, "---- lambda %s:%d\n%s", file.c_str (), le->src_line, text.c_str ());

   // (types of the parameters: a slot of Qt gets its arguments as pointers, lambda_qt_connect)
   string ptypes = "";
   if (le->parameters != nullptr)
      for (CmmItem * p = le->parameters->first; p != nullptr; p = p->next)
         if (CmmSimpleDecl * pd = p->toSimpleDecl ())
         {
            CmmType * pt = pd->item_type != nullptr ? pd->item_type : declared_type (pd->type_spec, pd->declarator);
            for (int guard = 0; pt != nullptr && guard < 10; guard ++)
            {
               if (CmmReferenceDeclarator * r = pt->toReferenceDeclarator ()) pt = r->type_from;
               else if (CmmDeclSpec * ds = pt->toDeclSpec ()) pt = ds->type_spec != nullptr ? ds->type_spec->toType () : nullptr;
               else if (CmmConstSpecifier * cs = pt->toConstSpecifier ()) pt = cs->type_spec != nullptr ? cs->type_spec->toType () : nullptr;
               else break;
            }
            ptypes = ptypes + lambda_strip (tpl_full_type_text (pt)) + "\t";
         }
   root->lambda_params.store (name, ptypes);

   // the class: the names of the namespaces and classes around the function are known in it
   nested_extra_scopes.clear ();
   for (int i = 0; i < lambda_func && i < display.size (); i ++)
      if (display.get (i) != root->global_scope && (display.get (i)->toNamespace () != nullptr || display.get (i)->toClass () != nullptr))
         nested_extra_scopes.add (display.get (i));
   CmmDeclSect * list = parse_nested (text, file, false);
   while (list != nullptr && list->first != nullptr)
   {
      CmmItem * item = list->first;
      item->remove ();
      if (item->toClass () != nullptr) cmm_lambda_classes.add (item->toClass ());
      add_global (item);
   }

   // the expression: an object of the class
   CmmExpr * value = parse_nested_expr (name + " ( " + args + " )", file);
   if (value != nullptr)
   {
      copy_location (value, le);
      e = value;
   }
}

/* Qt 5: connect (sender, & C::signal, functor), connect (sender, & C::signal, context, functor
   [, type]) with an object of a lambda expression (also in an instance of a template of Qt:
   QMenu::addAction (text, functor)). The templates of QObject::connect for a functor
   (QtPrivate::FunctionPointer, QFunctorSlotObject, parameter packs) are not read by cmm, so
   the call is replaced by a call of a function made here for the class F of the functor and
   the signal:

      struct cm_qt_slot_F                  // the members of QtPrivate::QSlotObjectBase and the functor
      {
         int ref;                          // QAtomicInt m_ref
         void * impl;                      // ImplFn m_impl
         F func;
         static void call (int which, QtPrivate::QSlotObjectBase * self, QObject * r, void * * a, bool * ret)
         {
            if (which == 0) delete (cm_qt_slot_F *) self;                               // Destroy
            else if (which == 1) ((cm_qt_slot_F *) self)->func (* (T1 *) a [1], ...);   // Call
         }
         cm_qt_slot_F (const F & f) : ref (1), impl ((void *) & call), func (f) { }
      };
      (not a class derived from QSlotObjectBase: its inline constructor needs the constructor
      of QBasicAtomicInteger <int>, a function no library has - the build of qview would ask
      g++ for it; the two members are the whole class in Qt 5 and Qt 6)
      void cm_qt_connect_F_N (const QObject * sender, const QObject * context, const F & f, Qt::ConnectionType type)
      {
         void * sig [2];                   // a pointer to a member function of the Itanium ABI
         sig [0] = (void *) & C::signal;   // (the address from the global offset table, a_got_extern)
         sig [1] = nullptr;
         QObject::connectImpl (sender, sig, context != nullptr ? context : sender, nullptr,
                               (QtPrivate::QSlotObjectBase *) new cm_qt_slot_F (f), type, nullptr, & C::staticMetaObject);
      }

   Qt 4 has no connect of this kind. There the same calls are accepted for the signals of
   Qt 4 and the functor is the only slot of a small object, a child of the context (or of the
   sender), connected by the number of the signal (as QSignalSpy does it):

      struct cm_qt_slot_F : public QObject
      {
         F func;
         cm_qt_slot_F (QObject * parent, const F & f) : QObject (parent), func (f) { }
         int qt_metacall (QMetaObject::Call c, int id, void * * a)
         {
            id = QObject::qt_metacall (c, id, a);
            if (id < 0 || c != QMetaObject::InvokeMetaMethod) return id;
            if (id == 0) func (* (T1 *) a [1], ...);
            return id - 1;
         }
      };
      ... QMetaObject::connect (sender, sender->metaObject ()->indexOfSignal ("signal(T1)"), slot,
                                slot->metaObject ()->methodCount (), (int) type, nullptr);

   connect (sender, & C::signal, receiver, & D::method [, type]) goes the same way (qt_method_connect):
   the slot keeps the receiver instead of the functor and calls its method.

   It is what the templates of Qt make (QObject::connectImpl is the function of the library
   they call). The functor gets the first arguments of the signal, as many as it has
   parameters. The result of connect (QMetaObject::Connection) is not available. */
bool CmmCompiler::lambda_qt_connect (CmmCallExpr * call)
{
   if (cmm_lib_main == "" || call->left == nullptr || call->param_list == nullptr) return false;
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   string fname = "";
   if (call->left->kind == simpleName) fname = get_simple_name (call->left);
   else if (CmmCompoundName * cn = call->left->toCompoundName ()) { if (cn->right != nullptr && cn->right->kind == simpleName) fname = get_simple_name (cn->right); }
   else if (CmmAccessExpr * ae = call->left->toAccessExpr ()) { if (ae->field_name != nullptr) fname = get_simple_name (ae->field_name); }
   if (fname != "connect") return false;
   if (cmm_sw.dbg_lambda) fprintf (stderr, "connect at line %d\n", call->src_line);
   Sequence <CmmExpr *> args;
   for (CmmItem * p = call->param_list->first; p != nullptr; p = p->next)
   {
      if (p->toExpr () == nullptr) return false;
      args.add (p->toExpr ());
   }
   int n = args.size ();
   if (n < 3 || n > 5) return false;
   // & C::signal
   CmmAddrExpr * sa = args.get (1)->toAddrExpr ();
   CmmSimpleDecl * sig = sa != nullptr && sa->param != nullptr ? convSimpleDecl (sa->param->item_decl) : nullptr;
   CmmClass * sc = sig != nullptr ? member_class (sig) : nullptr;
   if (sc == nullptr) return false;
   if (n >= 4 && args.get (3)->toAddrExpr () != nullptr) return qt_method_connect (call, args, sig, sc);
   if (root->lambda_params.size () == 0) return false;
   // the functor: an object of a class of a lambda expression
   int fi = n == 3 ? 2 : 3;
   // (std::move (slot) in the templates of Qt: slot)
   CmmExpr * functor = args.get (fi);
   if (CmmCallExpr * mc = functor->toCallExpr ())
      if (mc->left != nullptr && mc->param_list != nullptr && mc->param_list->first != nullptr && mc->param_list->first->next == nullptr)
      {
         string mn = "";
         if (mc->left->kind == simpleName) mn = get_simple_name (mc->left);
         else if (CmmCompoundName * mcn = mc->left->toCompoundName ()) { if (mcn->right != nullptr && mcn->right->kind == simpleName) mn = get_simple_name (mcn->right); }
         if ((mn == "move" || mn == "forward") && mc->param_list->first->toExpr () != nullptr)
            functor = mc->param_list->first->toExpr ();
      }
   CmmType * ft = functor->item_type;
   if (ft == nullptr && functor->toName () != nullptr)
      if (CmmSimpleDecl * fv = convSimpleDecl (functor->item_decl))
         ft = fv->item_type != nullptr ? fv->item_type : declared_type (fv->type_spec, fv->declarator);
   for (int guard = 0; ft != nullptr && guard < 10; guard ++)
   {
      if (CmmReferenceDeclarator * r = ft->toReferenceDeclarator ()) ft = r->type_from;
      else if (CmmDeclSpec * ds = ft->toDeclSpec ()) ft = ds->type_spec != nullptr ? ds->type_spec->toType () : nullptr;
      else if (CmmConstSpecifier * cs = ft->toConstSpecifier ()) ft = cs->type_spec != nullptr ? cs->type_spec->toType () : nullptr;
      else break;
   }
   CmmClass * fc = ft != nullptr ? convClass (ft) : nullptr;
   if (fc == nullptr)   // (the construction of the object itself)
      if (CmmCallExpr * oc = functor->toCallExpr ())
         if (oc->left != nullptr) fc = convClass (oc->left->item_decl);
   // a lambda in a variable (auto show = [=] () { ... }; connect (proc, & QProcess::readyRead,
   // this, show);): the type of the variable is the name of the class of the lambda, or auto
   // with the construction of the object as its value
   if (fc == nullptr && ft != nullptr) fc = class_of_type (ft);
   if (fc == nullptr && functor->toName () != nullptr)
      if (CmmSimpleDecl * fv = convSimpleDecl (functor->item_decl))
         if (CmmExpr * iv = simple_init (fv))
         {
            while (iv->kind == subexprExpr && iv->toSubexprExpr ()->param != nullptr) iv = iv->toSubexprExpr ()->param;
            if (iv->item_type != nullptr) fc = class_of_type (iv->item_type);
            if (fc == nullptr)
               if (CmmCallExpr * oc = iv->toCallExpr ())
                  if (oc->left != nullptr) fc = convClass (oc->left->item_decl);
         }
   if (cmm_sw.dbg_lambda) fprintf (stderr, "   signal %s, functor type %s class %s\n", sig->item_name.c_str (), ft != nullptr ? ft->type_name ().c_str () : "-", fc != nullptr ? fc->item_name.c_str () : "-");
   if (fc == nullptr || ! root->lambda_params.contains (fc->item_name)) return false;
   string f = fc->item_name;
   string file = recallFileName (call->src_file);
   string cname = lambda_strip (tpl_full_type_text (sc));
   if (cname == "") cname = sc->item_name;
   string key = f + " " + cname + "::" + sig->item_name;
   // Qt 4 (no QObject::connectImpl; --qt4-connect: this way with Qt 5 too, for the test)
   bool qt4 = cmm_sw.qt4_connect;
   if (! qt4)
   {
      CmmClass * qo = convClass (lookup ("QObject"));
      if (qo == nullptr) return false;
      qo = complete_class (qo);
      qt4 = qo != nullptr && ! qo->item_dict.contains ("connectImpl");
   }
   if (! root->lambda_connects.contains (key))
   {
      string text = "";
      string slot = "cm_qt_slot_" + f;
      if (! root->lambda_connects.contains (f))
      {
         root->lambda_connects.store (f, slot);
         string cargs = "";
         string rec = root->lambda_params.get (f);
         string one = "";
         int inx = 0;
         for (int i = 0; i < (int) rec.length (); i ++)
         {
            if (rec [i] != '\t') { one = one + rec.substr (i, 1); continue; }
            inx ++;
            cargs = cargs + (cargs != "" ? " , " : "") + "* ( " + one + " * ) a [ " + IntToStr (inx) + " ]";
            one = "";
         }
         if (qt4)
            text = "struct " + slot + " : public QObject\n{\n" +
                   "   " + f + " func ;\n" +
                   "   " + slot + " ( QObject * parent , const " + f + " & f ) : QObject ( parent ) , func ( f ) { }\n" +
                   "   int qt_metacall ( QMetaObject :: Call c , int id , void * * a )\n   {\n" +
                   "      id = QObject :: qt_metacall ( c , id , a ) ;\n" +
                   "      if ( id < 0 || c != QMetaObject :: InvokeMetaMethod ) return id ;\n" +
                   "      if ( id == 0 ) func ( " + cargs + " ) ;\n" +
                   "      return id - 1 ;\n   }\n} ;\n";
         else
         text = "struct " + slot + "\n{\n" +
                "   int ref ;\n" +
                "   void * impl ;\n" +
                "   " + f + " func ;\n" +
                "   static void call ( int which , QtPrivate :: QSlotObjectBase * self , QObject * r , void * * a , bool * ret )\n   {\n" +
                "      if ( which == 0 ) delete ( " + slot + " * ) self ;\n" +
                "      else if ( which == 1 ) ( ( " + slot + " * ) self ) -> func ( " + cargs + " ) ;\n   }\n" +
                "   " + slot + " ( const " + f + " & f ) : ref ( 1 ) , impl ( ( void * ) & call ) , func ( f ) { }\n} ;\n";
      }
      string func = "cm_qt_connect_" + f + "_" + IntToStr (root->lambda_connects.size ());
      root->lambda_connects.store (key, func);
      if (qt4)
      {
         // the signature of the signal as moc writes it: triggered(bool)
         string sign = sig->item_name + "(";
         bool first = true;
         for (CmmDeclarator * d = sig->declarator; d != nullptr; d = d->inner_declarator)
            if (CmmFunctionDeclarator * fd = d->toFunctionDeclarator ())
            {
               if (fd->parameters != nullptr)
                  for (CmmItem * p = fd->parameters->first; p != nullptr; p = p->next)
                     if (CmmSimpleDecl * pd = p->toSimpleDecl ())
                     {
                        CmmType * pt = pd->item_type != nullptr ? pd->item_type : declared_type (pd->type_spec, pd->declarator);
                        for (int guard = 0; pt != nullptr && guard < 10; guard ++)
                        {
                           if (CmmReferenceDeclarator * r = pt->toReferenceDeclarator ()) pt = r->type_from;
                           else if (CmmDeclSpec * ds = pt->toDeclSpec ()) pt = ds->type_spec != nullptr ? ds->type_spec->toType () : nullptr;
                           else if (CmmConstSpecifier * cs = pt->toConstSpecifier ()) pt = cs->type_spec != nullptr ? cs->type_spec->toType () : nullptr;
                           else break;
                        }
                        string one = tpl_full_type_text (pt);
                        string packed = "";
                        for (int i = 0; i < (int) one.length (); i ++)
                           if (one [i] != ' ') packed = packed + one.substr (i, 1);
                        if (packed.substr (0, 5) == "const") packed = "const " + packed.substr (5);
                        if (packed == "void") continue;
                        sign = sign + (first ? "" : ",") + packed;
                        first = false;
                     }
               break;
            }
         sign = sign + ")";
         text = text + "void " + func + " ( const QObject * sender , const QObject * context , const " + f + " & f , Qt :: ConnectionType type )\n{\n" +
                "   " + slot + " * slot = new " + slot + " ( ( QObject * ) ( context != nullptr ? context : sender ) , f ) ;\n" +
                "   QMetaObject :: connect ( sender , sender -> metaObject ( ) -> indexOfSignal ( \"" + sign + "\" ) , slot , " +
                "slot -> metaObject ( ) -> methodCount ( ) , ( int ) type , nullptr ) ;\n}\n";
      }
      else
      text = text + "void " + func + " ( const QObject * sender , const QObject * context , const " + f + " & f , Qt :: ConnectionType type )\n{\n" +
             "   void * sig [ 2 ] ;\n" +
             "   sig [ 0 ] = ( void * ) & " + cname + " :: " + sig->item_name + " ;\n" +
             "   sig [ 1 ] = nullptr ;\n" +
             "   QObject :: connectImpl ( sender , sig , context != nullptr ? context : sender , nullptr , ( QtPrivate :: QSlotObjectBase * ) new " + slot +
             " ( f ) , type , nullptr , & " + cname + " :: staticMetaObject ) ;\n}\n";
      if (cmm_sw.dbg_lambda_text) fprintf (stderr, "---- connect %s:%d\n%s", file.c_str (), call->src_line, text.c_str ());
      // (a call in an instance of a template of a header: the code belongs to the source, the
      // declarations of a header are declarations of a library)
      nested_extra_scopes.clear ();
      CmmDeclSect * list = parse_nested (text, cmm_lib_file (call->src_file) ? cmm_lib_main : file, false);
      while (list != nullptr && list->first != nullptr)
      {
         CmmItem * item = list->first;
         item->remove ();
         add_global (item);
      }
   }
   // connect (sender, signal, [context,] functor [, type])  =>  cm_qt_connect_F_N (sender, context, functor, type)
   CmmExpr * left = parse_nested_expr (root->lambda_connects.get (key), file);
   CmmExpr * context = n == 3 ? parse_nested_expr ("nullptr", file) : args.get (2);
   CmmExpr * type = n == 5 ? args.get (4) : parse_nested_expr (n == 3 ? "Qt :: DirectConnection" : "Qt :: AutoConnection", file);
   if (left == nullptr || context == nullptr || type == nullptr) return false;
   copy_location (left, call->left);
   if (functor != args.get (fi)) functor->remove ();
   for (int k = 0; k < n; k ++) args.get (k)->remove ();
   call->left = left;
   call->param_list->add (args.get (0));
   call->param_list->add (context);
   call->param_list->add (functor);
   call->param_list->add (type);
   return true;
}

/* Qt 5: connect (sender, & C::signal, receiver, & D::method [, type]) - the code made by c2cpp from .t.
   The method gets the first arguments of the signal, as many as it has parameters. */
bool CmmCompiler::qt_method_connect (CmmCallExpr * call, Sequence <CmmExpr *> & args, CmmSimpleDecl * sig, CmmClass * sc)
{
   CmmCompiler * root = tpl_root != nullptr ? tpl_root : this;
   int n = args.size ();
   CmmAddrExpr * ma = args.get (3)->toAddrExpr ();
   CmmSimpleDecl * method = ma->param != nullptr ? convSimpleDecl (ma->param->item_decl) : nullptr;
   CmmClass * mc = method != nullptr ? member_class (method) : nullptr;
   if (mc == nullptr || cmm_sw.qt4_connect) return false;
   CmmClass * qo = convClass (lookup ("QObject"));
   if (qo != nullptr) qo = complete_class (qo);
   if (qo == nullptr || ! qo->item_dict.contains ("connectImpl")) return false;   // (Qt 4)
   string file = recallFileName (call->src_file);
   string cname = lambda_strip (tpl_full_type_text (sc));
   if (cname == "") cname = sc->item_name;
   string dname = lambda_strip (tpl_full_type_text (mc));
   if (dname == "") dname = mc->item_name;
   // the parameters of the method: * ( T1 * ) a [ 1 ] , ...
   string cargs = "";
   int inx = 0;
   for (CmmDeclarator * d = method->declarator; d != nullptr; d = d->inner_declarator)
      if (CmmFunctionDeclarator * fd = d->toFunctionDeclarator ())
      {
         if (fd->parameters != nullptr)
            for (CmmItem * p = fd->parameters->first; p != nullptr; p = p->next)
               if (CmmSimpleDecl * pd = p->toSimpleDecl ())
               {
                  CmmType * pt = pd->item_type != nullptr ? pd->item_type : declared_type (pd->type_spec, pd->declarator);
                  for (int guard = 0; pt != nullptr && guard < 10; guard ++)
                  {
                     if (CmmReferenceDeclarator * r = pt->toReferenceDeclarator ()) pt = r->type_from;
                     else if (CmmDeclSpec * ds = pt->toDeclSpec ()) pt = ds->type_spec != nullptr ? ds->type_spec->toType () : nullptr;
                     else if (CmmConstSpecifier * cs = pt->toConstSpecifier ()) pt = cs->type_spec != nullptr ? cs->type_spec->toType () : nullptr;
                     else break;
                  }
                  string one = tpl_full_type_text (pt);
                  if (one == "void") continue;
                  inx ++;
                  cargs = cargs + (cargs != "" ? " , " : "") + "* ( " + one + " * ) a [ " + IntToStr (inx) + " ]";
               }
         break;
      }
   // (an overloaded method: the types of the parameters belong to the key)
   string key = "method " + dname + "::" + method->item_name + " ( " + cargs + " ) " + cname + "::" + sig->item_name;
   if (! root->lambda_connects.contains (key))
   {
      string number = IntToStr (root->lambda_connects.size ());
      string slot = "cm_qt_method_slot_" + number;
      string func = "cm_qt_method_connect_" + number;
      root->lambda_connects.store (key, func);
      string text = "struct " + slot + "\n{\n" +
             "   int ref ;\n" +
             "   void * impl ;\n" +
             "   " + dname + " * obj ;\n" +
             "   static void call ( int which , QtPrivate :: QSlotObjectBase * self , QObject * r , void * * a , bool * ret )\n   {\n" +
             "      if ( which == 0 ) delete ( " + slot + " * ) self ;\n" +
             "      else if ( which == 1 ) ( ( " + slot + " * ) self ) -> obj -> " + method->item_name + " ( " + cargs + " ) ;\n   }\n" +
             "   " + slot + " ( " + dname + " * p ) : ref ( 1 ) , impl ( ( void * ) & call ) , obj ( p ) { }\n} ;\n" +
             "void " + func + " ( const QObject * sender , " + dname + " * receiver , Qt :: ConnectionType type )\n{\n" +
             "   void * sig [ 2 ] ;\n" +
             "   sig [ 0 ] = ( void * ) & " + cname + " :: " + sig->item_name + " ;\n" +
             "   sig [ 1 ] = nullptr ;\n" +
             "   QObject :: connectImpl ( sender , sig , receiver , nullptr , ( QtPrivate :: QSlotObjectBase * ) new " + slot +
             " ( receiver ) , type , nullptr , & " + cname + " :: staticMetaObject ) ;\n}\n";
      if (cmm_sw.dbg_lambda_text) fprintf (stderr, "---- connect %s:%d\n%s", file.c_str (), call->src_line, text.c_str ());
      nested_extra_scopes.clear ();
      CmmDeclSect * list = parse_nested (text, cmm_lib_file (call->src_file) ? cmm_lib_main : file, false);
      while (list != nullptr && list->first != nullptr)
      {
         CmmItem * item = list->first;
         item->remove ();
         add_global (item);
      }
   }
   // connect (sender, signal, receiver, method [, type])  =>  cm_qt_method_connect_N (sender, receiver, type)
   CmmExpr * left = parse_nested_expr (root->lambda_connects.get (key), file);
   CmmExpr * type = n == 5 ? args.get (4) : parse_nested_expr ("Qt :: AutoConnection", file);
   if (left == nullptr || type == nullptr) return false;
   copy_location (left, call->left);
   for (int k = 0; k < n; k ++) args.get (k)->remove ();
   call->left = left;
   call->param_list->add (args.get (0));
   call->param_list->add (args.get (2));
   call->param_list->add (type);
   return true;
}

CLOSE_NAMESPACE
