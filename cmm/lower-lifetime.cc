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
       before the jump; a goto forward waits for its label and gets its destructors when
       the label is read (one walk over a function, docs/single-pass.md S4); a goto that
       would jump over the declaration of a managed variable is an error (as in C++);
     - declarations in statement heads are moved into blocks (hoist_one, when the walk
       comes to the statement; docs/refactoring.md R3):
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

/* A temporary object of a part of an expression that is not always evaluated (a branch of
   c ? A : B, the right side of && and ||; CondTemps::defer below, docs/lifetime-lowering.md
   22): its place is declared before the whole statement and a hidden variable bool cm_fN
   says whether the object was made. The destruction of such a variable is
   if (cm_fN) destroy (var); (LifetimeLowering::destroy). */
static Dictionary <CmmSimpleDecl *, CmmSimpleDecl *> cond_flags;   // the object => its flag

/* A statement inside the statement that is lowered, put off until the head of that statement
   is done (LifetimeLowering::child, drain): the field it is in and the state it is lowered
   with - the variables alive there and the marks of the loops and switches around it.
   This is the order of the hooks of the parser (docs/lifetime-lowering.md 22.6): the head of
   if / while / for / switch is complete before the statement inside is read. */
class PendingChild
{
public:
   CmmItem * * loc;
   Sequence <CmmSimpleDecl *> live;
   Sequence <int> break_marks;
   Sequence <int> continue_marks;
};

/* managed variables alive at a label (a class, not Sequence in Dictionary) */
class LabelLive
{
public:
   Sequence <CmmSimpleDecl *> vars;
};

#include "lifetime-lowering.h"   // class LifetimeLowering

/* One walk of the lowering over a body (docs/options-and-classes-plan.md B3 step 3): the walk
   of the lifetime does the other parts of the lowering for a statement when it comes to it -
   for the expressions of the statement itself, not for the statements inside it (the branches
   of if, the body of a loop or of switch: the walk comes to them later). The parts are the
   classes of the passes that went over the whole body before.
   The statements inside are not there while the head of a statement is
   lowered (docs/lifetime-lowering.md 22.6: at the hook of the parser they are not read yet):
   slots_detach takes them out of their fields and writes the fields down, slots_attach puts
   them back - into the field the lowering moved the place to (lower_slot_moved: the body of
   while (T * p = e) S and of a loop with temporaries in its condition goes to the branch of
   a new if). LifetimeLowering::child knows a statement of the program by its field. */
static Sequence <CmmItem * *> slot_addr;
static Sequence <CmmItem *> slot_kid;
static Sequence <bool> slot_moved;
static int slot_from = 0;   // the start of the frame of the statement that is lowered now

/* (before each compilation: an error may leave the walk in the middle) */
void lower_originals_reset ()
{
   slot_addr.clear ();
   slot_kid.clear ();
   slot_moved.clear ();
   slot_from = 0;
}

static void slot_add (CmmItem * * field)
{
   slot_addr.add (field);
   slot_kid.add (* field);
   slot_moved.add (false);
   * field = nullptr;
}

/* a new frame: the statements inside item are taken out; gives the start of the frame before */
static int slots_detach (CmmItem * item)
{
   int save = slot_from;
   slot_from = slot_addr.size ();
   if (CmmIfStat * s = item->toIfStat ()) { slot_add (& s->then_stat); slot_add (& s->else_stat); }
   else if (CmmWhileStat * s = item->toWhileStat ()) slot_add (& s->body);
   else if (CmmDoStat * s = item->toDoStat ()) slot_add (& s->body);
   else if (CmmForStat * s = item->toForStat ()) slot_add (& s->body);
   else if (CmmSwitchStat * s = item->toSwitchStat ()) slot_add (& s->body);
   return save;
}

static void slots_attach (int save)
{
   for (int i = slot_from; i < slot_addr.size (); i ++)
   {
      CmmItem * kid = slot_kid [i];
      if (kid != nullptr && slot_moved [i])
      {
         kid->prev = nullptr; kid->next = nullptr; kid->up = nullptr;
      }
      * slot_addr [i] = kid;
   }
   while (slot_addr.size () > slot_from)
   {
      slot_addr.pop ();
      slot_kid.pop ();
      slot_moved.pop ();
   }
   slot_from = save;
}

static int slot_index (CmmItem * * field)
{
   for (int i = slot_addr.size () - 1; i >= slot_from; i --)
      if (slot_addr [i] == field) return i;
   return -1;
}

/* the place of a statement inside goes from one field to another */
static void lower_slot_moved (CmmItem * * from, CmmItem * * to)
{
   int i = slot_index (from);
   if (i < 0) return;
   slot_addr.change (i, to);
   slot_moved.change (i, true);
}

static CmmItem * cond_temps_stat (CmmItem * s, bool in_list);   // CondTemps, below
static void copy_decls (Sequence <CmmSimpleDecl *> & to, Sequence <CmmSimpleDecl *> & from);
static void copy_ints (Sequence <int> & to, Sequence <int> & from);

static int lifetime_ret_counter = 0;   // cm_retN numbered through the whole unit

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
   string name = "cm_ret" + IntToStr (++ lifetime_ret_counter);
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
   // (also a function with no result type - a constructor, a destructor: a return of a value
   //  is not valid there, and with it the lifetime needs no trial of the whole body first;
   //  the function is lowered statement by statement while it is read)
   return clean_returns;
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

CmmItem * LifetimeLowering::destroy (CmmSimpleDecl * var, CmmBasic * where)
{
   CmmDestroyStat * s = new CmmDestroyStat;
   s->var = var;
   s->src_file = where->src_file;
   s->src_line = where->src_line;
   s->src_col = where->src_col;
   inserted ++;
   if (cond_flags.contains (var))
   {
      // an object that may not have been made: if (cm_fN) destroy (var);
      CmmSimpleDecl * flag = cond_flags.get (var);
      CmmSimpleName * n = new CmmSimpleName;
      n->id = flag->item_name;
      n->item_decl = flag;
      n->item_type = flag->item_type;
      n->src_file = where->src_file; n->src_line = where->src_line; n->src_col = where->src_col;
      CmmSimpleStat * cs = new CmmSimpleStat;
      cs->inner_expr = n;
      cs->src_file = where->src_file; cs->src_line = where->src_line; cs->src_col = where->src_col;
      CmmIfStat * test = new CmmIfStat;
      test->src_file = where->src_file; test->src_line = where->src_line; test->src_col = where->src_col;
      test->cond = cs;
      test->then_stat = s;
      return test;
   }
   return s;
}

/* destructors for live [from .. end], innermost first, appended to out */
void LifetimeLowering::destroys (Sequence <CmmItem *> & out, int from, CmmBasic * where)
{
   if (! apply) return;
   for (int k = live.size () - 1; k >= from; k --)
      out.add (destroy (live [k], where));
}

/* the destructors for live [from .. end], innermost first, put before the statement at (in a
   list); apply only */
void LifetimeLowering::destroys_before (CmmItem * at, int from, CmmBasic * where)
{
   if (! apply) return;
   for (int k = live.size () - 1; k >= from; k --)
      at->insertBefore (destroy (live [k], where));
}

/* item, with a declaration in its head moved to a block (hoist_one), in its place in the list */
CmmItem * LifetimeLowering::hoist_in_list (CmmItemSect * body, CmmItem * item)
{
   CmmItem * before = item->prev;
   CmmItem * after = item->next;
   CmmItem * h = hoist_one (item);   // (clears the links of item when it goes into a new block)
   if (h == item) return item;
   h->prev = before;
   h->next = after;
   h->up = body;
   if (before == nullptr) body->first = h; else before->next = h;
   if (after == nullptr) body->last = h; else after->prev = h;
   return h;
}

/* the other parts of the lowering are done in this walk */
bool LifetimeLowering::own_parts (CmmItem * item)
{
   return with_ctors || with_cond;
}

/* the parts of the lowering before the lifetime for a statement in a list, in the order of the
   passes they were (the temporary objects, the constructors, then c ? A : B of a class): new
   statements go before it or a block takes its place; gives the last statement of what was
   made (item or the block). Each part takes what the part before it made as statements of
   the program. */
CmmItem * LifetimeLowering::parts_in_list (CmmItemSect * body, CmmItem * item)
{
   CmmItem * before = item->prev;
   CmmItem * last = item;
   if (with_ctors) last = lower_temps_item (item);
   if (with_ctors)
   {
      CmmItem * x = before == nullptr ? body->first : before->next;
      while (x != nullptr)
      {
         lower_ctors_stat (x, func, func_class);
         if (x == last) break;
         x = x->next;
      }
   }
   if (with_cond)
   {
      CmmItem * after = last->next;
      CmmItem * x = before == nullptr ? body->first : before->next;
      while (x != nullptr)
      {
         CmmItem * nx = x->next;
         bool end = x == last;
         cond_temps_stat (x, true);
         if (end) break;
         x = nx;
      }
      last = after == nullptr ? body->last : after->prev;   // (the release of temporaries after the statement)
   }
   return last;
}

/* The temporary objects of a declaration (docs/options-and-classes-plan.md B3 step 5):
      int x = f (T (1));   =>   T cm_tN (1); int x = f (cm_tN); destroy (cm_tN);
   The hidden variables the other parts put before the declaration item (from first) end with
   the declaration, as in C++ - not with the block. temps: those variables. Not for a
   reference (const T & r = T (1); the object lives as long as r) and not for a static
   variable (its value is computed once). */
