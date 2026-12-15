
#include "languagesupport.h"

#include <QReadWriteLock>

#include <QAction>
#include <QTimer>
#include <KActionCollection>

#include <interfaces/icore.h>
#include <interfaces/ilanguagecontroller.h>
#include <interfaces/iplugincontroller.h>
#include <interfaces/idocument.h>
#include <interfaces/iproject.h>
#include <interfaces/iprojectcontroller.h>
#include <project/projectmodel.h>
#include <language/backgroundparser/backgroundparser.h>
#include <language/duchain/duchain.h>
#include <language/duchain/duchainlock.h>

#include <language/codecompletion/codecompletion.h>

#include <QDebug>
// #include <QtGlobal>

#include "parsejob.h"
#include "cmmfiles.h"

#include "note.h"

#ifdef NOTEVIEW
   #include "noteview.h"
#endif

#ifdef NAVIGATION
   #include "navigationwidget.h"
#endif

#ifdef COMPLETION
   #include "model.h"
#endif

#ifdef SETTINGS
   #include "settings.h"
#endif

#ifdef PROJECTCONFIG
   #include "projectconfig.h"
#endif

#ifdef USE_TRACE
    #include "inf.h" // function set_error_handlers
#endif

/* ----------------------------------------------------------------------- */

#include <iostream>
using namespace std;

/* ----------------------------------------------------------------------- */

/*
#include <stdio.h>
#include <execinfo.h>
#include <signal.h>
#include <stdlib.h>
#include <unistd.h>

void handler(int sig) {
  void *array[10];
  size_t size;

  // get void*'s for all entries on the stack
  size = backtrace(array, 10);

  // print out all the frames to stderr
  fprintf(stderr, "Error: signal %d:\n", sig);
  backtrace_symbols_fd(array, size, STDERR_FILENO);
  exit(1);
}
*/

/* ----------------------------------------------------------------------- */

