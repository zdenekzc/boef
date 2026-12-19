/* lower-lifetime.cc - explicit destruction of local variables (lifetime lowering,
   see ../docs/lifetime-lowering.md, steps 2a and 2b).

   lower_lifetime inserts CmmDestroyStat nodes into the statement lists:
     - at the end of a block, for the managed variables declared in it (reverse order),
     - before break / continue (managed variables of the blocks inside the innermost
       loop / switch; continue: inside the innermost loop),
     - before return (managed variables of all enclosing blocks of the function).

   A managed variable is a local, non-reference, non-static variable of one of:
     - a class type with a destructor (not an array),
     - a C++ (Qt) class with a destructor (not an array; the C++ destructor is called),
     - a string (not an array).
   An array of objects with a destructor is managed as well (not an array of strings,
   not an array of C++ objects). Every declarator of a declaration counts
   (string a, b; - continue_block). Parameters by value are managed by managed_param
   (not C++ classes: the caller destroys their copies, as in the C++ ABI); temporaries,
   global and static variables are not managed here.

   Every function is lowered (since 2026-12-02 the backends have no destructor stacks
   of their own, see ../docs/lifetime-lowering.md, section 19):
     - return e; with a scalar result: { T cm_retN = e; <destructors>; return cm_retN; },
       with any other result (also a reference or a C++ class): CmmReturnCleanStat
       (the backend computes the value, then runs the cleanup list, then returns);
     - goto: the variables that are alive at the goto and not at the label are destroyed
       before the jump (labels are recorded in the first, checking walk); a goto that
       would jump over the declaration of a managed variable is an error (as in C++);
     - declarations in statement heads are moved into blocks first (hoist_for, before
       the walks; docs/refactoring.md R3):
         for (string s = e; c; i) body  =>  { string s = e; for (; c; i) body }
                                            (only a managed variable)
         if (T * p = e) A else B        =>  { T * p = e; if (p) A else B }
         switch (int k = e) S           =>  { int k = e; switch (k) S }
         while (T * p = e) S            =>  for (;;) { T * p = e; if (p) S else break; }
       (every declaration in the condition of if / switch / while, managed or not: the
       backends see only expressions there; continue in S re-evaluates the declaration,
       break in S leaves the loop, as before);
     - for (T x : s) is already an index loop here (range_lower in cmm-classes.cc rewrites
       the program text before parsing: a class with size () and operator [], e.g.
       Sequence from lib/cmm-containers.h); a range for left in the tree is an error.

   Enabled for --c, --pasm, --llvm, --basic, in qview, and by --lower-lifetime (dump). */

#include "cmm-classes.h"
#include "cpp-common.h"   // is_cpp_class
#include "conv.h"         // IntToStr
#include "inf.h"          // error
#include "textio.h"       // recallFileName
#include "comp.h"         // get_simple_name

OPEN_NAMESPACE

/* ---------------------------------------------------------------------- */

/* ---------------------------------------------------------------------- */

/* managed variables alive at a label (a class, not Sequence in Dictionary) */
class LabelLive
{
public:
   Sequence <CmmSimpleDecl *> vars;
};

#include "lifetime-lowering.h"   // class LifetimeLowering

/* ---- methods of LifetimeLowering ---- */

/* managed variable: see the header comment (must match the backend's view) */
bool LifetimeLowering::managed (CmmSimpleDecl * d)
{
   if (d->is_function) return false;
   if (is_ref_decl (d) || is_static_decl (d)) return false;
   CmmType * t = d->item_type;
   if (t == nullptr || is_pointer_type (t)) return false;
   if (is_array_type (t))
   {
      // array of objects with a destructor (every backend handles it like an object)
      CmmExpr * lim = nullptr;
      CmmClass * ac = class_of_array (t, lim);
      // --lib-headers: a local array of objects of a class of a header with a destructor
      // (QString ampm [2]; of qdatetime.cpp) - the generator destroys its elements
      if (ac != nullptr && is_cpp_class (ac) && cmm_lib_main != "")
      {
         long long count = 0;
         CmmClass * cc = cpp_array_class (t, count);
         return cc != nullptr && count > 0 && (cpp_dtor (complete_class (cc)) != nullptr || cpp_needs_dtor (complete_class (cc)));
      }
      return ac != nullptr && ! is_cpp_class (ac) && needs_dtor (ac);
   }
   CmmClass * cls = class_of_type (t);
   if (cls == nullptr) return false;
   // C++ (Qt): D1 destructor - declared, or (--lib-headers) implicit: QStringList : QList <QString>
   if (is_cpp_class (cls)) return cpp_dtor (complete_class (cls)) != nullptr || cpp_needs_dtor (complete_class (cls));
   return needs_dtor (cls);
}

/* result of a return that can be stored in a hidden variable: a scalar (no class,
   string, container, void or reference) */
bool LifetimeLowering::scalar_result (CmmType * t)
{
   if (t == nullptr || is_void_type (t) || is_array_type (t)) return false;
   if (t->toReferenceDeclarator () != nullptr) return false;   // T & f (): the address (CmmReturnCleanStat)
   /* only a simple type (int, long, char, bool, double, unsigned ...): the hidden variable
      gets a copy of that type node; pointers, enums, classes and containers are not
      lowered yet (their type nodes would need a declarator) */
   return simple_type (t) != nullptr;
}

