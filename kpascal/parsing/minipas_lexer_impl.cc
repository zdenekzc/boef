#include "minipas_ide_parser.h"
#include "str.h"

OPEN_NAMESPACE

void MiniPasLexer::storeLocation (CmmBasic * loc)
{
   loc->src_file = getTokenFileInx ();
   loc->src_line = getTokenLine ();
   loc->src_col = getTokenCol ();
}

void MiniPasLexer::translate ()
{
   switch (tokenKind)
   {
      case nameToken:
         symbol = keyword (tokenTxt);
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

int MiniPasIdeParser::keyword (string param)
{
   /* Klicova slova jsou case-insensitive, ale readIdent vrati puvodni text. */
   return MiniPasLexer::keyword (lowerCase (param));
}

CLOSE_NAMESPACE
