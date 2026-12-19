#ifndef QEDIT_FILEDIALOG_H
#define QEDIT_FILEDIALOG_H

/* The name of a file to open or to save. With a Qt without QFileDialog (QT_NO_FILEDIALOG: Qt
   4.4.3 configured without threads - qt4-x11/config/qconfig.h - has no QFileSystemModel, which
   the dialog needs) the name is typed into an input dialog. */

#include <QString>
#include <QWidget>

#ifndef QT_NO_FILEDIALOG
   #include <QFileDialog>
#else
   #include <QInputDialog>
   #include <QLineEdit>
#endif

static inline QString askOpenFileName (QWidget * parent, const QString & caption, const QString & dir = QString ())
{
   #ifndef QT_NO_FILEDIALOG
      return QFileDialog::getOpenFileName (parent, caption, dir);
   #else
      return QInputDialog::getText (parent, caption, "File name:", QLineEdit::Normal, dir);
   #endif
}

static inline QString askSaveFileName (QWidget * parent, const QString & caption, const QString & dir = QString ())
{
   #ifndef QT_NO_FILEDIALOG
      return QFileDialog::getSaveFileName (parent, caption, dir);
   #else
      return QInputDialog::getText (parent, caption, "File name:", QLineEdit::Normal, dir);
   #endif
}

#endif
