
/* parsing.cc */

#include "parsing.h"

#include "str.h"
#include "conv.h"
#include "inf.h"

OPEN_NAMESPACE

/********************************** CODE **********************************/

Expr * or_expr (Expr * a, Expr * b)
{
   Expr * result = NULL;

   if (a == NULL)
      result = b;
   else if (b == NULL)
      result = a;
   else
      result = joinExpr (a, "||", b);

   return result;
}

Expr * and_expr (Expr * a, Expr * b)
{
   Expr * result = NULL;

   if (a == NULL)
      result = b;
   else if (b == NULL)
      result = a;
   else
      result = joinExpr (a, "&&", b);

   return result;
}

Expr * parenthesis_expr (Expr * a)
{
   Expr * result = NULL;

   if (a != NULL)
   {
      // INTO
      Expr * io = new Expr;
      io->put ("(" + exprToStr (a) + ")");
      result = io;
      // END
   }

   return result;
}

/* true if the expression has a top-level || (needs parentheses
   when used as an operand of &&) */
bool expr_has_top_level_or (Expr * expr)
{
   if (expr == NULL)
      return false;

   BasicItem * item = expr->getFirstElem ();
   while (item != NULL)
   {
      TextItem * text = dynamic_cast <TextItem *> (item);
      if (text != NULL && text->code == " || ")
         return true;
      item = item->getNextElem ();
   }

   return false;
}

/****************************** SYMBOL TYPE *******************************/

void GramParsing::code_symbol_type ()
{
   // no symbol, end of source

   env->create_symbol (conf->no_symbol, "", "", "end of source");

   // primitive blocks

   GrmRule * rule = env->getFirstRule ();
   while (rule != NULL)
   {
      if (rule->mode == primitive_mode)
      {
         string id = conf->primitive_prefix + rule->primitive_symbol;
         env->create_symbol (id, rule->primitive_symbol, "", rule->name);
         // first parameter is identifier used in 'symbol' enumeration type
         // Second parameter contains name of primitive item
         // Third parameter contains keyword or delimiter
         // last parameter is stored in generated 'conv' table,
         //   which is used for diagnostic messages
         //   If last parameter is empty than third or second parameter is used
      }
      rule = rule->next;
   }

   // delimiters

   GramDelimiter * lit = env->getFirstDelimiter ();
   while (lit != NULL)
   {
      string id = conf->delimiter_prefix + lit->identifier;
      env->create_symbol (id, "", lit->text, "");
      lit = lit->getNextDelimiter ();
   }

   // keywords

   GramKeyword * token = env->getFirstKeyword ();
   while (token != NULL)
   {
      string id = conf->keyword_prefix + token->text;
      if (conf->keyword_prefix == "")
         id = upperCase (token->text); // !?

      env->create_symbol (id, "", token->text, "");
      token = token->getNextKeyword ();
   }

   // symbol type

   assert (env->lexer_module != NULL);

   if (conf->symbol_type == "int")
   {
      int inx = 0; // !?
      GramSymbol * sym = env->getFirstSymbol ();
      while (sym != NULL)
      {
         // string code = "const int " + sym->name + " = " + NumToStr (inx) + ";";
         // env->lexer_module->addSimpleDecl (intf, code, enum_group);

         string code = "static const int " + sym->name + " = " + IntToStr (inx) + ";";
         env->lexer_class->addSimpleDecl (intf, code, enum_group);

         sym = sym->getNextSymbol ();
         inx ++;
      }
   }
   else
   {
      EnumType * enum_type = new EnumType;
      enum_type->name = conf->symbol_type;
      enum_type->group = enum_group;
      env->lexer_module->add (enum_type);

      GramSymbol * sym = env->getFirstSymbol ();
      while (sym != NULL)
      {
         EnumItem * enum_item = new EnumItem;
         enum_item->name = sym->name;
         enum_type->add (enum_item);
         sym = sym->getNextSymbol ();
      }
   }
}

void GramParsing::code_symbol_conv ()
{
   int cnt = 0;
   GramSymbol * sym = env->getFirstSymbol ();
   while (sym != NULL)
   {
      cnt ++;
      sym = sym->getNextSymbol ();
   }

   // INTO
   string conv = conf->internal_prefix + "conv";
   string conv_type = conf->conv_type;
   string param = conf->param_prefix + "param";
   string table = conf->variable_prefix + "table";
   string num = IntToStr (cnt);
   // string conv (conv_type param)
   Function * f = new Function;
   f->type = "string";
   f->name = conv;
   f->addParam (conv_type, param);
   insertMethod (env->lexer_class, PublicAccess, f, gram_keyword_group);

   f->putLn ("static const string " + table + " [" + num + "] =");
   f->putLn ("{");
   f->indent ();

   sym = env->getFirstSymbol ();
   while (sym != NULL)
   {
      string value = sym->text;

      if (sym->note != "")
         value = replaceChars (sym->note, '_', ' '); // !?

      f->put (quoteStr (value));

      sym = sym->getNextSymbol ();

      if (sym != NULL)
         f->put (",");

      f->putLn ("");
   }

   f->unindent ();
   f->putLn ("};");
   f->putLn ("return " + table + " [" + param + "];");
   // END
}

/******************************* DELIMITERS *******************************/

void store_delimiter (TItem * root, string id, string txt, int level = 0)
{
   assert (root != NULL);
   int len = txt.length ();

   assert (level < len);
   char c = txt [level]; // current character

   // find position
   TItem * p = root->getFirst ();
   while (p != NULL && p->key < c)
      p = p->getNext ();

   TItem * n = NULL;  // target for new item

   if (p != NULL && p->key == c) // item with letter found
   {
      n = p;
   }
   else // letter not present, create new item
   {
      n = new TItem ();
      n->key = c;

      if (p == NULL)
         root->insertLast (n);
      else
         p->insertBefore (n);
   }

   if (level+1 == len)
   {
      // store value at current level
      if (n->used)
         gram_error ("Identifier already defined: " + txt);
      n->used = true;
      n->complete = true;
      n->value = txt;
      n->name = id;
   }
   else
   {
      // continue with next level
      store_delimiter (n, id, txt, level+1);
   }
}

Stat * GramParsing::produce_delimiters (TItem * item, int level)
{
   Stat * result = NULL;
   // DEFINE
   string id = item->name;
   // END OF DEFINE

   if (item->getFirst () == NULL)
   {
      assert (item->used);
      // INTO
      Stat * io = new Stat;
      io->putLn ("return " + id + ";");
      result = io;
      // END
   }
   else
   {
      StatList * code = NULL;

      // INTO
      Stat * io = new Stat;
      if (level == 0)
      {
         io->putLn ("switch (tokenSym)");
         io->putLn ("{");
            io->indent ();
            io->location (code);
            io->unindent ();
         io->putLn ("}");
      }
      else
      {
         io->putLn ("switch (inpCh)");
         io->putLn ("{");
            io->indent ();
            io->location (code);
            io->unindent ();
         io->putLn ("}");
      }
      result = io;
      // END

      TItem * p = item->getFirst ();
      while (p != NULL)
      {
         // INTO
         string letter = quoteChr (p->key);
         Stat * stat = produce_delimiters (p, level + 1);
         ProgItem * io = code;
         io->putLn ("case " + letter + " :");
         io->indent ();
         if (level != 0)
         {
            io->putLn ("nextCh ();");
         }
         io->add (stat);
         io->unindent ();
         // END
         p = p->getNext ();
      }

      if (item->used)
      {
         // INTO
         ProgItem * io = code;
         io->putLn ("default :");
         io->indent ();
         io->putLn ("return " + id + ";");
         io->unindent ();
         // END
      }

      if (level == 0)
      {
         // INTO
         ProgItem * io = code;
         io->putLn ("default :");
         io->indent ();
         string stop  = conf->internal_prefix + "stop";
         string msg = quoteStr ("Unexpected token");
         io->putLn (stop + " (" + msg + ");");
         io->unindent ();
         // END
      }
   }

   return result;
}

void GramParsing::code_delimiters ()
{
   TItem * root = new TItem;

   GramDelimiter * lit = env->getFirstDelimiter ();
   while (lit != NULL)
   {
      GramSymbol * sym = env->find_symbol (lit->text);
      store_delimiter (root, sym->name, sym->text);
      lit = lit->getNextDelimiter ();
   }

   // INTO
   string symbol_type = conf->symbol_type;
   string delimiter = conf->internal_prefix + "delimiter";
   Stat * stat = produce_delimiters (root);
   // symbol_type delimiter ()
   Function * f = new Function;
   f->type = symbol_type;
   f->name = delimiter;
      f->add (stat);
      f->putLn ("assert (false);");
   insertMethod (env->lexer_class, PublicAccess, f, gram_keyword_group);
   // END

   delete root;
}

/******************************** KEYWORDS ********************************/

