
#include "c2py.h"
#include "comp.h"
#include "str.h"
#include "collection.h"
#include "dictionary.h"
// #include "qt-utils.h"

OPEN_NAMESPACE

/* ---------------------------------------------------------------------- */

typedef CmmStat CmmCond;

string quoteString (string s) { return quoteStr (s); }

ToPy::ToPy ()
{
    /*
    compiler = nullptr;
    builder = nullptr;
    win = nullptr;
    class_stack = vector <> {};
    empty_stack = vector <> {false};
    bool ignore_skip = false;
    */
}

void ToPy::openBlock ()
{
    empty_stack.push (true);
}

void ToPy::addBlockItem ()
{
    if (!empty_stack.empty ()) // !?
    {
       empty_stack.pop ();
       empty_stack.push (false);
    }
    // empty_stack [empty_stack.size() - 1] = false;
}

void ToPy::closeBlock ()
{
    bool empty = empty_stack.top ();
    empty_stack.pop ();
    if (empty)
    {
        send ("pass");
        style_new_line ();
        addBlockItem ();
    }
}

void ToPy::put_dot ()
{
    style_no_space ();
    send (".");
    style_no_space ();
}

void ToPy::custom_prefix (CmmDecl * obj)
{
    CmmScope * ctx = obj->item_context;
    if (ctx != nullptr && ctx->kind == classDecl)
    {
        send ("self");
        put_dot ();
    }
}

void ToPy::put_name (CmmDecl * obj)
{
    if (obj != nullptr && obj->item_name != "") // !?
    {
       send (obj->item_name);
       #if 0
       if (obj->mod_rename != nullptr)
           addUsage (obj->mod_rename, obj);
       else
       #endif
       markUsage (obj);
    }
}

void ToPy::put_dot_name (CmmExpr * above_expr, CmmName * expr)
{
    bool done = false;

    // read function

    CmmSimpleDecl * decl = convSimpleDecl (expr->item_decl);
    if (decl != nullptr && decl->prop_read != "")
    {
        send (decl->prop_read);
        done = true;
    }

    if (! done)
    {
        CmmDecl * decl = expr->item_decl;
        if (decl != nullptr)
        {
            put_name (decl);
        }
        else if (expr->kind == simpleName)
        {
            send (expr->toSimpleName()->id);
        }
    }
}

void ToPy::put_owner_scope (CmmScope * scope)
{
   if (scope->owner_var != nullptr || scope->owner_expr != nullptr)
   {
       if (scope->owner_parenthesis)
       {
           send ("(");
       }
       if (scope->owner_var != nullptr)
       {
           custom_prefix (scope->owner_var);
           put_name (scope->owner_var);
       }
       else
       {
           send_expr (scope->owner_expr);
       }
       if (scope->owner_parenthesis)
       {
           send (")");
       }
   }
}

void ToPy::put_expr_owner (CmmExpr * expr)
{
    // (an owner that is a class and no variable - a name used in a method written outside
    //  of the class - prints nothing: no dot, the prefix is self)
    CmmScope * scope = expr->item_owner;
    if (scope != nullptr && (scope->owner_var != nullptr || scope->owner_expr != nullptr))
    {
        put_owner_scope (scope);
        put_dot ();
    }
}

void ToPy::send_simple_name (CmmSimpleName * expr)
{
    string ident = expr->id;
    if (ident == "true")
    {
       send ("True");
    }
    else if (ident == "false")
    {
       send ("False");
    }
    else if (ident == "NULL" || ident == "null" || ident == "nullptr")
    {
       send ("None");
    }
    else
    {
        // add identifier/expression from with statement

        put_expr_owner (expr);
        put_dot_name (nullptr, expr);
    }
}

void ToPy::send_qualified_name (CmmExpr * expr)
{
    if (expr->kind == simpleName)
    {
        CmmSimpleName * simple_name = expr->toSimpleName ();
        if (declarator_name)
        {
        }
        else if (simple_name->item_decl != nullptr)
        {
            CmmScope * owner = simple_name->item_owner;
            if (owner == nullptr || (owner->owner_var == nullptr && owner->owner_expr == nullptr))
                custom_prefix (simple_name->item_decl);
        }
        else if (class_stack.size () != 0)
        {
            // member declared later in the class (a Qt handler in an owner block uses a widget
            // declared below it): unresolved while parsing, the class is complete now
            CmmClass * cls = class_stack.last ();
            if (cls->item_dict.contains (simple_name->id))
            {
                send ("self");
                put_dot ();
            }
        }
    }

    if (expr->kind == simpleName)
    {
        send_simple_name (expr->toSimpleName());
    }
    else if (expr->kind == globalName)
    {
        send_qualified_name (expr->toGlobalName()->inner_name);
    }
    else if (expr->kind == compoundName)
    {
        CmmCompoundName * comp_name = expr->toCompoundName ();
        send_qualified_name (comp_name->left);
        put_dot ();
        // A::b - member of A, not of self (QIcon::setThemeName => QIcon.setThemeName, not QIcon.self.)
        if (CmmSimpleName * right = comp_name->right->toSimpleName ())
            send_simple_name (right);
        else
            send_qualified_name (comp_name->right);
    }
    #if 0
    else if (expr->kind == contName)
        send_simple_name (expr);
    #endif
}

