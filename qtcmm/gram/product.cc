
/* product.cc */

#include "product.h"
#include "grammar.h"

#include "str.h"
#include "inf.h"


OPEN_NAMESPACE

/* GramProduct */

GramProduct::GramProduct () :
   env (NULL),
   conf (NULL),
   io (NULL),
   current_rule (NULL),
   current_class (NULL),
   list_dict (),
   list_queue (),
   counter_dict (),
   counter_queue (),
   if_cnt (0)
{ }

string GramProduct::conv_func_name (string type)
{
    return env->common_module->conv_func_name (type);
}

/********************************** CONDITIONS **********************************/

string and_cond (string a, string b)
{
   string result = "";

   if (a == "")
      result = b;
   else if (b == "")
      result = a;
   else
      result = a + " && " + b;

   return result;
}

string or_cond (string a, string b)
{
   string result = "";

   if (a == "")
      result = b;
   else if (b == "")
      result = a;
   else
      result = a + " || " + b;

   return result;
}

string GramProduct::subitem_name (string sequence_name)
{
   if (sequence_name == conf->default_sequence)
       return conf->default_subitem;
   else
       return conf->subitem_prefix + sequence_name;
}

/* ---------------------------------------------------------------------- */

void GramProduct::review_nonterminal (GrmEbnf * ebnf, GrmAlternative * alt, GrmNonterminal * nonterm)
{
   string item = conf->param_prefix + "param";
   GrmNonterminal_Kind kind = nonterm->kind;
   GrmRule * r = nonterm->rule_ref; // sub-rule

   if (kind == labeled_field)
   {
       string field = nonterm->field_label;
       string cond = "";

       if (r->rule_class == NULL)
          cond = item + "->" + field + " != " + quoteStr ("");
       else
          cond = item + "->" + field + " != NULL";

       alt->local_cond = and_cond (alt->local_cond, cond);
   }
   else if (kind == insert_field || kind == add_field)
   {
      string subitem = subitem_name (nonterm->sequence_name);
      List * list = current_class->findList (nonterm->sequence_name);

      if (! list_dict.contains (list))
      {
         list_dict.store (list, true);
         list_queue.add (list);
      }

      string cond = "";

      if (ebnf != NULL)
      {
         if (ebnf->mark == asterisk_mark ||
             ebnf->mark == plus_mark ||
             ebnf->mark == question_mark)
         {
            cond = subitem + " != NULL";
         }
      }

      alt->local_cond = and_cond (alt->local_cond, cond);
      alt->loop_cond = and_cond (alt->loop_cond, cond);
   }
   else if (kind == continue_field)
   {
      string type_name = r->type_name ();
      string stored_field = conf->field_prefix + r->store_name;
      string conv_func = conv_func_name (r->type_name ());

      string cond = item + "->" + conv_func + " () != NULL";
      alt->local_cond = and_cond (alt->local_cond, cond);
   }
}

void GramProduct::review_set_option (GrmAlternative * alt, GrmSetOption * option)
{
   string item = conf->param_prefix + "param";
   string name = conf->field_prefix + option->name;
   string value = option->value;
   string cond;

   // condition for <set name=value>
   if (value == "true")
      cond = item + "->" + name ;
   else if (value == "false")
      cond = "! " + item + "->" + name ;
   else
      cond = item + "->" + name + " == " + value;

   alt->local_cond = and_cond (alt->local_cond, cond);
   alt->assign_cond = and_cond (alt->assign_cond, cond);
}

void GramProduct::review_inc_option (GrmAlternative * alt, GrmIncOption * option)
{
   string name = option->name;
   string counter = conf->counter_prefix + name;
   string item = conf->param_prefix + "param";
   string field = conf->field_prefix + name;

   if (! counter_dict.contains (name))
   {
      counter_dict.store (name, true);
      counter_queue.add (name);
   }

   string cond = counter + " < " + item + "->" + field;
   alt->local_cond = and_cond (alt->local_cond, cond);
   alt->counter_cond = and_cond (alt->counter_cond, cond);
}

/* ---------------------------------------------------------------------- */

void GramProduct::review_alt_item (GrmEbnf * above_ebnf, GrmAlternative * alt, GrmAltItem * item)
{
   if (item->conv_GrmNonterminal() != NULL)
   {
      GrmNonterminal * nonterm = item->conv_GrmNonterminal();
      review_nonterminal (above_ebnf, alt, nonterm);
      if (nonterm->kind == select_field || nonterm->kind == choose_field || nonterm->kind == continue_field)
         current_class = nonterm->rule_ref->rule_class;
   }
   else if (item->conv_GrmEbnf () != NULL)
   {
      GrmEbnf * ebnf = item->conv_GrmEbnf ();
      review_block (ebnf, ebnf->block);

      /* povinna skupina ( a <set x = true> | b <set y = true> ) - kazda alternativa
         ma podminku => vnejsi alternativa ma podminku x || y
         (napr. ( '=' ( '0' <set a> | "delete" <set b> ) )? - '=' jen s nekterou z nich) */
      if (ebnf->mark == none_mark && ebnf->block != NULL && ebnf->block->first != NULL)
      {
         string cond = "";
         bool all = true;
         for (GrmAlternative * a = ebnf->block->first; a != NULL; a = a->next)
         {
            if (a->local_cond == "") all = false;
            else cond = or_cond (cond, a->local_cond);
         }
         if (all && cond != "")
            alt->local_cond = and_cond (alt->local_cond, "(" + cond + ")");
      }
   }
   else if (item->conv_GrmNewOption () != NULL)
   {
      GrmNewOption * option = item->conv_GrmNewOption ();
      current_class = env->find_class (option->type_name);
   }
   else if (item->conv_GrmSetOption () != NULL)
   {
      GrmSetOption * option = item->conv_GrmSetOption ();
      review_set_option (alt, option);
   }
   else if (item->conv_GrmIncOption () != NULL)
   {
      GrmIncOption * option = item->conv_GrmIncOption ();
      review_inc_option (alt, option);
   }
}

