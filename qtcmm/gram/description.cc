
/* description.cc */

#include "description.h"
#include "str.h"

OPEN_NAMESPACE

/* GramDescription */

GramDescription::GramDescription () :
   env (NULL),
   conf (NULL)
{ }

/* ---------------------------------------------------------------------- */

void GramDescription::code_enum_type (EnumType * type)
{
   io.putLn ("enum " + type->name);
   io.putLn ("{");
   io.indent ();

   ProgItem * item = type->getFirstElem ();
   while (item != NULL)
   {
      string item_name = item->name;
      io.put (item_name);
      item = item->getNextElem ();
      if (item != NULL) io.put (",");
      io.putEol ();
   }

   io.unindent ();
   io.putLn ("};");
   io.emptyLine ();
}

/* ---------------------------------------------------------------------- */

void GramDescription::code_class (Class * cls)
{
   io.put ("class " + cls->name);
   if (cls->from != NULL)
   {
      io.put (" : public " + cls->from->name);
   }
   io.putEol ();

   io.putLn ("{");
   io.indent ();

   ProgItem * p = cls->getFirstElem ();
   while (p != NULL)
   {
      Attr * attr = p->toAttr ();
      if (attr != NULL)
      {
          string attr_type = trim (attr->type);
          io.putLn (attr_type + " " + attr->name + ";");
      }
      p = p->getNextElem ();
   }

   io.unindent ();
   io.putLn ("};");
   io.emptyLine ();
}


/* ---------------------------------------------------------------------- */

void GramDescription::code_output ()
{
   io.open (conf->description_output);

   // enumeration types
   ProgItem * item = env->common_module->getFirstElem ();
   while (item != NULL)
   {
      EnumType * type = item->toEnumType ();

      if (type != NULL)
         code_enum_type (type);

      item = item->getNextElem ();
   }

   // classes
   Class * cls = env->getFirstClass ();
   while (cls != NULL)
   {
      code_class (cls);
      cls = cls->getNextClass ();
   }

   // rules
   GrmRule * rule = env->getFirstRule ();
   while (rule != NULL)
   {
      process_rule (rule);
      rule = rule->next;
   }

   io.store ();
}

/********************************* RULES **********************************/

void GramDescription::process_terminal (GrmTerminal * term)
{
   io.put (quoteStr (term->value));
   io.put (" ");
}

void GramDescription::process_nonterminal (GrmNonterminal * nonterm)
{
   io.put (nonterm->name);
   io.put (" ");
}

void GramDescription::process_ebnf (GrmEbnf * ebnf)
{
   if (ebnf->prev != NULL) // not exact
      io.putEol ();

   io.put ("(");
   io.putEol ();
   io.indent ();

   process_block (ebnf->block);

   string mark = "";
   if (ebnf->mark == question_mark) mark = "?";
   else if (ebnf->mark == asterisk_mark) mark = "*";
   else if (ebnf->mark == plus_mark) mark = "@";

   io.unindent ();
   io.putEol ();
   io.put (")" + mark);
   io.putEol ();
}

void GramDescription::process_alternative (GrmAlternative * alt)
{
   // alternative items
   GrmAltItem * item = alt->first;
   while (item != NULL)
   {
      if (item->conv_GrmTerminal () != NULL)
      {
         process_terminal (item->conv_GrmTerminal ());
      }

      else if (item->conv_GrmNonterminal () != NULL)
      {
         process_nonterminal (item->conv_GrmNonterminal ());
      }

      else if (item->conv_GrmEbnf () != NULL)
      {
         process_ebnf (item->conv_GrmEbnf ());
      }

      item = item->next;
   }
}

void GramDescription::process_block (GrmBlock * block)
{
   // alternatives
   GrmAlternative * alt =  block->first;
   while (alt != NULL)
   {
      process_alternative (alt);
      if (alt->next != NULL)
      {
         io.put ("|");
         io.putEol ();
      }
      alt = alt->next;
   }
}

void GramDescription::process_rule (GrmRule * rule)
{
   io.put (rule->name);
   io.put (" ");
   io.put (":");
   io.putEol ();
   io.indent ();

   if (rule->block != NULL)
      process_block (rule->block);

   io.unindent ();
   io.put (";");
   io.putEol ();

   io.emptyLine ();
}

/* ---------------------------------------------------------------------- */

CLOSE_NAMESPACE
