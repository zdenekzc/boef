
/* html.h */

#ifndef HTML_H
#define HTML_H

#ifdef USE_WEB_KIT
   #include <QWebView>
#endif

#ifdef USE_WEB_ENGINE
   #include <QWebEngineView>
#endif

#include <QVBoxLayout>
#include <QToolBar>
#include <QStatusBar>
#include <QLineEdit>

#include "inf.h"

// NO OPEN_NAMESPACE

/* ---------------------------------------------------------------------- */

class HtmlView : public QWidget
{
   Q_OBJECT
   public:
      HtmlView (QWidget * parent, QStatusBar * statusbar_param);
      void load(QUrl url);

    private slots:
       void adjustLocation ();
       void changeLocation ();
       void setProgress (int p);

    private:
       #ifdef USE_WEB_KIT
          QWebView * view;
       #else
          #ifdef USE_WEB_ENGINE
             QWebEngineView * view;
          #endif
       #endif
       QVBoxLayout * layout;
       QToolBar * toolbar;
       QLineEdit * locationEdit;
       QStatusBar * statusbar;
};

/* ---------------------------------------------------------------------- */

// NO CLOSE_NAMESPACE

#endif // HTML_H