void store_keyword (TItem * root, string id, string txt, int level = 0)
{
   // info ("ADD_ITEM txt=" + txt + " level=" + IntToStr (level));

   assert (root != NULL);
   int len = txt.length ();
   assert (level < len);
   char c = txt [level]; // current character

   // find position
   TItem * p = root->getFirst ();
   while (p != NULL && p->key < c)
      p = p->getNext ();

   TItem * n = NULL;  // target for new item

   if (p != NULL && p->key == c) // item with letter found
   {
      if (p->used) // target item is used for text value
      {
         if (! p->complete) // target item can be extended with next level
         {
            store_keyword (p, p->name, p->value, level+1); // add item at next level
            p->used = false; // mark target item as not used for text value
            p->complete = false;
            p->value = "";
            p->name = "";
         }
      }
      n = p;
   }
   else // letter not present, create new item
   {
      n = new TItem ();
      n->key = c;
      // info ("TItem key=" + charToStr (c) + " txt=" + txt + " level=" + IntToStr (level));

      if (p == NULL)
         root->insertLast (n);
      else
         p->insertBefore (n);
   }

   if (level+1 == len)
   {
      // store value at current level
      if (n->used)
         gram_error ("Identifier already defined: " + txt);
      n->used = true;
      n->complete = true;
      n->name = id;
      n->value = txt;
   }
   else if (! n->used && n->getFirst () == NULL)
   {
      assert (!n->used);
      n->used = true;
      n->complete = false;
      n->name = id;
      n->value = txt;
   }
   else
   {
      // continue with next level
      store_keyword (n, id, txt, level+1);
   }
}

Stat * GramParsing::produce_keywords (TItem * item, int level)
{
   Stat * result = NULL;
   // DEFINE
   string id = item->name;
   string id_as_str = quoteStr (item->value);
   string level_as_num = IntToStr (level);
   string level_plus_one = IntToStr (level + 1);
   string param = conf->param_prefix + "param";
   string len = conf->variable_prefix + "len";
   // END OF DEFINE


   if (item->getFirst () == NULL)
   {
      assert (item->used);
      if (item->complete)
      {
         // INTO
         Stat * io = new Stat;
         io->putLn ("if (" + len + " == " + level_as_num + ")");
            io->indent ();
            io->putLn ("return " + id + ";");
            io->unindent ();
         result = io;
         // END
      }
      else if (item->value.length () == (size_t) (level+1))
      {
         // INTO
         string letter = quoteChr (item->value [level]);
         Stat * io = new Stat;
         io->putLn ("if (" + len + " == " + level_plus_one + " && " + param + " [" + level_as_num + "] == " + letter + ")");
            io->indent ();
            io->putLn ("return " + id + ";");
            io->unindent ();
         result = io;
         // END
      }
      else
      {
         // INTO
         Stat * io = new Stat;
         io->putLn ("if (" + param + " == " + id_as_str + ")");
            io->indent ();
            io->putLn ("return " + id + ";");
            io->unindent ();
         result = io;
         // END
      }
   }
   else
   {
      StatList * point = NULL;

      if (item->complete)
      {
         // INTO
         Stat * io = new Stat;
         io->putLn ("if (" + len + " == " + level_as_num + ")");
            io->indent ();
            io->putLn ("return " + id + ";");
            io->unindent ();
         io->putLn ("else");
            io->indent ();
            io->location (point);
            io->unindent ();
         result = io;
         // END
      }
      else if (item->used)
      {
         // impossible
         assert (false);
      }
      else if (level == 0)
      {
         // INTO
         Stat * io = new Stat;
         io->location (point);
         result = io;
         // END
      }
      else
      {
         // INTO
         Stat * io = new Stat;
         io->putLn ("if (" + len + " >= " + level_plus_one + ")");
            io->indent ();
            io->location (point);
            io->unindent ();
         result = io;
         // END
      }

      TItem * p = item->getFirst ();

      if (p->getNext () == NULL && p->getFirst () == NULL)
      {
         // optimalization for one item

         TItem * p = item->getFirst ();
         assert (p->used);

         if (p->complete)
         {
            // INTO
            string letter = quoteChr (p->key);
            string sub = p->name;
            ProgItem * io = point;
            io->putLn ("if (" + len + " == " + level_plus_one + " && " + param + " [" + level_as_num + "] == " + letter + ")");
               io->indent ();
               io->putLn ("return " + sub + ";");
               io->unindent ();
            // END
         }
         else
         {
            // INTO
            string sub = p->name;
            string sub_as_str = quoteStr (p->value);
            ProgItem * io = point;
            io->putLn ("if (" + param + " == " + sub_as_str + ")");
               io->indent ();
               io->putLn ("return " + sub + ";");
               io->unindent ();
            // END
         }
      }
      else
      {

         StatList * code = NULL;

         // INTO
         ProgItem * io = point;
         io->putLn ("switch (" + param + " [" + level_as_num + "])");
         io->putLn ("{");
            io->indent ();
            io->location (code);
            io->unindent ();
         io->putLn ("}");
         // END

         while (p != NULL)
         {
            // INTO
            string letter = quoteChr (p->key);
            Stat * stat = produce_keywords (p, level + 1);
            ProgItem * io = code;
            io->putLn ("case " + letter + " :");
            io->indent ();
            io->add (stat);
            io->putLn ("break;");
            io->unindent ();
            // END
            p = p->getNext ();
         }
      }
   }

   return result;
}

void GramParsing::code_keywords ()
{
   TItem * root = new TItem;

   GramKeyword * token = env->getFirstKeyword ();
   while (token != NULL)
   {
      store_keyword (root, conf->keyword_prefix + token->text, token->text);
      token = token->getNextKeyword ();
   }

   // INTO
   string symbol_type = conf->symbol_type;
   string keyword = conf->internal_prefix + "keyword";
   string param = conf->param_prefix + "param";
   string len = conf->variable_prefix + "len";
   Stat * stat = produce_keywords (root);
   string no_symbol = conf->no_symbol;
   // symbol_type keyword (string param)
   Function * f = new Function;
   f->type = symbol_type;
   f->name = keyword;
   f->addParam ("string", param);
      f->putLn ("int " + len + " = " + param + ".length ();");
      f->putLn ("assert (" + len + " > 0);");
      f->add (stat);
      f->putLn ("return " + no_symbol + ";");
   insertMethod (env->lexer_class, PublicAccess, f, gram_keyword_group);
   // END

   delete root;
}

/****************************** SYMBOL SETS *******************************/

void GramSet::unite (GramSet & other)
{
   if (other.epsilon)
      epsilon = true;

   for (int i = 0; i < count; i++)
      if (other.table [i])
         table [i] = true;
}

void GramSet::concatenate_symbol (int inx)
{
   if (epsilon)
   {
      epsilon = false;

      assert (inx <= count);
      table [inx] = true;
   }
}

void GramSet::concatenate (GramSet & other)
{
   if (epsilon)
   {
      epsilon = other.epsilon;

      for (int i = 0; i < count; i++)
         if (other.table [i])
            table [i] = true;
   }
}

void GramSet::compatible (GramSet & other,
                           GramEnv * env,
                           bool & result,
                           string & note)
{
   result = true;
   note = "";

   for (int i = 0; i < count; i++)
      if (table [i] && other.table [i])
      {
         result = false;

         if (note != "")
            note += ", ";

         GramSymbol * sym = env->get_symbol (i);
         note += sym->name;
      }

   if (epsilon && other.epsilon)
   {
      result = false;

      if (note != "")
         note += ", ";

      note += "epsilon";
   }
}

/* ---------------------------------------------------------------------- */

void GramSet::allocate (int p_count)
{
   epsilon = true;
   count = p_count;
   table = new int [count];

   for (int i = 0; i < count; i++)
      table [i] = false;

}

GramSet::~GramSet ()
{
   if (count != 0)
      delete [] table;
}

/* ---------------------------------------------------------------------- */

int GramSet::item_count ()
{
   int result = 0;

   for (int i = 0; i < count; i++)
      if (table [i])
         result ++;

   return result;
}

/* ---------------------------------------------------------------------- */

string GramParsing::ascii_key (GramSet * s)
{
   // create string (7 items per byte)
   // used as key in dictionary of allocated set variables

   assert (s != NULL);

   const int step = 7; // used bits per byte
   const char space = ' '; // representation of zero
   int len = (s->count + step - 1) / step; // number of bytes

   char * tab = new char [len+1]; // allocate array
   for (int i = 0; i < len; i++)
      tab [i] = space; // empty text
   tab [len] = 0;

   int pos = 0; // byte position
   int bit = 0; // bit position
   for (int inx = 0; inx < s->count; inx++)
   {
      if (s->table [inx]) // data from GramSet
         tab [pos] += (1 << bit); // add bit to temporary array

      if (bit < step-1)
      {
         bit ++;
      }
      else
      {
         bit = 0;
         pos ++;
      }
   }

   string result = tab; // convert to std::string
   delete [] tab;
   return result;
}

/* ---------------------------------------------------------------------- */

