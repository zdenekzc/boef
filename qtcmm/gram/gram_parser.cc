
/* gram_parser.cc */

#include "gram_parser.h"
#include "gram_data.h"
#include "grammar.h"

// #include "conv.h"

OPEN_NAMESPACE

/********************************* PARSER *********************************/

GrmRule * GramParser::rule ()
{
   GrmRule * rule = new GrmRule;
   rule->location = this->present;
   rule->name = readIdent ();

   rule->mode = new_mode;
   if (isSymbol (LITERAL_LESS))
   {
      nextToken ();
      translate_keyword ();

      if (isSymbol (KEYWORD_new))
      {
         nextToken ();
         rule->mode = new_mode;
      }
      else if (isSymbol (KEYWORD_modify))
      {
         nextToken ();
         rule->mode = modify_mode;
      }
      else if (isSymbol (KEYWORD_return))
      {
         nextToken ();
         rule->mode = return_mode;
      }
      else if (isSymbol (KEYWORD_select))
      {
         nextToken ();
         rule->mode = select_mode;
      }
      else if (isSymbol (KEYWORD_choose))
      {
         nextToken ();
         rule->mode = choose_mode;
      }
      else if (isSymbol (KEYWORD_primitive))
      {
         nextToken ();
         rule->mode = primitive_mode;
      }
      else
      {
         if (! isSymbol (IDENT))
            stopUnexpected ();
      }

      if (rule->mode != primitive_mode)
      {
         rule->class_name = readIdent ();
         if (isSymbol (LITERAL_COLON))
         {
            nextToken ();
            rule->super_name = readIdent ();
         }

         if (isSymbol (LITERAL_COMMA))
         {
            nextToken ();
            rule->tag_name = readIdent ();
            checkSymbol (LITERAL_EQUAL);
            rule->tag_value = readIdent ();
         }
      }
      checkSymbol (LITERAL_GREATER);
   }

   custom (rule);
   checkSymbol (LITERAL_COLON);
   if (rule->mode == primitive_mode)
      primitive_rule (rule);
   else
      rule->block = block ();
   checkSymbol (LITERAL_SEMICOLON);
   return rule;
}

void GramParser::custom (GrmRule * rule)
{
   rule->custom = new GrmCustom;

   while (isSymbol(LITERAL_LESS))
   {
      nextToken ();
      translate_keyword ();

      if (rule->mode == primitive_mode && isSymbol (KEYWORD_identifier))
      {
         nextToken ();
         rule->primitive_identifier = true;
      }

      else if (isSymbol (KEYWORD_custom))
      {
         nextToken ();
         rule->custom->add (custom_item ());
         while (isSymbol (LITERAL_COMMA))
         {
            nextToken ();
            rule->custom->add (custom_item ());
         }
      }

      else if (isIdent ("start")) // <start> marks the start rule (grm syntax); gram does not need it, so it is ignored
      {
         nextToken ();
      }

      checkSymbol (LITERAL_GREATER);
   }
}

GrmCustomItem * GramParser::custom_item ()
{
   GrmCustomItem * result = new GrmCustomItem;
   result->name = readIdent ();
   return result;
}

void GramParser::primitive_rule (GrmRule * rule)
{
   /* <symbol primitive_symbol> */
   checkSymbol (LITERAL_LESS);
   translate_keyword ();
   checkSymbol (KEYWORD_symbol);
   rule->primitive_symbol = readIdent ();
   checkSymbol (LITERAL_GREATER);

   /* optioal <function primitive_function> */
   if (isSymbol (LITERAL_LESS))
   {
      nextToken ();
      translate_keyword ();

      if (isSymbol (KEYWORD_function))
      {
         nextToken ();
         rule->primitive_function = readIdent();
      }
      checkSymbol (LITERAL_GREATER);
   }
}

/* ---------------------------------------------------------------------- */

