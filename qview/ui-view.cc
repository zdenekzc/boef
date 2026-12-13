
/* ui-view.cc */

#include "ui-view.h"
#include "tree.h"

#include <QFile>

#ifdef USE_UI_LOADER
   #include <QUiLoader>
#endif

#ifdef USE_FORM_BUILDER
   #include <QFormBuilder>
#endif


OPEN_NAMESPACE

/* ---------------------------------------------------------------------- */

#if USE_UI_LOADER
QWidget * load_ui (QString fileName)
{
   QUiLoader loader;
   QFile file (fileName);
   file.open (QFile::ReadOnly);
   QWidget * widget = loader.load (&file);
   file.close();
   return widget;
}
#endif

/* ---------------------------------------------------------------------- */

#if USE_FORM_BUILDER
QWidget * load_form (QString fileName)
{
   QFormBuilder loader;
   QFile file (fileName);
   file.open (QFile::ReadOnly);
   QWidget * widget = loader.load (&file);
   file.close();
   return widget;
}
#endif

/* ---------------------------------------------------------------------- */

CLOSE_NAMESPACE

// kate: indent-width 1; show-tabs true; replace-tabs true; remove-trailing-spaces all