void GramProduct::review_alternative (GrmEbnf * ebnf, GrmAlternative * alt)
{
   alt->local_cond = "";
   alt->loop_cond = "";
   alt->counter_cond = "";
   alt->assign_cond = "";

   GrmAltItem * item = alt->first;
   while (item != NULL)
   {
      review_alt_item (ebnf, alt, item);
      item = item->next;
   }
}

void GramProduct::review_block (GrmEbnf * ebnf, GrmBlock * block)
{
   Class * save_class = current_class;
   GrmAlternative * alt = block->first;
   while (alt != NULL)
   {
      review_alternative (ebnf, alt);
      alt = alt->next;
      current_class = save_class;
   }
}

void GramProduct::review_rule (GrmRule * rule)
{
   list_dict.clear ();
   list_queue.clear ();

   counter_dict.clear ();
   counter_queue.clear ();

   if (rule->mode != primitive_mode)
      review_block (NULL, rule->block);
}

/****************************** CODE OUTPUT *******************************/

void GramProduct::code_location (int inx, string item_id)
{
   if (inx != 0 && conf->locations && ! conf->ignore_locations)
   {
      string sendLocation = conf->util_func_prefix + "sendLocation";
      string subitem_id = env->locationName (inx);
      io->putLn (sendLocation + " (" + item_id + "->" + subitem_id + ");");
   }
}

void GramProduct::code_note (int inx, string item_id, bool start)
{
   if (inx != 0 &&
       conf->notes &&
       (start || ! conf->only_start_notes) &&
       ! conf->ignore_notes)
   {
      string proc_id, subitem_id;

      if (start)
      {
         proc_id = conf->util_func_prefix + "sendStartNote";
         subitem_id = env->startNoteName (inx);
      }
      else
      {
         proc_id = conf->util_func_prefix + "sendStopNote";
         subitem_id = env->stopNoteName (inx);
      }

      io->putLn (proc_id + " (" + item_id + "->" + subitem_id + ");");
   }
}

void GramProduct::code_location_and_start_note (GrmAltItem * item, string item_id)
{
   code_note (item->note_index, item_id, true);
   code_location (item->note_index, item_id);
}

void GramProduct::code_stop_note (GrmAltItem * item, string item_id)
{
   code_note (item->note_index, item_id, false);
}

/* ---------------------------------------------------------------------- */

void GramProduct::put_terminal (string value)
{
   value = env->strip_quotes (value);

   string send = conf->util_func_prefix + "send";
   string value_as_str = quoteStr (value);
   io->putLn (send + " (" + value_as_str + ");");
}

/* ---------------------------------------------------------------------- */

void GramProduct::put_nonterm (GrmRule * subrule,
                               Class * type,
                               string value)
{
   if (subrule->custom_no_send)
   {
      io->putLn ("assert (false);");
   }
   else
   {
      string conv_func = "";

      if (subrule->rule_class != type)
      {
         assert (type != NULL);
         if (! type->is_derived_from (subrule->rule_class))
            conv_func = conv_func_name (subrule->rule_class->name);
      }

      string send;
      if (subrule->subst_group != NULL)
          send = conf->send_func_prefix + subrule->subst_group->group_name;
      else
          send = conf->send_func_prefix + subrule->name;

      if (conv_func != "")
         io->putLn (send + " (" + value + "->" + conv_func + " ());");
      else
         io->putLn (send + " (" + value + ");");
   }
}

/* ---------------------------------------------------------------------- */

void GramProduct::code_nonterminal (GrmNonterminal * nonterm, string prefix)
{
   string item = conf->param_prefix + "param" + prefix;
   GrmNonterminal_Kind kind = nonterm->kind;

   // GrmRule * r = env->find_rule (nonterm->name); // sub-rule
   GrmRule * r = nonterm->rule_ref; // sub-rule

   if (kind == labeled_field)
   {
      // code
      put_nonterm (r, r->rule_class,
                   item + "->" + conf->field_prefix + nonterm->field_label);
   }
   else if (kind == insert_field || kind == add_field)
   {
      string subitem = subitem_name (nonterm->sequence_name);

      put_nonterm (r, r->rule_class, subitem);

      List * list = current_class->findList (nonterm->sequence_name);
      string next_field = list->next;
      io->putLn (subitem + " = " + subitem + "->" + next_field + ";");
   }
   else if (kind == call_field || kind == return_field)
   {
      put_nonterm (r, current_class, item);
   }
   else if (kind == select_field)
   {
      put_nonterm (r, current_class, item);
   }
   else if (kind == choose_field)
   {
      put_nonterm (r,  current_class, item);
   }
   else if (kind == continue_field)
   {
      put_nonterm (r,  current_class, item);
   }
   else if (kind == anonymous_field)
   {
       gram_error_nonterminal ("Anonymous field not allowed here", nonterm);
   }
   else gram_error_nonterminal ("Internal grammar error (1)", nonterm);
}

