
/* ui-designer.h */

#ifndef UI_DESIGNER_H
#define UI_DESIGNER_H

#include <QtDesigner/QtDesigner>
#include <QtDesigner/QDesignerComponents>
#include <QtDesigner/QDesignerIntegration>

#include "ifc.h"

OPEN_NAMESPACE

/* ---------------------------------------------------------------------- */

class LocalDesignerIntegration : public QDesignerIntegration
{
   public:
      explicit LocalDesignerIntegration(QDesignerFormEditorInterface * core, QObject *parent = 0) :
         QDesignerIntegration (core, parent)
      {
         // setSlotNavigationEnabled (true);
         setFeatures (features () | SlotNavigationFeature);
      }
};

/* ---------------------------------------------------------------------- */

class Designer : public QObject
{
   private:
      QDesignerFormEditorInterface * core;
      QDesignerFormWindowInterface * form;
      LocalDesignerIntegration * integration;
      QWidget * resource_editor;
      QWidget * signal_slot_editor;

   public:

      Designer (QWidget * window = 0);

      QWidget * getForm () { return form; }

      QWidget * widgetBox () { return core->widgetBox (); }
      QWidget * objectInspector () { return core->objectInspector (); }

      QWidget * propertyEditor () { return core->propertyEditor(); }
      QWidget * actionEditor () { return core->actionEditor(); }

      QWidget * resourceEditor () { return resource_editor; }
      QWidget * signalSlotEditor () { return signal_slot_editor; }

      void open (QString fileName);
      void connectNavigation (QObject * target);

};

/* ---------------------------------------------------------------------- */

void displayUiDesigner (WindowIfc * win, QString fileName);

/* ---------------------------------------------------------------------- */

CLOSE_NAMESPACE

// kate: indent-width 1; show-tabs true; replace-tabs true; remove-trailing-spaces all

#endif // UI_DESIGNER_H
