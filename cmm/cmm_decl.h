
/* cmm_decl.h */

#ifndef __PROG_CMM_DECL_H__
#define __PROG_CMM_DECL_H__

/* ---------------------------------------------------------------------- */

#include "dictionary.h"
// #include "queue.h"  /* cecko: queue.h vypusten (jako v gram) */
#include "sequence.h"

#include <string>
#include <vector>

using std::string;
using std::vector;

/* ---------------------------------------------------------------------- */

class QTreeWidgetItem;

/* ---------------------------------------------------------------------- */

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

/* ---------------------------------------------------------------------- */

/*
namespace asmjit
{
    class Operand;
}
*/

/* ---------------------------------------------------------------------- */

OPEN_NAMESPACE

/* ---------------------------------------------------------------------- */

class CmmBasic;

/* ---------------------------------------------------------------------- */

class LldbInfo;
class QtInfo;

/* ---------------------------------------------------------------------- */

/* TreeIfc a PropertyIfc generuje gram (cmm_data.hpp, browser_code = true); rucni verze
   zde kolidovala (redefinition). DumpProps (dump.cc) implementuje vsechny jejich metody. */

/* ---------------------------------------------------------------------- */

class CmmScope;

class DisplayStack
{
private :
      Sequence <CmmScope *> list; // cecko: Sequence misto vector (samopreklad cmm)
   public:
      int size () { return list.size (); }
      CmmScope * get (int inx) { return list.get (inx); }
      CmmScope * top () { return list.last (); }

      void push (CmmScope * value) { list.add (value); }
      void pop () { list.pop (); }
};

/* ---------------------------------------------------------------------- */

enum VariantKind {noVariant, boolVariant, longVariant, doubleVariant, stringVariant};

class Variant
{
public:
    VariantKind kind;
    bool v_bool;
    long v_long;
    double v_double;
    string v_string;

    Variant () :
       kind (noVariant),
       v_bool (false),
       v_long (0),
       v_double (0)
    { }

    /* cecko: misto pretizenych konstruktoru Variant (bool / long / double / string)
       staticke metody - typ hodnoty je zrejmy z volani; c-mini pretezovani nezna */
    static Variant * of_bool (bool v)
    {
       Variant * r = new Variant;
       r->kind = boolVariant;
       r->v_bool = v;
       return r;
    }

    static Variant * of_long (long v)
    {
       Variant * r = new Variant;
       r->kind = longVariant;
       r->v_long = v;
       return r;
    }

    static Variant * of_double (double v)
    {
       Variant * r = new Variant;
       r->kind = doubleVariant;
       r->v_double = v;
       return r;
    }

    static Variant * of_string (string v)
    {
       Variant * r = new Variant;
       r->kind = stringVariant;
       r->v_string = v;
       return r;
    }

    bool is_bool (bool v)
    {
       return kind == boolVariant && v_bool == v;
    }
};

/* ---------------------------------------------------------------------- */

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

/* ---------------------------------------------------------------------- */

CLOSE_NAMESPACE

#endif // __PROG_CODE_CMM_H__
