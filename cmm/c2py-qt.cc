
/* c2py-qt.cc - Python (PyQt / PySide) output with Qt owner blocks: properties as setters,
   handlers connected to signals, variables created and placed into their owner
   (moved from qview/code-c2py.cc; alt_* / prop_* fields are set by CmmQtCompiler
   in qt-comp.cc) */

#include "c2py-qt.h"
#include "str.h"
#include "collection.h"
#include "dictionary.h"

OPEN_NAMESPACE

static string quoteString (string s) { return quoteStr (s); } // cecko: static - stejna funkce je v ../cmm/c2py.cc

/* ---------------------------------------------------------------------- */

/* ---------------------------------------------------------------------- */

void ToQtPy::custom_prefix (CmmDecl * obj)
{
    // send ("/*custom_prefix*/");
    CmmScope * ctx = obj->item_context;
    Sequence < CmmDecl * > objects ;
    if (ctx != nullptr && ctx->kind != classDecl && ! ctx->independent_scope) // !?
    {
        CmmSimpleDecl * simple = ctx->toSimpleDecl ();
        // (a parameter of a constructor: is_constructor, not is_function)
        if (simple != nullptr && (simple->is_function || simple->is_constructor || simple->is_destructor))
        {
            ctx = nullptr;
        }
        else
        {
            if (!ctx->hidden_scope)
                objects.insertFirst (ctx);
            ctx = ctx->item_context;
        }
        // cout << "LOOP " << endl;
    }
    if (ctx != nullptr && ctx->kind == classDecl)
    {
        send ("self");
        put_dot ();
    }
    int cnt = objects.size ();
    for (int inx = 0; inx < cnt; inx ++)
    {
        CmmDecl * obj = objects .get (inx);
        if (obj != nullptr && obj->item_name != "") // !? global
        {
           // send ("/*name*/");
           put_name (obj);
           put_dot ();
        }
    }
    // send ("/*end_custom_prefix*/");
}

bool ToQtPy::custom_assign (CmmAssignmentExpr * expr)
{
    bool done = false;
    if (expr->alt_get ()->alt_connect != "")
    {
        custom_connect (expr);
        done = true;
    }


    CmmSimpleDecl * decl = convSimpleDecl (expr->left->item_decl);
    if (decl != nullptr && decl->prop_write  != "" && !done)
    {
        // custom_prefix (expr->left->item_decl);
        CmmAccessExpr * field_expr = expr->left->toAccessExpr();
        if (field_expr != nullptr)
        {
            send_expr (field_expr->left);
            put_dot ();
        }
        else
        {
            put_expr_owner (expr->left);
            // send_expr (expr->left);
            // put_dot ();
        }
        send (decl->prop_write);
        send ("(");
        if (decl->prop_index != "")
        {
            send (decl->prop_index);
            send (",");
        }
        string param = decl->item_name ; // !?
        if (param == "icon")
        {
            send ("QIcon");
            put_dot ();
            send ("fromTheme");
            send ("(");
            send_expr (expr->right);
            send (")");
        }
        else if (param == "foreground" || param == "background")
        {
            send ("QColor");
            send ("(");
            send_expr (expr->right);
            send (")");
        }
        else if (param == "shortcut")
        {
            send ("QKeySequence");
            send ("(");
            send_expr (expr->right);
            send (")");
        }
        else
        {
            send_expr (expr->right);
        }
        send (")");
        style_new_line ();
        done = true;
    }
    return done;
}

void ToQtPy::custom_connect (CmmItem *expr)
{
    addBlockItem ();
    if (expr->alt_get ()->alt_connect_owner)
    {
       put_owner_scope (expr->alt_get ()->alt_connect_expr->item_owner);
    }
    else
    {
       send_expr (expr->alt_get ()->alt_connect_expr);
    }
    put_dot ();
    send (expr->alt_get ()->alt_connect_signal);
    put_dot ();
    send ("connect");
    send ("(");
    send ("self");
    put_dot ();
    send (expr->alt_get ()->alt_connect);
    send (")");
    style_new_line ();
}

void ToQtPy::put_place (CmmSimpleDecl * var)
{
    #if 0
    if (var->item_place != nullptr && var->item_place->kind == classDecl)
        send ("self");
    else if (var->item_place == nullptr)
        send ("self");
    else
    #endif
    #if 0
    if (var->item_place != nullptr)
    {
        custom_prefix (var->item_place);
        put_name (var);
    }
    #endif 
    // (a variable placed directly in the class: the object itself, as this in c2cpp-qt.cc)
    CmmScope * place = var->item_place;
    if (place != nullptr && (place->owner_var != nullptr || place->owner_expr != nullptr))
       put_owner_scope (place);
    else
       send ("self");
}

void ToQtPy::put_variable (CmmSimpleDecl * var)
{
    custom_prefix (var);
    put_name (var);
}