/* return e;  =>  { T cm_retN = e; <destructors>; return cm_retN; }   (apply only) */
CmmCompoundStat * LifetimeLowering::return_with_value (CmmReturnStat * r)
{
   string name = "cm_ret" + IntToStr (++ ret_counter);
   CmmSimpleDecl * v = new CmmSimpleDecl;
   v->item_name = name;
   v->item_type = fn_result;
   v->type_spec = simple_type (fn_result);   // the same type node (printing does not change it)
   v->src_file = r->src_file; v->src_line = r->src_line; v->src_col = r->src_col;
   CmmBasicDeclarator * bd = new CmmBasicDeclarator;
   CmmSimpleName * qn = new CmmSimpleName;
   qn->id = name;
   bd->qual_name = qn;
   v->declarator = bd;
   CmmInitSimple * init_value = new CmmInitSimple;
   init_value->inner_expr = r->return_expr;
   init_value->src_file = r->src_file; init_value->src_line = r->src_line; init_value->src_col = r->src_col;
   CmmInitializer * ini = new CmmInitializer;
   ini->value = init_value;
   v->init = ini;

   CmmSimpleName * use = new CmmSimpleName;
   use->id = name;
   use->item_decl = v;
   use->item_type = fn_result;
   use->src_file = r->src_file; use->src_line = r->src_line; use->src_col = r->src_col;
   CmmReturnStat * ret = new CmmReturnStat;
   ret->return_expr = use;
   ret->src_file = r->src_file; ret->src_line = r->src_line; ret->src_col = r->src_col;

   Sequence <CmmItem *> inner;
   destroys (inner, 0, r);

   CmmCompoundStat * wrap = new CmmCompoundStat;
   wrap->src_file = r->src_file; wrap->src_line = r->src_line; wrap->src_col = r->src_col;
   wrap->body = new CmmItemSect;
   wrap->body->src_file = r->src_file; wrap->body->src_line = r->src_line; wrap->body->src_col = r->src_col;
   wrap->body->add (v);
   for (int i = 0; i < inner.size (); i ++)
      wrap->body->add (inner [i]);
   wrap->body->add (ret);
   return wrap;
}

/* return e; with a non-scalar result (also a reference): CmmReturnCleanStat (apply only) */
bool LifetimeLowering::clean_result (CmmType * t)
{
   return clean_returns && t != nullptr;
}

CmmReturnCleanStat * LifetimeLowering::clean_return (CmmReturnStat * r)
{
   CmmReturnCleanStat * c = new CmmReturnCleanStat;
   c->return_expr = r->return_expr;
   c->src_file = r->src_file; c->src_line = r->src_line; c->src_col = r->src_col;
   Sequence <CmmItem *> items;
   destroys (items, 0, r);
   c->cleanup = new CmmItemSect;
   c->cleanup->src_file = r->src_file; c->cleanup->src_line = r->src_line; c->cleanup->src_col = r->src_col;
   for (int i = 0; i < items.size (); i ++)
      c->cleanup->add (items [i]);
   return c;
}

CmmDestroyStat * LifetimeLowering::destroy (CmmSimpleDecl * var, CmmBasic * where)
{
   CmmDestroyStat * s = new CmmDestroyStat;
   s->var = var;
   s->src_file = where->src_file;
   s->src_line = where->src_line;
   s->src_col = where->src_col;
   inserted ++;
   return s;
}

/* destructors for live [from .. end], innermost first, appended to out */
void LifetimeLowering::destroys (Sequence <CmmItem *> & out, int from, CmmBasic * where)
{
   if (! apply) return;
   for (int k = live.size () - 1; k >= from; k --)
      out.add (destroy (live [k], where));
}

/* a statement list (block body) */
void LifetimeLowering::block (CmmItemSect * body, int base)
{
   if (body == nullptr) return;
   int mark = base >= 0 ? base : live.size ();   // base: 0 for the function body (parameters)
   Sequence <CmmItem *> out;
   bool ends_with_jump = false;

   for (CmmItem * item = body->first; item != nullptr; item = item->next)
   {
      ends_with_jump = false;
      if (CmmSimpleDecl * d = item->toSimpleDecl ())
      {
         if (apply) out.add (item);
         declare (d);
         if (d->continue_block != nullptr)   // string a, b; - the other declarators
            for (CmmItem * c = d->continue_block->first; c != nullptr; c = c->next)
               if (CmmSimpleDecl * d2 = c->toSimpleDecl ())
                  declare (d2);
         continue;
      }
      if (CmmLabelStat * l = item->toLabelStat ())
      {
         label (l);
         if (apply) out.add (item);
         continue;
      }
      if (CmmGotoStat * g = item->toGotoStat ())
      {
         destroys (out, goto_mark (g), item);
         if (apply) out.add (item);
         ends_with_jump = true;
         continue;
      }
      if (CmmReturnStat * r = item->toReturnStat ())
      {
         if (r->return_expr != nullptr && live.size () > 0)
         {
            if (scalar_result (fn_result))
            {
               if (apply)
               {
                  out.add (return_with_value (r));   // the item is replaced by the block
                  ends_with_jump = true;
                  continue;
               }
            }
            else if (clean_result (fn_result))
            {
               if (apply)
               {
                  out.add (clean_return (r));   // the backend computes the value, then the cleanup
                  ends_with_jump = true;
                  continue;
               }
            }
            else failed = true;
         }
         destroys (out, 0, item);
         if (apply) out.add (item);
         ends_with_jump = true;
         continue;
      }
      if (item->toBreakStat () != nullptr)
      {
         destroys (out, break_marks.size () > 0 ? break_marks.last () : 0, item);
         if (apply) out.add (item);
         ends_with_jump = true;
         continue;
      }
      if (item->toContinueStat () != nullptr)
      {
         destroys (out, continue_marks.size () > 0 ? continue_marks.last () : 0, item);
         if (apply) out.add (item);
         ends_with_jump = true;
         continue;
      }
      statement (item);
      if (apply) out.add (item);
   }

   /* end of the block: its own managed variables, in reverse order */
   if (! ends_with_jump && apply)
   {
      for (int k = live.size () - 1; k >= mark; k --)
         out.add (destroy (live [k], body));
   }
   while (live.size () > mark) live.pop ();

   if (! apply) return;

   /* relink the list in the new order (link_item asserts that the links are clear) */
   body->first = nullptr;
   body->last = nullptr;
   for (int i = 0; i < out.size (); i ++)
   {
      CmmItem * item = out [i];
      item->prev = nullptr;
      item->next = nullptr;
      item->up = nullptr;
   }
   for (int i = 0; i < out.size (); i ++)
      body->add (out [i]);
}

