
/* connect.cc */

#include "connect.h"
#include "slotnavigation.h"

#include <QPushButton>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QHeaderView>
#include <QSplitter>
#include <QListWidget>
#include <QMenu>

#include <QMetaMethod>

#include <QProcess>
#include <QStandardPaths>
#include <QTimer>

// #include <QUiLoader>
#include <QFormBuilder>

#include <QDBusConnection>
#include <QDBusError>

#include <KLocalizedString>

#include <KXmlGuiWindow>
#include <KPluginFactory>
#include <KStandardAction>
#include <KActionCollection>
#include <KTextEditor/Document>

#include <interfaces/icore.h>
#include <interfaces/idocumentcontroller.h>

#include <language/duchain/declaration.h>
#include <language/duchain/duchainutils.h>
#include <language/duchain/duchainlock.h>
#include <language/duchain/duchain.h>

#include <language/duchain/abstractfunctiondeclaration.h>

#include <language/duchain/types/pointertype.h>
#include <language/duchain/types/structuretype.h>

/* ----------------------------------------------------------------------- */

namespace ConnectModule
{

/* ----------------------------------------------------------------------- */

K_PLUGIN_FACTORY_WITH_JSON (MyPluginFactory, "kconnect.json", registerPlugin <ConnectPlugin>(); )

/* ----------------------------------------------------------------------- */

ConnectPlugin::ConnectPlugin (QObject *parent, const KPluginMetaData & metaData,
                              const QVariantList & args) :
   KDevelop::IPlugin ("kconnect", parent, metaData),
   m_view_factory (NULL)
{
   Q_UNUSED (args)

   std::cout << std::endl;
   std::cout << " **** KCONNECT INIT **** " << std::endl;
   std::cout << std::endl;

   qDebug () << " ---- KCONNECT INIT ---- ";

   setXMLFile ("kconnect.rc");

   m_view_factory = new ConnectFactory (this);
   core()->uiController()->addToolView (i18n ("KConnect"), m_view_factory,
                                        KDevelop::IUiController::CreateAndRaise);

   KActionCollection * actions = actionCollection ();

   QAction * action = actions->addAction ("kconnect_run");
   action->setText (i18n ("Connect Plugin"));
   connect (action, &QAction::triggered, this,  &ConnectPlugin::run);

   QTimer::singleShot (0, this, [this] () {
      core()->uiController()->findToolView (i18n ("KConnect"), m_view_factory,
                                            KDevelop::IUiController::CreateAndRaise);
   });
}

ConnectPlugin::~ConnectPlugin()
{
}

void ConnectPlugin::unload()
{
   core()->uiController()->removeToolView (m_view_factory);
}

void ConnectPlugin::run ()
{
   std::cout << std::endl;
   std::cout << " **** KCONNECT RUN **** " << std::endl;
   std::cout << std::endl;

   qDebug () << " ---- KCONNECT RUN ---- ";
}

/* ----------------------------------------------------------------------- */

ConnectWidget::ConnectWidget (QWidget* parent) :
   QWidget (parent),
   m_doc (NULL),
   m_designer_btn (NULL),
   m_ui_btn (NULL),
   m_tree (NULL),
   m_editSlotsAction (NULL),
   m_contextMenuParam (NULL),
   m_topContext (NULL)
{
   setObjectName ("ConnectView");
   setWindowTitle (i18n ("Connect"));
   setWindowIcon (QIcon ("folder-orange"));
   setWhatsThis (i18n ("Connect"));

   m_tree = new QTreeWidget (this);
   // m_tree->header()->setResizeMode (0, QHeaderView::ResizeToContents);
   // m_tree->header()->setStretchLastSection (false);
   m_tree->header()->hide();
   m_tree->setIndentation(10);

   QHBoxLayout * hbox = new QHBoxLayout;

   m_designer_btn = new QPushButton (this);
   m_designer_btn->setText ("Qt Designer");
   m_designer_btn->setEnabled (false);
   connect (m_designer_btn, &QPushButton::clicked, this, &ConnectWidget::show_designer);
   hbox->addWidget (m_designer_btn);

   m_ui_btn = new QPushButton (this);
   m_ui_btn->setText ("Load UI");
   m_ui_btn->setEnabled (false);
   connect (m_ui_btn, &QPushButton::clicked, this, &ConnectWidget::show_ui);
   hbox->addWidget (m_ui_btn);

   m_info = new QTextEdit (this);

   QSplitter * splitter = new QSplitter;
   splitter->setOrientation (Qt::Vertical);
   splitter->addWidget (m_tree);
   splitter->addWidget (m_info);
   splitter->setStretchFactor (0, 2);
   splitter->setStretchFactor (1, 1);

   QVBoxLayout * vbox = new QVBoxLayout;
   vbox->setContentsMargins (0, 0, 0, 0);
   vbox->addLayout (hbox);
   vbox->addWidget (splitter);
   setLayout (vbox);

   connect (KDevelop::ICore::self()->documentController(),
            &KDevelop::IDocumentController::documentClosed,
            this,
            &ConnectWidget::documentClosed);

   connect (KDevelop::ICore::self()->documentController(),
            &KDevelop::IDocumentController::documentActivated,
            this,
            &ConnectWidget::documentActivated);

   connect (m_tree,
            QOverload<QTreeWidgetItem *, int>::of (&QTreeWidget::itemDoubleClicked),
            this,
            QOverload<QTreeWidgetItem *, int>::of (&ConnectWidget::treeDoubleClick));

   connect (m_tree,
            &QTreeWidget::customContextMenuRequested,
            this,
            &ConnectWidget::customContextMenuRequested);

   m_tree->setContextMenuPolicy (Qt::CustomContextMenu);

   m_editSlotsAction = new QAction (this);
   m_editSlotsAction->setText (i18n ("Edit Slots"));
   m_editSlotsAction->setIcon (QIcon ("slot"));
   connect (m_editSlotsAction, &QAction::triggered, this, &ConnectWidget::editSlots);

   new Receiver (this, m_info);
   display();
}

ConnectWidget::~ConnectWidget()
{
}

/* ----------------------------------------------------------------------- */

ConnectItem::ConnectItem () :
   kind (UnknownNode),
   init (NULL),
   obj (NULL)
   // range (KTextEditor::Range::invalid ())
{
}

/* ----------------------------------------------------------------------- */

/*
void addNote (ConnectItem * branch, QString txt)
{
   QTreeWidgetItem * node = new QTreeWidgetItem;
   node->setText (0, txt);
   branch->addChild (node);
}

void addNote (QTreeWidget * tree, QString txt)
{
   QTreeWidgetItem * node = new QTreeWidgetItem;
   node->setText (0, txt);
   tree->addTopLevelItem (node);
}
*/

/* ----------------------------------------------------------------------- */

void ConnectWidget::treeDoubleClick (QTreeWidgetItem* tree_item, int column)
{
   ConnectItem * item = dynamic_cast <ConnectItem *> (tree_item);
   if (item != NULL)
   {
      // KTextEditor::Range r = item->range;
      // if (r.isValid ())
      //    KDevelop::ICore::self()->documentController()->openDocument (m_doc, r);
   }

   #if 0
   if (item != NULL && item->kind == SignalNode)
      editSlot ();
   #endif
}
/*
void ConnectWidget::contextMenuEvent (QContextMenuEvent* e)
// tree context menu with "Edit Slots" item
{
   QMenu * menu = new QMenu (this);

   ConnectItem * item = dynamic_cast <ConnectItem *> (m_tree->currentItem ());

   if (item != NULL)
   {
      m_contextMenuParam = item->obj; // class variable with selected item
      menu->addAction (m_editSlotsAction);
   }

   if (!menu->actions().isEmpty())
      menu->exec (QCursor::pos());
}
*/

void ConnectWidget::customContextMenuRequested (const QPoint & pos)
// tree context menu with "Edit Slots" item
{
   QMenu * menu = new QMenu (this);

   ConnectItem * item = dynamic_cast <ConnectItem *> (m_tree->currentItem ());

   if (item != NULL)
   {
      m_contextMenuParam = item; // class variable with selected item
      menu->addAction (m_editSlotsAction);
   }

   if (!menu->actions().isEmpty())
      menu->exec (m_tree->mapToGlobal(pos));
}

void ConnectWidget::editSlots ()
// dialog with list of signals
{
   if (m_contextMenuParam != NULL)
   {
      if (m_contextMenuParam->kind == WidgetNode)
      {
         QObject * obj = m_contextMenuParam->obj;
         if (obj != NULL)
         {
             showWidgetDialog (obj);
         }
      }
      if (m_contextMenuParam->kind == FieldNode)
      {
         const KDevelop::Declaration * decl = m_contextMenuParam->cachedTarget.data();
         if (decl != NULL)
         {
             showDeclDialog (decl);
         }
      }
   }
}

/* ----------------------------------------------------------------------- */

void ConnectWidget::showSignal (QTreeWidgetItem * branch, const KDevelop::Declaration * decl)
{
   const KDevelop::ClassFunctionDeclaration * func = dynamic_cast <const KDevelop::ClassFunctionDeclaration*> (decl);
   if (func != NULL && func->isSignal ())
   {
      ConnectItem * item = new ConnectItem ();
      item->kind = SignalNode;
      item->id = decl->identifier().toString();
      item->cachedDecl = decl;
      branch->addChild (item);

      item->setIcon (0, KDevelop::DUChainUtils::iconForDeclaration (decl));
      item->setText (0, decl->toString());
   }
}

void ConnectWidget::showSignals (QTreeWidgetItem * branch, const KDevelop::Declaration * cls_decl)
{
   // show signals from class and base classes

   KDevelop::DUContext * cls_context = cls_decl->internalContext ();
   if (cls_context != NULL)
   {

      QVector <KDevelop::Declaration*> list = cls_context->localDeclarations ();
      foreach (const KDevelop::Declaration * sub, list)
      {
         showSignal (branch, sub);
      }

      foreach (const KDevelop::DUContext::Import & import, cls_context->importedParentContexts())
      {
         KDevelop::DUContext* baseContext = import.context (m_topContext);
         if (baseContext && baseContext->type() == KDevelop::DUContext::Class)
         {
            KDevelop::Declaration * baseClassDeclaration = baseContext->owner();
            if (baseClassDeclaration)
            {
               // Add the base class
               showSignals (branch, baseClassDeclaration);
            }
         }
      }
   }
}

/* ----------------------------------------------------------------------- */

void ConnectWidget::showDeclDialog (const KDevelop::Declaration * cls_decl)
{
   QDialog * dlg = new QDialog (this);
   // dlg->setWindowTitle (obj->objectName() + " : " +  obj->metaObject()->className());

   QVBoxLayout * layout = new QVBoxLayout (dlg);
   QTreeWidget * t = new QTreeWidget (dlg);
   layout->addWidget (t);

   showSignals (t->invisibleRootItem (), cls_decl);

   dlg->show ();
}

/* ----------------------------------------------------------------------- */

void ConnectWidget::showItem (QTreeWidgetItem * branch, const KDevelop::Declaration * decl)
{
   // show member declarations which are pointers to classes
   if (decl != NULL)
   {
      QString id = decl->identifier().toString();
      QString txt = "";
      KDevelop::AbstractType::Ptr type = decl->abstractType();
      if (type)
      {
         KDevelop::PointerType::Ptr ptr_type = type.dynamicCast<KDevelop::PointerType>();
         if (ptr_type)
         {
            KDevelop::AbstractType::Ptr base_type = ptr_type->baseType();
            if (base_type)
            {
               KDevelop::StructureType::Ptr cls_type = base_type.dynamicCast<KDevelop::StructureType>();
               if (cls_type)
               {
                  txt = " : pointer to " + cls_type->toString ();
                  KDevelop::Declaration * cls_decl = cls_type->declaration (m_topContext);

                  if (cls_decl)
                  {
                     ConnectItem * item = new ConnectItem ();
                     item->kind = FieldNode;
                     item->id = id;
                     item->cachedDecl = decl;
                     item->cachedTarget = cls_decl;
                     branch->addChild (item);

                     item->setIcon (0, KDevelop::DUChainUtils::iconForDeclaration (decl));
                     item->setText (0, id + txt);
                     item->setToolTip (0, decl->comment());

                     // showSignals (item, cls_decl);
                  }
               }
            }
         }
      }
   }
}

void ConnectWidget::showDecl (QTreeWidgetItem * branch,
                              const KDevelop::Declaration * decl,
                              bool nested)
{
   if (decl != NULL)
   {
      ConnectItem * item = new ConnectItem ();
      if (branch == NULL)
         m_tree->addTopLevelItem (item);
      else
         branch->addChild (item);

      item->setIcon (0, KDevelop::DUChainUtils::iconForDeclaration (decl));
      item->setText (0, decl->toString());
      // item->setToolTip (0, decl->comment());

      // from kdevplatform/plugins/classbrowser/classmodelnode.cpp, ClassNode::updateClassDeclarations()

      KDevelop::DUContext * context = decl->internalContext ();

      // const KDevelop::AbstractFunctionDeclaration * func = dynamic_cast < const KDevelop::AbstractFunctionDeclaration * > (decl);
      // if (func != NULL)
      //    context = func->internalFunctionContext ();

      if (context != NULL)
      {
         KDevelop::DUContext::ContextType type = context->type ();

         if (type == KDevelop::DUContext::Class)
         {
            item->kind = ClassNode;
            item->id = decl->identifier().toString(); // !?
            item->cachedDecl = decl;


            // from kdevplatform/plugins/classbrowser/classmodelnode.cpp, BaseClassesFolderNode::populateNode()

            foreach (const KDevelop::DUContext::Import & import, context->importedParentContexts())
            {
               KDevelop::DUContext* baseContext = import.context (decl->topContext());
               if (baseContext && baseContext->type() == KDevelop::DUContext::Class)
               {
                  KDevelop::Declaration * baseClassDeclaration = baseContext->owner();
                  if (baseClassDeclaration)
                  {
                     // Add the base class.
                     showDecl (item, baseClassDeclaration, true);
                  }
               }
            }

            // member declarations after base classes

            QVector <KDevelop::Declaration*> list = context->localDeclarations ();
            foreach (const KDevelop::Declaration * sub, list)
            {
               showItem (item, sub);
            }

         }

         if (type == KDevelop::DUContext::Global ||
             type == KDevelop::DUContext::Namespace)
         {
            for (KDevelop::DUContext * child : context->childContexts())
               showDecl (item, child->owner());
         }
      }
   }
}

/* ----------------------------------------------------------------------- */

void ConnectWidget::editSlot ()
{
   ConnectItem * item = dynamic_cast <ConnectItem *> (m_tree->currentItem ());
   if (item != NULL)
   {
      bool ok = false;
      ConnectItem * cls = NULL;
      ConnectItem * field = NULL;
      ConnectItem * signal = NULL;

      signal = item;
      if (signal != NULL && signal->kind == SignalNode)
      {
          field = dynamic_cast <ConnectItem *> (signal->parent());
          if (field != NULL && field->kind == FieldNode)
          {
              cls = dynamic_cast <ConnectItem *> (field->parent());
              if (cls != NULL && cls->kind == ClassNode)
              {
                 ok = true;
              }
          }
      }

      if (ok)
      {
         QString eol = "\n";
         QString method = "on_" + field->id + "_" + signal->id;
         QString text = "void " + cls->id + "::" + method + " ()" + eol +
                        "{" + eol +
                        "}" + eol;

         KTextEditor::Document * document = m_doc->textDocument();
         KTextEditor::Cursor cursor = document->documentEnd();
         document->insertText (cursor, text);

         const KDevelop::Declaration * decl = cls->cachedDecl.data();
         if (decl != NULL)
         {
            KDevelop::DUContext * context = decl->internalContext ();
            KDevelop::RangeInRevision r = context->range();
            KTextEditor::Range t = context->transformFromLocalRevision (r);
            KTextEditor::Cursor c = t.end ();
            c.setColumn (c.column() - 1);
            QString text = "void " + method + " ();" + eol ;
            document->insertText (c, text);
         }

         ConnectItem * init = cls->init;
         if (init != NULL)
         {
            KDevelop::DUContext * context = init->cachedContext.data ();
            if (context != NULL)
            {
               KDevelop::RangeInRevision r = context->range();
               KTextEditor::Range t = context->transformFromLocalRevision (r);

               QString text = "connect (" +
                              field->id + ", " +
                              "SIGNAL (" + signal->id + "()), " +
                              "this, " +
                              "SLOT (" + method + "()));" ;

               document->insertText (t.end(), text);
            }
         }
      }
   }
}

/* ----------------------------------------------------------------------- */

void ConnectWidget::show_designer ()
{
   if (m_doc != NULL)
   {
      QString designer = QStandardPaths::findExecutable (QStringLiteral ("designer-qt6"));
      if (designer.isEmpty ())
         designer = QStandardPaths::findExecutable (QStringLiteral ("designer6"));
      if (designer.isEmpty ())
      {
         m_info->append (QStringLiteral ("Qt 6 Designer was not found (designer-qt6 or designer6)."));
         return;
      }

      QStringList args (m_doc->url().path());
      QProcess * proc = new QProcess (this);
      proc->start (designer, args);
   }
}

void ConnectWidget::show_ui ()
{
   if (m_doc != NULL)
   {
      QString path = m_doc->url().path();

      // QUiLoader loader;
      QFormBuilder loader;
      QFile file (path);
      file.open (QFile::ReadOnly);
      QWidget * widget = loader.load (&file, NULL);
      file.close();


      widget->show ();
      m_widgets [path] = widget;
      m_tree->clear ();
      showWidget (NULL, widget);
   }
}

/* ----------------------------------------------------------------------- */

void ConnectWidget::showWidget (ConnectItem * above, QObject * obj)
{

   QString n = obj->objectName ();
   if (n != "" and ! n.startsWith ("qt")) // skip auxiliary objets
   {
      QString s = obj->metaObject()->className ();
      if (n != "")
         s = n + " : " + s;

      ConnectItem * node = new ConnectItem;
      node->kind = WidgetNode;
      node->obj = obj;
      node->setText (0, s);

      if (qobject_cast < QWidget * > (obj) != NULL)
         node->setForeground (0, QColor ("red"));
      else if (qobject_cast < QLayout * > (obj) != NULL)
         node->setForeground (0, QColor ("blue"));

      if (above == NULL)
         m_tree->addTopLevelItem (node);
      else
         above->addChild (node);

      QObjectList list = obj->children();
      if (! list.isEmpty())
         for (int i = 0; i < list.size(); i ++)
            showWidget (node, list[i]);
   }
}

/* ----------------------------------------------------------------------- */

void ConnectWidget::showWidgetDialog (QObject * obj)
{
   QDialog * dlg = new QDialog (this);
   dlg->setWindowTitle (obj->objectName() + " : " +  obj->metaObject()->className());

   QVBoxLayout * layout = new QVBoxLayout (dlg);
   QListWidget * list = new QListWidget (dlg);
   layout->addWidget (list);

   const QMetaObject * cls = obj->metaObject ();
   int cnt = cls->methodCount();

   for (int inx = 0; inx < cnt; inx ++)
   {
      QMetaMethod method = cls->method (inx);
      if (method.methodType() == QMetaMethod::Signal)
      {
         QString name = method.methodSignature();

         QListWidgetItem * node = new QListWidgetItem;
         // node->kind = SignalNode;
         node->setText (name);
         node->setFlags (node->flags () | Qt::ItemIsUserCheckable);
         // node->setForeground (0, QColor ("green"));

         list->addItem(node);
      }
   }

   dlg->show ();
}

/* ----------------------------------------------------------------------- */

void ConnectWidget::display ()
{
   m_tree->clear ();
   m_doc = NULL;
   m_topContext = NULL;
   m_contextMenuParam = NULL;

   KDevelop::DUChainReadLocker lock (KDevelop::DUChain::lock());

   KDevelop::IDocument* doc = KDevelop::ICore::self()->documentController()->activeDocument();
   if (doc)
   {
      m_doc = doc;
      if (doc->textDocument())
      {
         KDevelop::TopDUContext* topContext = KDevelop::DUChainUtils::standardContextForUrl (doc->url());
         if (topContext != NULL)
         {
            m_topContext = topContext;

            foreach (KDevelop::DUContext * child, topContext->childContexts())
               showDecl (NULL, child->owner ());
         }
      }
   }

   lock.unlock ();

   QString path = "";
   QString ext = "";
   if (doc)
   {
      path = doc->url().path();
      QFileInfo info (doc->url().path());
      ext = info.completeSuffix();
   }
   bool enable = (ext == "ui");
   if (enable) m_uiUrl = doc->url ();
   m_designer_btn->setEnabled (enable);
   m_ui_btn->setEnabled (enable);
   if (enable)
   {
      if (m_widgets.contains (path))
         showWidget (NULL, m_widgets [path]);
   }
}

/* ----------------------------------------------------------------------- */

void ConnectWidget::documentActivated (KDevelop::IDocument * doc)
{
   display ();
}

void ConnectWidget::documentClosed (KDevelop::IDocument * doc)
{
   display ();
}

/* ----------------------------------------------------------------------- */

Receiver::Receiver (QWidget * parent, QTextEdit * info_param) :
    QObject (parent),
    info (info_param)
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (! bus.isConnected ())
    {
       info->append ("DBus session bus is not connected: " + bus.lastError ().message ());
    }
    else if (! bus.registerService ("org.example.receiver"))
    {
       info->append ("Cannot register D-Bus service: " + bus.lastError ().message ());
    }
    else if (! bus.registerObject ("/org/example/ReceiverObject", this, QDBusConnection::ExportAllSlots))
    {
       info->append ("Cannot register D-Bus object: " + bus.lastError ().message ());
       bus.unregisterService ("org.example.receiver");
    }
    else
    {
       info->append ("DBus Receiver ready\n");
    }

}

