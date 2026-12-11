// application.cc - Qt 5 program for cmm/test-qt-run.sh: a small application - main window, menu
// with actions connected to functions of C--, tree of items, a widget of C-- derived from QWidget
// that paints with QPainter in paintEvent; the painted pixel is checked

#include <QApplication>
#include <QtWidgets>
#include <cmmqt.h>
#include <stdio.h>

class Canvas : public QWidget
{
public:
   int paints;
   QColor color;
   Canvas (QWidget * parent) : QWidget (parent), color (0, 0, 255) { paints = 0; }
   void paintEvent (QPaintEvent * e) override
   {
      QPainter painter (this);
      painter.setPen (color);
      painter.drawLine (0, 0, width (), height ());
      painter.fillRect (QRect (10, 10, 20, 20), color);
      painter.drawText (QPoint (5, 15), QString ("paint"));
      paints ++;
   }
   QSize sizeHint () const override { return QSize (200, 100); }
};

struct App
{
   QMainWindow * window;
   Canvas * canvas;
   QTreeWidget * tree;
   int actions;
};

static void on_red (void * data)
{
   App * app = (App *) data;
   app->canvas->color = QColor (255, 0, 0);
   app->canvas->update ();
   app->actions ++;
}

static void on_add (void * data)
{
   App * app = (App *) data;
   QTreeWidgetItem * item = new QTreeWidgetItem (app->tree);
   item->setText (0, QString ("item %1").arg (app->tree->topLevelItemCount ()));
   app->actions ++;
}

int main (int argc, char * * argv)
{
   QApplication a (argc, argv);
   App app;
   app.actions = 0;
   app.window = new QMainWindow;
   app.window->setWindowTitle ("Application");

   QSplitter * splitter = new QSplitter (app.window);
   app.tree = new QTreeWidget (splitter);
   app.tree->setHeaderLabel ("Items");
   app.canvas = new Canvas (splitter);
   app.window->setCentralWidget (splitter);

   QMenu * menu = app.window->menuBar ()->addMenu ("Edit");
   QAction * red = menu->addAction ("Red");
   QAction * add = menu->addAction ("Add");
   cmm_connect (red, "triggered()", on_red, &app);
   cmm_connect (add, "triggered()", on_add, &app);

   app.window->resize (400, 200);
   app.window->show ();
   a.processEvents ();

   add->trigger ();
   add->trigger ();
   red->trigger ();
   a.processEvents ();

   printf ("actions %d items %d\n", app.actions, app.tree->topLevelItemCount ());
   printf ("item %s\n", app.tree->topLevelItem (1)->text (0).toUtf8 ().constData ());
   printf ("painted %d red %d\n", (int) (app.canvas->paints > 0), app.canvas->color.red ());
   printf ("menu %s\n", menu->title ().toUtf8 ().constData ());
   QPixmap shot = app.canvas->grab ();
   QImage image = shot.toImage ();
   printf ("pixel %d\n", (int) (image.pixelColor (15, 15) == QColor (255, 0, 0)));
   delete app.window;
   return 0;
}
