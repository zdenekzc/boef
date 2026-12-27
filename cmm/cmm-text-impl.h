
/* cmm-text-impl.h - shared by the passes over the text of the program: cmm-text-passes.cc
   (templates, exceptions, range-for) (docs/refactoring.md R12; cmm-plain-classes.cc was removed on 2026-12-24) */

#ifndef CMM_TEXT_IMPL_H
#define CMM_TEXT_IMPL_H

OPEN_NAMESPACE

/* a token of the text of the program (tpl_lex) */
class TplTok
{
public:
   string text;
   int kind;    // 0 jmeno, 1 cislo, 2 retezec nebo znak, 3 oddelovac, 4 direktiva
   int line;    // 0 => token z textu argumentu (bez pozice v souboru)
   int col;
   int pos;     // znaky [pos, end) v textu souboru
   int end;
   bool glue;   // tesne za predchozim tokenem (> > => >>)
};

/* cmm-classes.cc */
extern Dictionary <CmmDecl *, bool> cm_explicit_decls;   // explicit instances of templates

/* cmm-text-passes.cc */
void tpl_lex (string text, Sequence <TplTok *> & toks, bool with_pos);
string tpl_type_text (CmmType * t, bool top);
CmmType * exc_expr_type (CmmExpr * e);   // typ vyrazu i bez item_type (oddil Vyjimky)

CLOSE_NAMESPACE

#endif
