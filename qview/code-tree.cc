
/* code-tree.cc */

#include "code-tree.h"
#include "code-utils.h"

#include "conv.h"
#include "edit.h"
#include "prop.h"

#ifdef USE_GRAM
   #include "grammar.h"
   #include "gram_data.h"
#endif

#ifdef USE_CMM
   #include "comp.h"
#endif

#ifdef USE_CLANG_AST
   #include "clang-ast.h"
#endif

#include <QHeaderView>
#include <QTextBlock>
#include <QMenu>

#include <iostream>
using namespace std;

OPEN_NAMESPACE

inline QString str (string s) { return QString::fromStdString (s); }
inline QString num (int n) { return QString::number (n); }

void displayCodeItem (QTreeWidgetItem * target, string name, CmmBasic * basic);
void displayCodeBranch (QTreeWidgetItem * target, CmmBasic * basic);

/* ---------------------------------------------------------------------- */

CodeTreeItem::CodeTreeItem (QTreeWidget * parent, QString text) :
   TreeItem (parent, text),
   obj_cmm (nullptr),
   obj_clang (nullptr),
   obj_clang_stmt (nullptr)
{
}

CodeTreeItem::CodeTreeItem (QTreeWidgetItem * parent, QString text) :
   TreeItem (parent, text),
   obj_cmm (nullptr),
   obj_clang (nullptr),
   obj_clang_stmt (nullptr)
{
}

void CodeTreeItem::contextMenu (QMenu * menu)
{
    #ifdef USE_LAMBDA   // lambda functions as slots
       // (connect and not QMenu::addAction (text, functor): that is not in Qt 4, docs/qt4.md)
       if (linked_grammar != "")
       {
          Tree * tree = dynamic_cast <Tree *> (treeWidget ());
          if (tree != nullptr)
          {
             QObject::connect (menu->addAction ("show grammar"), & QAction::triggered, [=] { findGrammar (tree, this); } );
          }
       }

       #ifdef USE_CLANG_AST
       if (obj_clang != nullptr)
       {
          QObject::connect (menu->addAction ("dump clang declaration"), & QAction::triggered, [=] { dumpClangDeclaration (obj_clang); } );
          QObject::connect (menu->addAction ("print clang declaration"), & QAction::triggered, [=] { printClangDeclaration (obj_clang); } );
       }

       if (obj_clang_stmt != nullptr)
       {
          QObject::connect (menu->addAction ("dump clang statement"), & QAction::triggered, [=] { dumpClangStatement (obj_clang_stmt); } );
       }
       #endif
    #endif
}

void CodeTreeItem::showProperties (PropertyTable * prop)
{
   prop->addPointer ("obj_cmm", obj_cmm);
   prop->addPointer ("obj_clang", obj_clang);
   prop->addPointer ("obj_clang_stmt", obj_clang_stmt);
   prop->addString ("linked_grammar", str (linked_grammar));

   if (obj_cmm != nullptr)
   {
      PropertyAdapter adapter;
      adapter.prop = prop;
      obj_cmm->properties (&adapter);
   }
}

void CodeTreeItem::basicLocation (CmmBasic * basic)
{
   #ifdef USE_CMM
   obj_cmm = basic;
   if (basic != nullptr)
   {
      CmmDecl * decl = basic->toDecl ();
      if (decl != nullptr)
      {
         // obj_clang = decl->clang_decl;

         if (decl->item_qual != "")
            setToolTip (0, str (decl->item_qual));

         if (decl->item_ink != 0)
            setForeground (0, indexToColor (decl->item_ink));

         if (decl->item_icon != 0)
            setIcon (0, indexToIcon (decl->item_icon));
      }

      src_file = basic->src_file;
      src_line = basic->src_line;
      src_col = basic->src_col;
   }
   #endif
}

void CodeTreeItem::grammarLocation (GramLocation location)
{
   if (location != nullptr)
   {
      src_file = location->file_num;
      src_line = location->line_num;
      src_col  = location->col_num;
   }
}

/* ---------------------------------------------------------------------- */

void PropertyAdapter::add_bool (string name, bool value)
{
   prop->addBool (str (name), value);
}

void PropertyAdapter::add_int (string name, int value)
{
   prop->addInt (str (name), value);
}

void PropertyAdapter::add_long_long (string name, long long value)
{
   prop->addInt (str (name), value);
}

