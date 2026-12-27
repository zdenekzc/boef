/* qt-comp.cc - CmmQtCompiler: Qt owner blocks for ToQtCpp / ToQtPy (see qt-comp.h).
   Moved from qview/code-comp.cc (2026-12-03); new here: the Qt classes are C-- declarations
   with Qt meta data in attributes (custom_stop_class, signal attribute in custom_simple_item). */

#include "qt-comp.h"
#include "cpp-common.h" // find_attr, attr_text
#include "str.h"
#include "conv.h"

OPEN_NAMESPACE

typedef CmmBasic_kind CmmKind;

/* --------------------------------------------------------------------- */

/* Qt meta data of a C-- class (gcc-plugin.cc, cmm=1): "property (name, read, write)"
   attributes => property variables of the class.  A property with the name of its read
   method (text, text ()) hides the method in the dictionary of the class (the method stays
   in item_list); assignment and reading go through prop_write / prop_read.
   QTreeWidgetItem is not a QObject (no Q_PROPERTY): its column 0 properties are added by
   hand as in qview/qt-import.cc (prop_index = "0"). */

CmmSimpleDecl * CmmQtCompiler::add_property (CmmClass * cls, string name, string read, string write, string index)
{
   CmmSimpleDecl * var = new CmmSimpleDecl;
   var->item_name = name;
   var->prop_read = read;
   var->prop_write = write;
   var->prop_index = index;
   // type of the property = result type of the read method (text () => QString),
   // the method is still in item_list (the property hides it only in the dictionary)
   for (int i = 0; i < cls->item_list.size (); i ++)   // samopreklad: for ( : ) jen nad promennou
      if (CmmSimpleDecl * m = convSimpleDecl (cls->item_list.get (i)))
         if (m->item_name == read && m->item_type != nullptr)
            if (CmmFunctionDeclarator * f = m->item_type->toFunctionDeclarator ())
            {
               var->item_type = f->type_from;
               break;
            }
   enterIntoScope (cls, var);
   return var;
}

void CmmQtCompiler::custom_call (CmmExpr * expr)
{
   // value () or input->text () in a handler: the name is the property variable,
   // the call has the type of the property (c2py-qt: QString methods text ().toUpper ())
   super::custom_call (expr);
   CmmCallExpr * call = expr->toCallExpr ();
   if (call != nullptr && call->item_type == nullptr)
   {
      CmmSimpleDecl * decl = convSimpleDecl (call->left->item_decl);
      if (decl != nullptr && decl->prop_read != "")
         call->item_type = decl->item_type;
   }
}

void CmmQtCompiler::custom_stop_class (CmmClass * cls)
{
   if (cls == nullptr || cls->members == nullptr || cls->item_name == "")
      return;

   for (CmmAttrGroup * g = cls->attr != nullptr ? cls->attr->first : nullptr; g != nullptr; g = g->next)
      for (CmmAttr * a = g->first; a != nullptr; a = a->next)
         if (CmmCallExpr * c = a->attr_expr != nullptr ? a->attr_expr->toCallExpr () : nullptr)
            if (get_simple_name (c->left) == "property" && c->param_list != nullptr)
            {
               // (three variables, not string args [3]: cmm --lib-headers has no local arrays
               // of objects of the real std::string - docs/gcc-in-qview-build.md)
               string arg0, arg1, arg2;
               int n = 0;
               for (CmmItem * p = c->param_list->first; p != nullptr && n < 3; p = p->next)
               {
                  string text = attr_text (p->toExpr ());
                  if (n == 0) arg0 = text; else if (n == 1) arg1 = text; else arg2 = text;
                  n ++;
               }
               if (arg0 != "")
                  add_property (cls, arg0, arg1, arg2);
            }

   // the properties read from the header of the class (Q_PROPERTY, include/cmm-qt-meta.h)
   for (int k = 0; k < cmm_qt_prop_class.size (); k ++)
      if (cmm_qt_prop_class.get (k) == cls)
         add_property (cls, cmm_qt_prop_name.get (k), cmm_qt_prop_read.get (k), cmm_qt_prop_write.get (k));

   if (cls->item_name == "QTreeWidgetItem")
   {
      const char * names [] = { "text", "toolTip", "foreground", "background", "icon", nullptr };
      for (int i = 0; names [i] != nullptr; i++)
      {
         string name = names [i];
         add_property (cls, name, name, "set" + firstUpperCase (name), "0");
      }
   }
}