void ToPy::send_expr_list (CmmItemSect * param)
{
    bool first = true;
    for (CmmItem * item = param->first; item != nullptr; item = item->next)
    {
        if (! first) // cecko: ! misto not (samopreklad)
            send (",");
        first = false;
        // (the generated send_versatile_expr does not know the binary expressions:
        //  the argument of f (x + 1) was lost, as in ToCpp::send_versatile_expr)
        if (CmmExpr * expr = item->toExpr ())
            send_expr (expr);
        else
            send_versatile_expr (item);
    }
}

void ToPy::send_nested_stat (CmmItem * stat)
{
    style_indent ();
    if (stat->kind == compoundStat)
    {
        send_compound_stat (stat->toCompoundStat ());
    }
    else
    {
        openBlock ();
        send_stat (stat);
        closeBlock ();
    }
    style_unindent ();
}

void ToPy::send_empty_stat (CmmEmptyStat * stat)
{
}

void ToPy::send_compound_stat (CmmCompoundStat * stat)
{
    openBlock ();
    send_compound_statements (stat);
    closeBlock ();
}

void ToPy::send_compound_statements (CmmCompoundStat * stat)
{
    for (CmmItem * item = stat->body->first; item != nullptr; item = item->next)
    {
        if (item->kind != emptyStat)
            send_stat (item);
    }
}

void ToPy::send_if_stat (CmmIfStat * stat)
{
    addBlockItem ();
    send ("if");
    send_condition (stat->cond, /* no_init = */ false, /* extra_init = */ true);
    send (":");
    style_new_line ();
    send_nested_stat (stat->then_stat);
    if (stat->else_stat != nullptr)
    {
        send ("else");
        send (":");
        style_new_line ();
        send_nested_stat (stat->else_stat);
    }
}

void ToPy::send_while_stat (CmmWhileStat * stat)
{
    addBlockItem ();
    send ("while");
    send_condition (stat->cond, /* no_init = */ false, /* extra_init = */ true);
    send (":");
    style_new_line ();
    send_nested_stat (stat->body);
}

void ToPy::send_for_stat (CmmForStat * stat)
{
    addBlockItem ();
    if (stat->iter_expr != nullptr)
    {
        //  for ( from_expr : iter_expr ) body

        send ("for");
        if (stat->from_expr != nullptr)
            send_condition (stat->from_expr, /* no_init = */ true);
        send ("in");
        send_expr (stat->iter_expr);
        send (":");
        style_new_line ();
        send_nested_stat (stat->body);
    }
    else
    {
        //  for ( from_expr ; cond_expr ;  step_expr ) body

        if (stat->from_expr != nullptr)
            send_condition (stat->from_expr);
        style_new_line ();
        send ("while");
        if (stat->cond_expr != nullptr)
            send_expr (stat->cond_expr);
        else
            send ("True");
        send (":");
        style_new_line ();
        style_indent ();
        send_stat (stat->body);
        if (stat->step_expr != nullptr)
        {
            send_expr (stat->step_expr);
            style_new_line ();
        }
        style_unindent ();
    }
}

void ToPy::send_switch_stat (CmmSwitchStat * stat)
{
}

void ToPy::send_return_stat (CmmReturnStat * stat)
{
    addBlockItem ();
    send ("return");
    if (stat->return_expr != nullptr)
        send_expr (stat->return_expr);
    style_new_line ();
}

bool ToPy::stream_io (CmmSimpleStat * stat)
{
    bool done = false;
    CmmItem * expr = stat->inner_expr;
    if (expr->kind == shlExpr)
    {
        CmmItem * temp = expr;
        Sequence < CmmExpr * > args; // cecko: Sequence misto vector (samopreklad)
        while (temp->kind == shlExpr)
        {
            // CmmBinaryExpr * shift = temp->toBinaryExpr ();
            CmmBinaryExpr * shift = dynamic_cast < CmmBinaryExpr * > (temp);
            args.insertFirst (shift->right);
            temp = shift->left;
        }
        if (temp->kind == simpleName)
        {
            CmmSimpleName * simple = temp->toSimpleName ();
            if (simple->id == "cout")
            {
                done = true;
                send ("print");
                send ("(");
                bool any = false;
                bool endl = false;
                for (CmmExpr * item : args)
                {
                    if (item->kind == simpleName && item->toSimpleName ()->id == "endl")
                    {
                        endl = true;
                    }
                    else
                    {
                        if (any)
                            send (",");
                        any = true;
                        send_expr (item);
                    }
                }
                if (any)
                    send (",");
                any = true;
                send ("sep");
                send ("=");
                send (quoteString (""));
                if (!endl)
                {
                    if (any)
                        send (",");
                    send ("end");
                    send ("=");
                    send (quoteString (""));
                }
                send (")");
                putEol ();
                addBlockItem ();
            }
        }
    }
    return done;
}

void ToPy::send_simple_stat (CmmSimpleStat * stat)
{
    bool done = stream_io (stat);
    if (!done)
    {
        addBlockItem ();
        send_expr (stat->inner_expr);
        style_new_line ();
        // CmmExtensionStat

        CmmItem * expr = stat->inner_expr;
        #if 0
        for (item = expr->following_items->first; item != nullptr; item = item->next)
            send_declaration (item);
        #endif
    }
}