/* a managed variable becomes alive (declaration in a block) */
void LifetimeLowering::declare (CmmSimpleDecl * d)
{
   if (! managed (d)) return;
   live.add (d);
}

/* for (T x = e; c; i) body with a managed x  =>  { T x = e; for (; c; i) body }
   (also for the other declarators: for (string a = "", b = ""; ...)); the statement
   lists are relinked, child statements replaced */
bool LifetimeLowering::head_managed (CmmSimpleDecl * d)
{
   if (managed (d)) return true;
   if (d->continue_block != nullptr)
      for (CmmItem * c = d->continue_block->first; c != nullptr; c = c->next)
         if (CmmSimpleDecl * d2 = c->toSimpleDecl ())
            if (managed (d2)) return true;
   return false;
}

/* { d; stat } - a new block with the declaration moved out of the head of stat */
CmmCompoundStat * LifetimeLowering::decl_block (CmmSimpleDecl * d, CmmItem * stat)
{
   d->prev = nullptr; d->next = nullptr; d->up = nullptr;
   CmmCompoundStat * wrap = wrap_statement (stat);
   CmmItem * first = wrap->body->first;   // stat
   wrap->body->first = nullptr;
   wrap->body->last = nullptr;
   first->prev = nullptr; first->next = nullptr; first->up = nullptr;
   wrap->body->add (d);
   wrap->body->add (first);
   return wrap;
}

/* the declared variable as the new condition (condition_value: CmmSimpleStat) */
CmmSimpleStat * LifetimeLowering::cond_use (CmmSimpleDecl * d)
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

CmmSimpleDecl * LifetimeLowering::cond_decl (CmmItem * cond)
{
   return cond != nullptr ? cond->toSimpleDecl () : nullptr;
}

CmmItem * LifetimeLowering::hoist_for (CmmItem * item)
{
   if (item == nullptr) return nullptr;
   if (CmmCompoundStat * c = item->toCompoundStat ())
      hoist_list (c->body);
   else if (CmmIfStat * s = item->toIfStat ())
   {
      s->then_stat = hoist_for (s->then_stat);
      s->else_stat = hoist_for (s->else_stat);
      if (CmmSimpleDecl * d = cond_decl (s->cond))
      {
         s->cond = cond_use (d);   // if (T * p = e) A else B  =>  { T * p = e; if (p) A else B }
         return decl_block (d, s);
      }
   }
   else if (CmmWhileStat * s = item->toWhileStat ())
   {
      s->body = hoist_for (s->body);
      if (CmmSimpleDecl * d = cond_decl (s->cond))
      {
         // while (T * p = e) S  =>  for (;;) { T * p = e; if (p) S else break; }
         CmmIfStat * test = new CmmIfStat;
         test->src_file = s->src_file; test->src_line = s->src_line; test->src_col = s->src_col;
         test->cond = cond_use (d);
         test->then_stat = s->body;
         s->body->prev = nullptr; s->body->next = nullptr; s->body->up = nullptr;
         CmmBreakStat * brk = new CmmBreakStat;
         brk->src_file = s->src_file; brk->src_line = s->src_line; brk->src_col = s->src_col;
         test->else_stat = brk;
         CmmForStat * loop_stat = new CmmForStat;
         loop_stat->src_file = s->src_file; loop_stat->src_line = s->src_line; loop_stat->src_col = s->src_col;
         loop_stat->body = decl_block (d, test);
         return loop_stat;
      }
   }
   else if (CmmDoStat * s = item->toDoStat ())
      s->body = hoist_for (s->body);
   else if (CmmSwitchStat * s = item->toSwitchStat ())
   {
      s->body = hoist_for (s->body);
      if (CmmSimpleDecl * d = cond_decl (s->cond))
      {
         s->cond = cond_use (d);   // switch (int k = e) S  =>  { int k = e; switch (k) S }
         return decl_block (d, s);
      }
   }
   else if (CmmForStat * s = item->toForStat ())
   {
      s->body = hoist_for (s->body);
      if (s->iter_expr != nullptr)
      {
         // for (T x : s) rewrote range_lower (cmm-classes.cc) before parsing - a class
         // with size () and operator [] (Sequence from lib/cmm-containers.h)
         error ("Range for is supported only for a variable of type Sequence",
                recallFileName (s->src_file), s->src_line, s->src_col);
         return s;
      }
      CmmSimpleDecl * d = s->iter_expr == nullptr && s->from_expr != nullptr ? s->from_expr->toSimpleDecl () : nullptr;
      if (d != nullptr && head_managed (d))
      {
         s->from_expr = nullptr;
         return decl_block (d, s);
      }
   }
   return item;
}

void LifetimeLowering::hoist_list (CmmItemSect * body)
{
   if (body == nullptr) return;
   Sequence <CmmItem *> items;
   bool changed = false;
   for (CmmItem * item = body->first; item != nullptr; item = item->next)
      items.add (item);
   for (int i = 0; i < items.size (); i ++)
   {
      CmmItem * r = hoist_for (items [i]);
      if (r != items [i]) { items [i] = r; changed = true; }
   }
   if (! changed) return;
   body->first = nullptr;
   body->last = nullptr;
   for (int i = 0; i < items.size (); i ++)
   {
      items [i]->prev = nullptr;
      items [i]->next = nullptr;
      items [i]->up = nullptr;
   }
   for (int i = 0; i < items.size (); i ++)
      body->add (items [i]);
}

/* label: the managed variables alive there (first walk) */
void LifetimeLowering::label (CmmLabelStat * l)
{
   if (apply) return;
   string name = get_simple_name (l->inner_expr);
   LabelLive * s = new LabelLive;
   for (int i = 0; i < live.size (); i ++)
      s->vars.add (live [i]);
   label_live.store (name, s);
}

/* goto: the variables alive at the goto and not at the label are destroyed
   (from the first difference of the two lists); a jump into the scope of a managed
   variable is an error */
