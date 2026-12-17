#ifndef MINIPAS_LEXER_HPP
#define MINIPAS_LEXER_HPP

#include "minipas_parser_support.h"
#include "minipas_data.hpp"
#include "dictionary.h"

OPEN_NAMESPACE

class MiniPasLexer : public EnvInput
{
public:
   static const CmmSymbol NONE = 0;
   static const CmmSymbol IDENT = 1;
   static const CmmSymbol NUMBER = 2;
   static const CmmSymbol REAL_NUMBER = 3;
   static const CmmSymbol CHAR_LITERAL = 4;
   static const CmmSymbol STRING_LITERAL = 5;
   static const CmmSymbol separator = 6;
   static const CmmSymbol end_of_line = 7;
   static const CmmSymbol LPAREN = 8;
   static const CmmSymbol RPAREN = 9;
   static const CmmSymbol STAR = 10;
   static const CmmSymbol PLUS = 11;
   static const CmmSymbol COMMA = 12;
   static const CmmSymbol MINUS = 13;
   static const CmmSymbol DOT = 14;
   static const CmmSymbol SLASH = 15;
   static const CmmSymbol COLON = 16;
   static const CmmSymbol ASSIGN = 17;
   static const CmmSymbol SEMICOLON = 18;
   static const CmmSymbol LESS = 19;
   static const CmmSymbol LESS_OR_EQUAL = 20;
   static const CmmSymbol UNEQUAL = 21;
   static const CmmSymbol EQUAL = 22;
   static const CmmSymbol GREATER = 23;
   static const CmmSymbol GREATER_OR_EQUAL = 24;
   static const CmmSymbol LBRACKET = 25;
   static const CmmSymbol RBRACKET = 26;
   static const CmmSymbol KEYWORD_and = 27;
   static const CmmSymbol KEYWORD_begin = 28;
   static const CmmSymbol KEYWORD_class = 29;
   static const CmmSymbol KEYWORD_const = 30;
   static const CmmSymbol KEYWORD_div = 31;
   static const CmmSymbol KEYWORD_do = 32;
   static const CmmSymbol KEYWORD_downto = 33;
   static const CmmSymbol KEYWORD_else = 34;
   static const CmmSymbol KEYWORD_end = 35;
   static const CmmSymbol KEYWORD_false = 36;
   static const CmmSymbol KEYWORD_finalization = 37;
   static const CmmSymbol KEYWORD_for = 38;
   static const CmmSymbol KEYWORD_forward = 39;
   static const CmmSymbol KEYWORD_function = 40;
   static const CmmSymbol KEYWORD_if = 41;
   static const CmmSymbol KEYWORD_implementation = 42;
   static const CmmSymbol KEYWORD_in = 43;
   static const CmmSymbol KEYWORD_initialization = 44;
   static const CmmSymbol KEYWORD_interface = 45;
   static const CmmSymbol KEYWORD_library = 46;
   static const CmmSymbol KEYWORD_mod = 47;
   static const CmmSymbol KEYWORD_nil = 48;
   static const CmmSymbol KEYWORD_not = 49;
   static const CmmSymbol KEYWORD_or = 50;
   static const CmmSymbol KEYWORD_out = 51;
   static const CmmSymbol KEYWORD_private = 52;
   static const CmmSymbol KEYWORD_procedure = 53;
   static const CmmSymbol KEYWORD_program = 54;
   static const CmmSymbol KEYWORD_protected = 55;
   static const CmmSymbol KEYWORD_public = 56;
   static const CmmSymbol KEYWORD_published = 57;
   static const CmmSymbol KEYWORD_then = 58;
   static const CmmSymbol KEYWORD_to = 59;
   static const CmmSymbol KEYWORD_true = 60;
   static const CmmSymbol KEYWORD_type = 61;
   static const CmmSymbol KEYWORD_unit = 62;
   static const CmmSymbol KEYWORD_uses = 63;
   static const CmmSymbol KEYWORD_var = 64;
   static const CmmSymbol KEYWORD_while = 65;

   Dictionary <string, CmmSymbol> keyword_dict;

      virtual void translate ();
      void storeLocation (CmmBasic * loc);

   string conv (CmmSymbol value);
   int delimiter ();
   int keyword (string param);
   void stop (string msg);
   void stop_str ();
   MiniPasLexer ();
};

CLOSE_NAMESPACE

#endif //minipas_lexer.hpp