void ToPy::send_with_stat (CmmWithStat * stat)
{
   custom_with_statement (stat);
}

void ToPy::custom_with_statement (CmmWithStat * stat)
{
}

void ToPy::send_simple_declaration (CmmSimpleDecl * simple_decl)
{
   send_simple_item (simple_decl);
}

void ToPy::send_simple_item (CmmSimpleDecl * simple_item)
{
    // (a constructor has is_constructor, not is_function)
    if (!simple_item->is_function && !simple_item->is_constructor && !simple_item->is_destructor)
    {
        CmmSimpleDecl * var = simple_item;
        if (convClass (var->item_context) == nullptr)
        {
            // variable, but not class member

            if (var->body != nullptr)
                style_empty_line ();
            addBlockItem ();
            variable_declarator (var->declarator);
            if (!var->no_init)
                 variable_initialization (var);
            if (!var->cont_line)
                 style_new_line ();
            custom_variable_setup (var);
            if (var->body != nullptr)
            {
                custom_variable_block (var);
                style_empty_line ();
            }
        }
    }
    else
    {
        CmmSimpleDecl * func = simple_item;
        if (func->body != nullptr)
        {
            if (!func->is_destructor)
            {
                // function or constructor implementation

                addBlockItem ();
                style_empty_line ();
                openSection (func);
                send ("def");
                if (func->is_constructor)
                {
                    send ("__init__");
                    // (the declarator of a constructor is only the list of the parameters)
                    CmmDeclarator * d = func->declarator;
                    if (d != nullptr && d->kind == constructorDeclarator)
                    {
                        send ("(");
                        send_parameter_declaration_list (d->toConstructorDeclarator ()->parameters);
                        send (")");
                    }
                    else
                        send_declarator (d);
                }
                else if (func->method_implementation)
                {
                    put_name (func);
                    send_func_specifier_list (func->declarator);
                }
                else
                    send_declarator (func->declarator);
                send (":");
                style_new_line ();
                style_indent ();
                openBlock ();
                if (func->is_constructor)
                    constructor_initializers (func->item_context->toClass(), func->toConstructorDecl ());
                send_compound_statements (func->body);
                closeBlock ();
                style_unindent ();
                style_empty_line ();
                closeSection ();
            }
        }
    }
}

void ToPy::variable_initialization (CmmSimpleDecl * var)
{
    if (var->init != nullptr)
        send_initializer (var->init, var->alt_get ()->extra_assign);
    else
    {
        if (var->alt_get ()->extra_assign)
            send (":=");
        else
            send ("=");
        if (var->construction_list.size () != 0)
            initialize_variable_with_value_list (var, var->construction_list);
        else
        {

            bool done = custom_variable_initialization (var);
            if (!done)
            {
                if (var->alt_init != "" && var->alt_init != "<null>")
                    initialize_variable_with_value (var);
                else
                {
                    Sequence <CmmExpr*> empty; // cecko: bez docasneho objektu Sequence <T> {} (samopreklad)
                    initialize_variable_with_value_list (var, empty, /* allow_pointer */ var->body != nullptr);
                }
            }
        }
    }
}

bool ToPy::custom_variable_initialization (CmmSimpleDecl * var)
{
    return false;
}

void ToPy::custom_variable_setup (CmmSimpleDecl * var)
{
}

void ToPy::custom_variable_block (CmmSimpleDecl * var)
{
}

void ToPy::send_condition (CmmItem * cond, bool no_init, bool extra_init)
{
    if (cond->kind == simpleStat)
    {
        CmmExpr * expr = cond->toSimpleStat()->inner_expr;
        expr->alt ()->extra_assign = extra_init;
        send_expr (expr);
    }
    else if (cond->kind == simpleDecl)
    {
        bool any = false;
        CmmSimpleDecl * item = cond->toSimpleDecl ();
        if (any)
            send (",");
        item->cont_line = true;
        item->no_init = no_init;
        item->alt ()->extra_assign = extra_init;
        send_simple_item (item);
        any = true;
    }
}


void ToPy::variable_declarator (CmmDeclarator * decl)
{
    while (decl->kind == nestedDeclarator ||
           decl->kind == pointerDeclarator ||
           decl->kind == referenceDeclarator ||
           decl->kind == arrayDeclarator ||
           decl->kind == functionDeclarator )
    {
       decl = decl->inner_declarator;
    }
    if (decl->kind == basicDeclarator)
    {
       CmmName * name = decl->toBasicDeclarator()->qual_name;
       bool save = declarator_name;
       declarator_name = true; // def pre (...), not def self.pre (...)
       send_qualified_name (name);
       declarator_name = save;
    }
}

void ToPy::send_declarator (CmmDeclarator * decl)
{
    CmmDeclarator * orig_decl = decl;
    while (decl->kind == nestedDeclarator ||
           decl->kind == pointerDeclarator ||
           decl->kind == referenceDeclarator ||
           decl->kind == arrayDeclarator ||
           decl->kind == functionDeclarator)
    {
       decl = decl->inner_declarator;
    }
    if (decl->kind == basicDeclarator)
    {
       CmmName * name = decl->toBasicDeclarator()->qual_name;
       bool save = declarator_name;
       declarator_name = true; // def pre (...), not def self.pre (...)
       send_qualified_name (name);
       declarator_name = save;
    }
    send_func_specifier_list (orig_decl);
}

