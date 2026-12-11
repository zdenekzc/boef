
/* gram_lexer.cc */

#include "gram_lexer.h"

#include "grammar.h"
// #include "conv.h"

OPEN_NAMESPACE

/********************************** LEXER  *********************************/

string GramLexer::simple_value ()
{
   return readIdent ();
}

/* ---------------------------------------------------------------------- */

#if 0
void GramLexer::translate ()
{
   // debug ("translate: " + tokenKindToStr (TokenKind) + " " + quoteStr (tokenTxt) + " " + quoteChr (tokenSym) + " " + NumToHex (&tokenSym) + " " + NumToHex (&anyWhiteSpace) + " " + NumToHex (this));
   symbol = NO_SYMBOL; // !?

   switch (tokenKind)
   {
      case identToken:
         symbol = IDENT;
         break;

      case charToken:
         symbol = CHAR_LITERAL;
         break;

      case stringToken:
         symbol = STRING_LITERAL;
         break;

      case separatorToken:
         {
            symbol = delimiter ();
            if (symbol == NO_SYMBOL)
                error ("Unknown separator");
            tokenSym = GramToken (0); // !? NONE
          }
         break;

      default: ;
   }

   // info ("read " + conv (symbol) + " " + tokenTxt);
}
#endif

/* ---------------------------------------------------------------------- */

struct ConvType
{
    int    sym;
    string txt;
};

static const ConvType table [] =
{
    { GramLexer::NO_SYMBOL,                 "end of source" },
    { GramLexer::IDENT,                     "identifier" },
    { GramLexer::NUMBER,                    "number" },
    { GramLexer::REAL_NUMBER,               "real identifier" },
    { GramLexer::CHAR_LITERAL,              "character value" },
    { GramLexer::STRING_LITERAL,            "string value" },
    { GramLexer::LITERAL_COLON,             ":" },
    { GramLexer::LITERAL_COMMA,             "," },
    { GramLexer::LITERAL_SEMICOLON,         ";" },
    { GramLexer::LITERAL_LESS,              "<" },
    { GramLexer::LITERAL_GREATER,           ">" },
    { GramLexer::LITERAL_LPAR,              "(" },
    { GramLexer::LITERAL_RPAR,              ")" },
    { GramLexer::LITERAL_LBRACKET,          "]" },
    { GramLexer::LITERAL_RBRACKET,          "]" },
    { GramLexer::LITERAL_LBRACE,            "{" },
    { GramLexer::LITERAL_RBRACE,            "}" },
    { GramLexer::LITERAL_OR,                "|" },
    { GramLexer::LITERAL_QUESTION,          "?" },
    { GramLexer::LITERAL_ASTERISK,          "*" },
    { GramLexer::LITERAL_PLUS,              "+" },
    { GramLexer::LITERAL_AT,                "@" },
    { GramLexer::LITERAL_IMPL,              "=>" },
    { GramLexer::LITERAL_INSERT,            "<-" },
    { GramLexer::LITERAL_EQUAL,             "=" },
    { GramLexer::KEYWORD_custom,            "custom" },
    { GramLexer::KEYWORD_primitive,         "primitive" },
    { GramLexer::KEYWORD_identifier,        "identifier" },
    { GramLexer::KEYWORD_new,               "new" },
    { GramLexer::KEYWORD_modify,            "modify" },
    { GramLexer::KEYWORD_return,            "return" },
    { GramLexer::KEYWORD_select,            "select" },
    { GramLexer::KEYWORD_choose,            "choose" },
    { GramLexer::KEYWORD_additional,        "additional" },
    { GramLexer::KEYWORD_add,               "add" },
    { GramLexer::KEYWORD_call,              "call" },
    { GramLexer::KEYWORD_redudant,          "redudant" },
    { GramLexer::KEYWORD_result,            "result" },
    { GramLexer::KEYWORD_store,             "store" },
    { GramLexer::KEYWORD_silent,            "silent" },
    { GramLexer::KEYWORD_set,               "set" },
    { GramLexer::KEYWORD_inc,               "inc" },
    { GramLexer::KEYWORD_invoke,            "invoke" },
    { GramLexer::KEYWORD_execute,           "execute" },
    { GramLexer::KEYWORD_location,          "location" },
    { GramLexer::KEYWORD_space,             "space" },
    { GramLexer::KEYWORD_no_space,          "no_space" },
    { GramLexer::KEYWORD_new_line,          "new_line" },
    { GramLexer::KEYWORD_empty_line,        "empty_line" },
    { GramLexer::KEYWORD_no_empty_line,     "no_empty_line" },
    { GramLexer::KEYWORD_indent,            "indent" },
    { GramLexer::KEYWORD_unindent,          "unindent" },
    { GramLexer::KEYWORD_symbol,            "symbol" },
    { GramLexer::KEYWORD_function,          "function" },
};

