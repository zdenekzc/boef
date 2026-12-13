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
