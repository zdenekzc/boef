#ifndef PASCAL_NODE_H
#define PASCAL_NODE_H

#include "pas_parser.hpp"

namespace Pascal
{

/* the tree of pas.g: every node is a CmmBasic (src_file, src_line, src_col); the kind of a
   node is given by the conversion functions (toTClassType () ...), pas.g has no kind field */
typedef CmmBasic Node;

} // namespace Pascal

#endif // PASCAL_NODE_H
