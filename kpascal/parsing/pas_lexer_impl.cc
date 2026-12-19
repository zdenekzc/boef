/* pas_lexer_impl.cc - the methods of the lexer of pas.g that the generator leaves to us:
   the position of a node and the translation of a token of EnvInput to a symbol of the
   grammar. Keywords are case-insensitive (BEGIN, Begin), identifiers keep their text. */

#include "pas_parser.hpp"
#include "str.h"

OPEN_NAMESPACE

void PasLexer::storeLocation (CmmBasic * loc)
{
   loc->src_file = getTokenFileInx ();
   loc->src_line = getTokenLine ();
   loc->src_col = getTokenCol ();
}

void PasLexer::translate ()
{
   switch (tokenKind)
   {
      case nameToken:
         symbol = keyword (lowerCase (tokenTxt));
         if (symbol == NONE) symbol = IDENT;
         break;
      case numberToken:
         symbol = NUMBER;
         break;
      case realToken:
         symbol = REAL_NUMBER;
         break;
      case charToken:
         symbol = CHAR_LITERAL;
         break;
      case stringToken:
         symbol = STRING_LITERAL;
         break;
      case separatorToken:
         symbol = delimiter ();
         if (symbol == NONE) error ("Unknown separator");
         tokenSym = 0;
         break;
      case eofToken:
         symbol = NONE;
         break;
      default:
         error ("Unknown token");
   }

   if (opt.showTokens)
      info ("read symbol=" + conv (symbol) + " : tokenKind=" +
            tokenKindToStr (tokenKind) + " : tokenTxt=" + tokenTxt);
}

CLOSE_NAMESPACE
