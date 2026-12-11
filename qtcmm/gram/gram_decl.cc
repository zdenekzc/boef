
/* gram_decl.cc */

#include "gram_decl.h"

#include "str.h"
#include "conv.h"
#include "inf.h"

OPEN_NAMESPACE

/* GramDecl */

GramDecl::GramDecl () :
   env (NULL),
   conf (NULL),
   current_rule (NULL),
   current_class (NULL),
   last_note_index (0)
{ }

/************************** LOCATIONS AND NOTES ***************************/

void declare_variable (Class * cls,
                       string type,
                       string name)
{
   Var * v = new Var;
   v->type = type;
   v->name = name;
   v->access = PublicAccess;
   v->group = gram_location_group;

   assert (cls != NULL);
   assert (cls != NULL);
   cls->add (v);
}

int GramDecl::allocate_note (Class * type)
{
   if (conf->notes || conf->locations)
   {
      if (conf->fixed_notes)
      {
         env->note_decl_cnt ++;
         int inx = env->note_decl_cnt;

         if (conf->locations)
            declare_variable (type, conf->location_type, env->locationName (inx));

         if (conf->notes)
            declare_variable (type, conf->note_type, env->startNoteName (inx));

         if (conf->notes && ! conf->only_start_notes)
            declare_variable (type, conf->note_type, env->stopNoteName (inx));

         return inx;
      }
      else
      {
         type->note_count ++;
         return type->note_count;
         // 0 ... note not assigned
         // 1 ... first note, stored in note [0]
         // 2 ... second note, stored in note [1]
      }
   }
   else return 0;
}

void GramDecl::location_and_notes (GrmAltItem * item, Class * type)
{
   // allocate variables for location and notes
   assert (item != NULL);
   assert (type != NULL);
   item->note_index = allocate_note (type);
   item->index_allocated = true;
}

void GramDecl::cond_location_and_notes (GrmAltItem * item, Class * type)
{
   assert (item != NULL);
   assert (type != NULL);
   if (! item->index_allocated)
      location_and_notes (item, type);
}

/****************** DECLARE LOCATION AND NOTE VARIABLES *******************/

void declare_array (Class * cls,
                    string type,
                    string name,
                    int count,
                    string init = "")
{
   Var * v = new Var;
   v->type = type;
   v->name = name;
   v->follow = "[" + IntToStr (count) + "]";
   v->access = PublicAccess;
   v->group = gram_location_group;

   assert (cls != NULL);
   assert (cls != NULL);
   cls->add (v);

   if (init != "")
   {
      Function * f = cls->getInit ();
      f->putLn ("for (int i = 0; i < " + IntToStr (count) + "; i ++)");
         f->indent ();
         f->putLn (name + " [i] = " + init + ";");
         f->unindent ();
   }
}