void LifetimeLowering::decl_temps (CmmItem * first, CmmItem * item, Sequence <CmmSimpleDecl *> & temps)
{
   CmmSimpleDecl * d = item->toSimpleDecl ();
   if (d == nullptr || d->is_function || is_ref_decl (d) || is_static_decl (d)) return;
   if (d->continue_block != nullptr)
      for (CmmItem * c = d->continue_block->first; c != nullptr; c = c->next)
         if (CmmSimpleDecl * d2 = c->toSimpleDecl ())
            if (is_ref_decl (d2)) return;
   for (CmmItem * x = first; x != nullptr && x != item; x = x->next)
      if (CmmSimpleDecl * t = x->toSimpleDecl ())
         if (! t->is_function) temps.add (t);
}

/* after the walk over the declaration and what stands before it: the temporaries that are
   alive are destroyed right after the declaration, the last one first. An object with a flag
   (made in a part that is not always evaluated) is released by CondTemps already. */
void LifetimeLowering::decl_temps_end (CmmItem * item, Sequence <CmmSimpleDecl *> & temps)
{
   CmmItem * at = item;
   for (int k = live.size () - 1; k >= 0; k --)
   {
      CmmSimpleDecl * v = live [k];
      if (v == item || cond_flags.contains (v)) continue;
      bool found = false;
      for (int i = 0; i < temps.size () && ! found; i ++) found = temps [i] == v;
      if (! found) continue;
      if (apply)
      {
         CmmItem * ds = destroy (v, item);
         at->insertAfter (ds);
         at = ds;
      }
      for (int i = k; i + 1 < live.size (); i ++) live.change (i, live [i + 1]);
      live.pop ();
   }
}

/* the same for a statement that is not in a list (a branch, a body): gives the statement or a
   block in its place */
CmmItem * LifetimeLowering::parts_slot (CmmItem * item)
{
   if (with_ctors)
   {
      item = lower_temps_stat (item);
      lower_ctors_stat (item, func, func_class);
   }
   if (with_cond) item = cond_temps_stat (item, false);
   return item;
}

/* the lifetime for one statement of a list; true: the statement is a jump */
bool LifetimeLowering::one (CmmItemSect * body, CmmItem * item)
{
   bool ends_with_jump = false;
   if (apply) item = hoist_in_list (body, item);
   if (CmmSimpleDecl * d = item->toSimpleDecl ())
   {
      declare (d);
      if (d->continue_block != nullptr)   // string a, b; - the other declarators
         for (CmmItem * c = d->continue_block->first; c != nullptr; c = c->next)
            if (CmmSimpleDecl * d2 = c->toSimpleDecl ())
               declare (d2);
   }
   else if (CmmLabelStat * l = item->toLabelStat ())
      label (l);
   else if (item->toCaseStat () != nullptr || item->kind == defaultStat)
   {
      /* case / default: a hidden variable of c ? A : B (CondTemps: T cm_qN; before the statement,
         in the list of the switch) made since the label before ends here - the switch jumps
         over its declaration to this label, and a return or the end of the list after it
         would destroy an object that was never made (sem_code of sem-types.cc, compiled by
         cmm, did so in the branch default). A program cannot declare such a variable itself
         (a jump over an initialization). After a statement that does not jump the variable
         is destroyed before the label. */
      // (the statement before: a jump, or a block that ends with one - { T cm_ret = ...; return cm_ret; })
      CmmItem * before = item->prev;
      for (int guard = 0; before != nullptr && before->toCompoundStat () != nullptr && guard < 20; guard ++)
      {
         CmmItemSect * inner = before->toCompoundStat ()->body;
         before = inner != nullptr ? inner->last : nullptr;
      }
      bool jumped = before != nullptr && (before->toReturnStat () != nullptr || before->toBreakStat () != nullptr ||
                                          before->toContinueStat () != nullptr || before->toGotoStat () != nullptr);
      while (live.size () > 0 && live.last ()->temp_storage && live.last ()->up == body)
      {
         if (apply && ! jumped) item->insertBefore (destroy (live.last (), item));
         live.pop ();
      }
   }
   else if (CmmGotoStat * g = item->toGotoStat ())
   {
      destroys_before (item, goto_mark (g), item);
      ends_with_jump = true;
   }
   else if (CmmReturnStat * r = item->toReturnStat ())
   {
      if (with_life) return_moved (r);
      // return s; of a local variable: it is not destroyed on this way out (return_named)
      int named = with_life ? return_named (r) : -1;
      CmmSimpleDecl * named_decl = nullptr;
      if (named >= 0)
      {
         named_decl = live [named];
         for (int k = named; k + 1 < live.size (); k ++) live.change (k, live [k + 1]);
         live.pop ();
         if (apply) mark_moved_return (r->return_expr);
      }
      CmmItem * repl = nullptr;   // the statement in the place of the return
      if (r->return_expr != nullptr && live.size () > 0)
      {
         if (scalar_result (fn_result))
         {
            if (apply) repl = return_with_value (r);
         }
         else if (clean_result (fn_result))
         {
            if (apply) repl = clean_return (r);   // the backend computes the value, then the cleanup
         }
         else failed = true;
      }
      if (repl != nullptr)
      {
         item->insertBefore (repl);
         item->remove ();
      }
      else destroys_before (item, 0, item);
      if (named_decl != nullptr)
      {
         // (the variable is alive on the other ways out of its block)
         live.add (named_decl);
         for (int k = live.size () - 1; k > named; k --) live.change (k, live [k - 1]);
         live.change (named, named_decl);
      }
      ends_with_jump = true;
   }
   else if (item->toBreakStat () != nullptr)
   {
      destroys_before (item, break_marks.size () > 0 ? break_marks.last () : 0, item);
      ends_with_jump = true;
   }
   else if (item->toContinueStat () != nullptr)
   {
      destroys_before (item, continue_marks.size () > 0 ? continue_marks.last () : 0, item);
      ends_with_jump = true;
   }
   else statement (item);
   return ends_with_jump;
}

/* return T (a); - the temporary object is a hidden variable declared right before the return
   (TempObjects: { T cm_tN (a); return cm_tN; }). It is the result of the function: C++ makes
   the object in the result, so there is no copy and no destructor. The variable is marked
   (moved_result: the generators move it into the result) and is not destroyed. Only a class
   of C--, the class of the result. */
void LifetimeLowering::return_moved (CmmReturnStat * r)
{
   CmmExpr * e = r->return_expr;
   while (e != nullptr && e->kind == subexprExpr) e = e->toSubexprExpr ()->param;
   if (e == nullptr || e->kind != simpleName || e->item_decl == nullptr) return;
   CmmSimpleDecl * d = e->item_decl->toSimpleDecl ();
   if (d == nullptr || r->prev != d || d->item_name.substr (0, 4) != "cm_t" || d->temp_storage || d->init != nullptr) return;
   if (cond_flags.contains (d) || is_ref_decl (d)) return;
   CmmType * t = d->item_type;
   if (t == nullptr || fn_result == nullptr || is_pointer_type (t) || is_array_type (t)) return;
   if (fn_result->toReferenceDeclarator () != nullptr || is_pointer_type (fn_result) || is_array_type (fn_result)) return;
   CmmClass * cls = class_of_type (t);
   if (cls == nullptr || is_cpp_class (cls) || complete_class (cls) != complete_class (class_of_type (fn_result))) return;
   d->moved_result = true;
   for (int i = live.size () - 1; i >= 0; i --)
      if (live [i] == d)
      {
         for (int k = i; k + 1 < live.size (); k ++) live.change (k, live [k + 1]);
         live.pop ();
         break;
      }
}

/* return s; with a local variable of the function that is an object of the class of the result:
   C++ may make the variable in the place of the result (the named return value optimization;
   g++ does) - no copy constructor and no destructor of the variable on this way out. Here
   the bytes of the variable are moved into the result, as those of the hidden variable of
   return T (a); (the generators: moved_result_decl), and the variable is left out of the
   destructors of this return. On the other ways out of its block it is destroyed as before.
   Not a parameter (C++ does not allow it), not a variable that may not have been made.
   The result: the index of the variable in live, or -1. */
int LifetimeLowering::return_named (CmmReturnStat * r)
{
   CmmExpr * e = r->return_expr;
   while (e != nullptr && e->kind == subexprExpr) e = e->toSubexprExpr ()->param;
   if (e == nullptr || e->kind != simpleName || e->item_decl == nullptr) return -1;
   CmmSimpleDecl * d = e->item_decl->toSimpleDecl ();
   if (d == nullptr || d->moved_result || d->temp_storage || cond_flags.contains (d) || is_ref_decl (d)) return -1;
   CmmType * t = d->item_type;
   if (t == nullptr || fn_result == nullptr || is_pointer_type (t) || is_array_type (t)) return -1;
   if (fn_result->toReferenceDeclarator () != nullptr || is_pointer_type (fn_result) || is_array_type (fn_result)) return -1;
   CmmClass * cls = class_of_type (t);
   // (a class of C++, std::string f () { std::string s; ...; return s; }: only for a generator
   //  that makes the variable in the place of the result or copies and destroys it itself)
   if (cls == nullptr || (is_cpp_class (cls) && ! cmm_sw.named_cpp_return) || complete_class (cls) != complete_class (class_of_type (fn_result))) return -1;
   for (int i = 0; i < owned.size (); i ++)
      if (owned [i] == d) return -1;
   for (int i = live.size () - 1; i >= 0; i --)
      if (live [i] == d) return i;
   return -1;
}