int LifetimeLowering::goto_mark (CmmGotoStat * g)
{
   string name = g->goto_lab;
   if (! label_live.contains (name)) return live.size ();   // unknown label: the backend reports it
   LabelLive * target = label_live.get (name);
   int k = 0;
   while (k < live.size () && k < target->vars.size () && live [k] == target->vars [k]) k ++;
   if (k < target->vars.size () && apply)   // apply: every label is known (also after the goto)
      error ("goto " + name + " jumps over the declaration of " + target->vars [k]->item_name + " (a variable with a destructor)",
             recallFileName (g->src_file), g->src_line, g->src_col);
   return k;
}

/* statement that is not a jump and not a declaration: visit its nested statements */
void LifetimeLowering::statement (CmmItem * item)
{
   if (CmmCompoundStat * c = item->toCompoundStat ())
      block (c->body);
   else if (CmmIfStat * s = item->toIfStat ())
   {
      child (s->then_stat);
      child (s->else_stat);
   }
   else if (CmmWhileStat * s = item->toWhileStat ())
   {
      loop (s->body);
   }
   else if (CmmDoStat * s = item->toDoStat ())
      loop (s->body);
   else if (CmmForStat * s = item->toForStat ())
      loop (s->body);   // for (T x : s) is already an index loop (range_lower)
   else if (CmmSwitchStat * s = item->toSwitchStat ())
   {
      break_marks.add (live.size ());
      child (s->body);
      break_marks.pop ();
   }
}

/* { item } as a new block (apply only) */
CmmCompoundStat * LifetimeLowering::wrap_statement (CmmItem * item)
{
   CmmCompoundStat * wrap = new CmmCompoundStat;
   wrap->src_file = item->src_file;
   wrap->src_line = item->src_line;
   wrap->src_col = item->src_col;
   wrap->body = new CmmItemSect;
   wrap->body->src_file = item->src_file;
   wrap->body->src_line = item->src_line;
   wrap->body->src_col = item->src_col;
   item->prev = nullptr;
   item->next = nullptr;
   item->up = nullptr;
   wrap->body->add (item);
   return wrap;
}

void LifetimeLowering::loop (CmmItem * & body)
{
   break_marks.add (live.size ());
   continue_marks.add (live.size ());
   child (body);
   break_marks.pop ();
   continue_marks.pop ();
}

/* a child statement of if / loop / switch: a block, a jump (wrapped in a block
   when it has destructors to run), or a nested statement */
void LifetimeLowering::child (CmmItem * & slot)
{
   if (slot == nullptr) return;
   if (CmmCompoundStat * c = slot->toCompoundStat ())
   {
      block (c->body);
      return;
   }
   bool jump = slot->toReturnStat () != nullptr || slot->toBreakStat () != nullptr
            || slot->toContinueStat () != nullptr || slot->toGotoStat () != nullptr;
   if (! jump)
   {
      statement (slot);
      return;
   }
   if (! apply)
   {
      if (CmmGotoStat * g = slot->toGotoStat ()) goto_mark (g);   // check: jump into a scope
      return;
   }
   /* wrap the jump: { destructors; jump } */
   CmmCompoundStat * wrap = new CmmCompoundStat;
   wrap->src_file = slot->src_file;
   wrap->src_line = slot->src_line;
   wrap->src_col = slot->src_col;
   wrap->body = new CmmItemSect;
   wrap->body->src_file = slot->src_file;
   wrap->body->src_line = slot->src_line;
   wrap->body->src_col = slot->src_col;
   CmmItem * jump_item = slot;
   jump_item->prev = nullptr;
   jump_item->next = nullptr;
   jump_item->up = nullptr;
   wrap->body->add (jump_item);
   block (wrap->body);
   slot = wrap;
}

/* parameter passed by value that the callee owns (the backends copy it and destroy it):
   an object with a destructor (not a C++ class); strings are borrowed */
bool LifetimeLowering::managed_param (CmmSimpleDecl * p)
{
   if (p->item_name == "" || is_ref_decl (p)) return false;
   CmmType * t = p->item_type;
   if (t == nullptr || is_pointer_type (t) || is_array_type (t)) return false;
   CmmClass * cls = class_of_type (t);
   if (cls == nullptr || is_cpp_class (cls)) return false;
   return needs_dtor (cls);
}

/* function or method body: first check, then apply. The parameters are the outermost
   managed variables: they are destroyed at the end of the body and before returns. */
void LifetimeLowering::function (CmmSimpleDecl * f)
{
   if (f->body == nullptr) return;
   fn_result = decl_result_type (f);
   Sequence <CmmSimpleDecl *> params;
   bool vararg = false;
   param_list (f, params, vararg);
   Sequence <CmmSimpleDecl *> owned;
   for (int i = 0; i < params.size (); i ++)
      if (managed_param (params [i])) owned.add (params [i]);
   hoist_list (f->body->body);   // for (string s = ...; ...) => { string s = ...; for (; ...) }
   apply = false;
   failed = false;
   live.clear ();
   break_marks.clear ();
   continue_marks.clear ();
   for (int i = 0; i < owned.size (); i ++) live.add (owned [i]);
   block (f->body->body, 0);
   if (failed) return;

   apply = true;
   live.clear ();
   break_marks.clear ();
   continue_marks.clear ();
   for (int i = 0; i < owned.size (); i ++)
      live.add (owned [i]);
   block (f->body->body, 0);
}


/* ---------------------------------------------------------------------- */

/* top level: functions, methods of classes, members of namespaces */
static void lower_items (CmmItemSect * list, LifetimeLowering & pass)
{
   if (list == nullptr) return;
   for (CmmItem * item = list->first; item != nullptr; item = item->next)
   {
      if (CmmSimpleDecl * d = item->toSimpleDecl ())
         pass.function (d);
      else if (CmmClass * c = item->toClass ())
         lower_items (c->members, pass);
      else if (CmmNamespace * ns = item->toNamespace ())
         lower_items (ns->members, pass);
      else if (CmmExtern * ext = item->toExtern ())
      {
         // extern "C" { ... } and extern "C" int main (...) { ... }
         lower_items (ext->members, pass);
         if (ext->inner_declaration != nullptr)
            if (CmmSimpleDecl * d = ext->inner_declaration->toSimpleDecl ())
               pass.function (d);
            else if (CmmClass * c = ext->inner_declaration->toClass ())
               lower_items (c->members, pass);
      }
   }
}

