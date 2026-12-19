
/* qt-import.cc - Qt classes for CmmImportCompiler (foreign scope; Qt owner blocks: CmmQtCompiler, ../cmm/qt-comp.cc): classes from QMetaObject
   (QUiLoader::availableWidgets, layouts, QAction), properties from QMetaProperty
   (prop_read, prop_write = set...), signals and slots from QMetaMethod, QTreeWidgetItem
   by hand (prop_index = "0"). Taken from gibbon src/qview/qt-import.cc; enabled by
   USE_QT_IMPORT alone (gibbon needed USE_UI_LOADER with qt-tree, qt-load-cmm, qt-load-lexer). */

#include "qt-import.h"

#include "str.h"
#include "code-utils.h"

#ifdef USE_CMM
   #include "code-comp.h"
#endif

#include <QColor>
#include <QIcon>
#include <QTextCursor>
#include <QWidget>
#include <QMetaObject>
#include <QMetaProperty>
#include <QAction>
#include <QHBoxLayout>
#include <QVBoxLayout>

#include <QTreeWidgetItem>
#include <QPushButton>

#ifdef USE_QT_IMPORT
   #include <QUiLoader>
#endif

OPEN_NAMESPACE

/***************************** IMPORT DECLARATIONS *****************************/

#ifdef USE_CMM
#ifdef USE_QT_IMPORT

void CmmImportCompiler::foreign_qt_class (QObject * obj)
{
   const QMetaObject * cls = obj->metaObject ();
   foreign_qt_obj (cls);
}

void CmmImportCompiler::foreign_qt_obj (const QMetaObject * cls)
{
   if (cls != nullptr)
   {
      string cls_name = cls->className ();
      if (foreign_scope->get (cls_name) == nullptr)
      {
          foreign_qt_obj (cls->superClass ()); // super class before cls
          foreign_qt_object (cls);
      }
   }
}

void CmmImportCompiler::foreign_qt_object (const QMetaObject * cls)
{
   CmmClass* decl = new CmmClass;
   decl->item_name = cls->className ();
   // cout << "qt class " << decl->item_name;

   const QMetaObject * super_cls = cls->superClass ();
   if (super_cls != nullptr)
   {
      string above = super_cls->className ();
      CmmDecl * above_cls = foreign_scope->get (above);
      if (above_cls != nullptr)
      {
          CmmSimpleName * name = new CmmSimpleName;
          name->id = above;
          name->item_decl = above_cls;

          CmmBaseItem * base_item = new CmmBaseItem;
          base_item->access = publicBase;
          base_item->from_cls = name;

          decl->base_list = new CmmBaseSect;
          decl->base_list->add (base_item);
      }
   }

   decl->qt_info = new QtInfo;
   decl->qt_info->qt_class = cls;

   decl->item_ink = colorNameToIndex ("foreign");
   decl->item_icon = iconNameToIndex ("class");

   #if 0
   if (template_param)
   {
      cls->template_decl = cls;
   }
   cls->foreign_obj = foreign_obj;
   #endif
   enterIntoScope (foreign_scope, decl);

   // cout << "QT CLASS " << decl->name << endl;

   int cnt = cls->propertyCount ();
   for (int inx = 0; inx < cnt; inx ++)
   {
      QMetaProperty prop = cls->property (inx);
      foreign_qt_property (decl, prop);
   }

   cnt = decl->item_list.size ();
   for (int inx = 0; inx < cnt; inx ++)
   {
      CmmDecl * item =  decl->item_list.get (inx);
      CmmSimpleDecl * simple_decl = item->toSimpleDecl ();
      if (simple_decl != nullptr)
      {
         if (simple_decl->prop_read != "" && simple_decl->prop_read != simple_decl->item_name)
            foreign_qt_read (decl, simple_decl);

         if (simple_decl->prop_write != "")
            foreign_qt_write (decl, simple_decl);
      }
   }

   cnt = cls->methodCount();
   for (int inx = 0; inx < cnt; inx ++)
   {
      QMetaMethod method = cls->method (inx);
      foreign_qt_function (decl, method);
   }
}

