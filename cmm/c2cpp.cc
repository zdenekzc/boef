
/* c2cpp.cc */

#include "c2cpp.h"
#include "str.h"
#include "comp.h" // conv...
// #include "qt-utils.h"

#include <iostream>
using namespace std;

OPEN_NAMESPACE

typedef CmmBasic_kind CmmKind;

/* ---------------------------------------------------------------------- */

ToCpp::ToCpp ()
{
    // compiler = nullptr;
    // builder = nullptr;
    // win = nullptr;
    only_name_stack.add (false);
    style_stack.push (normal_style);
}

void ToCpp::rename (string old_name, string new_name)
{
   rename_dict.store (old_name, new_name);
}

void ToCpp::send_program (CmmDeclSect * decl_list)
{
    // cout << "PROGRAM" << endl;
    send_declaration_list (decl_list);
}

void ToCpp::comment (string txt)
{
    style_empty_line ();
    send ("//");
    if (txt != "")
       send (txt);
    style_new_line ();
}

void ToCpp::put_dot ()
{
    style_no_space ();
    send (".");
    style_no_space ();
}

void ToCpp::put_arrow ()
{
    style_no_space ();
    send ("->");
    style_no_space ();
}

void ToCpp::put_colons ()
{
    style_no_space ();
    send ("::");
    style_no_space ();
}

void ToCpp::put_obj (string text, CmmBasic * obj)
{
    #if 0
    addUsage (text, obj);
    #endif
}

void ToCpp::put_name (CmmDecl * decl)
{
   // CmmDecl * decl = convDecl (obj);
   // if (decl != nullptr)
   // {
      if (decl->item_name != "")
      {
         send (decl->item_name); // !?
         markUsage (decl);
      }
   // }
 /*
    ref = obj->item_decl;
    ref = getattr (obj, "item_ref", ref);
    if (ref == nullptr)
    {
        ref = obj;
    }
    if (ref->mod_rename != nullptr)
        put_obj (ref->mod_rename, ref);
    else
        put_obj (obj->item_name, ref);
 */
}

void ToCpp::send_nested_stat (CmmItem * stat)
{
    if (stat->kind == compoundStat)
    {
        style_new_line ();
        send_stat (stat);
    }
    else
    {
        style_indent ();
        send_stat (stat);
        style_unindent ();
    }
}

void ToCpp::send_tail_stat (CmmItem * stat)
{
    if (stat->kind == ifStat)
        send_stat (stat);
    else
        send_nested_stat (stat);
}

void ToCpp::send_word_stat (CmmWordStat * param)
{
    if (param->text != "")
    {
       send (param->text);
    }
}

void ToCpp::send_text_stat (CmmTextStat * param)
{
    put (param->text);
}

void ToCpp::send_eol_stat (CmmEolStat * param)
{
    putEol ();
}

void ToCpp::send_indent_stat (CmmIndentStat * param)
{
    indent ();
}

void ToCpp::send_unindent_stat (CmmUnindentStat * param)
{
    unindent ();
}

void ToCpp::send_new_line_stat (CmmNewLineStat * param)
{
    style_new_line ();
}

void ToCpp::send_empty_line_stat (CmmEmplyLineStat * param)
{
    style_empty_line ();
}

/*
getattr ToCpp::get_expr_value (CmmExpr * expr)
{
    return expr->item_value;
}
*/

BoolResult ToCpp::get_bool_value (CmmExpr * expr) { return unknown_result; }
Variant ToCpp::get_expr_value (CmmExpr * expr) { Variant v; return v; } // cecko: bez docasneho objektu (samopreklad)
BoolResult ToCpp::get_cond_value (CmmItem * cond) { return unknown_result; }

void ToCpp::put_owner_scope (CmmScope * scope)
{
   if (scope->owner_var != nullptr || scope->owner_expr != nullptr)
   {
       if (scope->owner_parenthesis)
           send ("(");
       if (scope->owner_var != nullptr)
       {
           if (scope->owner_var->item_name != "") // !?
              put_name (scope->owner_var);
       }
       else
       {
           send_expr (scope->owner_expr);
       }
       if (scope->owner_parenthesis)
           send (")");
   }
}

void ToCpp::put_owner (CmmExpr * expr)
{      
   CmmScope * scope = expr->item_owner; 
   if (scope != nullptr)
   {
       put_owner_scope (scope);
       if (scope->owner_var != nullptr || scope->owner_expr != nullptr)
       {
           if (scope->owner_arrow)
               put_arrow ();
           else
               put_dot ();
       }
   }
}

/*
void ToCpp::send_flexible_expr (CmmItem * param)
{
    if (convExpr (param) != nullptr) // !?
       super::send_flexible_expr (param); 
}
*/

