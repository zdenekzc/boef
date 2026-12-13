#ifndef EASY_PARSE_JOB_H
#define EASY_PARSE_JOB_H

#include <language/backgroundparser/parsejob.h>

#include "languagesupport.h"

namespace Easy {

// class EasyLanguageSupport;

class EasyParser;

class EasyParseSession;

/* --------------------------------------------------------------------- */

class EasyParseJob : public KDevelop::ParseJob
{
   public:
      enum
      {
         Resheduled = KDevelop::TopDUContext::LastFeature
      };

      EasyParseJob (const KDevelop::IndexedString & url, EasyLanguageSupport * lang);

      virtual ~ EasyParseJob ();

      EasyLanguageSupport * languageSupport () const;

      EasyParseSession * parseSession() const;

   protected:
      virtual void run (ThreadWeaver::JobPointer pointer, ThreadWeaver::Thread* thread) override;

   private:
      EasyParseSession * m_session;

      EasyParser * m_parser;
};

/* --------------------------------------------------------------------- */

} // end of namespace

#endif // EASY_PARSE_JOB_H