void CmmImportCompiler::foreign_qt_read (CmmClass * cls_decl, CmmSimpleDecl * var)
{
   CmmSimpleDecl * func = new CmmSimpleDecl;
   func->is_function = true;
   func->item_name = var->prop_read;

   func->item_ink = colorNameToIndex ("function");
   func->item_icon = colorNameToIndex ("function");

   enterIntoScope (cls_decl, func);
}

void CmmImportCompiler::foreign_qt_write (CmmClass * cls_decl, CmmSimpleDecl * var)
{
   CmmSimpleDecl * func = new CmmSimpleDecl;
   func->is_function = true;
   func->item_name = var->prop_write;

   func->item_ink = colorNameToIndex ("function");
   func->item_icon = colorNameToIndex ("function");

   enterIntoScope (cls_decl, func);
}

void CmmImportCompiler::foreign_qt_property (CmmClass * cls_decl, QMetaProperty prop)
{
   CmmSimpleDecl * var = new CmmSimpleDecl;
   var->item_name = prop.name ();

   var->qt_info = new QtInfo;
   var->qt_info->qt_property = prop;

   if (prop.isReadable ())
   {
      if (prop.type () == QVariant::Bool)
         var->prop_read = "is" + firstUpperCase (var->item_name); // !?
      else
         var->prop_read = var->item_name; // !?

   }

   if (prop.isWritable ())
   {
      var->prop_write = "set" + firstUpperCase (var->item_name); // !?
   }

   // type of the property, if it is a foreign class (QString: text ().toUpper () in c2py-qt)
   var->item_type = convClass (searchScope (foreign_scope, prop.typeName ()));

   var->item_ink = colorNameToIndex ("property");
   var->item_icon = iconNameToIndex ("property");

   enterIntoScope (cls_decl, var);
   // cout << "  PROPERTY " << var->name << endl;
}

/* the name of a method of a meta object (Qt 4 has only the signature: "valueChanged(int)") */
static QByteArray method_name (const QMetaMethod & m)
{
   #if QT_VERSION < 0x050000
      QByteArray text = m.signature ();
      int inx = text.indexOf ('(');
      return inx >= 0 ? text.left (inx) : text;
   #else
      return m.name ();
   #endif
}

/* overloaded signal (QSpinBox::valueChanged (int) and (QString)): parameter types of the
   first signal with this name in the meta object (CmmQtCompiler::signal_overload reads
   them from the declarations of the gcc plugin header) */
string CmmImportCompiler::signal_overload (CmmSimpleDecl * signal)
{
   if (signal->qt_info == nullptr)
      return super::signal_overload (signal);
   const QMetaObject * meta = signal->qt_info->qt_method.enclosingMetaObject ();
   if (meta == nullptr)
      return "";
   QByteArray name = method_name (signal->qt_info->qt_method);
   int count = 0;
   QMetaMethod first;
   for (int inx = 0; inx < meta->methodCount (); inx ++)
   {
      QMetaMethod m = meta->method (inx);
      if (m.methodType () == QMetaMethod::Signal && method_name (m) == name)
      {
         if (count == 0) first = m;
         count ++;
      }
   }
   if (count < 2)
      return "";
   string result = "";
   for (QByteArray t : first.parameterTypes ())
   {
      string type = t.constData ();   // (QByteArray::toStdString is not in Qt 4)
      bool simple = type.find ('*') != string::npos ||
                    type == "int" || type == "bool" || type == "double" || type == "float" ||
                    type == "qreal" || type == "uint" || type == "long" || type == "qint64";
      if (! simple) type = "const " + type + " &"; // QString => const QString &
      if (result != "") result = result + ", ";
      result = result + type;
   }
   return result;
}