void ToCpp::send_expr (CmmExpr * expr)
{
   bool done = false;

   // Box <int> navazane na tridu instance (sablony v AST, comp.cc tpl_instantiate_class)
   if (expr != nullptr && expr->kind == templateName)
      if (CmmClass * inst = convClass (expr->item_decl))
         if (inst->template_decl == nullptr)
         {
            send (inst->mod_rename != "" ? inst->mod_rename : inst->item_name);
            return;
         }

   // f <T> as a value, bound to the instance of the function template (comp.cc tpl_value)
   if (expr != nullptr && expr->kind == templateName && expr->toTemplateName ()->left != nullptr && expr->item_decl != nullptr)
      if (CmmSimpleDecl * inst = expr->item_decl->toSimpleDecl ())
         if (inst->template_decl == nullptr && expr->toTemplateName ()->left->item_decl == inst)
         {
            send (inst->mod_rename != "" ? inst->mod_rename : inst->item_name);   // (the name the passes gave it)
            return;
         }

   #if 0    
   if (expr->kind == newExpr)
   {
      CmmNewExpr * new_expr = expr->toNewExpr ();
      send ("NEW");
      // send_allocation_expr (param);
   }
   
   else if (expr->kind == deleteExpr)
   {
      CmmDeleteExpr * del_expr = expr->toDeleteExpr ();
      send ("DELETE");
      // send_deallocation_expr (param);
   }

   else if (expr->kind == callExpr)
   {
      CmmCallExpr * call_expr = expr->toCallExpr ();
      bool any = false;
      if (call_expr->left->kind == fieldExpr || call_expr->left->kind == ptrFieldExpr)
      {
          CmmAccessExpr * fld_expr = call_expr->left->toAccessExpr ();

          send ("METHOD");
          send_expr (fld_expr->field_name);
          
          send ("(");
          if (fld_expr->kind == fieldExpr) send ("&");
          send_expr (fld_expr->left);
          any = true;
      }
      else
      {
          send_expr (call_expr->left);
          send ("(");
      }

      CmmExpr * subitem = call_expr->param_list->first;
      while (subitem != NULL)
      {
          if (any) send (",");
          send ("CONV");
          send ("(");
          send_expr (subitem);
          send (")");
          subitem = subitem->next;
      }

      send (")");
      done = true;
   }
   #endif
    
    
    #if 0
    CmmDecl * decl = expr->item_decl;

    // true or false constants

    BoolResult value = get_bool_value (expr);
    if (value != unknown_result)
    {
        if (value == true_result)
            send ("true");
        else
            send ("false");
        done = true;
    }
    

    // logical and
    if (expr->kind == logAndExpr)
    {
        #if 0
        CmmBinaryExpr * bin_expr = expr->toBinaryExpr ();
        #else
        CmmBinaryExpr * bin_expr = expr->toBinaryExpr ();
        #endif
        BoolResult left = get_bool_value (bin_expr->left);
        if (left == true_result)
        {
            send_expr (bin_expr->right);
            done = true;
        }
        else if (left == false_result)
        {
            send ("false");
            done = true;
        }
    }

    // logical or

    if (expr->kind == logOrExpr)
    {
        #if 0
        CmmBinaryExpr * bin_expr = expr->toBinaryExpr ();
        #else
        CmmBinaryExpr * bin_expr = expr->toBinaryExpr ();
        #endif
        BoolResult left = get_bool_value (bin_expr->left);
        if (left == false_result)
        {
            send_expr (bin_expr->right);
            done = true;
        }
        else if (left == true_result)
        {
            send ("true");
            done = true;
        }
    }
    #endif

    // cecko: (T) x - vygenerovany CmmProduct::send_expr pretypovani nevypisuje
    if (expr->kind == castExpr && ! done)
    {
        CmmCastExpr * cast = expr->toCastExpr ();
        CmmSubexprExpr * sub = cast->left != nullptr ? cast->left->toSubexprExpr () : nullptr;
        CmmPtrSpecifier * last = sub != nullptr && sub->ptr != nullptr ? sub->ptr->last : nullptr;
        if (last != nullptr && last->ref_sprc && sub->param != nullptr)
        {
           // (T &) x => (* (T *) & (x)) - C reference nezna (Qt 2 QArray: (QArray<type>&) assign (a))
           send ("(");
           send ("*");
           send ("(");
           send_expr (sub->param);
           for (CmmPtrSpecifier * p = sub->ptr->first; p != nullptr && p != last; p = p->next)
              send ("*");
           send ("*");
           send (")");
           send ("&");
           send ("(");
           send_expr (cast->right);
           send (")");
           send (")");
        }
        else
        {
           send_expr (cast->left);   // (T)
           send_expr (cast->right);
        }
        done = true;
    }

    // simple identifier

    if (expr->kind == simpleName && ! done )
    {
        CmmSimpleName * simple_name = expr->toSimpleName ();
        CmmDecl * decl = simple_name->item_decl;
        if (decl != nullptr && decl->mod_rename != "")
        {
           send (decl->mod_rename); 
           done = true;
        }
        if (! done)
        {
           string name = simple_name->id;
           if (rename_dict.contains (name))
           {
              send (rename_dict.get (name));
              done = true;
           }
        }
    }
    
    if (! done )
    {
        #if 0
        if (decl != nullptr)
        {
            // copy loop parameter
            expr->item_value = get_expr_value (expr->item_decl);
        }
        #endif
        put_owner (expr);
        #if 0
        ref = expr->item_ref;
        if (ref == nullptr) ref = decl;
        if (ref->mod_rename != nullptr)
        {
            put_obj (ref->mod_rename, ref);
            done = true;
        }
        else
        {
            put_obj (expr->id, ref);
            done = true;
        }
        #endif
    }
    
    // function call

    #if 0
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
                    expr->skip_semicolon = true;
                }
            }
        }
    }
    #endif
    if (!done)
        super::send_expr (expr);
}

