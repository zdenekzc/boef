#ifndef MINIPAS_DATA_HPP
#define MINIPAS_DATA_HPP

#include <string>
#include <vector>
using std::string;
using std::vector;
#include "sequence.h"
#include "minipas_decl.h"

OPEN_NAMESPACE

class MiniPasBasic;
class MiniPasItem;
class MiniPasItemSect;
class MiniPasName;
class MiniPasUseDecl;
class MiniPasVisibility;
class MiniPasExpr;
class MiniPasStatement;
class MiniPasType;
class MiniPasAliasType;
class MiniPasEnumItem;
class MiniPasEnumType;
class MiniPasClassType;
class MiniPasTypeDecl;
class MiniPasConstDecl;
class MiniPasVarDecl;
class MiniPasParamDecl;
class MiniPasQualifiedName;
class MiniPasFuncDecl;
class MiniPasModule;

class PropertyIfc;
class TreeIfc;

typedef int CmmSymbol;

enum MiniPasAccess
{
   PublicAccess,
   PrivateAccess,
   ProtectedAccess,
   PublishedAccess
};

string toAccess (MiniPasAccess value);

enum MiniPasModuleKind
{
   ProgramModule,
   UnitModule,
   LibraryModule
};

string toModuleKind (MiniPasModuleKind value);

enum MiniPasParamMode
{
   ValueParam,
   VarParam,
   ConstParam,
   OutParam
};

string toParamMode (MiniPasParamMode value);

enum MiniPasExprKind
{
   EmptyExpr,
   IdentifierExpr,
   NumberExpr,
   StringExpr,
   BooleanExpr,
   NilExpr,
   UnaryExpr,
   BinaryExpr,
   CallExpr,
   FieldExpr,
   IndexExpr
};

string toExprKind (MiniPasExprKind value);

enum MiniPasOperator
{
   NoOp,
   ParenthesesOp,
   NotOp,
   PlusOp,
   MinusOp,
   MulOp,
   DivOp,
   IntDivOp,
   ModOp,
   AndOp,
   AddOp,
   SubOp,
   OrOp,
   EqOp,
   NeOp,
   LtOp,
   GtOp,
   LeOp,
   GeOp,
   TrueOp,
   FalseOp
};

string toOperator (MiniPasOperator value);

enum MiniPasStatementKind
{
   EmptyStat,
   ExpressionStat,
   AssignStat,
   CompoundStat,
   IfStat,
   WhileStat,
   ForStat
};

string toStatementKind (MiniPasStatementKind value);

enum MiniPasBasic_kind
{
   basicKind,
   itemKind,
   itemSect,
   nameItem,
   useDecl,
   visibilityKind,
   expressionItem,
   statementItem,
   typeKind,
   aliasType,
   enumType,
   classType,
   enumItem,
   typeDecl,
   constDecl,
   varDecl,
   paramDecl,
   qualifiedName,
   funcDecl,
   moduleDecl
};

string toBasic_kind (MiniPasBasic_kind value);
const MiniPasBasic_kind MiniPasBasic_min_tag = basicKind;
const MiniPasBasic_kind MiniPasBasic_max_tag = moduleDecl;
const MiniPasBasic_kind MiniPasItem_min_tag = itemKind;
const MiniPasBasic_kind MiniPasItem_max_tag = moduleDecl;
const MiniPasBasic_kind MiniPasType_min_tag = typeKind;
const MiniPasBasic_kind MiniPasType_max_tag = classType;