/* --------------------------------------------------------------------- */

void CmmQtCompiler::assign_property (CmmBinaryExpr * expr)
{
   // assign to property identifier --> set function call
   assert (expr != nullptr);
#if 0  
   string name = "";
   CmmClass * target_cls = nullptr;
   
   if (CmmSimpleName * simple_name = expr->left->toSimpleName ())
   {
      name = simple_name->id;
      target_cls = convClass (simple_name->item_decl);
   }
   else if (CmmAccessExpr * access_expr = expr->left->toAccessExpr ())
   {
       name = get_simple_name (access_expr->field_name);
       target_cls = access_expr->item_decl->toClass ();
   }
       
   if (target_cls != nullptr)
   {    
       cout << "ASSIGN " << target_cls->name << "." << name << endl;
    
       
       string get_name = "is" + firstUpperCase (name);
       string set_name = "set" + firstUpperCase (name);

       if (is_subtype (target_cls, "QTreeWidgetItem"))
       {
          if (name == "text")
          {
             expr->alt ()->alt_assign = set_name;
             expr->left->alt ()->alt_read = "-";
             expr->alt ()->alt_assign_index = '0';
          }
          else if (name == "icon")
          {
             expr->alt ()->alt_assign = set_name;
             expr->alt ()->alt_assign_index = '0';
             expr->alt ()->alt_assign_param = "<icon>";
          }
          else if (name == "foreground")
          {
             expr->alt ()->alt_assign = set_name;
             expr->alt ()->alt_assign_index = '0';
             expr->alt ()->alt_assign_param = "<color>";
          }
          else if (name == "background")
          {
             expr->alt ()->alt_assign = set_name;
             expr->alt ()->alt_assign_index = '0';
             expr->alt ()->alt_assign_param = "<color>";
          }
       }
       else if (name == "icon")
       {
          expr->alt ()->alt_assign = set_name;
          expr->alt ()->alt_assign_param = "<icon>";
       }
       else if (name == "shortcut")
       {
          expr->alt ()->alt_assign = set_name;
          expr->alt ()->alt_assign_param = "<shortcut>";
       }
   }
#endif   
}

void CmmQtCompiler::custom_assign (CmmBinaryExpr * expr)
{
   //  assign statement --> assign to property or signal

   assign_property (expr);
   assign_signal (expr);
}

bool CmmQtCompiler::setup_signal (CmmExpr * expr, CmmExpr * left)
{
   bool result = false;
   if (left->item_decl != nullptr)
   {
      CmmSimpleDecl * decl = convSimpleDecl (left->item_decl);
      if (decl != nullptr && decl->is_signal)
      {
          result = true;

          CmmClass * cls = convClass (decl->item_context);
          if (cls != nullptr)
          {
              expr->alt ()->alt_connect_from = cls->item_name; // !?
          }
          expr->alt ()->alt_connect_overload = signal_overload (decl);
       
          if (CmmAccessExpr * field_expr = left->toAccessExpr ())
          {
             expr->alt ()->alt_connect_expr = field_expr->left;
             expr->alt ()->alt_connect_signal = get_simple_name (field_expr->field_name);
          }
          else 
          {
             expr->alt ()->alt_connect_expr = left;
             CmmScope * owner = left->item_owner;
             if (owner != nullptr) 
             {
                 expr->alt ()->alt_connect_owner = true;
             }
             expr->alt ()->alt_connect_signal = decl->item_name;
          }
      }
   }
   return result;
}

/* Qt5 overloaded signals (QSpinBox::valueChanged (int) and (const QString &)):
   &QSpinBox::valueChanged is ambiguous in QObject::connect, the C++ output uses
   QOverload <int>::of (&QSpinBox::valueChanged) with the parameter types of the first
   declaration in the class.  Result "" = the signal is not overloaded. */