void ToCpp::send_stat (CmmItem * stat)
{
    // cout << "STATEMENT " << kind_to_str (stat->kind) << endl;
    // send ("/* BEGIN */");
    if (stat->kind == simpleDecl)
    {
       // do not repeat type_spec
       // send ("/* SIMPLE DECL */");
       CmmSimpleDecl * param = stat->toSimpleDecl ();
       send_simple_declaration (param);
       // send ("/* END OF SIMPLE DECL */");
    }
    else if (stat->kind >= CmmArtificialStat_min_tag && stat->kind <= CmmArtificialStat_max_tag)
    {
       // cout << "ARTIFICIAL" << endl;
       send_artificial (stat->toArtificialStat ());
    }
    else if (CmmMemberVisibility * vis = stat->toMemberVisibility ())
    {
       // cecko: public: / private: ve tride (CmmProduct::send_stat je nezna, jen send_member_item)
       send_member_visibility (vis);
    }
    else if (stat->toClass () != nullptr || stat->toEnum () != nullptr ||
             stat->toTypedef () != nullptr || stat->toFriend () != nullptr ||
             stat->toNamespace () != nullptr || stat->toUsing () != nullptr ||
             stat->toExtern () != nullptr || stat->toTemplate () != nullptr)
    {
       super::send_declaration (stat); // deklarace (pravidlo declaration v cmm.g)
    }
    else
    {
       // cecko: return, break, continue, goto, case, default, try jsou jen v pravidle stat
       // (send_declaration je vynechaval - prazdna tela funkci)
       super::send_stat (stat);
    }
    // send ("/* END */");
    
    if (stat->kind < wordStat || stat->kind > emptyLineStat)
       style_new_line ();
}

void ToCpp::send_versatile_expr (CmmItem * item)
{
    // cecko: vygenerovany CmmProduct::send_versatile_expr nezna binarni vyrazy
    // (addExpr, mulExpr, assignExpr, condExpr, ...) - argumenty f (x + 1) se ztracely
    if (CmmExpr * expr = item->toExpr ())
       send_expr (expr);
    else
       super::send_versatile_expr (item);
}

/* { a, b, c } - vygenerovany CmmProduct vypise jen dve polozky (v gramatice je
   v cyklu volitelna polozka kvuli carce za poslednim prvkem) */
void ToCpp::send_initializer_list (CmmInitList * param)
{
    send ("{");
    style_indent ();
    for (CmmInitItem * item = param->first; item != nullptr; item = item->next)
    {
        send_initializer_item (item);
        if (item->next != nullptr)
        {
            send (",");
            style_new_line ();
        }
    }
    style_unindent ();
    send ("}");
}

void ToCpp::send_if_stat (CmmIfStat * stat)
{
    bool done = false;
    BoolResult value = get_cond_value (stat->cond);
    if (value == true_result)
    {
        send_stat (stat->then_stat);
        done = true;
    }
    else if (value == false_result)
    {
        if (stat->else_stat != nullptr)
            send_stat (stat->else_stat);
        done = true;
    }
    if (!done)
        super::send_if_stat (stat);
}

