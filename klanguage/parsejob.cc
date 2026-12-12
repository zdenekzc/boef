/*
* This file is part of KDevelop
*
* Copyright 2008-2010 Alexander Dymo <adymo@kdevelop.org>
*
* This program is free software; you can redistribute it and/or modify
* it under the terms of the GNU Library General Public License as
* published by the Free Software Foundation; either version 2 of the
* License, or (at your option) any later version.
*
* This program is distributed in the hope that it will be useful,
* but WITHOUT ANY WARRANTY; without even the implied warranty of
* MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
* GNU General Public License for more details.
*
* You should have received a copy of the GNU General Public
* License along with this program; if not, write to the
* Free Software Foundation, Inc.,
* 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301, USA.
*/

#include "parsejob.h"

#include <QReadLocker>

// #include <kdebug.h>

#include <ktexteditor/document.h>

// #include <interfaces/ilanguage.h>
#include <interfaces/icore.h>

#include <language/duchain/duchain.h>
#include <language/duchain/duchainlock.h>
#include <language/duchain/duchainutils.h>
#include <language/duchain/declaration.h>
#include <language/duchain/topducontext.h>
#include <language/highlighting/codehighlighting.h>
#include <language/interfaces/ilanguagesupport.h>

#include <language/editor/documentrange.h>
#include <language/backgroundparser/urlparselock.h>

#include "languagesupport.h"
#include "parser.h"
#include "parsesession.h"
#include "declarationbuilder.h"
#include "editorintegrator.h"

#ifdef USE
   #include "usebuilder.h"
#endif

#include "note.h"

// using namespace KDevelop;

namespace Easy {

/* --------------------------------------------------------------------- */

EasyParseJob::EasyParseJob (const KDevelop::IndexedString & url, EasyLanguageSupport * lang) :
      KDevelop::ParseJob (url, lang),
      m_parser (new EasyParser),
      m_session (new EasyParseSession)
{
    note ("EasyParseJob constructor");
}

EasyParseJob::~EasyParseJob ()
{ }

EasyLanguageSupport * EasyParseJob::languageSupport () const
{
   return EasyLanguageSupport::self ();
}

EasyParseSession * EasyParseJob::parseSession() const
{
   return m_session;
}

/* --------------------------------------------------------------------- */

void EasyParseJob::run (ThreadWeaver::JobPointer pointer, ThreadWeaver::Thread* thread)
{
   Q_UNUSED(pointer)
   Q_UNUSED(thread)
    note ("EasyParseJob::run");

   // lock the URL so no other parse job can run on this document
   KDevelop::UrlParseLock urlLock (document());

   if (abortRequested ())
      return abortJob ();

   static const KDevelop::IndexedString langString ("Easy");
   if (! isUpdateRequired (langString))
   {
        note ("Already up to date " + document().str() );
      return;
   }

    note_open ("Trying to run parse job " + document().str());

   QReadLocker parselock (languageSupport ()->parseLock());

   KDevelop::ProblemPointer p = readContents(); // important
   if (p || abortRequested ())
      return ;

   QString source = /* QString::fromUtf8 () */ contents().contents;
   Node * programAST = m_parser->parse (source);

   /* Setting up the TopDUContext features */
   KDevelop::ReferencedTopDUContext top;
   {
      KDevelop::DUChainReadLocker duchainlock (KDevelop::DUChain::lock());
      top = KDevelop::DUChainUtils::standardContextForUrl (document().toUrl());
   }

   KDevelop::TopDUContext::Features newFeatures = minimumFeatures();
   if (top)
        newFeatures = (KDevelop::TopDUContext::Features) (newFeatures | top->features());

   /* Remove update-flags like 'Recursive' or 'ForceUpdate' */
   newFeatures = static_cast<KDevelop::TopDUContext::Features> (newFeatures & KDevelop::TopDUContext::AllDeclarationsContextsUsesAndAST);

   if (abortRequested())
      return abortJob();

   EasyEditorIntegrator editor (parseSession());
   editor.setCurrentDocument (document());

    EasyDeclarationBuilder builder (&editor);
   top = builder.build (document(), programAST, top);

   {
      KDevelop::ProblemPointer p (new KDevelop::Problem());
      // p->setSource(KDevelop::ProblemData::Preprocessor);
      p->setDescription ("Parsing finished");
      p->setFinalLocation (KDevelop::DocumentRange (document(), KTextEditor::Range(0,0, 1,0)));
      // p->setLocationStack(parentJob()->includeStack());
      m_parser->addProblem (p);
   }

#if 0
   // Add warnings
   {
      KDevelop::DUChainWriteLocker wlock (KDevelop::DUChain::lock());
      foreach (KDevelop::ProblemPointer p, m_parser->problems ())
          top->addProblem(p);
      wlock.unlock ();
   }

   setDuChain (top);

   if (abortRequested())
      return abortJob();

   #ifdef USE
   if (newFeatures & KDevelop::TopDUContext::AllDeclarationsContextsAndUses)
   {
      UseBuilder useBuilder (&editor, top);
      trace ("Before buildUses");
      useBuilder.buildUses (programAST);
      trace ("After buildUses");
   }
   #endif

   if (abortRequested ())
      return abortJob ();

   // some internal housekeeping work
   {
      KDevelop::DUChainWriteLocker lock (KDevelop::DUChain::lock());
      top->setFeatures (newFeatures);

      KDevelop::ParsingEnvironmentFilePointer file = top->parsingEnvironmentFile();
      file->setModificationRevision (contents().modification);

      KDevelop::DUChain::self()->updateContextEnvironment (top, file.data());
      lock.unlock ();
   }

   // !! !?
   // delete programAST;
#endif

   highlightDUChain();

    note_close ();
}

/* --------------------------------------------------------------------- */

} // end of namespace
