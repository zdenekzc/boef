/* cmm_lexer_impl.cc

   CmmLexer::translate () a CmmLexer::storeLocation () nejsou soucasti
   vystupu grm (jsou rucne psane, jako v cmm/comp-lower.cc). Pro klanguage
   staci tato zjednodusena verze - bez token history kompilatoru. */

#include "cmm_lexer.hpp"

OPEN_NAMESPACE

void CmmLexer::storeLocation (CmmBasic * loc)
{
   loc->src_file = getTokenFileInx ();
   loc->src_line = getTokenLine ();
   loc->src_col = getTokenCol ();
}

void CmmLexer::translate ()
{
   switch (tokenKind)
   {
      case nameToken:
         symbol = keyword (tokenTxt);
         if (symbol == NONE)
            symbol = IDENT;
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
         if (symbol == NONE)
            error ("Unknown separator");
         tokenSym = 0;
         break;

      case eofToken:
         symbol = NONE;
         break;

      default:
         error ("Unknown token");
   }

   if (opt.showTokens)
      info ("read symbol=" + conv (symbol) + " : tokenKind=" + tokenKindToStr (tokenKind) + " : tokenTxt=" + tokenTxt);
}

CLOSE_NAMESPACE