void PropertyAdapter::add_unsigned_short (string name, unsigned short value)
{
   prop->addInt (str (name), value);
}

void PropertyAdapter::add_unsigned_char (string name, unsigned char value)
{
   prop->addInt (str (name), value);
}

void PropertyAdapter::add_string (string name, string value)
{
   prop->addString (str (name), str (value));
}

void PropertyAdapter::add_memory (string name, Memory value)
{
   QString s = str (name);
   prop->addInt (s + ".size", value.size);
   prop->addInt (s + ".label", value.label);
   prop->addInt (s + ".offset", value.offset);
   prop->addInt (s + ".base", value.base);
   prop->addInt (s + ".scale", value.scale);
   prop->addInt (s + ".index", value.index);
}

void PropertyAdapter::add_pointer (string name, CmmBasic * basic)
{
   QString text;
   if (basic == nullptr)
   {
       text = "(null)";
   }
   else
   {
      if (CmmTemplateInstance * instance = basic->toTemplateInstance ()) // before CmmDecl
      {
         text = str (instance->key);
      }
      else if (CmmDecl * decl = basic->toDecl ())
      {
         text = str (decl->item_qual);
      }
      else if (CmmName * name_expr = basic->toName ())
      {
         text = str (get_name (name_expr));
      }
      else
      {
         text = str (basic->type_name ()) + " 0x" + QString::number ((unsigned long long) (void *) basic);
      }
      text = str (kind_to_str (basic->kind)) + " " + text;
   }
   prop->addBasic (str (name), text, basic);
}

void PropertyAdapter::add_unknown (string name)
{
   prop->addTableLine (str (name), "(unknown)");
}

/* ---------------------------------------------------------------------- */

void TreeAdapter::add (string name, CmmBasic * value)
{
   displayCodeItem (branch, name, value);
}

/* ---------------------------------------------------------------------- */


/* FIND GRAMMAR */

void findGrammar (Tree * tree, CodeTreeItem * orig_node)
{
    string key = orig_node->linked_grammar;
    TreeItem * result = nullptr;
    QTreeWidgetItemIterator iter (tree);
    while (*iter)
    {
        CodeTreeItem * node = dynamic_cast <CodeTreeItem *> (*iter);
        if (node != nullptr && node->linked_grammar == key)
           if (result == nullptr)
              result = node;
        iter ++;
    }
    tree->displayItem (result);
}

/* ---------------------------------------------------------------------- */

/* FIND DECLARATION */

CmmDecl * findDecl (CmmScope * scope, QString qual_name)
{
    CmmDecl * decl = nullptr;
    #ifdef USE_CMM
       QStringList list = qual_name.split ('.');
       int cnt = list.size ();
       for (int inx = 0; inx < cnt && scope != nullptr; inx ++)
       {
           string name = list [inx].toStdString ();
           if (scope == nullptr)
           {
              decl = nullptr;
           }
           else
           {
              decl = scope->item_dict.get (name);
              if (decl == nullptr)
                 scope = nullptr;
              else
                 scope = decl->toScope ();
           }
       }
    #endif
    return decl;
}

/* ---------------------------------------------------------------------- */

CodeTreeItem * findBasic (Tree * tree, CmmBasic * basic)
{
    CodeTreeItem * result = nullptr;
    QTreeWidgetItemIterator iter (tree);
    while (*iter)
    {
        CodeTreeItem * node = dynamic_cast <CodeTreeItem *> (*iter);
        if (node != nullptr && node->obj_cmm == basic)
           if (result == nullptr)
              result = node;
        iter ++;
    }
    return result;
}

/* ---------------------------------------------------------------------- */

CodeTreeItem * findItem (Tree * tree, CmmScope * scope, QString qual_name)
{
    CodeTreeItem * result = nullptr;
    CmmDecl * decl = findDecl (scope, qual_name);
    if (decl != nullptr)
    {
        result = findBasic (tree, decl);
    }
    return result;
}

/* ---------------------------------------------------------------------- */