void ToPy::send_func_specifier_list (CmmDeclarator * decl)
{
    while (decl->kind == nestedDeclarator ||
           decl->kind == pointerDeclarator ||
           decl->kind == referenceDeclarator ||
           decl->kind == arrayDeclarator)
    {
       decl = decl->inner_declarator;
    }
    if (decl->kind == functionDeclarator)
       send_function_specifier (decl->toFunctionDeclarator ());
}

void ToPy::send_function_specifier (CmmFunctionDeclarator * param)
{
    send ("(");
    send_parameter_declaration_list (param->parameters);
    send (")");
}

void ToPy::send_parameter_declaration_list (CmmDeclSect * param)
{
    bool any = false;
    if (class_stack.size () != 0)
    {
        send ("self");
        any = true;
    }
    for (CmmItem * item = param->first; item != nullptr; item = item->next)
    {
        if (any)
            send (",");
        any = true;
        send_parameter_declaration (item);
    }
}

void ToPy::send_parameter_declaration (CmmItem * param)
{
    if (param->kind == simpleDecl)
    {
        CmmSimpleDecl * simple_decl = param->toSimpleDecl ();
        send_declarator (simple_decl->declarator);
        if (simple_decl->init != nullptr)
            send_initializer (simple_decl->init);
    }
    else if (param->kind == simpleStat)
    {
        CmmItem * expr = param->toSimpleStat()->inner_expr;
        if (expr->kind == mulExpr)
            send_expr (expr->toBinaryExpr()->right);
    }
}

void ToPy::send_initializer (CmmInitializer * param, bool extra_assign)
{
    if (extra_assign)
        send (":=");
    else
        send ("=");
    send_initializer_item (param->value);
}

void ToPy::send_initializer_item (CmmInitItem * param)
{
    if (CmmInitSimple * simple = dynamic_cast <CmmInitSimple * > (param))
        send_expr (simple->inner_expr);
    else if (CmmInitList * list = dynamic_cast <CmmInitList * > (param))
        send_initializer_list (list);
}

void ToPy::send_initializer_list (CmmInitList * param)
{
    bool any = false;
    send ("[");
    style_indent ();
    for (CmmInitItem * item = param->first; item != nullptr; item = item->next)
    {
        if (any)
        {
            send (",");
            style_new_line ();
        }
        send_initializer_item (item);
        any = true;
    }
    style_unindent ();
    send ("]");
}

void ToPy::initialize_variable_with_value (CmmSimpleDecl * var)
{
    string special = var->alt_init;
    if (special == "<false>")
        send ("False");
    else if (special == "<char_zero>")
        send ("0");
    else if (special == "<zero>")
        send ("0");
    else if (special == "<float_zero>")
        send ("0.0");
    else if (special == "<double_zero>")
        send ("0.0");
    else if (special == "<empty_string>")
        send ("""");
    else if (special == "<empty_list>")
        send ("[ ]");
    else if (special == "<empty_dict>")
        send ("{ }");
    else if (special == "<null>")
        send ("None");
    else if (special == "<empty_qstring>")
    {
        if (use_py2_qt4)
            send ("QString ()");
        else
            send ("""");
    }
    else
        send ("None");
}

void ToPy::put_value_list (Sequence < CmmExpr * > value_list)
{
    bool any = false;
    int cnt = value_list.size ();
    for (int inx = 0; inx < cnt; inx ++)
    {
        if (any)
           send (",");
        send_expr (value_list.get (inx));
        any = true;
    }
}

void ToPy::initialize_variable_with_value_list (CmmSimpleDecl * var, Sequence <CmmExpr*> value_list, bool allow_pointer)
{
    CmmType * type = var->item_type;

    if (allow_pointer)
       if (CmmPointerDeclarator * ptr_type = type->toPointerDeclarator())
       {
           type = ptr_type->type_from;
       }

    CmmClass * cls = convClass (type);

    if (cls != nullptr && cls->item_name != "QString")
    {
        send (cls->item_name);
        send ("(");
        put_value_list (value_list);
        send (")");
    }
    else
    {
        int cnt = value_list.size ();
        if (cnt == 0)
        {
            initialize_variable_with_value (var);
        }
        else if (cnt == 1)
        {
            put_value_list (value_list);
        }
        else
        {
            send ("(");
            put_value_list (value_list);
            send (")");
            // compiler->warning_with_location (var, "Initialization with too many items");
        }
    }
    style_new_line ();
}

void ToPy::comment (string txt)
{
    style_empty_line ();
    send (quoteString (txt));
    style_new_line ();
}

void ToPy::initialize_base (CmmClass * cls, CmmMemberInitializer * item, bool add_parent)
{
    addBlockItem ();
    send ("super");
    send ("(");
    put_name (cls);
    send (",");
    send ("self");
    send (")");
    put_dot ();
    send ("__init__");
    send ("(");
    if (add_parent)
    {
        send ("parent");
        if (item != nullptr && item->params != nullptr && item->params->first != nullptr)
            send (",");
    }
    if (item != nullptr)
        send_expr_list (item->params);
    send (")");
    style_new_line ();
}

