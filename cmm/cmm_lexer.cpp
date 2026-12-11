#include "cmm_lexer.hpp"

OPEN_NAMESPACE


string CmmLexer::conv (CmmSymbol value)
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
         return "!";
      if (value  ==  9)
         return "!=";
      if (value  ==  10)
         return "%";
      if (value  ==  11)
         return "%=";
      if (value  ==  12)
         return "&";
      if (value  ==  13)
         return "&&";
      if (value  ==  14)
         return "&=";
      if (value  ==  15)
         return "(";
      if (value  ==  16)
         return ")";
      if (value  ==  17)
         return "*";
      if (value  ==  18)
         return "*=";
      if (value  ==  19)
         return "+";
      if (value  ==  20)
         return "++";
      if (value  ==  21)
         return "+=";
      if (value  ==  22)
         return ",";
      if (value  ==  23)
         return "-";
      if (value  ==  24)
         return "--";
      if (value  ==  25)
         return "-=";
      if (value  ==  26)
         return "->";
      if (value  ==  27)
         return "->*";
      if (value  ==  28)
         return ".";
      if (value  ==  29)
         return ".*";
      if (value  ==  30)
         return "...";
      if (value  ==  31)
         return "/";
      if (value  ==  32)
         return "/=";
      if (value  ==  33)
         return ":";
      if (value  ==  34)
         return "::";
      if (value  ==  35)
         return "::*";
      if (value  ==  36)
         return ";";
      if (value  ==  37)
         return "<";
      if (value  ==  38)
         return "<<";
      if (value  ==  39)
         return "<<=";
      if (value  ==  40)
         return "<=";
      if (value  ==  41)
         return "=";
      if (value  ==  42)
         return "==";
      if (value  ==  43)
         return ">";
      if (value  ==  44)
         return ">=";
      if (value  ==  45)
         return ">>";
      if (value  ==  46)
         return ">>=";
      if (value  ==  47)
         return "?";
      if (value  ==  48)
         return "[";
      if (value  ==  49)
         return "[[";
      if (value  ==  50)
         return "]";
      if (value  ==  51)
         return "^";
      if (value  ==  52)
         return "^=";
      if (value  ==  53)
         return "{";
      if (value  ==  54)
         return "|";
      if (value  ==  55)
         return "|=";
      if (value  ==  56)
         return "||";
      if (value  ==  57)
         return "}";
      if (value  ==  58)
         return "~";
      if (value  ==  59)
         return "bool";
      if (value  ==  60)
         return "break";
      if (value  ==  61)
         return "case";
      if (value  ==  62)
         return "catch";
      if (value  ==  63)
         return "char";
      if (value  ==  64)
         return "class";
      if (value  ==  65)
         return "const";
      if (value  ==  66)
         return "const_cast";
      if (value  ==  67)
         return "constexpr";
      if (value  ==  68)
         return "continue";
      if (value  ==  69)
         return "default";
      if (value  ==  70)
         return "delete";
      if (value  ==  71)
         return "do";
      if (value  ==  72)
         return "double";
      if (value  ==  73)
         return "dynamic_cast";
      if (value  ==  74)
         return "else";
      if (value  ==  75)
         return "enum";
      if (value  ==  76)
         return "explicit";
      if (value  ==  77)
         return "extern";
      if (value  ==  78)
         return "float";
      if (value  ==  79)
         return "for";
      if (value  ==  80)
         return "friend";
      if (value  ==  81)
         return "goto";
      if (value  ==  82)
         return "if";
      if (value  ==  83)
         return "inline";
      if (value  ==  84)
         return "int";
      if (value  ==  85)
         return "long";
      if (value  ==  86)
         return "mutable";
      if (value  ==  87)
         return "namespace";
      if (value  ==  88)
         return "new";
      if (value  ==  89)
         return "noexcept";
      if (value  ==  90)
         return "operator";
      if (value  ==  91)
         return "override";
      if (value  ==  92)
         return "private";
      if (value  ==  93)
         return "protected";
      if (value  ==  94)
         return "public";
      if (value  ==  95)
         return "register";
      if (value  ==  96)
         return "reinterpret_cast";
      if (value  ==  97)
         return "return";
      if (value  ==  98)
         return "short";
      if (value  ==  99)
         return "signed";
      if (value  ==  100)
         return "sizeof";
      if (value  ==  101)
         return "static";
      if (value  ==  102)
         return "static_cast";
      if (value  ==  103)
         return "struct";
      if (value  ==  104)
         return "switch";
      if (value  ==  105)
         return "template";
      if (value  ==  106)
         return "this";
      if (value  ==  107)
         return "throw";
      if (value  ==  108)
         return "try";
      if (value  ==  109)
         return "typedef";
      if (value  ==  110)
         return "typeid";
      if (value  ==  111)
         return "typename";
      if (value  ==  112)
         return "union";
      if (value  ==  113)
         return "unsigned";
      if (value  ==  114)
         return "using";
      if (value  ==  115)
         return "virtual";
      if (value  ==  116)
         return "void";
      if (value  ==  117)
         return "volatile";
      if (value  ==  118)
         return "wchar_t";
      if (value  ==  119)
         return "while";
      return "<unknown symbol>";
}

