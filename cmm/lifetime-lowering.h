/* lifetime-lowering.h - class LifetimeLowering: declarations (docs/refactoring.md R7).
   The methods are defined in lower-lifetime.cc, which includes this file at the place
   of the class (inside the namespace, after the types the class uses). */

#ifndef LIFETIME_LOWERING_H
#define LIFETIME_LOWERING_H

class PendingChild;   // lower-lifetime.cc
class LabelLive;   // lower-lifetime.cc (declared here: the header is also read alone, qview/build-cmm-real.sh)

class LifetimeLowering
{
public:
   Sequence <CmmSimpleDecl *> live;      // managed variables of the enclosing blocks, outer first
   Sequence <int> break_marks;           // live.size () at the start of each loop / switch
   Sequence <int> continue_marks;        // live.size () at the start of each loop
   bool apply = false;                   // false: only check whether the function can be lowered
   bool clean_returns = false;           // the backend runs CmmReturnCleanStat (non-scalar results)
   bool failed = false;                  // the function cannot be lowered
   int inserted = 0;                     // number of CmmDestroyStat nodes created
   CmmType * fn_result = nullptr;        // result type of the function being lowered
   Dictionary <string, LabelLive *> label_live;   // label => live variables there (the labels read so far)
   Sequence <CmmGotoStat *> wait_gotos;  // goto forward: the jumps that wait for their label (nullptr: done)
   Sequence <LabelLive *> wait_live;     // the variables alive at each of them
   Dictionary <CmmBasic *, bool> range_reported;   // for (T x : s) left in the tree: reported once
   bool with_ctors = false;              // the walk does the temporary objects (TempObjects) and chooses the
                                         // constructors (CtorSites) for each statement
   CmmSimpleDecl * func = nullptr;       // the function and the class given to the lowering
   CmmClass * func_class = nullptr;
   bool with_cond = false;               // the walk does c ? A : B of a class (CondTemps) for each statement
   bool with_life = true;                // the walk does the lifetime (false: only the other parts)
   bool raw = false;                     // in statements made by the other parts: only the lifetime

   bool managed (CmmSimpleDecl * d);
   bool scalar_result (CmmType * t);
   CmmCompoundStat * return_with_value (CmmReturnStat * r);
   bool clean_result (CmmType * t);
   CmmReturnCleanStat * clean_return (CmmReturnStat * r);
   CmmItem * destroy (CmmSimpleDecl * var, CmmBasic * where);
   void destroys (Sequence <CmmItem *> & out, int from, CmmBasic * where);
   void destroys_before (CmmItem * at, int from, CmmBasic * where);
   CmmItem * hoist_in_list (CmmItemSect * body, CmmItem * item);
   bool own_parts (CmmItem * item);
   CmmItem * parts_in_list (CmmItemSect * body, CmmItem * item);
   void decl_temps (CmmItem * first, CmmItem * item, Sequence <CmmSimpleDecl *> & temps);
   void decl_temps_end (CmmItem * item, Sequence <CmmSimpleDecl *> & temps);
   CmmItem * parts_slot (CmmItem * item);
   void return_moved (CmmReturnStat * r);
   int return_named (CmmReturnStat * r);
   bool one (CmmItemSect * body, CmmItem * item);
   void block (CmmItemSect * body, int base = -1);
   bool block_jump = false;              // the last statement given to block_item was a jump
   CmmItem * block_item (CmmItemSect * body, CmmItem * item);
   void block_end (CmmItemSect * body, int mark, bool jump);
   Sequence <CmmSimpleDecl *> owned;     // the parameters the function destroys (start)
   bool start (CmmSimpleDecl * f);
   bool head_in_list (CmmItemSect * body, CmmItem * item, Sequence <CmmItem * *> & moved);
   CmmItem * head_in_slot (CmmItem * item, Sequence <CmmItem * *> & moved);
   bool stream_start (CmmSimpleDecl * f);
   void stream_end (CmmItemSect * body, bool jump);
   void declare (CmmSimpleDecl * d);
   bool head_managed (CmmSimpleDecl * d);
   CmmCompoundStat * decl_block (CmmSimpleDecl * d, CmmItem * stat);
   CmmSimpleStat * cond_use (CmmSimpleDecl * d);
   CmmSimpleDecl * cond_decl (CmmItem * cond);

   /* ---- declarations in for / if / switch / while heads ---- */

   CmmItem * hoist_one (CmmItem * item);
   CmmItem * hoist_for (CmmItem * item);
   void hoist_list (CmmItemSect * body);
   void label (CmmLabelStat * l);
   int goto_mark (CmmGotoStat * g);
   void goto_error (CmmGotoStat * g, CmmSimpleDecl * var);
   void statement (CmmItem * item);
   CmmCompoundStat * wrap_statement (CmmItem * item);
   void loop (CmmItem * & body);
   Sequence <PendingChild *> pending;    // the statements inside put off until the head is done
   void child (CmmItem * & slot);
   void child_now (CmmItem * & slot);
   void drain (int from);
   void child_life (CmmItem * & slot);
   bool managed_param (CmmSimpleDecl * p);
   void function (CmmSimpleDecl * f);
};

#endif
