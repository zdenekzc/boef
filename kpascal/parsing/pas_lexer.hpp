#ifndef PAS_LEXER_HPP
#define PAS_LEXER_HPP

#include "pas_parser_support.h"
#include "pas_data.hpp"
#include "dictionary.h"

OPEN_NAMESPACE

class PasLexer : public EnvInput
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
   static const CmmSymbol LITERAL_1 = 8;
   static const CmmSymbol LITERAL_2 = 9;
   static const CmmSymbol LITERAL_3 = 10;
   static const CmmSymbol LITERAL_4 = 11;
   static const CmmSymbol LITERAL_5 = 12;
   static const CmmSymbol LITERAL_6 = 13;
   static const CmmSymbol LITERAL_7 = 14;
   static const CmmSymbol LITERAL_8 = 15;
   static const CmmSymbol LITERAL_9 = 16;
   static const CmmSymbol LITERAL_10 = 17;
   static const CmmSymbol LITERAL_11 = 18;
   static const CmmSymbol LITERAL_12 = 19;
   static const CmmSymbol LITERAL_13 = 20;
   static const CmmSymbol LITERAL_14 = 21;
   static const CmmSymbol LITERAL_15 = 22;
   static const CmmSymbol LITERAL_16 = 23;
   static const CmmSymbol LITERAL_17 = 24;
   static const CmmSymbol LITERAL_18 = 25;
   static const CmmSymbol LITERAL_19 = 26;
   static const CmmSymbol LITERAL_20 = 27;
   static const CmmSymbol LITERAL_21 = 28;
   static const CmmSymbol LITERAL_22 = 29;
   static const CmmSymbol KEYWORD_abstract = 30;
   static const CmmSymbol KEYWORD_and = 31;
   static const CmmSymbol KEYWORD_array = 32;
   static const CmmSymbol KEYWORD_as = 33;
   static const CmmSymbol KEYWORD_automated = 34;
   static const CmmSymbol KEYWORD_begin = 35;
   static const CmmSymbol KEYWORD_case = 36;
   static const CmmSymbol KEYWORD_cdecl = 37;
   static const CmmSymbol KEYWORD_class = 38;
   static const CmmSymbol KEYWORD_const = 39;
   static const CmmSymbol KEYWORD_constructor = 40;
   static const CmmSymbol KEYWORD_default = 41;
   static const CmmSymbol KEYWORD_destructor = 42;
   static const CmmSymbol KEYWORD_div = 43;
   static const CmmSymbol KEYWORD_do = 44;
   static const CmmSymbol KEYWORD_downto = 45;
   static const CmmSymbol KEYWORD_dynamic = 46;
   static const CmmSymbol KEYWORD_else = 47;
   static const CmmSymbol KEYWORD_end = 48;
   static const CmmSymbol KEYWORD_except = 49;
   static const CmmSymbol KEYWORD_external = 50;
   static const CmmSymbol KEYWORD_file = 51;
   static const CmmSymbol KEYWORD_finalization = 52;
   static const CmmSymbol KEYWORD_finally = 53;
   static const CmmSymbol KEYWORD_for = 54;
   static const CmmSymbol KEYWORD_forward = 55;
   static const CmmSymbol KEYWORD_function = 56;
   static const CmmSymbol KEYWORD_goto = 57;
   static const CmmSymbol KEYWORD_if = 58;
   static const CmmSymbol KEYWORD_implementation = 59;
   static const CmmSymbol KEYWORD_implements = 60;
   static const CmmSymbol KEYWORD_in = 61;
   static const CmmSymbol KEYWORD_inherited = 62;
   static const CmmSymbol KEYWORD_initialization = 63;
   static const CmmSymbol KEYWORD_inline = 64;
   static const CmmSymbol KEYWORD_interface = 65;
   static const CmmSymbol KEYWORD_is = 66;
   static const CmmSymbol KEYWORD_label = 67;
   static const CmmSymbol KEYWORD_library = 68;
   static const CmmSymbol KEYWORD_mod = 69;
   static const CmmSymbol KEYWORD_nil = 70;
   static const CmmSymbol KEYWORD_nodefault = 71;
   static const CmmSymbol KEYWORD_not = 72;
   static const CmmSymbol KEYWORD_object = 73;
   static const CmmSymbol KEYWORD_of = 74;
   static const CmmSymbol KEYWORD_on = 75;
   static const CmmSymbol KEYWORD_or = 76;
   static const CmmSymbol KEYWORD_out = 77;
   static const CmmSymbol KEYWORD_override = 78;
   static const CmmSymbol KEYWORD_packed = 79;
   static const CmmSymbol KEYWORD_pascal = 80;
   static const CmmSymbol KEYWORD_private = 81;
   static const CmmSymbol KEYWORD_procedure = 82;
   static const CmmSymbol KEYWORD_program = 83;
   static const CmmSymbol KEYWORD_property = 84;
   static const CmmSymbol KEYWORD_protected = 85;
   static const CmmSymbol KEYWORD_public = 86;
   static const CmmSymbol KEYWORD_published = 87;
   static const CmmSymbol KEYWORD_raise = 88;
   static const CmmSymbol KEYWORD_read = 89;
   static const CmmSymbol KEYWORD_record = 90;
   static const CmmSymbol KEYWORD_register = 91;
   static const CmmSymbol KEYWORD_repeat = 92;
   static const CmmSymbol KEYWORD_safecall = 93;
   static const CmmSymbol KEYWORD_set = 94;
   static const CmmSymbol KEYWORD_shl = 95;
   static const CmmSymbol KEYWORD_shr = 96;
   static const CmmSymbol KEYWORD_stdcall = 97;
   static const CmmSymbol KEYWORD_stored = 98;
   static const CmmSymbol KEYWORD_string = 99;
   static const CmmSymbol KEYWORD_then = 100;
   static const CmmSymbol KEYWORD_to = 101;
   static const CmmSymbol KEYWORD_try = 102;
   static const CmmSymbol KEYWORD_type = 103;
   static const CmmSymbol KEYWORD_unit = 104;
   static const CmmSymbol KEYWORD_until = 105;
   static const CmmSymbol KEYWORD_uses = 106;
   static const CmmSymbol KEYWORD_var = 107;
   static const CmmSymbol KEYWORD_virtual = 108;
   static const CmmSymbol KEYWORD_while = 109;
   static const CmmSymbol KEYWORD_with = 110;
   static const CmmSymbol KEYWORD_write = 111;
   static const CmmSymbol KEYWORD_xor = 112;

   Dictionary <string, CmmSymbol> keyword_dict;

      virtual void translate ();
      void storeLocation (CmmBasic * loc);

   string conv (CmmSymbol value);
   int delimiter ();
   int keyword (string param);
   void stop (string msg);
   void stop_str ();
   PasLexer ();
};

CLOSE_NAMESPACE

#endif //pas_lexer.hpp
