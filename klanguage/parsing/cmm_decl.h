#ifndef CMM_DECL_H
#define CMM_DECL_H

/* Minimalni nahrada cmm/cmm_decl.h pro generovany parser v klanguage.
   Generovany cmm_data.hpp potrebuje jen par typu; cely semanticky
   prekladac (llvm/clang, LldbInfo, QtInfo, ...) zde neni potreba. */

#include "dictionary.h"
#include "sequence.h"

#include <string>
#include <vector>

using std::string;
using std::vector;

/* --------------------------------------------------------------------- */

namespace llvm
{
   class Value;
   class Instruction;
   class FunctionType;
   class StructType;
}

namespace clang
{
   class Decl;
}

class Variant;

class LldbInfo;
class QtInfo;

/* --------------------------------------------------------------------- */

/* Auxiliary generator data stored outside every AST node (see cmm/cmm_decl.h).
   klanguage only needs the complete type for the generated CmmItem fields. */
class CmmExpr;

class CmmAltInfo
{
   public:
      string alt_assign;
      string alt_assign_param;
      int alt_assign_index = 0;
      string alt_display;
      string alt_read;
      string alt_store;
      string alt_read_json;
      string alt_write_json;
      string alt_read_xml;
      string alt_write_xml;
      CmmExpr * alt_connect_expr = nullptr;
      bool alt_connect_owner = false;
      string alt_connect_from;
      string alt_connect_overload;
      string alt_connect_signal;
      string alt_connect_cls;
      string alt_connect;
      bool extra_assign = false;
};

/* --------------------------------------------------------------------- */

class Memory
{
   public:
      long long offset;
      int label;
      int base;
      int index;
      int scale;
      int size;
      bool sign;

      Memory () :
         offset (0),
         label (0),
         base (16),
         index (0),
         scale (0),
         size (0),
         sign (false)
      { }
};

/* --------------------------------------------------------------------- */

#endif // CMM_DECL_H