class MiniPasBasic
{
public:
   MiniPasBasic_kind kind;
   int src_file;
   int src_line;
   int src_col;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   MiniPasBasic ();
   virtual MiniPasItem * conv_MiniPasItem ();
   virtual MiniPasItem * toMiniPasItem ();
   virtual MiniPasItemSect * conv_MiniPasItemSect ();
   virtual MiniPasItemSect * toMiniPasItemSect ();
   virtual MiniPasName * conv_MiniPasName ();
   virtual MiniPasName * toMiniPasName ();
   virtual MiniPasUseDecl * conv_MiniPasUseDecl ();
   virtual MiniPasUseDecl * toMiniPasUseDecl ();
   virtual MiniPasVisibility * conv_MiniPasVisibility ();
   virtual MiniPasVisibility * toMiniPasVisibility ();
   virtual MiniPasExpr * conv_MiniPasExpr ();
   virtual MiniPasExpr * toMiniPasExpr ();
   virtual MiniPasStatement * conv_MiniPasStatement ();
   virtual MiniPasStatement * toMiniPasStatement ();
   virtual MiniPasType * conv_MiniPasType ();
   virtual MiniPasType * toMiniPasType ();
   virtual MiniPasAliasType * conv_MiniPasAliasType ();
   virtual MiniPasAliasType * toMiniPasAliasType ();
   virtual MiniPasEnumItem * conv_MiniPasEnumItem ();
   virtual MiniPasEnumItem * toMiniPasEnumItem ();
   virtual MiniPasEnumType * conv_MiniPasEnumType ();
   virtual MiniPasEnumType * toMiniPasEnumType ();
   virtual MiniPasClassType * conv_MiniPasClassType ();
   virtual MiniPasClassType * toMiniPasClassType ();
   virtual MiniPasTypeDecl * conv_MiniPasTypeDecl ();
   virtual MiniPasTypeDecl * toMiniPasTypeDecl ();
   virtual MiniPasConstDecl * conv_MiniPasConstDecl ();
   virtual MiniPasConstDecl * toMiniPasConstDecl ();
   virtual MiniPasVarDecl * conv_MiniPasVarDecl ();
   virtual MiniPasVarDecl * toMiniPasVarDecl ();
   virtual MiniPasParamDecl * conv_MiniPasParamDecl ();
   virtual MiniPasParamDecl * toMiniPasParamDecl ();
   virtual MiniPasQualifiedName * conv_MiniPasQualifiedName ();
   virtual MiniPasQualifiedName * toMiniPasQualifiedName ();
   virtual MiniPasFuncDecl * conv_MiniPasFuncDecl ();
   virtual MiniPasFuncDecl * toMiniPasFuncDecl ();
   virtual MiniPasModule * conv_MiniPasModule ();
   virtual MiniPasModule * toMiniPasModule ();
   virtual MiniPasBasic * conv_MiniPasBasic ();
   virtual MiniPasBasic * toMiniPasBasic ();
};

class MiniPasItem : public MiniPasBasic
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   MiniPasItem ();
   virtual MiniPasItem * conv_MiniPasItem ();
   virtual MiniPasItem * toMiniPasItem ();
};

class MiniPasItemSect : public MiniPasItem
{
public:
   Sequence < MiniPasItem * > items;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   MiniPasItemSect ();
   virtual MiniPasItemSect * conv_MiniPasItemSect ();
   virtual MiniPasItemSect * toMiniPasItemSect ();
};

class MiniPasName : public MiniPasItem
{
public:
   string name;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   MiniPasName ();
   virtual MiniPasName * conv_MiniPasName ();
   virtual MiniPasName * toMiniPasName ();
};

class MiniPasUseDecl : public MiniPasItem
{
public:
   string name;
   string path;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   MiniPasUseDecl ();
   virtual MiniPasUseDecl * conv_MiniPasUseDecl ();
   virtual MiniPasUseDecl * toMiniPasUseDecl ();
};

class MiniPasVisibility : public MiniPasItem
{
public:
   MiniPasAccess access;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   MiniPasVisibility ();
   virtual MiniPasVisibility * conv_MiniPasVisibility ();
   virtual MiniPasVisibility * toMiniPasVisibility ();
};

class MiniPasExpr : public MiniPasItem
{
public:
   MiniPasExprKind expr_kind;
   MiniPasOperator op;
   string name;
   string value;
   MiniPasExpr * left;
   MiniPasExpr * right;
   MiniPasItemSect * arguments;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   MiniPasExpr ();
   virtual MiniPasExpr * conv_MiniPasExpr ();
   virtual MiniPasExpr * toMiniPasExpr ();
};

class MiniPasStatement : public MiniPasItem
{
public:
   MiniPasStatementKind stat_kind;
   MiniPasExpr * expression;
   MiniPasExpr * second;
   MiniPasExpr * third;
   MiniPasItemSect * body;
   MiniPasStatement * statement;
   MiniPasStatement * else_statement;
   bool downto;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   MiniPasStatement ();
   virtual MiniPasStatement * conv_MiniPasStatement ();
   virtual MiniPasStatement * toMiniPasStatement ();
};

class MiniPasType : public MiniPasItem
{
public:

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   MiniPasType ();
   virtual MiniPasType * conv_MiniPasType ();
   virtual MiniPasType * toMiniPasType ();
};

class MiniPasAliasType : public MiniPasType
{
public:
   string name;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   MiniPasAliasType ();
   virtual MiniPasAliasType * conv_MiniPasAliasType ();
   virtual MiniPasAliasType * toMiniPasAliasType ();
};

