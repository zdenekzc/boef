
/* connect.h */

#ifndef CONNECT_H
#define CONNECT_H

#include <interfaces/iplugin.h>
#include <interfaces/iuicontroller.h>
#include <language/duchain/ducontext.h>
#include <language/duchain/duchainpointer.h>
#include <language/duchain/classfunctiondeclaration.h>

#include <QWidget>
#include <QAction>
// #include <QTreeView>
#include <QTreeWidget>
#include <QTextEdit>
#include <QUrl>

#include <language/duchain/classfunctiondeclaration.h>

/* ----------------------------------------------------------------------- */

namespace ConnectModule
{

class ConnectPlugin;

/* ----------------------------------------------------------------------- */

enum ConnectKind
{
    UnknownNode,
    WidgetNode,
    ClassNode,
    FieldNode,
    SignalNode
};

class ConnectItem : public QTreeWidgetItem
{
   public:
      ConnectKind kind;
      QString id;
      KDevelop::DUChainPointer <const KDevelop::Declaration> cachedDecl;
      KDevelop::DUChainPointer <const KDevelop::Declaration> cachedTarget;
      KDevelop::DUContextPointer cachedContext;
      ConnectItem * init;

      QObject * obj;

      ConnectItem ();
};

/* ---------------------------------------------------------------------- */

class Receiver : public QObject
{
   Q_OBJECT
   Q_CLASSINFO ("D-Bus Interface", "org.example.ReceiverInterface")

   public:
      explicit Receiver (QWidget * parent, QTextEdit * info_param);
      ~Receiver();

   public slots:
       Q_SCRIPTABLE void hello (QString s);
       Q_SCRIPTABLE void navigateToSlot (const QString & objectName, const QString & signalSignature, const QStringList & parameterNames);

   private:
      QTextEdit * info;
};

/* ----------------------------------------------------------------------- */

class ConnectWidget : public QWidget
{
   // Q_OBJECT

   public:
      ConnectWidget (QWidget* parent);
      virtual ~ConnectWidget ();
      // virtual void contextMenuEvent (QContextMenuEvent* e);

   // private Q_SLOTS:
   private:
      void documentActivated (KDevelop::IDocument * doc);
      void documentClosed (KDevelop::IDocument * doc);

      void treeDoubleClick (QTreeWidgetItem * tree_item, int column);
      void customContextMenuRequested (const QPoint & pos);
      void editSlots ();

      void show_designer ();
      void show_ui ();

   private:
      void editSlot ();

      void showSignal (QTreeWidgetItem * branch, const KDevelop::Declaration * decl);
      void showSignals (QTreeWidgetItem * branch, const KDevelop::Declaration * cls_decl);
      void showDeclDialog (const KDevelop::Declaration * cls_decl);

      void showItem (QTreeWidgetItem * branch, const KDevelop::Declaration * decl);
      void showDecl (QTreeWidgetItem * branch, const KDevelop::Declaration * decl, bool nested = false);

      void showWidget (ConnectItem * above, QObject * obj);
      void showWidgetDialog (QObject * obj);

   public:
      void display ();
      void navigateToSourceSlot (const QString & objectName,
                                 const QString & signalSignature,
                                 const QStringList & parameterNames);

   private:
      KDevelop::IDocument * m_doc;
      KDevelop::TopDUContext * m_topContext;
      QUrl m_uiUrl;

      QPushButton * m_designer_btn;
      QPushButton * m_ui_btn;

      QTreeWidget * m_tree;

      QTextEdit * m_info;

      QMap <QString, QWidget*> m_widgets;

      QAction * m_editSlotsAction;
      ConnectItem * m_contextMenuParam;

      // KDevelop::TopDUContext* m_topContext;
};

/* ----------------------------------------------------------------------- */

class ConnectFactory: public KDevelop::IToolViewFactory
{
   public:
      ConnectFactory (ConnectPlugin * plugin) : m_plugin (plugin), m_widget (NULL) {}

      virtual QWidget* create (QWidget *parent = 0) override
      {
         m_widget = new ConnectWidget (parent);
         return m_widget;
      }

      virtual Qt::DockWidgetArea defaultPosition () const override
      {
         return Qt::LeftDockWidgetArea;
      }

      virtual QString id() const override
      {
         return "org.kdevelop.KConnect";
      }

   private:
      ConnectPlugin * m_plugin;

   public:
      ConnectWidget * m_widget;
};

/* ----------------------------------------------------------------------- */

class ConnectPlugin : public KDevelop::IPlugin
{
   Q_OBJECT

   public:
       ConnectPlugin (QObject *parent, const KPluginMetaData & metaData,
                      const QVariantList & args = QVariantList ());
       virtual ~ ConnectPlugin ();

       virtual void unload ();

   // private Q_SLOTS:
   private :
      void run ();

   public:

   private:

      KDevelop::IToolViewFactory * m_view_factory;
};

/* ----------------------------------------------------------------------- */

// K_PLUGIN_FACTORY_WITH_JSON (MyPluginFactory, "kconnect.json", registerPlugin <ConnectPlugin>(); )

/* ----------------------------------------------------------------------- */

} // end of namespace

#endif // CONNECT_H
