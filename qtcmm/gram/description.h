
/* description.h */

#ifndef __PROG_DESCRIPTION_H__
#define __PROG_DESCRIPTION_H__

#include "grammar.h"

OPEN_NAMESPACE

class GramDescription // description of generated classes
{
   public:
      GramEnv * env;
      GramConfig * conf;

   private:
      TextOutput io;


   private:
      void code_enum_type (EnumType * type);
      void code_class (Class * cls);

      void process_terminal (GrmTerminal * term);
      void process_nonterminal (GrmNonterminal * nonterm);
      void process_item (GrmAltItem * item);
      void process_alternative (GrmAlternative * alt);
      void process_ebnf (GrmEbnf * ebnf);
      void process_block (GrmBlock * block);
      void process_rule (GrmRule * rule);

   public:
      void code_output ();

      GramDescription ();
};

CLOSE_NAMESPACE

#endif /* __PROG_DESCRIPTION_H__ */