void GramDecl::declare_get_first_location (Class * cls)
{
   bool first_location = true;
   Class * t = cls->from;
   while (t != NULL)
   {
      if (t->note_count != 0) // no locations for supper class
         first_location = false;
      t = t->from;
   }

   if (first_location)
   {
      // INTO
      // string location = conf->internal_prefix + "location";
      // string location_type = conf->location_type;
      // string count_minus_one = IntToStr (cls->note_count - 1);
      // string fixed_location = conf->internal_prefix + "location_1";

      // virtual location_type getFirstLocation ()
      Function * f = new Function;
      f->a_virtual = true;
      f->type = conf->location_type;
      f->name = "getFirstLocation";
      f->access = PublicAccess;
      f->group = gram_tree2_group;

      if (conf->fixed_notes)
      {
         for (int i = 1; i <= cls->note_count; i++)
         {
            if (i < cls->note_count)
               f->put ("if (" + conf->internal_prefix + "location_" + IntToStr (i) + " != NULL)");
            f->putLn ("return " + conf->internal_prefix + "location_" +  IntToStr (i) + ";");
         }
      }
      else
      {
         f->putLn ("int i = 0;");
         f->putLn ("while (i < " + IntToStr (cls->note_count - 1) + " && " +
                    conf->internal_prefix + "location" + " [i]" + " == " + conf->location_init +  ")");
            f->indent ();
            f->putLn ("i ++;");
            f->unindent ();
         f->putLn ("return " + conf->internal_prefix + "location" + " [i];");
      }

      assert (cls != NULL);
      assert (cls != NULL);
      cls->add (f);
      // END
   }

   if (first_location)
   {
      // virtual location_type getLastLocation ()
      Function * f = new Function;
      f->a_virtual = true;
      f->type = conf->location_type;
      f->name = "getLastLocation";
      f->access = PublicAccess;
      f->group = gram_tree2_group;

      if (conf->fixed_notes)
      {
         for (int i = cls->note_count; i >= 1; i--)
         {
            if (i > 1)
               f->put ("if (" +conf->internal_prefix + "location_" + IntToStr (i) + " != NULL)");
            f->putLn ("return " + conf->internal_prefix + "location_" +  IntToStr (i) + ";");
         }
      }
      else
      {
         f->putLn ("int i = " + IntToStr (cls->note_count - 1) + ";");
         f->putLn ("while (i > 0 && " +
                    conf->internal_prefix + "location" + " [i]" + " == " + conf->location_init +  ")");
            f->indent ();
            f->putLn ("i --;");
            f->unindent ();
         f->putLn ("return " + conf->internal_prefix + "location" + " [i];");
      }

      assert (cls != NULL);
      assert (cls != NULL);
      cls->add (f);
   }
}

void GramDecl::declare_location_and_notes ()
{
   if ((conf->notes || conf->locations) && ! conf->fixed_notes)
   {
      // process classes
      Class * cls = env->getFirstClass ();
      while (cls != NULL)
      {
         if (cls->note_count != 0)
         {
            if (conf->locations)
            {
               declare_array
                  (cls,
                   conf->location_type,
                   conf->internal_prefix + "location",
                   cls->note_count,
                   conf->location_init);

               declare_get_first_location (cls);
            }

            if (conf->notes)
               declare_array
                  (cls,
                   conf->note_type,
                   conf->internal_prefix + "start_note",
                   cls->note_count,
                   conf->note_init);

            if (conf->notes && ! conf->only_start_notes)
               declare_array
                  (cls,
                   conf->note_type,
                   conf->internal_prefix + "stop_note",
                   cls->note_count,
                   conf->note_init);
         }

         cls = cls->getNextClass ();
      }
   }
}

/****************************** CHECK RULES *******************************/

#if 0
void GramDecl::check_primitive_rule (GrmRule * rule)
{
   GrmAlternative * alt = rule->block->first;
   if (alt->next != NULL) gram_error ("Two alternatives in primitive rule");

   GrmAltItem * item = alt->first;
   if (item == NULL || item->next != NULL) gram_error ("Only one nonterminal allowed in primitive rule");

   GrmNonterminal * nonterm = item->conv_GrmNonterminal ();
   if (nonterm == NULL) gram_error ("Only one nonterminal allowed in primitive rule");

   if (nonterm->kind == anonymous_field)
   {
      rule->primitive_symbol = nonterm->name;
   }
   else if (nonterm->kind == labeled_field)
   {
      rule->primitive_symbol = nonterm->field_label;
      rule->primitive_func = nonterm->name;

      // change to old anonymous_field !?
      nonterm->kind = anonymous_field;
      nonterm->name = rule->primitive_symbol;

   }
   else gram_error ("Symbol name with optional function name expected");
}
#endif

