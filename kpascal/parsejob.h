#ifndef PASCAL_PARSE_JOB_H
#define PASCAL_PARSE_JOB_H

#include <language/backgroundparser/parsejob.h>
#include "languagesupport.h"

namespace Pascal
{

class PascalParser;
class PascalParseSession;

class PascalParseJob : public KDevelop::ParseJob
{
public:
   PascalParseJob (const KDevelop::IndexedString & url, PascalLanguageSupport * language);
   ~PascalParseJob () override;

   PascalLanguageSupport * languageSupport () const;
   PascalParseSession * parseSession () const;

protected:
   void run (ThreadWeaver::JobPointer pointer, ThreadWeaver::Thread * thread) override;

private:
   PascalParser * m_parser;
   PascalParseSession * m_session;
};

} // namespace Pascal

#endif // PASCAL_PARSE_JOB_H