/* one statement of a statement list with all that is inside it; the result is the statement
   of the list to go on with (the other parts of the lowering put new statements before the
   statement or a block in its place). block_jump: the statement was a jump */
CmmItem * LifetimeLowering::block_item (CmmItemSect * body, CmmItem * item)
{
   CmmItem * next = item->next;
   int put_off = pending.size ();
   if (raw || item->toCompoundStat () != nullptr)
   {
      // a statement the lowering made; a block (it has no expressions of its own, its
      // statements are lowered one by one)
      block_jump = one (body, item);
   }
   else
   {
      // a statement of the program: its head, without the statements inside it (slots_detach).
      // The other parts of the lowering put new statements before it or a block in its
      // place; the walk goes over what they made (raw: only the lifetime) and writes down
      // the places of the statements inside (child), which are lowered after it (drain)
      CmmItem * before = item->prev;
      int frame = slots_detach (item);
      CmmItem * last = own_parts (item) ? parts_in_list (body, item) : item;
      next = last->next;
      bool s_raw = raw;
      raw = true;
      CmmItem * x = before == nullptr ? body->first : before->next;
      Sequence <CmmSimpleDecl *> temps;
      decl_temps (x, item, temps);
      bool jump = false;
      while (x != nullptr)
      {
         CmmItem * nx = x->next;
         bool end = x == last;
         jump = one (body, x);
         if (end) break;
         x = nx;
      }
      if (temps.size () > 0) decl_temps_end (item, temps);
      raw = s_raw;
      slots_attach (frame);
      drain (put_off);   // the statements inside item, now that its head is done and they are back
      block_jump = jump;   // (set after drain: the statements inside have lists of their own)
   }
   return next;
}

/* the head of a statement that is not in its list yet (the hook of the parser after its head,
   lower-lifetime.cc stream_head): it is alone in the list body and the statements inside it
   are not read. As block_item; moved: the fields the statements inside go to, the places the
   lowering asked for stay in pending. The result: the statement was a jump */
bool LifetimeLowering::head_in_list (CmmItemSect * body, CmmItem * item, Sequence <CmmItem * *> & moved)
{
   int frame = slots_detach (item);
   CmmItem * last = own_parts (item) ? parts_in_list (body, item) : item;
   bool s_raw = raw;
   raw = true;
   CmmItem * x = body->first;
   Sequence <CmmSimpleDecl *> temps;
   decl_temps (x, item, temps);
   bool jump = false;
   while (x != nullptr)
   {
      CmmItem * nx = x->next;
      bool end = x == last;
      jump = one (body, x);
      if (end) break;
      x = nx;
   }
   if (temps.size () > 0) decl_temps_end (item, temps);
   raw = s_raw;
   for (int i = slot_from; i < slot_addr.size (); i ++) moved.add (slot_addr [i]);
   slots_attach (frame);
   return jump;
}

/* the same for a statement that is going to be a statement inside another one (child_now);
   the result stands for it in the field */
CmmItem * LifetimeLowering::head_in_slot (CmmItem * item, Sequence <CmmItem * *> & moved)
{
   bool s_raw = raw;
   raw = false;
   CmmItem * slot = item;
   int frame = slots_detach (slot);
   if (own_parts (slot)) slot = parts_slot (slot);
   raw = true;
   child_life (slot);
   raw = s_raw;
   for (int i = slot_from; i < slot_addr.size (); i ++) moved.add (slot_addr [i]);
   slots_attach (frame);
   return slot;
}

/* the end of a statement list: its own managed variables, in reverse order (mark: the number
   of the variables that were alive before it; jump: its last statement was a jump) */
void LifetimeLowering::block_end (CmmItemSect * body, int mark, bool jump)
{
   if (! jump && apply)
   {
      for (int k = live.size () - 1; k >= mark; k --)
         body->add (destroy (live [k], body));
   }
   while (live.size () > mark) live.pop ();
}

/* a statement list (block body): one walk (docs/single-pass.md S4) - the statements are taken
   in the order of the text and the list is changed in place, nothing of the function is
   read ahead (a goto forward: goto_mark, label). The body of a function that is lowered while
   it is read (stream_*) is given statement by statement, by the same two pieces */