void GramDecl::check_return_block (GrmBlock * block)
{
   const string msg = "<return> block: ";

   // check all alternatives, search for leading return field
   GrmAlternative * alt = block->first;
   while (alt != NULL)
   {
      alt->return_alt = true;

      bool stop = false; // true => return field found
      GrmAltItem * item = alt->first;
      while (item != NULL && ! stop)
      {
         // nonterminal -> check return field
         GrmNonterminal * nonterm = item->conv_GrmNonterminal ();
         if (nonterm != NULL)
         {
            if (nonterm->kind == anonymous_field)
                nonterm->kind = return_field;

            if (nonterm->kind != return_field)
               gram_error_nonterminal (msg + "Result field expected", nonterm);

            stop = true;
         }

         // ebnf -> skip predicates, recursively check block
         GrmEbnf * ebnf = item->conv_GrmEbnf ();
         if (ebnf != NULL)
         {
            if (ebnf->mark != none_mark)
               gram_error_item (msg + "Result field expected", ebnf);

            check_return_block (ebnf->block);
            stop = true;
         }

         // terminals, styles options and semantic predicates are allowed
         if (nonterm == NULL &&
             ebnf == NULL &&
             item->conv_GrmTerminal () == NULL &&
             item->conv_GrmStyleOption () == NULL &&
             item->conv_GrmSemanticPredicate () == NULL &&
             item->conv_GrmExecuteOption () == NULL )
            gram_error_item (msg + "Result field expected", item);

         item = item->next;
      }
      alt = alt->next;
      if (alt != NULL)
         gram_warning (msg + "Two alternatives");
   }
}

/* ---------------------------------------------------------------------- */

/*
stat <select CmmStat> :
     compound_stat |
     if_stat |
     while_stat ;
*/

void GramDecl::check_select_block (GrmBlock * block)
{
   const string msg = "<select> block: ";

   block->select_block = true;

   // check all alternatives, search for leading select field
   GrmAlternative * alt = block->first;
   while (alt != NULL)
   {
      alt->select_alt = true;

      bool stop = false; // true => select field  found
      GrmAltItem * item = alt->first;
      while (item != NULL && ! stop)
      {
         // nonterminal - check select field
         GrmNonterminal * nonterm = item->conv_GrmNonterminal ();
         if (nonterm != NULL)
         {
            if (nonterm->kind == anonymous_field)
            {
                nonterm->kind = select_field;
                nonterm->item_link = alt;
                alt->select_nonterm = nonterm;
            }

            if (nonterm->kind != select_field)
               gram_error_nonterminal (msg + "Select field expected", nonterm);

            stop = true;
         }

         // nonterminals, styles, syntactic and semantic predicates are allowed
         if (item->conv_GrmNonterminal () == NULL &&
             item->conv_GrmStyleOption () == NULL &&
             item->conv_GrmSyntacticPredicate () == NULL &&
             item->conv_GrmSemanticPredicate () == NULL )
            gram_error_nonterminal (msg + "Select field expected", nonterm);

         item = item->next;
      }

      // remaining items
      while (item != NULL)
      {
         // only nonterminals and styles allowed
         if (item->conv_GrmNonterminal () == NULL &&
             item->conv_GrmStyleOption () == NULL)
            gram_error_item (msg + "Strange select field", item);

         item = item->next;
      }

      alt = alt->next;
   }
}

/* ---------------------------------------------------------------------- */

/*
postfix_expr <choose CmmExpr>:
  postfix_start   // <-- choose_block, choose_field
  (               // <-- continue_block
    index_expr    // <-- continue_field       ... continue_nonterm
  |
    call_expr     // <-- continue_field
  )* ;

multiplicative_expr <choose CmmExpr>:
   pm_expr                              // <-- choose_block, choose_field
   (                                    // <-- continue_block
      <new CmmMulExpr:CmmBinaryExpr>
      <store left:CmmExpr>              // <-- choose_store
      (
        '*' <set kind=mulExp>
      |
        '/' <set kind=divExp>
      )
      right:pm_expr
   )* ;

and_expr <choose CmmExpr>:
  equality_expr
  (
      <new CmmAndExpr:CmmBinaryExpr>
      <store left:CmmExpr>              // <-- choose_store
      '&'
      <set kind=bitAndExp>              // <-- continue_assign
      right:equality_expr
   )* ;

additive_expr <choose CmmExpr>:
   multiplicative_expr                ... select_alt     ....select_nonterm   ... choose_field
   (                                                     ... select_ebnf
      <new CmmAddExpr:CmmBinaryExpr>  ... continue_alt   ... continue_new
      <store left:CmmExpr>                               ... continue_store
      (                                                  ... continue_ebnf
         '+' <set kind=addExp> |      ... specific_alt
         '-' <set kind=subExp>                           ... specific_assign
      )
      right:multiplicative_expr
   )* ;

*/

