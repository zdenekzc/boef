#include "parsejob.h"

#include <QReadLocker>
#include <QDebug>
#include <iostream>
#include <ktexteditor/document.h>

#include <language/backgroundparser/urlparselock.h>
#include <language/duchain/declaration.h>
#include <language/duchain/duchain.h>
#include <language/duchain/duchainlock.h>
#include <language/duchain/duchainutils.h>
#include <language/duchain/topducontext.h>
#include <language/highlighting/codehighlighting.h>

#include "parser.h"
#include "parsesession.h"
#include "declarationbuilder.h"
#include "editorintegrator.h"
#include "usebuilder.h"

namespace Pascal
{

static void dumpDeclarations (KDevelop::DUContext * context)
{
   if (context == nullptr) return;
   const QVector<KDevelop::Declaration *> declarations = context->localDeclarations ();
   for (KDevelop::Declaration * declaration : declarations)
      if (declaration != nullptr)
         std::cout << "KPascal declaration "
                   << declaration->qualifiedIdentifier ().toString ().toStdString () << std::endl;
   const QVector<KDevelop::DUContext *> children = context->childContexts ();
   for (KDevelop::DUContext * child : children)
      dumpDeclarations (child);
}

PascalParseJob::PascalParseJob (const KDevelop::IndexedString & url,
                                PascalLanguageSupport * language) :
   KDevelop::ParseJob (url, language),
   m_parser (new PascalParser),
   m_session (new PascalParseSession)
{
}

PascalParseJob::~PascalParseJob ()
{
   delete m_parser;
   delete m_session;
}

PascalLanguageSupport * PascalParseJob::languageSupport () const
{
   return PascalLanguageSupport::self ();
}

PascalParseSession * PascalParseJob::parseSession () const
{
   return m_session;
}

void PascalParseJob::run (ThreadWeaver::JobPointer pointer, ThreadWeaver::Thread * thread)
{
   Q_UNUSED (pointer)
   Q_UNUSED (thread)
   KDevelop::UrlParseLock urlLock (document ());
   if (abortRequested ()) return abortJob ();

   static const KDevelop::IndexedString language ("Pascal");
   if (! isUpdateRequired (language)) return;

   QReadLocker parseLock (languageSupport ()->parseLock ());
   KDevelop::ProblemPointer problem = readContents ();
   if (problem || abortRequested ()) return;

   Node * ast = m_parser->parse (contents ().contents, document ());

   KDevelop::ReferencedTopDUContext top;
   {
      KDevelop::DUChainReadLocker lock (KDevelop::DUChain::lock ());
      top = KDevelop::DUChainUtils::standardContextForUrl (document ().toUrl ());
   }

   KDevelop::TopDUContext::Features features = minimumFeatures ();
   if (top)
   {
      translateDUChainToRevision (top.data ());
      features = static_cast<KDevelop::TopDUContext::Features> (features | top->features ());
   }
   features = static_cast<KDevelop::TopDUContext::Features> (
      (features & KDevelop::TopDUContext::AllDeclarationsContextsUsesAndAST) |
      KDevelop::TopDUContext::AllDeclarationsContextsAndUses);
   if (abortRequested ()) return abortJob ();

   PascalEditorIntegrator editor (parseSession ());
   editor.setCurrentDocument (document ());
   editor.setSourceLines (m_parser->sourceLines ());

   PascalDeclarationBuilder builder (& editor);
   top = builder.build (document (), ast, top);
   {
      KDevelop::DUChainWriteLocker lock (KDevelop::DUChain::lock ());
      top->setProblems (m_parser->problems ());
   }
   setDuChain (top);
   if (abortRequested ()) return abortJob ();

   if (features & KDevelop::TopDUContext::AllDeclarationsContextsAndUses)
   {
      PascalUseBuilder useBuilder (& editor, top);
      useBuilder.buildUses (ast);
   }
   if (abortRequested ()) return abortJob ();

   {
      KDevelop::DUChainWriteLocker lock (KDevelop::DUChain::lock ());
      top->setFeatures (features);
      KDevelop::ParsingEnvironmentFilePointer file = top->parsingEnvironmentFile ();
      if (file)
      {
         file->setModificationRevision (contents ().modification);
         KDevelop::DUChain::self ()->updateContextEnvironment (top, file.data ());
      }
   }
   if (qEnvironmentVariableIsSet ("KPASCAL_DEBUG"))
   {
      KDevelop::DUChainReadLocker lock (KDevelop::DUChain::lock ());
      dumpDeclarations (top);
   }
   highlightDUChain ();
}

} // namespace Pascal