string CmmQtCompiler::signal_overload (CmmSimpleDecl * signal)
{
   CmmScope * cls = signal->item_context;
   if (cls == nullptr) return "";
   CmmSimpleDecl * first = nullptr;
   int count = 0;
   for (int i = 0; i < cls->item_list.size (); i ++)   // samopreklad: for ( : ) jen nad promennou
   {
      CmmSimpleDecl * s = convSimpleDecl (cls->item_list.get (i));
      if (s != nullptr && s->is_signal && s->item_name == signal->item_name)
      {
         if (first == nullptr) first = s;
         count ++;
      }
   }
   if (count < 2 || first->func_params == nullptr) return "";
   string result = "";
   for (CmmItem * p = first->func_params->first; p != nullptr; p = p->next)
   {
      CmmSimpleDecl * param = convSimpleDecl (p);
      string text = param != nullptr ? signal_param_type (param->item_type) : "";
      if (text == "") return ""; // unknown type: leave the signal without QOverload
      if (result != "") result = result + ", ";
      result = result + text;
   }
   return result;
}

string CmmQtCompiler::signal_param_type (CmmType * type)
{
   string result = "";
   if (type == nullptr)
      result = "";
   else if (CmmReferenceDeclarator * ref = type->toReferenceDeclarator ())
   {
      string inner = signal_param_type (ref->type_from);
      if (inner != "") result = "const " + inner + " &"; // Qt signals take const references
   }
   else if (CmmPointerDeclarator * ptr = type->toPointerDeclarator ())
   {
      string inner = signal_param_type (ptr->type_from);
      if (inner != "") result = inner + " *";
   }
   else if (CmmSimpleType * spec = type->toSimpleType ())
   {
      if (spec->a_bool) result = "bool";
      else if (spec->a_double) result = "double";
      else if (spec->a_float) result = "float";
      else if (spec->a_long) result = "long";
      else if (spec->a_int || spec->a_signed || spec->a_unsigned) result = "int";
      if (result != "" && spec->a_unsigned) result = "unsigned " + result;
   }
   else if (CmmClass * cls = type->toClass ())
      result = cls->item_name;
   else if (CmmEnum * en = type->toEnum ())
      result = en->item_name;
   return result;
}

void CmmQtCompiler::assign_signal (CmmBinaryExpr * expr)
{
   // assign to signal identifier --> connect
 
   // cout << "ASSIGN SIGNAL (1)"<< endl;
   CmmExpr * left = expr->left;
   CmmExpr * right = expr->right;
   bool ok = setup_signal (expr, left);
   
   if (ok)
   {
      expr->alt ()->alt_connect = get_simple_name (right); // !?

      CmmClass * cls = getClass ();
      if (cls != nullptr)
      {
         expr->alt ()->alt_connect_cls = cls->item_name;
      }
   }
}

CmmSimpleDecl * CmmQtCompiler::with_signal (CmmWithStat * stat)
{
   // signal identifier { ... } --> connect

   // cout << "WITH SIGNAL (1) " << endl;
   CmmSimpleDecl * method = nullptr;
   CmmExpr * expr = stat->inner_expr->toExpr ();
   if (expr != nullptr)
   {
      CmmExpr * left = expr;
      // cecko: i  clicked () { ... }  (zapis grm, volani bez parametru), nejen  clicked { ... }
      if (CmmCallExpr * call = expr->toCallExpr ())
         if (call->param_list == nullptr || call->param_list->first == nullptr)
            left = call->left;
      bool ok = setup_signal (expr, left);
      
      if (ok)
      {
         // cout << "METHOD (1)" << endl;
         CmmClass * cls = getClass ();
         if (cls != nullptr)
         {
            method = new CmmSimpleDecl ();
            method->item_name = "method" + IntToStr (cls->additional_methods.size() + 1); // cecko: IntToStr (gram/conv.h)
            // cout << "METHOD (2) " << method->item_name;

            CmmSimpleDecl * simple_decl = new CmmSimpleDecl ();
            // simple_decl->body = stat; // not valid now
            // cout << "METHOD (3) " << method->simple_decl->body << endl;

            cls->additional_methods.add (method);
            expr->alt ()->alt_connect = method->item_name;
            expr->alt ()->alt_connect_cls = cls->item_name;
         }
      }
   }

   return method;
}