void GramDecl::check_choose_block (GrmBlock * block)
{
   const string msg = "<choose> block: ";

   block->select_block = true;

   GrmAlternative * alt = block->first;
   alt->select_alt = true;

   // if (alt == NULL || alt->next != NULL)
   //   gram_error (msg + "Only one top level alternative allowed", block);

   // first item - nonterminal
   GrmAltItem * item = alt->first;
   assert (item != NULL);

   GrmNonterminal * nonterm = item->conv_GrmNonterminal ();
   if (nonterm != NULL)
   {
      if (nonterm->kind == anonymous_field)
      {
          nonterm->kind = choose_field;
          nonterm->item_link = alt;
          alt->select_nonterm = nonterm;
      }

      if (nonterm->kind != choose_field)
         gram_error_nonterminal (msg + "Selection field expected", nonterm);

   }
   else gram_error_item (msg + "Nonterminal expected", item);

   // second item - selection
   item = item->next;

   // optional execute
   while (item != NULL && item->conv_GrmExecuteOption () != NULL)
      item = item->next;

   if (item == NULL)
      gram_error_item (msg + "Selection expected", alt);

   GrmEbnf * ebnf = item->conv_GrmEbnf ();
   if (ebnf == NULL)
      gram_error_item (msg + "Selection block expected", alt);

   if (ebnf != NULL)
   {
      alt->select_ebnf = ebnf;
      check_continue_block (alt, ebnf->block);

      // set 'choose_compatible_type' (also for mark == '?')
      if (ebnf->mark != none_mark)
      {
         current_rule->choose_compatible_type = true;
         alt->select_independent = true;
      }
   }

   // if (item->next != NULL || alt->next != NULL)
   //   gram_error (msg + "End of rule expected", item);
   alt = alt->next;
   while (alt != NULL)
   {
      item = alt->first;
      GrmNonterminal * nonterm = item->conv_GrmNonterminal ();
      if (nonterm != NULL)
      {
         if (nonterm->kind == anonymous_field)
         {
             nonterm->kind = select_field; // additional alternatives - reuse select_field
             alt->select_nonterm = nonterm;
         }
         if (nonterm->kind != select_field)
            gram_error_nonterminal (msg + "Select field expected", nonterm);
      }
      alt = alt->next;
   }
}

