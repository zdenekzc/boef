#ifndef EASY_PARSER_H
#define EASY_PARSER_H

#include <QString>
#include <QRegExp>

#include "node.h"
#include <language/duchain/problem.h>

namespace Easy
{

/* --------------------------------------------------------------------- */

class EasyParser
{
   public:
      EasyParser ();
      Node * parse (const QString &contents, const KDevelop::IndexedString &document);

   public:
      const QList <KDevelop::ProblemPointer> & problems() const;
      void addProblem (const KDevelop::ProblemPointer & problem);

   private:
      QList <KDevelop::ProblemPointer> m_problems;
};

/* --------------------------------------------------------------------- */

} // end of namespace

#endif
