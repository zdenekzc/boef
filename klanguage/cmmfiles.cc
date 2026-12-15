#include "cmmfiles.h"

#include <KConfigGroup>

#include <interfaces/icore.h>
#include <interfaces/iproject.h>
#include <interfaces/iprojectcontroller.h>
#include <util/path.h>

#include "projectconfig/sourcepatterns.h"

#include <iostream>

namespace Easy {

bool cmmRoutingDebug ()
{
   return qEnvironmentVariableIsSet ("CMM_DEBUG_ROUTING");
}

void reparseCmmProject (KDevelop::IProject * project)
{
   if (project == nullptr) return;
   const KConfigGroup config (project->projectConfiguration (), QStringLiteral ("easysupport"));
   if (config.readEntry ("sourcePatterns", QStringList ()).isEmpty ()) return;
   KDevelop::ICore::self ()->projectController ()->reparseProject (project, false, false);
}

bool isCmmSourceUrl (const QUrl & url)
{
   const QString fileName = url.fileName ();
   if (fileName.endsWith (QStringLiteral (".cmm"), Qt::CaseInsensitive) ||
       fileName.endsWith (QStringLiteral (".tt"), Qt::CaseInsensitive) ||
       fileName.endsWith (QStringLiteral (".easy"), Qt::CaseInsensitive))
   {
      return true;
   }

   // Bez explicitniho projektoveho pravidla zustava .cc vyhradne Clang C++.
   if (! fileName.endsWith (QStringLiteral (".cc"), Qt::CaseInsensitive) ||
       ! KDevelop::ICore::self())
   {
      return false;
   }

   KDevelop::IProjectController * projects = KDevelop::ICore::self ()->projectController ();
   KDevelop::IProject * project = projects->findProjectForUrl (url);
   if (project == nullptr)
   {
      // Nove nebo jeste neindexovane soubory nemusi byt v project modelu,
      // presto jiz patri do otevreneho projektu podle korenove cesty.
      const KDevelop::Path filePath (url);
      const QList<KDevelop::IProject *> openProjects = projects->projects ();
      for (KDevelop::IProject * candidate : openProjects)
      {
         if (candidate->path () == filePath || candidate->path ().isParentOf (filePath))
         {
            project = candidate;
            break;
         }
      }
   }

   if (project == nullptr)
   {
      if (cmmRoutingDebug ())
         std::cout << "CMM CONFIG no project " << url.toString ().toStdString () << std::endl;
      return false;
   }

   const KConfigGroup config (project->projectConfiguration (), QStringLiteral ("easysupport"));
   const QStringList patterns = config.readEntry ("sourcePatterns", QStringList ());
   const QString relativePath = project->path ().relativePath (KDevelop::Path (url));
   const bool result = matchCmmSourcePatterns (relativePath, patterns);
   if (cmmRoutingDebug ())
      std::cout << "CMM CONFIG " << relativePath.toStdString ()
                << " patterns=" << patterns.join (QLatin1Char (';')).toStdString ()
                << " result=" << result << std::endl;
   return result;
}

} // namespace Easy
