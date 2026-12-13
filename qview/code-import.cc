
/* code-import.cc */

#include "code-import.h"

#include "conv.h"

#include <iostream>
using namespace std;

OPEN_NAMESPACE

/* ---------------------------------------------------------------------- */

int to_int (string s)
{
    int result = 0;
    bool ok;
    StrToInt (s, result, ok);
    return result;

}

void CodeImport::custom_unknown_name (CmmSimpleName * simple_name, CmmDecl * & result_decl)
{
   /*
   CmmClass * cls = new CmmClass;
   cls->kind = classDecl;
   storeLocation (cls);
   cls->style = classStyle;
   cls->name = simple_name->id;
   cls->attr = new CmmAttrSect;

   cls->item_name = cls->name;
   cout << "ADD CLASS " << cls->item_name << endl;
   enter (cls);
   selectColor (cls, "classColors");
   selectIcon (cls, "class");
   markDefn (cls);

   result_decl = cls;
   */
}

void CodeImport::on_initializer (CmmSimpleDecl * simple_decl)
{
      if (isSymbol (ASSIGN))
      {
          nextToken ();
          if (isSymbol (STRING_LITERAL))
          {
             string key = readString ();
             cout << "KEY " << key << endl;
          }
      }
      if (isSymbol (ASSIGN))
      {
          nextToken ();
          if (isSymbol (KEYWORD_virtual))
          {
             nextToken ();
             checkSymbol (LPAREN);
             string cls_name = readIdent ();
             checkSymbol (COMMA);
             int offset = to_int (readNumber ());
             checkSymbol (COMMA);
             int index = to_int (readNumber ());
             checkSymbol (RPAREN);
             cout << "VIRTUAL " << cls_name << ", " << index << endl;
          }
      }
}

/* ---------------------------------------------------------------------- */

CLOSE_NAMESPACE

// kate: indent-width 1; show-tabs true; replace-tabs true; remove-trailing-spaces all