void lower_lifetime (CmmItemSect * list, bool clean_returns)
{
   LifetimeLowering pass;
   pass.clean_returns = clean_returns;
   lower_items (list, pass);
}

/* ======================================================================

   c ? A : B s hodnotou tridy C-- (docs/refactoring.md R9, krok 2): kazda vetev je nova
   hodnota (C++: prvalue - konstruktor T (x), vysledek funkce, kopie promenne), vznikne jen
   vyhodnocena vetev. V nepodminene casti prikazu (vyraz, deklarace, return, podminka if
   a switch; ne prava strana && || a vetve ?:, ne podminky cyklu) se vyraz nahradi skrytou
   promennou:
      S [c ? A : B]   =>   T cm_qN;   (temp_storage: vynulovane misto, bez konstruktoru)
                           if (c) init (cm_qN, A); else init (cm_qN, B);   (CmmTempInitStat)
                           S [cm_qN]
   init inicializuje promennou jako T cm_qN = A; (konstruktor T (x), kopie l-hodnoty,
   prevzeti vysledku funkce). cm_qN rusi lower_lifetime jako ostatni lokalni promenne.
   Vnorene c2 ? X : Y ve vetvi se prepisi uvnitr vetve. Kdyz jsou obe vetve l-hodnoty
   (c ? a : b), vyraz zustava (C++: l-hodnota, bez kopie).
   cmm_main.cc (i qview): po semantickych pruchodech, pred lower_lifetime.

   ====================================================================== */

class CondTemps
{
public:
   int counter;
   CondTemps () : counter (0) { }

   static void place (CmmBasic * node, CmmBasic * from)
   {
      node->src_file = from->src_file; node->src_line = from->src_line; node->src_col = from->src_col;
   }

   /* trida C-- hodnoty ?: (ne trida C++, ne vestaveny string, ne ukazatel ani reference) */
   static CmmClass * cond_class (CmmExpr * e)
   {
      if (e == nullptr || e->kind != condExpr || e->item_type == nullptr) return nullptr;
      if (is_pointer_type (e->item_type) || e->item_type->toReferenceDeclarator () != nullptr) return nullptr;
      CmmClass * cls = class_of_type (e->item_type);
      if (cls == nullptr || is_cpp_class (cls)) return nullptr;
      CmmAssignmentExpr * a = e->toAssignmentExpr ();
      if (a == nullptr || a->middle == nullptr || a->right == nullptr) return nullptr;
      if (is_lvalue_expr (a->middle) && is_lvalue_expr (a->right)) return nullptr;   // l-hodnota
      return cls;
   }

   CmmSimpleDecl * new_decl (CmmClass * cls, string name, CmmBasic * where)
   {
      CmmSimpleDecl * d = new CmmSimpleDecl;
      d->item_name = name;
      d->item_type = cls;
      place (d, where);
      CmmSimpleName * ts = new CmmSimpleName;
      ts->id = cls->item_name;
      ts->item_decl = cls;
      ts->item_type = cls;
      ts->type_flag = true;
      place (ts, where);
      d->type_spec = ts;
      CmmBasicDeclarator * bd = new CmmBasicDeclarator;
      CmmSimpleName * qn = new CmmSimpleName;
      qn->id = name;
      bd->qual_name = qn;
      d->declarator = bd;
      return d;
   }

   /* T a [] = { x, y }; (trida C-- s konstruktorem nebo destruktorem): velikost pole ze
      seznamu, misto bez konstruktoru (temp_storage), prvky inicializuje elem_init (T a [0] = x;)
      tam, kde se promenna inicializuje (u staticke pri prvnim pruchodu) */
   void object_array (CmmSimpleDecl * d)
   {
      if (d->init == nullptr || d->init->value == nullptr) return;
      CmmInitList * list = d->init->value->toInitList ();
      if (list == nullptr || is_ref_decl (d)) return;
      CmmExpr * lim = nullptr;
      CmmClass * cls = class_of_array (d->item_type, lim);
      // a class of a library header: only the size of T a [] = { T (1, 2), T (3, 4) }; is filled
      // in (static const QPoint pts [] = { QPoint (1, 9), ... }; the elements are made by the
      // generator - static_object_array, global_arrays)
      if (cls != nullptr && is_cpp_class (cls) && lim == nullptr && cmm_lib_main != "" && list->first != nullptr)
      {
         int cnt = 0;
         for (CmmInitItem * it = list->first; it != nullptr; it = it->next) cnt ++;
         CmmIntValue * k = new CmmIntValue;
         k->kind = intValue;
         k->value = IntToStr (cnt);
         place (k, d);
         if (CmmArrayDeclarator * a = strip_ref (d->item_type)->toArrayDeclarator ()) a->lim = k;
         for (CmmDeclarator * dc = d->declarator; dc != nullptr; dc = dc->inner_declarator)
            if (CmmArrayDeclarator * a = dc->toArrayDeclarator ())
               if (a->lim == nullptr) { a->lim = k; break; }
         return;
      }
      if (cls == nullptr || is_cpp_class (cls) || ! (needs_ctor (cls) || needs_dtor (cls))) return;
      int n = 0;
      for (CmmInitItem * it = list->first; it != nullptr; it = it->next) n ++;
      if (lim == nullptr)
      {
         CmmIntValue * k = new CmmIntValue;
         k->kind = intValue;
         k->value = IntToStr (n);
         place (k, d);
         if (CmmArrayDeclarator * a = strip_ref (d->item_type)->toArrayDeclarator ()) a->lim = k;
         for (CmmDeclarator * dc = d->declarator; dc != nullptr; dc = dc->inner_declarator)
            if (CmmArrayDeclarator * a = dc->toArrayDeclarator ())
               if (a->lim == nullptr) { a->lim = k; break; }
      }
      d->temp_storage = true;
      d->elem_init = new CmmItemSect;
      place (d->elem_init, d);
      int i = 0;
      for (CmmInitItem * it = list->first; it != nullptr; it = it->next, i ++)
         if (CmmInitSimple * si = it->toInitSimple ())
            if (si->inner_expr != nullptr)
            {
               CmmItem * t = init (d, cls, si->inner_expr);
               t->toTempInitStat ()->elem = i + 1;
               d->elem_init->add (lower_temps_stat (t));
            }
      d->init = nullptr;
   }

