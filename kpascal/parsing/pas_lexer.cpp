#include "pas_lexer.hpp"

OPEN_NAMESPACE


string PasLexer::conv (CmmSymbol value)
{
      if (value  ==  0)
         return "<end of source text>";
      if (value  ==  1)
         return "<identifier>";
      if (value  ==  2)
         return "<number>";
      if (value  ==  3)
         return "<real_number>";
      if (value  ==  4)
         return "<character_literal>";
      if (value  ==  5)
         return "<string_literal>";
      if (value  ==  6)
         return "<unknown separator>";
      if (value  ==  7)
         return "<end of line>";
      if (value  ==  8)
         return "(";
      if (value  ==  9)
         return ")";
      if (value  ==  10)
         return "*";
      if (value  ==  11)
         return "+";
      if (value  ==  12)
         return ",";
      if (value  ==  13)
         return "-";
      if (value  ==  14)
         return ".";
      if (value  ==  15)
         return "..";
      if (value  ==  16)
         return "/";
      if (value  ==  17)
         return ":";
      if (value  ==  18)
         return ":=";
      if (value  ==  19)
         return ";";
      if (value  ==  20)
         return "<";
      if (value  ==  21)
         return "<=";
      if (value  ==  22)
         return "<>";
      if (value  ==  23)
         return "=";
      if (value  ==  24)
         return ">";
      if (value  ==  25)
         return ">=";
      if (value  ==  26)
         return "@";
      if (value  ==  27)
         return "[";
      if (value  ==  28)
         return "]";
      if (value  ==  29)
         return "^";
      if (value  ==  30)
         return "abstract";
      if (value  ==  31)
         return "and";
      if (value  ==  32)
         return "array";
      if (value  ==  33)
         return "as";
      if (value  ==  34)
         return "automated";
      if (value  ==  35)
         return "begin";
      if (value  ==  36)
         return "case";
      if (value  ==  37)
         return "cdecl";
      if (value  ==  38)
         return "class";
      if (value  ==  39)
         return "const";
      if (value  ==  40)
         return "constructor";
      if (value  ==  41)
         return "default";
      if (value  ==  42)
         return "destructor";
      if (value  ==  43)
         return "div";
      if (value  ==  44)
         return "do";
      if (value  ==  45)
         return "downto";
      if (value  ==  46)
         return "dynamic";
      if (value  ==  47)
         return "else";
      if (value  ==  48)
         return "end";
      if (value  ==  49)
         return "except";
      if (value  ==  50)
         return "external";
      if (value  ==  51)
         return "file";
      if (value  ==  52)
         return "finalization";
      if (value  ==  53)
         return "finally";
      if (value  ==  54)
         return "for";
      if (value  ==  55)
         return "forward";
      if (value  ==  56)
         return "function";
      if (value  ==  57)
         return "goto";
      if (value  ==  58)
         return "if";
      if (value  ==  59)
         return "implementation";
      if (value  ==  60)
         return "implements";
      if (value  ==  61)
         return "in";
      if (value  ==  62)
         return "inherited";
      if (value  ==  63)
         return "initialization";
      if (value  ==  64)
         return "inline";
      if (value  ==  65)
         return "interface";
      if (value  ==  66)
         return "is";
      if (value  ==  67)
         return "label";
      if (value  ==  68)
         return "library";
      if (value  ==  69)
         return "mod";
      if (value  ==  70)
         return "nil";
      if (value  ==  71)
         return "nodefault";
      if (value  ==  72)
         return "not";
      if (value  ==  73)
         return "object";
      if (value  ==  74)
         return "of";
      if (value  ==  75)
         return "on";
      if (value  ==  76)
         return "or";
      if (value  ==  77)
         return "out";
      if (value  ==  78)
         return "override";
      if (value  ==  79)
         return "packed";
      if (value  ==  80)
         return "pascal";
      if (value  ==  81)
         return "private";
      if (value  ==  82)
         return "procedure";
      if (value  ==  83)
         return "program";
      if (value  ==  84)
         return "property";
      if (value  ==  85)
         return "protected";
      if (value  ==  86)
         return "public";
      if (value  ==  87)
         return "published";
      if (value  ==  88)
         return "raise";
      if (value  ==  89)
         return "read";
      if (value  ==  90)
         return "record";
      if (value  ==  91)
         return "register";
      if (value  ==  92)
         return "repeat";
      if (value  ==  93)
         return "safecall";
      if (value  ==  94)
         return "set";
      if (value  ==  95)
         return "shl";
      if (value  ==  96)
         return "shr";
      if (value  ==  97)
         return "stdcall";
      if (value  ==  98)
         return "stored";
      if (value  ==  99)
         return "string";
      if (value  ==  100)
         return "then";
      if (value  ==  101)
         return "to";
      if (value  ==  102)
         return "try";
      if (value  ==  103)
         return "type";
      if (value  ==  104)
         return "unit";
      if (value  ==  105)
         return "until";
      if (value  ==  106)
         return "uses";
      if (value  ==  107)
         return "var";
      if (value  ==  108)
         return "virtual";
      if (value  ==  109)
         return "while";
      if (value  ==  110)
         return "with";
      if (value  ==  111)
         return "write";
      if (value  ==  112)
         return "xor";
      return "<unknown symbol>";
}

