#include "navigationwidget.h"
#include "navigationcontext.h"

#include <QUrl>
#include <QObject>

#include <language/duchain/aliasdeclaration.h>

using namespace KDevelop;

namespace Pascal {

/* --------------------------------------------------------------------- */

PascalNavigationWidget::PascalNavigationWidget (KDevelop::DeclarationPointer declaration,
                                    KDevelop::TopDUContextPointer topContext,
                                    const QString& /* htmlPrefix */,
                                    const QString& /* htmlSuffix */)
{
   initBrowser (400);

   NavigationContextPointer context = NavigationContextPointer ( new PascalNavigationContext (declaration, topContext));
   setContext (context);
}

PascalNavigationWidget::PascalNavigationWidget (const KDevelop::IncludeItem & /* includeItem */,
                                    KDevelop::TopDUContextPointer /*topContext*/,
                                    const QString & /*htmlPrefix*/,
                                    const QString & /*htmlSuffix*/)
{
}

/* --------------------------------------------------------------------- */

}  // end of namespace
