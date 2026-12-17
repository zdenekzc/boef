#ifndef PASCAL_CLASS_VIEW_H
#define PASCAL_CLASS_VIEW_H

#include <QGraphicsView>
#include <QMap>
#include <QUrl>

#include <interfaces/iuicontroller.h>
#include <language/duchain/duchainpointer.h>

#include "area.h"

namespace KDevelop
{
class ClassDeclaration;
class Declaration;
class DUContext;
class IDocument;
class TopDUContext;
}

namespace Pascal
{

class PascalClassView : public QGraphicsView
{
   Q_OBJECT

public:
   explicit PascalClassView (QWidget * parent = nullptr);

public Q_SLOTS:
   void refresh ();

protected:
   void mouseDoubleClickEvent (QMouseEvent * event) override;

private:
   struct ClassNode
   {
      Area * area = nullptr;
      Source * source = nullptr;
      Target * target = nullptr;
   };

   void rebuild (KDevelop::TopDUContext * top);
   void collectClasses (KDevelop::DUContext * context,
                        QList<KDevelop::ClassDeclaration *> & classes);
   void addClass (KDevelop::ClassDeclaration * declaration, int index);
   void addMember (Area * parent, KDevelop::Declaration * declaration, int index);
   void setDeclarationData (Area * area, KDevelop::Declaration * declaration);
   void openDeclaration (QGraphicsItem * item);
   void updateConnections ();

   QGraphicsScene * m_scene;
   Area * m_plane;
   QList<Connection *> m_connections;
   QMap<QString, ClassNode> m_classes;
   QUrl m_documentUrl;
   bool m_updating;
};

class PascalClassViewFactory : public KDevelop::IToolViewFactory
{
public:
   QWidget * create (QWidget * parent = nullptr) override;
   Qt::DockWidgetArea defaultPosition () const override;
   QString id () const override;
};

} // namespace Pascal

#endif // PASCAL_CLASS_VIEW_H