/* ---------------------------------------------------------------------- */

void GramProduct::code_set_option (GrmSetOption * option)
{
   string item = conf->param_prefix + "param";
   string name = conf->field_prefix + option->name;
   string value = option->value;
}

void GramProduct::code_inc_option (GrmIncOption * option)
{
   string name = conf->field_prefix + option->name;
   string counter = conf->counter_prefix + name;

   io->putLn (counter + " ++;");
}

/* ---------------------------------------------------------------------- */

void GramProduct::put_style (int style)
{
   string txt = "";

   switch (style)
   {
      case space_style:           txt = "style_space";         break;
      case no_space_style:        txt = "style_no_space";      break;
      case new_line_style:        txt = "style_new_line";      break;
      case empty_line_style:      txt = "style_empty_line";    break;
      case no_empty_line_style:   txt = "style_no_empty_line"; break;
      case indent_style:          txt = "style_indent";        break;
      case unindent_style:        txt = "style_unindent";      break;
   }

   string func = conf->util_func_prefix + txt;
   io->putLn (func + " ();");
}

/********************************* BLOCK **********************************/

void GramProduct::code_ebnf (GrmEbnf * ebnf)
{
   code_block (ebnf, ebnf->block);
}

void GramProduct::code_alt_item (GrmAltItem * item, string prefix)
{
   set_point (item);

   if (item->conv_GrmTerminal () != NULL)
   {
      // terminal
      GrmTerminal * term = item->conv_GrmTerminal ();
      put_terminal (term->value);
   }
   else if (item->conv_GrmNonterminal () != NULL)
   {
      // nonterminal
      GrmNonterminal * nonterm = item->conv_GrmNonterminal ();
      code_nonterminal (nonterm, prefix);
      if (nonterm->kind == select_field || nonterm->kind == choose_field || nonterm->kind == continue_field)
         current_class = nonterm->rule_ref->rule_class;
   }
   else if (item->conv_GrmEbnf () != NULL)
   {
      // ebnf
      GrmEbnf * ebnf = item->conv_GrmEbnf ();
      code_ebnf (ebnf);
   }
   else if (item->conv_GrmNewOption () != NULL)
   {
      GrmNewOption * option = item->conv_GrmNewOption ();
      current_class = env->find_class (option->type_name);
   }
   else if (item->conv_GrmSetOption () != NULL)
   {
      GrmSetOption * option = item->conv_GrmSetOption ();
      code_set_option (option);
   }
   else if (item->conv_GrmIncOption () != NULL)
   {
      GrmIncOption * option = item->conv_GrmIncOption ();
      code_inc_option (option);
   }
   else if (item->conv_GrmStyleOption () != NULL)
   {
      GrmStyleOption * option = item->conv_GrmStyleOption ();
      put_style (option->style);
   }
}

void GramProduct::code_sequence (GrmAltItem * item)
{
   bool redudant_item = false;
   while (item != NULL)
   {
      if (item->index_allocated)
         code_location_and_start_note (item, conf->param_prefix + "param");

      // code and condition for alternative item
      if (! redudant_item)
         code_alt_item (item);

      if (item->index_allocated)
         code_stop_note (item, conf->param_prefix + "param");

      redudant_item = (item->conv_GrmRedudantOption () != NULL);
      item = item->next;
   }
}

void GramProduct::code_alternative (GrmAlternative * alt, string send_cond, bool need_block)
{
   if (send_cond != "")
   {
      io->putLn ("if (" + send_cond + ")");
      need_block = true;
   }
   else
   {
      // io->putLn (""); // !? end of else
   }

   if (need_block)
   {
      io->putLn ("{");
      io->indent ();
   }

   if (alt->counter_cond != "")
   {
      io->putLn ("while (" + alt->counter_cond + ")");
      io->putLn ("{");
      io->indent ();
   }

   code_sequence (alt->first);

   if (alt->counter_cond != "")
   {
      io->unindent ();
      io->putLn ("}");
   }

   if (need_block)
   {
      io->unindent ();
      io->putLn ("}");
   }
}

void GramProduct::code_block (GrmEbnf * ebnf, GrmBlock * block)
{
   Class * save_class = current_class;
   string loop_cond = "";
   // string counter_cond = "";
   // string assign_cond = "";

   GrmAlternative * alt = block->first;
   while (alt != NULL)
   {
       loop_cond = or_cond (loop_cond, alt->loop_cond);
       // counter_cond = or_cond (counter_cond, alt->counter_cond);
       // assign_cond = or_cond (assign_cond, alt->local_cond);
       alt = alt->next;
   }

   if (loop_cond != "")
   {
      if (ebnf != NULL)
      {
         if (ebnf->mark == none_mark || ebnf->mark == question_mark)
            io->putLn ("if (" + loop_cond + ")");
         else
            io->putLn ("while (" + loop_cond + ")");
      }
      io->putLn ("{");
      io->indent ();
   }

   bool chain = (loop_cond == "");
   if (ebnf != NULL)
      if (ebnf->mark == asterisk_mark || ebnf->mark == plus_mark)
         chain = false;

   // alternatives
   alt = block->first;
   bool more_alt = alt != NULL && alt->next != NULL;
   GrmAlternative * tail_alt = NULL;
   int inx = 0;

   while (alt != NULL)
   {
      set_point (alt);
      if (! chain)
         inx = 0; // chain => add else to all alternatives

      if (more_alt && alt->local_cond == "")
      {
          if (tail_alt != NULL)
             gram_warning ("Two alternatives without condition");
          else
             tail_alt = alt;
      }

      if (alt != tail_alt)
      {
         inx ++;
         if (inx > 1) io->put ("else ");

         string cond = alt->local_cond;
         if (! more_alt && loop_cond != "")
            cond = ""; // condition already in loop
         if (! more_alt && alt->level == 1)
            cond = "";

         code_alternative (alt, cond, more_alt);
      }

      alt = alt->next;
      current_class = save_class;
   }

   // last alternative
   if (tail_alt != NULL)
   {
      inx ++;
      if (inx > 1) io->put ("else ");
      code_alternative (tail_alt, "", true);
      current_class = save_class;
   }

   if (loop_cond != "")
   {
      io->unindent ();
      io->putLn ("}");
   }
}