CmmClass * CmmQtCompiler::getClass ()
{
   CmmClass * cls = nullptr;
   int inx = display.size () - 1;
   while (inx > 0 && cls == nullptr)
   {
      CmmScope * tmp = display.get (inx);
      if (tmp->kind == classDecl && !tmp->search_only)
      {
         cls = tmp->toClass ();
      }
      inx --;
   }
   return cls;
}

bool CmmQtCompiler::is_subtype (CmmClass * cls, string name)
{
   bool result = false;

   while (cls != nullptr && ! result)
   {
      if (cls->item_name == name) // !?
         result = true;

      if (cls->base_list != nullptr)
         cls = convClass (cls->base_list->first->from_cls->item_decl);
      else
         cls = nullptr;
   }

   return result;
}

void CmmQtCompiler::custom_field (CmmFieldExpr * expr)
{
   // .field_name --> read Qt property or special .str, .var, ... fields
 
   CmmName * qual_name = expr->field_name;
   string name = get_simple_name (qual_name);

   #if 0
   if (CmmSimpleName * t = dynamic_cast <CmmSimpleName *> (left_type))
   {
      // cout << "CUSTOM FIELD ";
      // cout << t->id;
      // cout << " . " << name << endl;
      scope = dynamic_cast <CmmScope *> (t->item_decl);
   }
   #endif
 
   #if 0
   if (name == "str")
   {
      expr->str_field = true;
      expr->item_type = string_named_type;
   }
   if (name == "var")
   {
      expr->var_field = true;
      expr->item_type = variant_named_type;
   }
   #endif
   CmmClass * target_cls = convClass (expr->left->item_decl);
   if (name == "display")
   {
      if (is_subtype (target_cls, "QTextEdit"))
      {
         expr->alt ()->alt_display = "setPlainText";
      }
      if (is_subtype (target_cls, "QLineEdit"))
      {
         expr->alt ()->alt_display = "setText";
      }
      if (is_subtype (target_cls, "QCheckBox"))
      {
         expr->alt ()->alt_display = "setChecked";
      }
      if (is_subtype (target_cls, "QSpinBox"))
      {
         expr->alt ()->alt_display = "setValue";
      }
      if (is_subtype (target_cls, "QDoubleSpinBox"))
      {
         expr->alt ()->alt_display = "setValue";
      }
   }
   if (name == "store")
   {
      if (is_subtype (target_cls, "QTextEdit"))
      {
         expr->alt ()->alt_store = "plainText";
      }
      if (is_subtype (target_cls, "QLineEdit"))
      {
         expr->alt ()->alt_store = "text";
      }
      if (is_subtype (target_cls, "QCheckBox"))
      {
         expr->alt ()->alt_store = "isChecked";
      }
      if (is_subtype (target_cls, "QSpinBox"))
      {
         expr->alt ()->alt_store = "value";
      }
      if (is_subtype (target_cls, "QDoubleSpinBox"))
      {
         expr->alt ()->alt_store = "value";
      }
   }
   if (name == "read")
   {
      if (is_subtype (target_cls, "QJsonObject"))
      {
         expr->alt ()->alt_read_json = "toString";
      }
      if (is_subtype (target_cls, "QXmlStreamAttributes"))
      {
         expr->alt ()->alt_read_xml = "toString";
      }
   }
   if (name == "write")
   {
      if (is_subtype (target_cls, "QJsonObject"))
      {
         expr->alt ()->alt_write_json = "toString";
      }
      if (is_subtype (target_cls, "QXmlStreamAttributes"))
      {
         expr->alt ()->alt_write_xml = "toString";
      }
   }
}