void GramDecl::check_continue_block (GrmAlternative * above_alt, GrmBlock * block)
{
   const string msg = "<choose> selection: ";

   block->continue_block = true;
   block->block_link = above_alt;

   GrmAlternative * alt = block->first;
   while (alt != NULL)
   {
      alt->continue_alt = true;
      alt->continue_link = above_alt;

      GrmAltItem * item = alt->first;
      assert (item != NULL);

      // optional semantic predicate
      while (item->conv_GrmSemanticPredicate() != NULL)
         item = item->next;

      GrmNonterminal * nonterm = item->conv_GrmNonterminal ();
      if (nonterm != NULL)
      {
         if (nonterm->kind == anonymous_field)
         {
             nonterm->kind = continue_field;
             alt->continue_nonterm = nonterm;
         }

         if (nonterm->kind != continue_field)
            gram_error_nonterminal (msg + "Strange field", nonterm);

         item = item->next;

         // optional execute
         while (item != NULL && item->conv_GrmExecuteOption() != NULL)
         // while (item != NULL)
            item = item->next;

         if (item != NULL)
             gram_error_item (msg + "Only one nonterminal allowed", item);

      }
      else
      {
          GrmNewOption * new_option = item->conv_GrmNewOption ();
          if (new_option == NULL)
              gram_error_item (msg + "<new> expected", item);
          alt->continue_new = new_option;

          item = item->next;
          GrmStoreOption * store_option = item->conv_GrmStoreOption ();
          if (store_option == NULL)
              gram_error_item (msg + "<store> expected", item);
          current_rule->choose_store = store_option;
          alt->continue_store = store_option;

          item = item->next;
          if (item == NULL)
              gram_error_item (msg + "middle rule expected", item);

          GrmEbnf * ebnf = item->conv_GrmEbnf ();
          if (ebnf != NULL)
          {
             alt->continue_ebnf = ebnf;
             check_specific_block (alt, ebnf->block);
             item = item->next;
          }

          while (item != NULL)
          {
              GrmSetOption * assign = item->conv_GrmSetOption ();
              if (assign != NULL && alt->continue_assign == NULL)
              {
                 alt->continue_assign = assign;
              }
              item = item->next;
          }

          if (alt->prev != NULL || alt->next != NULL)
             gram_error_item (msg + "Too many alternatives, choose is too complicated", item);
      }
      // else gram_error (msg + "Strange alternative", item);

      alt = alt->next;
   }
}

void GramDecl::check_specific_block (GrmAlternative * above_alt, GrmBlock * block)
{
   const string msg = "<choose> specific selection: ";
   GrmAlternative * alt = block->first;
   while (alt != NULL)
   {
      alt->specific_alt = true;
      alt->specific_link = above_alt;

      GrmAltItem * item = alt->first;
      while (item != NULL)
      {
          GrmSetOption * assign = item->conv_GrmSetOption ();
          if (assign != NULL && alt->specific_assign == NULL)
          {
             alt->specific_assign = assign;
          }
          item = item->next;
      }

      alt = alt->next;
   }
}

/* ---------------------------------------------------------------------- */

void GramDecl::check_rule (GrmRule * rule)
{
   // gram_info ("Check rule " + rule->name);

   if (rule->mode == return_mode)
      check_return_block (rule->block);

   if (rule->mode == select_mode)
      check_select_block (rule->block);

   if (rule->mode == choose_mode)
      check_choose_block (rule->block);
}

/********************************* BLOCK **********************************/

void GramDecl::check_class_compatibility (Class * target, Class * source)
{
   if (target != source)
   {
      bool compatible = false;

      if (source != NULL && target != NULL && source->is_derived_from (target))
         compatible = true;

      if (! compatible)
         gram_error ("Incompatible types: " + target->name + " and " + source->name);

      env->common_module->define_conversion (target, source);
   }
}

void GramDecl::check_compatibility (GrmRule * target_rule, GrmRule * source_rule)
{
   assert (source_rule != NULL);
   assert (target_rule != NULL);

   Class * source = source_rule->rule_class;
   Class * target = target_rule->rule_class;

   check_class_compatibility (target, source);
}

/* ---------------------------------------------------------------------- */

void GramDecl::declare_terminal (string s)
{
   s = env->strip_quotes (s);

   if (isValidIdent (s))
      env->create_keyword (s); // keyword
   else
      env->create_delimiter (s); // delimiter, separator, ...
}

void GramDecl::process_terminal (GrmTerminal * term)
{
   set_point (term);

   if (! env->inside_predicate ())
   {
      // declare variables for location and notes
      location_and_notes (term, current_class);
   }

   declare_terminal (term->value);
}