void ToPy::initialize_member (CmmSimpleDecl * var, CmmMemberInitializer * item)
{
    addBlockItem ();
    custom_prefix (var);
    put_name (var);
    send ("=");
    // (the value: one argument is the value itself, more are a call of the type)
    int n = 0;
    if (item->params != nullptr)
        for (CmmItem * p = item->params->first; p != nullptr; p = p->next) n ++;
    if (n == 1)
        send_expr_list (item->params);
    else if (n == 0)
    {
        Sequence <CmmExpr*> empty;
        initialize_variable_with_value_list (var, empty);
    }
    else
    {
        if (var->type_spec != nullptr)
            send_expr (var->type_spec);
        send ("(");
        send_expr_list (item->params);
        send (")");
    }
    style_new_line ();
}

void ToPy::constructor_initializers (CmmClass * cls, CmmConstructorDecl * func)
{
    Sequence < CmmMemberInitializer * > base_list;
    Sequence < CmmMemberInitializer * > var_list;
    Sequence < CmmSimpleDecl * > decl_list;
    StringCollection init_vars;
    // Dictionary < string , CmmSimpleDecl * > map;
    if (func != nullptr)
    {
        CmmCtorInitializer * ctor_init = func->ctor_init;
        if (ctor_init != nullptr)
        {
            for (CmmMemberInitializer * item = ctor_init->first; item != nullptr; item = item->next)
            {
                if (item->simp_name->kind == simpleName)
                {
                    string name = item->simp_name->id;
                    if (cls->item_dict.contains (name))
                    {
                        CmmSimpleDecl * var = cls->item_dict.get (name)->toSimpleDecl ();
                        if (var != nullptr && ! var->is_function)
                        {
                            decl_list.add (var);
                            var_list.add (item);
                            init_vars.store (name, true);
                        }
                    }
                    else
                    {
                        base_list.add (item);
                    }
                }
            }
        }
    }

    // base classes

    if (base_list.size  () == 0)
        initialize_base (cls, nullptr);
    
    int cnt = base_list.size (); // (was var_list.size (): the base of a constructor with no member initializer was lost)
    for (int inx = 0; inx < cnt; inx ++)
    {
        initialize_base (cls, base_list.get (inx));
    }

    // initialization from constructor

    cnt = var_list.size ();
    for (int inx = 0; inx < cnt; inx ++)
    {
        initialize_member (decl_list.get (inx), var_list.get (inx));
    }

    // initialization from class declaration

    if (cls->members != nullptr)
        custom_constructor_statements (cls->members, init_vars);

    custom_construction (cls);
}

void ToPy::custom_constructor_statements (CmmDeclSect * block, StringCollection & init_vars)
{
}

void ToPy::custom_construction (CmmClass * cls)
{
}

void ToPy::custom_default_constructor (CmmClass * cls)
{
}

void ToPy::send_class_declaration (CmmClass * cls)
{
    if (ignore_skip || !cls->skip_code)
    {
        class_stack.add (cls);
        style_empty_line ();
        openSection (cls);
        send ("class");
        send (cls->name);
        if (cls->members != nullptr)
        {
            if (cls->base_list != nullptr)
            {
                send ("(");
                send_base_specifier_list (cls->base_list);
                send (")");
            }
        }
        send (":");
        style_new_line ();
        style_indent ();
        openBlock ();
        custom_default_constructor (cls);

        // send member items

        if (cls->members != nullptr)
        {
            for (CmmItem * item = cls->members->first; item != nullptr; item = item->next)
            {
                if (item->kind == visibilityKind)
                {
                }
                else if (item->kind == simpleDecl || item->kind == constructorDecl)
                {
                    // (constructorDecl: a constructor written in the class)
                    send_simple_declaration (item->toSimpleDecl ());
                }
            }
        }

        // methods defined outside class

         int cnt = cls->implementation_list.size ();
         for (int inx = 0; inx < cnt; inx ++)
             send_simple_item (cls->implementation_list.get (inx));

        // additional (generated) methods

        cnt = cls->additional_methods.size ();
        for (int inx = 0; inx < cnt; inx ++)
        {
            CmmSimpleDecl * method = cls->additional_methods.get (inx);
            addBlockItem ();
            send ("def");
            send (method->item_name);
            send ("(");
            send ("self");
            send (")");
            send (":");
            style_new_line ();
            style_indent ();
            if (method->body == nullptr)
                send ("pass");
            else
                send_compound_stat (method->body);
            style_unindent ();
            style_empty_line ();
        }
        closeBlock ();
        style_unindent ();
        style_empty_line ();
        closeSection ();
        class_stack.pop ();
    }
}

void ToPy::send_base_specifier_list (CmmBaseSect * param)
{
    bool any = false;
    for (CmmBaseItem * item = param->first; item != nullptr; item = item->next)
    {
        if (any)
            send (",");
        send_base_specifier (item);
        any = true;
    }
}