void displayCodeItem (QTreeWidgetItem * target, string name, CmmBasic * basic)
{
    // cout << "displayCodeItem " << name << endl;
    if (basic != NULL)
    {
        CodeTreeItem * node = new CodeTreeItem (target);
        node->basicLocation (basic);

        QString text = "";
        if (basic != NULL)
        {
           if (CmmDecl * decl = basic->toDecl ())
           {
              text = str (decl->item_name);
           }
           else if (CmmSimpleName * simple_name = basic->toSimpleName ())
           {
              text = str (simple_name->id);
           }

            if (text != "") text = text + " : ";
            if (name != "") text = text + str (name) + " : ";
            text = text + str (basic->type_name ());
        }

        node->setText (0, text);
        node->linked_grammar = basic->type_name ();

        displayCodeBranch (node, basic);
    }
}

void displayCodeBranch (QTreeWidgetItem * target, CmmBasic * basic)
{
   // cout << "open branch " << type_name (basic) << " " << basic << endl;

   TreeAdapter adapter;
   adapter.branch = target;
   basic->subitems (&adapter);

   CmmScope * scope = convScope (basic);
   if (scope != nullptr)
   {
      int cnt = scope->registered_list.size ();
      for (int inx = 0; inx < cnt; inx++)
      {
         CmmScope * p = scope->registered_list.get (inx);
         if (p->item_name != "(local)")
            displayCodeItem (target, "", p);
      }

      cnt = scope->item_list.size ();
      for (int inx = 0; inx < cnt; inx++)
      {
          CmmDecl * decl = scope->item_list.get (inx);
          displayCodeItem (target, "", decl);
      }
   }

   // cout << "close branch " << type_name (basic) << endl;
}

/* ---------------------------------------------------------------------- */

void displayCode (Tree * tree, CmmCompiler * parser)
{
   QTreeWidgetItem * branch = tree->invisibleRootItem ();

   // if (global_scope != nullptr)
   /*
   {
      int cnt = parser->global_scope->registered_list.size ();
      for (int inx = 0; inx < cnt; inx++)
      {
          CmmScope * scope = parser->global_scope->registered_list.get (inx);
          displayCodeItem (branch, "", scope);
      }
   }
   */

   if (parser->global_declarations != nullptr)
   {
      for (CmmItem * item = parser->global_declarations->first; item != NULL; item = item->next)
      {
          // if (convDecl (item) != nullptr) // !?
             displayCodeItem (branch, "", item);
      }
   }

   if (parser->global_scope != nullptr)
   {
      int cnt = parser->global_scope->item_list.size ();
      for (int inx = 0; inx < cnt; inx++)
      {
          CmmDecl * decl = parser->global_scope->item_list.get (inx);
          displayCodeItem (branch, "", decl);
      }
   }

   {
      int cnt = parser->stack.size ();
      for (int inx = 0; inx < cnt; inx++)
      {
          displayCodeItem (branch, "stack " + IntToStr (inx), parser->stack.get (inx));
      }
   }
}

/* ---------------------------------------------------------------------- */

void displayScope (QTreeWidgetItem * target, CmmScope * scope);
void displayDeclarationList (QTreeWidgetItem * target, CmmDeclSect * decl_list);

void displayDeclaration (QTreeWidgetItem * target, CmmItem * decl)
{
   #if 0
   CmmDecl * dcl = decl->toDecl ();
   if (dcl != nullptr && dcl->used)
   {
       dcl->item_icon = iconNameToIndex ("info");
       dcl->item_ink = colorNameToIndex ("orange");
   }
   #endif

   // cout << "DECL " << decl->src_file << ", " << decl->src_line << endl;
   // new TreeItem (target, "declaration");
   if (CmmNamespace * ns = decl->toNamespace ())
   {
      CodeTreeItem * node = new CodeTreeItem (target, str (ns->item_name));
      node->basicLocation (ns);
      // if (ns->members != NULL)
      //    displayDeclarationList (node, ns->members);
      displayScope (node, ns);
   }
   else if (CmmClass * cls = decl->toClass ())
   {
      CodeTreeItem * node = new CodeTreeItem (target, str (cls->item_name));
      node->basicLocation (cls);
      // cout << "CLS " << cls->src_file << ", " << cls->src_line << endl;
      // if (cls->members != NULL)
      //    displayDeclarationList (node, cls->members);
      displayScope (node, cls);
   }
   else if (CmmEnum * type = decl->toEnum ())
   {
      CodeTreeItem * node = new CodeTreeItem (target, str (type->item_name));
      node->basicLocation (type);
      if (type->enum_items != NULL)
      {
         for (CmmEnumItem * item = type->enum_items->first; item != NULL; item = item->next)
         {
             CodeTreeItem * node2 = new CodeTreeItem (node, str (item->item_name));
             node2->basicLocation (item);
         }
      }
   }
   else if (CmmSimpleDecl * simple = decl->toSimpleDecl ())
   {
      CodeTreeItem * node = new CodeTreeItem (target, str (simple->item_name));
      node->basicLocation (simple);
      if (simple->body != nullptr)
         displayDeclarationList (node, simple->body->body);
   }
}