GrmBlock * GramParser::block ()
{
   GrmBlock * result = new GrmBlock;
   result->add (alternative ());
   while (isSymbol (LITERAL_OR))
   {
      nextToken ();
      result->add (alternative ());
   }
   return result;
}

GrmAlternative * GramParser::alternative ()
{
   GrmAlternative * result = new GrmAlternative;

   while (! isSymbol (LITERAL_OR) &&
          ! isSymbol (LITERAL_RPAR) &&
          ! isSymbol (LITERAL_RBRACKET) &&
          ! isSymbol (LITERAL_SEMICOLON))
   {
      result->add (alternative_item ());
   }

   return result;
}

GrmAltItem * GramParser::alternative_item ()
{
   GrmAltItem * result = NULL;
   if (isSymbol (LITERAL_LESS))
   {
      nextToken ();
      translate_keyword ();

      if (isSymbol (KEYWORD_additional))
      {
         result = additional_option ();
      }
      else if (isSymbol (KEYWORD_set))
      {
         result = set_option ();
      }
      else if (isSymbol (KEYWORD_inc))
      {
         result = inc_option ();
      }
      else if (isSymbol (KEYWORD_invoke))
      {
         result = invoke_option ();
      }
      else if (isSymbol (KEYWORD_execute))
      {
         result = execute_option ();
      }
      else if (isSymbol (KEYWORD_silent))
      {
         result = silent_option ();
      }
      else if (isSymbol (KEYWORD_redudant))
      {
         result = redudant_option ();
      }
      else if (isSymbol (KEYWORD_location))
      {
         result = location_option ();
      }
      else if (isSymbol (KEYWORD_new))
      {
         result = new_option ();
      }
      else if (isSymbol (KEYWORD_store))
      {
         result = store_option ();
      }
      else if (isSymbol (KEYWORD_space) ||
               isSymbol (KEYWORD_no_space) ||
               isSymbol (KEYWORD_new_line) ||
               isSymbol (KEYWORD_empty_line) ||
               isSymbol (KEYWORD_no_empty_line) ||
               isSymbol (KEYWORD_indent) ||
               isSymbol (KEYWORD_unindent) )
      {
         result = style_option ();
      }
      else
      {
         result = nonterminal_option ();
      }
   }
   else if (isSymbol (LITERAL_LPAR))
   {
      result = ebnf ();
   }
   else if (isSymbol (LITERAL_LBRACKET))
   {
      result = syntactic_predicate ();
   }
   else if (isSymbol (LITERAL_LBRACE))
   {
      result = semantic_predicate ();
   }
   else if (isSymbol (CHAR_LITERAL) || isSymbol (STRING_LITERAL))
   {
      result = terminal ();
   }
   else if (isSymbol (IDENT))
   {
      result = nonterminal ();
   }
   else stopUnexpected ();
   return result;
}

GrmEbnf * GramParser::ebnf ()
{
   GrmEbnf * result = new GrmEbnf;
   checkSymbol (LITERAL_LPAR);
   result->block = block ();
   checkSymbol (LITERAL_RPAR);

   if (isSymbol (LITERAL_QUESTION))
   {
      nextToken ();
      result->mark = question_mark;
   }
   else if (isSymbol (LITERAL_ASTERISK))
   {
      nextToken ();
      result->mark = asterisk_mark;
   }
   else if (isSymbol (LITERAL_PLUS))
   {
      nextToken ();
      result->mark = plus_mark;
   }
   else if (isSymbol (LITERAL_AT))
   {
      nextToken ();
      result->mark = plus_mark;
   }
   else if (isSymbol (LITERAL_IMPL))
   {
      nextToken ();
      result->mark = implies_mark;
   }
   else
   {
      result->mark = none_mark;
   }
   return result;
}

GrmSyntacticPredicate * GramParser::syntactic_predicate ()
{
   // [ ] => is equivalent to ( ) =>
   GrmSyntacticPredicate * result = new GrmSyntacticPredicate;

   checkSymbol (LITERAL_LBRACKET);
   result->block = block ();
   checkSymbol (LITERAL_RBRACKET);

   checkSymbol (LITERAL_IMPL);

   return result;
}

