#ifndef UI_VIEW_H
#define UI_VIEW_H

#include <QWidget>
#include <QTreeWidget>

#include "inf.h"

OPEN_NAMESPACE

/* ---------------------------------------------------------------------- */

QWidget * load_ui (QString fileName);
QWidget * load_form (QString fileName);

/* ---------------------------------------------------------------------- */

CLOSE_NAMESPACE

#endif // UI_VIEW_H
