
/* gram_scan.h */

#ifndef __PROG_SCAN_H__
#define __PROG_SCAN_H__

#include "grammar.h"

OPEN_NAMESPACE

class GramScan // first pass - type names
{
   public:
      GramEnv * env;
      GramConfig * conf;

   private:
      GrmRule * current_rule;
      int current_level;

   private:
      void scan_custom_options (GrmCustom * custom);
      void scan_block (GrmBlock * block);

      void scan_rule (GrmRule * rule);
      void scan_rules ();

   public:
      void scan_grammar ();

   public:
      GramScan ();
};

CLOSE_NAMESPACE

#endif /* __PROG_SCAN_H__ */