GrmSemanticPredicate * GramParser::semantic_predicate ()
{
   GrmSemanticPredicate * result = new GrmSemanticPredicate;

   checkSymbol (LITERAL_LBRACE);

   result->name = readIdent ();

   if (isSymbol (LITERAL_LPAR))
   {
      nextToken ();
      if (isIdentToken())
      {
          result->param_type = readIdent ();
      }
      else
      {
          result->no_params = true;
      }
      checkSymbol (LITERAL_RPAR);
   }

   checkSymbol (LITERAL_RBRACE);

   if (isSymbol (LITERAL_QUESTION))
      checkSymbol (LITERAL_QUESTION);
   else
      checkSymbol (LITERAL_IMPL);

   return result;
}

GrmTerminal * GramParser::terminal ()
{
   GrmTerminal * result = new GrmTerminal;
   result->location = this->present;
   if (isSymbol (CHAR_LITERAL))
      result->value = readCharAsString ();
   else
      result->value = readString ();
   return result;
}

GrmNonterminal * GramParser::nonterminal ()
{
   GrmNonterminal * result = new GrmNonterminal;
   result->location = this->present;
   string txt = readIdent ();

   if (isSymbol (LITERAL_COLON))
   {
      nextToken ();
      result->kind = labeled_field;
      result->field_label = txt;
      result->name = readIdent ();
   }
   else if (isSymbol (LITERAL_INSERT))
   {
      nextToken ();
      result->kind = insert_field;
      result->insert_label = txt;
      result->name =  readIdent();
   }
   else if (isSymbol (LITERAL_EQUAL))
   {
      nextToken ();
      result->kind = assign_field;
      result->assign_label = readIdent ();
      result->name = readIdent ();
   }
   else
   {
      result->kind = anonymous_field;
      result->name = txt;
   }

   return result;
}

GrmNonterminal * GramParser::nonterminal_option ()
{
   GrmNonterminal * result = new GrmNonterminal;
   result->location = this->present;
   // LITERAL_LESS already read

   if (isSymbol (KEYWORD_add))
   {
      nextToken ();
      result->kind = add_field;
      checkSymbol (LITERAL_GREATER);
   }
   else if (isSymbol (KEYWORD_call))
   {
      nextToken ();
      result->kind = call_field;
      checkSymbol (LITERAL_GREATER);
   }
   else if (isSymbol (KEYWORD_result))
   {
      nextToken ();
      result->kind = return_field;
      checkSymbol (LITERAL_GREATER);
   }
   else stopUnexpected ();
   result->name = readIdent ();

   return result;
}

/* ---------------------------------------------------------------------- */

GrmNewOption * GramParser::new_option ()
{
   GrmNewOption * result = new GrmNewOption;
   checkSymbol (KEYWORD_new);
   result->type_name = readIdent ();
   if (isSymbol (LITERAL_COLON))
   {
      checkSymbol (LITERAL_COLON);
      result->super_name = readIdent ();
   }
   if (isSymbol (LITERAL_COMMA))
   {
      checkSymbol (LITERAL_COMMA);
      result->tag_name = readIdent ();
      checkSymbol (LITERAL_EQUAL);
      result->tag_value = readIdent ();
      // info (result->tag_name + " = " + result->tag_value);
   }
   checkSymbol (LITERAL_GREATER);
   return result;
}

GrmStoreOption * GramParser::store_option ()
{
   GrmStoreOption * result = new GrmStoreOption;
   checkSymbol (KEYWORD_store);
   result->name = readIdent ();
   checkSymbol (LITERAL_COLON);
   result->type = readIdent ();
   checkSymbol (LITERAL_GREATER);
   if (isSeparator (LITERAL_COLON))
   {
      checkSymbol (LITERAL_COLON);
      result->from = readIdent ();
   }
   return result;
}

