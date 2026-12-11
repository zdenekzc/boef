
/* gram_parser.h */

#ifndef __PROG_GRAM_PARSER_H__
#define __PROG_GRAM_PARSER_H__

#include "gram_lexer.h"

OPEN_NAMESPACE

class GramParser  : public GramLexer
{
   public:
      GrmRule * rule ();

   private:
      void custom (GrmRule * rule);
      GrmCustomItem * custom_item ();
      void primitive_rule (GrmRule * rule);

      GrmBlock * block ();
      GrmAlternative * alternative ();
      GrmAltItem * alternative_item ();
      GrmEbnf * ebnf ();
      GrmSyntacticPredicate * syntactic_predicate ();
      GrmSemanticPredicate * semantic_predicate ();
      GrmTerminal * terminal ();
      GrmNonterminal * nonterminal ();
      GrmNonterminal * nonterminal_option ();

      GrmNewOption * new_option ();
      GrmStoreOption * store_option ();
      GrmSilentOption * silent_option ();
      GrmAdditionalOption * additional_option ();
      GrmSetOption * set_option ();
      GrmIncOption * inc_option ();
      GrmInvokeOption * invoke_option ();
      GrmExecuteOption * execute_option ();
      GrmRedudantOption * redudant_option ();
      GrmLocationOption * location_option ();
      GrmStyleOption * style_option ();

   public:
      GramParser ();
};

CLOSE_NAMESPACE

#endif /* __PROG_GRAM_PARSER_H__ */
