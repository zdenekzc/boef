#ifndef PASCAL_PARSE_SESSION_H
#define PASCAL_PARSE_SESSION_H

#include "node.h"

#include <language/duchain/ducontext.h>

namespace Pascal
{

typedef QPair<KDevelop::DUContextPointer, KDevelop::RangeInRevision> SimpleUse;

/// Contains everything needed to keep an AST useful once the rest of the parser
/// has gone away.
class PascalParseSession
{
   public:
      PascalParseSession();
      ~ PascalParseSession();
      void mapAstUse (Node * item, const SimpleUse & use);
};

} // end of namespace java

#endif // PASCAL_PARSE_SESSION_H
