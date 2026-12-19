#include "parser.h"

#include "pas_parser.hpp"
#include "inf.h"

#include <language/editor/documentrange.h>

#include <QMutex>
#include <QDebug>
#include <QMutexLocker>

#include <csetjmp>
#include <cstring>

namespace Pascal
{

PascalParser::PascalParser () : m_sourceLines (1)
{
}

const QList<KDevelop::ProblemPointer> & PascalParser::problems () const
{
   return m_problems;
}

int PascalParser::sourceLines () const
{
   return m_sourceLines;
}

Node * PascalParser::parse (const QString & contents, const KDevelop::IndexedString & document)
{
   m_problems.clear ();
   m_sourceLines = contents.count (QLatin1Char ('\n')) + 1;
   if (qEnvironmentVariableIsSet ("KPASCAL_TOKENS"))
      qDebug () << "KPascal source" << contents.size () << contents.left (32);
   TModule * module = nullptr;

   /* EnvInput pouziva globalni chybovy stav; serializace zabrani kolizim
      soubeznych Pascal parse jobu. */
   static QMutex errorMutex;
   QMutexLocker errorLock (& errorMutex);

   jmp_buf savedJump;
   std::memcpy (savedJump, error_jump, sizeof (jmp_buf));
   const bool savedReady = error_jump_ready;
   error_jump_ready = true;

   if (setjmp (error_jump) == 0)
   {
      PasParser parser;
      parser.opt.lowerCaseIdentifiers = false;
      parser.opt.pascalNumbers = true;
      parser.opt.pascalStrings = true;
      parser.opt.pascalComments = true;
      if (qEnvironmentVariableIsSet ("KPASCAL_TOKENS"))
      {
         enable_info_messages ();
         parser.opt.showTokens = true;
      }
      parser.openString (contents.toStdString ());
      parser.setFileName (document.str ().toStdString ());
      parser.getToken ();
      module = parser.parse_module_decl ();
      parser.checkEnd ();
      parser.close ();
   }
   else
   {
      KDevelop::ProblemPointer problem (new KDevelop::Problem ());
      problem->setSource (KDevelop::IProblem::Parser);
      problem->setSeverity (KDevelop::IProblem::Error);
      problem->setDescription (QString::fromStdString (last_error_msg));
      problem->setFinalLocation (KDevelop::DocumentRange (document,
         KTextEditor::Range (last_error_line, last_error_column,
                             last_error_line, last_error_column + 1)));
      m_problems.append (problem);

      // (an empty program: the tree after the first error is not kept)
      TProgramModule * program = new TProgramModule;
      program->src_line = last_error_line;
      program->src_col = last_error_column;
      module = program;
   }

   std::memcpy (error_jump, savedJump, sizeof (jmp_buf));
   error_jump_ready = savedReady;
   return module;
}

} // namespace Pascal