string GramParsing::condition_set (GramSet * s)
{
   // declare byte array for symbol set

   assert (s != NULL);

   string key = ascii_key (s);
   string result = symbol_set_dict.get (key); // check if variable already exists

   if (result == "")
   {
      symbol_set_count ++;
      result = conf->internal_prefix + "set_" + IntToStr (symbol_set_count);
      symbol_set_dict.store (key, result); // store new variable name  into dictionary

      // comment

      string txt = result + " : ";
      int cnt = txt.length ();
      bool start = true;
      for (int inx = 0; inx < s->count; inx ++)
         if (s->table [inx])
         {
            string id = env->get_symbol (inx) ->name;

            if (! start)
            {
               txt += ",";
               cnt ++;

               if (cnt + id.length () > 64)
               {
                  // new comment line
                  txt += lf;
                  txt += "   ";
                  cnt = 3;
               }
               else
               {
                  txt += " ";
                  cnt ++;
               }

            }
            start = false;

            txt += id;
            cnt += id.length ();
         }

      // create temporary array (8 items per byte) (for generated code)

      int len = (s->count + 7) / 8; // number of bytes
      unsigned char * tab = new unsigned char [len]; // allocate
      for (int i = 0; i < len; i ++) // clear
         tab[i] = 0;

      int pos = 0; // byte position
      int bit = 0; // bit position
      for (int inx = 0; inx < s->count; inx ++)
      {
         if (s->table [inx]) // data from GramSet
            tab [pos] += (1 << bit); // add bit to temporary array

         if (bit < 7)
            bit ++;
         else
         {
            bit = 0;
            pos ++;
         }
      }

      // create list of values

      // INTO
      string id = result;
      string num = IntToStr (len);

      SimpleDecl * io = new SimpleDecl;
      io->putLn ("/* " + txt + " */"); // comment
      io->putLn (""); // empty line
      io->putLn ("const unsigned char " + id + " [" + num + "] = {");
      io->indent ();
      // END

      for (int i = 0; i < len; i ++)
      {
         // INTO
         string value = IntToStr (tab [i]);
         io->put (value);
         if (i+1 < len)
            io->putLn (",");
         else
            io->putLn ("");
         // END
      }

      // INTO
      io->unindent ();
      io->putLn ("};");
      io->putLn (""); // empty line

      io->kind = impl;
      io->group = gram_set_group;
      env->parser_module->add (io);
      // env->parser_class->add (io);
      // END
   }

   return result;
}

/* ---------------------------------------------------------------------- */

Expr * GramParsing::condition_expr (GramSet * s)
{
   Expr * result = NULL;
   assert (s != NULL);

   const int limit = 3; // maximum number of items for inline testing

   if (! s->epsilon)
   {
      if (s->epsilon) // !?
      {
          Expr * tmp_expr = NULL;

          // INTO
          Expr * io = new Expr;
          io->put ("epsilon");
          tmp_expr = io;
          // END

          result = or_expr (result, tmp_expr);
      }

      if (s->item_count () <= limit)
      {
         // compare with single items
         for (int i = 0; i < s->count; i++)
            if (s->table [i])
            {
                // DEFINE
                string symbol = conf->util_func_prefix + "isSymbol";
                string name = env->get_symbol (i)->name;
                // END OF DEFINE


                Expr * tmp_expr = NULL;
                // INTO
                Expr * io = new Expr;
                io->put (symbol + " (" + name + ")");
                tmp_expr = io;
                // END
                result = or_expr (result, tmp_expr);
            }
      }
      else
      {
         // use byte array
         string id = condition_set (s); // symbol set identifier
         Expr * tmp_expr = NULL;
         string test = conf->util_func_prefix + "testSymbols";
         // INTO
         Expr * io = new Expr;
         io->put (test + " (" + id + ")");
         tmp_expr = io;
         // END
         result = or_expr (result, tmp_expr);
      }

      if (result == NULL) // !?
      {
         // INTO
         Expr * io = new Expr;
         io->put ("unknown");
         result = io;
         // END
      }
   }

   return result;
}

/* ---------------------------------------------------------------------- */

void GramParsing::concat_subrule_symbols (string subrule_name, GramSet * result)
{
   GrmRule * rule = env->find_rule (subrule_name);

   if (! rule->evaluating)
   {
      if (rule->symbol_set == NULL)
         rule_symbols (rule);

      result->concatenate (* rule->symbol_set);
   }
}

void GramParsing::concat_term_symbol (string term_name, GramSet * result)
{
    GramSymbol * t = env->find_symbol (env->strip_quotes (term_name));
    bool ignore = (t->text == "<") && conf->ignore_tag_marks;
    if (! ignore)
       result->concatenate_symbol (t->index);
}

void GramParsing::concat_primitive_symbol (string term_name, GramSet * result)
{
    GramSymbol * t = env->find_primitive_symbol (term_name);
    result->concatenate_symbol (t->index);
}

/* ---------------------------------------------------------------------- */

GramSet * GramParsing::alt_symbols (GrmAlternative * alt)
{
   GramSet * result = env->allocate_set ();

   alt->directed = (alt->silent != NULL);

   GrmAltItem * item = alt->first;
   while (item != NULL && result->epsilon)
   {
      if (item->conv_GrmTerminal () != NULL)
      {
         // terminal
         GrmTerminal * term = item->conv_GrmTerminal ();
         if (! env->inside_predicate ())
         {
            concat_term_symbol (term->value, result);
         }
      }
      else if (item->conv_GrmNonterminal () != NULL)
      {
         // nonterminal
         GrmNonterminal * nonterm = item->conv_GrmNonterminal ();
         concat_subrule_symbols (nonterm->name, result);
      }
      else if (item->conv_GrmEbnf () != NULL)
      {
         // ebnf
         GrmEbnf * ebnf = item->conv_GrmEbnf ();

         GramSet * tmp = block_symbols (ebnf->block);

         if (ebnf->mark == question_mark || ebnf->mark == asterisk_mark)
            tmp->epsilon = true;

         result->concatenate (*tmp);

         delete tmp;
      }
      else if (item->conv_GrmSyntacticPredicate()!= NULL)
      {
         // syntactic predicate
         alt->directed = true;
      }
      else if (item->conv_GrmSemanticPredicate () != NULL)
      {
         // semantic predicate
         alt->directed = true;
      }

      item = item->next;
   }

   alt->empty = result->epsilon;

   return result;
}

GramSet * GramParsing::block_symbols (GrmBlock * block)
{
   GramSet * result = env->allocate_set ();
   result->epsilon = (block->first == NULL);

   GramSet * check = env->allocate_set ();
   check->epsilon = false;

   GrmAlternative * alt = block->first;
   while (alt != NULL)
   {
      GramSet * tmp = alt_symbols (alt);

      if (! alt->directed)
      {
         bool ok;
         string note;
         check->compatible (*tmp, env, ok, note);
         if (! ok)
            gram_warning ("GRAMMAR CONFLICT: " + current_rule->name + ": " + note);

         check->unite (*tmp);
      }

      result->unite (*tmp);
      delete tmp;

      alt = alt->next;
   }

   return result;
}

/* ---------------------------------------------------------------------- */

GramSet * GramParsing::primitive_rule_symbols (GrmRule * rule)
{
   GramSet * result = env->allocate_set ();
   concat_primitive_symbol (rule->primitive_symbol, result);
   result->epsilon = false;
   return result;
}

void GramParsing::rule_symbols (GrmRule * rule)
{
   assert (! rule->evaluating);
   rule->evaluating = true;

   assert (rule->symbol_set == NULL);
   rule->symbol_set = env->allocate_set ();

   if (rule->mode == primitive_mode)
   {
      rule->symbol_set = primitive_rule_symbols (rule);
   }
   else
   {
      rule->symbol_set = block_symbols (rule->block);
   }

   rule->evaluating = false;
}

/************************** SYNTACTIC PREDICATES ***************************/

bool GramParsing::simple_item (GrmAltItem * item)
{
   bool ok = false;

   if (item->conv_GrmTerminal () != NULL)
   {
      // terminal
      ok = true;
   }
   else if (item->conv_GrmNonterminal () != NULL)
   {
      // nonterminal
      GrmNonterminal * nonterm = item->conv_GrmNonterminal ();
      GrmRule * r = env->find_rule (nonterm->name); // sub-rule
      // GrmRule * r = nonterm->rule_ref; // sub-rule
      if (r->mode == primitive_mode)
         ok = true;
   }

   return ok;
}

bool GramParsing::superfluous_syntactic_predicate (GrmBlock * block)
{
   // check predicate expression
   // test length of alternatives

   bool result = true;

   GrmAlternative * alt = block->first;

   if (alt == NULL)
      gram_error ("Empty syntactic predicate");

   while (alt != NULL)
   {
      GrmAltItem * item = alt->first;

      if (item == NULL)
         gram_error ("Empty alternative in syntactic predicate");

      if (item->next != NULL)
         result = false; // two or more items in alternative

      while (item != NULL)
      {
         if (! simple_item (item))
            result = false;

         item = item->next;
      }

      alt = alt->next;
   }

   return result;
}