void ToPy::send_base_specifier (CmmBaseItem * item)
{
    if (item != nullptr && item->from_cls != nullptr)
        send_qualified_name (item->from_cls);
}

void ToPy::send_ctor_initializer (CmmCtorInitializer * param)
{
    for (CmmMemberInitializer * item = param->first; item != nullptr; item = item->next)
        send_member_initializer (item);
}

void ToPy::send_member_initializer (CmmMemberInitializer * param)
{
    send_qualified_name (param->simp_name);
    send ("=");
    send_expr_list (param->params);
    style_new_line ();
}

void ToPy::send_empty_declaration (CmmEmptyDeclarator * param)
{
}

void ToPy::send_enum_declaration (CmmEnum * param)
{
}

void ToPy::send_namespace_declaration (CmmNamespace * ns)
{
    if (ignore_skip || ! ns->skip_code)
        send_declaration_list (ns->members);
}

void ToPy::send_type_specifiers (CmmSimpleType * param)
{
    // type conversion used in expressions

    if (param->a_short || param->a_int || param->a_long)
        send ("int");
    else if (param->a_bool)
        send ("bool");
    else if (param->a_char == true)
        send ("char");
    else if (param->a_wchar == true)
        send ("wchar_t");
    else if (param->a_float == true)
        send ("float");
    else if (param->a_double == true)
        send ("double");
    else if (param->a_void == true)
        send ("void");
}

void ToPy::send_type_id (CmmTypeid * param)
{
    // !? send_expr (param->type_spec);
}

