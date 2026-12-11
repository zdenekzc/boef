/* operator-lower.h - class OperatorLower: declarations (docs/refactoring.md R7).
   The methods are defined in comp-lower.cc, which includes this file at the place
   of the class (inside the namespace, after the types the class uses). */

#ifndef OPERATOR_LOWER_H
#define OPERATOR_LOWER_H

class OperatorLower : public TreeIfc
{
public:
   Sequence <CmmSimpleDecl *> free_ops;     // operatory mimo tridy (operator_add (a, b))
   Dictionary <CmmSimpleDecl *, bool> done;
   int count;                               // prejmenovane operatory (0 => bez prepisu vyrazu)
   int casts;                               // int (x) => (int) x (functional_cast)
   CmmSimpleDecl * cur_func;   OperatorLower ();
   void rename_decl (CmmSimpleDecl * d);
   void name_dummy (CmmSimpleDecl * d);
   void name_ctor_params (CmmSimpleDecl * d);
   void collect_class (CmmClass * cls);
   void collect (CmmItemSect * list);
   void methods (CmmClass * cls, string name, int params, Sequence <CmmSimpleDecl *> & result);

   static void place (CmmBasic * node, CmmBasic * from)
   {
      node->src_file = from->src_file;
      node->src_line = from->src_line;
      node->src_col = from->src_col;
   }

   CmmExpr * functional_cast (CmmExpr * e);
   CmmExpr * lower (CmmExpr * e);
   CmmCallExpr * method_call (CmmExpr * obj, CmmSimpleDecl * f, CmmBasic * where);
   CmmExpr * lower_call_op (CmmCallExpr * call);
   CmmExpr * lower_arrow (CmmAccessExpr * acc);
   void explicit_call (CmmCallExpr * call);
   void member_call (CmmCallExpr * call);
   CmmItem * lower_item (CmmItem * item);
   void fix (CmmBasic * b);
   void member (CmmBasic * b);
   void add (string name, CmmBasic * value) override;
   void visit (CmmBasic * b);
};

#endif