int PasLexer::delimiter ()
{
      symbol = separator;
      if (tokenTxt == "..")
      {
         symbol = LITERAL_8;
      }
      if (tokenTxt == "<>")
      {
         symbol = LITERAL_15;
      }
      if (tokenTxt == "<=")
      {
         symbol = LITERAL_14;
      }
      if (tokenTxt == ">=")
      {
         symbol = LITERAL_18;
      }
      if (tokenTxt == ":=")
      {
         symbol = LITERAL_11;
      }
      if (tokenTxt == "(")
      {
         symbol = LITERAL_1;
      }
      if (tokenTxt == ")")
      {
         symbol = LITERAL_2;
      }
      if (tokenTxt == "*")
      {
         symbol = LITERAL_3;
      }
      if (tokenTxt == "+")
      {
         symbol = LITERAL_4;
      }
      if (tokenTxt == ",")
      {
         symbol = LITERAL_5;
      }
      if (tokenTxt == "-")
      {
         symbol = LITERAL_6;
      }
      if (tokenTxt == ".")
      {
         symbol = LITERAL_7;
         if (inpCh == '.')
         {
            symbol = LITERAL_8;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
      }
      if (tokenTxt == "/")
      {
         symbol = LITERAL_9;
      }
      if (tokenTxt == ":")
      {
         symbol = LITERAL_10;
         if (inpCh == '=')
         {
            symbol = LITERAL_11;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
      }
      if (tokenTxt == ";")
      {
         symbol = LITERAL_12;
      }
      if (tokenTxt == "<")
      {
         symbol = LITERAL_13;
         if (inpCh == '=')
         {
            symbol = LITERAL_14;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
         if (inpCh == '>')
         {
            symbol = LITERAL_15;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
      }
      if (tokenTxt == "=")
      {
         symbol = LITERAL_16;
      }
      if (tokenTxt == ">")
      {
         symbol = LITERAL_17;
         if (inpCh == '=')
         {
            symbol = LITERAL_18;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
      }
      if (tokenTxt == "@")
      {
         symbol = LITERAL_19;
      }
      if (tokenTxt == "[")
      {
         symbol = LITERAL_20;
      }
      if (tokenTxt == "]")
      {
         symbol = LITERAL_21;
      }
      if (tokenTxt == "^")
      {
         symbol = LITERAL_22;
      }
      if (symbol == separator)
      {
         return NONE;
      }
      return symbol;
}

int PasLexer::keyword (string param)
{
      if (keyword_dict.contains (param))
      {
         return keyword_dict.get (param);
      }
      return NONE;
}

void PasLexer::stop (string msg)
{
      error (msg);
}

void PasLexer::stop_str ()
{
      stop ("Unexpected " + conv (symbol));
}

PasLexer::PasLexer ()
{
      keyword_dict.store ("abstract", KEYWORD_abstract);
      keyword_dict.store ("and", KEYWORD_and);
      keyword_dict.store ("array", KEYWORD_array);
      keyword_dict.store ("as", KEYWORD_as);
      keyword_dict.store ("automated", KEYWORD_automated);
      keyword_dict.store ("begin", KEYWORD_begin);
      keyword_dict.store ("case", KEYWORD_case);
      keyword_dict.store ("cdecl", KEYWORD_cdecl);
      keyword_dict.store ("class", KEYWORD_class);
      keyword_dict.store ("const", KEYWORD_const);
      keyword_dict.store ("constructor", KEYWORD_constructor);
      keyword_dict.store ("default", KEYWORD_default);
      keyword_dict.store ("destructor", KEYWORD_destructor);
      keyword_dict.store ("div", KEYWORD_div);
      keyword_dict.store ("do", KEYWORD_do);
      keyword_dict.store ("downto", KEYWORD_downto);
      keyword_dict.store ("dynamic", KEYWORD_dynamic);
      keyword_dict.store ("else", KEYWORD_else);
      keyword_dict.store ("end", KEYWORD_end);
      keyword_dict.store ("except", KEYWORD_except);
      keyword_dict.store ("external", KEYWORD_external);
      keyword_dict.store ("file", KEYWORD_file);
      keyword_dict.store ("finalization", KEYWORD_finalization);
      keyword_dict.store ("finally", KEYWORD_finally);
      keyword_dict.store ("for", KEYWORD_for);
      keyword_dict.store ("forward", KEYWORD_forward);
      keyword_dict.store ("function", KEYWORD_function);
      keyword_dict.store ("goto", KEYWORD_goto);
      keyword_dict.store ("if", KEYWORD_if);
      keyword_dict.store ("implementation", KEYWORD_implementation);
      keyword_dict.store ("implements", KEYWORD_implements);
      keyword_dict.store ("in", KEYWORD_in);
      keyword_dict.store ("inherited", KEYWORD_inherited);
      keyword_dict.store ("initialization", KEYWORD_initialization);
      keyword_dict.store ("inline", KEYWORD_inline);
      keyword_dict.store ("interface", KEYWORD_interface);
      keyword_dict.store ("is", KEYWORD_is);
      keyword_dict.store ("label", KEYWORD_label);
      keyword_dict.store ("library", KEYWORD_library);
      keyword_dict.store ("mod", KEYWORD_mod);
      keyword_dict.store ("nil", KEYWORD_nil);
      keyword_dict.store ("nodefault", KEYWORD_nodefault);
      keyword_dict.store ("not", KEYWORD_not);
      keyword_dict.store ("object", KEYWORD_object);
      keyword_dict.store ("of", KEYWORD_of);
      keyword_dict.store ("on", KEYWORD_on);
      keyword_dict.store ("or", KEYWORD_or);
      keyword_dict.store ("out", KEYWORD_out);
      keyword_dict.store ("override", KEYWORD_override);
      keyword_dict.store ("packed", KEYWORD_packed);
      keyword_dict.store ("pascal", KEYWORD_pascal);
      keyword_dict.store ("private", KEYWORD_private);
      keyword_dict.store ("procedure", KEYWORD_procedure);
      keyword_dict.store ("program", KEYWORD_program);
      keyword_dict.store ("property", KEYWORD_property);
      keyword_dict.store ("protected", KEYWORD_protected);
      keyword_dict.store ("public", KEYWORD_public);
      keyword_dict.store ("published", KEYWORD_published);
      keyword_dict.store ("raise", KEYWORD_raise);
      keyword_dict.store ("read", KEYWORD_read);
      keyword_dict.store ("record", KEYWORD_record);
      keyword_dict.store ("register", KEYWORD_register);
      keyword_dict.store ("repeat", KEYWORD_repeat);
      keyword_dict.store ("safecall", KEYWORD_safecall);
      keyword_dict.store ("set", KEYWORD_set);
      keyword_dict.store ("shl", KEYWORD_shl);
      keyword_dict.store ("shr", KEYWORD_shr);
      keyword_dict.store ("stdcall", KEYWORD_stdcall);
      keyword_dict.store ("stored", KEYWORD_stored);
      keyword_dict.store ("string", KEYWORD_string);
      keyword_dict.store ("then", KEYWORD_then);
      keyword_dict.store ("to", KEYWORD_to);
      keyword_dict.store ("try", KEYWORD_try);
      keyword_dict.store ("type", KEYWORD_type);
      keyword_dict.store ("unit", KEYWORD_unit);
      keyword_dict.store ("until", KEYWORD_until);
      keyword_dict.store ("uses", KEYWORD_uses);
      keyword_dict.store ("var", KEYWORD_var);
      keyword_dict.store ("virtual", KEYWORD_virtual);
      keyword_dict.store ("while", KEYWORD_while);
      keyword_dict.store ("with", KEYWORD_with);
      keyword_dict.store ("write", KEYWORD_write);
      keyword_dict.store ("xor", KEYWORD_xor);
}

CLOSE_NAMESPACE
