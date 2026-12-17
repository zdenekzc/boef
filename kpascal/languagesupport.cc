#include "languagesupport.h"

#include <QAction>
#include <QTimer>
#include <iostream>
#include <QDebug>
#include <QReadWriteLock>
#include <KActionCollection>

#include <language/codecompletion/codecompletion.h>
#include <interfaces/icore.h>
#include <interfaces/iuicontroller.h>
#include <language/duchain/duchainlock.h>

#include "parsejob.h"
#include "highlighting/highlighting.h"
#include "completion/model.h"
#include "graph/classview.h"

namespace Pascal
{

K_PLUGIN_FACTORY_WITH_JSON (PascalLanguageSupportFactory, "kpascal.json",
                            registerPlugin<PascalLanguageSupport> ();)

PascalLanguageSupport * PascalLanguageSupport::m_self = nullptr;

PascalLanguageSupport::PascalLanguageSupport (QObject * parent,
                                              const KPluginMetaData & metaData,
                                              const QVariantList & args) :
   KDevelop::IPlugin ("kpascal", parent, metaData),
   KDevelop::ILanguageSupport (),
   m_highlighting (new PascalHighlighting (this)),
   m_classViewFactory (new PascalClassViewFactory)
{
   Q_UNUSED (args)
   std::cout << "KPascal constructor" << std::endl;
   qDebug () << "KPascal constructor begin";
   setXMLFile ("kpascal.rc");
   m_self = this;

   KActionCollection * actions = actionCollection ();
   QAction * action = actions->addAction ("kpascal_run");
   action->setText (i18n ("Pascal Language Support Plugin"));
   connect (action, &QAction::triggered, this, &PascalLanguageSupport::run);

   PascalCompletionModel * model = new PascalCompletionModel (this);
   new KDevelop::CodeCompletion (this, model, name ());

   core ()->uiController ()->addToolView (i18n ("Pascal Classes"), m_classViewFactory,
                                          KDevelop::IUiController::CreateAndRaise);
   QTimer::singleShot (0, this, [this] () {
      core ()->uiController ()->findToolView (i18n ("Pascal Classes"), m_classViewFactory,
                                              KDevelop::IUiController::CreateAndRaise);
   });
   qDebug () << "KPascal language support initialized";
}

PascalLanguageSupport::~PascalLanguageSupport ()
{
   parseLock ()->lockForWrite ();
   parseLock ()->unlock ();
   delete m_highlighting;
   m_highlighting = nullptr;
   m_self = nullptr;
}

QString PascalLanguageSupport::name () const
{
   return QStringLiteral ("Pascal");
}

KDevelop::ParseJob * PascalLanguageSupport::createParseJob (const KDevelop::IndexedString & url)
{
   const QString fileName = url.toUrl ().fileName ().toLower ();
   if (! fileName.endsWith (QStringLiteral (".pas")) &&
       ! fileName.endsWith (QStringLiteral (".pp")) &&
       ! fileName.endsWith (QStringLiteral (".p")) &&
       ! fileName.endsWith (QStringLiteral (".lpr")))
   {
      return nullptr;
   }

   if (qEnvironmentVariableIsSet ("KPASCAL_DEBUG"))
      qDebug () << "KPascal parse" << url.toUrl ();
   return new PascalParseJob (url, this);
}

KDevelop::ICodeHighlighting * PascalLanguageSupport::codeHighlighting () const
{
   return m_highlighting;
}

PascalLanguageSupport * PascalLanguageSupport::self ()
{
   return m_self;
}

void PascalLanguageSupport::unload ()
{
   core ()->uiController ()->removeToolView (m_classViewFactory);
}

void PascalLanguageSupport::run ()
{
   qDebug () << "KPascal action";
}

} // namespace Pascal

#include "languagesupport_factory.cpp"