Receiver::~Receiver()
{
    // info->append ("DBus Receiver finished");
    // std::cout << "DBus Receiver finished" << std::endl;
}

void Receiver::hello (QString s)
{
    info->append ("Receiver - method hello : " + s);
}

void ConnectWidget::navigateToSourceSlot (const QString & objectName,
                                          const QString & signalSignature,
                                          const QStringList & parameterNames)
{
   QString message;
   ConnectModule::navigateToSourceSlot (m_uiUrl, objectName, signalSignature,
                                        parameterNames, & message);
   m_info->append (message);
}

/* ----------------------------------------------------------------------- */

void Receiver::navigateToSlot (const QString & objectName, const QString & signalSignature, const QStringList & parameterNames)
{
    info->append ("Receiver - method navigateToSlot (" + objectName + ", " + signalSignature + ", [" + parameterNames.join (",") + "])" );
    if (ConnectWidget * widget = dynamic_cast<ConnectWidget *> (parent ()))
       widget->navigateToSourceSlot (objectName, signalSignature, parameterNames);
}

// dnf install qt5-qdbusviewer
// qdbusviewer-qt5

/* ----------------------------------------------------------------------- */

} // end of namespace

// Qt 6 moc pridava vlastni #include; generovany soubor proto nesmi byt uvnitr jmenneho prostoru.
#include "connect_factory.cpp" // required by K_PLUGIN_FACTORY_WITH_JSON