void displayDeclarationList (QTreeWidgetItem * target, CmmDeclSect * decl_list)
{
   for (CmmItem * decl = decl_list->first; decl != NULL; decl = decl->next)
   {
      displayDeclaration (target, decl);
   }
}

void displayScope (QTreeWidgetItem * target, CmmScope * scope)
{
    assert (scope != nullptr);
    int cnt = scope->registered_list.size ();
    for (int inx = 0 ; inx < cnt; inx++)
    {
       CmmScope * item = scope->registered_list.get (inx);
       CodeTreeItem * node = new CodeTreeItem (target);
       node->setText (0, str (item->item_name));
       node->basicLocation (item);
       displayScope (node, item);
    }

    cnt = scope->item_list.size ();
    for (int inx = 0 ; inx < cnt; inx++)
    {
       displayDeclaration (target, scope->item_list.get (inx));
    }
}

void displayClasses (Tree * tree, CmmScope * scope)
{
   displayScope (tree->invisibleRootItem(), scope);
}

/* ---------------------------------------------------------------------- */

#ifdef USE_GRAM

void displayGrammarBlock (TreeItem * branch, GrmBlock * block)
{
    for (GrmAlternative * alt = block->first; alt != nullptr; alt = alt->next)
    {
        for (GrmAltItem * item = alt->first; item != nullptr; item = item->next)
        {
            if (GrmNonterminal * nonterm = dynamic_cast <GrmNonterminal * > (item))
            {
                string text = nonterm->name + " : " + nonterm->rule_ref->class_name;
                if (nonterm->field_label != "")
                    text = nonterm->field_label + " : " + text;
                CodeTreeItem * node = new CodeTreeItem (branch, str (text));
                node->grammarLocation (nonterm->location);
            }
            if (GrmEbnf * ebnf = dynamic_cast <GrmEbnf * > (item))
            {
                displayGrammarBlock (branch, ebnf->block);
            }
        }
    }
}

void displayGrammar (Tree * tree, GramEnv * env)
{
    for (GrmRule * rule = env->getFirstRule (); rule != nullptr; rule = rule->getNextRule ())
    {
        string text = rule->name + " : " + rule->class_name;
        Class * cls = rule->rule_class;
        if (cls != nullptr)
           text = text + " " + cls->findTagName () + "=" + cls->cls_tag_value;

        CodeTreeItem * node = new CodeTreeItem (tree->invisibleRootItem (), str (text));
        node->linked_grammar = rule->class_name;
        node->setIcon (0, findIcon ("class"));
        node->grammarLocation (rule->location);

        if (rule->block != nullptr)
           displayGrammarBlock (node, rule->block);
    }
}

#endif // USE_GRAM

/* ---------------------------------------------------------------------- */

CodeTreeItem * showMemoItem (QTreeWidgetItem * branch, CmmDecl * decl)
{
    CodeTreeItem * node = new CodeTreeItem (branch);
    node->setText (0, str (decl->item_name));
    node->basicLocation (decl);
    /*
    node->setToolTip (0, decl->item_qual);
    node->setForeground (0, indexToColor (decl->item_ink));
    node->setIcon (0, indexToIcon (decl->item_icon));
    */
    return node;
}

void showMemo (Memo * memo, QString qual_name)
{
    memo->showTab ();
    #ifdef ALL
    CmmDecl * decl = findDecl (qual_name);
    if (decl != nullptr)
    {
        TreeItem * branch = showMemoItem (memo->invisibleRootItem (), decl);
        CmmScope * scope = decl->toScope ();
        if (scope != nullptr)
        {
           int cnt = scope->item_list.size ();
           for (int inx = 0; inx < cnt; inx ++)
           {
               showMemoItem (branch, scope->item_list [inx]);
           }
        }
        branch->setExpanded (true);
    }
    #endif
}

/* ---------------------------------------------------------------------- */

CLOSE_NAMESPACE

// kate: indent-width 1; show-tabs true; replace-tabs true; remove-trailing-spaces all