GrmSilentOption * GramParser::silent_option ()
{
   GrmSilentOption * result = new GrmSilentOption;
   checkSymbol (KEYWORD_silent);
   checkSymbol (LITERAL_GREATER);
   return result;
}

GrmAdditionalOption * GramParser::additional_option ()
{
   GrmAdditionalOption * result = new GrmAdditionalOption;
   checkSymbol (KEYWORD_additional);
   result->name = readIdent ();
   checkSymbol (LITERAL_GREATER);
   return result;
}

GrmSetOption * GramParser::set_option ()
{
   GrmSetOption * result = new GrmSetOption;
   checkSymbol (KEYWORD_set);
   result->name = readIdent ();
   checkSymbol (LITERAL_EQUAL);
   result->value = simple_value ();
   checkSymbol (LITERAL_GREATER);
   return result;
}

GrmIncOption * GramParser::inc_option ()
{
   GrmIncOption * result = new GrmIncOption;
   checkSymbol (KEYWORD_inc);
   result->name = readIdent ();
   checkSymbol (LITERAL_GREATER);
   return result;
}

GrmInvokeOption * GramParser::invoke_option ()
{
   GrmInvokeOption * result = new GrmInvokeOption;
   checkSymbol (KEYWORD_invoke);
   result->name = readIdent ();
   checkSymbol (LITERAL_GREATER);
   return result;
}

GrmExecuteOption * GramParser::execute_option ()
{
   GrmExecuteOption * result = new GrmExecuteOption;
   checkSymbol (KEYWORD_execute);
   result->name = readIdent ();
   if (isSymbol (LITERAL_LPAR))
   {
      nextToken ();
      checkSymbol (LITERAL_RPAR);
      result->no_params = true;
   }
   checkSymbol (LITERAL_GREATER);
   return result;
}

GrmRedudantOption * GramParser::redudant_option ()
{
   GrmRedudantOption * result = new GrmRedudantOption;
   checkSymbol (KEYWORD_redudant);
   checkSymbol (LITERAL_GREATER);
   return result;
}

GrmLocationOption * GramParser::location_option ()
{
   GrmLocationOption * result = new GrmLocationOption;
   checkSymbol (KEYWORD_location);
   result->name = readIdent ();
   checkSymbol (LITERAL_GREATER);
   return result;
}

GrmStyleOption * GramParser::style_option ()
{
   GrmStyleOption * result = new GrmStyleOption;
   if (isSymbol (KEYWORD_space))
   {
      checkSymbol (KEYWORD_space);
      result->style = space_style;
   }
   else if (isSymbol (KEYWORD_no_space))
   {
      checkSymbol (KEYWORD_no_space);
      result->style = no_space_style;
   }
   else if (isSymbol (KEYWORD_new_line))
   {
      checkSymbol (KEYWORD_new_line);
      result->style = new_line_style;
   }
   else if (isSymbol (KEYWORD_empty_line))
   {
      checkSymbol (KEYWORD_empty_line);
      result->style = empty_line_style;
   }
   else if (isSymbol (KEYWORD_no_empty_line))
   {
      checkSymbol (KEYWORD_no_empty_line);
      result->style = no_empty_line_style;
   }
   else if (isSymbol (KEYWORD_indent))
   {
      checkSymbol (KEYWORD_indent);
      result->style = indent_style;
   }
   else if (isSymbol (KEYWORD_unindent))
   {
      checkSymbol (KEYWORD_unindent);
      result->style = unindent_style;
   }
   else
   {
      debug ("style_option" + tokenTxt);
      stopUnexpected ();
   }
   checkSymbol (LITERAL_GREATER);
   return result;
}


/* ---------------------------------------------------------------------- */

GramParser::GramParser ()
{ }

/* ---------------------------------------------------------------------- */

CLOSE_NAMESPACE
