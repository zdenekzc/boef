
/* gram_scan.cc */

#include "gram_scan.h"

#include "str.h"
#include "conv.h"
#include "inf.h"

OPEN_NAMESPACE

/* GramScan */

GramScan::GramScan () :
   env (NULL),
   conf (NULL),
   current_rule (NULL),
   current_level (0)
{ }

/****************************** RULE OPTIONS ******************************/

void GramScan::scan_custom_options (GrmCustom * custom)
{
   assert (current_rule != NULL);

   GrmCustomItem * item = custom->first;
   while (item != NULL)
   {
      string key = item->name;

      if (key == "send")
      {
         // modify rule
         if (! conf->ignore_send_options)
            current_rule->custom_send = true;
      }
      else if (key == "no_send")
      {
         if (! conf->ignore_send_options)
            current_rule->custom_no_send = true;
      }
      else if (key == "internal_send")
      {
         if (! conf->ignore_send_options)
            current_rule->custom_internal_send = true;
      }
      else if (key == "open_close_send")
      {
         if (! conf->ignore_send_options)
            current_rule->custom_open_close_send = true;
      }
      else if (key == "output") // !? not in inp
      {
         if (! conf->ignore_output_options)
            current_rule->custom_send = true;
        // "output" is similar to "send"
        // "send" is controlled by ignore_send_options
        // "output" is controlled by ignore_output_options
      }
      else if (key == "internal_output") // !? not in inp
      {
         if (! conf->ignore_output_options)
            current_rule->custom_internal_send = true;
      }
      else if (key == "subst" ||
               key == "list_subst" ||
               key == "produce" ||
               key == "no_produce" ||
               key == "private"
               )
      {
         if (! conf->ignore_send_options)
         {
            // modify structure type
            Class * t = current_rule->rule_class;
            if (t == NULL)
               gram_error_item ("Invalid custom key: " + key, item);

            if (key == "subst")
               t->custom_subst = true;
            else if (key == "list_subst")
               t->custom_list_subst = true;
            else if (key == "produce")
               t->custom_produce = true;
            else if (key == "no_produce")
              t->custom_no_produce = true;
            else if (key == "private")
              t->custom_private = true;

            // info ("set " + t->Name + "." + key);
         }
      }
      else gram_error_item ("Unknown custom key: " + key, item);

      item = item->next;
   }
}

/****************************** NEW OPTIONS *******************************/

void GramScan::scan_block (GrmBlock * block)
{
   current_level ++;
   GrmAlternative * alt = block->first;
   while (alt != NULL)
   {
      alt->level = current_level;
      GrmAltItem * item = alt->first;
      while (item != NULL)
      {
         GrmEbnf * ebnf = item->conv_GrmEbnf ();
         if (ebnf != NULL)
            scan_block (ebnf->block);

         GrmNewOption * new_option = item->conv_GrmNewOption ();
         if (new_option != NULL)
            env->create_class (new_option->type_name, new_option->super_name);

         GrmAdditionalOption * extra = item->conv_GrmAdditionalOption ();

         // next item (item could be removed)
         item = item->next;

         // move additional option to block
         if (extra != NULL)
         {
            extra->remove ();
            if (block->additional == NULL)
               block->additional = new GrmAlternative ();
            block->additional->add (extra);
         }

         // move syntactic predicate
         if (ebnf != NULL && ebnf->mark == implies_mark)
         {
             GrmSyntacticPredicate * spec = new GrmSyntacticPredicate;
             spec->block = ebnf->block;
             ebnf->insertBefore (spec);
             ebnf->remove ();
             ebnf->block = NULL;
             delete ebnf;
         }
      }
      alt = alt->next;
   }
   current_level --;
}

/********************************* RULES **********************************/

void GramScan::scan_rule (GrmRule * rule)
{
   current_rule = rule;
   current_level = 0;

   env->create_rule (rule);

   // declare class
   if (rule->mode != primitive_mode)
   {
      current_rule->rule_class =
         env->create_class (rule->class_name, rule->super_name);

      scan_block (rule->block);
   }

   scan_custom_options (rule->custom);
}

void GramScan::scan_rules ()
{
   GrmRule * rule = env->getFirstRule ();
   while (rule != NULL)
   {
      set_point (rule);
      scan_rule (rule);

      current_rule = NULL;
      rule = rule->next;
   }

   int alias_cnt = env->alias_list.size ();
   for (int inx = 0; inx < alias_cnt ; inx ++)
   {
       GramTypeAlias * alias = env->alias_list.get (inx);
       string code = "typedef " + alias->type_name + " " + alias->alias_name + ";";
       env->common_module->addSimpleDecl (intf, code, type_alias_group);
   }

   int grp_cnt = env->group_list.size ();
   for (int grp_inx = 0; grp_inx < grp_cnt; grp_inx ++)
   {
      GramGroup * group =  env->group_list.get (grp_inx);
      int cnt = group->artificial_list.size ();
      for (int inx = 0; inx < cnt; inx ++)
      {
          GramArtificialItem * artificial = group->artificial_list.get (inx);
          Class * cls = env->create_class (artificial->type_name, group->from_type);
          Class * above = env->find_class (group->from_type);
          env->common_module->define_conversion (above, cls);
          env->define_tag (cls, artificial->tag_name, artificial->tag_value);
      }
   }
}

/* ---------------------------------------------------------------------- */

void GramScan::scan_grammar ()
{
   scan_rules ();
}

/* ---------------------------------------------------------------------- */

CLOSE_NAMESPACE
