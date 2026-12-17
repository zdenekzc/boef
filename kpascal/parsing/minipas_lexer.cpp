#include "minipas_lexer.hpp"

OPEN_NAMESPACE


string MiniPasLexer::conv (CmmSymbol value)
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
         return "/";
      if (value  ==  16)
         return ":";
      if (value  ==  17)
         return ":=";
      if (value  ==  18)
         return ";";
      if (value  ==  19)
         return "<";
      if (value  ==  20)
         return "<=";
      if (value  ==  21)
         return "<>";
      if (value  ==  22)
         return "=";
      if (value  ==  23)
         return ">";
      if (value  ==  24)
         return ">=";
      if (value  ==  25)
         return "[";
      if (value  ==  26)
         return "]";
      if (value  ==  27)
         return "and";
      if (value  ==  28)
         return "begin";
      if (value  ==  29)
         return "class";
      if (value  ==  30)
         return "const";
      if (value  ==  31)
         return "div";
      if (value  ==  32)
         return "do";
      if (value  ==  33)
         return "downto";
      if (value  ==  34)
         return "else";
      if (value  ==  35)
         return "end";
      if (value  ==  36)
         return "false";
      if (value  ==  37)
         return "finalization";
      if (value  ==  38)
         return "for";
      if (value  ==  39)
         return "forward";
      if (value  ==  40)
         return "function";
      if (value  ==  41)
         return "if";
      if (value  ==  42)
         return "implementation";
      if (value  ==  43)
         return "in";
      if (value  ==  44)
         return "initialization";
      if (value  ==  45)
         return "interface";
      if (value  ==  46)
         return "library";
      if (value  ==  47)
         return "mod";
      if (value  ==  48)
         return "nil";
      if (value  ==  49)
         return "not";
      if (value  ==  50)
         return "or";
      if (value  ==  51)
         return "out";
      if (value  ==  52)
         return "private";
      if (value  ==  53)
         return "procedure";
      if (value  ==  54)
         return "program";
      if (value  ==  55)
         return "protected";
      if (value  ==  56)
         return "public";
      if (value  ==  57)
         return "published";
      if (value  ==  58)
         return "then";
      if (value  ==  59)
         return "to";
      if (value  ==  60)
         return "true";
      if (value  ==  61)
         return "type";
      if (value  ==  62)
         return "unit";
      if (value  ==  63)
         return "uses";
      if (value  ==  64)
         return "var";
      if (value  ==  65)
         return "while";
      return "<unknown symbol>";
}

int MiniPasLexer::delimiter ()
{
      symbol = separator;
      if (tokenTxt == "<>")
      {
         symbol = UNEQUAL;
      }
      if (tokenTxt == "<=")
      {
         symbol = LESS_OR_EQUAL;
      }
      if (tokenTxt == ">=")
      {
         symbol = GREATER_OR_EQUAL;
      }
      if (tokenTxt == ":=")
      {
         symbol = ASSIGN;
      }
      if (tokenTxt == "(")
      {
         symbol = LPAREN;
      }
      if (tokenTxt == ")")
      {
         symbol = RPAREN;
      }
      if (tokenTxt == "*")
      {
         symbol = STAR;
      }
      if (tokenTxt == "+")
      {
         symbol = PLUS;
      }
      if (tokenTxt == ",")
      {
         symbol = COMMA;
      }
      if (tokenTxt == "-")
      {
         symbol = MINUS;
      }
      if (tokenTxt == ".")
      {
         symbol = DOT;
      }
      if (tokenTxt == "/")
      {
         symbol = SLASH;
      }
      if (tokenTxt == ":")
      {
         symbol = COLON;
         if (inpCh == '=')
         {
            symbol = ASSIGN;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
      }
      if (tokenTxt == ";")
      {
         symbol = SEMICOLON;
      }
      if (tokenTxt == "<")
      {
         symbol = LESS;
         if (inpCh == '=')
         {
            symbol = LESS_OR_EQUAL;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
         if (inpCh == '>')
         {
            symbol = UNEQUAL;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
      }
      if (tokenTxt == "=")
      {
         symbol = EQUAL;
      }
      if (tokenTxt == ">")
      {
         symbol = GREATER;
         if (inpCh == '=')
         {
            symbol = GREATER_OR_EQUAL;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
      }
      if (tokenTxt == "[")
      {
         symbol = LBRACKET;
      }
      if (tokenTxt == "]")
      {
         symbol = RBRACKET;
      }
      if (symbol == separator)
      {
         return NONE;
      }
      return symbol;
}

int MiniPasLexer::keyword (string param)
{
      if (keyword_dict.contains (param))
      {
         return keyword_dict.get (param);
      }
      return NONE;
}

void MiniPasLexer::stop (string msg)
{
      error (msg);
}

void MiniPasLexer::stop_str ()
{
      stop ("Unexpected " + conv (symbol));
}

MiniPasLexer::MiniPasLexer ()
{
      keyword_dict.store ("and", KEYWORD_and);
      keyword_dict.store ("begin", KEYWORD_begin);
      keyword_dict.store ("class", KEYWORD_class);
      keyword_dict.store ("const", KEYWORD_const);
      keyword_dict.store ("div", KEYWORD_div);
      keyword_dict.store ("do", KEYWORD_do);
      keyword_dict.store ("downto", KEYWORD_downto);
      keyword_dict.store ("else", KEYWORD_else);
      keyword_dict.store ("end", KEYWORD_end);
      keyword_dict.store ("false", KEYWORD_false);
      keyword_dict.store ("finalization", KEYWORD_finalization);
      keyword_dict.store ("for", KEYWORD_for);
      keyword_dict.store ("forward", KEYWORD_forward);
      keyword_dict.store ("function", KEYWORD_function);
      keyword_dict.store ("if", KEYWORD_if);
      keyword_dict.store ("implementation", KEYWORD_implementation);
      keyword_dict.store ("in", KEYWORD_in);
      keyword_dict.store ("initialization", KEYWORD_initialization);
      keyword_dict.store ("interface", KEYWORD_interface);
      keyword_dict.store ("library", KEYWORD_library);
      keyword_dict.store ("mod", KEYWORD_mod);
      keyword_dict.store ("nil", KEYWORD_nil);
      keyword_dict.store ("not", KEYWORD_not);
      keyword_dict.store ("or", KEYWORD_or);
      keyword_dict.store ("out", KEYWORD_out);
      keyword_dict.store ("private", KEYWORD_private);
      keyword_dict.store ("procedure", KEYWORD_procedure);
      keyword_dict.store ("program", KEYWORD_program);
      keyword_dict.store ("protected", KEYWORD_protected);
      keyword_dict.store ("public", KEYWORD_public);
      keyword_dict.store ("published", KEYWORD_published);
      keyword_dict.store ("then", KEYWORD_then);
      keyword_dict.store ("to", KEYWORD_to);
      keyword_dict.store ("true", KEYWORD_true);
      keyword_dict.store ("type", KEYWORD_type);
      keyword_dict.store ("unit", KEYWORD_unit);
      keyword_dict.store ("uses", KEYWORD_uses);
      keyword_dict.store ("var", KEYWORD_var);
      keyword_dict.store ("while", KEYWORD_while);
}

CLOSE_NAMESPACE