void CmmImportCompiler::foreign_qt_function (CmmClass * cls_decl, QMetaMethod method)
{
   CmmSimpleDecl * func = new CmmSimpleDecl;
   func->is_function = true;
   // (Qt 4: the name was the whole signature, "triggered(bool)", and no signal of a Qt block
   // was found)
   func->item_name = method_name (method).constData ();

   func->qt_info = new QtInfo;
   func->qt_info->qt_method = method;
   QMetaMethod::MethodType method_type = method.methodType ();
   if (method_type == QMetaMethod::Signal)
   {
      func->is_signal = true;
      func->item_ink = colorNameToIndex ("signal");
      func->item_icon = colorNameToIndex ("signal");
   }
   else if (method_type == QMetaMethod::Slot)
   {
      func->is_slot = true;
      func->item_ink = colorNameToIndex ("slot");
      func->item_icon = colorNameToIndex ("slot");
   }
   else if (method_type == QMetaMethod::Method)
   {
      func->item_ink = colorNameToIndex ("function");
      func->item_icon = colorNameToIndex ("function");
   }
   #if QT_VERSION >= 0x050000
   else if (method_type == QMetaMethod::Constructor)
   {
      func->item_ink = colorNameToIndex ("constructor");
      func->item_icon = colorNameToIndex ("constructor");
   }
   #endif

   enterIntoScope (cls_decl, func);
   // cout << "  METHOD " << func->name << endl;
}

void CmmImportCompiler::foreign_qt_type (QObject * obj)
{
   foreign_qt_class (obj);
   delete obj;
}

void CmmImportCompiler::foreign_qt_type_by_name (string type_name)
{
   CmmClass* decl = new CmmClass;
   decl->item_name = type_name;
   decl->qt_info = new QtInfo;
   decl->item_ink = colorNameToIndex ("foreign");
   decl->item_icon = iconNameToIndex ("class");
   enterIntoScope (foreign_scope, decl);
}

void CmmImportCompiler::foreign_qt_tree_item_property (string prop_name)
{
   CmmClass* cls = convClass (searchScope (foreign_scope, "QTreeWidgetItem"));

   CmmSimpleDecl * var = new CmmSimpleDecl;
   var->item_name = prop_name;

   var->qt_info = new QtInfo; // !?

   var->prop_read = prop_name;
   var->prop_write = "set" + firstUpperCase (prop_name);
   var->prop_index = "0"; // additinal paramater

   var->item_ink = colorNameToIndex ("property");
   var->item_icon = iconNameToIndex ("property");

   enterIntoScope (cls, var);
}

void CmmImportCompiler::foreign_qt_classes ()
{
   foreign_qt_type_by_name ("QString"); // type of properties (foreign_qt_property)
   foreign_qt_type (new QWidget);
   foreign_qt_type_by_name ("QLayout");

   QUiLoader loader;
   QStringList list = loader.availableWidgets ();
   int len = list.size ();
   for (int inx = 0 ; inx < len; inx++)
   {
       QString name = list [inx];
       // cecko: bez QWebEngineView a QOpenGLWidget (moduly navic, OpenGL kontext)
       if (name.startsWith ("Q") && ! name.startsWith ("Qsci")&& ! name.startsWith ("QWizard") &&
           name != "QWebEngineView" && name != "QOpenGLWidget")
       {
          QWidget * obj = loader.createWidget (name);
          foreign_qt_class (obj);
          delete obj;
       }
   }

   foreign_qt_type (new QVBoxLayout);
   foreign_qt_type (new QHBoxLayout);

   foreign_qt_type (new QAction (nullptr)); // Qt 4

   foreign_qt_type_by_name ("QTreeWidgetItem");
   foreign_qt_tree_item_property ("text");
   foreign_qt_tree_item_property ("toolTip");
   foreign_qt_tree_item_property ("foreground");
   foreign_qt_tree_item_property ("background");
   foreign_qt_tree_item_property ("icon");
   foreign_qt_tree_item_property ("shortcut");

   foreign_qt_type_by_name ("QApplication");

   foreign_qt_components ();

   // cout << "QT CLASSES LOADED" << endl;

   #if 0
   foreign_class ("QList", template=true);
   foreign_class ("QVector", template=true);
   if (!use_py2_qt4)
   {
      foreign_class ("QString");
      foreign_class ("QStringList");
      foreign_class ("QJsonObject");
      foreign_class ("QJsonArray");
      foreign_class ("QJsonValueRef");
      foreign_class ("QVariantList");
      foreign_class ("QChar");
   }

   // Qt namespace

   foreign_qt_namespace ();
   // Qt classes

   for (module : foreign_modules)
      foreign_qt_items (module, foreign_scope);
   foreign_scope->search_func = foreign_search;

   variant_named_type = CmmSimpleName ();
   variant_named_type->type_label = "QVariant";
   variant_named_type->type_decl = foreign_scope->item_dict["QVariant"];

   string_named_type = CmmSimpleName ();
   string_named_type->type_label = "QString";
   string_named_type->type_decl = foreign_scope->item_dict["QString"];
   #endif
}