void CmmQtCompiler::custom_simple_item (CmmSimpleDecl * simple_item)
{
   //  variable initialization --> add Qt initialization

   // method from a signals: section (gcc plugin: attribute "signal")
   if (simple_item->is_function && find_attr (simple_item->attr, "signal") != nullptr)
      simple_item->is_signal = true;
   // ... or from the section Q_SIGNALS: of the header of the class
   if (simple_item->is_function && qt_signals_on && class_stack.size () > 0 && func_depth == 0)
      simple_item->is_signal = true;

   if (!simple_item->is_function)
   {
      variable_initialization (simple_item);
      other_initialization (simple_item);
      CmmType * type = simple_item->item_type;
      if (type != nullptr)
         if (CmmPointerDeclarator * ptr_type = type->toPointerDeclarator ())
         {
            type = ptr_type->type_from;
         }
   }
}

void CmmQtCompiler::other_initialization (CmmSimpleDecl * var)
{
   // initialize variables with simple Qt types

   string foreign_type = get_simple_name (var->item_type);
   
   if (foreign_type == "QString")
   {
      var->alt_init = "<empty_qstring>";
   }
   else if (foreign_type == "QStringList")
   {
      var->alt_init = "<empty_qstringlist>";
   }
   else if (foreign_type == "QList")
   {
      var->alt_init = "<empty_qlist>";
   }
   else if (foreign_type == "QVector")
   {
      var->alt_init = "<empty_qvector>";
   }
   else if (foreign_type == "QMap")
   {
      var->alt_init = "<empty_qmap>";
   }
}

CmmClass * CmmQtCompiler::get_variable_class (CmmSimpleDecl * var)
{
   CmmType * type = var->item_type;
   if (CmmPointerDeclarator * pointer_type = convPointerDeclarator (type))
   {
      type = pointer_type->type_from;
   }
   
   CmmClass * cls = convClass (type);
   return cls;
}

void CmmQtCompiler::place_variable (CmmSimpleDecl * var)
{
   // add variable to target location

   // cout << "PLACE VAR " << var->item_qual << endl; // << " : " << get_type_description (var->item_type) << endl;

   CmmClass * local_cls = get_variable_class (var);
  
   string type_name = "";
   if (local_cls != nullptr)
   {
       type_name = local_cls->item_name; // !? short name
   }
   
   CmmClass * target_cls = nullptr;
   if (var->item_place != nullptr)
   {
      target_cls = var->item_place->owner_cls;
      // cout << "LOCATION " << target_cls->item_qual<< endl;
   }
   else
   {
      target_cls = convClass (var->item_context);
      // cout << "CONTEXT " << target_cls->item_qual<< endl;
   }
   
   // if (target_cls != nullptr)
   //     cout << "PLACE TARGET " << var->item_name << " : " << type_name << " to " << target_cls->item_name << endl;
   
   if (is_subtype (target_cls, "QMainWindow"))
   {
      if (is_subtype (local_cls, "QMenuBar"))
      {
         var->alt_create = "<menuBar>";
      }
      else if (is_subtype (local_cls, "QToolBar"))
      {
         var->alt_create = "<addToolBar>";
      }
      else if (is_subtype (local_cls, "QStatusBar"))
      {
         var->alt_create = "<statusBar>";
      }
      else if (is_subtype (local_cls, "QLayout"))
      {
         var->alt_setup = "<layout>";
      }
      else if (is_subtype (local_cls, "QWidget"))
      {
         var->alt_setup = "<setCentralWidget>";
      }
   }
   
   if (var->alt_create == "")
   {
      // var->alt_create = type_name; // !?
      // var->alt_create_owner = true; // !?
      
      if (is_subtype (local_cls, "QTreeWidgetItem"))
      {
         var->alt_create = type_name;
         var->alt_create_place = true;
      }
      else if (is_subtype (local_cls, "QTableWidgetItem"))
      {
         var->alt_create = type_name;
      }
      else if (is_subtype (local_cls, "QWidget"))
      {
         var->alt_create = type_name;
         var->alt_create_owner = true;
      }
      else if (is_subtype (local_cls, "QAction"))
      {
         var->alt_create = type_name;
         var->alt_create_owner = true;
      }
      else if (is_subtype (local_cls, "QLayout"))
      {
         var->alt_create = type_name;
      }
   }
   if (var->alt_setup == "")
   {
      if (is_subtype (target_cls, "QWidget"))
      {
         if (is_subtype (local_cls, "QLayout"))
         {
            var->alt_setup = "setLayout";
         }
      }
   }
   if (is_subtype (target_cls, "QLayout"))
   {
      if (is_subtype (local_cls, "QLayout"))
      {
         var->alt_setup = "addLayout";
      }
      else if (is_subtype (local_cls, "QWidget"))
      {
         var->alt_setup = "addWidget";
      }
   }
   if (is_subtype (target_cls, "QMenuBar") && is_subtype (local_cls, "QMenu"))
   {
      var->alt_setup = "addMenu";
   }
   else if (is_subtype (local_cls, "QAction"))
   {
      var->alt_setup = "addAction";
   }
   else if (is_subtype (target_cls, "QTabWidget"))
   {
      var->alt_setup = "addTab";
      var->alt_setup_param = quoteStr (var->item_name);
   }
   else if (is_subtype (target_cls, "QTreeWidget"))
   {
      var->alt_setup = "addTopLevelItem";
   }
   else if (is_subtype (target_cls, "QToolBar") || is_subtype (target_cls, "QStatusBar") || is_subtype (target_cls, "QSplitter"))
   {
      var->alt_setup = "addWidget";
   }
   else if (is_subtype (target_cls, "QWidget") && is_subtype (local_cls, "QWidget"))
   {
   }
   else if (target_cls != nullptr && is_subtype (local_cls, "QWidget"))
   {
      var->alt_setup = "addWidget";
   }
}