bool GramParsing::simple_syntactic_predicate (GrmBlock * block)
{
   bool result = true;

   GrmAlternative * alt = block->first;

   if (alt == NULL)
      gram_error ("Empty syntactic predicate");

   while (alt != NULL)
   {
      GrmAltItem * item = alt->first;

      if (item == NULL)
         gram_error ("Empty alternative in syntactic predicate");

      while (item != NULL)
      {
         if (! simple_item (item))
            result = false;

         item = item->next;
      }

      alt = alt->next;
   }

   return result;
}

Expr * GramParsing::syntactic_predicate_expr (GrmAltItem * item)
{
   GramSet * result = env->allocate_set ();

   if (item->conv_GrmTerminal () != NULL)
   {
      // terminal
      GrmTerminal * term = item->conv_GrmTerminal ();
      concat_term_symbol (term->value, result);
   }
   else if (item->conv_GrmNonterminal () != NULL)
   {
      // nonterminal
      GrmNonterminal * nonterm = item->conv_GrmNonterminal ();
      concat_subrule_symbols (nonterm->name, result);
   }

   Expr * expr = condition_expr (result);
   delete result;
   return expr;
}


void GramParsing::syntactic_predicate_item (GrmAltItem * item, Expr * & expr, Stat * & stat)
{
   expr = syntactic_predicate_expr (item);

   if (item->next == NULL)
   {
      // INTO
      string answer = conf->variable_prefix + "answer";
      Stat * io = new Stat;
      io->putLn (answer + " = true;");
      stat = io;
      // END
   }
   else
   {
      Expr * inner_expr = NULL;
      Stat * inner_stat = NULL;
      syntactic_predicate_item (item->next, inner_expr, inner_stat);

      // INTO
      string next = conf->util_func_prefix + "nextToken";
      Stat * io = new Stat;
      io->putLn ("{");
         io->indent ();
         io->putLn (next + " ();");
         io->putLn ("if (" + exprToStr (inner_expr) + ")");
            io->indent ();
            io->add (inner_stat);
            io->unindent ();
         io->unindent ();
      io->putLn ("}");
      stat = io;
      // END
   }
}

void GramParsing::syntactic_predicate_alt (GrmAlternative * alt, Expr * & expr, Stat * & stat)
{
   GrmAltItem * item = alt->first;
   if (item == NULL)
      gram_error ("Empty alternative in syntactic predicate");

   syntactic_predicate_item (item, expr, stat);
}

Expr * GramParsing::syntactic_predicate_condition (GrmBlock * block)
{
   StatList * save_code = current_code;

   // create function

   cond_count ++;
   string func = conf->internal_prefix + "condition_" + IntToStr (cond_count);
   // DEFINE
   string answer = conf->variable_prefix + "answer";
   string inx = conf->variable_prefix + "inx";
   string mark_type = conf->mark_type;
   string mark = conf->util_func_prefix + "mark";
   string rewind = conf->util_func_prefix + "rewind";
   string save_trace = conf->util_func_prefix + "saveTrace";
   string restore_trace = conf->util_func_prefix + "restoreTrace";
   // END OF DEFINE


   // create code

   if (simple_syntactic_predicate (block))
   {
      // without try statement

      // INTO
      {
      // bool func ()
      Function * f = new Function;
      f->type = "bool";
      f->name = func;
         f->putLn ("bool " + answer + " = false;");
         f->putLn (mark_type + " " + inx + " = " + mark + " ();");
         f->emptyLine ();

         f->location (current_code);
         f->emptyLine ();

         f->putLn (rewind + " (" + inx + ");");
         f->putLn ("return " + answer + ";");
      insertMethod (env->parser_class, PublicAccess, f, gram_syntactic_predicate_group);
      }
      // END

      GrmAlternative * alt = block->first;

      if (alt == NULL)
         gram_error ("Empty syntactic predicate");

      while (alt != NULL)
      {
         Expr * expr = NULL;
         Stat * stat = NULL;
         syntactic_predicate_alt (alt, expr, stat);
         if (alt != block->first)
            current_code->put ("else ");
         current_code->putLn ("if (" + exprToStr (expr) + ")");
         // current_code->putLn ("{");
         current_code->indent ();
         current_code->add (stat);
         current_code->unindent ();
         // current_code->putLn ("}");
         alt = alt->next;
      }
   }
   else
   {
      // with try statement

      StatList * code = NULL;

      // INTO
      {
      // bool func ()
      Function * f = new Function;
      f->type = "bool";
      f->name = func;
         f->putLn ("bool " + answer + " = true;");
         f->putLn (mark_type + " " + inx + " = " + mark + " ();");
         f->putLn (save_trace + " ();");
         f->emptyLine ();

         f->putLn ("try");
         f->putLn ("{");
            f->indent ();
            f->location (code);
            f->unindent ();
         f->putLn ("}");
         f->putLn ("catch (IOException & e)");
         f->putLn ("{");
            f->indent ();
            f->putLn (answer + " = false;");
            f->unindent ();
         f->putLn ("}");
         f->emptyLine ();

         f->putLn (restore_trace + " ();");
         f->putLn (rewind + " (" + inx + ");");
         f->putLn ("return " + answer + ";");
      insertMethod (env->parser_class, PublicAccess, f, gram_syntactic_predicate_group);
      }
      // END

      current_code = code;

      pred_block (block);
   }

   // restore

   current_code = save_code;

   Expr * result = NULL;

   // INTO
   Expr * io = new Expr;
   io->put (func + " ()");
   result = io;
   // END

   return result;
}

/* ---------------------------------------------------------------------- */

void GramParsing::pred_nonterminal (GrmNonterminal * nonterm)
{
   GrmRule * r = env->find_rule (nonterm->name); // sub-rule
   // GrmRule * r = nonterm->rule_ref; // sub-rule

   // INTO
   string parse = conf->rule_prefix + r->name;
   current_code->putLn (parse + " ();");
   // END
}

void GramParsing::pred_alt_item (GrmAltItem * item)
{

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
      pred_nonterminal (nonterm);
   }
   else gram_error_item ("Predicate too complicated",item);
}

void GramParsing::pred_alt (GrmAlternative * alt)
{

   GrmAltItem * item = alt->first;
   while (item != NULL)
   {
      pred_alt_item (item);
      item = item->next;
   }
}

void GramParsing::pred_block (GrmBlock * block)
{
   // alternatives
   GrmAlternative * alt = block->first;
   if (alt != NULL)
   {
      pred_alt (alt); // code for alternative

      if (alt->next != NULL)
         gram_error_item ("Predicate too complicated", alt->next);
   }
}

/******************************* TRY OPTION *******************************/

#if 0
Expr * GramParsing::try_option_condition (GrmTryOption * option)
{
   StatList * save_code = current_code;
   string save_variable = current_variable;
   current_variable = conf->param_prefix + "result";

   // create function

   cond_count ++;
   string func = conf->internal_prefix + "condition_" + IntToStr (cond_count);

   string type = current_rule->type_decl ();
   if (current_rule->mode == select_mode)
      type = type + " &";

   // INTO
   {
   string answer = conf->variable_prefix + "answer";
   string inx = conf->variable_prefix + "inx";
   string mark_type = conf->mark_type;
   string mark = conf->util_func_prefix + "Mark";
   string rewind = conf->util_func_prefix + "Rewind";
   string release = conf->util_func_prefix + "Release";
   string save_trace = conf->util_func_prefix + "saveTrace";
   string restore_trace = conf->util_func_prefix + "restoreTrace";
   // bool func (type current_variable )
   Function * f = new Function;
   f->type = "bool";
   f->Name = func;
   f->addParam (type, current_variable);
      f->putLn ("bool " + answer + " = true;");
      f->putLn (mark_type + " " + inx + " = " + mark + " ();");
      f->putLn (save_trace + " ();");
      f->emptyLine ();

      f->putLn ("try");
      f->putLn ("{");
         f->indent ();
         f->location (current_code);
         f->putLn (release + " (" + inx + ");");
         f->unindent ();
      f->putLn ("}");
      f->putLn ("catch (IOException & e)");
      f->putLn ("{");
         f->indent ();
         f->putLn (answer + " = false;");
         f->putLn (rewind + " (" + inx + ");");
         f->unindent ();
      f->putLn ("}");
      f->putLn (restore_trace + " ();");
      f->emptyLine ();

      f->putLn ("return " + answer + ";");
   insertMethod (env->parser_class, PublicAccess, f, gram_syntactic_predicate_group);
   }
   // END

   // create code

   GrmAltItem * item = option;
   while (item != NULL)
   {
      code_alt_item (item);
      item = item->next;
   }

   // restore

   current_code = save_code;
   current_variable = save_variable;

   // create expression

   Expr * result = NULL;

   // INTO
   {
   Expr * io = new Expr;
   io->put (func + " (" + current_variable + ")");
   result = io;
   }
   // END

   return result;
}
#endif


