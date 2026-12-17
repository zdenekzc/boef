#ifndef PASCAL_PARSER_H
#define PASCAL_PARSER_H

#include <QString>
#include <language/duchain/problem.h>

#include "node.h"

namespace Pascal
{

class PascalParser
{
public:
   PascalParser ();

   Node * parse (const QString & contents, const KDevelop::IndexedString & document);
   const QList<KDevelop::ProblemPointer> & problems () const;
   int sourceLines () const;

private:
   QList<KDevelop::ProblemPointer> m_problems;
   int m_sourceLines;
};

} // namespace Pascal

#endif // PASCAL_PARSER_H
