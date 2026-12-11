
/* gram_decl.h */

#ifndef __PROG_GRAM_DECL_H__
#define __PROG_GRAM_DECL_H__

#include "grammar.h"

OPEN_NAMESPACE

class GramDecl // second pass - declarations
{
   public:
      GramEnv * env;
      GramConfig * conf;

   private:
      GrmRule * current_rule;
      Class * current_class;
      int last_note_index;

   private:
      int allocate_note (Class * type);
      void location_and_notes (GrmAltItem * item, Class * type);
      void cond_location_and_notes (GrmAltItem * item, Class * type);

      void declare_get_first_location (Class * cls);
      void declare_location_and_notes ();

      void declare_terminal (string s);

   private:
      void check_return_block (GrmBlock * block);
      void check_select_block (GrmBlock * block);

      void check_choose_block (GrmBlock * block);
      void check_continue_block (GrmAlternative * above_alt, GrmBlock * block);
      void check_specific_block (GrmAlternative * above_alt, GrmBlock * block);

      void check_rule (GrmRule * rule);

      void check_class_compatibility (Class * target_cls, Class * source_cls);
      void check_compatibility (GrmRule * target_rule, GrmRule * source_rule);

      void process_terminal (GrmTerminal * term);
      void process_nonterminal (GrmAlternative * alt, GrmNonterminal * nonterm);
      void process_new_option (GrmNewOption * option);
      void process_store_option (GrmStoreOption * option);
      void process_set_option (GrmSetOption * option);
      void process_inc_option (GrmIncOption * option);
      void process_invoke_option (GrmInvokeOption * option);
      void process_execute_option (GrmExecuteOption * option);
      void process_location_option (GrmLocationOption * option);
      void process_semantic_predicate (GrmSemanticPredicate * item);
      void process_block (GrmBlock * block);

      void process_execute_method (StringDictionary & func_dict, bool no_params = false, bool by_ref = false);
      void process_predicate_method (StringDictionary & func_dict);

      void process_rule (GrmRule * rule);
      void process_rules ();

   public:
      void process_grammar ();

   public:
      GramDecl ();
};

CLOSE_NAMESPACE

#endif /* __PROG_GRAM_DECL_H__ */