/************************** SEMANTIC PREDICATES ***************************/

Expr * GramParsing::semantic_predicate_condition (GrmSemanticPredicate * predicate)
{
   Expr * result = NULL;
   // DEFINE
   string func = predicate->name;
   // END OF DEFINE


   if (predicate->no_params)
   {
      // INTO
      Expr * io = new Expr;
      io->put (func + " ()");
      result = io;
      // END
   }
   else
   {
      // INTO
      string item = current_variable;
      if (predicate->up->continue_alt)
         if (! current_rule->choose_compatible_type)
            item = conf->variable_prefix + "result0";

      Expr * io = new Expr;
      io->put (func + " (" + item + ")");
      result = io;
      // END
   }

   return result;
}

/* ---------------------------------------------------------------------- */

Expr * GramParsing::additional_condition (GrmAlternative * alt)
{
   Expr * result = NULL;

   GrmAltItem * item = alt->first;
   while (item != NULL)
   {
      Expr * tmp_expr = NULL;

      GrmSyntacticPredicate * spec = item->conv_GrmSyntacticPredicate ();
      if (spec != NULL)
      {
         if (item->prev != NULL)
            error ("Syntactic predicate not supported here");

         if (! superfluous_syntactic_predicate (spec->block))
            tmp_expr = syntactic_predicate_condition (spec->block);
      }
      else
      {
         GrmSemanticPredicate * predicate = item->conv_GrmSemanticPredicate ();
         if (predicate != NULL)
         {
            if (item->prev != NULL)
               error ("Semantic predicate not supported here");
            tmp_expr = semantic_predicate_condition (predicate);
         }
      }

      result = and_expr (result, tmp_expr);
      item = item->next;
   }

   return result;
}

/* ---------------------------------------------------------------------- */

Expr * GramParsing::cont_expr ()
{
   Expr * result = NULL;

   // INTO
   Expr * io = new Expr;
   io->put ("cont");
   result = io;
   // END

   return result;
}

Expr * GramParsing::cont_condition (Expr * expr)
{
   Expr * result = expr;

   if (conf->without_try)
   {
      Expr * tmp_expr = cont_expr ();
      result = parenthesis_expr (result);
      result = and_expr (tmp_expr, result);
   }

   return result;
}

Expr * GramParsing::alt_condition_expr (GrmAlternative * alt)
{
   GramSet * s = alt_symbols (alt);
   Expr * result = condition_expr (s);
   delete s;

   Expr * tmp_expr = additional_condition (alt);
   if (tmp_expr != NULL)
   {
      if (expr_has_top_level_or (result))
         result = parenthesis_expr (result);
      result = and_expr (result, tmp_expr);
   }

   return result;
}

Expr * GramParsing::alt_condition (GrmAlternative * alt)
{
   Expr * result = alt_condition_expr (alt);
   result = cont_condition (result);
   return result;
}

/************************** LOCATIONS and NOTES ***************************/

void GramParsing::code_location (int inx, string item_id)
{
   if (inx != 0 && conf->locations && ! conf->ignore_locations)
   {
      // INTO
      string getLocation = conf->util_func_prefix + "getLocation";
      string subitem_id = env->locationName (inx);
      current_code->putLn (item_id + "->" + subitem_id + " = " + getLocation + " ();");
      // END
   }
}

void GramParsing::code_store_first_location (string item_id)
{
   if (conf->store_first_location != "")
   {
      // INTO
      current_code->putLn (conf->store_first_location + " (" + item_id + ");");
      // END
   }
}

void GramParsing::code_note (int inx, string item_id, bool start)
{
   if (inx != 0 &&
       conf->notes &&
       (start || ! conf->only_start_notes) &&
       ! conf->ignore_notes)
   {
      string proc_id, subitem_id;

      if (start)
      {
         proc_id = conf->util_func_prefix + "getStartNote";
         subitem_id = env->startNoteName (inx);
      }
      else
      {
         proc_id = conf->util_func_prefix + "getStopNote";
         subitem_id = env->stopNoteName (inx);
      }

      // INTO
      current_code->putLn (item_id + "->" + subitem_id + " = " + proc_id + " ();");
      // END
   }
}

void GramParsing::code_location_and_start_note (GrmAltItem * item, string item_id)
{
   code_note (item->note_index, item_id, true);
   code_location (item->note_index, item_id);
}

void GramParsing::code_stop_note (GrmAltItem * item, string item_id)
{
   code_note (item->note_index, item_id, false);
}

/********************* STACK of NEWLY CREATED OBJECTS *********************/

void GramParsing::stack_push (string value)
{
    if (conf->with_stack)
    {
       current_code->putLn (conf->internal_prefix + "stack_push (" + value + ");");
       // store newly created object to stack
    }
}

void GramParsing::stack_pop (/* string value */)
{
    if (conf->with_stack)
    {
       current_code->putLn (conf->internal_prefix + "stack_pop (" /* + value  */ + ");");
       // remove object from stack, when object is stored to tree
    }
}

/*********************** TERMINALS and NONTERMINALS ***********************/

string GramParsing::terminal_name (string value)
{
   value = env->strip_quotes (value);
   return env->find_symbol (value) -> name;
}

void GramParsing::put_terminal (string value)
{
   // INTO
   string match = conf->util_func_prefix + "checkSymbol";
   string name = terminal_name (value);
   current_code->putLn (match + " (" + name + ");");
   // END
}

void GramParsing::code_terminal (GrmTerminal * term)
{
   put_terminal (term->value);
}

/* ---------------------------------------------------------------------- */

void GramParsing::put_nonterm (GrmRule * subrule,
                                string value) // !?
{
   // INTO
   string parse = conf->rule_prefix + subrule->name;
   current_code->putLn (value + " = " + parse + " ();");
   // END
}

/* ---------------------------------------------------------------------- */

void GramParsing::code_nonterminal (GrmNonterminal * nonterm)
{
   // if (! env->inside_predicate ())
   string item = current_variable;
   GrmNonterminal_Kind kind = nonterm->kind;

   GrmRule * r = env->find_rule (nonterm->name); // sub-rule
   // GrmRule * r = nonterm->rule_ref; // sub-rule

   // store location and starting comments
   // if (r->mode == primitive_mode)
   //   code_location_and_start_note (nonterm, current_variable);

   if (kind == labeled_field)
   {
      // INTO
      string field = conf->field_prefix + nonterm->field_label;
      string parse = conf->rule_prefix + r->name;
      current_code->putLn (current_variable + "->" + field + " = " + parse + " ();");
      if (r->mode != primitive_mode)
         stack_pop (/* current_variable + "->" + field */); // store to field, pop from stack
      // END
   }
   else if (kind == insert_field || kind == add_field)
   {
      List * list = current_rule->rule_class->findList (nonterm->sequence_name);

      // INTO
      string insert_last = list->insertLast;
      string parse = conf->rule_prefix + r->name;
      current_code->putLn (current_variable + "->" + insert_last + " (" + parse + " ());");
      stack_pop (/* current_variable + "->" + list->last */); // store to field, pop from stack
      // END
   }
   else if (kind == return_field ||
            kind == select_field)
   {
      // INTO
      string parse = conf->rule_prefix + r->name;
      current_code->putLn (current_variable + " = " + parse + " ();");
      // END
      // cecko: execute_on_new v pravidle select - za alternativou, ktera vytvori novy uzel (unarni vyraz)
      if (kind == select_field && r->mode == new_mode && ! conf->ignore_execute_options &&
          conf->execute_on_new.contains (current_rule->name))
         current_code->putLn (conf->execute_on_new.get (current_rule->name) + " (" + current_variable + ");");
   }
   else if (kind == call_field)
   {
      // INTO
      string parse = conf->rule_prefix + r->name;
      current_code->putLn (parse + " (" + current_variable + ");");
      // END
   }
   else if (kind == choose_field ||
            kind == continue_field)
   {
      // DEFINE
      string temp = conf->variable_prefix + "result0";
      string parse = conf->rule_prefix + r->name;
      // END OF DEFINE


      if (current_rule->choose_compatible_type)
      {
         if (kind == choose_field)
         {
            // INTO
            current_code->putLn (current_variable + " = " + parse + " ();");
            // END
         }
         else
         {
            // INTO
            current_code->putLn (current_variable + " = " + parse + " (" + item + ");");
            // END
         }
      }
      else
      {
         if (kind == choose_field)
         {
            // INTO
            string type = r->type_decl ();
            current_code->putLn (type + temp + " = " + parse + " ();");
            // END
         }
         else
         {
            // INTO
            current_code->putLn (item + " = " + parse + " (" + temp + ");");
            // END
         }
      }
   }
   else if (kind == anonymous_field)
   {
       // gram_error ("Anonymous field not allowed here", nonterm);
   }
   else gram_error_nonterminal ("Internal gram_error (1)", nonterm);

   if (r->mode == primitive_mode)
      code_stop_note (nonterm, item);
}

/* ---------------------------------------------------------------------- */

