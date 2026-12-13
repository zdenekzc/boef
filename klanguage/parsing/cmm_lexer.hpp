#ifndef CMM_LEXER_HPP
#define CMM_LEXER_HPP

#include "envio.h"
#include "cmm_data.hpp"
#include "dictionary.h"

OPEN_NAMESPACE

class CmmLexer : public EnvInput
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
   static const CmmSymbol LOG_NOT = 8;
   static const CmmSymbol UNEQUAL = 9;
   static const CmmSymbol MOD = 10;
   static const CmmSymbol MOD_ASSIGN = 11;
   static const CmmSymbol BIT_AND = 12;
   static const CmmSymbol LOG_AND = 13;
   static const CmmSymbol BIT_AND_ASSIGN = 14;
   static const CmmSymbol LPAREN = 15;
   static const CmmSymbol RPAREN = 16;
   static const CmmSymbol STAR = 17;
   static const CmmSymbol MUL_ASSIGN = 18;
   static const CmmSymbol PLUS = 19;
   static const CmmSymbol INC = 20;
   static const CmmSymbol PLUS_ASSIGN = 21;
   static const CmmSymbol COMMA = 22;
   static const CmmSymbol MINUS = 23;
   static const CmmSymbol DEC = 24;
   static const CmmSymbol MINUS_ASSIGN = 25;
   static const CmmSymbol ARROW = 26;
   static const CmmSymbol ARROW_STAR = 27;
   static const CmmSymbol DOT = 28;
   static const CmmSymbol DOT_STAR = 29;
   static const CmmSymbol DOTS = 30;
   static const CmmSymbol SLASH = 31;
   static const CmmSymbol DIV_ASSIGN = 32;
   static const CmmSymbol COLON = 33;
   static const CmmSymbol SCOPE = 34;
   static const CmmSymbol SCOPE_STAR = 35;
   static const CmmSymbol SEMICOLON = 36;
   static const CmmSymbol LESS = 37;
   static const CmmSymbol SHL = 38;
   static const CmmSymbol SHL_ASSIGN = 39;
   static const CmmSymbol LESS_OR_EQUAL = 40;
   static const CmmSymbol ASSIGN = 41;
   static const CmmSymbol EQUAL = 42;
   static const CmmSymbol GREATER = 43;
   static const CmmSymbol GREATER_OR_EQUAL = 44;
   static const CmmSymbol SHR = 45;
   static const CmmSymbol SHR_ASSIGN = 46;
   static const CmmSymbol QUESTION = 47;
   static const CmmSymbol LBRACKET = 48;
   static const CmmSymbol ATTR_OPEN = 49;
   static const CmmSymbol RBRACKET = 50;
   static const CmmSymbol BIT_XOR = 51;
   static const CmmSymbol BIT_XOR_ASSIGN = 52;
   static const CmmSymbol LBRACE = 53;
   static const CmmSymbol BIT_OR = 54;
   static const CmmSymbol BIT_OR_ASSIGN = 55;
   static const CmmSymbol LOG_OR = 56;
   static const CmmSymbol RBRACE = 57;
   static const CmmSymbol BIT_NOT = 58;
   static const CmmSymbol KEYWORD_bool = 59;
   static const CmmSymbol KEYWORD_break = 60;
   static const CmmSymbol KEYWORD_case = 61;
   static const CmmSymbol KEYWORD_catch = 62;
   static const CmmSymbol KEYWORD_char = 63;
   static const CmmSymbol KEYWORD_class = 64;
   static const CmmSymbol KEYWORD_const = 65;
   static const CmmSymbol KEYWORD_const_cast = 66;
   static const CmmSymbol KEYWORD_constexpr = 67;
   static const CmmSymbol KEYWORD_continue = 68;
   static const CmmSymbol KEYWORD_default = 69;
   static const CmmSymbol KEYWORD_delete = 70;
   static const CmmSymbol KEYWORD_do = 71;
   static const CmmSymbol KEYWORD_double = 72;
   static const CmmSymbol KEYWORD_dynamic_cast = 73;
   static const CmmSymbol KEYWORD_else = 74;
   static const CmmSymbol KEYWORD_enum = 75;
   static const CmmSymbol KEYWORD_explicit = 76;
   static const CmmSymbol KEYWORD_extern = 77;
   static const CmmSymbol KEYWORD_float = 78;
   static const CmmSymbol KEYWORD_for = 79;
   static const CmmSymbol KEYWORD_friend = 80;
   static const CmmSymbol KEYWORD_goto = 81;
   static const CmmSymbol KEYWORD_if = 82;
   static const CmmSymbol KEYWORD_inline = 83;
   static const CmmSymbol KEYWORD_int = 84;
   static const CmmSymbol KEYWORD_long = 85;
   static const CmmSymbol KEYWORD_mutable = 86;
   static const CmmSymbol KEYWORD_namespace = 87;
   static const CmmSymbol KEYWORD_new = 88;
   static const CmmSymbol KEYWORD_noexcept = 89;
   static const CmmSymbol KEYWORD_operator = 90;
   static const CmmSymbol KEYWORD_override = 91;
   static const CmmSymbol KEYWORD_private = 92;
   static const CmmSymbol KEYWORD_protected = 93;
   static const CmmSymbol KEYWORD_public = 94;
   static const CmmSymbol KEYWORD_register = 95;
   static const CmmSymbol KEYWORD_reinterpret_cast = 96;
   static const CmmSymbol KEYWORD_return = 97;
   static const CmmSymbol KEYWORD_short = 98;
   static const CmmSymbol KEYWORD_signed = 99;
   static const CmmSymbol KEYWORD_sizeof = 100;
   static const CmmSymbol KEYWORD_static = 101;
   static const CmmSymbol KEYWORD_static_cast = 102;
   static const CmmSymbol KEYWORD_struct = 103;
   static const CmmSymbol KEYWORD_switch = 104;
   static const CmmSymbol KEYWORD_template = 105;
   static const CmmSymbol KEYWORD_this = 106;
   static const CmmSymbol KEYWORD_throw = 107;
   static const CmmSymbol KEYWORD_try = 108;
   static const CmmSymbol KEYWORD_typedef = 109;
   static const CmmSymbol KEYWORD_typeid = 110;
   static const CmmSymbol KEYWORD_typename = 111;
   static const CmmSymbol KEYWORD_union = 112;
   static const CmmSymbol KEYWORD_unsigned = 113;
   static const CmmSymbol KEYWORD_using = 114;
   static const CmmSymbol KEYWORD_virtual = 115;
   static const CmmSymbol KEYWORD_void = 116;
   static const CmmSymbol KEYWORD_volatile = 117;
   static const CmmSymbol KEYWORD_wchar_t = 118;
   static const CmmSymbol KEYWORD_while = 119;

   Dictionary <string, CmmSymbol> keyword_dict;

      virtual void translate ();
      void storeLocation (CmmBasic * loc);

   string conv (CmmSymbol value);
   int delimiter ();
   int keyword (string param);
   void stop (string msg);
   void stop_str ();
   CmmLexer ();
};

CLOSE_NAMESPACE

#endif //cmm_lexer.hpp