void CmmImportCompiler::foreign_qt_component (QObject * obj)
{
   const QMetaObject * cls = obj->metaObject ();
   string cls_name = cls->className ();
   if (! foreign_scope->item_dict.contains (cls_name))
   {
      foreign_qt_class (obj);
   }
   delete obj;
}

void CmmImportCompiler::foreign_qt_components ()
{
   #define COMPONENT(cls) foreign_qt_component (new cls);

   #if 0
   // COMPONENT (QApplication)
   COMPONENT (QButtonGroup)
   COMPONENT (QCheckBox)
   COMPONENT (QColorDialog)
   COMPONENT (QComboBox)
   COMPONENT (QDateEdit)
   COMPONENT (QDateTimeEdit)
   COMPONENT (QDockWidget)
   COMPONENT (QDialog)
   COMPONENT (QFileDialog)
   COMPONENT (QFontDialog)
   COMPONENT (QGridLayout)
   COMPONENT (QGroupBox)
   COMPONENT (QHBoxLayout)
   COMPONENT (QInputDialog)
   COMPONENT (QLabel)
   COMPONENT (QLineEdit)
   COMPONENT (QListView)
   COMPONENT (QMainWindow)
   COMPONENT (QMenuBar)
   COMPONENT (QMessageBox)
   COMPONENT (QProgressBar)
   COMPONENT (QProgressDialog)
   COMPONENT (QPushButton)
   COMPONENT (QRadioButton)
   COMPONENT (QScrollArea)
   COMPONENT (QSlider)
   COMPONENT (QSpinBox)
   COMPONENT (QSplitter)
   COMPONENT (QStatusBar)
   COMPONENT (QTableWidget)
   COMPONENT (QTabWidget)
   COMPONENT (QTextBrowser)
   COMPONENT (QTextEdit)
   COMPONENT (QTimeEdit)
   COMPONENT (QToolBar)
   COMPONENT (QToolButton)
   COMPONENT (QVBoxLayout)

   // COMPONENT (QHeaderView)
   COMPONENT (QStackedWidget)
   COMPONENT (QScrollBar)
   COMPONENT (QTabBar)
   COMPONENT (QDesktopWidget)
   COMPONENT (QDial)
   COMPONENT (QErrorMessage)
   COMPONENT (QLCDNumber)
   // COMPONENT (QSizeGrip)

   // COMPONENT (QAbstractButton)
   // COMPONENT (QAbstractItemDelegate)
   // COMPONENT (QAbstractItemView)
   // COMPONENT (QAbstractPageSetupDialog)
   // COMPONENT (QAbstractPrintDialog)
   // COMPONENT (QAbstractScrollArea)
   // COMPONENT (QAbstractSlider)
   // COMPONENT (QAbstractSpinBox)
   // COMPONENT (QAbstractTextDocumentLayout)
   // COMPONENT (QAbstractUndoItem)
   // COMPONENT (QAccessible)
   // COMPONENT (QAccessibleApplication)
   // COMPONENT (QAccessibleBridge)
   // COMPONENT (QAccessibleBridgeFactoryInterface)
   // COMPONENT (QAccessibleFactoryInterface)
   // COMPONENT (QAccessibleInterface)
   // COMPONENT (QAccessibleObject)
   // COMPONENT (QAccessiblePlugin)
   // COMPONENT (QAccessibleWidget)
   COMPONENT (QAction)
   // COMPONENT (QActionEvent)
   // COMPONENT (QActionGroup)
   // COMPONENT (QBitmap)
   // COMPONENT (QBoxLayout)
   // COMPONENT (QBrush)
   // COMPONENT (QBrushData)
   // COMPONENT (QCDEStyle)
   // COMPONENT (QClipboard)
   // COMPONENT (QClipboardEvent)
   // COMPONENT (QCloseEvent)
   // COMPONENT (QColorGroup)
   // COMPONENT (QColormap)
   // COMPONENT (QCommonStyle)
   // COMPONENT (QCompactStyle)
   // COMPONENT (QConicalGradient)
   // COMPONENT (QContextMenuEvent)
   // COMPONENT (QCursor)
   // COMPONENT (QCursorShape)
   // COMPONENT (QDirModel)
   COMPONENT (QDoubleSpinBox)
   // COMPONENT (QDoubleValidator)
   // COMPONENT (QDrag)
   // COMPONENT (QDragEnterEvent)
   // COMPONENT (QDragLeaveEvent)
   // COMPONENT (QDragMoveEvent)
   // COMPONENT (QDragResponseEvent)
   // COMPONENT (QDropEvent)
   // COMPONENT (QFileIconProvider)
   // COMPONENT (QFileOpenEvent)
   // COMPONENT (QFocusEvent)
   COMPONENT (QFocusFrame)
   // COMPONENT (QFontDatabase)
   // COMPONENT (QFontInfo)
   // COMPONENT (QFontMetrics)
   // COMPONENT (QFontMetricsF)
   COMPONENT (QFrame)
   // COMPONENT (QGradient)
   // COMPONENT (QGradientStop)
   // COMPONENT (QGradientStops)
   // .. COMPONENT (QGridWidget)
   // COMPONENT (QHelpEvent)
   // COMPONENT (QHideEvent)
   // COMPONENT (QHoverEvent)
   // COMPONENT (QIconDragEvent)
   // COMPONENT (QIconEngine)
   // COMPONENT (QIconEngineFactoryInterface)
   // COMPONENT (QIconSet)
   // COMPONENT (QImage)
   // COMPONENT (QImageIOHandler)
   // COMPONENT (QImageIOHandlerFactoryInterface)
   // COMPONENT (QImageReader)
   // COMPONENT (QImageTextKeyLang)
   // COMPONENT (QImageWriter)
   // COMPONENT (QInputContext)
   // COMPONENT (QInputContextFactory)
   // COMPONENT (QInputContextFactoryInterface)
   // COMPONENT (QInputEvent)
   // COMPONENT (QInputMethodEvent)
   // COMPONENT (QIntValidator)
   // COMPONENT (QItemDelegate)
   // COMPONENT (QItemEditorCreator)
   // COMPONENT (QItemEditorCreatorBase)
   // COMPONENT (QItemEditorFactory)
   // COMPONENT (QItemSelection)
   // COMPONENT (QItemSelectionModel)
   // COMPONENT (QItemSelectionRange)
   // COMPONENT (QKeyEvent)
   // COMPONENT (QKeySequence)
   // COMPONENT (QLayout)
   // COMPONENT (QLayoutItem)
   // COMPONENT (QLayoutIterator)
   // COMPONENT (QLinearGradient)
   COMPONENT (QListWidget)
   // COMPONENT (QListWidgetItem)
   // COMPONENT (QMacMime)
   // COMPONENT (QMatrix)
   // COMPONENT (QMotifPlusStyle)
   // COMPONENT (QMotifStyle)
   // COMPONENT (QMouseEvent)
   // COMPONENT (QMoveEvent)
   // COMPONENT (QMovie)
   // COMPONENT (QPageSetupDialog)
   // COMPONENT (QPaintDevice)
   // COMPONENT (QPaintEngine)
   // COMPONENT (QPainter)
   // COMPONENT (QPainterPath)
   // COMPONENT (QPainterPathPrivate)
   // COMPONENT (QPainterPathStroker)
   // COMPONENT (QPaintEvent)
   // COMPONENT (QPalette)
   // COMPONENT (QPen)
   // COMPONENT (QPicture)
   // COMPONENT (QPictureFormatInterface)
   // COMPONENT (QPictureIO)
   // COMPONENT (QPixmap)
   // COMPONENT (QPixmapCache)
   // COMPONENT (QPlatinumStyle)
   // COMPONENT (QPolygon)
   // COMPONENT (QPolygonF)
   // COMPONENT (QPrintDialog)
   // COMPONENT (QPrintEngine)
   // COMPONENT (QPrinter)
   // COMPONENT (QProxyModel)
   // COMPONENT (QRadialGradient)
   // COMPONENT (QRegExpValidator)
   // COMPONENT (QRegion)
   // COMPONENT (QResizeEvent)
   // COMPONENT (QRgb)
   // COMPONENT (QRubberBand)
   // COMPONENT (QSessionManager)
   // COMPONENT (QSGIStyle)
   // COMPONENT (QShortcut)
   // COMPONENT (QShortcutEvent)
   // COMPONENT (QShowEvent)
   // COMPONENT (QSizePolicy)
   // COMPONENT (QSound)
   // COMPONENT (QSpacerItem)
   COMPONENT (QSplashScreen)
   // COMPONENT (QSplitterHandle)
   COMPONENT (QStackedLayout)
   // COMPONENT (QStandardItemModel)
   // COMPONENT (QStatusTipEvent)
   // COMPONENT (QStyle)
   // COMPONENT (QStyleFactory)
   // COMPONENT (QStyleFactoryInterface)
   // COMPONENT (QStyleHintReturn)
   // COMPONENT (QStyleHintReturnMask)
   // COMPONENT (QStyleOption)
   // COMPONENT (QStyleOptionButton)
   // COMPONENT (QStyleOptionComboBox)
   // COMPONENT (QStyleOptionComplex)
   // COMPONENT (QStyleOptionDockWidget)
   // COMPONENT (QStyleOptionFocusRect)
   // COMPONENT (QStyleOptionFrame)
   // COMPONENT (QStyleOptionHeader)
   // COMPONENT (QStyleOptionMenuItem)
   // COMPONENT (QStyleOptionProgressBar)
   // COMPONENT (QStyleOptionQ3DockWindow)
   // COMPONENT (QStyleOptionQ3ListView)
   // COMPONENT (QStyleOptionQ3ListViewItem)
   // COMPONENT (QStyleOptionSlider)
   // COMPONENT (QStyleOptionSpinBox)
   // COMPONENT (QStyleOptionTab)
   // COMPONENT (QStyleOptionTabBarBase)
   // COMPONENT (QStyleOptionTabWidgetFrame)
   // COMPONENT (QStyleOptionTitleBar)
   // COMPONENT (QStyleOptionToolBox)
   // COMPONENT (QStyleOptionToolButton)
   // COMPONENT (QStyleOptionViewItem)
   // COMPONENT (QStylePainter)
   // COMPONENT (QTabletEvent)
   COMPONENT (QTableView)
   // COMPONENT (QTableWidgetItem)
   // COMPONENT (QTableWidgetSelectionRange)
   // COMPONENT (QTextBlock)
   // COMPONENT (QTextBlockFormat)
   // COMPONENT (QTextBlockGroup)
   // COMPONENT (QTextCharFormat)
   // COMPONENT (QTextCursor)
   // COMPONENT (QTextDocument)
   // COMPONENT (QTextDocumentFragment)
   // COMPONENT (QTextFormat)
   // COMPONENT (QTextFragment)
   // COMPONENT (QTextFrame)
   // COMPONENT (QTextFrameFormat)
   // COMPONENT (QTextFrameLayoutData)
   // COMPONENT (QTextImageFormat)
   // COMPONENT (QTextInlineObject)
   // COMPONENT (QTextItem)
   // COMPONENT (QTextLayout)
   // COMPONENT (QTextLength)
   // COMPONENT (QTextLine)
   // COMPONENT (QTextList)
   // COMPONENT (QTextListFormat)
   // COMPONENT (QTextObject)
   // COMPONENT (QTextObjectInterface)
   // COMPONENT (QTextOption)
   // COMPONENT (QTextTable)
   // COMPONENT (QTextTableCell)
   // COMPONENT (QTextTableFormat)
   // COMPONENT (QToolBarChangeEvent)
   // COMPONENT (QToolTip)
   COMPONENT (QTreeView)
   COMPONENT (QTreeWidget)
   // COMPONENT (QTreeWidgetItem)
   // COMPONENT (QValidator)
   // COMPONENT (QVFbHeader)
   // COMPONENT (QVFbKeyData)
   // COMPONENT (QWhatsThis)
   // .. COMPONENT (QWhatsThisAction)
   // COMPONENT (QWhatsThisClickedEvent)
   // COMPONENT (QWheelEvent)
   // .. COMPONENT (QWidgetContainerPlugin)
   // COMPONENT (QWidgetData)
   // COMPONENT (QWidgetFactoryInterface)
   // COMPONENT (QWidgetItem)
   // COMPONENT (QWidgetList)
   // COMPONENT (QWidgetMapper)
   // .. COMPONENT (QWidgetPlugin)
   // COMPONENT (QWindowsMime)
   // COMPONENT (QWindowsStyle)
   // COMPONENT (QWindowsXPStyle)
   // COMPONENT (QWMatrix)
   // COMPONENT (QWSUpdateEvent)
   // COMPONENT (QX11Info)

   // COMPONENT (QAccessibleBridgePlugin)
   // COMPONENT (QAccessibleEvent)
   // COMPONENT (QColor)
   // COMPONENT (QFont)
   // COMPONENT (QIcon)
   // COMPONENT (QIconEnginePlugin)
   // COMPONENT (QImageIOPlugin)
   // COMPONENT (QInputContextPlugin)
   COMPONENT (QMenu)
   // COMPONENT (QMenubarUpdatedEvent)
   // COMPONENT (QMimeSource)
   // COMPONENT (QPaintEngineState)
   // COMPONENT (QPictureFormatPlugin)
   // COMPONENT (QPlastiqueStyle)
   // COMPONENT (QStringListModel)
   // COMPONENT (QStyleOptionFrameV2)
   // COMPONENT (QStyleOptionGroupBox)
   // COMPONENT (QStyleOptionProgressBarV2)
   // COMPONENT (QStyleOptionRubberBand)
   // COMPONENT (QStyleOptionTabV2)
   // COMPONENT (QStyleOptionToolBar)
   // COMPONENT (QStylePlugin)
   // COMPONENT (QSyntaxHighlighter)
   // COMPONENT (QTextBlockUserData)
   // COMPONENT (QTreeWidgetItemIterator)
   COMPONENT (QWidget)
   // COMPONENT (QWindowStateChangeEvent)
   // COMPONENT (QX11EmbedContainer)
   // COMPONENT (QX11EmbedWidget)
   #endif

   #undef COMPONENT
}

string UpperCase (string name)
{
   return firstUpperCase (name);
}

#endif // USE_QT_IMPORT
#endif // USE_CMM

CLOSE_NAMESPACE

// kate: indent-width 1; show-tabs true; replace-tabs true; remove-trailing-spaces all