namespace Easy {

/* ----------------------------------------------------------------------- */

K_PLUGIN_FACTORY_WITH_JSON (EasyLanguageSupportFactory, "easysupport.json", registerPlugin <EasyLanguageSupport>(); )

/* KF6 zjistuje verzi z adresare kdevplatform/KDEV_PLUGIN_VERSION;
   symbol K_EXPORT_PLUGIN_VERSION ze KF5 jiz neexistuje. */

/* ----------------------------------------------------------------------- */

EasyLanguageSupport * EasyLanguageSupport::m_self = NULL;

/* ----------------------------------------------------------------------- */

EasyLanguageSupport::EasyLanguageSupport (QObject* parent, const KPluginMetaData& metaData,
                                          const QVariantList & args) :
      KDevelop::IPlugin ("easylanguagesupport", parent, metaData),
      KDevelop::ILanguageSupport ()
      #ifdef NOTEVIEW
      , m_note_factory (NULL)
      #endif
      #ifdef HIGHLIGHTING
      , m_highlighting (NULL)
      #endif
{
   // signal (SIGSEGV, handler);  
   // finch::set_error_handlers ();
    
   setXMLFile ("easysupport.rc");

   m_self = this;

   // Background parser pouzije prvni nenulovy parse job. Explicitni registrace
   // pred Clang zajisti, ze C-- nejprve vyhodnoti projektove masky pro .cc.
   // Nevyhovujici soubor vrati nullptr a background parser pokracuje Clangem.
   // Clang se nacte pred registraci C--; background parser pak dostane C--
   // jako prvniho kandidata a C-- muze nevyhovujici .cc predat zpet Clangovi.
   core()->languageController()->language (QStringLiteral ("C++"));

   connect (core ()->projectController (), &KDevelop::IProjectController::projectOpened,
            this, [] (KDevelop::IProject * project) { reparseCmmProject (project); });

   QTimer::singleShot (0, this, [this] () {
      auto * languageController = core ()->languageController ();
      QStringList order;
      const auto candidates = languageController->languagesForUrl (
         QUrl::fromLocalFile (QStringLiteral ("/tmp/cmm-probe.cc")));
      for (KDevelop::ILanguageSupport * candidate : candidates)
         if (candidate) order.append (candidate->name ());
      if (cmmRoutingDebug ())
         std::cout << "CMM .cc language order: "
                   << order.join (QStringLiteral (", ")).toStdString () << std::endl;

      const auto openProjects = core ()->projectController ()->projects ();
      for (KDevelop::IProject * project : openProjects)
         reparseCmmProject (project);
   });

   std::cout << std::endl;
   std::cout << " **** EASY LANGUAGE SUPPORT **** " << std::endl;
   std::cout << std::endl;

   qDebug () << " ---- EASY LANGUAGE SUPPORT ---- ";

   #ifdef NOTEVIEW
   m_note_factory = new NoteViewFactory ();
   core()->uiController()->addToolView ("Easy Note", m_note_factory);
   note ("start");
   #endif

   #ifdef HIGHLIGHTING
   m_highlighting = new EasyHighlighting (this);
   #endif

   KActionCollection* actions = actionCollection ();
   QAction *action = actions->addAction ("easysupport_run");
   action->setText (i18n ("Easy Language Support Plugin"));
   connect (action, SIGNAL (triggered (bool)), this, SLOT (run ()));

   #ifdef COMPLETION
    EasyCompletionModel* ccModel = new EasyCompletionModel (this);
   new KDevelop::CodeCompletion (this, ccModel, name());
   #endif
}

EasyLanguageSupport::~EasyLanguageSupport ()
{
   parseLock()->lockForWrite();
   // By locking the parse-mutexes, we make sure that parse jobs get a chance to finish in a good state
   parseLock()->unlock();  // Remove any documents waiting to be parsed from the background paser.

   #ifdef HIGHLIGHTING
   delete m_highlighting;
   m_highlighting = nullptr;
   #endif
}

void EasyLanguageSupport::unload()
{
   #ifdef NOTEVIEW
   core()->uiController()->removeToolView (m_note_factory);
   #endif
}

/* ----------------------------------------------------------------------- */

void EasyLanguageSupport::run ()
{
   std::cout << std::endl;
   std::cout << " **** RUN **** " << std::endl;
   std::cout << std::endl;

   qInfo () << " ---- RUN ---- ";

   #ifdef NOTEVIEW
      note ("run");
   #endif
}

/* ----------------------------------------------------------------------- */

QString EasyLanguageSupport::name () const
{
   return "Cmm";
}

KDevelop::ParseJob * EasyLanguageSupport::createParseJob (const KDevelop::IndexedString & url)
{
   if (! isCmmSourceUrl (url.toUrl ()))
   {
      if (url.toUrl ().fileName ().endsWith (QStringLiteral (".cc"), Qt::CaseInsensitive))
         if (cmmRoutingDebug ())
            std::cout << "CMM SKIP " << url.toUrl ().toString ().toStdString () << std::endl;
      return nullptr;
   }

   if (cmmRoutingDebug ())
      std::cout << "CMM PARSE " << url.toUrl ().toString ().toStdString () << std::endl;
   QString txt = url.toUrl ().toString ();
   note ("EasyLanguageSupport::createParseJob " + txt);

   return new EasyParseJob (url, this);
}

EasyLanguageSupport * EasyLanguageSupport::self ()
{
   return m_self;
}

/*
QStringList EasyLanguageSupport::extensions() const
{
   return QStringList() << "ILanguageSupport";
}
*/

#ifdef HIGHLIGHTING
KDevelop::ICodeHighlighting* EasyLanguageSupport::codeHighlighting () const
{
   return m_highlighting;
}
#endif

/* ----------------------------------------------------------------------- */

#ifdef SETTINGS
int EasyLanguageSupport::configPages() const
{
    return 1; 
}

KDevelop::ConfigPage* EasyLanguageSupport::configPage(int number, QWidget* parent)
{
    if (number == 0) {
        cout << endl << endl << "   ***    EasyLanguageSupport::configPage   ***" << endl << endl;
        return new EasySettings (this, parent);
    }
    return nullptr;
}
#endif

/* ----------------------------------------------------------------------- */

#ifdef PROJECTCONFIG
int EasyLanguageSupport::perProjectConfigPages() const
{
    return 1;
}

KDevelop::ConfigPage* EasyLanguageSupport::perProjectConfigPage(int number, const KDevelop::ProjectConfigOptions& options, QWidget* parent)
{
    if ( number == 0 ) {
        return new EasyProjectConfig (this, options, parent);
    }
    return nullptr;
}
#endif

/* ----------------------------------------------------------------------- */

#if 0
void EasyLanguageSupport::documentActivated (KDevelop::IDocument * document)
{
   Q_UNUSED (document)
}

void EasyLanguageSupport::documentLoaded (KDevelop::IDocument * document)
{
   // kDebug() << "loaded document";
   KDevelop::BackgroundParser * parser = core()->languageController()->backgroundParser();
   parser->addDocument (KDevelop::IndexedString (document->url()));
}

void EasyLanguageSupport::documentClosed (KDevelop::IDocument *document)
{
   Q_UNUSED (document)
}

void EasyLanguageSupport::projectOpened (KDevelop::IProject *project)
{
   // parse project files
   KDevelop::BackgroundParser * parser = core()->languageController()->backgroundParser();
   foreach (const KDevelop::ProjectFileItem *file, project->files())
      parser->addDocument (KDevelop::IndexedString (file->url()));
}

void EasyLanguageSupport::projectClosing (KDevelop::IProject *project)
{
   Q_UNUSED (project)
}

void EasyLanguageSupport::documentChanged (KDevelop::IDocument *document)
{
   // kDebug() << "document changed";
   KDevelop::BackgroundParser * parser = core()->languageController()->backgroundParser();
   parser->addDocument (KDevelop::IndexedString (document->url()));
}
#endif

/* ----------------------------------------------------------------------- */

#if 0
KDevelop::SimpleRange EasyLanguageSupport::specialLanguageObjectRange (const KUrl & url, const KDevelop::SimpleCursor & position)
{
    return KDevelop::SimpleRange (position, 1);
    // without some range specialLanguageObjectNavigationWidget will not work
}

QWidget* EasyLanguageSupport::specialLanguageObjectNavigationWidget (const KUrl & url, const KDevelop::SimpleCursor & position)
{
  KDevelop::TopDUContextPointer top;
  {
      KDevelop::DUChainReadLocker lock (KDevelop::DUChain::lock());
      top = KDevelop::DUChain::self()->chainForDocument (url);
      if (!top) return NULL;
  }

  QString s = "Line: %1, column: %2";
  s = s.arg(position.line).arg(position.column);

  return new NavigationWidget (s, top);
}
#endif

/* ----------------------------------------------------------------------- */

/* mime package  ( install into share/mime/packages )

<?xml version="1.0" encoding="UTF-8"?>
<mime-info xmlns="http://www.freedesktop.org/standards/shared-mime-info">

    <mime-type type="text/x-easy">
        <comment>Easy script</comment>
        <sub-class-of type="text/plain"/>
        <glob pattern="*.easy"/>
    </mime-type>

</mime-info>

*/

/* ----------------------------------------------------------------------- */

/* USE text/x-easy,
   DO NOT USE application/x-easy,
   otherwise source is read-only in KDevelop  */

/* ----------------------------------------------------------------------- */

/* add into .json file
   "X-KDevelop-SupportedMimeTypes": [ "text/x-easy" ]
*/

/* ----------------------------------------------------------------------- */

} // end of namespace

// Qt 6 moc pridava vlastni #include; generovany soubor proto nesmi byt uvnitr Easy.
#include "languagesupport_factory.cpp"


