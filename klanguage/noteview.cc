
/* noteview.cc */

#include "noteview.h"
#include "note.h"

#include <QLabel>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QHeaderView>
#include <QMenu>
#include <QIcon>
#include <QAction>

#include <KLocalizedString>
// #include <KIconLoader>

#include <ktexteditor/document.h>

#include <interfaces/icore.h>
#include <interfaces/idocumentcontroller.h>

#include <iostream>

#include "noteview.h"

/* ----------------------------------------------------------------------- */

namespace Easy {

using namespace KDevelop;

static NoteView * g_note = NULL;
static QTreeWidgetItem * g_current = NULL;

/* ----------------------------------------------------------------------- */

NoteView::NoteView(QWidget* parent) :
   QWidget (parent),
   m_tree (NULL),
   m_button (NULL),
   m_info_icon (),
   m_error_icon ()
{
   setObjectName("NoteView Tree");
   setWindowTitle(i18n("NoteView"));
   setWindowIcon(QIcon ("folder-green"));

   m_tree = new QTreeWidget (this);
   // m_tree->header()->setResizeMode(0, QHeaderView::ResizeToContents);
   // m_tree->header()->setStretchLastSection(false);

   m_button = new QPushButton ("Click", this);
   connect (m_button, SIGNAL (clicked ()), this, SLOT (click ()));

   QVBoxLayout* vbox = new QVBoxLayout(this);
   vbox->setMargin(0);
   vbox->addWidget (m_button);
   vbox->addWidget(m_tree);
   setLayout( vbox );

   setWhatsThis( i18n( "NoteView" ) );

   /*
   connect (m_tree,
            SIGNAL(itemDoubleClicked(QTreeWidgetItem*,int)),
            this,
            SLOT(treeDoubleClick(QTreeWidgetItem*,int)));
   */

   m_info_icon = QIcon::fromTheme ("info");
   m_error_icon = QIcon::fromTheme ("emblem-important");

   m_action = new QAction (this);
   m_action->setText (i18n ("Action Click"));
   connect (m_action, SIGNAL (triggered (bool)), this, SLOT (click ()));

   g_note = this;
   g_current = NULL;

   #if 0
   trace_open ("branch");
   trace ("sub item");
   trace_close ();
   trace ("next item");
   trace_top ("top level item");
   #endif
}

NoteView::~NoteView()
{
   g_note = NULL;
   g_current = NULL;
}

/* ----------------------------------------------------------------------- */

void NoteView::contextMenuEvent (QContextMenuEvent* e)
{
   QMenu *menu = new QMenu (this);

   // Context* c;
   // QList<ContextMenuExtension> extensions = ICore::self()->pluginController()->queryPluginsForContextMenuExtensions( c );
   // ContextMenuExtension::populateMenu(menu, extensions);

   menu->addAction (m_action);

   if (!menu->actions().isEmpty())
     menu->exec(QCursor::pos());
}

void NoteView::click ()
{
    note_top ("Click");
}

void NoteView::treeDoubleClick (QTreeWidgetItem* item, int column)
{
    note ("Tree double click");
}

/* ----------------------------------------------------------------------- */

QTreeWidgetItem * NoteView::show (QTreeWidgetItem * branch, QString text, bool alert)
{
   QTreeWidgetItem * item;
   if (branch == NULL)
   {
      item = new QTreeWidgetItem ();
      m_tree->addTopLevelItem (item);
   }
   else
   {
      item = new QTreeWidgetItem (branch);
   }

   item->setText (0, text);

   if (alert)
      item->setIcon (0, m_error_icon);
   else
      item->setIcon (0, m_info_icon);

   // item->setToolTip (0, decl->toString());

   return item;
}

/* ----------------------------------------------------------------------- */

void note_open (QString text)
{
   if (g_note != NULL)
      g_current = g_note->show (g_current, text);
}

void note_close ()
{
   if (g_current != NULL)
      g_current = g_current->parent ();
}

void note (QString text)
{
   if (g_note != NULL)
        g_note->show (g_current, text);
}

void note_top (QString text)
{
   if (g_note != NULL)
        g_note->show (NULL, text, true);
}

void note_restart (QString text)
{
   g_current = NULL;
   note_open (text);
}

/* ----------------------------------------------------------------------- */

#ifndef NOTEVIEW

void note_open (QString text) { }
void note_close () { }

void note (QString text) { }

void note_top (QString text) { }

void note_restart (QString text) { }

#endif

} // end of namespace
