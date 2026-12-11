
/* gram_lexer.h */

#ifndef __PROG_GRAM_LEXER_H__
#define __PROG_GRAM_LEXER_H__

#include "envio.h"
#include "gram_data.h"
#include "dictionary.h"

OPEN_NAMESPACE

typedef int GramToken;


class GramLexer : public EnvInput
{
   public:
      static const int NO_SYMBOL = 0;
      static const int IDENT = 1;
      static const int NUMBER = 2;
      static const int REAL_NUMBER = 3;
      static const int CHAR_LITERAL = 4;
      static const int STRING_LITERAL = 5;
      static const int LITERAL_COLON = 20;
      static const int LITERAL_COMMA = 21;
      static const int LITERAL_SEMICOLON = 22;
      static const int LITERAL_LESS = 23;
      static const int LITERAL_GREATER = 24;
      static const int LITERAL_LPAR = 25;
      static const int LITERAL_RPAR = 26;
      static const int LITERAL_LBRACKET = 27;
      static const int LITERAL_RBRACKET = 29;
      static const int LITERAL_LBRACE = 30;
      static const int LITERAL_RBRACE = 31;
      static const int LITERAL_OR = 32;
      static const int LITERAL_QUESTION = 33;
      static const int LITERAL_ASTERISK = 34;
      static const int LITERAL_PLUS = 35;
      static const int LITERAL_AT = 36;
      static const int LITERAL_IMPL = 37;
      static const int LITERAL_INSERT = 38;
      static const int LITERAL_EQUAL = 39;
      static const int KEYWORD_custom = 40;
      static const int KEYWORD_primitive = 41;
      static const int KEYWORD_identifier = 42;
      static const int KEYWORD_new = 43;
      static const int KEYWORD_modify = 44;
      static const int KEYWORD_return = 45;
      static const int KEYWORD_select = 46;
      static const int KEYWORD_choose = 47;
      static const int KEYWORD_additional = 48;
      static const int KEYWORD_add = 49;
      static const int KEYWORD_call = 50;
      static const int KEYWORD_redudant = 51;
      static const int KEYWORD_result = 52;
      static const int KEYWORD_store = 53;
      static const int KEYWORD_silent = 54;
      static const int KEYWORD_set = 55;
      static const int KEYWORD_inc = 56;
      static const int KEYWORD_invoke = 57;
      static const int KEYWORD_execute = 58;
      static const int KEYWORD_location = 59;
      static const int KEYWORD_space = 60;
      static const int KEYWORD_no_space = 61;
      static const int KEYWORD_new_line = 62;
      static const int KEYWORD_empty_line = 63;
      static const int KEYWORD_no_empty_line = 64;
      static const int KEYWORD_indent = 65;
      static const int KEYWORD_unindent = 66;
      static const int KEYWORD_symbol = 67;
      static const int KEYWORD_function = 68;

   private:
      // bool inside_option;
      Dictionary <string, GramToken> keyword_dict;

   protected:
      string simple_value ();

   protected:
      string conv (InputSymbol sym);
      InputSymbol delimiter ();
      // InputSymbol keyword (string s);
      void translate_keyword ();

   public:
      GramLexer ();
};

CLOSE_NAMESPACE

#endif /* __PROG_GRAM_LEXER_H__ */
