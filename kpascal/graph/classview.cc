#include "classview.h"

#include <QBitmap>
#include <QGraphicsTextItem>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QTimer>

#include <interfaces/icore.h>
#include <interfaces/idocument.h>
#include <interfaces/idocumentcontroller.h>
#include <interfaces/ilanguagecontroller.h>
#include <language/backgroundparser/backgroundparser.h>
#include <language/backgroundparser/parsejob.h>

#include <language/duchain/classdeclaration.h>
#include <language/duchain/declaration.h>
#include <language/duchain/duchain.h>
#include <language/duchain/duchainlock.h>
#include <language/duchain/duchainutils.h>
#include <language/duchain/ducontext.h>
#include <language/duchain/topducontext.h>
#include <language/duchain/types/functiontype.h>

#include <iostream>

namespace Pascal
{

PascalClassView::PascalClassView (QWidget * parent) :
   QGraphicsView (parent),
   m_scene (new QGraphicsScene (this)),
   m_plane (nullptr),
   m_updating (false)
{
   if (qEnvironmentVariableIsSet ("KPASCAL_DEBUG"))
      std::cout << "KPascal graph view constructed" << std::endl;
   setScene (m_scene);
   setRenderHint (QPainter::Antialiasing, true);
   setDragMode (QGraphicsView::RubberBandDrag);

   const int size = 16;
   QBitmap texture (size, size);
   texture.clear ();
   QPainter painter (& texture);
   painter.drawLine (0, 0, size - 1, 0);
   painter.drawLine (0, 0, 0, size - 1);
   QBrush background (QColor ("cornflowerblue"));
   background.setTexture (texture);
   m_scene->setBackgroundBrush (background);

   connect (KDevelop::ICore::self ()->documentController (),
            &KDevelop::IDocumentController::documentActivated,
            this, [this] (KDevelop::IDocument *) { refresh (); });
   connect (KDevelop::ICore::self ()->languageController ()->backgroundParser (),
            &KDevelop::BackgroundParser::parseJobFinished,
            this, [this] (KDevelop::ParseJob * job) {
               if (job != nullptr && job->document ().toUrl () == m_documentUrl)
                  QTimer::singleShot (0, this, &PascalClassView::refresh);
            });
   connect (KDevelop::DUChain::self (), &KDevelop::DUChain::updateReady,
            this, [this] (const KDevelop::IndexedString & url,
                          const KDevelop::ReferencedTopDUContext &) {
               if (url.toUrl () == m_documentUrl) refresh ();
            });

   QTimer * connectionTimer = new QTimer (this);
   connect (connectionTimer, &QTimer::timeout, this, &PascalClassView::updateConnections);
   connectionTimer->start (80);
   QTimer::singleShot (0, this, &PascalClassView::refresh);
}

void PascalClassView::refresh ()
{
   if (m_updating) return;
   m_updating = true;

   KDevelop::IDocument * document = KDevelop::ICore::self ()->documentController ()->activeDocument ();
   m_documentUrl = document != nullptr ? document->url () : QUrl ();
   if (qEnvironmentVariableIsSet ("KPASCAL_DEBUG"))
      std::cout << "KPascal graph refresh " << m_documentUrl.toString ().toStdString () << std::endl;

   KDevelop::DUChainReadLocker lock (KDevelop::DUChain::lock ());
   KDevelop::TopDUContext * top = document != nullptr
                                ? KDevelop::DUChainUtils::standardContextForUrl (document->url ())
                                : nullptr;
   rebuild (top);
   lock.unlock ();
   m_updating = false;
}

void PascalClassView::rebuild (KDevelop::TopDUContext * top)
{
   for (Connection * connection : m_connections)
      delete connection;
   m_connections.clear ();
   m_classes.clear ();

   m_scene->clear ();
   m_plane = new Area;
   m_plane->initializeTopLevel ();
   m_scene->addItem (m_plane);

   QList<KDevelop::ClassDeclaration *> classes;
   if (top != nullptr) collectClasses (top, classes);

   if (classes.isEmpty ())
   {
      m_scene->addText (QStringLiteral ("No Pascal class in the current document."));
      m_scene->setSceneRect (0, 0, 420, 120);
      return;
   }

   for (int i = 0; i < classes.size (); ++ i)
      addClass (classes.at (i), i);

   for (KDevelop::ClassDeclaration * declaration : classes)
   {
      if (declaration == nullptr) continue;
      const QString childName = declaration->identifier ().toString ();
      const uint count = declaration->baseClassesSize ();
      const KDevelop::BaseClassInstance * bases = declaration->baseClasses ();
      for (uint i = 0; i < count; ++ i)
      {
         if (bases[i].baseClass.abstractType () == nullptr) continue;
         QString parentName = bases[i].baseClass.abstractType ()->toString ();
         const int scope = parentName.lastIndexOf (QStringLiteral ("::"));
         if (scope >= 0) parentName = parentName.mid (scope + 2);
         if (! m_classes.contains (parentName) || ! m_classes.contains (childName)) continue;

         Connection * connection = new Connection;
         connection->setSource (m_classes[parentName].source);
         connection->setTarget (m_classes[childName].target);
         connection->setPen (QPen (QColor ("#444444"), 2, Qt::DashLine));
         m_scene->addItem (connection);
         m_connections.append (connection);
      }
   }

   updateConnections ();
   const QRectF bounds = m_scene->itemsBoundingRect ().adjusted (-30, -30, 30, 30);
   m_scene->setSceneRect (bounds);
   fitInView (bounds, Qt::KeepAspectRatio);
}

void PascalClassView::collectClasses (KDevelop::DUContext * context,
                                      QList<KDevelop::ClassDeclaration *> & classes)
{
   if (context == nullptr) return;
   const QVector<KDevelop::Declaration *> declarations = context->localDeclarations ();
   for (KDevelop::Declaration * declaration : declarations)
      if (KDevelop::ClassDeclaration * classDeclaration =
             dynamic_cast<KDevelop::ClassDeclaration *> (declaration))
      {
         classes.append (classDeclaration);
      }

   const QVector<KDevelop::DUContext *> children = context->childContexts ();
   for (KDevelop::DUContext * child : children)
      collectClasses (child, classes);
}

void PascalClassView::addClass (KDevelop::ClassDeclaration * declaration, int index)
{
   if (declaration == nullptr) return;
   const QString name = declaration->identifier ().toString ();
   KDevelop::DUContext * internal = declaration->internalContext ();
   const QVector<KDevelop::Declaration *> members = internal != nullptr
                                                   ? internal->localDeclarations ()
                                                   : QVector<KDevelop::Declaration *> ();

   const int width = 280;
   const int height = qMax (110, 52 + members.size () * 28);
   const int x = 30 + (index % 3) * 340;
   const int y = 30 + (index / 3) * 300;

   Area * area = new Area;
   area->setRect (0, 0, width, height);
   area->setPos (x, y);
   area->setPen (QPen (QColor ("#245a91"), 2));
   area->setBrush (QColor ("#e8f2ff"));
   area->setToolTip (name);
   setDeclarationData (area, declaration);
   m_plane->addArea (area);

   QGraphicsTextItem * title = new QGraphicsTextItem (name, area);
   title->setPos (10, 7);
   QFont font = title->font ();
   font.setBold (true);
   font.setPointSizeF (font.pointSizeF () + 1);
   title->setFont (font);

   for (int i = 0; i < members.size (); ++ i)
      addMember (area, members.at (i), i);

   Source * source = new Source;
   source->setPos (width - 5, 22);
   area->addSource (source);

   Target * target = new Target;
   target->setPos (-5, 22);
   area->addTarget (target);

   m_classes.insert (name, {area, source, target});
   if (qEnvironmentVariableIsSet ("KPASCAL_DEBUG"))
      std::cout << "KPascal graph class " << name.toStdString () << std::endl;
}

void PascalClassView::addMember (Area * parent, KDevelop::Declaration * declaration, int index)
{
   if (parent == nullptr || declaration == nullptr) return;
   const bool function = declaration->isFunctionDeclaration ();

   QString text = declaration->identifier ().toString ();
   if (KDevelop::ClassMemberDeclaration * member =
          dynamic_cast<KDevelop::ClassMemberDeclaration *> (declaration))
   {
      switch (member->accessPolicy ())
      {
         case KDevelop::Declaration::Private: text.prepend (QLatin1Char ('-')); break;
         case KDevelop::Declaration::Protected: text.prepend (QLatin1Char ('#')); break;
         default: text.prepend (QLatin1Char ('+')); break;
      }
   }

   QString returnType;
   if (function)
   {
      if (KDevelop::FunctionType::Ptr type = declaration->type<KDevelop::FunctionType> ())
      {
         text += type->partToString (KDevelop::FunctionType::SignatureArguments);
         if (type->returnType () != nullptr && type->returnType ()->toString () != QStringLiteral ("void"))
            returnType = type->returnType ()->toString ();
      }
   }
   else if (declaration->abstractType () != nullptr)
   {
      returnType = declaration->abstractType ()->toString ();
   }
   if (! returnType.isEmpty ()) text += QStringLiteral (" : ") + returnType;

   Area * item = new Area;
   item->setRect (0, 0, 258, 23);
   item->setPos (10, 40 + index * 28);
   item->setPen (QPen (function ? QColor ("#3b7d44") : QColor ("#9a6a18")));
   item->setBrush (function ? QColor ("#e3f4df") : QColor ("#fff1c9"));
   item->setToolTip (text);
   setDeclarationData (item, declaration);
   parent->addArea (item);

   QGraphicsTextItem * label = new QGraphicsTextItem (text, item);
   label->setPos (5, 2);
   label->setTextWidth (248);
   QFont font = label->font ();
   font.setPointSizeF (font.pointSizeF () - 1);
   label->setFont (font);

   if (qEnvironmentVariableIsSet ("KPASCAL_DEBUG"))
      std::cout << "KPascal graph member " << text.toStdString () << std::endl;
}

void PascalClassView::setDeclarationData (Area * area, KDevelop::Declaration * declaration)
{
   if (area == nullptr || declaration == nullptr) return;
   const KTextEditor::Cursor cursor = declaration->transformFromLocalRevision (declaration->range ()).start ();
   area->setData (0, declaration->url ().toUrl ());
   area->setData (1, cursor.line ());
   area->setData (2, cursor.column ());
}

void PascalClassView::openDeclaration (QGraphicsItem * item)
{
   while (item != nullptr && item->data (0).isNull ())
      item = item->parentItem ();
   if (item == nullptr) return;

   const QUrl url = item->data (0).toUrl ();
   if (! url.isValid ()) return;
   KDevelop::ICore::self ()->documentController ()->openDocument (
      url, KTextEditor::Cursor (item->data (1).toInt (), item->data (2).toInt ()));
}

void PascalClassView::mouseDoubleClickEvent (QMouseEvent * event)
{
   openDeclaration (itemAt (event->pos ()));
   QGraphicsView::mouseDoubleClickEvent (event);
}

void PascalClassView::updateConnections ()
{
   for (Connection * connection : m_connections)
   {
      if (connection == nullptr || connection->getSource () == nullptr ||
          connection->getTarget () == nullptr)
      {
         continue;
      }
      const QPointF source = connection->getSource ()->sceneBoundingRect ().center ();
      const QPointF target = connection->getTarget ()->sceneBoundingRect ().center ();
      connection->setLine (QLineF (source, target));
   }
}

QWidget * PascalClassViewFactory::create (QWidget * parent)
{
   return new PascalClassView (parent);
}

Qt::DockWidgetArea PascalClassViewFactory::defaultPosition () const
{
   return Qt::BottomDockWidgetArea;
}

QString PascalClassViewFactory::id () const
{
   return QStringLiteral ("org.kdevelop.KPascal.Classes");
}

} // namespace Pascal
