/* lifetime-lowering.h - class LifetimeLowering: declarations (docs/refactoring.md R7).
   The methods are defined in lower-lifetime.cc, which includes this file at the place
   of the class (inside the namespace, after the types the class uses). */

#ifndef LIFETIME_LOWERING_H
#define LIFETIME_LOWERING_H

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
   Dictionary <string, LabelLive *> label_live;   // label => live variables there (checking walk)
   int ret_counter = 0;                  // numbering of hidden return variables

   bool managed (CmmSimpleDecl * d);
   bool scalar_result (CmmType * t);
   CmmCompoundStat * return_with_value (CmmReturnStat * r);
   bool clean_result (CmmType * t);
   CmmReturnCleanStat * clean_return (CmmReturnStat * r);
   CmmDestroyStat * destroy (CmmSimpleDecl * var, CmmBasic * where);
   void destroys (Sequence <CmmItem *> & out, int from, CmmBasic * where);
   void block (CmmItemSect * body, int base = -1);
   void declare (CmmSimpleDecl * d);
   bool head_managed (CmmSimpleDecl * d);
   CmmCompoundStat * decl_block (CmmSimpleDecl * d, CmmItem * stat);
   CmmSimpleStat * cond_use (CmmSimpleDecl * d);
   CmmSimpleDecl * cond_decl (CmmItem * cond);

   /* ---- declarations in for / if / switch / while heads ---- */

   CmmItem * hoist_for (CmmItem * item);
   void hoist_list (CmmItemSect * body);
   void label (CmmLabelStat * l);
   int goto_mark (CmmGotoStat * g);
   void statement (CmmItem * item);
   CmmCompoundStat * wrap_statement (CmmItem * item);
   void loop (CmmItem * & body);
   void child (CmmItem * & slot);
   bool managed_param (CmmSimpleDecl * p);
   void function (CmmSimpleDecl * f);
};

#endif