void GramDecl::process_nonterminal (GrmAlternative * alt, GrmNonterminal * nonterm)
{
   set_point (nonterm);

   if (! env->inside_predicate ())
   {
      GrmNonterminal_Kind kind = nonterm->kind;
      GrmRule * r = env->find_rule (nonterm->name); // sub-rule
      nonterm->rule_ref = r;

      // declare variables for location and notes
      if (r->mode == primitive_mode)
         location_and_notes (nonterm, current_class);

      // check sub-rule mode
      if (kind == call_field)
      {
         if (r->mode != modify_mode)
            gram_error_nonterminal ("Subrule with <modify> specification required", nonterm);
      }
      else
      {
         if (r->mode == modify_mode)
            gram_error_nonterminal ("Subrule with <modify> specification is not allowed here", nonterm);
      }

      if (kind == continue_field)
      {
         if (r->store_class == NULL)
            gram_error_nonterminal ("Subrule with <store> option required", nonterm);
      }
      else
      {
         if (r->store_class != NULL)
            gram_error_nonterminal ("Subrule with <store> option is not allowed here", nonterm);
      }

      // check type compatibility
      // create variables

      if (kind == labeled_field)
      {
         if (r->mode == primitive_mode)
         {
             if (r->primitive_identifier)
                env->create_attribute (current_class, nonterm->field_label, env->ident_type);
             else
                env->create_attribute (current_class, nonterm->field_label, env->string_type);

             if (r->primitive_identifier)
                current_class->identifier_dict.store (nonterm->field_label, true);
         }
         else
         {
             /* Attr * attr =  */
             env->create_attribute (current_class, nonterm->field_label, r->type_decl (), /* browser_tree */ true);
         }
      }
      else
      {
         if (r->mode == primitive_mode)
            gram_error_nonterminal ("Invalid use of nonterminal with primitive type", nonterm);
      }

      if (kind == add_field || kind == insert_field)
      {
         if (kind == insert_field)
            nonterm->sequence_name = nonterm->insert_label;
         else
            nonterm->sequence_name = conf->default_sequence;

         if (r->rule_class == NULL)
            gram_error_nonterminal ("Cannot create sequence from primitive type", nonterm);

         env->create_list (current_class, nonterm->sequence_name, r->rule_class);
      }

      if (kind == return_field)
      {
         check_compatibility (current_rule, r); // assignment to rule result
      }

      if (kind == call_field)
      {
         check_compatibility (r, current_rule); // calling sub-rule as method
      }

      if (kind == select_field)
      {
         check_compatibility (current_rule, r); // assignment to rule result
         current_class = r->rule_class; // switch to new class
      }

      if (kind == choose_field)
      {
         if (current_rule->choose_compatible_type)
            check_compatibility (current_rule, r); // assignment to rule result
         current_class = r->rule_class; // switch to new class
      }

      if (kind == continue_field)
      {
         check_compatibility (current_rule, r); // assignment to rule result
         check_class_compatibility (r->store_class, alt->continue_link->select_nonterm->rule_ref->rule_class); // parameter assignment
         current_class = r->rule_class; // switch to new class
      }

      // remember "store" rule usage
      if (r->store != NULL)
      {
         if (r->store->from == "")
         {
            assert (alt->continue_link != NULL);
            string from_name = alt->continue_link->select_nonterm->name;
            GrmRule * from_rule = env->find_rule (from_name);
            if (r->store_from != NULL && r->store_from != from_rule)
               gram_warning (r->name + " has two store origins: " +
                             r->store_from->name + " and " +  from_rule->name);
            r->store_from = from_rule;
         }
      }
   }
}

void GramDecl::process_new_option (GrmNewOption * option)
{
   Class * cls = env->find_class (option->type_name);
   check_class_compatibility (current_rule->rule_class, cls);
   current_class = cls;
   if (option->tag_name != "")
       env->define_tag (current_class, option->tag_name, option->tag_value);
}

void GramDecl::process_store_option (GrmStoreOption * option)
{
   env->create_attribute (current_class, option->name, option->type + ptr_mark, /* browser_tree */ true);
}