void ToCpp::send_for_stat (CmmForStat * stat)
{
    bool done = false;
    CmmForStat * for_stat = stat->toForStat ();
    #if 0
    CmmDecl * target = nullptr;
    if (for_stat->from_expr != nullptr)
    {
        if (for_stat->from_expr->kind == simpleStat)
        {
            expr = stat->from_expr->inner_expr;
            if (expr->item_decl != nullptr)
            {
                target = expr->item_decl;
            }
        }
        else if (for_stat->from_expr->kind == simpleDecl)
        {
            target = for_stat->from_expr->items[0];
        }
    }
    if (stat->iter_expr != nullptr)
    {
        if (stat->iter_expr->kind == commaExpr)
        {
            custom_for_stat (stat, target);
            done = true;
        }
        else
        {
            getattr value = get_expr_value (stat->iter_expr);
            if (value != nullptr)
            {
                for (item : value)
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
    }
    #endif
    if (!done)
        super::send_for_stat (stat);
}

#if 0
void ToCpp::send_simple_stat (CmmSimpleStat * stat)
{
    if (stat->body != nullptr)
        custom_with_stat (stat);
    else
    {
        CmmExpr * expr = stat->inner_expr;
        send_expr (expr);
        #if 0
        if (!expr->skip_semicolon)
            send (";");
        #endif
    }
}
#endif

/* case low ... high: of GNU - with spaces around the dots (case - 3...- 1: is a number "3..."
   for the lexer of C) */
void ToCpp::send_case_stat (CmmCaseStat * param)
{
   send ("case");
   send_expr (param->case_expr);
   if (param->case_high != nullptr)
   {
      put (" ");        // (send leaves out the space before a dot)
      send ("...");
      style_space ();
      send_expr (param->case_high);
   }
   send (":");
}

void ToCpp::send_declaration_list (CmmDeclSect * sect)
{
    if (sect != nullptr)
       for (CmmItem * item = sect->first ; item != nullptr ; item = item->next)
       {
            // cout << "DECLARATION " << kind_to_str (item->kind) << endl;
            send_declaration (item);
            /*
            if (item->kind >= CmmArtificialStat_min_tag && item->kind <= CmmArtificialStat_max_tag)
            {
               // cout << "ARTIFICIAL" << endl;
               send_artificial (item->toArtificialStat ());
            }
            else
            {
               send_declaration (item);
            }
            */
       }
}

void ToCpp::send_declaration (CmmItem * decl)
{
    ToCpp::send_stat (decl);
    // NO send_stat (decl) ... virtual method from derived class
    /*
    if (decl->kind >= CmmStat_min_tag && stat->kind <= CmmStat_max_tag)
       send_stat (decl);
    else
       super::send_declaration (decl);
    */
}

/*
void ToCpp::send_compound_stat (CmmCompoundStat * stat)
{
    send ("{");
    style_indent ();
    send_declaration_list (stat->body);
    style_unindent ();
    send ("}");
}
*/

void ToCpp::send_simple_declaration (CmmSimpleDecl * simple_item)
{
    // send ("/* SIMPLE DECLARATION */");
    if (!simple_item->skip_code)
    {
        if (simple_item->is_function)
        {
            custom_function (simple_item);
        }
        else
        {
            custom_variable (simple_item);
        }
        style_new_line ();
    }
    // send ("/* END OF SIMPLE DECLARATION */");
}

void ToCpp::custom_variable (CmmSimpleDecl * var)
{
    // cout << "VARIABLE " << var->item_name << endl;
    // send ("/* VARIABLE " + var->item_name + " */");
    send_expr (var->type_spec);
    simple_item_declarator (var);
    if (var->init != nullptr)
    {
        send_initializer (var->init);
    }
    send (";");
    // send ("/* END OF VARIABLE " + var->item_name + " */");
}

void ToCpp::simple_item_declarator (CmmSimpleDecl * simple_item)
{
    only_name_stack.add (true);
    CmmDeclarator * declarator = simple_item->declarator;
    CmmFunctionDeclarator * func_declarator = convFunctionDeclarator (declarator);
    if (func_declarator != nullptr && 
        func_declarator->inner_declarator != nullptr && // !?
        func_declarator->inner_declarator->kind == emptyDeclarator)
    {
        #if 0
        send_constructor_declarator (declarator);
        #endif
    }
    else
    {
        send_common_declarator (declarator);
    }
    only_name_stack.pop ();
}

void ToCpp::custom_function (CmmSimpleDecl * func)
{
    function (func);
}

void ToCpp::function (CmmSimpleDecl * func)
{
    if (func->body != nullptr)
    {
        style_empty_line ();
    }
    openSection (func);
    markUsage (func);
    send_expr (func->type_spec);
    simple_item_declarator (func);
    if (func->init != nullptr)
    {
        send_initializer (func->init);
    }
    if (func->body != nullptr)
    {
        function_body (func);
    }
    else
    {
        send (";");
    }
    closeSection ();
    if (func->body != nullptr)
    {
        style_empty_line ();
    }
}

void ToCpp::function_body (CmmSimpleDecl * func)
{
    style_stack.push (normal_style);
    if (func->is_constructor)
    {
        #if 0
        CmmCtorInitializer * ctor_init = func->up->ctor_init;
        if (ctor_init != nullptr)
        {
            send (":");
            style_new_line ();
            send_ctor_initializer (ctor_init);
        }
        #endif
    }
    style_new_line ();
    send ("{");
    style_indent ();
    style_no_empty_line ();
    custom_function_start (func);
    send_declaration_list (func->body->body);
    #if 0
    if (func->mod_decl != nullptr)
        func->mod_decl (this, func);
    #endif
    style_no_empty_line ();
    style_unindent ();
    send ("}");
    style_stack.pop ();
}


void ToCpp::send_class_declaration (CmmClass * cls)
{
    // cout << "CLASS " << cls->name << endl; 
    if (!cls->skip_code)
    {
        // cout << "CLASS " << (void*) cls << endl;
        // trace ();
        style_stack.push (normal_style);
        openSection (cls);
        if (cls->style == classStyle)
            send ("class");
        else if (cls->style == structStyle)
            send ("struct");
        else if (cls->style == unionStyle)
            send ("union");
        send (cls->name);
        if (cls->style == classStyle)
        {
           visibility_stack.add (privateAccess);
        }
        else
        {
            visibility_stack.add (publicAccess);
        }
        if (cls->members != nullptr)
        {
            if (cls->base_list != nullptr)
            {
                send (":");
                send_base_specifier_list (cls->base_list);
            }
            style_new_line ();
            send ("{");
            style_indent ();
            style_no_empty_line ();
            lookup_constructors (cls);
            #if 0
            if (cls->mod_decl != nullptr)
            {
                switch_visibility (publicAccess);
                cls->mod_decl (this, cls);
            }
            #endif
            custom_members (cls);
            
            // additional (generated) methods

            // for (CmmStat * item = cls->methods->first; item != nullptr; item = item->next)
            int cnt = cls->additional_methods.size ();
            for (int inx = 0; inx < cnt; inx++)
            {
                CmmSimpleDecl * method = cls->additional_methods.get (inx);
                switch_visibility (publicAccess);
                style_new_line ();
                send ("void");
                send (method->item_name);
                send ("(");
                send (")");
                style_new_line ();
                if (method->body == nullptr)
                    send ("{}");
                else
                    send_compound_stat (method->body);
                style_empty_line ();
            }
            
            custom_default_constructor (cls);
            // end of class declaration

            style_no_empty_line ();
            style_unindent ();
            send ("}");
        }
        send (";");
        style_empty_line ();
        closeSection ();
        visibility_stack.pop ();
        style_stack.pop ();
    }
}

void ToCpp::lookup_constructors (CmmClass * cls)
{
    // (the loop ran to cnt, which is 0: no constructor of the class was ever counted)
    int cnt = 0;
    int size = cls->item_list.size ();
    for (int inx = 0; inx < size ; inx ++)
    {
        CmmDecl * item = cls->item_list.get (inx);
        CmmSimpleDecl * simple_decl = item->toSimpleDecl ();
        if (simple_decl != nullptr)
        {
           if (simple_decl->is_constructor)
           {
               cnt = cnt + 1;
           }
        }
    }
    cls->constructor_count = cnt;
}

void ToCpp::switch_visibility (CmmAccessKind visibity)
{
    if (visibility_stack.last () != visibity)
    {
        visibility_stack.change (visibility_stack.size () - 1, visibity);
        style_unindent ();
        if (visibity == privateAccess)
            send ("private");
        else if (visibity == protectedAccess)
            send ("protected");
        else
            send ("public");
        send (":");
        style_indent ();
        style_no_empty_line ();
    }
}

void ToCpp::send_member_visibility (CmmMemberVisibility * param)
{
    switch_visibility (param->access);
}

void ToCpp::custom_members (CmmClass * cls)
{
    send_declaration_list (cls->members);
}

void ToCpp::send_namespace_declaration (CmmNamespace * ns)
{
    if (!ns->skip_code)
    {
        if (/* ns->transparent_namespace || */ ns->hidden_scope)
            send_declaration_list (ns->members);
        else
            super::send_namespace_declaration (ns);
    }
}

void ToCpp::send_using_declaration (CmmUsing * using_decl)
{
    bool cont = true;
    if (using_decl->a_namespace)
    {
        #if 1
        CmmNamespace * ns = convNamespace (using_decl->qual_name->item_decl);
        if (ns != nullptr)
        {
            if (ns->skip_code /* || ns->transparent_namespace */ )
            {
                cont = false;
            }
        }
        #endif
    }
    if (cont)
        super::send_using_declaration (using_decl);
}


/*************************** CMM INIT COMPILER ****************************/

void ToInitCpp::send_stat (CmmItem * stat)
{
    OutputStyle style = style_stack.top ();
    bool only_class = (style == class_style);
    bool only_init = (style == init_style);
    bool skip = false;
    CmmKind kind = stat->kind;
    if (only_class)
    {
        if (!stat->move_statement)
        {
            if (kind == visibilityKind)
            {
                skip = true;
            }
            
            /*
            if (stat->kind == simpleStat)
            {
                CmmSimpleStat * simple_stat = stat->toSimpleStat ();
                if (simple_stat->inner_expr->alt_get ()->alt_connect != "")
                   skip = true;
            }
            */
                
            if (stat->kind == withStat)
            {
                CmmWithStat * with_stat = stat->toWithStat ();
                if (with_stat->inner_expr->alt_get ()->alt_connect != "")
                   skip = true;
            }
        }
    }
    if (only_init)
    {
        // (a constructor or destructor written in the class)
        if (CmmSimpleDecl * sd = stat->toSimpleDecl ())
            if (sd->is_constructor || sd->is_destructor) skip = true;
        if (kind == namespaceDecl || 
            kind == classDecl ||
            kind == enumDecl ||
            kind == visibilityKind)
        {
            skip = true;
        }
    }
    if (kind == emptyStat)
    {
        skip = true;
    }
    if (!skip)
    {
        if (stat->move_statement)
        {
            if (stat->kind == simpleStat)
            {
               CmmSimpleStat * simple_stat = stat->toSimpleStat ();
               CmmDecl * decl = simple_stat->inner_expr->item_decl;
               CmmSimpleDecl * simple_decl = convSimpleDecl (decl);
               if (simple_decl != nullptr)
                  place_variable (simple_decl);
            }
            
            if (stat->kind == withStat)
            {
               CmmWithStat * with_stat = stat->toWithStat ();
               CmmDecl * decl = with_stat->inner_expr->item_decl;
               CmmSimpleDecl * simple_decl = convSimpleDecl (decl);
               if (simple_decl != nullptr)
                  place_variable (simple_decl);
            }
        }
        else
        {
            if (stat->kind >= CmmDecl_min_tag && stat->kind <= CmmDecl_max_tag)
               super::send_declaration(stat);
            else
               super::send_stat (stat);
        }
        style_new_line ();
    }
}

void ToInitCpp::custom_members (CmmClass * cls)
{
    // send member list without initializers
    style_stack.push (class_style);
    send_declaration_list (cls->members);
    style_stack.pop ();
}

void ToInitCpp::custom_with_stat (CmmWithStat * stat)
{
    bool only_global = (style_stack.top () == global_style);
    if (!only_global)
        send_declaration_list (stat->body->body);
}

void ToInitCpp::custom_function (CmmSimpleDecl * func)
{
    bool only_init = (style_stack.top () == init_style);
    if (!only_init)
        function (func);
}

void ToInitCpp::custom_variable (CmmSimpleDecl * var)
{
    #if 0
    super::custom_variable (var);
    #endif
    if (! var->move_variable)
        place_variable (var);
}

void ToInitCpp::place_variable (CmmSimpleDecl * var)
{
    OutputStyle style = style_stack.top ();
    bool normal = (style == normal_style);
    bool only_class = (style == class_style);
    bool only_init = (style == init_style);
    bool only_global = (style == global_style);
    // (a constructor or destructor of the class is not a variable set up by the initialization)
    if (only_init && (var->is_constructor || var->is_destructor)) return;
    // send ("PLACE (1)");
    if (only_class)
    {
        // send ("/* BEGIN PLACE */");
        send_expr (var->type_spec);
        simple_item_declarator (var);
        if (std_cpp11)
        {
            if (var->init != nullptr)
                send_initializer (var->init);
        }
        send (";");
        // cout << "VAR (1) " << var->item_name << endl;
        if (var->body != nullptr)
        {
            // cout << "VAR (2) " << var->item_name << endl;
            style_new_line ();
            CmmDeclSect * sect = var->body->body;
            for (CmmItem * item = sect->first ; item != nullptr ; item = item->next)
                if (CmmSimpleDecl * simple_decl = item->toSimpleDecl ())
                {
                   // cout << "ITEM " << simple_decl->item_name << endl;
                   place_variable (simple_decl); 
                }
        }
        // send ("/* END PLACE */");
    }
    else
    {
        // send ("PLACE (3)");
        if (normal || only_init)
        {
            if (var->body != nullptr)
            {
                style_empty_line ();
                comment (var->item_name);
            }
        }
        bool any = false;
        if (normal || only_global)
        {
            // send ("PLACE (4)");
            send_expr (var->type_spec);
            simple_item_declarator (var);
            any = true;
            if (var->init != nullptr)
            {
                send_initializer (var->init);
                any = true;
            }
            // constructor_parameters already printed by simple_item_declarator

        }
        if (normal || only_init)
        {
            // send ("PLACE (5)");
            if (var->init == nullptr && var->construction_list.size () == 0)
            {
                if (var->alt_create == "")
                {
                    if (var->body != nullptr)
                    {
                        CmmClass * cls = get_pointer_class (var);
                        if (cls != nullptr)
                        {
                            if (only_init)
                                send (var->item_name);
                            send ("=");
                            send ("new");
                            send (cls->item_name);
                            any = true;
                        }
                    }
                }
            }
        }
        if (any)
        {
            send (";");
            style_new_line ();
        }
        if (normal || only_init)
        {
            if (only_init)
            {
                custom_variable_create (var);
                style_new_line ();
            }
            custom_variable_setup (var);
            if (var->body != nullptr)
            {
                // cecko: virtualni send_stat (ne send_declaration_list => ToCpp::send_stat),
                // aby ToQtCpp::send_stat zmenil obsluhu signalu  x->clicked { ... }  na connect
                for (CmmItem * item = var->body->body->first; item != nullptr; item = item->next)
                    send_stat (item);
                style_empty_line ();
            }
        }
    }
}

void ToInitCpp::constructor_parameters (CmmSimpleDecl * var)
{
    send ("(");
    bool first = true;
    // for (CmmExpr * item : var->construction_list)
    int cnt = var->construction_list.size ();
    for (int inx = 0; inx < cnt; inx ++)
    {
        CmmExpr * item = var->construction_list.get (inx);
        if (!first)
            send (",");
        send_expr (item);
        first = false;
    }
    send (")");
}

CmmClass * ToInitCpp::get_pointer_class (CmmSimpleDecl * var)
{
   CmmType * type = var->item_type;
   if (CmmPointerDeclarator * pointer_type = convPointerDeclarator (type))
   {
      type = pointer_type->type_from;
   }
   
   CmmClass * cls = convClass (type);
   return cls;
}

#if 0
void ToInitCpp::send_function_specifier (CmmSimpleDecl * func_spec)
{
    // skip constructor parameters in class member declarations

    bool only_class = (style_stack.top () == class_style);
    bool all_values = func_spec->all_values;
    if (!all_values || !only_class)
        super::send_function_specifier (func_spec);
}
#endif

void ToInitCpp::custom_default_constructor (CmmClass * cls)
{
    // a class with constructors of its own: the statements of the owner blocks are a function
    // that every constructor calls first (custom_function_start)
    if (cls->constructor_count >= 1)
        initialize_function (cls);
    if (cls->constructor_count == 0)
        default_constructor (cls);
}

void ToInitCpp::default_constructor (CmmClass * cls)
{
    switch_visibility (publicAccess);
    style_empty_line ();
    put_name (cls);
    send ("(");
    send (")");
    constructor_initialization (cls, nullptr);
    style_new_line ();
    send ("{");
    style_indent ();
    style_no_empty_line ();
    if (cls->constructor_count > 1)
    {
        style_new_line ();
        send (initialize_name);
        send ("(");
        send (")");
        send (";");
        style_new_line ();
    }
    else
    {
        additional_statements (cls->members);
    }
    style_no_empty_line ();
    style_unindent ();
    send ("}");
    style_empty_line ();
}

void ToInitCpp::initialize_function (CmmClass * cls)
{
    switch_visibility (publicAccess);
    style_empty_line ();
    send ("void");
    send (initialize_name);
    send ("(");
    send (")");
    style_new_line ();
    send ("{");
    style_indent ();
    style_no_empty_line ();
    additional_statements (cls->members);
    style_no_empty_line ();
    style_unindent ();
    send ("}");
    style_empty_line ();
}

/* (private: / public: are sections of the class, not statements of the function of the
   initialization - they were printed in its body) */
void ToInitCpp::send_member_visibility (CmmMemberVisibility * param)
{
    if (style_stack.top () == init_style) return;
    super::send_member_visibility (param);
}

void ToInitCpp::additional_statements (CmmDeclSect * block)
{
    style_stack.push (init_style);
    send_declaration_list (block);
    style_stack.pop ();
}

void ToInitCpp::start_member_initializer (bool & any)
{
    if (!any)
    {
        send (":");
        style_indent ();
    }
    else
    {
        send (",");
        style_new_line ();
    }
}

void ToInitCpp::variable_init_value (CmmSimpleDecl * var)
{
    string special = var->alt_init;
    if (special == "<false>")
        send ("false");
    else if (special == "<char_zero>")
        send ("0");
    else if (special == "<zero>")
        send ("0");
    else if (special == "<float_zero>")
        send ("0.0f");
    else if (special == "<double_zero>")
        send ("0.0");
    else if (special == "<empty_string>" || special == "<empty_qstring>")
        send ("""");
    else if (special == "<null>")
        send ("nullptr");
}

void ToInitCpp::constructor_initialization (CmmClass * cls, CmmSimpleDecl * func)
{
    // cout << "INIT (0) " << cls->item_qual << endl;
    // for (CmmDecl * decl : cls->item_list)
    //    cout << "INIT (1) " << decl->item_qual << endl;
     
    Sequence < CmmMemberInitializer * > start;
    Dictionary < string, CmmMemberInitializer * > variable_dict;
    /*
    if (func != nullptr)
    {
        CmmCtorInitializer * ctor_init = func->ctor_init;
        if (ctor_init != nullptr)
        {
            for (CmmMemberInitializer * item = ctor_init->first; item != nullptr; item = item->next)
            {
                string var_name = "";
                if (item->simp_name->kind == simpleName)
                {
                    string name = item->simp_name->id;
                    if (cls->item_dict.contains (name))
                    {
                        CmmDecl * decl = cls->item_dict.get (name);
                        CmmSimpleDecl * var = decl->toSimpleDecl ();
                        if (var != nullptr && ! var->is_function)
                        {
                            var_name = name;
                        }
                    }
                }
                if (var_name != "")
                {
                    // cout << "INIT " << var_name << endl;
                    variable_dict.store (var_name, item);
                }
                else
                {
                    start.push (item);
                }
            }
        }
    }
    */
    
    // base class initializers

    bool any = false;
    int cnt = start.size ();
    for (int inx = 0; inx > cnt ; inx ++)
    {
        CmmMemberInitializer * item = start.get (inx);
        start_member_initializer (any);
        any = true;
        send_member_initializer (item);
    }
    
    // variable initializers

    cnt = cls->item_list.size ();
    for (int inx = 0; inx < cnt ; inx ++)
    {
        CmmDecl * item = cls->item_list.get (inx);
        // cout << "INIT (2) " << item->item_qual << endl;
        CmmSimpleDecl * var = item->toSimpleDecl ();
        if (var != nullptr && ! var->is_function && ! var->is_constructor && ! var->is_destructor)
        {
            string name = var->item_name;
            // cout << "INIT (3) " << name << endl;
            if (variable_dict.contains (name))
            {
                // initializer from constructor

                start_member_initializer (any);
                any = true;
                CmmMemberInitializer * item = variable_dict.get (name);
                send_member_initializer (item);
            }
            else if (var->init != nullptr)
            {
                // initializer from variable declaration

                if (!std_cpp11)
                {
                    start_member_initializer (any);
                    any = true;
                    if (name != "") send (name);
                    send ("(");
                    send_initializer_item (var->init->value);
                    send (")");
                }
            }
            else if (! var->construction_list.empty ())
            {
                // constructor_parameters from variable declaration

                start_member_initializer (any);
                any = true;
                if (name != "") send (name);
                constructor_parameters (var);
            }
            else
            {
                // default value

                start_member_initializer (any);
                any = true;
                if (name != "") send (name);
                send ("(");
                variable_init_value (var);
                send (")");
            }
        }
    }
    if (any)
        style_unindent ();
    else
        style_new_line ();
}

/* (the generated printer writes the name of the class before it calls
   send_constructor_declaration) */
void ToInitCpp::send_flexible_stat (CmmItem * param)
{
    if (style_stack.top () == init_style && param->toConstructorDecl () != nullptr) return;
    super::send_flexible_stat (param);
}

/* a constructor written in a class with owner blocks: not a statement of the function of the
   initialization, and its body calls that function first */
void ToInitCpp::send_constructor_declaration (CmmConstructorDecl * param)
{
    if (style_stack.top () == init_style) return;
    CmmClass * cls = param->item_context != nullptr ? param->item_context->toClass () : nullptr;
    if (param->body == nullptr || cls == nullptr || cls->constructor_count < 1 || style_stack.top () != class_style)
    {
        super::send_constructor_declaration (param);
        return;
    }
    send_constructor_declarator (param->declarator);
    if (param->ctor_init != nullptr)
    {
        send (":");
        style_new_line ();
        send_ctor_initializer (param->ctor_init);
    }
    style_new_line ();
    send ("{");
    style_indent ();
    style_new_line ();
    send (initialize_name);
    send ("(");
    send (")");
    send (";");
    style_stack.push (normal_style);
    send_statement_list (param->body->body);
    style_stack.pop ();
    style_unindent ();
    send ("}");
}

void ToInitCpp::custom_function_start (CmmSimpleDecl * func)
{
    // add initialize to main funtion

    if (func->item_qual == "main" && global_initialization)
    {
        send (initialize_name);
        send ("(");
        send (")");
        send (";");
        style_empty_line ();
    }
}

void ToInitCpp::send_program (CmmDeclSect * decl_list)
{
    // collect global variable initializations

    bool any = false;
    for (CmmItem * decl_item = decl_list->first; decl_item != nullptr; decl_item = decl_item->next)
    {
        if (decl_item->kind == simpleDecl)
        {
            CmmSimpleDecl * simple_decl = decl_item->toSimpleDecl ();
            if (simple_decl != nullptr && ! simple_decl->is_function)
            {
                any = true;
            }
        }
    }
    global_initialization = any;
    if (any)
    {
        send ("void");
        send (initialize_name);
        send ("(");
        send (")");
        send (";");
        style_empty_line ();
    }

    // send declaration list without initializers
    style_stack.push (global_style);
    send_declaration_list (decl_list);
    style_stack.pop ();
    if (any)
    {
        // initialize function
        send ("void");
        send (initialize_name);
        send ("(");
        send (")");
        style_new_line ();
        send ("{");
        style_indent ();
        style_no_empty_line ();
        style_stack.push (init_style);
        for (CmmItem * item = decl_list->first; item != nullptr; item = item->next)
        {
            #if 0
            if (item->kind != extensionStat)
            #endif
            {
                send_stat (item);
                style_new_line ();
            }
        }
        style_stack.pop ();
        style_no_empty_line ();
        style_unindent ();
        send ("}");
        style_empty_line ();
    }
}


#if 0
void custom_for_stat (CmmForStat * stat, CmmSimpleDecl * target)
{
    CmmExpr * expr = stat->iter_expr;
    Sequence <CmmExpr * > expr_list;
    if (expr->kind == commaExpr)
    {
        while (expr->kind == commaExpr)
        {
            expr_list->insert (0, expr->right);
            expr = expr->left;
        }
        expr_list->insert (0, expr);
    }
    Sequence <CmmExpr * > step_list;
    bool ok = true;
    for (CmmExpr * expr = expr_list->first; expr != nullptr; expr = expr->next)
    {
        if (expr->kind == callExpr && expr->left->kind == simpleName && expr->left->id == "range")
        {
            params = expr->param_list->items;
            if (len (params) == 2)
            {
                step = Step ();
                step->lo = params[0];
                step->hi = params[1];
                step_list.push_back (step);
            }
            else
            {
                ok = false;
            }
        }
        else
        {
            step = Step ();
            step->lo = expr;
            step->hi = expr;
            step_list.push_back (step);
        }
    }
    if (ok)
    {
        comment ("expand for loop");
        send ("{");
        new_line ();
        indent ();
        for (step = step_list->first; step != nullptr; step = step->next)
        {
            comment ("from " + display (step->lo) + " to " + display (step->hi));
            if (step->lo == step->hi)
            {
                expr = step->lo;
                if (expr->kind == intValue)
                {
                    special_name = target->item_name;
                    special_value = expr->value;
                    comment ("special_name " + special_name);
                    comment ("special_value " + special_value);
                }
            }
            if (step->lo == step->hi)
            {
                send (target->item_name);
                send ("=");
                send_expr (step->lo);
                send (";");
            }
            else
            {
                send ("for");
                send ("(");
                send (target->item_name);
                send ("=");
                send_expr (step->lo);
                send (";");
                send (target->item_name);
                send ("<=");
                send_expr (step->hi);
                send (";");
                send (target->item_name);
                send ("++");
                send (")");
            }
            new_line ();
            send_stat (stat->body);
            new_line ();
            special_name = "";
            special_value = "";
        }
        unindent ();
        send ("}");
        new_line ();
    }
}
#endif

/* ---------------------------------------------------------------------- */

/* polozky vyctu oddelene carkou (cmm.g enum_list: ',' ( enumerator )? - cmm_product
   by vypsal jen prvni dve) */
void ToCpp::send_enum_list (CmmEnumSect * param)
{
    bool any = false;
    for (CmmEnumItem * item = param->first; item != nullptr; item = item->next)
    {
        if (any) send (",");
        send_enumerator (item);
        any = true;
    }
}

CLOSE_NAMESPACE

/* kate: indent-width 1; show-tabs true; replace-tabs true; remove-trailing-spaces all */