/* ---------------------------------------------------------------------- */

void GramProduct::code_normal_block (GrmRule * rule)
{
   string item = conf->param_prefix + "param";

   if (current_rule->custom_open_close_send)
   {
      string open_func = conf->open_func_prefix + current_rule->name;
      io->putLn (open_func + " (" + item + ");");
   }

   code_block (NULL, rule->block);

   if (current_rule->custom_open_close_send)
   {
      string close_func = conf->close_func_prefix + current_rule->name;
      io->putLn (close_func + " (" + item + ");");
   }
}

/* ---------------------------------------------------------------------- */

void GramProduct::open_if (int & inx, string cond)
{
   if (inx > 0) io->put ("else ");
   if (cond != "")
      io->putLn ("if (" + cond + ")");
   else
      if (inx > 0)
         io->putLn ("");
   inx ++;
   io->putLn ("{");
   io->indent ();
}

void GramProduct::close_if ()
{
   io->unindent ();
   io->putLn ("}");
}


string GramProduct::select_item_condition (GrmRule * rule, GrmNonterminal * nonterm, GrmNewOption * new_option)
{
   string cond = "";
   if (nonterm != NULL)
   {
       string type_name = nonterm->rule_ref->type_name ();
       if (type_name != rule->type_name ())
       {
          string conv_func = conv_func_name (type_name);
          string item = conf->param_prefix + "param0";
          cond = item + "->" + conv_func + " () != NULL";
       }
   }
   return cond;
}

string GramProduct::select_condition (GrmRule * rule, GrmRule * r)
{
   string cond = "";
   GrmAlternative * alt1 = r->block->first;
   while (alt1 != NULL)
   {
      if (alt1->select_ebnf == NULL ||
          alt1->select_ebnf->mark == question_mark ||
          alt1->select_ebnf->mark == asterisk_mark )
      {
         cond = or_cond (cond, type_condition (rule, alt1->select_nonterm)); // !? recursion
      }

      if (alt1->select_ebnf != NULL)
      {
          GrmAlternative * alt2 = alt1->select_ebnf->block->first;
          while (alt2 != NULL)
          {
              cond = or_cond (cond, select_item_condition (rule, alt2->continue_nonterm, alt2->continue_new));
              alt2 = alt2->next;
          }
      }
      alt1 = alt1->next;
   }
   return cond;
}

string GramProduct::type_condition (GrmRule * rule, GrmNonterminal * nonterm, GrmSetOption * assign_option)
{
   string cond = "";
   if (nonterm != NULL)
   {
      GrmRule_Mode mode = nonterm->rule_ref->mode;
      if (mode == select_mode || mode == choose_mode)
      {
         cond = select_condition (rule, nonterm->rule_ref);
      }
      else
      {
         string type_name = nonterm->rule_ref->type_name ();
         if (type_name != rule->type_name ())
         {
            string conv_func = conv_func_name (type_name);
            string item = conf->param_prefix + "param0";
            cond = item + "->" + conv_func + " () != NULL";
         }
      }
   }
   else if (assign_option != NULL)
   {
      string item = conf->param_prefix + "param0";
      cond = item + "->" + assign_option->name + " == " + assign_option->value;
   }
   return cond;
}

string GramProduct::continue_condition (GrmNonterminal * nonterm, GrmNewOption * new_option)
{
   string entry_item = conf->param_prefix + "param0";
   string item = conf->param_prefix + "param";

   string type_name;
   if (nonterm != NULL)
      type_name = nonterm->rule_ref->type_name ();
   else if (new_option != NULL)
      type_name = new_option->type_name;

   string conv_func = conv_func_name (type_name);
   string cond = entry_item + "->" + conv_func + " () != NULL";
   return cond;
}

void GramProduct::continue_variable (GrmRule * rule, GrmNonterminal * nonterm, GrmNewOption * new_option)
{
   string entry_item = conf->param_prefix + "param0";
   string item = conf->param_prefix + "param";

   string type_name;
   if (nonterm != NULL)
      type_name = nonterm->rule_ref->type_name ();
   else if (new_option != NULL)
      type_name = new_option->type_name;

   if (type_name == rule->class_name)
   {
      io->putLn (type_name + " * " + item + " = " + entry_item + ";");
   }
   else
   {
      string conv_func = conv_func_name (type_name);
      io->putLn (type_name + " * " + item + " = " + entry_item + "->" + conv_func + " ();");
   }
}