#if 0
void GramParsing::code_try_option (GrmTryOption * option)
{
   StatList * cont_point = NULL;
   INTO current_code
   CODE
      try
      {
         LOCATION (cont_point)
      }
      catch (IOException & e)
      {
         answer = false; // !?
      }
   END
   current_code = cont_point; // set context
}
#endif

/* ---------------------------------------------------------------------- */

void GramParsing::code_new_option (GrmNewOption * option)
{
   // code for <new name:type>
   string new_variable = current_variable + "1"; // !?
   current_code->putLn (option->type_name + " * " + new_variable + " = new " + option->type_name + ";");

   if (current_rule->choose_store != NULL)
   {
      current_code->putLn (new_variable + "->" + current_rule->choose_store->name + " = " + current_variable + ";");
      stack_pop (/* new_variable + "->" + current_rule->choose_store->name */);
   }

   stack_push (new_variable); // store newly created object

   current_code->putLn (current_variable + " = " + new_variable + ";");
   current_variable = new_variable;
}

void GramParsing::code_set_option (GrmSetOption * option)
{
   // code for <set name=value>
   // INTO
   string item = current_variable;
   string name = option->name;
   string value = option->value;
   current_code->putLn (item + "->" + name + " = " + value + ";");
   // END
}

void GramParsing::code_inc_option (GrmIncOption * option)
{
   // code for <inc name>
   // INTO
   string item = current_variable;
   string name = option->name;
   current_code->putLn (item + "->" + name + " ++;");
   // END
}

void GramParsing::code_invoke_option (GrmInvokeOption * option)
{
   // code for <invoke name>
   // INTO
   string item = current_variable;
   string name = option->name;
   current_code->putLn (item + "->" + name + " (this);");
   // END
}

void GramParsing::code_execute_option (GrmExecuteOption * option)
{
   if (! conf->ignore_execute_options)
   {
      // code for <execute name>
      // INTO
      string item = current_variable;
      string name = option->name;
      if (option->no_params)
      {
         current_code->putLn (name + " ();");
      }
      else
      {
         current_code->putLn (name + " (" + item + ");");
      }
      // END
   }
}

/********************************* BLOCK **********************************/

void GramParsing::code_ebnf (GrmEbnf * ebnf)
{
   GrmEbnf_Mark save_mark = current_mark;
   current_mark = ebnf->mark;

   if (env->predicate_count == 0)
      code_block (ebnf->block);

   current_mark = save_mark;
}