bool ToQtPy::custom_variable_initialization (CmmSimpleDecl * var)
{
    bool done = false;
    string special = var->alt_create;
    if (special == "")
    {
        special = var->alt_init;
    }
    if (special != "")
    {
        if (hasPrefix (special, "<")) // cecko: hasPrefix (string, string)
        {
            if (special == "<menuBar>")
            {
                send ("self.menuBar ()");
                done = true;
            }
            else if (special == "<addToolBar>")
            {
                send ("self.addToolBar (\"\")");
                done = true;
            }
            else if (special == "<statusBar>")
            {
                send ("self.statusBar ()");
                done = true;
            }
            else if (special == "<addMenu>")
            {
                send ("self.addMenu (\"\")");
                done = true;
            }
            else if (special == "<addAction>")
            {
                send ("self.addAction (\"\")");
                done = true;
            }
            else if (special == "<empty_qstring>")
            {
                if (use_py2_qt4)
                    send ("QString ()");
                else
                    send ("""");
                done = true;
            }
            else if (special == "<empty_qstringlist>")
            {
                if (use_py2_qt4)
                    send ("QStringList ()");
                else
                    send ("[ ]");
                done = true;
            }
            else if (special == "<empty_qlist>")
            {
                send ("[ ]");
                done = true;
            }
            else if (special == "<empty_qvector>")
            {
                send ("[ ]");
                done = true;
            }
            else if (special == "<empty_qmap>")
            {
                send ("{ }");
                done = true;
            }
        }
        else
        {
            send (special);
            send ("(");
            if (var->alt_create_owner)
                send ("self");
            if (var->alt_create_place)
                put_place (var);
            send (")");
            done = true;
        }
    }
    if (!done)
    {
        string type_name = get_foreign_var_type (var);
        if (type_name == "QJsonObject")
        {
            send ("{");
            send ("}");
            done = true;
        }
        if (type_name == "QJsonArray")
        {
            send ("[");
            send ("]");
            done = true;
        }
    }
    return done;
}

void ToQtPy::custom_variable_setup (CmmSimpleDecl * var)
{
    string special = var->alt_setup;
    if (special != "")
    {
        if (special == "<layout>")
        {
            send ("temp = QWidget (self)");
            style_new_line ();
            send ("temp.setLayout (");
            put_variable (var);
            send (")");
            style_new_line ();
            send ("self.setCentralWidget (temp)");
            style_new_line ();
        }
        else if (special == "<setCentralWidget>")
        {
            send ("self.setCentralWidget (");
            put_variable (var);
            send (")");
            style_new_line ();
        }
        else
        {
            string func_name = var->alt_setup;
            string func_param = var->alt_setup_param;
            put_place (var);
            put_dot ();
            send (func_name);
            send ("(");
            put_variable (var);
            if (func_param != "")
            {
                send (",");
                send (func_param);
            }
            send (")");
            style_new_line ();
        }
    }
}

string ToQtPy::get_name (CmmName * qual_name)
{
    string result = "";
    if (qual_name->kind == simpleName)
    {
        result = qual_name->toSimpleName()->id;
    }
    #if 0
    else if (qual_name->kind == specialName)
    {
        result = qual_name->spec_func->spec_name;
    }
    #endif
    else if (qual_name->kind == compoundName)
    {
        CmmCompoundName * name = qual_name->toCompoundName();
        result = get_name (name->left) + '.' + get_name (name->right);
    }
    else if (qual_name->kind == globalName)
    {
        result = "::" + get_name (qual_name->toGlobalName()->inner_name);
    }
    else if (qual_name->kind == destructorName)
    {
        result = '~' + get_name (qual_name->toDestructorName()->inner_name);
    }
    else if (qual_name->kind == templateName) // !? || (qual_name->kind == compoundName && qual_name->template_args != nullptr))
    {
        result = get_name (qual_name->toCompoundName()->left) + "< ??? >";
    }
    if (result == "")
    {
        result = "???";
    }
    return result;
}

string ToQtPy::get_expr_name (CmmExpr * expr)
{
    string result = "???";
    CmmName * name = expr->toName ();
    if (name != nullptr)
       result = get_name (name);
    return result;
}

string ToQtPy::get_declarator_name (CmmDeclarator * declarator)
{
    string result = "";
    while (declarator != nullptr)
    {
        CmmKind kind = declarator->kind;
        if (kind == nestedDeclarator ||
            kind == pointerDeclarator ||
            kind == referenceDeclarator ||
            kind == arrayDeclarator ||
            kind == functionDeclarator )
        {
           declarator = declarator->inner_declarator;
        }
        else
        {
            if (declarator->kind == basicDeclarator)
            {
                result = get_name (declarator->toBasicDeclarator()->qual_name);
            }
            declarator = nullptr;
        }
    }
    return result;
}

string ToQtPy::get_foreign_decl_type (CmmDecl * decl)
{
    string type_name = "";
    if (decl != nullptr)
    {
       // qview: Qt classes from QMetaObject in "(foreign)"; cmm.bin --qt-py: classes from the
       // gcc plugin header (qt5-widgets.h) are ordinary classes
       if (decl->item_context->item_qual == "(foreign)" || decl->toClass () != nullptr)
       {
           type_name = decl->item_name;
       }
    }
    return type_name;
}

string ToQtPy::get_foreign_var_type (CmmSimpleDecl * var)
{
    string type_name = "";
    if (var != nullptr)
    {
        type_name = get_foreign_decl_type (var->item_type->toDecl());
    }
    return type_name;
}

string ToQtPy::get_foreign_expr_type (CmmExpr * expr)
{
    string type_name = "";
    if (expr->item_type != nullptr)
    {
        CmmType * type = expr->item_type;
        if (CmmPointerDeclarator * ptr_type = type->toPointerDeclarator())
        {
           type = ptr_type->type_from;
        }
        if (CmmReferenceDeclarator * ref_type = type->toReferenceDeclarator())
        {
           type = ref_type->type_from;
        }
        type_name = get_foreign_decl_type (type->toDecl ());
    }
    return type_name;
}

void ToQtPy::expr_in_parenthesis (CmmExpr * expr)
{
    CmmKind kind = expr->kind;
    if (kind == simpleName ||
        kind == compoundName ||
        kind == globalName ||
        kind == thisExpr ||
        kind == subexprExpr ||
        kind == intValue ||
        kind == realValue ||
        kind == charValue ||
        kind == stringValue )
    {
        send_expr (expr);
    }
    else
    {
        send ("(");
        send_expr (expr);
        send (")");
    }
}

bool ToQtPy::shl_expr (CmmBinaryExpr * expr)
{
    bool done = false;

    CmmExpr * target = expr;
    Sequence <CmmExpr * > params;

    while (target->kind == shlExpr)
    {
        CmmBinaryExpr * bin_expr = target->toBinaryExpr();
        params.insertFirst (bin_expr->right);
        target = bin_expr->left;
    }

    if (get_foreign_expr_type (target) == "QStringList")
    {
        send_expr (target);
        if (params.size () == 1)
        {
            put_dot ();
            send ("append");
            send ("(");
            send_expr (params.get (0));
            send (")");
        }
        else
        {
            send ("+=");
            send ("[");
            int cnt = params.size ();
            for (int inx = 0; inx < cnt; inx ++)
            {
                if (inx > 0)
                    send (",");
                send_expr (params.get (inx));
            }
            send ("]");
        }
        done = true;
    }
    return done;
}

void ToQtPy::without_func (string func_name, CmmItem * param)
{
    CmmExpr * expr = param->toExpr ();
    if (expr != nullptr)
    {
       if (expr->kind == callExpr)
       {
           CmmCallExpr * call_expr = expr->toCallExpr ();
           if (call_expr->left->kind == simpleName && call_expr->left->toSimpleName()->id == func_name)
           {
               // remove func_name ( )
               // CmmDeclSect * params = call_expr->param_list;
               CmmItemSect * params = call_expr->param_list;
               if (params->first != nullptr && params->first->next == nullptr) // one parameter
               {
                   CmmExpr * expr2 = params->first->toExpr ();
                   if (expr2 != nullptr)
                   {
                       CmmCallExpr * call_expr2 = expr2->toCallExpr ();
                       if (call_expr2 != nullptr && call_expr2->param_list != nullptr && call_expr2->param_list->first == nullptr)
                       {
                          // remove function call without parameters
                          send_expr (call_expr2->left);
                       }
                       else
                       {
                          send_expr (call_expr);
                       }
                   }
                   else
                   {
                      send_expr (call_expr);
                   }
               }
               else
               {
                   send_expr (call_expr);
               }
           }
       }
       else

       #if 0
       if (expr->kind == signalSlotExpr)
       {
           put (expr->toSignalSlotExpr()->func_name);
       }
       else
       {
           send_expr (expr);
       }
       #endif

       send_expr (expr);
    }
}

bool ToQtPy::connect_func (CmmExpr * expr)
{
    bool result = false;
    if (expr->kind == simpleName)
    {
        string name = expr->toSimpleName()->id;
        if (name == "connect")
        {
            result = true;
        }
    }
    else if (expr->kind == compoundName)
    {
        CmmCompoundName * name = expr->toCompoundName ();
        CmmExpr * left = name->left;
        CmmExpr * right = name->right;
        if (left->kind == simpleName)
        {
            if (left->toSimpleName()->id == "QObject")
            {
                if (right->kind == simpleName)
                {
                    if (right->toSimpleName()->id == "connect")
                    {
                        // print ("CONNECT");
                        putLn ("# CONNECT");
                        result = true;
                    }
                }
            }
        }
    }
    return result;
}

void ToQtPy::put_param (CmmItem * param)
{
    // call parameters are expressions (send_parameter_declaration printed nothing for them)
    CmmExpr * expr = param->toExpr ();
    if (expr != nullptr)
       send_expr (expr);
    else
       send_parameter_declaration (param);
}


/*
void ToQtPy::put_params (CmmItemSect * params)
{
    send_parameter_declaration_list (params);
}
*/

void ToQtPy::put_params (CmmItemSect * params)
{
    send_expr_list (params);
}

void ToQtPy::put_param_in_parenthesis (CmmItem * param)
{
    CmmExpr * expr = param->toExpr ();
    if (expr != nullptr)
       expr_in_parenthesis (expr);
    else
       send_parameter_declaration (param);
}


bool ToQtPy::call_expr (CmmCallExpr * expr)
{
    bool done = false;
    // CmmDeclSect * params = expr->param_list;
    CmmItemSect * params = expr->param_list;

    int cnt = 0;
    {
        CmmItem * t = params->first;
        while (t != nullptr)
        {
           cnt ++;
           t = t->next;
        }
    }

    // printf ("format", a, b) => print ("format" % (a, b,), end = "")

    if (expr->left->kind == simpleName && expr->left->toSimpleName()->id == "printf" && cnt >= 1)
    {
        send ("print");
        send ("(");
        put_param (params->first);
        if (cnt > 1)
        {
            send ("%");
            send ("(");
            for (CmmItem * p = params->first->next; p != nullptr; p = p->next)
            {
                put_param (p);
                send (",");
            }
            send (")");
        }
        send (",");
        send ("end");
        send ("=");
        send (quoteString (""));
        send (")");
        return true;
    }

    // QString::number (x) => str (x)   (PyQt5 has no QString)

    if (CmmCompoundName * comp = expr->left->toCompoundName ())
    {
        CmmSimpleName * cls_name = comp->left != nullptr ? comp->left->toSimpleName () : nullptr;
        CmmSimpleName * func_name = comp->right != nullptr ? comp->right->toSimpleName () : nullptr;
        if (cls_name != nullptr && func_name != nullptr && cls_name->id == "QString" && func_name->id == "number" && cnt == 1)
        {
            send ("str");
            send ("(");
            put_param (params->first);
            send (")");
            return true;
        }
    }

    CmmAccessExpr * left = expr->left->toAccessExpr();
    if (left != nullptr)
    {

        if (left->alt_get ()->alt_display != "")
        {
            if (cnt == 1)
            {
                send_expr (left->left);
                put_dot ();
                send (left->alt_get ()->alt_display);
                send ("(");
                put_param (params->first);
                send (")");
                done = true;
            }
        }
        if (left->alt_get ()->alt_store != "")
        {
            if (cnt == 1)
            {
                put_param (params->first);
                send ("=");
                send_expr (left->left);
                put_dot ();
                send (left->alt_get ()->alt_store);
                send ("(");
                send (")");
                done = true;
            }
        }
        if (left->alt_get ()->alt_read_json != "")
        {
            if (cnt == 2)
            {
                put_param (params->first->next);
                send ("=");
                send_expr (left->left);
                send ("[");
                put_param (params->first);
                send ("]");
                put_dot ();
                send (left->alt_get ()->alt_read_json);
                send ("(");
                send (")");
                done = true;
            }
        }
        if (left->alt_get ()->alt_write_json != "")
        {
            if (cnt == 2)
            {
                send_expr (left->left);
                send ("[");
                put_param (params->first);
                send ("]");
                send ("=");
                put_param (params->first->next);
                done = true;
            }
        }
        if (left->alt_get ()->alt_read_xml != "")
        {
            if (cnt == 2)
            {
                put ("if");
                put ("(");
                send_expr (left->left);
                put_dot ();
                send ("hasAttribute");
                send ("(");
                put_param (params->first);
                send (")");
                put (")");
                put ("{");
                put_param  (params->first->next);
                send ("=");
                send_expr (left->left);
                put_dot ();
                send ("value");
                send ("(");
                put_param (params->first);
                send (")");
                put_dot ();
                send (left->alt_get ()->alt_read_xml);
                send ("(");
                send (")");
                put (";");
                put ("}");
                done = true;
            }
        }
        if (left->alt_get ()->alt_write_xml != "")
        {
            if (cnt == 2)
            {
                send_expr (left->left);
                put_dot ();
                send ("writeAttribute");
                send ("(");
                put_param  (params->first);
                send (",");
                put_param (params->first->next);
                send (")");
                done = true;
            }
        }

        // QString::number

        if (left->kind == compoundName)
        {
            string name = get_name (left->toCompoundName());
            if (name == "QString.number")
            {
                send ("str");
                send ("(");
                put_params (params);
                send (")");
                done = true;
            }
            else if (name == "QFileDialog.getOpenFileName" || name == "QFileDialog.getSaveFileName")
            {
                send_expr (left);
                send ("(");
                put_params (params);
                send (")");
                send ("[");
                send ("0");
                send ("]");
                done = true;
            }
        }

        // QString ()

        if (left->kind == simpleName)
        {
            if (left->toSimpleName()->id == "QString")
            {
                send ("str");
                send ("(");
                put_params (params);
                send (",");
                send (quoteString ("latin1"));
                send (",");
                send ("errors");
                send ("=");
                send (quoteString ("ignore"));
                send (")");
                done = true;
            }
        }

        // connect

        if (connect_func (left))
        {
            if (cnt == 3)
            {
                put_param (params->first);
                put_dot ();
                without_func ("SIGNAL", params->first->next);
                put_dot ();
                send ("connect");
                send ("(");
                without_func ("SLOT", params->first->next->next);
                send (")");
                done = true;
            }
            if (cnt == 4)
            {
                put_param (params->first);
                put_dot ();
                without_func ("SIGNAL", params->first->next);
                put_dot ();
                send ("connect");
                send ("(");
                put_param (params->first->next->next);
                put_dot ();
                without_func ("SLOT", params->first->next->next->next);
                send (")");
                done = true;
            }
        }

       // super

       #if 0

       if (expr->left->class_member != nullptr)
       {
           send ("super");
           send ("(");
           send (expr->left->class_member->item_name);
           send (",");
           send ("self");
           send (")");
           put_dot ();
           send_expr (expr->left->right);
           send ("(");
           send_expr_list (expr->param_list);
           send (")");
           done = true;
       }
       #endif

       // target.field (params)

       if (left->kind == fieldExpr || left->kind == ptrFieldExpr)
       {
           CmmExpr * target = left->left; // object (s in s.trimmed ()), not the access expression
           CmmSimpleName * field_name = left->field_name->toSimpleName();
           string field = field_name->id;
           string type_name = get_foreign_expr_type (target);
           string subst = "";

           bool byte_array_type = type_name == "QByteArray";
           bool string_type = type_name == "QString";
           bool list_type = type_name == "QList";
           bool string_list_type = type_name == "QStringList";
           bool variant_type = type_name == "QVariant";

           if (string_type || byte_array_type)
           {
               if (cnt == 0)
               {
                   if (field == "trimmed")
                   {
                       subst = "strip";
                   }
                   if (field == "toUpper")
                   {
                       subst = "upper";
                   }
                   if (field == "toLower")
                   {
                       subst = "lower";
                   }
               }
               if (cnt == 1)
               {
                   if (field == "startsWith")
                   {
                       subst = "startswith";
                   }
                   if (field == "endsWith")
                   {
                       subst = "endswith";
                   }
               }
               if (field == "indexOf" && (cnt == 1 || cnt == 2))
               {
                   subst = "find";
               }
           }
           if (string_type)
           {
               if (field == "toLatin1" && cnt == 0)
               {
                   send ("bytes");
                   send ("(");
                   send_expr (target);
                   send (",");
                   send ("encoding");
                   send ("=");
                   send (quoteString ("latin1"));
                   send (")");
                   done = true;
               }
           }
           if (string_type || byte_array_type)
           {
               if (field == "length")
               {
                   if (cnt == 0)
                   {
                       send ("len");
                       send ("(");
                       send_expr (target);
                       send (")");
                       done = true;
                   }
               }
           }
           if (list_type || string_list_type)
           {
               if (field == "indexOf" && (cnt == 1 || cnt == 2))
               {
                   subst = "index";
               }
               if (field == "length" || field == "size" || field == "count")
               {
                   if (cnt == 0)
                   {
                       send ("len");
                       send ("(");
                       send_expr (target);
                       send (")");
                       done = true;
                   }
               }
               if (field == "at" && cnt == 1)
               {
                   send_expr (target);
                   send ("[");
                   put_param (params->first);
                   send ("]");
                   done = true;
               }
           }
           if (string_type || byte_array_type || list_type || string_list_type)
           {
               if (field == "mid")
               {
                   if (cnt == 2)
                   {
                       send_expr (target);
                       send ("[");
                       put_param (params->first);
                       send (":");
                       put_param_in_parenthesis (params->first);
                       send ("+");
                       put_param_in_parenthesis (params->first->next);
                       send ("]");
                       done = true;
                   }
               }
               if (field == "isEmpty")
               {
                   if (cnt == 0)
                   {
                       send ("len");
                       send ("(");
                       send_expr (target);
                       send (")");
                       send ("==");
                       send ("0");
                       done = true;
                   }
               }
           }
           if (string_type || byte_array_type || list_type || string_list_type || type_name == "QJsonObject")
           {
               if (cnt == 1)
               {
                   if (field == "contains")
                   {
                       send ("(");
                       put_param_in_parenthesis (params->first);
                       send ("in");
                       send_expr (target);
                       send (")");
                       done = true;
                   }
               }
           }
           if (string_type || byte_array_type)
           {
               if (cnt == 1)
               {
                   if (field == "left")
                   {
                       send_expr (target);
                       send ("[");
                       send (":");
                       put_param (params->first);
                       send ("]");
                       done = true;
                   }
                   if (field == "right")
                   {
                       send_expr (target);
                       send ("[");
                       send (":");
                       send ("-");
                       put_param_in_parenthesis (params->first);
                       send ("]");
                       done = true;
                   }
               }
           }
           if (variant_type)
           {
               if (cnt == 0)
               {
                   if (field == "toBool" ||
                       field == "toString" ||
                       field == "toInt" ||
                       field == "toDouble" ||
                       field ==  "value")
                   {
                       send_expr (target);
                       done = true;
                   }
               }
           }

           if (subst != "")
           {
               send_expr (target);
               put_dot ();
               send (subst);
               send ("(");
               put_params (params);
               send (")");
               done = true;
           }
       }
    }
    return done;
}

bool ToQtPy::field_or_ptr_expr (CmmAccessExpr * expr)
{
    bool done = false;
    #if 0
    if (expr->var_field || expr->str_field)
    {
        send_expr (expr->left);
        done = true;
    }
    #endif
    if (expr->field_name->toSimpleName()->id == "exec")
    {
        if (!use_qt6)
        {
            send_expr (expr->left);
            put_dot ();
            send ("exec_");
            done = true;
        }
    }
    if (expr->field_name->toSimpleName()->id == "raise")
    {
        send_expr (expr->left);
        put_dot ();
        send ("raise_");
        done = true;
    }
    return done;
}

bool ToQtPy::new_expr (CmmNewExpr * expr)
{
    bool done = false;
    // new QApplication (argc, argv)

    if (expr->type1 != nullptr)
    {
        if (expr->type1->type_spec->toSimpleName()->id == "QApplication")
        {
            Sequence <string> params;
            for (CmmItem * item = expr->init_list->first; item != nullptr; item = item->next)
            {
                CmmExpr * e = item->toExpr ();
                if (e != nullptr)
                {
                   string name = get_expr_name (e);
                   params.add (name);
                }
            }
            if (params.size () == 2 && params.get (0) == "argc" && params.get (1) ==  "argv")
            {
                send ("QApplication (sys.argv)");
                done = true;
            }
        }
    }

    return done;
}

bool ToQtPy::delete_expr (CmmDeleteExpr * expr)
{
    bool done = true;
    send_expr (expr->param);
    send ("=");
    send ("None");
    send (";");
    return done;
}

bool ToQtPy::modern_cast_expr (CmmModernCastExpr * expr)
{
    bool done = false;
    if (expr->cast_kind == dynamicCast)
    {
        //
        //           self.send ("dynamic_cast")
        //           self.send ("(")
        //           self.send_expr (expr.type.type_spec)
        //           self.send (",")
        //           self.send_expr (expr.param)
        //           self.send (")")
        //

        send ("(");
        send_expr (expr->param);
        send ("if");
        send ("isinstance");
        send ("(");
        send_expr (expr->param);
        send (",");
        // !? send_type_specifiers (expr->type->type_spec);
        send (")");
        send ("else");
        send ("None");
        send (")");
        done = true;
    }
    return done;
}

void ToQtPy::send_expr (CmmExpr * expr)
{
    bool done = false;

    // argc (parameter of main, main becomes  if __name__ == '__main__' :) => len (sys.argv)

    if (expr->kind == simpleName && expr->toSimpleName()->id == "argc")
    {
        CmmDecl * decl = expr->item_decl;
        CmmScope * ctx = decl != nullptr ? decl->item_context : nullptr;
        while (ctx != nullptr && ctx->hidden_scope)
           ctx = ctx->item_context;
        if (ctx != nullptr && ctx->item_name == "main")
        {
            send ("len");
            send ("(");
            send ("sys.argv");
            send (")");
            done = true;
        }
    }

    // assign

    if (! done && expr->kind == assignExpr)
    {
        done = custom_assign (expr->toAssignmentExpr());
    }

    // string and list methods

    if (expr->kind == callExpr)
    {
        done = call_expr (expr->toCallExpr());
    }

    // field

    if (expr->kind == fieldExpr || expr->kind == ptrFieldExpr)
    {
        done = field_or_ptr_expr (expr->toAccessExpr());
    }

    // shift left

    if (expr->kind == shlExpr)
    {
        done = shl_expr (expr->toBinaryExpr());
    }

    // new

    if (expr->kind == newExpr)
    {
        done = new_expr (expr->toNewExpr ());
    }

    // delete

    if (expr->kind == deleteExpr)
    {
        done = delete_expr (expr->toDeleteExpr());
    }

    // dynamic_cast

    if (expr->kind == modernCastExpr)
    {
        done = modern_cast_expr (expr->toModernCastExpr ());
    }

    // cast

    if (expr->kind == castExpr)
    {
        CmmCastExpr * cast_expr = expr->toCastExpr ();
        send_expr (cast_expr->left);
        send ("(");
        send_expr (cast_expr->right);
        send (")");
    }

    if (!done)
        super::send_expr (expr);
}

void ToQtPy::send_simple_declaration (CmmSimpleDecl * simple_decl)
{
    // int main (int argc, char * * argv)

    bool done = false;
    if (simple_decl->body != nullptr)
    {
        if (simple_decl->item_qual == "main")
        {
            putLn ("if __name__ == '__main__' :");
            style_indent ();
            send_compound_stat (simple_decl->body);
            style_unindent ();
            style_empty_line ();
            done = true;
        }
    }
    if (!done)
    {
        super::send_simple_declaration (simple_decl);
    }
}

void ToQtPy::send_imports ()
{
    putLn ("#!/usr/bin/env python");
    putLn ("");
    putLn ("from __future__ import print_function");
    putLn ("");
    putLn ("import sys");
    putLn ("");
    if (use_pyside6)
    {
        putLn ("from PySide6.QtCore import *");
        putLn ("from PySide6.QtGui import *");
        putLn ("from PySide6.QtWidgets import *");
    }
    else if (use_pyside2)
    {
        putLn ("from PySide2.QtCore import *");
        putLn ("from PySide2.QtGui import *");
        putLn ("from PySide2.QtWidgets import *");
    }
    else if (use_pyqt6)
    {
        putLn ("from PyQt6.QtCore import *");
        putLn ("from PyQt6.QtGui import *");
        putLn ("from PyQt6.QtWidgets import *");
    }
    else if (use_pyqt5)
    {
        putLn ("from PyQt5.QtCore import *");
        putLn ("from PyQt5.QtGui import *");
        putLn ("from PyQt5.QtWidgets import *");
    }
    else if (0)
    {
        putLn ("from PyQt4.QtCore import *");
        putLn ("from PyQt4.QtGui import *");
    }
    else
    {
        putLn ("try :");
        style_indent ();
        putLn ("from PyQt5.QtCore import *");
        putLn ("from PyQt5.QtGui import *");
        putLn ("from PyQt5.QtWidgets import *");
        style_unindent ();
        putLn ("except :");
        style_indent ();
        putLn ("from PyQt4.QtCore import *");
        putLn ("from PyQt4.QtGui import *");
        style_unindent ();
    }
    style_empty_line ();
    //
    //        if self.compiler.using_modern_cast :
    //           self.putLn ("def dynamic_cast (cls, value) :")
    //           self.style_indent ()
    //           self.putLn ("if isinstance (value, cls) :")
    //           self.style_indent ()
    //           self.putLn ("return value")
    //           self.style_unindent ()
    //           self.putLn ("else :")
    //           self.style_indent ()
    //           self.putLn ("return None")
    //           self.style_unindent ()
    //           self.style_indent ()
    //           self.style_unindent ()
    //           self.putLn ("")
    //

}

void ToQtPy::send_program (CmmDeclSect * simple_decl)
{
    send_imports ();
    super::send_program (simple_decl);
}

/* ---------------------------------------------------------------------- */

#if 0

class ToExtPy : public ToQtPy
{
    void __init__ ()
    {
        super (ToExtPy, this)->__init__ ();
    }

    getattr get_expr_value (expr)
    {
        return expr->item_value;
    }

    get_expr_value get_cond_value (cond)
    {
        if (cond->kind == simpleStat)
        {
            return get_expr_value (cond->inner_expr);
        }
        else
        {
            return nullptr;
        }
    }

    void send_expr (expr)
    {
        bool done = false;
        // simple indentifier

        if (expr->kind == simpleName)
        {
            if (hasattr (expr, "item_decl"))
            {
                expr->item_value = get_expr_value (expr->item_decl);
                //  copy loop parameter

            }
        }
        // true or false constants

        getattr value = get_expr_value (expr);
        if (value != nullptr)
        {
            if (dynamic_cast <bool * > (value))
            {
                if (value == true)
                    send ("True");
                else if (value == false)
                    send ("False");
            }
            else if (dynamic_cast <str * > (value))
                sendStr (value);
            else
                send (str (value));
            done = true;
        }
        //  &&

        if (expr->kind == logAndExpr)
        {
            getattr left = get_expr_value (expr->left);
            if (left != nullptr)
            {
                if (left)
                {
                    send_expr (expr->right);
                    done = true;
                }
                else
                {
                    send ("False");
                    done = true;
                }
            }
        }
        //  ||

        if (expr->kind == logOrExpr)
        {
            left = get_expr_value (expr->left);
            if (left != nullptr)
            {
                if (!left)
                {
                    send_expr (expr->right);
                    done = true;
                }
                else
                {
                    send ("True");
                    done = true;
                }
            }
        }
        // function call

        if (expr->kind == callExpr)
        {
            if (expr->skip_code)
            {
                done = true;
            }
            else
            {
                decl = expr->left->item_decl;
                if (decl != nullptr)
                {
                    if (decl->mod_call != nullptr)
                    {
                        call = decl->mod_call;
                        call (this, expr);
                        done = true;
                    }
                }
            }
        }
        if (!done)
            super (ToExtPy, this)->send_expr (expr);
    }

    void send_if_stat (stat)
    {
        bool done = false;
        get_expr_value value = get_cond_value (stat->cond);
        if (value != nullptr)
        {
            if (value)
            {
                send_stat (stat->then_stat);
                done = true;
            }
            else
            {
                if (stat->else_stat != nullptr)
                    send_stat (stat->else_stat);
                done = true;
            }
        }
        if (!done)
            super (ToExtPy, this)->send_if_stat (stat);
    }

    void send_for_stat (stat)
    {
        bool done = false;
        target = nullptr;
        if (stat->from_expr != nullptr)
        {
            expr = stat->from_expr;
            target = expr->item_decl;
        }
        if (stat->iter_expr != nullptr)
        {
            getattr value = get_expr_value (stat->iter_expr);
            if (value != nullptr)
            {
                for (item = value->first; item != nullptr; item = item->next)
                {
                    if (target != nullptr)
                    {
                        target->item_value = item;
                    }
                    style_new_line ();
                    send_stat (stat->body);
                }
                done = true;
            }
        }
        if (!done)
            super (ToExtPy, this)->send_for_stat (stat);
    }

    void send_simple_item (simple_item)
    {
        obj = simple_item;
        if (ignore_skip || (!obj->skip_code))
            super (ToExtPy, this)->send_simple_item (simple_item);
    }

    result parameter_names (func)
    {
        result = vector <> {};
        if (func->kind == functionDeclarator)
        {
            for (param = func->parameters->items->first; param != nullptr; param = param->next)
            {
                if (param->param_expr != nullptr && param->param_expr->item_value != nullptr)
                {
                    name = param->param_expr->item_value;
                }
                else
                {
                    name = get_name (param->type_spec->basic_name);
                }
                result->append (name);
            }
        }
        return result;
    }

    void custom_icon (cls, func)
    {
        result params = parameter_names (func);
        send ("self.__icon__");
        send ("=");
        send (quoteString (params[0]));
        putEol ();
    }

    void custom_property (cls, func)
    {
        if (!hasattr (cls, "properties"))
        {
            cls->properties = true;
            putLn ("self._properties_ = []");
        }
        result params = parameter_names (func);
        send ("self._properties_.append");
        send ("(");
        send (quoteString (params[0]));
        send (")");
        putEol ();
    }

    void custom_combine (cls, func)
    {
        if (!hasattr (cls, "combine"))
        {
            cls->combine = true;
            putLn ("self.__combine__ = []");
        }
        result params = parameter_names (func);
        send ("self.__combine__.append");
        send ("((");
        send (quoteString (params[0]));
        send (",");
        send ("self");
        put_dot ();
        send (params[1]);
        send ("))");
        putEol ();
    }

    void custom_construction (cls)
    {
        for (item = cls->item_list->first; item != nullptr; item = item->next)
        {
            if (dynamic_cast <Variable * > (item) && item->is_function)
            {
                func = item;
                if (func->item_name == "icon_")
                    custom_icon (cls, func);
                if (func->item_name == "combine")
                    custom_combine (cls, func);
                if (func->item_name == "property")
                    custom_property (cls, func);
            }
        }
    }

    // CmmExtensionStat

    void send_extension_stat (stat)
    {
        name = stat->name;
        param = stat->param;
        if (name == "empty_line")
            style_empty_line ();
        else if (name == "comment")
        {
            put ("# " + param);
            putEol ();
        }
        else if (name == "code")
        {
            if (stat->into_expr != nullptr)
            {
                send_expr (stat->into_expr);
                send (".");
                send ("append");
                send ("(");
            }
            if (stat->store_expr != nullptr)
            {
                send_expr (stat->store_expr);
                if (stat->into_expr != nullptr)
                    send (":=");
                else
                    send ("=");
            }
            send ("code");
            send ("(");
            indent ();
            new_line ();
            for (line : stat->ext_source->split ('\n'))
            {
                send (quoteString (line));
                new_line ();
            }
            unindent ();
            if (stat->into_expr != nullptr || stat->store_expr != nullptr)
            {
                send (",");
                send ("no_send");
                send ("=");
                send ("True");
            }
            send (")");
            if (stat->into_expr != nullptr)
                send (")");
            new_line ();
        }
        else if (name == "kit_block")
        {
            for (item = stat->items->first; item != nullptr; item = item->next)
                send_declaration (item);
        }
        else if (name == "nested_module")
        {
            new_line ();
            fileName = param;
            putLn ("from " + fileName + " import *");
            style_empty_line ();
            fileName = fileName + ".py";
            if (win != nullptr)
            {
                fileName = win->outputFileName (fileName);
                win->joinProject (fileName);
                print ("WRITE", fileName);
                output = Output ();
                output->open (fileName);
                save_redirect = redirect;
                redirect = output;
                send_imports ();
                for (item = stat->items->first; item != nullptr; item = item->next)
                {
                    if (item->kind != emptyStat)
                        send_declaration (item);
                }
                redirect = save_redirect;
                output->close ();
            }
        }
    }

};

/* ---------------------------------------------------------------------- */

class ToCustomPy : public ToExtPy
{
    void ToCustomPy ()
    {
        super (ToCustomPy, this)->__init__ ();
    }
};

#endif

CLOSE_NAMESPACE

/* ---------------------------------------------------------------------- */

/* kate: indent-width 1; show-tabs true; replace-tabs true; remove-trailing-spaces all */