string GramProduct::specific_condition (GrmSetOption * assign_option, bool complete)
{
   string cond = "";
   if (assign_option != NULL)
   {
      string item = conf->param_prefix + "param0";
      if (complete)
         item = conf->param_prefix + "param";
      cond = item + "->" + assign_option->name + " == " + assign_option->value;
   }
   return cond;
}

void GramProduct::code_seq (GrmAltItem * item, GrmAltItem * stop, string prefix, GrmRule * rule, GrmNonterminal * sel_nonterm)
{
    while (item != NULL && item != stop)
    {
       if (item == sel_nonterm)
       {
          string item = conf->param_prefix + "param" + prefix;
          GrmRule * r = sel_nonterm->rule_ref; // sub-rule
          if (rule != NULL)
             put_nonterm (rule, r->rule_class, item);
          else
             put_nonterm (r, r->rule_class, item);
       }
       else
       {
          code_alt_item (item, prefix);
       }
       item = item->next;
    }
}

void GramProduct::code_choose_block (GrmRule * rule, bool complete)
{
   string entry_item = conf->param_prefix + "param0";
   string item = conf->param_prefix + "param";

   int complete_inx = 0;
   int inx = 0;

   GrmAlternative * alt1 = rule->block->first;
   bool skip_otherwise = false;
   if (alt1->select_ebnf != NULL)
   {
       GrmEbnf_Mark mark = alt1->select_ebnf->mark;
       if (mark == none_mark || mark == plus_mark)
          skip_otherwise = true;
   }

   while (alt1 != NULL)
   {
       if (alt1->select_nonterm != NULL)
          current_class = alt1->select_nonterm->rule_ref->rule_class;
       else
          current_class = rule->rule_class; // !?

       if (alt1->select_ebnf == NULL)
       {
          string cond = type_condition (rule, alt1->select_nonterm);
          open_if (inx, cond);
          // io->putLn ("// select branch");
          continue_variable (rule, alt1->select_nonterm);
          code_seq (alt1->first);
          close_if ();
       }
       else
       {
          GrmAlternative * alt2 = alt1->select_ebnf->block->first;
          bool complete_if = false;

          GrmRule * rlr = rule;
          GrmEbnf_Mark mark = alt1->select_ebnf->mark;
          if (mark == none_mark || mark == question_mark)
             rlr = NULL;

          while (alt2 != NULL)
          {
              if (alt2->continue_nonterm != NULL)
                 current_class = alt2->continue_nonterm->rule_ref->rule_class;
              else if (alt2->continue_new != NULL)
                 current_class = env->find_class (alt2->continue_new->type_name);
              else
                 current_class = rule->rule_class; // !?

              string prefix = "";
              if (alt2->continue_store != NULL)
              {
                 prefix = "->" + alt2->continue_store->name;
              }
              else if (alt2->continue_nonterm != NULL)
              {
                 string name = alt2->continue_nonterm->rule_ref->store_name;
                 if (name != "")
                    prefix = "->" + name;
              }

              if (complete && alt2 != NULL && alt2->continue_ebnf != NULL)
              {
                 string cond = continue_condition (alt2->continue_nonterm, alt2->continue_new);
                 open_if (complete_inx, cond);
                 complete_if = true;
              }

              if (alt2->continue_ebnf == NULL)
              {
                  if (complete)
                  {
                     string cond = type_condition (rule, alt2->continue_nonterm, alt2->continue_assign);
                     open_if (inx, cond);
                     // io->putLn ("// continue branch");
                     continue_variable (rule, alt2->continue_nonterm, alt2->continue_new);
                     code_seq (alt1->first, alt1->select_ebnf, prefix, rlr, alt1->select_nonterm);
                     code_seq (alt2->first);
                     code_seq (alt1->select_ebnf->next);
                     close_if ();
                  }
              }
              else
              {
                  if (complete)
                  {
                     continue_variable (rule, alt2->continue_nonterm, alt2->continue_new);
                     code_seq (alt1->first, alt1->select_ebnf, prefix, rlr, alt1->select_nonterm); // !?
                  }

                  GrmAlternative * alt3 = alt2->continue_ebnf->block->first;
                  while (alt3 != NULL)
                  {
                     string cond = specific_condition (alt3->specific_assign, complete);
                     open_if (inx, cond);
                     // io->putLn ("// specific branch");
                     if (! complete)
                     {
                        continue_variable (rule, alt2->continue_nonterm, alt2->continue_new);
                        code_seq (alt1->first, alt1->select_ebnf, prefix, rlr, alt1->select_nonterm);
                     }
                     code_seq (alt2->first, alt2->continue_ebnf);
                     code_seq (alt3->first);
                     code_seq (alt2->continue_ebnf->next);
                     code_seq (alt1->select_ebnf->next);
                     close_if ();
                     alt3 = alt3->next;
                  }
              }
              alt2 = alt2->next;
              if (complete_if)
                 close_if ();
          }
          if (complete && ! skip_otherwise)
          {
             current_class = rule->rule_class;
             io->putLn ("else");
             io->putLn ("{");
             io->indent ();
             // io->putLn ("// otherwise branch");
             string type_name = rule->type_name ();
             io->putLn (type_name + " * " + item + " = " + entry_item + ";");
             code_seq (alt1->first, alt1->select_ebnf);
             code_seq (alt1->select_ebnf->next);
             io->unindent ();
             io->putLn ("}");
          }
       }
       alt1 = alt1->next;
   }

   // additional items
   if (rule->block->additional != NULL)
   {
      GrmAltItem * extra_item = rule->block->additional->first;
      while (extra_item != NULL)
      {
         GrmAdditionalOption * extra = extra_item->conv_GrmAdditionalOption ();
         GrmRule * r = env->find_rule (extra->name); // sub-rule

         string entry_item = conf->param_prefix + "param0";
         string conv_func = conv_func_name (r->type_name ());
         io->putLn ("else if (" + entry_item + "->" + conv_func + " () != NULL)");
         io->putLn ("{");
         io->indent ();

         put_nonterm (r, current_class, entry_item);

         io->unindent ();
         io->putLn ("}");

         extra_item = extra_item->next;
      }
   }
}