void GramParsing::code_item (GrmAltItem * item)
{
   set_point (item);

   if (item->conv_GrmTerminal () != NULL)
   {
      // terminal
      GrmTerminal * term = item->conv_GrmTerminal ();

      bool ignore = conf->ignore_tag_marks &&
                    (env->strip_quotes (term->value) == "<");

      if (! ignore)
         // if (! env->inside_predicate ())
            code_terminal (term);
   }
   else if (item->conv_GrmNonterminal () != NULL)
   {
      // nonterminal
      GrmNonterminal * nonterm = item->conv_GrmNonterminal ();
      code_nonterminal (nonterm);
   }
   else if (item->conv_GrmEbnf () != NULL)
   {
      // ebnf
      GrmEbnf * ebnf = item->conv_GrmEbnf ();
      code_ebnf (ebnf);
   }
   else if (item->conv_GrmSyntacticPredicate () != NULL)
   {
      GrmSyntacticPredicate * spec = item->conv_GrmSyntacticPredicate ();
      env->predicate_count ++;
      code_block (spec->block);
      env->predicate_count --;
   }
   else if (item->conv_GrmSemanticPredicate () != NULL)
   {
      // code_semantic_predicate (item->conv_GrmSemanticPredicate ());
   }
   else if (item->conv_GrmNewOption () != NULL)
   {
      GrmNewOption * option = item->conv_GrmNewOption ();
      code_new_option (option);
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
   else if (item->conv_GrmInvokeOption () != NULL)
   {
      GrmInvokeOption * option = item->conv_GrmInvokeOption ();
      code_invoke_option (option);
   }
   else if (item->conv_GrmExecuteOption () != NULL)
   {
      GrmExecuteOption * option = item->conv_GrmExecuteOption ();
      code_execute_option (option);
   }
   else if (item->conv_GrmRedudantOption () != NULL)
   {
      // code_redudant_option (item->conv_GrmRedudantOption ());
   }
   else if (item->conv_GrmLocationOption () != NULL)
   {
      // code_location_option (item->conv_GrmLocationOption ());
   }
   else if (item->conv_GrmStyleOption () != NULL)
   {
      // code_style_option (item->conv_GrmStyleOption ());
   }
   // !? else gram_error ("Internal gram error (2)",item);
}

void GramParsing::code_alt_item (GrmAltItem * item)
{
   // save
   StatList * save_code = current_code;

   if (conf->without_try && item->prev != NULL) // !?
   {
      StatList * code = NULL;

      // INTO
      Expr * cont = cont_expr ();
      ProgItem * io = current_code;
      io->putLn ("if (" + exprToStr (cont) + ")");
      io->putLn ("{");
         io->indent ();
         io->location (code);
         io->unindent ();
      io->putLn ("}");
      // END

      current_code = code;
   }

   if (item->index_allocated)
      code_location_and_start_note (item, current_variable);

   // code for alternative item
   code_item (item);

   if (item->index_allocated)
      code_stop_note (item, current_variable);

   // restore
   current_code = save_code;

   /*
   if (item->next != NULL)
   {
      INTO current_code
      CODE
          SPACE
      END
   }
   */
}

void GramParsing::code_alt (GrmAlternative * alt)
{
   // bool skip = false;

   GrmAltItem * item = alt->first;
   while (item != NULL)
   {
      code_alt_item (item);
      item = item->next;
   }
}

/* ---------------------------------------------------------------------- */

void GramParsing::code_block (GrmBlock * block)
{
   bool empty = false; // possible empty block

   string save_variable = current_variable;

   // loop condition:
   // (alt1_cond && alt1_predicate) || (alt2_cond && alt2_predicate) || ...
   Expr * loop_cond = NULL;
   if (current_mark == asterisk_mark || current_mark == plus_mark)
   {
      GrmAlternative * alt = block->first;
      while (alt != NULL)
      {
         Expr * tmp_expr = alt_condition_expr (alt);
         if (tmp_expr != NULL)
            loop_cond = or_expr (loop_cond, tmp_expr);
         alt = alt->next;
      }
      loop_cond = cont_condition (loop_cond);
   }

   // loop
   bool add_if = false;
   string if_cond = "";

   bool add_while = false;
   bool add_do_while = false;

   if (current_mark == asterisk_mark && loop_cond != NULL)
      add_while = true;
   else if (current_mark == plus_mark && loop_cond != NULL)
      add_do_while = true;

   if (block->continue_block)
   {
       string rule_name = current_rule->name;
       if (conf->predicate_on_choose.contains (rule_name))
       {
           string method_name = conf->predicate_on_choose.get (rule_name);
           add_if = true;
           if_cond = method_name;
       }
   }

   if (add_if)
   {
      current_code->putLn ("if (" + if_cond + " (" + current_variable + "))");
      current_code->putLn ("{");
      current_code->indent ();
   }

   if (add_while)
   {
      current_code->putLn ("while (" + exprToStr (loop_cond) + ")");
      current_code->putLn ("{");
      current_code->indent ();
   }

   if (add_do_while)
   {
      current_code->putLn ("do");
      current_code->putLn ("{");
      current_code->indent ();
   }

   bool add_else = false;
   GrmAlternative * tail_alt = NULL;

   // alternatives
   GrmAlternative * alt = block->first;
   while (alt != NULL)
   {
      bool add_braces = false;
      // true ... only for comparison with another generated code

      Expr * send_cond = NULL; // condition for alternative
      if (block->first->next != NULL ||
          current_mark == question_mark)
      {
         // if (alt->next != NULL || current_mark != none_mark)
            send_cond = alt_condition (alt);
      }

      if (send_cond == NULL)
      {
         if (tail_alt != NULL)
            gram_warning ("two alternatibes without condition"); // !?
         tail_alt = alt;
      }
      else
      {
         if (send_cond != NULL)
         {
            if (add_else)
               current_code->put ("else ");
            current_code->putLn ("if (" + exprToStr (send_cond) + ")");
            add_braces = true;
            add_else = true;
         }

         if (block->first->next != NULL || current_mark == question_mark)
         {
             add_braces = true;
         }

         if (add_braces)
         {
             current_code->putLn ("{");
             current_code->indent ();
         }

         code_alt (alt); // code for alternative

         if (block->continue_block)
         {
            execute_method (conf->execute_on_choose);
            // cecko: execute_on_new - novy uzel jednou, promenna zakladniho typu (nahrada uzlu)
            if (! conf->ignore_execute_options && conf->execute_on_new.contains (current_rule->name))
               current_code->putLn (conf->execute_on_new.get (current_rule->name) + " (" + save_variable + ");");
         }

         if (add_braces)
         {
            current_code->unindent ();
            current_code->putLn ("}");
         }
      }

      if (alt->empty)
         empty = true;

      alt = alt->next;
   }

   if (tail_alt != NULL)
   {
      if (add_else)
         current_code->putLn ("else");

      current_code->putLn ("{");
      current_code->indent ();

      code_alt (tail_alt); // code for alternative

      execute_method (conf->execute_on_choose);
      if (block->continue_block && ! conf->ignore_execute_options && conf->execute_on_new.contains (current_rule->name))
         current_code->putLn (conf->execute_on_new.get (current_rule->name) + " (" + save_variable + ");");

      current_code->unindent ();
      current_code->putLn ("}");
   }


   // handle unexpected symbol on input
   if (current_mark == plus_mark ||
       current_mark == none_mark )
   {
      if (! empty &&
          block->first != NULL &&
          block->first->next != NULL)
      {
         string stop = conf->util_func_prefix + "stop";
         string msg = quoteStr ("Unexpected token");
         current_code->putLn ("else");
         current_code->putLn ("{");
         current_code->indent ();
         current_code->putLn (stop + " (" + msg + ");");
         current_code->unindent ();
         current_code->putLn ("}");
      }
   }

   // end of loop
   if (add_while)
   {
       current_code->unindent ();
       current_code->putLn ("}");
   }

   if (add_do_while)
   {
      current_code->unindent ();
      current_code->putLn ("} while (" + exprToStr (loop_cond) + ");");
   }

   if (add_if)
   {
       current_code->unindent ();
       current_code->putLn ("}");
   }

   if (block->continue_block)
      current_variable = save_variable;
}

/* ---------------------------------------------------------------------- */

void GramParsing::execute_method (StringDictionary & func_dict, bool no_param)
{
    if (! conf->ignore_execute_options)
    {
       string rule_name = current_rule->name;
       if (func_dict.contains (rule_name))
       {
           string method_name = func_dict.get (rule_name);
           current_code->put (method_name + " (");
           if (! no_param)
              current_code->put (current_variable);
           current_code->putLn (");");
       }
    }
}

/* ---------------------------------------------------------------------- */

void GramParsing::code_normal_block (GrmRule * cont)
{
   if (current_rule->mode == modify_mode)
      current_variable = conf->param_prefix + "result";
   else
      current_variable = conf->variable_prefix + "result";

   if (current_rule->mode == new_mode)
   {
      // INTO
      string type_decl = current_rule->type_decl ();
      string type_name = current_rule->type_name ();
      current_code->putLn (type_decl + current_variable + " = new " + type_name + ";");

      GrmRule * r = current_rule;
      if (r->tag_name != "")
         current_code->putLn (current_variable + "->" + r->tag_name + " = " + r->tag_value + ";");

      code_store_first_location (current_variable);
      // END
   }

   if (current_rule->mode != new_mode && current_rule->mode != modify_mode)
   {
      // INTO
      string type_decl = current_rule->type_decl ();
      current_code->putLn (type_decl + current_variable + " = NULL;");
      // END
   }

   if (current_rule->mode == modify_mode)
   {
      // INTO
      string type_decl = current_rule->type_decl ();
      current_method->addParam (type_decl, current_variable);
      // END

      // INTO
      current_code->putLn ("assert (" + current_variable + " != NULL);");
      // END
   }

   if (cont->store != NULL)
   {
      // DEFINE
      string store_param = conf->param_prefix + "store";
      // END OF DEFINE

      // INTO
      string store_type = current_rule->store_class->name + ptr_mark;
      current_method->addParam (store_type, store_param);
      // END

      // INTO
      string store_field = conf->field_prefix + cont->store->name;
      current_code->putLn (current_variable + "->" + store_field + " = " + store_param + ";");
      stack_pop (/* current_variable + "->" + store_field */);
      // END
   }

   if (current_rule->mode == new_mode)
   {
      stack_push (current_variable);
   }

   current_mark = none_mark;
   // list_dict.clear ();

   /* catch exception and free data */

   StatList * save_code = current_code;

   if (conf->with_free && current_rule->mode != modify_mode)
   {
      bool carefully = (current_rule->mode != new_mode);

      StatList * code = NULL;

      // !! !? 'choose' rule with not-compatible type

      // INTO
      ProgItem * io = current_code;
      io->putLn ("try");
      io->putLn ("{");
         io->indent ();
         io->location (code);
         io->unindent ();
      io->putLn ("}");
      io->putLn ("catch (...)");
      io->putLn ("{");
         io->indent ();
         if (carefully)
         {
            io->putLn ("if (" + current_variable + " != NULL)");
               io->indent ();
               io->putLn ("delete " + current_variable + ";");
               io->unindent ();
         }
         else
         {
            io->putLn ("delete " + current_variable + ";");
         }
         io->putLn ("throw;");
         io->unindent ();
      io->putLn ("}");
      // END

      current_code = code;
   }

   /* rule contents */

   execute_method (conf->execute_on_begin);
   execute_method (conf->execute_on_begin_no_param, true);
   code_block (cont->block);
   execute_method (conf->execute_on_end);

   current_code = save_code;

   if (current_rule->mode != modify_mode)
   {
      // INTO
      current_code->putLn ("return " + current_variable + ";");
      // END
   }
}

/**************************** PRIMITIVE BLOCK *****************************/

void GramParsing::code_primitive_rule (GrmRule * rule)
{
   ProgItem * io = current_code;
   if (rule->primitive_function != "")
   {
      io->putLn ("return " + rule->primitive_function + " ();");
      if (env->conf->lexer_super_class == "")
         env->define_parser_method ("string", rule->primitive_function, "", "",
                                    gram_primitive_group, env->enable_lexer, true);
   }
   else
   {
      string recall = conf->util_func_prefix + "recall_" + current_rule->name;
      io->putLn ("return " + recall + " ();");
      env->define_parser_method ("string", recall, "", "",
                                 gram_primitive_group, env->enable_lexer, false);

   }
}

/********************************** RULE **********************************/

void GramParsing::code_rule (GrmRule * rule)
{
   set_point (rule);
   current_rule = rule;
   current_variable = "";

   string type = current_rule->type_decl (); // type name or pointer
   if (rule->mode == modify_mode)
      type = "void";

   // INTO
   string parse = conf->rule_prefix + rule->name;
   // type parse ()
   Function * f = new Function;
   f->type = type;
   f->name = parse;
   f->a_virtual = conf->virtual_parse;
      f->location (current_code);
   insertMethod (env->parser_class, PublicAccess, f, gram_parse_group);
   current_method = f;
   // END

   if (rule->mode == primitive_mode)
      code_primitive_rule (rule);
   else
      code_normal_block (rule);

   current_variable = "";
   current_code = NULL;
   current_method = NULL;
   current_rule = NULL;
}

/****************************** CODE OUTPUT *******************************/

void addSpace (Class * cls, int group = gram_lexer_group)
{
   SimpleDecl * item = new SimpleDecl;
   item->kind = intf;
   item->access = OnlyComment;
   item->group = group;
   item->putLn (""); // empty line
   cls->add (item);
}

void GramParsing::code_output ()
{
   cond_count = 0;

   if (conf->lexer_class != "" && conf->lexer_super_class == "")
   {
      Var * v = NULL;

      v = new Var;
      v->type = "char";
      v->name = "inpCh"; // ?!
      v->access = PublicAccess;
      v->group = gram_lexer_group;
      env->lexer_class->add (v);

      v = new Var;
      v->type = conf->symbol_type;
      v->name = "tokenSym"; // ?!
      v->access = PublicAccess;
      v->group = gram_lexer_group;
      env->lexer_class->add (v);

      Function * f = new Function;
      f->name = "nextCh"; // !?
      f->access = PublicAccess;
      f->group = gram_lexer_group;
      env->lexer_class->add (f);

      addSpace (env->lexer_class);
   }

   if (conf->lexer_super_class == "" && conf->parser_super_class == "")
   {
      // INTO
      // GROUP gram_lexer_group

      string symbol_type   = conf->symbol_type;
      string location_type = conf->location_type;
      string mark_type     = conf->mark_type;

      string actual = conf->internal_prefix + "actual";
      string symbol = conf->internal_prefix + "isSymbol";
      string test   = conf->internal_prefix + "testSymbols";
      string LA     = conf->internal_prefix + "LA";
      // string match  = conf->internal_prefix + "match";
      string next   = conf->internal_prefix + "nextToken";
      string stop   = conf->internal_prefix + "stop";
      string mark   = conf->internal_prefix + "mark";
      string rewind = conf->internal_prefix + "rewind";

      string check_symbol   = conf->internal_prefix + "checkSymbol";

      string table = conf->param_prefix + "table";
      string pos   = conf->variable_prefix + "pos";
      string bit   = conf->variable_prefix + "bit";

      string save_trace = conf->util_func_prefix + "saveTrace";
      string restore_trace = conf->util_func_prefix + "restoreTrace";

      Var * v = NULL;
      Function * f = NULL;

      // private:
      //    symbol_type actual;
      v = new Var;
      v->type = symbol_type;
      v->name = actual;
      v->access = PrivateAccess;
      v->group = gram_lexer_group;
      env->lexer_class->add (v);

      addSpace (env->lexer_class);

      // inline bool symbol (symbol_type s) // test current symbol
      // { return actual == s; }
      f = new Function;
      f->type = "bool";
      f->name = symbol;
      f->addParam (symbol_type, "s");
      f->a_inline = true;
      f->access = PublicAccess;
      f->group = gram_lexer_group;
         f->put ("return " + actual + " == s;");
      env->lexer_class->add (f);

      // inline bool test (const unsigned char table []) // test current symbol with table
      // {
      //    int pos = actual / 8;
      //    int bit = actual % 8;
      //    return table [pos] & (1 << bit);
      // }
      f = new Function;
      f->type = "bool";
      f->name = test;
      f->addParam ("const unsigned char *", "table");
      f->a_inline = true;
      f->access = PublicAccess;
      f->group = gram_lexer_group;
         f->put ("int pos = " + actual + " / 8;");
         f->put ("int bit = " + actual + " % 8;");
         f->put ("return table [pos] & (1 << bit);");
      env->lexer_class->add (f);

      addSpace (env->lexer_class);

      // symbol_type LA (int inx);
      f = new Function;
      f->type = symbol_type;
      f->name = LA;
      f->addParam ("int", "inx");
      f->access = PublicAccess;
      f->group = gram_lexer_group;
      env->lexer_class->add (f);

      addSpace (env->lexer_class);

      /*
      // void match (symbol_type s); // compare token and read next token
      f = new Function;
      f->Name = match;
      f->addParam (symbol_type, "s");
      f->Access = PublicAccess;
      f->Group = gram_lexer_group;
      env->lexer_class->add (f);
      */

      // void checkSymbol (symbol_type s); // compare token and read next token
      f = new Function;
      f->name = check_symbol;
      f->addParam (symbol_type, "s");
      f->access = PublicAccess;
      f->group = gram_lexer_group;
      env->lexer_class->add (f);

      // void next (); // read next token
      f = new Function;
      f->name = next;
      f->access = PublicAccess;
      f->group = gram_lexer_group;
      env->lexer_class->add (f);

      addSpace (env->lexer_class);

      // void stop (string msg);
      f = new Function;
      f->name = stop;
      f->addParam ("string", "msg");
      f->group = gram_lexer_group;
      f->access = PublicAccess;
      env->lexer_class->add (f);

      // void stop (); // stop on unexpected input
      f = new Function;
      f->name = stop;
      f->access = PublicAccess;
      f->group = gram_lexer_group;
      env->lexer_class->add (f);

      addSpace (env->lexer_class);

      // mark_type mark (); // remember current position
      f = new Function;
      f->type = mark_type;
      f->name = mark;
      f->access = PublicAccess;
      f->group = gram_lexer_group;
      env->lexer_class->add (f);

      // void rewind (mark_type inx); // return to previous position
      f = new Function;
      f->name = rewind;
      f->addParam (mark_type, "inx");
      f->access = PublicAccess;
      f->group = gram_lexer_group;
      env->lexer_class->add (f);

      addSpace (env->lexer_class);

      // void save_trace ();
      f = new Function;
      f->name = save_trace;
      f->access = PublicAccess;
      f->group = gram_lexer_group;
      env->lexer_class->add (f);

      // void restore_trace ();
      f = new Function;
      f->name = restore_trace;
      f->access = PublicAccess;
      f->group = gram_lexer_group;
      env->lexer_class->add (f);

      addSpace (env->lexer_class);
   }

   if (conf->locations && ! conf->ignore_locations)
   {
      // INTO
      string location_type = conf->location_type;
      string getLocation = conf->internal_prefix + "getLocation";
      // location_type getLocation ()
      Function * f = new Function;
      f->type = location_type;
      f->name = getLocation;
      f->no_impl = true;
      insertMethod (env->lexer_class, PublicAccess, f, gram_lexer_group);
      // END
   }

   if (conf->store_first_location != "")
   {
      // INTO
      string location_type = conf->location_type;
      string storeLocation = conf->internal_prefix + "storeLocation";
      // void storeLocation ()
      Function * f = new Function;
      f->name = storeLocation;
      f->addParam (conf->basic_type + " *", "loc");
      f->no_impl = true;
      insertMethod (env->lexer_class, PublicAccess, f, gram_lexer_group);
      // END
   }

   if (conf->notes && ! conf->ignore_notes)
   {
      // DEFINE
      string note_type = conf->note_type;
      // END OF DEFINE


      // INTO
      string getStartNote = conf->internal_prefix + "getStartNote";
      // note_type getStartNote ()
      Function * f = new Function;
      f->type = note_type;
      f->name = getStartNote;
      f->no_impl = true;
      insertMethod (env->lexer_class, PublicAccess, f, gram_lexer_group);
      // END

      if (! conf->only_start_notes)
      {
         // INTO
         string getStopNote = conf->internal_prefix + "getStopNote";
         // note_type getStopNote ()
         Function * f = new Function;
         f->type = note_type;
         f->name = getStopNote;
         f->no_impl = true;
         insertMethod (env->lexer_class, PublicAccess, f, gram_lexer_group);
         // END
      }
   }

   // symbol type

   code_symbol_type ();
   code_symbol_conv ();

   // recognize delimiters and keywords

   code_delimiters ();
   code_keywords ();

   // stack of newly created objects

   if (conf->with_stack)
   {
      Var * v = new Var;
      v->type = "Sequence < " + conf->basic_type + " * >";
      v->name = conf->internal_prefix + "stack";
      v->access = PublicAccess;
      v->group = gram_code_group;
      env->parser_class->add (v);

      Function * f = new Function;
      f->name = conf->internal_prefix + "stack_push";
      f->addParam (conf->basic_type + " *", "data");
      f->a_inline = true;
      insertMethod (env->parser_class, PublicAccess, f, gram_code_group);
      f->put (v->name + ".push (data);");

      f = new Function;
      f->name = conf->internal_prefix + "stack_pop";
      // f->addParam (conf->basic_type + " *", "data");
      f->a_inline = true;
      insertMethod (env->parser_class, PublicAccess, f, gram_code_group);
      // f->put ("assert (" + v->name + ".top () == data);");
      f->put (v->name + ".pop ();");
   }

   // grammar rules

   GrmRule * rule = env->getFirstRule ();
   while (rule != NULL)
   {
      code_rule (rule);
      rule = rule->next;
   }

   reset_point ();
}

/* ---------------------------------------------------------------------- */

/* TItem */

void TItem::link (TItem * item, TItem * bef, TItem * aft)
{
   assert (this != NULL);
   assert (item != NULL);

   assert (item->prev == NULL);
   assert (item->next == NULL);
   assert (item->up == NULL);


   TItem * tmp = this;
   while (tmp != NULL)
   {
      assert (tmp != item);
      tmp = tmp->up;
   }

   item->prev = bef;
   item->next = aft;
   item->up = this;

   if (bef == NULL)
      this->first = item;
   else
      bef->next = item;

   if (aft == NULL)
      this->last = item;
   else
      aft->prev = item;
}

void TItem::insertFirst (TItem * item)
{
   assert (this != NULL);
   link (item, NULL, first);
}

void TItem::insertLast (TItem * item)
{
   assert (this != NULL);
   link (item, last, NULL);
}

void TItem::insertBefore (TItem * item)
{
   assert (this != NULL);
   assert (up != NULL);
   up->link (item, prev, this);
}

void TItem::insertAfter (TItem * item)
{
   assert (this != NULL);
   assert (up != NULL);
   up->link (item, this, next);
}

void TItem::remove ()
{
   assert (this != NULL);
   assert (up != NULL);

   if (prev == NULL)
      up->first = next;
   else
      prev->next = next;

   if (next == NULL)
      up->last = prev;
   else
      next->prev = prev;

   prev = NULL;
   next = NULL;
   up = NULL;
}

void TItem::removeAll ()
{
   TItem * p = first;
   while (p != NULL)
   {
      TItem * t = p;
      p = p->next;
      t->remove ();
      delete t;
   }
   first = NULL;
   last = NULL;
}

TItem::~TItem ()
{
   removeAll ();
   if (up != NULL)
      remove ();
}

TItem::TItem () :
   first (NULL),
   last (NULL),
   prev (NULL),
   next (NULL),
   up (NULL),
   key (),
   used (false),
   complete (false),
   name (),
   value ()
{ }

/* GramParsing */

GramParsing::GramParsing () :
   env (NULL),
   conf (NULL),
   current_rule (NULL),
   current_method (NULL),
   current_code (NULL),
   current_variable (),
   current_mark (GrmEbnf_Mark (0)),
   cond_count (0),
   symbol_set_dict (),
   symbol_set_count (0)
{ }

CLOSE_NAMESPACE