// Qt connect

void CmmQtCompiler::custom_open_with_stat (CmmWithStat * stat)
{
   //  expression { ... } --> open scope for function called by signal

   super::custom_open_with_stat (stat);
   
   CmmSimpleDecl * method = with_signal (stat);
   if (method != nullptr)
   {
      stat->remember_method = method;
      CmmScope * local_scope = createLocalScope ();
      local_scope->independent_scope = true;
      openScope (local_scope);
   }
}

void CmmQtCompiler::custom_close_with_stat (CmmWithStat * stat)
{
   //  expression { ... } --> close scope

   CmmSimpleDecl * method = stat->remember_method;
   if (method != nullptr)
   {
      closeScope ();
      method->body = stat->body; // now stat->body is valid
   }
   super::custom_close_with_stat (stat);
}

void CmmQtCompiler::custom_simple_statement (CmmSimpleStat * stat)
{
   //  only_variable_name ; --> move variable to this location

   CmmExpr * expr = stat->inner_expr->toExpr ();
   if (expr != nullptr && expr->kind == simpleName)
   {
      CmmDecl * decl = expr->item_decl;
      if (decl != nullptr && decl->kind == simpleDecl)
      {
         // only variable name => move variable

         CmmSimpleDecl * var = decl->toSimpleDecl ();
         if (var->move_variable)
            warning ("Variable already moved: " + decl->item_name);
         // move variable

         stat->move_statement = true;
         var->move_variable = true;
         var->item_place = display.top ();
         place_variable (var);
         rearrange_variable (var);
      }
   }
}

void CmmQtCompiler::rearrange_variable (CmmSimpleDecl * var)
{
   // move variable to this location

   if (var->body != nullptr)
   {
      for (CmmItem * stat = var->body->body->first; stat != nullptr; stat = stat->next)
      {
         if (CmmWithStat * with_stat = stat->toWithStat ())
         {
            custom_open_with_stat (with_stat);
         }
         if (CmmSimpleDecl * simple_item = stat->toSimpleDecl ())
         {
            if (! simple_item->is_function)
                  rearrange_variable (simple_item);
         }
      }
   }
}

/* --------------------------------------------------------------------- */

CLOSE_NAMESPACE

/* kate: indent-width 1; show-tabs true; replace-tabs true; remove-trailing-spaces all */