/* ---------------------------------------------------------------------- */

void GramProduct::code_primitive_block (GrmRule * rule)
{
   string send = conf->util_func_prefix + "send";
   string item = conf->param_prefix + "param";
   io->putLn (send + " (" + item + ");");
}

/* ---------------------------------------------------------------------- */

void GramProduct::code_rule (GrmRule * rule)
{
   set_point (rule);
   current_rule = rule;
   current_class = rule->rule_class;

   Function * current_send_func = NULL;

   string send = conf->send_func_prefix + rule->name;
   string internal_send = conf->send_internal_prefix + rule->name;
   string type = current_rule->type_decl ();
   string item = conf->param_prefix + "param";

   string entry_item = item;
   if (rule->mode == select_mode || rule->mode == choose_mode)
       entry_item = conf->param_prefix + "param0";

   if (current_rule->custom_open_close_send)
   {
       string open_func = conf->open_func_prefix + rule->name;
       string close_func = conf->close_func_prefix + rule->name;

       // open_func (item)
       Function * f = new Function;
       f->name = open_func;
       f->addParam (type, item);
       f->no_impl = true;
       insertMethod (env->product_class, PublicAccess, f, gram_send_group);

       // close_func (item)
       f = new Function;
       f->name = close_func;
       f->addParam (type, item);
       f->no_impl = true;
       insertMethod (env->product_class, PublicAccess, f, gram_send_group);
   }

   if (current_rule->custom_internal_send)
   {
       // void internal_send (type item)
       Function * f = new Function;
       f->name = internal_send;
       f->addParam (type, item);
       insertMethod (env->product_class, PublicAccess, f, gram_send_group);
       current_send_func = f;

       // store code into internal_send function

       // void send (type entry_item)
       f = new Function;
       f->name = send;
       f->addParam (type, entry_item);
       f->no_impl = true;
       #if 1
       f->a_virtual = true;
       #endif
       insertMethod (env->product_class, PublicAccess, f, gram_send_group);

       // only declare send function
   }
   else
   {
      // void send (type entry_item)
      Function * f = new Function;
      f->name = send;
      f->addParam (type, entry_item);
      #if 1
      f->a_virtual = true;
      #endif
      insertMethod (env->product_class, PublicAccess, f, gram_send_group);
      current_send_func = f;

      if (current_rule->custom_send)
         current_send_func->skip_impl = true;

      if (current_rule->custom_no_send)
         current_send_func->skip_decl = true;
   }

   review_rule (rule); // collect conditions

   io = new StatList;
   current_send_func->add (io);

   if (current_class != NULL)
   {
      io->putLn ("assert (" + entry_item + " != NULL);");
   }

   int cnt = list_queue.size ();
   for (int inx = 0; inx < cnt; inx ++)
   {
      List * list = list_queue.get (inx);
      string type = list->element;
      string first_field = list->first;
      string subitem = subitem_name (list->name);
      io->putLn (type + " * " + subitem + " = " + item + "->" + first_field + ";"); // !?
   }

   cnt = counter_queue.size ();
   for (int inx = 0; inx < cnt; inx ++)
   {
      string name = counter_queue.get (inx);
      string counter = conf->counter_prefix + name;
      io->putLn ("int " + counter + " = 0;");
   }

   if (rule->mode == primitive_mode)
      code_primitive_block (rule);
   else if (rule->mode == select_mode || rule->mode == choose_mode)
      code_choose_block (rule, /* complete = */ true);
   else
      code_normal_block (rule);

   io = NULL;
   current_rule = NULL;
   current_class = NULL;
}

/********************************* GROUPS *********************************/

void GramProduct::setupGroup (GrmRule * rule)
{
   int cnt = 0;
   // for (GramGroup * group : env->group_list)
   int lim = env->group_list.size ();
   for (int inx = 0; inx < lim; inx ++)
   {
       GramGroup * group = env->group_list.get (inx);
       Class * cls = env->find_class (group->from_type);
       bool result = false;

       if (group->rewrite_items)
       {
          result = rule->rule_class->is_derived_from (cls);
          if (group->include_list.contains (rule->name))
             result = true;
          if (group->exclude_list.contains (rule->name))
             result = false;
          if (result)
          {
             cnt ++;
             if (group->call_list.contains (rule->name))
             {
                rule->reuse_group = group; // reuse complicated rule
             }
             else
             {
                rule->hide_group = group;
                rule->rewrite_group = group;
                rule->subst_group = group;
             }
          }
       }

       if (! group->rewrite_items)
       {
          if (group->include_list.contains (rule->name))
          {
             cnt ++;
             rule->hide_group = group;
             rule->subst_group = group;
          }
          else
          {
             result = rule->rule_class->is_derived_from (cls);
             if (group->exclude_list.contains (rule->name))
                result = false;
             if (result)
             {
                cnt ++;
                rule->reuse_group = group;
             }
          }
       }

       if (rule->reuse_group == group || rule->rewrite_group == group)
           env->common_module->define_conversion (cls, rule->rule_class);
   }

   if (cnt > 1)
      gram_error ("Rule " + rule->name + " is in two groups");
}