void ToPy::send_expr (CmmExpr * expr)
{
    assert (expr != nullptr);
    if (expr->kind == simpleName)
        send_qualified_name (expr->toSimpleName ());
    if (expr->kind == globalName)
        send_qualified_name (expr->toGlobalName());
    if (expr->kind == compoundName)
        send_qualified_name (expr->toCompoundName ());
    if (expr->kind == intValue)
        send (expr->toIntValue()->value);
    if (expr->kind == realValue)
        send (expr->toRealValue()->value);
    if (expr->kind == charValue)
        putChar (expr->toCharValue()->value[0]); // !?
    if (expr->kind == stringValue)
    {
        CmmStringValue * str_expr = expr->toStringValue ();
        // putString (str_expr->value);
        put (str_expr->value);
        #if 0
        for (CmmStringCont item = str_expr->first; item != nullptr; item = item->next)
            putString (item->value);
        #endif
    }
    if (expr->kind == thisExpr)
    {
        send ("self");
    }
    if (expr->kind == subexprExpr)
    {
        send ("(");
        send_expr (expr->toSubexprExpr()->param);
        send (")");
    }
    if (expr->kind == modernCastExpr)
    {
        send_expr (expr->toModernCastExpr ()->param);
    }
    if (expr->kind == typeidExpr)
    {
        send ("typeid");
        send ("(");
        send_expr (expr->toTypeidExpr ()->value);
        send (")");
    }
    if (expr->kind == typeName)
    {
        send ("typename");
        send_qualified_name (expr->toTypename ()->qual_name);
    }
    if (expr->kind == simpleType)
    {
        send_simple_type (expr->toSimpleType ());
    }
    if (expr->kind == indexExpr)
    {
        CmmIndexExpr * inx_expr = expr->toIndexExpr ();
        send_expr (inx_expr->left);
        send ("[");
        send_expr_list (inx_expr->param_list);
        send ("]");
    }
    if (expr->kind == callExpr)
    {
        CmmCallExpr * call_expr = expr->toCallExpr ();
        send_expr (call_expr->left);
        send ("(");
        send_expr_list (call_expr->param_list);
        // send_expr_list (call_expr->param_list);
        send (")");
    }
    if (expr->kind == fieldExpr)
    {
        CmmFieldExpr * fld_expr = expr->toFieldExpr ();
        send_expr (fld_expr->left);
        put_dot ();
        put_dot_name (fld_expr, fld_expr->field_name);
    }
    if (expr->kind == ptrFieldExpr)
    {
        CmmPtrFieldExpr * ptr_expr = expr->toPtrFieldExpr ();
        send_expr (ptr_expr->left);
        put_dot ();
        put_dot_name (ptr_expr, ptr_expr->field_name);
    }
    if (expr->kind == postIncExpr)
    {
        CmmPostIncExpr * inc_expr = expr->toPostIncExpr ();
        send_expr (inc_expr->left);
        send ("+=");
        send ("1");
    }
    if (expr->kind == postDecExpr)
    {
        CmmPostDecExpr * dec_expr = expr->toPostDecExpr ();
        send_expr (dec_expr->left);
        send ("-=");
        send ("1");
    }
    if (expr->kind == incExpr)
    {
        // ++x / --x: Python has no such operators; as a statement x += 1 is the same
        CmmIncExpr * inc_expr = expr->toIncExpr ();
        send_expr (inc_expr->param);
        send ("+=");
        send ("1");
    }
    if (expr->kind == decExpr)
    {
        CmmDecExpr * dec_expr = expr->toDecExpr ();
        send_expr (dec_expr->param);
        send ("-=");
        send ("1");
    }
    if (expr->kind == derefExpr)
    {
        CmmDerefExpr * deref_expr = expr->toDerefExpr ();
        send ("*");
        send_expr (deref_expr->param);
    }
    if (expr->kind == addrExpr)
    {
        send_expr (expr->toAddrExpr ()->param);
    }
    if (expr->kind == plusExpr)
    {
        send ("+");
        send_expr (expr->toPlusExpr()->param);
    }
    if (expr->kind == minusExpr)
    {
        send ("-");
        send_expr (expr->toMinusExpr()->param);
    }
    if (expr->kind == bitNotExpr)
    {
        send ("~");
        send_expr (expr->toBitNotExpr()->param);
    }
    if (expr->kind == logNotExpr)
    {
        send ("not");
        send_expr (expr->toLogNotExpr()->param);
    }
    if (expr->kind == sizeofExpr)
    {
        send ("sizeof");
        send ("(");
        send_expr (expr->toSizeofExpr()->value);
        send (")");
    }
    if (expr->kind == newExpr)
    {
        CmmNewExpr * new_expr = expr->toNewExpr();
        if (new_expr->type1 != nullptr)
        {
            // cecko: new T => T () (bylo vypnute, Python dostal  window = ())
            //        (jmeno tridy bez predpony self., kterou put_name dava polozkam)
            if (CmmSimpleName * n = new_expr->type1->type_spec->toSimpleName ())
                send (n->id);
            else if (CmmExpr * t = new_expr->type1->type_spec->toExpr ())
                send_expr (t);
        }
        else if (new_expr->place != nullptr)
        {
            send ("(");
            send_expr (new_expr->place);
            send (")");
        }
        send ("(");
        if (new_expr->init_list != nullptr)
            send_expr_list (new_expr->init_list);
        send (")");
    }
    if (expr->kind == deleteExpr)
    {
        CmmDeleteExpr * del_expr = expr->toDeleteExpr();
        send ("delete");
        if (del_expr->a_array == true)
        {
            send ("[");
            send ("]");
        }
        send_expr (del_expr->param);
    }

    if (expr->kind == throwExpr)
    {
        send ("throw");
        CmmThrowExpr * throw_expr = expr->toThrowExpr ();
        if (throw_expr->inner_expr != nullptr)
            send_expr (throw_expr->inner_expr);
    }

    if (expr->kind == condExpr) // before binary
    {
       CmmAssignmentExpr * cond_expr = expr->toAssignmentExpr ();
       send ("(");
       send_expr (cond_expr->middle);
       send ("if");
       send_expr (cond_expr->left);
       send ("else");
       send_expr (cond_expr->right);
       send (")");
    }

    if (CmmBinaryExpr * bin_expr = dynamic_cast < CmmBinaryExpr * > (expr))
    {
        send_expr (bin_expr->left);
        switch (bin_expr->kind)
        {
           case dotMemberExpr:   send (".*"); break;
           case arrowMemberExpr: send ("->*"); break;

           case mulExpr: send ("*"); break;
           case divExpr: send ("/"); break;
           case modExpr: send ("%"); break;

           case addExpr: send ("+"); break;
           case subExpr: send ("-"); break;

           case shlExpr: send ("<<"); break;
           case shrExpr: send (">>"); break;

           case ltExpr:  send ("<"); break;
           case gtExpr:  send (">"); break;
           case leExpr:  send ("<="); break;
           case geExpr:  send (">="); break;
           case eqExpr:  send ("=="); break;
           case neExpr:  send ("!="); break;

           case bitAndExpr: send ("&"); break;
           case bitXorExpr: send ("^"); break;
           case bitOrExpr:  send ("|"); break;

           case logAndExpr: send ("and"); break;
           case logOrExpr:  send ("or"); break;

           case assignExpr:    send ("="); break;
           case addAssignExpr: send ("+="); break;
           case subAssignExpr: send ("-="); break;
           case mulAssignExpr: send ("*="); break;
           case divAssignExpr: send ("/="); break;
           case modAssignExpr: send ("%="); break;
           case shlAssignExpr: send ("%="); break;
           case shrAssignExpr: send ("<<="); break;
           case andAssignExpr: send ("&="); break;
           case xorAssignExpr: send ("^="); break;
           case orAssignExpr:  send ("|="); break;

           case commaExpr:     send (","); break;

           default: send ("???"); break;
        }
        send_expr (bin_expr->right);
    }
}

void ToPy::send_stat (CmmItem * stat)
{
    if (!stat->skip_code)
        put_stat (stat);
}