class MiniPasEnumItem : public MiniPasItem
{
public:
   string name;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   MiniPasEnumItem ();
   virtual MiniPasEnumItem * conv_MiniPasEnumItem ();
   virtual MiniPasEnumItem * toMiniPasEnumItem ();
};

class MiniPasEnumType : public MiniPasType
{
public:
   Sequence < MiniPasItem * > items;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   MiniPasEnumType ();
   virtual MiniPasEnumType * conv_MiniPasEnumType ();
   virtual MiniPasEnumType * toMiniPasEnumType ();
};

class MiniPasClassType : public MiniPasType
{
public:
   string parent;
   MiniPasItemSect * members;
   bool with_body;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   MiniPasClassType ();
   virtual MiniPasClassType * conv_MiniPasClassType ();
   virtual MiniPasClassType * toMiniPasClassType ();
};

class MiniPasTypeDecl : public MiniPasItem
{
public:
   string name;
   MiniPasType * definition;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   MiniPasTypeDecl ();
   virtual MiniPasTypeDecl * conv_MiniPasTypeDecl ();
   virtual MiniPasTypeDecl * toMiniPasTypeDecl ();
};

class MiniPasConstDecl : public MiniPasItem
{
public:
   string name;
   string type_id;
   MiniPasExpr * value;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   MiniPasConstDecl ();
   virtual MiniPasConstDecl * conv_MiniPasConstDecl ();
   virtual MiniPasConstDecl * toMiniPasConstDecl ();
};

class MiniPasVarDecl : public MiniPasItem
{
public:
   MiniPasItemSect * names;
   string type_id;
   MiniPasExpr * init;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   MiniPasVarDecl ();
   virtual MiniPasVarDecl * conv_MiniPasVarDecl ();
   virtual MiniPasVarDecl * toMiniPasVarDecl ();
};

class MiniPasParamDecl : public MiniPasItem
{
public:
   MiniPasParamMode mode;
   MiniPasItemSect * names;
   string type_id;
   MiniPasExpr * init;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   MiniPasParamDecl ();
   virtual MiniPasParamDecl * conv_MiniPasParamDecl ();
   virtual MiniPasParamDecl * toMiniPasParamDecl ();
};

class MiniPasQualifiedName : public MiniPasItem
{
public:
   string first;
   string second;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   MiniPasQualifiedName ();
   virtual MiniPasQualifiedName * conv_MiniPasQualifiedName ();
   virtual MiniPasQualifiedName * toMiniPasQualifiedName ();
};

class MiniPasFuncDecl : public MiniPasItem
{
public:
   MiniPasQualifiedName * function_name;
   string result_type;
   bool is_function;
   bool forward;
   MiniPasItemSect * params;
   MiniPasItemSect * local;
   MiniPasItemSect * body;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   MiniPasFuncDecl ();
   virtual MiniPasFuncDecl * conv_MiniPasFuncDecl ();
   virtual MiniPasFuncDecl * toMiniPasFuncDecl ();
};

class MiniPasModule : public MiniPasItem
{
public:
   MiniPasModuleKind module_kind;
   string name;
   MiniPasItemSect * interface_uses;
   MiniPasItemSect * implementation_uses;
   MiniPasItemSect * interface_decl;
   MiniPasItemSect * implementation_decl;
   MiniPasItemSect * init;
   MiniPasItemSect * finish;

      virtual void properties (PropertyIfc * prop);
      virtual void subitems (TreeIfc * tree);
      virtual string type_name ();

   MiniPasModule ();
   virtual MiniPasModule * conv_MiniPasModule ();
   virtual MiniPasModule * toMiniPasModule ();
};

class PropertyIfc
{
   public:
      virtual void add_bool (string name, bool value) {  }
      virtual void add_schar (string name, signed char value) {  }
      virtual void add_short (string name, short value) {  }
      virtual void add_int (string name, int value) {  }
      virtual void add_long_long (string name, long long value) {  }
      virtual void add_unsigned_char (string name, unsigned char value) {  }
      virtual void add_unsigned_short (string name, unsigned short value) {  }
      virtual void add_unsigned_int (string name, unsigned int value) {  }
      virtual void add_unsigned_long_long (string name, unsigned long long value) {  }
      virtual void add_string (string name, string value) {  }
      virtual void add_memory (string name, Memory value) {  }
      virtual void add_pointer (string name, MiniPasBasic * value) {  }
      virtual void add_unknown (string name) {  }

   public:
      PropertyIfc ();
};

class TreeIfc
{
   public:
      virtual void add (string name, MiniPasBasic * value) {  }

   public:
      TreeIfc ();
};

CLOSE_NAMESPACE

#endif //minipas_data.hpp