string GramProduct::ruleOrGroupName (string rule_name)
{
    string result;
    GrmRule * rule = env->find_rule (rule_name);
    GramGroup * group = rule->subst_group;
    if (group != NULL)
       result = group->group_name;
    else
       result = rule_name;
    return result;
}

string GramProduct::groupType (GramGroup * group)
{
   string type = group->from_type;
   return type;
}

void GramProduct::headerFromGroup (GramGroup * group)
{
   string send = conf->send_func_prefix + group->group_name;
   string item = conf->param_prefix + "param0";
   io->putLn ("void " + send + " (" + groupType (group) + " * " + item + ");");
}

void GramProduct::productFromGroup (GramGroup * group)
{
   // void send (type item)
   Function * f = new Function;
   f->name = "send_" + group->group_name;
   f->addParam (groupType (group) + " *", conf->param_prefix + "param0");
   #if 1
   f->a_virtual = true;
   #endif
   insertMethod (env->product_class, PublicAccess, f, gram_send_group);

   io = new StatList;
   // start_code = io; // !?
   f->add (io);
   if_cnt = 0;

   for (GrmRule * rule = env->getFirstRule(); rule != NULL; rule = rule->getNextRule ())
       if (group->priority_list.contains (rule->name))
          ruleFromGroup (group, rule);

   for (GrmRule * rule = env->getFirstRule(); rule != NULL; rule = rule->getNextRule ())
       if (! group->priority_list.contains (rule->name))
          ruleFromGroup (group, rule);

   artificialItems (group);

   artificialFunctions (group);

   io = NULL;
}

void GramProduct::ruleFromGroup (GramGroup * group, GrmRule * rule)
{
   if (rule->mode != primitive_mode)
   {
      if (rule->reuse_group == group)
         ruleFromReuseGroup (group, rule);
      if (rule->rewrite_group == group)
         ruleFromRewriteGroup (group, rule);
   }
}

string GramProduct::ruleCondition (GrmRule * rule)
{
   string send = conf->send_func_prefix + rule->name;
   string entry_item = conf->param_prefix + "param0";
   string conv_func = conv_func_name (rule->class_name);

   string cond;
   if (rule->tag_name != "")
      cond = entry_item + "->" + rule->tag_name + " == " + rule->tag_value;
   else
      cond = entry_item + "-> " + conv_func + " () != NULL";
   return cond;
}


void GramProduct::ruleFromReuseGroup (GramGroup * group, GrmRule * rule)
{
   if (rule->mode == new_mode)
   {
      string send = conf->send_func_prefix + rule->name;
      string entry_item = conf->param_prefix + "param0";
      string conv_func = conv_func_name (rule->class_name);
      string cond = ruleCondition (rule);
      string item = conf->param_prefix + "param";
      string type_name = rule->type_name ();

      open_if (if_cnt, cond);

      io->putLn (type_name + " * " + item + " = " + entry_item + "->" + conv_func + " ();");
      if (rule->store != NULL)
      {
         if (rule->store_from != NULL)
         {
            string proc = conf->send_func_prefix + ruleOrGroupName (rule->store_from->name);
            io->putLn (proc + " (" + item + "->" + rule->store->name + ");");
         }
      }

      io->putLn (send + " (" + item + ");");
      close_if ();
   }
}

void GramProduct::ruleFromRewriteGroup (GramGroup * group, GrmRule * rule)
{
   if (rule->mode == new_mode)
   {
      string entry_item = conf->param_prefix + "param0";
      string conv_func = conv_func_name (rule->class_name);
      string cond = ruleCondition (rule);

      open_if (if_cnt, cond);

      current_rule = rule;
      current_class = rule->rule_class;

      string item = conf->param_prefix + "param";
      string type_name = rule->type_name ();

      io->putLn (type_name + " * " + item + " = " + entry_item + "->" + conv_func + " ();");
      if (rule->store != NULL)
      {
         if (rule->store_from != NULL)
         {
            string proc = conf->send_func_prefix + ruleOrGroupName (rule->store_from->name);
            io->putLn (proc + " (" + item + "->" + rule->store->name + ");");
         }
      }

      code_block (NULL, rule->block);

      close_if ();
   }
   else if (/* NO rule->mode == select_mode || */ rule->mode == choose_mode)
   {
      code_choose_block (rule, /* complete = */ false);
   }
}

/**************************** ARTIFICIAL ITEMS ****************************/