   /* init (var, value): T var = value; - konstruktor T (x) a kopie promenne s uzivatelskym
      kopirovacim konstruktorem jako T var (args), jinak inicializace hodnotou */
   CmmItem * init (CmmSimpleDecl * var, CmmClass * cls, CmmExpr * value)
   {
      CmmSimpleDecl * from = new_decl (cls, var->item_name, value);
      CmmExpr * v = value;
      while (v->kind == subexprExpr && v->toSubexprExpr ()->param != nullptr) v = v->toSubexprExpr ()->param;
      CmmCallExpr * call = v->toCallExpr ();
      if (call != nullptr && call->left != nullptr && call->left->item_decl != nullptr &&
          call->left->item_decl->toClass () != nullptr)
      {
         if (call->param_list != nullptr)   // T (args) - docasny objekt
            for (CmmItem * a = call->param_list->first; a != nullptr; a = a->next)
               if (CmmExpr * x = a->toExpr ()) from->construction_list.add (x);
      }
      else if (class_of_type (v->item_type) != nullptr && is_lvalue_expr (v) && user_copy_ctor (cls) != nullptr)
         from->construction_list.add (v);   // T var (name) - kopirovaci konstruktor
      else if (v->item_type == nullptr || class_of_type (v->item_type) == nullptr || is_pointer_type (v->item_type))
         from->construction_list.add (v);   // c ? "text" : name - prevodni konstruktor
      else
      {
         CmmInitSimple * is = new CmmInitSimple;
         is->inner_expr = v;
         place (is, value);
         CmmInitializer * ini = new CmmInitializer;
         ini->value = is;
         place (ini, value);
         from->init = ini;
      }
      CmmTempInitStat * t = new CmmTempInitStat;
      t->var = var;
      t->from = from;
      place (t, value);
      return t;
   }

   /* vetev: nove prikazy (vnorene ?:) a init - jeden prikaz nebo blok */
   CmmItem * branch (CmmSimpleDecl * var, CmmClass * cls, CmmExpr * value)
   {
      Sequence <CmmItem *> out;
      CmmExpr * v = expr (value, out);
      CmmItem * ini = lower_temps_stat (init (var, cls, v));   // f (T (1)) ve vetvi
      if (out.size () == 0) return ini;
      CmmCompoundStat * block = new CmmCompoundStat;
      place (block, value);
      block->body = new CmmItemSect;
      for (int i = 0; i < out.size (); i++) block->body->add (out [i]);
      block->body->add (ini);
      return block;
   }

   /* vyraz v nepodminene casti prikazu: prikazy pred prikaz do out, vraci nahradu */
   CmmExpr * expr (CmmExpr * e, Sequence <CmmItem *> & out)
   {
      if (e == nullptr) return e;
      if (CmmCallExpr * call = e->toCallExpr ())
      {
         call->left = expr (call->left, out);
         list (call->param_list, out);
         return e;
      }
      if (CmmIndexExpr * ix = e->toIndexExpr ())
      {
         ix->left = expr (ix->left, out);
         list (ix->param_list, out);
         return e;
      }
      if (CmmAccessExpr * acc = e->toAccessExpr ())
      {
         acc->left = expr (acc->left, out);
         return e;
      }
      if (CmmSubexprExpr * sub = e->toSubexprExpr ())
      {
         sub->param = expr (sub->param, out);
         return e;
      }
      if (CmmCastExpr * c = e->toCastExpr ())
      {
         c->right = expr (c->right, out);
         return e;
      }
      if (e->kind == sizeofExpr || e->kind == newExpr || e->kind == deleteExpr || e->kind == modernCastExpr)
         return e;
      if (CmmUnaryExpr * u = e->toUnaryExpr ())
      {
         u->param = expr (u->param, out);
         return e;
      }
      if (e->kind == condExpr)
      {
         CmmAssignmentExpr * a = e->toAssignmentExpr ();
         if (a == nullptr) return e;
         a->left = expr (a->left, out);   // podminka se vyhodnoti vzdy
         CmmClass * cls = cond_class (e);
         if (cls == nullptr)
         {
            // jiny typ (ukazatel, cislo) s docasnym objektem tridy C-- ve vetvi:
            // X cm_qN; if (c) { cm_qN = A; } else { cm_qN = B; }
            if (e->item_type == nullptr || (! has_class_temps (a->middle) && ! has_class_temps (a->right)))
               return e;
            counter ++;
            CmmSimpleDecl * var = typed_decl ("cm_q" + IntToStr (counter), strip_type (e->item_type), e);
            if (var == nullptr) return e;
            out.add (var);
            CmmIfStat * test = new CmmIfStat;
            place (test, e);
            CmmSimpleStat * cs = new CmmSimpleStat;
            cs->inner_expr = a->left;
            place (cs, e);
            test->cond = cs;
            test->then_stat = value_branch (var, a->middle);
            test->else_stat = value_branch (var, a->right);
            out.add (test);
            return use (var, e);
         }
         counter ++;
         string name = "cm_q" + IntToStr (counter);
         CmmSimpleDecl * var = new_decl (cls, name, e);
         var->temp_storage = true;
         out.add (var);
         CmmIfStat * test = new CmmIfStat;
         place (test, e);
         CmmSimpleStat * cs = new CmmSimpleStat;
         cs->inner_expr = a->left;
         place (cs, e);
         test->cond = cs;
         test->then_stat = branch (var, cls, a->middle);
         test->else_stat = branch (var, cls, a->right);
         out.add (test);
         CmmSimpleName * n = new CmmSimpleName;
         n->id = name;
         n->item_decl = var;
         n->item_type = cls;
         place (n, e);
         return n;
      }
      if ((e->kind == logAndExpr || e->kind == logOrExpr) && e->toBinaryExpr () != nullptr &&
          has_class_temps (e->toBinaryExpr ()->right))
         return lazy_bool (e->toBinaryExpr (), out);
      if (CmmBinaryExpr * b = e->toBinaryExpr ())
      {
         b->left = expr (b->left, out);
         // prava strana && || se nemusi vyhodnotit; carka: poradi
         if (e->kind != logAndExpr && e->kind != logOrExpr && e->kind != commaExpr)
            b->right = expr (b->right, out);
         return e;
      }
      return e;
   }