void GramDecl::process_set_option (GrmSetOption * option)
{
   env->define_set_option (current_class, option->name, option->value);
}

void GramDecl::process_inc_option (GrmIncOption * option)
{
   env->create_attribute (current_class, option->name, env->int_type);
}

void GramDecl::process_invoke_option (GrmInvokeOption * option)
{
   env->define_method (current_class, option->name, conf->parser_class + ptr_mark);
}

void GramDecl::process_execute_option (GrmExecuteOption * option)
{
   const int group = gram_execute_group;
   const bool to_lexer = false;
   const bool simple_impl = true;

   if (! conf->ignore_execute_options)
   {
      if (option->no_params)
         env->define_parser_method ("void", option->name, "", "", group, to_lexer, simple_impl);
      else
         env->define_parser_method ("void", option->name, current_rule->type_decl (), "item", group, to_lexer, simple_impl);
   }
}

void GramDecl::process_location_option (GrmLocationOption * option)
{
   // index of previous location
   int inx = last_note_index;

   if (! conf->fixed_notes && inx != 0)
      inx --; // zero based index

   env->define_const (current_class, option->name, inx);
}

void GramDecl::process_semantic_predicate (GrmSemanticPredicate * item)
{
   const int group = gram_semantic_predicate_group;
   const bool simple_impl = true;

   if (item->no_params)
      env->define_parser_method ("bool", item->name, "", "", group, false, simple_impl);
   else
      // env->define_parser_method ("bool", item->name, current_rule->type_decl (), "item", group, false, simple_impl);
      env->define_parser_method ("bool", item->name, item->param_type + " *", "item", group, false, simple_impl);
}

/* ---------------------------------------------------------------------- */

void GramDecl::process_block (GrmBlock * block)
{
   Class * save_class = current_class;

   // alternatives
   GrmAlternative * alt =  block->first;
   while (alt != NULL)
   {
      last_note_index = 0;

      // alternative items
      GrmAltItem * item = alt->first;
      while (item != NULL)
      {
         set_point (item);

         if (item->conv_GrmTerminal () != NULL)
         {
            process_terminal (item->conv_GrmTerminal ());
         }

         else if (item->conv_GrmNonterminal () != NULL)
         {
            process_nonterminal (alt, item->conv_GrmNonterminal ());
         }

         else if (item->conv_GrmEbnf () != NULL)
         {
            // ebnf
            GrmEbnf * ebnf = item->conv_GrmEbnf ();
            process_block (ebnf->block);
         }

         else if (item->conv_GrmSyntacticPredicate () != NULL)
         {
            GrmSyntacticPredicate * spec = item->conv_GrmSyntacticPredicate ();
            env->predicate_count ++;
            process_block (spec->block);
            env->predicate_count --;
         }

         else if (item->conv_GrmSemanticPredicate () != NULL)
         {
            process_semantic_predicate (item->conv_GrmSemanticPredicate ());
         }

         else if (item->conv_GrmNewOption () != NULL)
         {
            if (item != alt->continue_new)
               gram_error ("Unexpected <new>");
            process_new_option (item->conv_GrmNewOption ());
         }
         else if (item->conv_GrmStoreOption () != NULL)
         {
            if (item != current_rule->store && item != alt->continue_store)
               gram_error ("Unexpected <store>");
            process_store_option (item->conv_GrmStoreOption ());
         }
         else if (item->conv_GrmSetOption () != NULL)
         {
            process_set_option (item->conv_GrmSetOption ());
         }
         else if (item->conv_GrmIncOption () != NULL)
         {
            process_inc_option (item->conv_GrmIncOption ());
         }
         else if (item->conv_GrmInvokeOption () != NULL)
         {
            process_invoke_option (item->conv_GrmInvokeOption ());
         }
         else if (item->conv_GrmExecuteOption () != NULL)
         {
            process_execute_option (item->conv_GrmExecuteOption ());
         }
         else if (item->conv_GrmRedudantOption () != NULL)
         {
            // process_redudant_option (item->conv_GrmRedudantOption ());
         }
         else if (item->conv_GrmLocationOption () != NULL)
         {
            process_location_option (item->conv_GrmLocationOption ());
         }
         else if (item->conv_GrmStyleOption () != NULL)
         {
            // process_style_option (item->conv_GrmStyleOption ());
         }
         // else assert (false);

         last_note_index = item->note_index;
         item = item->next;
      }

      alt = alt->next;
      current_class = save_class;
   }

   // additional items
   if (block->additional != NULL)
   {
      if (! block->select_block)
          gram_error_item ("Additional items not allowed here", block);

      GrmAltItem * item = block->additional->first;
      while (item != NULL)
      {
         GrmAdditionalOption * extra = item->conv_GrmAdditionalOption ();
         set_point (extra);
         GrmRule * r = env->find_rule (extra->name); // sub-rule
         check_compatibility (current_rule, r);
         item = item->next;
      }
   }
}

