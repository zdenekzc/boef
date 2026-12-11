
/* product.h */

#ifndef __PROG_PRODUCT_H__
#define __PROG_PRODUCT_H__

#include "grammar.h"

OPEN_NAMESPACE


class GramProduct // produce original source
{
   // user declarations
   public:
      GramEnv * env;
      GramConfig * conf;
   private:
      StatList * io;
      GrmRule * current_rule;
      Class * current_class;
      Dictionary <List *, bool> list_dict;
      Sequence <List *> list_queue;
      StringCollection counter_dict;
      StringSequence counter_queue;
      int if_cnt;

      string conv_func_name (string type);

      void code_location (int inx, string item_id);
      void code_note (int inx, string item_id, bool start);
      void code_location_and_start_note (GrmAltItem * item, string item_id);
      void code_stop_note (GrmAltItem * item, string item_id);
      void put_style (int style);
      void put_terminal (string value);
      void put_nonterm (GrmRule * subrule, Class * type, string value);

      string subitem_name (string sequence_name);

      void review_nonterminal (GrmEbnf * ebnf, GrmAlternative * alt, GrmNonterminal * nonterm);
      void review_set_option (GrmAlternative * alt, GrmSetOption * option);
      void review_inc_option (GrmAlternative * alt, GrmIncOption * option);
      void review_alt_item (GrmEbnf * ebnf, GrmAlternative * alt, GrmAltItem * item);
      void review_alternative (GrmEbnf * ebnf, GrmAlternative * alt);
      void review_block (GrmEbnf * ebnf, GrmBlock * block);
      void review_rule (GrmRule * rule);

      void code_nonterminal (GrmNonterminal * nonterm, string prefix);
      void code_set_option (GrmSetOption * option);
      void code_inc_option (GrmIncOption * option);
      void code_ebnf (GrmEbnf * ebnf);
      void code_alt_item (GrmAltItem * item, string prefix = "");
      void code_sequence (GrmAltItem * item);
      void code_alternative (GrmAlternative * alt, string send_cond, bool need_block);
      void code_block (GrmEbnf * ebnf, GrmBlock * block);
      void code_normal_block (GrmRule * rule);

      // void code_choose_sequence (GrmRule * rule, GrmAltItem * item, int & cnt);
      void open_if (int & inx, string cond);
      void close_if ();
      string select_item_condition (GrmRule * rule, GrmNonterminal * nonterm, GrmNewOption * new_option = NULL);
      string select_condition (GrmRule * rule, GrmRule * r);
      string type_condition (GrmRule * rule, GrmNonterminal * nonterm, GrmSetOption * assign_option = NULL);
      string continue_condition (GrmNonterminal * nonterm, GrmNewOption * new_option);
      void continue_variable (GrmRule * rule, GrmNonterminal * nonterm, GrmNewOption * new_option = NULL);
      string specific_condition (GrmSetOption * assign_option, bool complete);
      void code_seq (GrmAltItem * item, GrmAltItem * stop = NULL, string prefix = "",  GrmRule * rule = NULL, GrmNonterminal * sel_nonterm = NULL);
      void code_choose_block (GrmRule * rule, bool complete);

      void code_primitive_block (GrmRule * rule);
      void code_rule (GrmRule * rule);
      void code_basic ();
      void code_expr ();
      void code_product ();
      void code_types ();

      void codeIf ();
      void setupGroup (GrmRule * rule);
      string ruleOrGroupName (string rule_name);
      string groupType (GramGroup * group);
      string ruleCondition (GrmRule * rule);
      void headerFromGroup (GramGroup * group);
      void productFromGroup (GramGroup * group);
      void ruleFromGroup (GramGroup * group, GrmRule * rule);
      void ruleFromReuseGroup (GramGroup * group, GrmRule * rule);
      void ruleFromRewriteGroup (GramGroup * group, GrmRule * rule);
      void artificialItems (GramGroup * group);
      void artificialFunctions (GramGroup * group);
      void putStore (GrmRule * rule, GrmRule * r);
      void codeStore (GrmRule * rule);
      void codeOneStore (GrmRule * rule);
      void codeMultiStore (GrmRule * rule);

   public:
      void code_output ();

   public:
      GramProduct ();
};

CLOSE_NAMESPACE

#endif /* __PROG_PRODUCT_H__ */