void ToPy::put_stat (CmmItem * stat)
{
    if (stat->kind == simpleStat)
        send_simple_stat (stat->toSimpleStat ());
    else if (stat->kind == withStat)
        send_with_stat (stat->toWithStat ());
    else if (stat->kind == simpleDecl)
    {
        // (the body of a method written outside of its class is printed in the class:
        //  implementation_list in send_class_declaration)
        CmmSimpleDecl * simple = stat->toSimpleDecl ();
        if (! simple->method_implementation || class_stack.size () != 0)
            send_simple_declaration (simple);
    }
    else if (stat->kind == compoundStat)
        send_compound_stat (stat->toCompoundStat ());
    else if (stat->kind == caseStat)
        send_case_stat (stat->toCaseStat ());
    else if (stat->kind == defaultStat)
        send_default_stat (stat->toDefaultStat ());
    else if (stat->kind == ifStat)
        send_if_stat (stat->toIfStat ());
    else if (stat->kind == switchStat)
        send_switch_stat (stat->toSwitchStat ());
    else if (stat->kind == whileStat)
        send_while_stat (stat->toWhileStat ());
    else if (stat->kind == doStat)
        send_do_stat (stat->toDoStat ());
    else if (stat->kind == forStat)
        send_for_stat (stat->toForStat ());
    else if (stat->kind == breakStat)
        send_break_stat (stat->toBreakStat ());
    else if (stat->kind == continueStat)
        send_continue_stat (stat->toContinueStat ());
    else if (stat->kind == returnStat)
        send_return_stat (stat->toReturnStat ());
    else if (stat->kind == returnCleanStat)
    {
        // lower-lifetime.cc (when --py runs together with --c ...): the cleanup list is not needed in Python
        CmmReturnStat ret;
        ret.return_expr = stat->toReturnCleanStat ()->return_expr;
        send_return_stat (& ret);
    }
    else if (stat->kind == gotoStat)
        send_goto_stat (stat->toGotoStat ());
    else if (stat->kind == tryStat)
        send_try_stat (stat->toTryStat ());
    #if 0
    else if (stat->kind == extensionStat)
        send_extension_stat (stat->toExtensionStat ());
    #endif
}

#if 0
void ToPy::send_extension_stat (CmmExtensionStat * stat)
{
}
#endif

void ToPy::send_declaration (CmmItem * decl)
{
    if (decl->kind == classDecl)
        send_class_declaration (decl->toClass ());
    else if (decl->kind == enumDecl)
        send_enum_declaration (decl->toEnum ());
    else if (decl->kind == namespaceDecl)
        send_namespace_declaration (decl->toNamespace ());
    else
        send_stat (decl);
}

void ToPy::send_declaration_list (CmmDeclSect * param)
{
    for (CmmItem * item = param->first; item != nullptr; item = item->next)
        send_declaration (item);
}

void ToPy::send_program (CmmDeclSect * param)
{
    send_declaration_list (param);
}

/*************************** CMM INIT COMPILER ****************************/

void ToInitPy::custom_with_statement (CmmWithStat * stat)
{
    bool done = false;
    CmmItem * expr = nullptr;
    if (stat->kind == simpleStat)
    {
       expr = stat->toSimpleStat()->inner_expr;
    }
    if (stat->kind == withStat)
    {
       expr = stat->toWithStat()->inner_expr;
    }
    if (expr != nullptr && expr->alt_get ()->alt_connect != "")
    {
        custom_connect (expr);
        done = true;
    }
    if (!done)
    {
        send_compound_statements (stat->body);
    }
}

void ToInitPy::custom_variable_block (CmmSimpleDecl * var)
{
    send_compound_statements (var->body);
}

void ToInitPy::custom_default_constructor (CmmClass * cls)
{
    // lookup constructors

    bool any = false;
    int cnt = cls->item_list.size ();
    for (int inx = 0; inx < cnt; inx ++)
    {
        CmmDecl * item = cls->item_list.get (inx);
        CmmSimpleDecl * simple_item = item->toSimpleDecl ();
        if (simple_item != nullptr && simple_item->is_constructor)
        {
            any = true;
        }
    }
    if (!any)
    {
        addBlockItem ();
        default_constructor (cls);
    }
}

void ToInitPy::default_constructor (CmmClass * cls, bool add_parent)
{
    send ("def");
    send ("__init__");
    send ("(");
    send ("self");
    if (add_parent)
    {
        send (",");
        send ("parent");
        send ("=");
        send ("None");
    }
    send (")");
    send (":");
    style_new_line ();
    style_indent ();
    openBlock ();
    constructor_initializers (cls, nullptr);
    closeBlock ();
    style_unindent ();
    style_empty_line ();
}

void ToInitPy::custom_constructor_statements (CmmDeclSect * block, StringCollection & init_vars)
{
    // additional constructor initialization

    for (CmmItem * stat = block->first; stat != nullptr; stat = stat->next)
    {
        CmmKind kind = stat->kind;
        if (kind == simpleStat ||
            kind == withStat ||
            kind == ifStat ||
            kind == forStat ||
            kind == whileStat ||
            kind == doStat ||
            kind == switchStat)
        {
           send_stat (stat);
        }
        if (kind == simpleDecl)
        {
           CmmSimpleDecl * var = stat->toSimpleDecl ();
           if (! var->is_function)
           {
               if (var->body != nullptr)
                   comment (var->item_name);
               if ( ! init_vars.contains (var->item_name))
               {
                   addBlockItem ();
                   custom_prefix (var);
                   put_name (var);
                   variable_initialization (var);
                   style_new_line ();
                   custom_variable_setup (var);
               }
               if (var->body != nullptr)
               {
                   custom_constructor_statements (var->body->body, init_vars);
                   style_empty_line ();
               }
           }
        }
    }
}

CLOSE_NAMESPACE

/* ---------------------------------------------------------------------- */

/* kate: indent-width 1; show-tabs true; replace-tabs true; remove-trailing-spaces all */