/********************************* RULES **********************************/

void GramDecl::process_predicate_method (StringDictionary & func_dict)
{
   const int group = gram_semantic_predicate_group;
   string rule_name = current_rule->name;
   if (func_dict.contains (rule_name))
   {
      string method_name = func_dict.get (rule_name);
      const bool simple_impl = true;
      env->define_parser_method ("bool", method_name, current_rule->type_decl (), "item", group, false, simple_impl);
   }
}

void GramDecl::process_execute_method (StringDictionary & func_dict, bool no_params, bool by_ref)
{
   const int group = gram_execute_group;
   const bool to_lexer = false;
   const bool simple_impl = true;

   if (! conf->ignore_execute_options)
   {
      string rule_name = current_rule->name;
      if (func_dict.contains (rule_name))
      {
          string method_name = func_dict.get (rule_name);

          if (no_params)
             env->define_parser_method ("void", method_name, "", "", group, to_lexer, simple_impl);
          else
             env->define_parser_method ("void", method_name, current_rule->type_decl () + (by_ref ? " &" : ""), "item", group, to_lexer, simple_impl);
      }
   }
}

/* ---------------------------------------------------------------------- */

void GramDecl::process_rule (GrmRule * rule)
{
   set_point (rule);
   current_rule = rule;
   check_rule (rule);
   current_class = rule->rule_class;

   if (rule->store != NULL)
      env->create_attribute (rule->rule_class,
                             rule->store_name, rule->store_class->name + ptr_mark, /* browser_tree */ true);

   if (rule->tag_name != "")
      env->define_tag (rule->rule_class, rule->tag_name, rule->tag_value);

   process_execute_method (conf->execute_on_begin);
   process_execute_method (conf->execute_on_begin_no_param, true);
   process_execute_method (conf->execute_on_end);
   process_execute_method (conf->execute_on_choose);
   process_execute_method (conf->execute_on_new, false, true);
   process_predicate_method (conf->predicate_on_choose);

   if (rule->mode != primitive_mode)
      process_block (rule->block);

   if (rule->store != NULL)
      if (rule->store->from != "")
          rule->store_from = env->find_rule (rule->store->from);

   current_rule = NULL;
   current_class = NULL;
}

void GramDecl::process_rules ()
{
   GrmRule * rule = env->getFirstRule ();
   while (rule != NULL)
   {
      process_rule (rule);
      rule = rule->next;
   }
}

/* ---------------------------------------------------------------------- */

void GramDecl::process_grammar ()
{
   // if (env->unary_type != NULL)
   //    env->create_attribute (env->unary_type, conf->unary_expr_selector);

   // if (env->binary_type != NULL)
   //    env->create_attribute (env->binary_type, conf->binary_expr_selector);

   process_rules ();
   reset_point ();
   declare_location_and_notes ();
}

/* ---------------------------------------------------------------------- */

CLOSE_NAMESPACE
