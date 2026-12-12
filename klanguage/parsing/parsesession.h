#ifndef EASY_PARSE_SESSION_H
#define EASY_PARSE_SESSION_H

#include "node.h"

#include <language/duchain/ducontext.h>

namespace Easy
{

typedef QPair<KDevelop::DUContextPointer, KDevelop::RangeInRevision> SimpleUse;

/// Contains everything needed to keep an AST useful once the rest of the parser
/// has gone away.
class EasyParseSession
{
   public:
      EasyParseSession();
      ~ EasyParseSession();
      void mapAstUse (Node * item, const SimpleUse & use);
};

} // end of namespace java

#endif // EASY_PARSE_SESSION_H
