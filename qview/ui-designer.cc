
/* ui-designer.c */

#include "ui-designer.h"

OPEN_NAMESPACE

/* ---------------------------------------------------------------------- */

Designer::Designer (QWidget * window) :
   QObject (window),
   core (NULL),
   form (NULL),
   integration (NULL),
   resource_editor (NULL),
   signal_slot_editor (NULL)
{
    // QDesignerComponents::initializeResources();

    core = QDesignerComponents::createFormEditor (window);

    core->setWidgetBox (QDesignerComponents::createWidgetBox (core, window));
    core->setObjectInspector (QDesignerComponents::createObjectInspector (core, window));

    core->setPropertyEditor (QDesignerComponents::createPropertyEditor (core, window));
    core->setActionEditor (QDesignerComponents::createActionEditor (core, window));

    resource_editor = QDesignerComponents::createResourceEditor (core, window);
    signal_slot_editor = QDesignerComponents::createSignalSlotEditor (core, window);

    // create propertyEditor before QDesignerIntegration
    // otherwise changes in propertyEditor are not displayed on designed form

    // create QDesignerIntegration before createFormWindow
    // otherwise propertyEditor and objectInspector are not updated when user selects designed widget

    // integration =  new QDesignerIntegration (core, window);
    integration = new LocalDesignerIntegration (core, window);
    QDesignerIntegration::initializePlugins (core);

    /*
    for (QObject * plugin : QPluginLoader::staticInstances())
    {
       QDesignerFormEditorPluginInterface *fep;
       fep = qobject_cast < QDesignerFormEditorPluginInterface * > (core);
       if (fep != NULL)
           fep->initialize (core);
    }
    */

    form = core->formWindowManager()->createFormWindow();

    core->setTopLevel (window);
    core->formWindowManager()->setActiveFormWindow (form);
}

void Designer::open (QString fileName)
{
   QFile file (fileName);
   file.open (QFile::ReadOnly);
   form->setContents (&file);
}

void Designer::connectNavigation (QObject * target)
{
    connect (integration, SIGNAL(navigateToSlot(QString, QString, QStringList)),
             target, SLOT(navigateToSlot(QString, QString, QStringList)));
}

/* ---------------------------------------------------------------------- */

void displayUiDesigner (WindowIfc * win, QString fileName)
{
   #if 0
   QDesignerComponents::initializeResources();
   #endif

   QDesignerFormEditorInterface* core = QDesignerComponents::createFormEditor (win);

   core->setWidgetBox (QDesignerComponents::createWidgetBox (core, 0));

   core->setPropertyEditor (QDesignerComponents::createPropertyEditor (core, win));
   core->setActionEditor (QDesignerComponents::createActionEditor (core, 0));
   core->setObjectInspector (QDesignerComponents::createObjectInspector (core, 0));

   // create propertyEditor before QDesignerIntegration
   // otherwise changes in propertyEditor are not displayed on designed form

   // create QDesignerIntegration before createFormWindow
   // otherwise propertyEditor and objectInspector are not updated when user selects designed widget

   // new qdesigner_internal::QDesignerIntegration (core, win);
   new LocalDesignerIntegration (core, win);
   QDesignerIntegration::initializePlugins (core);

   QDesignerFormWindowInterface * form = core->formWindowManager()->createFormWindow();

   /* tabs */

   win->addLeftTool (core->objectInspector(), "objects");
   win->addLeftTool (core->widgetBox (), "widgets");

   win->addRightTool (core->propertyEditor (), "properties");
   win->addRightTool (core->actionEditor (), "actions");

   /* open file */

   QFile file (fileName);
   file.open (QFile::ReadOnly);
   form->setContents (&file);

   /* complete */

   core->setTopLevel (win);
   core->formWindowManager()->setActiveFormWindow (form);
   // connect (form, SIGNAL(changed()), win, SLOT(formChanged()));

   win->addTab (form, "");
}

/* ---------------------------------------------------------------------- */

CLOSE_NAMESPACE

// kate: indent-width 1; show-tabs true; replace-tabs true; remove-trailing-spaces all