void LifetimeLowering::block (CmmItemSect * body, int base)
{
   if (body == nullptr) return;
   int mark = base >= 0 ? base : live.size ();   // base: 0 for the function body (parameters)
   bool ends_with_jump = false;

   CmmItem * item = body->first;
   while (item != nullptr)
   {
      item = block_item (body, item);
      ends_with_jump = block_jump;
   }
   block_end (body, mark, ends_with_jump);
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

/* one statement: the declaration of its head goes to a block around it (the statements inside
   are not looked at); gives the statement, or the block in its place */
CmmItem * LifetimeLowering::hoist_one (CmmItem * item)
{
   if (item == nullptr) return nullptr;
   if (CmmIfStat * s = item->toIfStat ())
   {
      if (CmmSimpleDecl * d = cond_decl (s->cond))
      {
         s->cond = cond_use (d);   // if (T * p = e) A else B  =>  { T * p = e; if (p) A else B }
         return decl_block (d, s);
      }
   }
   else if (CmmWhileStat * s = item->toWhileStat ())
   {
      if (CmmSimpleDecl * d = cond_decl (s->cond))
      {
         // while (T * p = e) S  =>  for (;;) { T * p = e; if (p) S else break; }
         CmmIfStat * test = new CmmIfStat;
         test->src_file = s->src_file; test->src_line = s->src_line; test->src_col = s->src_col;
         test->cond = cond_use (d);
         test->then_stat = s->body;
         if (s->body != nullptr) { s->body->prev = nullptr; s->body->next = nullptr; s->body->up = nullptr; }
         lower_slot_moved (& s->body, & test->then_stat);
         CmmBreakStat * brk = new CmmBreakStat;
         brk->src_file = s->src_file; brk->src_line = s->src_line; brk->src_col = s->src_col;
         test->else_stat = brk;
         CmmForStat * loop_stat = new CmmForStat;
         loop_stat->src_file = s->src_file; loop_stat->src_line = s->src_line; loop_stat->src_col = s->src_col;
         loop_stat->body = decl_block (d, test);
         return loop_stat;
      }
   }
   else if (CmmSwitchStat * s = item->toSwitchStat ())
   {
      if (CmmSimpleDecl * d = cond_decl (s->cond))
      {
         s->cond = cond_use (d);   // switch (int k = e) S  =>  { int k = e; switch (k) S }
         return decl_block (d, s);
      }
   }
   else if (CmmForStat * s = item->toForStat ())
   {
      if (s->iter_expr != nullptr)
      {
         // for (T x : s) rewrote range_lower (cmm-classes.cc) before parsing - a class
         // with size () and operator [] (Sequence from lib/cmm-containers.h)
         if (! range_reported.contains (s))   // (the statement is seen by the checking walk too)
         {
            range_reported.store (s, true);
            error ("Range for is supported only for a variable of type Sequence",
                   recallFileName (s->src_file), s->src_line, s->src_col);
         }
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

/* a statement and the statements inside it (the walk before the checking walk, function ()) */
CmmItem * LifetimeLowering::hoist_for (CmmItem * item)
{
   if (item == nullptr) return nullptr;
   if (CmmCompoundStat * c = item->toCompoundStat ())
      hoist_list (c->body);
   else if (CmmIfStat * s = item->toIfStat ())
   {
      s->then_stat = hoist_for (s->then_stat);
      s->else_stat = hoist_for (s->else_stat);
   }
   else if (CmmWhileStat * s = item->toWhileStat ())
      s->body = hoist_for (s->body);
   else if (CmmDoStat * s = item->toDoStat ())
      s->body = hoist_for (s->body);
   else if (CmmSwitchStat * s = item->toSwitchStat ())
      s->body = hoist_for (s->body);
   else if (CmmForStat * s = item->toForStat ())
      s->body = hoist_for (s->body);
   return hoist_one (item);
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

/* the first variable that is alive at one of the two places only (the variables are a stack:
   the common part is its start) */
static int live_common (Sequence <CmmSimpleDecl *> & a, Sequence <CmmSimpleDecl *> & b)
{
   int k = 0;
   while (k < a.size () && k < b.size () && a [k] == b [k]) k ++;
   return k;
}

void LifetimeLowering::goto_error (CmmGotoStat * g, CmmSimpleDecl * var)
{
   error ("goto " + g->goto_lab + " jumps over the declaration of " + var->item_name + " (a variable with a destructor)",
          recallFileName (g->src_file), g->src_line, g->src_col);
}

/* label: the managed variables alive there; the jumps that wait for it (goto forward) get
   their destructors (docs/single-pass.md, decision 3) */
void LifetimeLowering::label (CmmLabelStat * l)
{
   if (! apply) return;
   string name = get_simple_name (l->inner_expr);
   LabelLive * s = new LabelLive;
   for (int i = 0; i < live.size (); i ++)
      s->vars.add (live [i]);
   label_live.store (name, s);
   for (int i = 0; i < wait_gotos.size (); i ++)
   {
      CmmGotoStat * g = wait_gotos [i];
      if (g == nullptr || g->goto_lab != name) continue;
      LabelLive * at = wait_live [i];   // the variables alive at the goto
      int k = live_common (at->vars, s->vars);
      if (k < s->vars.size ()) goto_error (g, s->vars [k]);
      for (int j = at->vars.size () - 1; j >= k; j --)
         g->insertBefore (destroy (at->vars [j], g));   // (a goto is always an item of a list: child)
      wait_gotos [i] = nullptr;
   }
}

/* goto: the variables alive at the goto and not at the label are destroyed
   (from the first difference of the two lists); a jump into the scope of a managed
   variable is an error. A label that was not read yet (goto forward): nothing is destroyed
   now, the jump waits for its label with a copy of the stack; what waits at the end of the
   function is a jump to an unknown label (the backend reports it) */
int LifetimeLowering::goto_mark (CmmGotoStat * g)
{
   if (! apply) return live.size ();
   string name = g->goto_lab;
   if (! label_live.contains (name))
   {
      LabelLive * at = new LabelLive;
      for (int i = 0; i < live.size (); i ++)
         at->vars.add (live [i]);
      wait_gotos.add (g);
      wait_live.add (at);
      return live.size ();
   }
   LabelLive * target = label_live.get (name);
   int k = live_common (live, target->vars);
   if (k < target->vars.size ()) goto_error (g, target->vars [k]);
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
   if (slot_index (& slot) < 0)
   {
      if (slot != nullptr) child_life (slot);   // a statement the lowering made
      return;
   }
   // the place of a statement of the program inside the statement that is lowered: it is
   // lowered after the head (drain)
   PendingChild * p = new PendingChild;
   p->loc = & slot;
   copy_decls (p->live, live);
   copy_ints (p->break_marks, break_marks);
   copy_ints (p->continue_marks, continue_marks);
   pending.add (p);
}

static void copy_decls (Sequence <CmmSimpleDecl *> & to, Sequence <CmmSimpleDecl *> & from)
{
   to.clear ();
   for (int i = 0; i < from.size (); i ++) to.add (from [i]);
}

static void copy_ints (Sequence <int> & to, Sequence <int> & from)
{
   to.clear ();
   for (int i = 0; i < from.size (); i ++) to.add (from [i]);
}

/* the statements put off since pending had the size from: each with the state of its place,
   in the order of the text (what a statement puts off itself is done right after it) */
void LifetimeLowering::drain (int from)
{
   if (pending.size () <= from) return;
   Sequence <CmmSimpleDecl *> s_live;
   Sequence <int> s_break;
   Sequence <int> s_continue;
   copy_decls (s_live, live);
   copy_ints (s_break, break_marks);
   copy_ints (s_continue, continue_marks);
   for (int i = from; i < pending.size (); i ++)
   {
      PendingChild * p = pending [i];
      copy_decls (live, p->live);
      copy_ints (break_marks, p->break_marks);
      copy_ints (continue_marks, p->continue_marks);
      int mark = pending.size ();
      child_now (* p->loc);
      drain (mark);
   }
   while (pending.size () > from) pending.pop ();
   copy_decls (live, s_live);
   copy_ints (break_marks, s_break);
   copy_ints (continue_marks, s_continue);
}

void LifetimeLowering::child_now (CmmItem * & slot)
{
   if (slot == nullptr) return;
   bool s_raw = raw;
   raw = false;
   if (slot->toCompoundStat () != nullptr)
   {
      child_life (slot);
      raw = s_raw;
      return;
   }
   // (as in block: the head of the statement - the other parts, then the walk over what they made)
   int frame = slots_detach (slot);
   if (own_parts (slot)) slot = parts_slot (slot);
   raw = true;
   child_life (slot);
   raw = s_raw;
   slots_attach (frame);
}

void LifetimeLowering::child_life (CmmItem * & slot)
{
   if (apply) slot = hoist_one (slot);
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
   if (! apply) return;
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

/* function or method body: one walk. The parameters are the outermost managed variables:
   they are destroyed at the end of the body and before returns.
   Only when the function may be one that cannot be lowered (return e; with a result that is
   not a scalar and a generator without CmmReturnCleanStat: --lower-lifetime alone; a result of
   an unknown type) a checking walk goes first, after the walk that moves the declarations out
   of the heads (the check counts their variables) */
/* the start of a function: the result, the parameters that are destroyed in it; true: the
   lifetime has to be tried first (a result that is neither a scalar nor one the back end cleans) */
bool LifetimeLowering::start (CmmSimpleDecl * f)
{
   fn_result = decl_result_type (f);
   Sequence <CmmSimpleDecl *> params;
   bool vararg = false;
   param_list (f, params, vararg);
   owned.clear ();
   for (int i = 0; i < params.size (); i ++)
      if (managed_param (params [i])) owned.add (params [i]);
   return ! scalar_result (fn_result) && ! clean_result (fn_result);
}

/* a function that is lowered while its body is read (hook_*, below): the statements of its
   body are given one by one (stream_item) as the parser puts them into the list, nothing of
   the body is there at the start. false: this function needs the walks of function () - the
   lifetime is tried first */
bool LifetimeLowering::stream_start (CmmSimpleDecl * f)
{
   bool check = start (f);
   if (with_life && check) return false;
   apply = with_life;
   raw = false;
   failed = false;
   block_jump = false;
   if (with_life)
      for (int i = 0; i < owned.size (); i++) live.add (owned [i]);
   return true;
}

void LifetimeLowering::stream_end (CmmItemSect * body, bool jump)
{
   block_end (body, 0, jump);
   live.clear ();
   break_marks.clear ();
   continue_marks.clear ();
}

void LifetimeLowering::function (CmmSimpleDecl * f)
{
   if (f->body == nullptr) return;
   bool check = start (f);
   if (! with_life || check)
   {
      // (no lifetime, or a function that may be left without it: the other parts of the
      //  lowering in a walk of their own - a walk that does not change the lifetime)
      if (with_ctors || with_cond)
      {
         apply = false;
         raw = false;
         block (f->body->body, 0);
         live.clear ();
         break_marks.clear ();
         continue_marks.clear ();
      }
      if (! with_life) return;
      with_cond = false;
      with_ctors = false;
      hoist_list (f->body->body);   // for (string s = ...; ...) => { string s = ...; for (; ...) }
      apply = false;
      failed = false;
      for (int i = 0; i < owned.size (); i++) live.add (owned [i]);
      block (f->body->body, 0);
      if (failed)
      {
         if (cmm_sw.dbg_hooks)
            err_putln ("hooks: no lifetime in " + f->item_name + " (" + recallFileName (f->src_file) + ":" + IntToStr (f->src_line) + "): return of a value");
         return;
      }
   }

   apply = true;
   raw = false;
   live.clear ();
   break_marks.clear ();
   continue_marks.clear ();
   for (int i = 0; i < owned.size (); i++)
      live.add (owned [i]);
   block (f->body->body, 0);
}


/* ---------------------------------------------------------------------- */

/* the lowering of the body of one function in one walk - cmm-passes.cc: temps_ctors - the
   temporary objects => hidden variables (TempObjects), c ? a : b as an l-value, T w (v) => T w = v, the choice of the constructors (CtorSites; cls: the class given
   to lower_ctors_head), cond_temps - c ? A : B of a class of C-- (CondTemps), lifetime - the
   destruction of the local variables */
void lower_body_function (CmmSimpleDecl * f, CmmClass * cls, bool temps_ctors, bool cond_temps, bool lifetime, bool clean_returns)
{
   if (f == nullptr || f->body == nullptr) return;
   if (! temps_ctors && ! cond_temps && ! lifetime) return;
   LifetimeLowering pass;
   pass.func = f;
   pass.func_class = cls;
   pass.with_ctors = temps_ctors;
   pass.with_cond = cond_temps;
   pass.with_life = lifetime;
   pass.clean_returns = clean_returns;
   pass.function (f);
}


/* a statement put into the list of the body of f after the body was lowered (the initializer
   of a global variable at the start of main): lowered alone, with the state of the start of
   the body, in a list of its own - what it makes takes its place. A variable it would leave
   alive in the list of the body (a hidden variable of c ? A : B of a class) ends in a block
   around the statement: the body is lowered already and does not destroy it */
void lower_body_added (CmmSimpleDecl * f, CmmClass * cls, CmmItem * st, bool temps_ctors, bool cond_temps, bool lifetime,
                       bool clean_returns)
{
   if (f == nullptr || st == nullptr || st->up == nullptr) return;
   if (! temps_ctors && ! cond_temps && ! lifetime) return;
   LifetimeLowering pass;
   pass.func = f;
   pass.func_class = cls;
   pass.with_ctors = temps_ctors;
   pass.with_cond = cond_temps;
   pass.with_life = lifetime;
   pass.clean_returns = clean_returns;
   if (! pass.stream_start (f)) return;
   CmmItemSect * list = st->up;
   CmmItem * after = st->next;
   st->remove ();
   CmmItemSect * temp = new CmmItemSect;
   temp->src_file = st->src_file; temp->src_line = st->src_line; temp->src_col = st->src_col;
   temp->add (st);
   int mark = pass.live.size ();
   CmmItem * x = temp->first;
   while (x != nullptr) x = pass.block_item (temp, x);
   bool alive = pass.live.size () > mark;
   pass.block_end (temp, mark, pass.block_jump);
   if (alive)
   {
      CmmCompoundStat * wrap = new CmmCompoundStat;
      wrap->src_file = st->src_file; wrap->src_line = st->src_line; wrap->src_col = st->src_col;
      wrap->body = temp;
      if (after != nullptr) after->insertBefore (wrap); else list->add (wrap);
      return;
   }
   x = temp->first;
   while (x != nullptr)
   {
      CmmItem * nx = x->next;
      x->remove ();
      if (after != nullptr) after->insertBefore (x); else list->add (x);
      x = nx;
   }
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
   Sequence <CmmItem *> * top;         // the new statements before the whole statement (defer)
   Sequence <CmmSimpleDecl *> made;    // the objects with a flag made for the statement (release)
   CondTemps () : counter (0), top (nullptr) { }

   CmmSimpleDecl * bool_decl (string name, CmmBasic * where)
   {
      CmmSimpleDecl * d = new CmmSimpleDecl;
      d->item_name = name;
      place (d, where);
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
      return d;
   }

   CmmIntValue * bool_value (CmmSimpleDecl * d, bool value, CmmBasic * where)
   {
      CmmIntValue * k = new CmmIntValue;
      k->kind = intValue;
      k->value = value ? "1" : "0";
      k->item_type = d->item_type;
      place (k, where);
      return k;
   }

   /* r: a statement of a part that is not always evaluated, after lower_temps_stat - the
      hidden variables of its temporary objects ({ T cm_tN (x); s }) would end with it, before
      the rest of the expression is evaluated (show (c ? mk (7).ptr () : & zero) read a destroyed
      object). The place goes before the whole statement (top), here stays the initialization:
         T cm_tN;  bool cm_fN; cm_fN = 0;         (before the statement; temp_storage)
         init (cm_tN, x); cm_fN = 1;              (here)
      and the lifetime destroys cm_tN where its block ends, when cm_fN is set (cond_flags).
      A class without a destructor has no flag. */
   CmmItem * defer (CmmItem * r)
   {
      CmmCompoundStat * c = r == nullptr ? nullptr : r->toCompoundStat ();
      if (c == nullptr || c->body == nullptr || top == nullptr) return r;
      CmmItem * it = c->body->first;
      while (it != nullptr)
      {
         CmmItem * nx = it->next;
         if (it->toCompoundStat () != nullptr) defer (it);
         CmmSimpleDecl * d = it->toSimpleDecl ();
         CmmClass * cls = nullptr;
         if (d != nullptr && ! d->is_function && ! d->temp_storage && d->item_name.substr (0, 4) == "cm_t" &&
             d->item_type != nullptr && ! is_ref_decl (d) && ! is_pointer_type (d->item_type) && ! is_array_type (d->item_type))
            cls = class_of_type (d->item_type);
         if (cls != nullptr && ! is_cpp_class (cls))
         {
            CmmSimpleDecl * from = new_decl (cls, d->item_name, d);
            for (int i = 0; i < d->construction_list.size (); i ++) from->construction_list.add (d->construction_list.get (i));
            d->construction_list.clear ();
            from->init = d->init;
            d->init = nullptr;
            d->temp_storage = true;
            CmmTempInitStat * t = new CmmTempInitStat;
            t->var = d;
            t->from = from;
            place (t, d);
            d->insertBefore (t);
            d->remove ();
            top->add (d);
            if (needs_dtor (cls))
            {
               counter ++;
               CmmSimpleDecl * flag = bool_decl ("cm_f" + IntToStr (counter), d);
               top->add (flag);
               top->add (assign (flag, bool_value (flag, false, d), d));
               t->insertAfter (assign (flag, bool_value (flag, true, d), d));
               cond_flags.store (d, flag);
               made.add (d);
            }
         }
         it = nx;
      }
      return r;
   }

   /* if (cm_fN) { destroy (var); cm_fN = 0; } - at the end of the whole expression, when the
      block goes on (the lifetime tests the flag again where the block ends) */
   CmmItem * release (CmmSimpleDecl * var, CmmBasic * where)
   {
      CmmSimpleDecl * flag = cond_flags.get (var);
      CmmDestroyStat * ds = new CmmDestroyStat;
      ds->var = var;
      place (ds, where);
      CmmCompoundStat * block = new CmmCompoundStat;
      place (block, where);
      block->body = new CmmItemSect;
      block->body->add (ds);
      block->body->add (assign (flag, bool_value (flag, false, where), where));
      CmmIfStat * test = new CmmIfStat;
      place (test, where);
      CmmSimpleStat * cs = new CmmSimpleStat;
      cs->inner_expr = use (flag, where);
      place (cs, where);
      test->cond = cs;
      test->then_stat = block;
      return test;
   }

   static void place (CmmBasic * node, CmmBasic * from)
   {
      node->src_file = from->src_file; node->src_line = from->src_line; node->src_col = from->src_col;
   }

   /* trida C-- hodnoty ?: (ne trida C++, ne vestaveny string, ne ukazatel ani reference) */
   static CmmClass * cond_class (CmmExpr * e)
   {
      if (e == nullptr || e->kind != condExpr || e->item_type == nullptr) return nullptr;
      CmmAssignmentExpr * a = e->toAssignmentExpr ();
      if (a == nullptr || a->middle == nullptr || a->right == nullptr) return nullptr;
      if (is_lvalue_expr (a->middle) && is_lvalue_expr (a->right)) return nullptr;   // l-hodnota
      // (c ? a : T (9) with a reference a: the type is taken from a, the value is an object -
      //  it was a variable T cm_qN made by the constructor without arguments and assigned)
      CmmType * type = strip_ref (e->item_type);
      if (type == nullptr || is_pointer_type (type)) return nullptr;
      CmmClass * cls = class_of_type (type);
      if (cls == nullptr || is_cpp_class (cls)) return nullptr;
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
      CmmItem * ini = defer (lower_temps_stat (init (var, cls, v)));   // f (T (1)) ve vetvi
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
   CmmItem * loop_body (CmmExpr * c, CmmItem * * place_of_body, CmmBasic * where)
   {
      CmmItem * body = * place_of_body;
      CmmIfStat * test = new CmmIfStat;
      place (test, where);
      CmmSimpleStat * cs = new CmmSimpleStat;
      place (cs, where);
      Sequence <CmmItem *> out;
      Sequence <CmmItem *> * s_top = top;
      top = & out;   // (the temporaries of the condition end with each turn of the loop)
      cs->inner_expr = expr (c, out);
      top = s_top;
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
      lower_slot_moved (place_of_body, & test->then_stat);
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
      return defer (lower_temps_stat (block));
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
      CmmItem * eval_stat = defer (lower_temps_stat (eval));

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
      Sequence <CmmItem *> * s_top = top;
      int s_made = made.size ();
      top = & out;
      CmmItem * r = stat_own (s, in_list, out);
      top = s_top;
      while (made.size () > s_made) made.pop ();
      return r;
   }

   CmmItem * stat_own (CmmItem * s, bool in_list, Sequence <CmmItem *> & out)
   {
      int s_made = made.size ();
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
            w->body = loop_body (cs->inner_expr, & w->body, s);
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
            f->body = loop_body (f->cond_expr, & f->body, s);
            f->cond_expr = nullptr;
         }
      }
      if (out.size () == 0) return s;
      // the end of the whole expression: the temporaries of its parts are released
      if (made.size () > s_made)
      {
         CmmIfStat * fi = s->toIfStat ();
         CmmSimpleStat * fc = fi != nullptr && fi->cond != nullptr ? fi->cond->toSimpleStat () : nullptr;
         if (fc != nullptr && fc->inner_expr != nullptr)
         {
            // if (c) ... => bool cm_bN; cm_bN = c; release; if (cm_bN) ...
            counter ++;
            CmmSimpleDecl * d = bool_decl ("cm_b" + IntToStr (counter), s);
            out.add (d);
            out.add (assign (d, fc->inner_expr, s));
            for (int i = made.size () - 1; i >= s_made; i --) out.add (release (made [i], s));
            fc->inner_expr = use (d, s);
         }
         else if (in_list && (s->toSimpleStat () != nullptr || (s->toSimpleDecl () != nullptr && ! s->toSimpleDecl ()->is_function)))
         {
            CmmItem * at = s;
            for (int i = made.size () - 1; i >= s_made; i --)
            {
               CmmItem * rel = release (made [i], s);
               at->insertAfter (rel);
               at = rel;
            }
         }
      }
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

};

static int cond_temps_counter = 0;   // cm_qN, cm_bN numbered through the whole unit

/* one statement, without the statements inside it (they are not there: slots_detach): the
   walk of the lifetime, parts_in_list and parts_slot */
static CmmItem * cond_temps_stat (CmmItem * s, bool in_list)
{
   CondTemps pass;
   pass.counter = cond_temps_counter;
   CmmItem * r = pass.stat (s, in_list);
   cond_temps_counter = pass.counter;
   return r;
}

/* ======================================================================

   The statements of a body as the parser reads them (docs/lifetime-lowering.md 22.6, 22.7).
   First step: the hooks only write down what they see - the blocks and the statements with
   a head (if, while, do, for, switch) that are opened and closed while a function is read -
   and --debug=hooks compares it with the tree of the body when the function is closed. A
   difference is a construct the lowering from the hooks has to know (a block inside an
   expression, a body read inside another one, a text that is read twice).

   ====================================================================== */

/* A place of the stack of 22.7: a block or a statement with a head that is open (read and not
   closed yet), the innermost last.
   kind 1, a list: the statements of the block are lowered one by one as the parser puts them
      into its list (stream_items) - the body of the function, a block that is a statement of
      such a list, a block that is a statement inside a statement with a lowered head.
   kind 2, a statement with a head (if, while, for, switch) whose head is lowered at the hook
      after its ), before the statements inside it are read. The statement is not in its list
      then: it is lowered in a list of its own (temp), and that list takes its place when the
      parser has put the statement into the list (StreamPrepared); a statement inside another
      one is lowered as the value of a field (repl). The places of the statements inside
      (PendingChild: the field, the state there) wait in the entry.
   kind 0: not lowered here - it is lowered with the statement around it when that one is in
      its list (the walk, as before): do, a block of try, a block inside an expression, ... */
class StreamPrepared
{
public:
   CmmItem * stat = nullptr;       // the statement the parser puts into the list
   CmmItemSect * temp = nullptr;   // what is put in its place (nullptr: a block, lowered where it is)
   CmmItem * marker = nullptr;     // stands in temp where the statement belongs
   bool jump = false;
};

class StreamCtx
{
public:
   int kind = 0;
   CmmBasic * node = nullptr;
   bool top = false;                    // the body of the function
   StreamCtx * parent = nullptr;        // the statement it is inside of (its head is lowered), the field
   int index = 0;
   // a list
   CmmItemSect * list = nullptr;
   bool wait_list = false;              // the list is the next one that is opened
   CmmItem * done = nullptr;            // the last statement of the list that is lowered
   bool jump = false;                   // it was a jump
   int mark = 0;                        // the variables alive before the list
   Sequence <StreamPrepared *> prepared;   // the statements of the list lowered before they were put into it
   // a statement with a head
   CmmItemSect * temp = nullptr;
   CmmItem * repl = nullptr;
   bool head_jump = false;
   Sequence <CmmItem * *> orig;         // the fields of the statements inside (the parser stores into them)
   Sequence <CmmItem * *> moved;        // where the lowering wants them
   Sequence <CmmItem *> kept;           // a field that was moved: what the lowering put into the field of the
                                        // statement (the parser stores over it: while (c) S => while (1) { ... if (c) S })
   Sequence <PendingChild *> pend;      // the state for each (nullptr: the lowering did not ask for it)
   Sequence <bool> kid_done;            // lowered
   Sequence <bool> kid_attached;        // in its field
   Sequence <CmmItem *> kid_repl;       // what stands for it (a statement with a head that was lowered at its hook)
   PendingChild after;                  // the state after the head
   int late = 0;                        // do: the head (the condition) is read after the body and lowered at the
                                        // close - 1 a statement of a list, 2 a statement inside a statement
};

class HookFunc
{
public:
   CmmSimpleDecl * func = nullptr;
   Sequence <int> kinds;         // --debug=hooks: 1 a block is opened, 2 closed, 3 a head is opened, 4 closed
   Sequence <CmmBasic *> nodes;
   // the function is lowered while it is read (hook_stream_function):
   bool stream = false;          // it can be (the compiler: not a local function, not a pattern, ...)
   bool cpp = false;             // in extern "C++"
   int depth = 0;                // the blocks that are open
   LifetimeLowering * pass = nullptr;   // the state of its lowering (made at the { of its body)
   CmmCompoundStat * top = nullptr;     // its body
   bool closed = false;                 // the } of the body is lowered
   Sequence <StreamCtx *> ctx;          // the blocks and the statements with a head that are open
   // the statement the parser is going to read (said by the hook before it, from the token):
   int expect = 0;               // 1 a block, 2 a statement with a head
   int expect_depth = 0;         // ctx.size () it belongs to
   int expect_as = 0;            // 1 a statement of the list on the top of ctx, 2 a statement inside the head there
   int expect_index = 0;         //    its field
};

static Sequence <HookFunc *> hook_funcs;   // the functions that are being read, the innermost last
static int hook_streamed = 0;              // --debug=hooks: the bodies lowered while they were read
static int hook_at_close = 0;              //    the bodies that could not be (the lifetime is tried first)
static int hook_lists = 0;                 //    the blocks inside them lowered statement by statement
static int hook_heads = 0;                 //    the heads lowered at their hook
static int hook_plain = 0;                 //    the blocks and heads left to the walk

void hook_open_function (CmmSimpleDecl * f)
{
   HookFunc * h = new HookFunc;
   h->func = f;
   hook_funcs.add (h);
}

/* the compiler: the body of f is read now and f is a function the parser lowers at its close
   (CmmCompiler::on_open_function) - it can be lowered statement by statement */
void hook_stream_function (CmmSimpleDecl * f, bool cpp)
{
   if (hook_funcs.size () == 0) return;
   HookFunc * h = hook_funcs.last ();
   if (h->func != f || f == nullptr) return;
   h->stream = true;
   h->cpp = cpp;
}

void hook_stream_off (CmmSimpleDecl * f)
{
   if (hook_funcs.size () == 0) return;
   HookFunc * h = hook_funcs.last ();
   if (h->func == f) h->stream = false;
}

static void hook_event (int kind, CmmBasic * node)
{
   if (! cmm_sw.dbg_hooks) return;
   if (hook_funcs.size () == 0) return;
   HookFunc * h = hook_funcs.last ();
   h->kinds.add (kind);
   h->nodes.add (node);
}

static void state_get (LifetimeLowering * pass, PendingChild & s)
{
   copy_decls (s.live, pass->live);
   copy_ints (s.break_marks, pass->break_marks);
   copy_ints (s.continue_marks, pass->continue_marks);
}

static void state_set (LifetimeLowering * pass, PendingChild & s)
{
   copy_decls (pass->live, s.live);
   copy_ints (pass->break_marks, s.break_marks);
   copy_ints (pass->continue_marks, s.continue_marks);
}

static void expect_set (HookFunc * h, int next, int as, int index)
{
   h->expect = next;
   h->expect_depth = h->ctx.size ();
   h->expect_as = as;
   h->expect_index = index;
}

static bool expect_is (HookFunc * h, int what)
{
   return h->expect == what && h->expect_depth == h->ctx.size () && h->ctx.size () > 0;
}

/* the { of the body of a function: the state of its lowering, its head */
static void stream_open (HookFunc * h, CmmCompoundStat * s)
{
   CmmClass * cls = nullptr;
   bool temps_ctors = false, cond_temps = false, lifetime = false, clean_returns = false;
   if (! parser_stream_options (h->func, h->cpp, cls, temps_ctors, cond_temps, lifetime, clean_returns))
   {
      h->stream = false;
      return;
   }
   LifetimeLowering * pass = new LifetimeLowering;
   pass->func = h->func;
   pass->func_class = cls;
   pass->with_ctors = temps_ctors;
   pass->with_cond = cond_temps;
   pass->with_life = lifetime;
   pass->clean_returns = clean_returns;
   if (! pass->stream_start (h->func))
   {
      // (the lifetime has to be tried on the whole body first: at the close, parser_lower_function)
      h->stream = false;
      hook_at_close ++;
      delete pass;
      return;
   }
   parser_stream_head (h->func, cls, h->cpp);
   h->pass = pass;
   h->top = s;
   StreamCtx * c = new StreamCtx;
   c->kind = 1;
   c->node = s;
   c->top = true;
   c->wait_list = true;
   h->ctx.add (c);
}

/* the statement the parser has put into the list takes the place the lowering of its head gave
   it: the statements of temp go into the list where the statement is, the statement to where
   the marker stands (no marker: it is a field of a new statement of temp, or the lowering made
   another statement for it) */
static CmmItem * stream_splice (CmmItemSect * list, StreamPrepared * p)
{
   CmmItem * after = p->stat->next;
   p->stat->remove ();   // (the parser put it into the list: its links are those of the list)
   if (p->marker != nullptr)
   {
      p->marker->insertBefore (p->stat);
      p->marker->remove ();
   }
   CmmItem * x = p->temp->first;
   while (x != nullptr)
   {
      CmmItem * nx = x->next;
      x->remove ();
      if (after != nullptr) after->insertBefore (x); else list->add (x);
      x = nx;
   }
   return after;
}

/* the statements of a list that are in it and are not lowered yet */
static void stream_items (HookFunc * h, StreamCtx * c)
{
   if (c->list == nullptr) return;
   CmmItem * item = c->done == nullptr ? c->list->first : c->done->next;
   if (item == nullptr) return;
   parser_stream_time (true);
   while (item != nullptr)
   {
      StreamPrepared * p = nullptr;
      for (int i = 0; i < c->prepared.size (); i ++)
         if (c->prepared [i]->stat == item) p = c->prepared [i];
      if (p == nullptr)
      {
         item = h->pass->block_item (c->list, item);
         c->jump = h->pass->block_jump;
      }
      else if (p->temp == nullptr)
      {
         item = item->next;   // a block: lowered while it was read
         c->jump = false;
      }
      else
      {
         item = stream_splice (c->list, p);
         c->jump = p->jump;
      }
   }
   c->prepared.clear ();
   c->done = c->list->last;
   parser_stream_time (false);
}

/* a statement is going to be read into list (the statement before it is in the list now);
   next: what it is - 1 a block, 2 a statement with a head, 0 another one */
void hook_statement (CmmItemSect * list, int next)
{
   if (hook_funcs.size () == 0) return;
   HookFunc * h = hook_funcs.last ();
   if (h->pass == nullptr || h->closed || h->ctx.size () == 0) return;
   StreamCtx * c = h->ctx.last ();
   if (c->kind != 1) return;
   if (c->wait_list) { c->list = list; c->wait_list = false; }
   if (list != c->list) return;   // (a list of something else: the members of a local class)
   stream_items (h, c);
   expect_set (h, next, 1, 0);
}

/* the fields of the statements inside a statement, in the order of slots_detach */
static void stat_slots (CmmItem * item, Sequence <CmmItem * *> & out)
{
   if (CmmIfStat * s = item->toIfStat ()) { out.add (& s->then_stat); out.add (& s->else_stat); }
   else if (CmmWhileStat * s = item->toWhileStat ()) out.add (& s->body);
   else if (CmmForStat * s = item->toForStat ()) out.add (& s->body);
   else if (CmmSwitchStat * s = item->toSwitchStat ()) out.add (& s->body);
   else if (CmmDoStat * s = item->toDoStat ()) out.add (& s->body);
}

/* the statements inside n before the field upto: each goes to the field the lowering wants it
   in (the parser has stored it into the field of the statement), and the ones that were not
   lowered while they were read (a simple statement, a jump, do, ...) are lowered now, with the
   state of their place - LifetimeLowering::drain */
static void stream_kids (HookFunc * h, StreamCtx * n, int upto)
{
   LifetimeLowering * pass = h->pass;
   for (int i = 0; i < upto && i < n->orig.size (); i ++)
   {
      if (! n->kid_attached [i])
      {
         n->kid_attached.change (i, true);
         CmmItem * kid = * n->orig [i];
         CmmItem * v = n->kid_repl [i] != nullptr ? n->kid_repl [i] : kid;
         if (n->moved [i] != n->orig [i])
         {
            * n->orig [i] = n->kept [i];
            if (v == kid && kid != nullptr) { kid->prev = nullptr; kid->next = nullptr; kid->up = nullptr; }
         }
         * n->moved [i] = v;
      }
      if (! n->kid_done [i])
      {
         n->kid_done.change (i, true);
         if (n->pend [i] != nullptr && * n->moved [i] != nullptr)
         {
            parser_stream_time (true);
            state_set (pass, * n->pend [i]);
            int mark = pass->pending.size ();
            pass->child_now (* n->moved [i]);
            pass->drain (mark);
            state_set (pass, n->after);
            parser_stream_time (false);
         }
      }
   }
}

/* the statement with the head on the top of ctx whose statement inside can be lowered while it
   is read (its place was asked for by the lowering of the head, it is not lowered yet) */
static StreamCtx * expect_parent (HookFunc * h)
{
   StreamCtx * p = h->ctx.last ();
   int k = h->expect_index;
   if (p->kind != 2 || k >= p->orig.size () || p->pend [k] == nullptr || p->kid_done [k]) return nullptr;
   return p;
}

static void stream_block (bool open, CmmCompoundStat * s)
{
   if (hook_funcs.size () == 0) return;
   HookFunc * h = hook_funcs.last ();
   if (open)
   {
      h->depth ++;
      if (h->pass == nullptr)
      {
         if (h->depth == 1 && h->stream && h->func != nullptr && ! h->closed) stream_open (h, s);
         return;
      }
      if (h->closed) return;
      StreamCtx * n = new StreamCtx;
      n->node = s;
      if (expect_is (h, 1))
      {
         if (h->expect_as == 1)
         {
            // a block that is a statement of a list: LifetimeLowering::one => block
            n->kind = 1;
         }
         else if (StreamCtx * p = expect_parent (h))
         {
            // a block that is a statement inside a statement: LifetimeLowering::child_now => block
            state_set (h->pass, * p->pend [h->expect_index]);
            n->kind = 1;
            n->parent = p;
            n->index = h->expect_index;
         }
      }
      if (n->kind == 1)
      {
         n->mark = h->pass->live.size ();
         n->wait_list = true;
         hook_lists ++;
      }
      else hook_plain ++;
      h->expect = 0;
      h->ctx.add (n);
      return;
   }
   h->depth --;
   if (h->pass == nullptr || h->closed || h->ctx.size () == 0) return;
   StreamCtx * n = h->ctx.last ();
   if (n->node != s)
   {
      err_putln ("error: the hooks of the parser: a block closed that is not the one that is open (" + h->func->item_name + ")");
      return;
   }
   h->ctx.pop ();
   h->expect = 0;
   if (n->kind != 1) { delete n; return; }
   n->wait_list = false;
   n->list = s->body;
   stream_items (h, n);
   parser_stream_time (true);
   if (n->top)
   {
      h->pass->stream_end (n->list, n->jump);
      h->closed = true;
   }
   else
   {
      h->pass->block_end (n->list, n->mark, n->jump);
      if (n->parent != nullptr)
      {
         n->parent->kid_done.change (n->index, true);
         state_set (h->pass, n->parent->after);
      }
      else if (h->ctx.size () > 0)
      {
         StreamPrepared * p = new StreamPrepared;
         p->stat = s;
         h->ctx.last ()->prepared.add (p);
      }
   }
   parser_stream_time (false);
   delete n;
}

/* the head of if, while, for, switch is read (do: the word); next: the statement inside that
   follows - 1 a block, 2 a statement with a head, 0 another one */
static void stream_head (HookFunc * h, CmmItem * s, int next)
{
   LifetimeLowering * pass = h->pass;
   StreamCtx * n = new StreamCtx;
   n->node = s;
   stat_slots (s, n->orig);
   if (expect_is (h, 2) && n->orig.size () > 0 && s->toDoStat () != nullptr)
   {
      // do S while (c); - the condition is not read yet. The state of the place of S does not
      // depend on it (LifetimeLowering::loop: the variables alive here, the marks of the loop;
      // the lowering of the condition declares nothing before the loop - checked at the close),
      // so S is lowered while it is read and the head at the close (hook_close_head)
      StreamCtx * p = h->expect_as == 1 ? nullptr : expect_parent (h);
      if (h->expect_as == 1 || p != nullptr)
      {
         if (p != nullptr)
         {
            state_set (pass, * p->pend [h->expect_index]);
            n->parent = p;
            n->index = h->expect_index;
         }
         n->late = p != nullptr ? 2 : 1;
         n->kind = 2;
         PendingChild * pc = new PendingChild;
         pc->loc = n->orig [0];
         state_get (pass, * pc);
         pc->break_marks.add (pass->live.size ());
         pc->continue_marks.add (pass->live.size ());
         n->moved.add (n->orig [0]);
         n->pend.add (pc);
         n->kept.add (nullptr);
         n->kid_done.add (false);
         n->kid_attached.add (false);
         n->kid_repl.add (nullptr);
         state_get (pass, n->after);
         hook_heads ++;
      }
   }
   else if (expect_is (h, 2) && n->orig.size () > 0)
   {
      parser_stream_time (true);
      int put_off = pass->pending.size ();
      if (h->expect_as == 1)
      {
         // a statement of a list: LifetimeLowering::block_item, in a list of its own
         n->temp = new CmmItemSect;
         n->temp->src_file = s->src_file; n->temp->src_line = s->src_line; n->temp->src_col = s->src_col;
         n->temp->add (s);
         n->head_jump = pass->head_in_list (n->temp, s, n->moved);
         n->kind = 2;
      }
      else if (StreamCtx * p = expect_parent (h))
      {
         // a statement inside a statement: LifetimeLowering::child_now
         state_set (pass, * p->pend [h->expect_index]);
         n->repl = pass->head_in_slot (s, n->moved);
         n->kind = 2;
         n->parent = p;
         n->index = h->expect_index;
      }
      if (n->kind == 2)
      {
         for (int i = 0; i < n->orig.size (); i ++)
         {
            PendingChild * pc = nullptr;
            for (int k = put_off; k < pass->pending.size (); k ++)
               if (pass->pending [k]->loc == n->moved [i]) pc = pass->pending [k];
            n->pend.add (pc);
            n->kept.add (n->moved [i] != n->orig [i] ? * n->orig [i] : nullptr);
            n->kid_done.add (false);
            n->kid_attached.add (false);
            n->kid_repl.add (nullptr);
         }
         while (pass->pending.size () > put_off) pass->pending.pop ();
         state_get (pass, n->after);
         hook_heads ++;
      }
      parser_stream_time (false);
   }
   if (n->kind != 2) hook_plain ++;
   h->ctx.add (n);
   if (n->kind == 2) expect_set (h, next, 2, 0); else h->expect = 0;
}

void hook_open_head (CmmItem * s, int next)
{
   hook_event (3, s);
   if (hook_funcs.size () == 0) return;
   HookFunc * h = hook_funcs.last ();
   if (h->pass == nullptr || h->closed) return;
   stream_head (h, s, next);
}

/* the else of an if is read; next: the statement that follows */
void hook_else (CmmItem * s, int next)
{
   if (hook_funcs.size () == 0) return;
   HookFunc * h = hook_funcs.last ();
   if (h->pass == nullptr || h->closed || h->ctx.size () == 0) return;
   StreamCtx * n = h->ctx.last ();
   if (n->kind != 2 || n->node != s) return;
   stream_kids (h, n, 1);
   expect_set (h, next, 2, 1);
}

void hook_close_head (CmmItem * s)
{
   hook_event (4, s);
   if (hook_funcs.size () == 0) return;
   HookFunc * h = hook_funcs.last ();
   if (h->pass == nullptr || h->closed || h->ctx.size () == 0) return;
   StreamCtx * n = h->ctx.last ();
   if (n->node != s)
   {
      err_putln ("error: the hooks of the parser: a statement closed that is not the one that is open (" + h->func->item_name + ")");
      return;
   }
   h->ctx.pop ();
   h->expect = 0;
   if (n->kind != 2) { delete n; return; }
   stream_kids (h, n, n->orig.size ());
   if (n->late != 0)
   {
      // do: the head now, the statement inside is there and lowered (its place is asked for
      // again by the walk of the head and thrown away)
      LifetimeLowering * pass = h->pass;
      parser_stream_time (true);
      int put_off = pass->pending.size ();
      int alive = pass->live.size ();
      Sequence <CmmItem * *> moved;
      if (n->late == 1)
      {
         n->temp = new CmmItemSect;
         n->temp->src_file = s->src_file; n->temp->src_line = s->src_line; n->temp->src_col = s->src_col;
         n->temp->add (s);
         n->head_jump = pass->head_in_list (n->temp, s, moved);
      }
      else n->repl = pass->head_in_slot (s, moved);
      while (pass->pending.size () > put_off) pass->pending.pop ();
      if (pass->live.size () != alive || moved.size () != 1 || moved [0] != n->orig [0])
         err_putln ("error: do: the lowering of the condition changed the place of the body of the loop (" + h->func->item_name + ", " +
                    recallFileName (s->src_file) + ":" + IntToStr (s->src_line) + ")");
      parser_stream_time (false);
   }
   if (n->parent != nullptr)
   {
      n->parent->kid_repl.change (n->index, n->repl);
      n->parent->kid_done.change (n->index, true);
      state_set (h->pass, n->parent->after);
   }
   else if (h->ctx.size () > 0)
   {
      // the parser puts the statement into its list now: it must not be in another one
      StreamPrepared * p = new StreamPrepared;
      p->stat = s;
      p->temp = n->temp;
      p->jump = n->head_jump;
      // (really in a list: a statement the lowering replaced by another one keeps its links -
      //  while (T x = e) S, hoist_in_list)
      if (s->up != nullptr && (s->prev != nullptr ? s->prev->next == s : s->up->first == s))
      {
         p->marker = new CmmCompoundStat;
         s->insertBefore (p->marker);
         s->remove ();
      }
      else { s->prev = nullptr; s->next = nullptr; s->up = nullptr; }
      h->ctx.last ()->prepared.add (p);
   }
   delete n;
}

int hook_depth () { return hook_funcs.size (); }

void hook_cut (int depth)
{
   while (hook_funcs.size () > depth)
   {
      HookFunc * h = hook_funcs.last ();
      hook_funcs.pop ();
      if (h->pass != nullptr) delete h->pass;
      delete h;
   }
}

void hook_open_block (CmmCompoundStat * s) { hook_event (1, s); stream_block (true, s); }
void hook_close_block (CmmCompoundStat * s) { hook_event (2, s); stream_block (false, s); }

/* what the hooks should have seen for the statement s */
static void hook_expect (CmmItem * s, Sequence <int> & kinds, Sequence <CmmBasic *> & nodes)
{
   if (s == nullptr) return;
   if (CmmCompoundStat * c = s->toCompoundStat ())
   {
      kinds.add (1); nodes.add (s);
      if (c->body != nullptr)
         for (CmmItem * x = c->body->first; x != nullptr; x = x->next)
            hook_expect (x, kinds, nodes);
      kinds.add (2); nodes.add (s);
      return;
   }
   if (CmmTryStat * t = s->toTryStat ())
   {
      // (no hook of its own: the blocks of try and of its handlers are seen)
      hook_expect (t->body, kinds, nodes);
      if (t->handlers != nullptr)
         for (CmmHandlerItem * h = t->handlers->first; h != nullptr; h = h->next)
            hook_expect (h->body, kinds, nodes);
      return;
   }
   CmmItem * a = nullptr;
   CmmItem * b = nullptr;
   bool head = true;
   if (CmmIfStat * i = s->toIfStat ()) { a = i->then_stat; b = i->else_stat; }
   else if (CmmWhileStat * w = s->toWhileStat ()) a = w->body;
   else if (CmmDoStat * d = s->toDoStat ()) a = d->body;
   else if (CmmForStat * f = s->toForStat ()) a = f->body;
   else if (CmmSwitchStat * sw = s->toSwitchStat ()) a = sw->body;
   else head = false;
   if (! head) return;
   kinds.add (3); nodes.add (s);
   hook_expect (a, kinds, nodes);
   hook_expect (b, kinds, nodes);
   kinds.add (4); nodes.add (s);
}

static int hook_checked = 0;
static int hook_differ = 0;
static int hook_no_body = 0;

void hook_close_function (CmmSimpleDecl * f)
{
   int at = hook_funcs.size () - 1;
   while (at >= 0 && hook_funcs [at]->func != f) at --;
   if (at < 0)
   {
      if (f == nullptr) return;   // (a lambda whose function was cut after an error)
      if (cmm_sw.dbg_hooks) err_putln ("hooks: " + (f != nullptr ? f->item_name : string ("?")) + ": closed, not opened");
      return;
   }
   if (at != hook_funcs.size () - 1 && cmm_sw.dbg_hooks)
      err_putln ("hooks: " + (f != nullptr ? f->item_name : string ("lambda")) + ": " + IntToStr (hook_funcs.size () - 1 - at) + " functions inside it not closed");
   HookFunc * h = hook_funcs [at];
   while (hook_funcs.size () > at) hook_funcs.pop ();
   if (h->pass != nullptr)
   {
      // the body was lowered while it was read: nothing is left for the close (a body that is
      // not the one the function got, or not closed, is an error of the hooks)
      if (h->closed && f != nullptr && f->body == h->top)
      {
         parser_stream_done (f);
         hook_streamed ++;
      }
      else err_putln ("error: the body of " + (f != nullptr ? f->item_name : string ("?")) + " lowered while it was read is not its body");
      delete h->pass;
      h->pass = nullptr;
   }
   bool streamed = h->closed;
   if (! cmm_sw.dbg_hooks) { delete h; return; }
   if (f == nullptr || streamed) return;   // (the tree is lowered: compared with -fno-stream-lowering)   // (a lambda: its body is lowered when it is a function - comp-lambda.cc)
   if (f->body == nullptr)
   {
      // (a body of a header read on demand is stored after the close: lib_lazy_body of comp-lib.cc;
      //  a body that is thrown away)
      if (h->kinds.size () > 0) hook_no_body ++;
      return;
   }
   // (a pattern of a function template of a library header: an empty body stands for its tokens)
   if (h->kinds.size () == 0 && (f->body->body == nullptr || f->body->body->first == nullptr)) return;
   Sequence <int> kinds;
   Sequence <CmmBasic *> nodes;
   hook_expect (f->body, kinds, nodes);
   hook_checked ++;
   int k = 0;
   while (k < kinds.size () && k < h->kinds.size () && kinds [k] == h->kinds [k] && nodes [k] == h->nodes [k]) k ++;
   if (k == kinds.size () && k == h->kinds.size ()) return;
   hook_differ ++;
   CmmBasic * n = k < h->nodes.size () ? h->nodes [k] : (k < nodes.size () ? nodes [k] : (CmmBasic *) f);
   err_putln ("hooks: " + f->item_name + " (" + recallFileName (f->src_file) + ":" + IntToStr (f->src_line) + "): event " + IntToStr (k) +
              " of " + IntToStr (kinds.size ()) + " expected, " + IntToStr (h->kinds.size ()) + " seen; seen kind " +
              (k < h->kinds.size () ? IntToStr (h->kinds [k]) : string ("-")) + ", expected " + (k < kinds.size () ? IntToStr (kinds [k]) : string ("-")) +
              " at line " + IntToStr (n->src_line));
}

void hook_report ()
{
   if (! cmm_sw.dbg_hooks) return;
   err_putln ("hooks: " + IntToStr (hook_streamed) + " bodies lowered while read, " + IntToStr (hook_at_close) + " at the close (the lifetime tried first)");
   err_putln ("hooks: inside them " + IntToStr (hook_lists) + " blocks and " + IntToStr (hook_heads) + " heads lowered while read, " + IntToStr (hook_plain) + " left to the walk");
   err_putln ("hooks: " + IntToStr (hook_checked) + " bodies, " + IntToStr (hook_differ) + " differ, " + IntToStr (hook_no_body) + " not stored at the close, " + IntToStr (hook_funcs.size ()) + " left open");
}

CLOSE_NAMESPACE

// kate: indent-width 3; show-tabs true; replace-tabs true; remove-trailing-spaces all