int CmmLexer::delimiter ()
{
      symbol = separator;
      if (tokenTxt == "::")
      {
         symbol = SCOPE;
      }
      if (tokenTxt == "->")
      {
         symbol = ARROW;
      }
      if (tokenTxt == "++")
      {
         symbol = INC;
      }
      if (tokenTxt == "--")
      {
         symbol = DEC;
      }
      if (tokenTxt == "...")
      {
         symbol = DOTS;
      }
      if (tokenTxt == ".*")
      {
         symbol = DOT_STAR;
      }
      if (tokenTxt == "->*")
      {
         symbol = ARROW_STAR;
      }
      if (tokenTxt == "<<")
      {
         symbol = SHL;
      }
      if (tokenTxt == ">>")
      {
         symbol = SHR;
      }
      if (tokenTxt == "<=")
      {
         symbol = LESS_OR_EQUAL;
      }
      if (tokenTxt == ">=")
      {
         symbol = GREATER_OR_EQUAL;
      }
      if (tokenTxt == "==")
      {
         symbol = EQUAL;
      }
      if (tokenTxt == "!=")
      {
         symbol = UNEQUAL;
      }
      if (tokenTxt == "&&")
      {
         symbol = LOG_AND;
      }
      if (tokenTxt == "||")
      {
         symbol = LOG_OR;
      }
      if (tokenTxt == "+=")
      {
         symbol = PLUS_ASSIGN;
      }
      if (tokenTxt == "-=")
      {
         symbol = MINUS_ASSIGN;
      }
      if (tokenTxt == "*=")
      {
         symbol = MUL_ASSIGN;
      }
      if (tokenTxt == "/=")
      {
         symbol = DIV_ASSIGN;
      }
      if (tokenTxt == "%=")
      {
         symbol = MOD_ASSIGN;
      }
      if (tokenTxt == "<<=")
      {
         symbol = SHL_ASSIGN;
      }
      if (tokenTxt == ">>=")
      {
         symbol = SHR_ASSIGN;
      }
      if (tokenTxt == "&=")
      {
         symbol = BIT_AND_ASSIGN;
      }
      if (tokenTxt == "^=")
      {
         symbol = BIT_XOR_ASSIGN;
      }
      if (tokenTxt == "|=")
      {
         symbol = BIT_OR_ASSIGN;
      }
      if (tokenTxt == "::*")
      {
         symbol = SCOPE_STAR;
      }
      if (tokenTxt == "[[")
      {
         symbol = ATTR_OPEN;
      }
      if (tokenTxt == "!")
      {
         symbol = LOG_NOT;
         if (inpCh == '=')
         {
            symbol = UNEQUAL;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
      }
      if (tokenTxt == "%")
      {
         symbol = MOD;
         if (inpCh == '=')
         {
            symbol = MOD_ASSIGN;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
      }
      if (tokenTxt == "&")
      {
         symbol = BIT_AND;
         if (inpCh == '&')
         {
            symbol = LOG_AND;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
         if (inpCh == '=')
         {
            symbol = BIT_AND_ASSIGN;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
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
         if (inpCh == '=')
         {
            symbol = MUL_ASSIGN;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
      }
      if (tokenTxt == "+")
      {
         symbol = PLUS;
         if (inpCh == '+')
         {
            symbol = INC;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
         if (inpCh == '=')
         {
            symbol = PLUS_ASSIGN;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
      }
      if (tokenTxt == ",")
      {
         symbol = COMMA;
      }
      if (tokenTxt == "-")
      {
         symbol = MINUS;
         if (inpCh == '-')
         {
            symbol = DEC;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
         if (inpCh == '=')
         {
            symbol = MINUS_ASSIGN;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
         if (inpCh == '>')
         {
            symbol = ARROW;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
            if (inpCh == '*')
            {
               symbol = ARROW_STAR;
               tokenTxt = tokenTxt + inpCh;
               nextCh ();
            }
         }
      }
      if (tokenTxt == ".")
      {
         symbol = DOT;
         if (inpCh == '*')
         {
            symbol = DOT_STAR;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
         if (inpCh == '.')
         {
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
            if (inpCh == '.')
            {
               symbol = DOTS;
               tokenTxt = tokenTxt + inpCh;
               nextCh ();
            }
         }
      }
      if (tokenTxt == "/")
      {
         symbol = SLASH;
         if (inpCh == '=')
         {
            symbol = DIV_ASSIGN;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
      }
      if (tokenTxt == ":")
      {
         symbol = COLON;
         if (inpCh == ':')
         {
            symbol = SCOPE;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
            if (inpCh == '*')
            {
               symbol = SCOPE_STAR;
               tokenTxt = tokenTxt + inpCh;
               nextCh ();
            }
         }
      }
      if (tokenTxt == ";")
      {
         symbol = SEMICOLON;
      }
      if (tokenTxt == "<")
      {
         symbol = LESS;
         if (inpCh == '<')
         {
            symbol = SHL;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
            if (inpCh == '=')
            {
               symbol = SHL_ASSIGN;
               tokenTxt = tokenTxt + inpCh;
               nextCh ();
            }
         }
         if (inpCh == '=')
         {
            symbol = LESS_OR_EQUAL;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
      }
      if (tokenTxt == "=")
      {
         symbol = ASSIGN;
         if (inpCh == '=')
         {
            symbol = EQUAL;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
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
         if (inpCh == '>')
         {
            symbol = SHR;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
            if (inpCh == '=')
            {
               symbol = SHR_ASSIGN;
               tokenTxt = tokenTxt + inpCh;
               nextCh ();
            }
         }
      }
      if (tokenTxt == "?")
      {
         symbol = QUESTION;
      }
      if (tokenTxt == "[")
      {
         symbol = LBRACKET;
         if (inpCh == '[')
         {
            symbol = ATTR_OPEN;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
      }
      if (tokenTxt == "]")
      {
         symbol = RBRACKET;
      }
      if (tokenTxt == "^")
      {
         symbol = BIT_XOR;
         if (inpCh == '=')
         {
            symbol = BIT_XOR_ASSIGN;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
      }
      if (tokenTxt == "{")
      {
         symbol = LBRACE;
      }
      if (tokenTxt == "|")
      {
         symbol = BIT_OR;
         if (inpCh == '=')
         {
            symbol = BIT_OR_ASSIGN;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
         if (inpCh == '|')
         {
            symbol = LOG_OR;
            tokenTxt = tokenTxt + inpCh;
            nextCh ();
         }
      }
      if (tokenTxt == "}")
      {
         symbol = RBRACE;
      }
      if (tokenTxt == "~")
      {
         symbol = BIT_NOT;
      }
      if (symbol == separator)
      {
         return NONE;
      }
      return symbol;
}

int CmmLexer::keyword (string param)
{
      if (keyword_dict.contains (param))
      {
         return keyword_dict.get (param);
      }
      return NONE;
}

void CmmLexer::stop (string msg)
{
      error (msg);
}

void CmmLexer::stop_str ()
{
      stop ("Unexpected " + conv (symbol));
}

CmmLexer::CmmLexer ()
{
      keyword_dict.store ("bool", KEYWORD_bool);
      keyword_dict.store ("break", KEYWORD_break);
      keyword_dict.store ("case", KEYWORD_case);
      keyword_dict.store ("catch", KEYWORD_catch);
      keyword_dict.store ("char", KEYWORD_char);
      keyword_dict.store ("class", KEYWORD_class);
      keyword_dict.store ("const", KEYWORD_const);
      keyword_dict.store ("const_cast", KEYWORD_const_cast);
      keyword_dict.store ("constexpr", KEYWORD_constexpr);
      keyword_dict.store ("continue", KEYWORD_continue);
      keyword_dict.store ("default", KEYWORD_default);
      keyword_dict.store ("delete", KEYWORD_delete);
      keyword_dict.store ("do", KEYWORD_do);
      keyword_dict.store ("double", KEYWORD_double);
      keyword_dict.store ("dynamic_cast", KEYWORD_dynamic_cast);
      keyword_dict.store ("else", KEYWORD_else);
      keyword_dict.store ("enum", KEYWORD_enum);
      keyword_dict.store ("explicit", KEYWORD_explicit);
      keyword_dict.store ("extern", KEYWORD_extern);
      keyword_dict.store ("float", KEYWORD_float);
      keyword_dict.store ("for", KEYWORD_for);
      keyword_dict.store ("friend", KEYWORD_friend);
      keyword_dict.store ("goto", KEYWORD_goto);
      keyword_dict.store ("if", KEYWORD_if);
      keyword_dict.store ("inline", KEYWORD_inline);
      keyword_dict.store ("int", KEYWORD_int);
      keyword_dict.store ("long", KEYWORD_long);
      keyword_dict.store ("mutable", KEYWORD_mutable);
      keyword_dict.store ("namespace", KEYWORD_namespace);
      keyword_dict.store ("new", KEYWORD_new);
      keyword_dict.store ("noexcept", KEYWORD_noexcept);
      keyword_dict.store ("operator", KEYWORD_operator);
      keyword_dict.store ("override", KEYWORD_override);
      keyword_dict.store ("private", KEYWORD_private);
      keyword_dict.store ("protected", KEYWORD_protected);
      keyword_dict.store ("public", KEYWORD_public);
      keyword_dict.store ("register", KEYWORD_register);
      keyword_dict.store ("reinterpret_cast", KEYWORD_reinterpret_cast);
      keyword_dict.store ("return", KEYWORD_return);
      keyword_dict.store ("short", KEYWORD_short);
      keyword_dict.store ("signed", KEYWORD_signed);
      keyword_dict.store ("sizeof", KEYWORD_sizeof);
      keyword_dict.store ("static", KEYWORD_static);
      keyword_dict.store ("static_cast", KEYWORD_static_cast);
      keyword_dict.store ("struct", KEYWORD_struct);
      keyword_dict.store ("switch", KEYWORD_switch);
      keyword_dict.store ("template", KEYWORD_template);
      keyword_dict.store ("this", KEYWORD_this);
      keyword_dict.store ("throw", KEYWORD_throw);
      keyword_dict.store ("try", KEYWORD_try);
      keyword_dict.store ("typedef", KEYWORD_typedef);
      keyword_dict.store ("typeid", KEYWORD_typeid);
      keyword_dict.store ("typename", KEYWORD_typename);
      keyword_dict.store ("union", KEYWORD_union);
      keyword_dict.store ("unsigned", KEYWORD_unsigned);
      keyword_dict.store ("using", KEYWORD_using);
      keyword_dict.store ("virtual", KEYWORD_virtual);
      keyword_dict.store ("void", KEYWORD_void);
      keyword_dict.store ("volatile", KEYWORD_volatile);
      keyword_dict.store ("wchar_t", KEYWORD_wchar_t);
      keyword_dict.store ("while", KEYWORD_while);
}

CLOSE_NAMESPACE
