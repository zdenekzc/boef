#ifndef CODE_TREE_H
#define CODE_TREE_H

#include "ifc.h"
#include <map>

#include "cmm_data.hpp"
#include "comp.h"
#include "tree.h"

/* ---------------------------------------------------------------------- */

namespace clang
{
    class Decl;
    class Stmt;
    class FunctionDecl;
    class CXXRecordDecl;
    class DeclContext;
    class SourceManager;
    class SourceLocation;
}

/* ---------------------------------------------------------------------- */

OPEN_NAMESPACE

class InputItem;
typedef InputItem * GramLocation;

class GramEnv;
class GrmBlock;

class CmmBasic;
class CmmItem;
class CmmItemSect;

class CmmDecl;
class CmmScope;
class CmmNamespace;
class CmmStat;

class CmmParser;

/* ---------------------------------------------------------------------- */

class CodeTreeItem : public TreeItem
{
public:
    CmmBasic * obj_cmm;

    clang::Decl * obj_clang;
    clang::Stmt * obj_clang_stmt;

    string linked_grammar;

public:
    CodeTreeItem (QTreeWidget * parent, QString text = "");
    CodeTreeItem (QTreeWidgetItem * parent = nullptr, QString text = "");

    void contextMenu (QMenu * menu) override;
    void showProperties (PropertyTable * prop) override;
    // void storeProperty (QString name, QVariant value) overide;

    void basicLocation (CmmBasic * basic);
    void grammarLocation (GramLocation location);
};

/* ---------------------------------------------------------------------- */

class TreeAdapter : public TreeIfc
{
   public:
       QTreeWidgetItem * branch;
       void add (string name, CmmBasic * value) override;
};

/* ---------------------------------------------------------------------- */

class PropertyAdapter : public PropertyIfc
{
   public:
      PropertyTable * prop;

      void add_int (string name, int value) override;
      void add_long_long (string name, long long value) override;
      void add_unsigned_short (string name, unsigned short value) override;
      void add_unsigned_char (string name, unsigned char value) override;
      void add_bool (string name, bool value) override;
      void add_string (string name, string value) override;
      void add_memory (string name, Memory value) override;
      void add_pointer (string name, CmmBasic * value) override;
      void add_unknown (string name) override;
};

/* ---------------------------------------------------------------------- */

void findGrammar (Tree * tree, CodeTreeItem * orig_node);
CmmDecl * findDecl (CmmScope * scope, QString qual_name);
CodeTreeItem * findItem (Tree * tree, CmmScope * scope, QString qual_name);
CodeTreeItem * findBasic (Tree * tree, CmmBasic* basic);

/* ---------------------------------------------------------------------- */

void displayCode (Tree * tree, CmmCompiler * parser);

/* ---------------------------------------------------------------------- */

void displayClasses (Tree * tree, CmmScope * scope);
void displayGrammar (Tree * tree, GramEnv * env);

/* ---------------------------------------------------------------------- */

void showMemo (Memo * memo, QString qual_name);

/* ---------------------------------------------------------------------- */

CLOSE_NAMESPACE

// kate: indent-width 1; show-tabs true; replace-tabs true; remove-trailing-spaces all

#endif // CODE_TREE_H