   /* docasny objekt tridy C-- (T (x), c ? A : B) ve vyrazu */
   class FindTemps : public TreeIfc
   {
   public:
      bool found;
      FindTemps () : found (false) { }
      void add (string name, CmmBasic * value) override { visit (value); }
      void visit (CmmBasic * b)
      {
         if (b == nullptr || found) return;
         if (CmmExpr * e = b->toExpr ())
         {
            if (cond_class (e) != nullptr) { found = true; return; }
            if (CmmCallExpr * call = e->toCallExpr ())
            {
               CmmClass * cls = nullptr;
               if (call->left != nullptr && call->left->item_decl != nullptr && call->left->item_decl->toClass () != nullptr)
                  cls = call->left->item_decl->toClass ();   // T (x)
               else if (CmmSimpleDecl * f = called_decl (call))   // f (x) vracejici objekt hodnotou
                  if (! returns_ref (f) && ! is_pointer_type (decl_result_type (f)))
                     cls = class_of_type (decl_result_type (f));
               if (cls != nullptr && ! is_cpp_class (cls) && (needs_ctor (cls) || needs_dtor (cls)))
               {
                  found = true;
                  return;
               }
            }
         }
         b->subitems (this);
      }
   };

   static bool has_class_temps (CmmExpr * e)
   {
      FindTemps f;
      f.visit (e);
      return f.found;
   }

   CmmSimpleName * use (CmmSimpleDecl * d, CmmBasic * where)
   {
      CmmSimpleName * n = new CmmSimpleName;
      n->id = d->item_name;
      n->item_decl = d;
      n->item_type = d->item_type;
      place (n, where);
      return n;
   }

   CmmSimpleStat * assign (CmmSimpleDecl * d, CmmExpr * value, CmmBasic * where)
   {
      CmmAssignmentExpr * as = new CmmAssignmentExpr;
      as->kind = assignExpr;
      as->left = use (d, where);
      as->right = value;
      as->item_type = d->item_type;
      place (as, where);
      CmmSimpleStat * st = new CmmSimpleStat;
      st->inner_expr = as;
      place (st, where);
      return st;
   }

   /* podminka cyklu s docasnym objektem tridy C-- (vznika pri kazdem vyhodnoceni):
      { <docasne objekty>; if (c) body else break; } */
   CmmItem * loop_body (CmmExpr * c, CmmItem * body, CmmBasic * where)
   {
      CmmIfStat * test = new CmmIfStat;
      place (test, where);
      CmmSimpleStat * cs = new CmmSimpleStat;
      place (cs, where);
      Sequence <CmmItem *> out;
      cs->inner_expr = expr (c, out);
      test->cond = cs;
      CmmBreakStat * brk = new CmmBreakStat;
      place (brk, where);
      test->else_stat = brk;
      CmmItem * t = lower_temps_stat (test);   // T (x) v podmince: zrusi se hned po ni
      if (body != nullptr)
      {
         body->prev = nullptr; body->next = nullptr; body->up = nullptr;
      }
      test->then_stat = body;
      CmmCompoundStat * block = new CmmCompoundStat;
      place (block, where);
      block->body = new CmmItemSect;
      for (int i = 0; i < out.size (); i++) block->body->add (out [i]);
      block->body->add (t);
      return block;
   }

   /* vetev ?: jineho typu: { vnorene prikazy; var = value; } s docasnymi objekty */
   CmmItem * value_branch (CmmSimpleDecl * var, CmmExpr * value)
   {
      Sequence <CmmItem *> inner;
      CmmExpr * v = expr (value, inner);
      CmmCompoundStat * block = new CmmCompoundStat;
      place (block, value);
      block->body = new CmmItemSect;
      for (int i = 0; i < inner.size (); i++) block->body->add (inner [i]);
      block->body->add (assign (var, v, value));
      return lower_temps_stat (block);
   }

   /* a && b, a || b s docasnym objektem tridy C-- v b (vznikne jen pri vyhodnoceni b):
      bool cm_bN; if (a) { cm_bN = b; } else cm_bN = 0;  (||: if (a) cm_bN = 1; else { cm_bN = b; }) */
   CmmExpr * lazy_bool (CmmBinaryExpr * b, Sequence <CmmItem *> & out)
   {
      b->left = expr (b->left, out);
      counter ++;
      string name = "cm_b" + IntToStr (counter);
      CmmSimpleDecl * d = new CmmSimpleDecl;
      d->item_name = name;
      place (d, b);
      CmmSimpleType * bt = new CmmSimpleType;
      bt->kind = simpleType;
      bt->a_bool = true;
      d->type_spec = bt;
      d->item_type = bt;
      CmmBasicDeclarator * bd = new CmmBasicDeclarator;
      CmmSimpleName * qn = new CmmSimpleName;
      qn->id = name;
      bd->qual_name = qn;
      d->declarator = bd;
      out.add (d);

      // vetev s b: vnorene ?: a && uvnitr, docasne objekty T (x)
      Sequence <CmmItem *> inner;
      CmmExpr * r = expr (b->right, inner);
      CmmCompoundStat * eval = new CmmCompoundStat;
      place (eval, b);
      eval->body = new CmmItemSect;
      for (int i = 0; i < inner.size (); i++) eval->body->add (inner [i]);
      eval->body->add (assign (d, r, b));
      CmmItem * eval_stat = lower_temps_stat (eval);

      CmmIntValue * k = new CmmIntValue;
      k->kind = intValue;
      k->value = b->kind == logAndExpr ? "0" : "1";
      k->item_type = bt;
      place (k, b);
      CmmSimpleStat * fixed = assign (d, k, b);

      CmmIfStat * test = new CmmIfStat;
      place (test, b);
      CmmSimpleStat * cs = new CmmSimpleStat;
      cs->inner_expr = b->left;
      place (cs, b);
      test->cond = cs;
      test->then_stat = b->kind == logAndExpr ? eval_stat : (CmmItem *) fixed;
      test->else_stat = b->kind == logAndExpr ? (CmmItem *) fixed : eval_stat;
      out.add (test);
      return use (d, b);
   }