string GramLexer::conv (int p_param)
{
   string result = "???";
   int cnt = sizeof (table) / sizeof (table [0]);
   for (int i = 0 ; i < cnt; i++)
       if (table[i].sym == p_param)
          result = table[i].txt;
   return result;
}

/* ---------------------------------------------------------------------- */

InputSymbol GramLexer::delimiter ()
{
   switch (tokenSym)
   {
      case ':' :
         return LITERAL_COLON;
      case ',' :
         return LITERAL_COMMA;
      case ';' :
         return LITERAL_SEMICOLON;
      case '(' :
         return LITERAL_LPAR;
      case ')' :
         return LITERAL_RPAR;
      case '[' :
         return LITERAL_LBRACKET;
      case ']' :
         return LITERAL_RBRACKET;
      case '{' :
         return LITERAL_LBRACE;
      case '}' :
         return LITERAL_RBRACE;
      case '|' :
         return LITERAL_OR;
      case '?' :
         return LITERAL_QUESTION;
      case '*' :
         return LITERAL_ASTERISK;
      case '+' :
         return LITERAL_PLUS;
      case '@' :
         return LITERAL_AT;
      case '<' :
         switch (inpCh)
         {
            case '-' :
               nextCh ();
               return LITERAL_INSERT;
            default :
               return LITERAL_LESS;
         }
      case '>' :
         return LITERAL_GREATER;
      case '=' :
         switch (inpCh)
         {
            case '>' :
               nextCh ();
               return LITERAL_IMPL;
            default :
               return LITERAL_EQUAL;
         }
      default :
         stopUnexpected ();
   }
   assert (false);
}

/* ---------------------------------------------------------------------- */

/*
InputSymbol GramLexer::keyword (string p_param)
{
   InputSymbol result = NO_SYMBOL;
   if (keyword_dict.contains (p_param))
      result = keyword_dict.get (p_param);
   return result;
}
*/

void GramLexer::translate_keyword ()
{
   if (tokenKind == nameToken)
   {
      if (keyword_dict.contains (tokenTxt))
      {
         symbol = keyword_dict.get (tokenTxt);
         // gram_info ("translate_keyword " + symbol + " = " + NumToStr (symbol));
      }
   }
}

/* ---------------------------------------------------------------------- */

GramLexer::GramLexer ()
   // inside_option (false)
{
   GramToken first_keyword = KEYWORD_custom;
   int cnt = sizeof (table) / sizeof (table [0]);
   for (int i = 0 ; i < cnt; i++)
   {
       if (i < cnt-1)
          assert (table[i].sym < table[i+1].sym);
       if (table[i].sym >= first_keyword)
       {
          keyword_dict.store (table[i].txt, table[i].sym);
          // gram_info ("keyword " + table[i].txt + " = " + NumToStr (table[i].sym));
       }
   }
}

/* ---------------------------------------------------------------------- */

CLOSE_NAMESPACE
