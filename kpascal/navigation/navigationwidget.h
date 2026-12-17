#ifndef PASCAL_NAVIGATIONWIDGET_H
#define PASCAL_NAVIGATIONWIDGET_H

#include <language/duchain/navigation/abstractnavigationwidget.h>
#include <language/util/includeitem.h>

namespace Pascal {

/* --------------------------------------------------------------------- */

class PascalNavigationWidget : public KDevelop::AbstractNavigationWidget
{
   public:
       PascalNavigationWidget (KDevelop::DeclarationPointer declaration, KDevelop::TopDUContextPointer topContext, const QString& htmlPrefix = QString(), const QString& htmlSuffix = QString());
       PascalNavigationWidget (const KDevelop::IncludeItem& includeItem, KDevelop::TopDUContextPointer topContext, const QString& htmlPrefix = QString(), const QString& htmlSuffix = QString());

       static QString shortDescription (KDevelop::Declaration* /*declaration*/) { return "<b>Test</b>"; };
       static QString shortDescription (const KDevelop::IncludeItem& /*includeItem*/) { return "<b>Test</b>"; };
};

/* --------------------------------------------------------------------- */

} // end of namespace

#endif // PASCAL_NAVIGATIONWIDGET_H
