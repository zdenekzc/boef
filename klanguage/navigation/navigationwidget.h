#ifndef EASY_NAVIGATIONWIDGET_H
#define EASY_NAVIGATIONWIDGET_H

#include <language/duchain/navigation/abstractnavigationwidget.h>
#include <language/util/includeitem.h>

namespace Easy {

/* --------------------------------------------------------------------- */

class EasyNavigationWidget : public KDevelop::AbstractNavigationWidget
{
   public:
       EasyNavigationWidget (KDevelop::DeclarationPointer declaration, KDevelop::TopDUContextPointer topContext, const QString& htmlPrefix = QString(), const QString& htmlSuffix = QString());
       EasyNavigationWidget (const KDevelop::IncludeItem& includeItem, KDevelop::TopDUContextPointer topContext, const QString& htmlPrefix = QString(), const QString& htmlSuffix = QString());

       static QString shortDescription (KDevelop::Declaration* /*declaration*/) { return "<b>Test</b>"; };
       static QString shortDescription (const KDevelop::IncludeItem& /*includeItem*/) { return "<b>Test</b>"; };
};

/* --------------------------------------------------------------------- */

} // end of namespace

#endif // EASY_NAVIGATIONWIDGET_H