   void list (CmmItemSect * items, Sequence <CmmItem *> & out)
   {
      if (items == nullptr) return;
      for (CmmItem * a = items->first; a != nullptr; a = a->next)
         if (CmmExpr * x = a->toExpr ())
         {
            CmmExpr * y = expr (x, out);
            if (y != x)
            {
               x->insertBefore (y);
               x->remove ();
               a = y;
            }
         }
   }

   /* prikaz s: nove prikazy pred nej (v seznamu), jinak blok { nove; s } */
   CmmItem * stat (CmmItem * s, bool in_list)
   {
      if (s == nullptr) return s;
      Sequence <CmmItem *> out;
      if (CmmCompoundStat * c = s->toCompoundStat ())
      {
         block (c->body);
         return s;
      }
      if (CmmSimpleDecl * d = s->toSimpleDecl ())
      {
         if (d->is_function || d->body != nullptr) return s;
         object_array (d);
         if (CmmExpr * value = simple_init (d))
         {
            CmmExpr * nv = expr (value, out);
            if (nv != value) d->init->value->toInitSimple ()->inner_expr = nv;
         }
         for (int i = 0; i < d->construction_list.size (); i++)
         {
            CmmExpr * x = d->construction_list.get (i);
            CmmExpr * y = expr (x, out);
            if (y != x) d->construction_list.change (i, y);
         }
      }
      else if (CmmSimpleStat * ss = s->toSimpleStat ())
         ss->inner_expr = expr (ss->inner_expr, out);
      else if (CmmReturnStat * r = s->toReturnStat ())
         r->return_expr = expr (r->return_expr, out);
      else if (CmmIfStat * i = s->toIfStat ())
      {
         i->then_stat = stat (i->then_stat, false);
         i->else_stat = stat (i->else_stat, false);
         if (i->cond != nullptr)
            if (CmmSimpleStat * cs = i->cond->toSimpleStat ())
               cs->inner_expr = expr (cs->inner_expr, out);
      }
      else if (CmmSwitchStat * sw = s->toSwitchStat ())
      {
         sw->body = stat (sw->body, false);
         if (sw->cond != nullptr)
            if (CmmSimpleStat * cs = sw->cond->toSimpleStat ())
               cs->inner_expr = expr (cs->inner_expr, out);
      }
      else if (CmmWhileStat * w = s->toWhileStat ())
      {
         w->body = stat (w->body, false);
         CmmSimpleStat * cs = w->cond != nullptr ? w->cond->toSimpleStat () : nullptr;
         if (cs != nullptr && cs->inner_expr != nullptr && has_class_temps (cs->inner_expr))
         {
            // while (c) S => while (1) { <docasne objekty>; if (c) S else break; }
            w->body = loop_body (cs->inner_expr, w->body, s);
            CmmIntValue * one = new CmmIntValue;
            one->kind = intValue;
            one->value = "1";
            place (one, s);
            cs->inner_expr = one;
         }
      }
      else if (CmmDoStat * d = s->toDoStat ()) d->body = stat (d->body, false);
      else if (CmmForStat * f = s->toForStat ())
      {
         f->body = stat (f->body, false);
         if (f->cond_expr != nullptr && has_class_temps (f->cond_expr))
         {
            // for (i; c; k) S => for (i; ; k) { <docasne objekty>; if (c) S else break; }
            f->body = loop_body (f->cond_expr, f->body, s);
            f->cond_expr = nullptr;
         }
      }
      if (out.size () == 0) return s;
      if (in_list)
      {
         for (int i = 0; i < out.size (); i++) s->insertBefore (out [i]);
         return s;
      }
      CmmCompoundStat * block = new CmmCompoundStat;
      place (block, s);
      block->body = new CmmItemSect;
      for (int i = 0; i < out.size (); i++) block->body->add (out [i]);
      block->body->add (s);
      return block;
   }

   void block (CmmItemSect * items)
   {
      if (items == nullptr) return;
      for (CmmItem * s = items->first; s != nullptr; s = s->next)
         stat (s, true);
   }

   void items (CmmItemSect * list)
   {
      if (list == nullptr) return;
      for (CmmItem * item = list->first; item != nullptr; item = item->next)
      {
         if (CmmSimpleDecl * d = item->toSimpleDecl ())
         {
            if (d->body != nullptr)
               if (CmmCompoundStat * c = d->body->toCompoundStat ())
                  block (c->body);
         }
         else if (CmmClass * c = item->toClass ())
            items (c->members);
         else if (CmmNamespace * ns = item->toNamespace ())
            items (ns->members);
         else if (CmmExtern * ext = item->toExtern ())
         {
            if (ext->language == "C++" || ext->language == "\"C++\"") continue;
            items (ext->members);
            if (ext->inner_declaration != nullptr)
               if (CmmSimpleDecl * d = ext->inner_declaration->toSimpleDecl ())
                  if (d->body != nullptr)
                     if (CmmCompoundStat * c = d->body->toCompoundStat ())
                        block (c->body);
         }
      }
   }
};

void lower_cond_temps (CmmItemSect * list)
{
   CondTemps pass;
   pass.items (list);
}

CLOSE_NAMESPACE

// kate: indent-width 3; show-tabs true; replace-tabs true; remove-trailing-spaces all
