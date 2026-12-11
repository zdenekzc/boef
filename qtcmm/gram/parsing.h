
/* parsing.h */

#ifndef __PROG_PARSING_H__
#define __PROG_PARSING_H__

#include "grammar.h"

OPEN_NAMESPACE

class TItem
{
   // list subitems
   private:
      TItem * first;
      TItem * last;
      TItem * prev;
      TItem * next;
      TItem * up;
   protected:
      void link (TItem * item, TItem * bef, TItem * aft);
   public:
      TItem * getFirst () { return first; }
      TItem * getLast () { return last; }
      TItem * getPrev () { return prev; }
      TItem * getNext () { return next; }
      TItem * getUp () { return up; }
      void insertFirst (TItem * item);
      void insertLast (TItem * item);
      void insertBefore (TItem * item);
      void insertAfter (TItem * item);
      void remove ();
      void removeAll ();

   // user declarations
   public:
      char key;
      bool used;
      bool complete;
      string name;
      string value;

   public:
      TItem ();
      virtual ~TItem ();
};

/* ---------------------------------------------------------------------- */

class GramParsing // produce parser
{
   public:
      GramEnv * env;
      GramConfig * conf;

   private:
      GrmRule * current_rule;
      Function * current_method;

      StatList * current_code;

      string current_variable;
      GrmEbnf_Mark current_mark;

      int cond_count;

      StringDictionary symbol_set_dict;
      int symbol_set_count;

   private:
      Stat * produce_keywords (TItem * item, int level = 0);

      void code_symbol_type ();
      void code_symbol_conv ();

      Stat * produce_delimiters (TItem * item, int level = 0);

      void code_keywords ();
      void code_delimiters ();

      string ascii_key (GramSet * s);
      string condition_set (GramSet * s);
      Expr * condition_expr (GramSet * s);

      void concat_subrule_symbols (string subrule_name, GramSet * result);
      void concat_term_symbol (string term_name, GramSet * result);
      void concat_primitive_symbol (string term_name, GramSet * result);

      GramSet * alt_symbols (GrmAlternative * alt);
      GramSet * block_symbols (GrmBlock * block);

      GramSet * primitive_rule_symbols (GrmRule * rule);
      void rule_symbols (GrmRule * rule);

      bool simple_item (GrmAltItem * item);
      bool superfluous_syntactic_predicate (GrmBlock * block);
      bool simple_syntactic_predicate (GrmBlock * block);
      Expr * syntactic_predicate_expr (GrmAltItem * item);
      void syntactic_predicate_item (GrmAltItem * item, Expr * & expr, Stat * & stat);
      void syntactic_predicate_alt (GrmAlternative * alt, Expr * & expr, Stat * & stat);
      Expr * syntactic_predicate_condition (GrmBlock * block);
      void pred_nonterminal (GrmNonterminal * nonterm);
      void pred_alt_item (GrmAltItem * item);
      void pred_alt (GrmAlternative * alt);
      void pred_block (GrmBlock * block);

      // Expr * try_option_condition (GrmTryOption * option);

      Expr * semantic_predicate_condition (GrmSemanticPredicate * predicate);

      Expr * additional_condition (GrmAlternative * alt);
      Expr * cont_expr ();
      Expr * cont_condition (Expr * expr);
      Expr * alt_condition_expr (GrmAlternative * alt);
      Expr * alt_condition (GrmAlternative * alt);

      void code_location (int inx, string item_id);
      void code_store_first_location (string item_id);
      void code_note (int inx, string item_id, bool start);
      void code_location_and_start_note (GrmAltItem * item, string item_id);
      void code_stop_note (GrmAltItem * item, string item_id);

      void stack_push (string value);
      void stack_pop (/* string value */);


      string terminal_name (string value);

      void put_terminal (string value);
      void put_nonterm (GrmRule * subrule, string value);
      void code_terminal (GrmTerminal * term);
      void code_nonterminal (GrmNonterminal * nonterm);
      void code_new_option (GrmNewOption * option);
      void code_set_option (GrmSetOption * option);
      void code_inc_option (GrmIncOption * option);
      void code_invoke_option (GrmInvokeOption * option);
      void code_execute_option (GrmExecuteOption * option);

      void code_ebnf (GrmEbnf * ebnf);
      void code_item (GrmAltItem * item);
      void code_alt_item (GrmAltItem * item);
      void code_alt (GrmAlternative * alt);
      void code_block (GrmBlock * block);

      void calculate_level (GrmRule * rule);

      void code_primitive_rule (GrmRule * rule);
      void code_normal_block (GrmRule * cont);
      void code_rule (GrmRule * rule);

      void execute_method (StringDictionary & func_dict, bool no_param = false);

      void code_lexer ();
      void code_parser ();

   public:
      void code_output ();

   public:
      GramParsing ();
};

CLOSE_NAMESPACE

#endif /* __PROG_PARSING_H__ */