void GramProduct::artificialItems (GramGroup * group)
{
   int cnt = group->artificial_list.size ();
   for (int inx = 0; inx < cnt; inx ++)
   {
       GramArtificialItem * artificial = group->artificial_list.get (inx);
       // Class * cls = env->find_class (artificial->type_name);
       string conv_func = conv_func_name (artificial->type_name);

       string entry_item = conf->param_prefix + "param0";
       string cond = entry_item + "->" + artificial->tag_name + " == " + artificial->tag_value;

       open_if (if_cnt, cond);
       io->putLn (conf->send_func_prefix + artificial->item_name + " (" + entry_item + "->" + conv_func + "());");
       close_if ();
   }
}

void GramProduct::artificialFunctions (GramGroup * group)
{
   int cnt = group->artificial_list.size ();
   for (int inx = 0; inx < cnt; inx ++)
   {
       GramArtificialItem * artificial = group->artificial_list.get (inx);

       Function * f = new Function;
       f->name = conf->send_func_prefix + artificial->item_name;
       f->addParam (artificial->type_name + " *", conf->param_prefix + "param");
       f->a_virtual = true;
       insertMethod (env->product_class, PublicAccess, f, gram_send_group);

       StatList * cmd = new StatList;
       f->add (cmd);

       string func = artificial->output_func;
       if (func != "")
       {
          cmd->put (func + " (");
          if (func == "put" || func =="send")
             cmd->put (conf->param_prefix + "param" + "->text"); // !?
          cmd->putLn (");");
       }
   }
}

/******************************* BASIC TYPE *******************************/

void GramProduct::code_basic ()
{
   Class * cls = env->basic_type;

   // no cls->virtual_destructor = true;
   cls->getCleanup ();

   if (conf->subst_type != "")
   {
      Var * v = new Var;
      v->type = conf->subst_type + ptr_mark;
      v->name = conf->internal_prefix + "subst_obj";
      v->init = "NULL";
      v->access = PublicAccess;
      v->group = gram_code_group;
      cls->add (v);
   }
}

/***************************** PRODUCT CLASS ******************************/

void add_function (Class * cls, string id)
{
   Function * f = new Function;
   f->name = id;
   insertMethod (cls, PublicAccess, f, gram_code_group);
}

void GramProduct::code_product ()
{
   if (conf->product_super_class == "")
   {
      string note_type = conf->note_type;
      string location_type = conf->location_type;
      string send = conf->util_func_prefix + "send";
      string sendLocation = conf->util_func_prefix + "sendLocation";
      string sendStartNote = conf->util_func_prefix + "sendStartNote";
      string sendStopNote = conf->util_func_prefix + "sendStopNote";
      string style_space = conf->util_func_prefix + "style_space";
      string style_no_space = conf->util_func_prefix + "style_no_space";
      string style_new_line = conf->util_func_prefix + "style_new_line";
      string style_empty_line = conf->util_func_prefix + "style_empty_line";
      string style_no_empty_line = conf->util_func_prefix + "style_no_empty_line";
      string style_indent = conf->util_func_prefix + "style_indent";
      string style_unindent = conf->util_func_prefix + "style_unindent";

      {
      // void send (string s);
      Function * f = new Function;
      f->name = send;
      f->addParam ("string", "s");
      insertMethod (env->product_class, PublicAccess, f, gram_code_group);
      }

      if (conf->locations)
      {
         // void sendLocation (location_type i)
         Function * f = new Function;
         f->name = sendLocation;
         f->addParam (location_type, "i");
         insertMethod (env->product_class, PublicAccess, f, gram_code_group);
      }

      if (conf->notes)
      {
         // void sendStartNote (note_type s)
         Function * f = new Function;
         f->name = sendStartNote;
         f->addParam (note_type, "s");
         insertMethod (env->product_class, PublicAccess, f, gram_code_group);

         if (!conf->only_start_notes)
         {
            // void sendStopNote (note_type s)
            Function * f = new Function;
            f->name = sendStopNote;
            f->addParam (note_type, "s");
            insertMethod (env->product_class, PublicAccess, f, gram_code_group);
         }
      }

      add_function (env->product_class, style_space);
      add_function (env->product_class, style_no_space);
      add_function (env->product_class, style_new_line);
      add_function (env->product_class, style_empty_line);
      add_function (env->product_class, style_no_empty_line);
      add_function (env->product_class, style_indent);
      add_function (env->product_class, style_unindent);
   }
}

/********************************* TYPES **********************************/

void GramProduct::code_types ()
{
   string lexer_name = conf->lexer_name;
   string lexer_class = conf->lexer_class;
   string parser_name = conf->parser_name;
   string parser_class = conf->parser_class;


   SimpleDecl * d = new SimpleDecl;
   d->kind = intf;
   d->group = class_forward_group;
      d->putLn ("class " + parser_class + ";");
   env->common_module->add (d);
}

/****************************** CODE OUTPUT *******************************/

void GramProduct::code_output ()
{
   code_types ();

   code_product ();
   code_basic ();

   GrmRule * rule = env->getFirstRule ();
   while (rule != NULL)
   {
      setupGroup (rule);
      rule = rule->next;
   }

   rule = env->getFirstRule ();
   while (rule != NULL)
   {
      if (rule->hide_group == NULL)
         code_rule (rule);
      rule = rule->next;
   }

   int cnt = env->group_list.size ();
   for (int inx = 0; inx < cnt; inx ++)
   {
       GramGroup * group = env->group_list.get (inx);
       productFromGroup (group);
   }

   reset_point ();
}

/* ---------------------------------------------------------------------- */

CLOSE_NAMESPACE
