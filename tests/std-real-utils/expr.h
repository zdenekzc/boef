// expr.h - expressions with the real std::string in inline functions of a header of the program
// (cmm/test-libstdcxx.sh, "real utils"; forms of the sources of cmm, docs/gcc-in-qview-build.md)
#ifndef EXPR_H
#define EXPR_H

#include "str.h"
#include "conv.h"

struct ExprDecl { string item_name; bool dtor; };

static inline string slot_name (ExprDecl * decl) { return decl->dtor ? "cm_dtor" : decl->item_name; }
static inline string ctor_suffix (int inx) { return inx == 0 ? "" : "_" + IntToStr (inx); }
static inline string cut_text (string text, string more)
{
   text = text.substr (0, text.length () - 1) + more.substr (1);
   return text;
}
static inline bool known_name (ExprDecl * n)
{
   const char * names [] = { "size_t", "int8_t", nullptr };
   for (int i = 0; names [i] != nullptr; i++)
      if (n->item_name == names [i]) return true;
   return false;
}

#endif
