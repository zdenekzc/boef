
/* noteview.h */

#ifndef NOTEVIEW_H
#define NOTEVIEW_H

#include <interfaces/iuicontroller.h>
#include <language/duchain/ducontext.h>

#include <QWidget>
#include <QPushButton>
#include <QTreeView>
#include <QTreeWidget>

#include <QIcon>

/* ----------------------------------------------------------------------- */

namespace Easy {

/* ----------------------------------------------------------------------- */

class NoteView : public QWidget
{
   Q_OBJECT

public:
   NoteView (QWidget* parent);
   virtual ~ NoteView ();

   virtual void contextMenuEvent (QContextMenuEvent* e);
   QTreeWidgetItem * show (QTreeWidgetItem * branch, QString text, bool alert = false);

private Q_SLOTS:
   void click ();
   void treeDoubleClick (QTreeWidgetItem* item, int column);

private:
   QTreeWidget * m_tree;
   QPushButton * m_button;
   QAction * m_action;
   QIcon m_info_icon;
   QIcon m_error_icon;
};

/* ----------------------------------------------------------------------- */

class NoteViewFactory: public KDevelop::IToolViewFactory
{
public:
   virtual QWidget* create (QWidget *parent = 0)
   {
       m_widget = new NoteView (parent);
       return m_widget;
   }

   virtual Qt::DockWidgetArea defaultPosition () const
   {
       return Qt::BottomDockWidgetArea;
   }

   virtual QString id () const
   {
       return "org.kdevelop.Easy.NoteView";
   }

private:
   NoteView * m_widget;

public:
   NoteViewFactory () : m_widget (NULL) { }
};

/* ----------------------------------------------------------------------- */

} // end of namespace

#endif // NOTEVIEW_H
