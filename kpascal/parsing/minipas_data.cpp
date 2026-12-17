#include "minipas_data.hpp"

OPEN_NAMESPACE

string toAccess (MiniPasAccess value)
{
   switch (value)
   {
      case PublicAccess: return "PublicAccess";
      case PrivateAccess: return "PrivateAccess";
      case ProtectedAccess: return "ProtectedAccess";
      case PublishedAccess: return "PublishedAccess";
   }
   return "";
}

string toModuleKind (MiniPasModuleKind value)
{
   switch (value)
   {
      case ProgramModule: return "ProgramModule";
      case UnitModule: return "UnitModule";
      case LibraryModule: return "LibraryModule";
   }
   return "";
}

string toParamMode (MiniPasParamMode value)
{
   switch (value)
   {
      case ValueParam: return "ValueParam";
      case VarParam: return "VarParam";
      case ConstParam: return "ConstParam";
      case OutParam: return "OutParam";
   }
   return "";
}

string toExprKind (MiniPasExprKind value)
{
   switch (value)
   {
      case EmptyExpr: return "EmptyExpr";
      case IdentifierExpr: return "IdentifierExpr";
      case NumberExpr: return "NumberExpr";
      case StringExpr: return "StringExpr";
      case BooleanExpr: return "BooleanExpr";
      case NilExpr: return "NilExpr";
      case UnaryExpr: return "UnaryExpr";
      case BinaryExpr: return "BinaryExpr";
      case CallExpr: return "CallExpr";
      case FieldExpr: return "FieldExpr";
      case IndexExpr: return "IndexExpr";
   }
   return "";
}

string toOperator (MiniPasOperator value)
{
   switch (value)
   {
      case NoOp: return "NoOp";
      case ParenthesesOp: return "ParenthesesOp";
      case NotOp: return "NotOp";
      case PlusOp: return "PlusOp";
      case MinusOp: return "MinusOp";
      case MulOp: return "MulOp";
      case DivOp: return "DivOp";
      case IntDivOp: return "IntDivOp";
      case ModOp: return "ModOp";
      case AndOp: return "AndOp";
      case AddOp: return "AddOp";
      case SubOp: return "SubOp";
      case OrOp: return "OrOp";
      case EqOp: return "EqOp";
      case NeOp: return "NeOp";
      case LtOp: return "LtOp";
      case GtOp: return "GtOp";
      case LeOp: return "LeOp";
      case GeOp: return "GeOp";
      case TrueOp: return "TrueOp";
      case FalseOp: return "FalseOp";
   }
   return "";
}

string toStatementKind (MiniPasStatementKind value)
{
   switch (value)
   {
      case EmptyStat: return "EmptyStat";
      case ExpressionStat: return "ExpressionStat";
      case AssignStat: return "AssignStat";
      case CompoundStat: return "CompoundStat";
      case IfStat: return "IfStat";
      case WhileStat: return "WhileStat";
      case ForStat: return "ForStat";
   }
   return "";
}

string toBasic_kind (MiniPasBasic_kind value)
{
   switch (value)
   {
      case basicKind: return "basicKind";
      case itemKind: return "itemKind";
      case itemSect: return "itemSect";
      case nameItem: return "nameItem";
      case useDecl: return "useDecl";
      case visibilityKind: return "visibilityKind";
      case expressionItem: return "expressionItem";
      case statementItem: return "statementItem";
      case typeKind: return "typeKind";
      case aliasType: return "aliasType";
      case enumType: return "enumType";
      case classType: return "classType";
      case enumItem: return "enumItem";
      case typeDecl: return "typeDecl";
      case constDecl: return "constDecl";
      case varDecl: return "varDecl";
      case paramDecl: return "paramDecl";
      case qualifiedName: return "qualifiedName";
      case funcDecl: return "funcDecl";
      case moduleDecl: return "moduleDecl";
   }
   return "";
}


MiniPasBasic::MiniPasBasic () :
   src_file (0),
   src_line (0),
   src_col (0)
{
      kind = basicKind;
}

MiniPasItem * MiniPasBasic::conv_MiniPasItem ()
{
      return NULL;
}

MiniPasItem * MiniPasBasic::toMiniPasItem ()
{
      return NULL;
}

MiniPasItemSect * MiniPasBasic::conv_MiniPasItemSect ()
{
      return NULL;
}

MiniPasItemSect * MiniPasBasic::toMiniPasItemSect ()
{
      return NULL;
}

MiniPasName * MiniPasBasic::conv_MiniPasName ()
{
      return NULL;
}

MiniPasName * MiniPasBasic::toMiniPasName ()
{
      return NULL;
}

MiniPasUseDecl * MiniPasBasic::conv_MiniPasUseDecl ()
{
      return NULL;
}

MiniPasUseDecl * MiniPasBasic::toMiniPasUseDecl ()
{
      return NULL;
}

MiniPasVisibility * MiniPasBasic::conv_MiniPasVisibility ()
{
      return NULL;
}

MiniPasVisibility * MiniPasBasic::toMiniPasVisibility ()
{
      return NULL;
}

MiniPasExpr * MiniPasBasic::conv_MiniPasExpr ()
{
      return NULL;
}

MiniPasExpr * MiniPasBasic::toMiniPasExpr ()
{
      return NULL;
}

MiniPasStatement * MiniPasBasic::conv_MiniPasStatement ()
{
      return NULL;
}

MiniPasStatement * MiniPasBasic::toMiniPasStatement ()
{
      return NULL;
}

MiniPasType * MiniPasBasic::conv_MiniPasType ()
{
      return NULL;
}

MiniPasType * MiniPasBasic::toMiniPasType ()
{
      return NULL;
}

MiniPasAliasType * MiniPasBasic::conv_MiniPasAliasType ()
{
      return NULL;
}

MiniPasAliasType * MiniPasBasic::toMiniPasAliasType ()
{
      return NULL;
}

MiniPasEnumItem * MiniPasBasic::conv_MiniPasEnumItem ()
{
      return NULL;
}

MiniPasEnumItem * MiniPasBasic::toMiniPasEnumItem ()
{
      return NULL;
}

MiniPasEnumType * MiniPasBasic::conv_MiniPasEnumType ()
{
      return NULL;
}

MiniPasEnumType * MiniPasBasic::toMiniPasEnumType ()
{
      return NULL;
}

MiniPasClassType * MiniPasBasic::conv_MiniPasClassType ()
{
      return NULL;
}

MiniPasClassType * MiniPasBasic::toMiniPasClassType ()
{
      return NULL;
}

MiniPasTypeDecl * MiniPasBasic::conv_MiniPasTypeDecl ()
{
      return NULL;
}

MiniPasTypeDecl * MiniPasBasic::toMiniPasTypeDecl ()
{
      return NULL;
}

MiniPasConstDecl * MiniPasBasic::conv_MiniPasConstDecl ()
{
      return NULL;
}

MiniPasConstDecl * MiniPasBasic::toMiniPasConstDecl ()
{
      return NULL;
}

MiniPasVarDecl * MiniPasBasic::conv_MiniPasVarDecl ()
{
      return NULL;
}

MiniPasVarDecl * MiniPasBasic::toMiniPasVarDecl ()
{
      return NULL;
}

MiniPasParamDecl * MiniPasBasic::conv_MiniPasParamDecl ()
{
      return NULL;
}

MiniPasParamDecl * MiniPasBasic::toMiniPasParamDecl ()
{
      return NULL;
}

MiniPasQualifiedName * MiniPasBasic::conv_MiniPasQualifiedName ()
{
      return NULL;
}

MiniPasQualifiedName * MiniPasBasic::toMiniPasQualifiedName ()
{
      return NULL;
}

MiniPasFuncDecl * MiniPasBasic::conv_MiniPasFuncDecl ()
{
      return NULL;
}

MiniPasFuncDecl * MiniPasBasic::toMiniPasFuncDecl ()
{
      return NULL;
}

MiniPasModule * MiniPasBasic::conv_MiniPasModule ()
{
      return NULL;
}

MiniPasModule * MiniPasBasic::toMiniPasModule ()
{
      return NULL;
}

MiniPasBasic * MiniPasBasic::conv_MiniPasBasic ()
{
      return this;
}

MiniPasBasic * MiniPasBasic::toMiniPasBasic ()
{
      return this;
}

MiniPasItem::MiniPasItem ()
{
      kind = itemKind;
}

MiniPasItem * MiniPasItem::conv_MiniPasItem ()
{
      return this;
}

MiniPasItem * MiniPasItem::toMiniPasItem ()
{
      return this;
}

MiniPasItemSect::MiniPasItemSect () :
   items ()
{
      kind = itemSect;
}

MiniPasItemSect * MiniPasItemSect::conv_MiniPasItemSect ()
{
      return this;
}

MiniPasItemSect * MiniPasItemSect::toMiniPasItemSect ()
{
      return this;
}

MiniPasName::MiniPasName () :
   name ("")
{
      kind = nameItem;
}

MiniPasName * MiniPasName::conv_MiniPasName ()
{
      return this;
}

MiniPasName * MiniPasName::toMiniPasName ()
{
      return this;
}

MiniPasUseDecl::MiniPasUseDecl () :
   name (""),
   path ("")
{
      kind = useDecl;
}

MiniPasUseDecl * MiniPasUseDecl::conv_MiniPasUseDecl ()
{
      return this;
}

MiniPasUseDecl * MiniPasUseDecl::toMiniPasUseDecl ()
{
      return this;
}

MiniPasVisibility::MiniPasVisibility ()
{
      kind = visibilityKind;
}

MiniPasVisibility * MiniPasVisibility::conv_MiniPasVisibility ()
{
      return this;
}

MiniPasVisibility * MiniPasVisibility::toMiniPasVisibility ()
{
      return this;
}

MiniPasExpr::MiniPasExpr () :
   name (""),
   value (""),
   left (NULL),
   right (NULL),
   arguments (NULL)
{
      kind = expressionItem;
}

MiniPasExpr * MiniPasExpr::conv_MiniPasExpr ()
{
      return this;
}

MiniPasExpr * MiniPasExpr::toMiniPasExpr ()
{
      return this;
}

MiniPasStatement::MiniPasStatement () :
   expression (NULL),
   second (NULL),
   third (NULL),
   body (NULL),
   statement (NULL),
   else_statement (NULL),
   downto (false)
{
      kind = statementItem;
}

MiniPasStatement * MiniPasStatement::conv_MiniPasStatement ()
{
      return this;
}

MiniPasStatement * MiniPasStatement::toMiniPasStatement ()
{
      return this;
}

MiniPasType::MiniPasType ()
{
      kind = typeKind;
}

MiniPasType * MiniPasType::conv_MiniPasType ()
{
      return this;
}

MiniPasType * MiniPasType::toMiniPasType ()
{
      return this;
}

MiniPasAliasType::MiniPasAliasType () :
   name ("")
{
      kind = aliasType;
}

MiniPasAliasType * MiniPasAliasType::conv_MiniPasAliasType ()
{
      return this;
}

MiniPasAliasType * MiniPasAliasType::toMiniPasAliasType ()
{
      return this;
}

MiniPasEnumItem::MiniPasEnumItem () :
   name ("")
{
      kind = enumItem;
}

MiniPasEnumItem * MiniPasEnumItem::conv_MiniPasEnumItem ()
{
      return this;
}

MiniPasEnumItem * MiniPasEnumItem::toMiniPasEnumItem ()
{
      return this;
}

MiniPasEnumType::MiniPasEnumType () :
   items ()
{
      kind = enumType;
}

MiniPasEnumType * MiniPasEnumType::conv_MiniPasEnumType ()
{
      return this;
}

MiniPasEnumType * MiniPasEnumType::toMiniPasEnumType ()
{
      return this;
}

MiniPasClassType::MiniPasClassType () :
   parent (""),
   members (NULL),
   with_body (false)
{
      kind = classType;
}

MiniPasClassType * MiniPasClassType::conv_MiniPasClassType ()
{
      return this;
}

MiniPasClassType * MiniPasClassType::toMiniPasClassType ()
{
      return this;
}

MiniPasTypeDecl::MiniPasTypeDecl () :
   name (""),
   definition (NULL)
{
      kind = typeDecl;
}

MiniPasTypeDecl * MiniPasTypeDecl::conv_MiniPasTypeDecl ()
{
      return this;
}

MiniPasTypeDecl * MiniPasTypeDecl::toMiniPasTypeDecl ()
{
      return this;
}

MiniPasConstDecl::MiniPasConstDecl () :
   name (""),
   type_id (""),
   value (NULL)
{
      kind = constDecl;
}

MiniPasConstDecl * MiniPasConstDecl::conv_MiniPasConstDecl ()
{
      return this;
}

MiniPasConstDecl * MiniPasConstDecl::toMiniPasConstDecl ()
{
      return this;
}

MiniPasVarDecl::MiniPasVarDecl () :
   names (NULL),
   type_id (""),
   init (NULL)
{
      kind = varDecl;
}

MiniPasVarDecl * MiniPasVarDecl::conv_MiniPasVarDecl ()
{
      return this;
}

MiniPasVarDecl * MiniPasVarDecl::toMiniPasVarDecl ()
{
      return this;
}

MiniPasParamDecl::MiniPasParamDecl () :
   names (NULL),
   type_id (""),
   init (NULL)
{
      kind = paramDecl;
}

MiniPasParamDecl * MiniPasParamDecl::conv_MiniPasParamDecl ()
{
      return this;
}

MiniPasParamDecl * MiniPasParamDecl::toMiniPasParamDecl ()
{
      return this;
}

MiniPasQualifiedName::MiniPasQualifiedName () :
   first (""),
   second ("")
{
      kind = qualifiedName;
}

MiniPasQualifiedName * MiniPasQualifiedName::conv_MiniPasQualifiedName ()
{
      return this;
}

MiniPasQualifiedName * MiniPasQualifiedName::toMiniPasQualifiedName ()
{
      return this;
}

MiniPasFuncDecl::MiniPasFuncDecl () :
   function_name (NULL),
   result_type (""),
   is_function (false),
   forward (false),
   params (NULL),
   local (NULL),
   body (NULL)
{
      kind = funcDecl;
}

MiniPasFuncDecl * MiniPasFuncDecl::conv_MiniPasFuncDecl ()
{
      return this;
}

MiniPasFuncDecl * MiniPasFuncDecl::toMiniPasFuncDecl ()
{
      return this;
}

MiniPasModule::MiniPasModule () :
   name (""),
   interface_uses (NULL),
   implementation_uses (NULL),
   interface_decl (NULL),
   implementation_decl (NULL),
   init (NULL),
   finish (NULL)
{
      kind = moduleDecl;
}

MiniPasModule * MiniPasModule::conv_MiniPasModule ()
{
      return this;
}

MiniPasModule * MiniPasModule::toMiniPasModule ()
{
      return this;
}

void MiniPasBasic::properties (PropertyIfc * prop)
{
   prop->add_string ("kind", toBasic_kind (this->kind));
   prop->add_int ("src_file", this->src_file);
   prop->add_int ("src_line", this->src_line);
   prop->add_int ("src_col", this->src_col);
}

void MiniPasBasic::subitems (TreeIfc * tree)
{
}

string MiniPasBasic::type_name ()
{
   return "MiniPasBasic";
}

void MiniPasItem::properties (PropertyIfc * prop)
{
   MiniPasBasic::properties (prop);
}

void MiniPasItem::subitems (TreeIfc * tree)
{
   MiniPasBasic::subitems (tree);
}

string MiniPasItem::type_name ()
{
   return "MiniPasItem";
}

void MiniPasItemSect::properties (PropertyIfc * prop)
{
   MiniPasItem::properties (prop);
}

void MiniPasItemSect::subitems (TreeIfc * tree)
{
   MiniPasItem::subitems (tree);
   for (int subitem_inx = 0; subitem_inx < this->items.size (); subitem_inx++)
      tree->add ("item", this->items.get (subitem_inx));
}

string MiniPasItemSect::type_name ()
{
   return "MiniPasItemSect";
}

void MiniPasName::properties (PropertyIfc * prop)
{
   MiniPasItem::properties (prop);
   prop->add_string ("name", this->name);
}

void MiniPasName::subitems (TreeIfc * tree)
{
   MiniPasItem::subitems (tree);
}

string MiniPasName::type_name ()
{
   return "MiniPasName";
}

void MiniPasUseDecl::properties (PropertyIfc * prop)
{
   MiniPasItem::properties (prop);
   prop->add_string ("name", this->name);
   prop->add_string ("path", this->path);
}

void MiniPasUseDecl::subitems (TreeIfc * tree)
{
   MiniPasItem::subitems (tree);
}

string MiniPasUseDecl::type_name ()
{
   return "MiniPasUseDecl";
}

void MiniPasVisibility::properties (PropertyIfc * prop)
{
   MiniPasItem::properties (prop);
   prop->add_string ("access", toAccess (this->access));
}

void MiniPasVisibility::subitems (TreeIfc * tree)
{
   MiniPasItem::subitems (tree);
}

string MiniPasVisibility::type_name ()
{
   return "MiniPasVisibility";
}

void MiniPasExpr::properties (PropertyIfc * prop)
{
   MiniPasItem::properties (prop);
   prop->add_string ("expr_kind", toExprKind (this->expr_kind));
   prop->add_string ("op", toOperator (this->op));
   prop->add_string ("name", this->name);
   prop->add_string ("value", this->value);
   prop->add_pointer ("left", this->left);
   prop->add_pointer ("right", this->right);
   prop->add_pointer ("arguments", this->arguments);
}

void MiniPasExpr::subitems (TreeIfc * tree)
{
   MiniPasItem::subitems (tree);
   if (left != nullptr)
      tree->add ("left", left);
   if (right != nullptr)
      tree->add ("right", right);
   if (arguments != nullptr)
      tree->add ("arguments", arguments);
}

string MiniPasExpr::type_name ()
{
   return "MiniPasExpr";
}

void MiniPasStatement::properties (PropertyIfc * prop)
{
   MiniPasItem::properties (prop);
   prop->add_string ("stat_kind", toStatementKind (this->stat_kind));
   prop->add_pointer ("expression", this->expression);
   prop->add_pointer ("second", this->second);
   prop->add_pointer ("third", this->third);
   prop->add_pointer ("body", this->body);
   prop->add_pointer ("statement", this->statement);
   prop->add_pointer ("else_statement", this->else_statement);
   prop->add_bool ("downto", this->downto);
}

void MiniPasStatement::subitems (TreeIfc * tree)
{
   MiniPasItem::subitems (tree);
   if (expression != nullptr)
      tree->add ("expression", expression);
   if (second != nullptr)
      tree->add ("second", second);
   if (third != nullptr)
      tree->add ("third", third);
   if (body != nullptr)
      tree->add ("body", body);
   if (statement != nullptr)
      tree->add ("statement", statement);
   if (else_statement != nullptr)
      tree->add ("else_statement", else_statement);
}

string MiniPasStatement::type_name ()
{
   return "MiniPasStatement";
}

void MiniPasType::properties (PropertyIfc * prop)
{
   MiniPasItem::properties (prop);
}

void MiniPasType::subitems (TreeIfc * tree)
{
   MiniPasItem::subitems (tree);
}

string MiniPasType::type_name ()
{
   return "MiniPasType";
}

void MiniPasAliasType::properties (PropertyIfc * prop)
{
   MiniPasType::properties (prop);
   prop->add_string ("name", this->name);
}

void MiniPasAliasType::subitems (TreeIfc * tree)
{
   MiniPasType::subitems (tree);
}

string MiniPasAliasType::type_name ()
{
   return "MiniPasAliasType";
}

void MiniPasEnumItem::properties (PropertyIfc * prop)
{
   MiniPasItem::properties (prop);
   prop->add_string ("name", this->name);
}

void MiniPasEnumItem::subitems (TreeIfc * tree)
{
   MiniPasItem::subitems (tree);
}

string MiniPasEnumItem::type_name ()
{
   return "MiniPasEnumItem";
}

void MiniPasEnumType::properties (PropertyIfc * prop)
{
   MiniPasType::properties (prop);
}

void MiniPasEnumType::subitems (TreeIfc * tree)
{
   MiniPasType::subitems (tree);
   for (int subitem_inx = 0; subitem_inx < this->items.size (); subitem_inx++)
      tree->add ("item", this->items.get (subitem_inx));
}

string MiniPasEnumType::type_name ()
{
   return "MiniPasEnumType";
}

void MiniPasClassType::properties (PropertyIfc * prop)
{
   MiniPasType::properties (prop);
   prop->add_string ("parent", this->parent);
   prop->add_pointer ("members", this->members);
   prop->add_bool ("with_body", this->with_body);
}

void MiniPasClassType::subitems (TreeIfc * tree)
{
   MiniPasType::subitems (tree);
   if (members != nullptr)
      tree->add ("members", members);
}

string MiniPasClassType::type_name ()
{
   return "MiniPasClassType";
}

void MiniPasTypeDecl::properties (PropertyIfc * prop)
{
   MiniPasItem::properties (prop);
   prop->add_string ("name", this->name);
   prop->add_pointer ("definition", this->definition);
}

void MiniPasTypeDecl::subitems (TreeIfc * tree)
{
   MiniPasItem::subitems (tree);
   if (definition != nullptr)
      tree->add ("definition", definition);
}

string MiniPasTypeDecl::type_name ()
{
   return "MiniPasTypeDecl";
}

void MiniPasConstDecl::properties (PropertyIfc * prop)
{
   MiniPasItem::properties (prop);
   prop->add_string ("name", this->name);
   prop->add_string ("type_id", this->type_id);
   prop->add_pointer ("value", this->value);
}

void MiniPasConstDecl::subitems (TreeIfc * tree)
{
   MiniPasItem::subitems (tree);
   if (value != nullptr)
      tree->add ("value", value);
}

string MiniPasConstDecl::type_name ()
{
   return "MiniPasConstDecl";
}

void MiniPasVarDecl::properties (PropertyIfc * prop)
{
   MiniPasItem::properties (prop);
   prop->add_pointer ("names", this->names);
   prop->add_string ("type_id", this->type_id);
   prop->add_pointer ("init", this->init);
}

void MiniPasVarDecl::subitems (TreeIfc * tree)
{
   MiniPasItem::subitems (tree);
   if (names != nullptr)
      tree->add ("names", names);
   if (init != nullptr)
      tree->add ("init", init);
}

string MiniPasVarDecl::type_name ()
{
   return "MiniPasVarDecl";
}

void MiniPasParamDecl::properties (PropertyIfc * prop)
{
   MiniPasItem::properties (prop);
   prop->add_string ("mode", toParamMode (this->mode));
   prop->add_pointer ("names", this->names);
   prop->add_string ("type_id", this->type_id);
   prop->add_pointer ("init", this->init);
}

void MiniPasParamDecl::subitems (TreeIfc * tree)
{
   MiniPasItem::subitems (tree);
   if (names != nullptr)
      tree->add ("names", names);
   if (init != nullptr)
      tree->add ("init", init);
}

string MiniPasParamDecl::type_name ()
{
   return "MiniPasParamDecl";
}

void MiniPasQualifiedName::properties (PropertyIfc * prop)
{
   MiniPasItem::properties (prop);
   prop->add_string ("first", this->first);
   prop->add_string ("second", this->second);
}

void MiniPasQualifiedName::subitems (TreeIfc * tree)
{
   MiniPasItem::subitems (tree);
}

string MiniPasQualifiedName::type_name ()
{
   return "MiniPasQualifiedName";
}

void MiniPasFuncDecl::properties (PropertyIfc * prop)
{
   MiniPasItem::properties (prop);
   prop->add_pointer ("function_name", this->function_name);
   prop->add_string ("result_type", this->result_type);
   prop->add_bool ("is_function", this->is_function);
   prop->add_bool ("forward", this->forward);
   prop->add_pointer ("params", this->params);
   prop->add_pointer ("local", this->local);
   prop->add_pointer ("body", this->body);
}

void MiniPasFuncDecl::subitems (TreeIfc * tree)
{
   MiniPasItem::subitems (tree);
   if (function_name != nullptr)
      tree->add ("function_name", function_name);
   if (params != nullptr)
      tree->add ("params", params);
   if (local != nullptr)
      tree->add ("local", local);
   if (body != nullptr)
      tree->add ("body", body);
}

string MiniPasFuncDecl::type_name ()
{
   return "MiniPasFuncDecl";
}

void MiniPasModule::properties (PropertyIfc * prop)
{
   MiniPasItem::properties (prop);
   prop->add_string ("module_kind", toModuleKind (this->module_kind));
   prop->add_string ("name", this->name);
   prop->add_pointer ("interface_uses", this->interface_uses);
   prop->add_pointer ("implementation_uses", this->implementation_uses);
   prop->add_pointer ("interface_decl", this->interface_decl);
   prop->add_pointer ("implementation_decl", this->implementation_decl);
   prop->add_pointer ("init", this->init);
   prop->add_pointer ("finish", this->finish);
}

void MiniPasModule::subitems (TreeIfc * tree)
{
   MiniPasItem::subitems (tree);
   if (interface_uses != nullptr)
      tree->add ("interface_uses", interface_uses);
   if (implementation_uses != nullptr)
      tree->add ("implementation_uses", implementation_uses);
   if (interface_decl != nullptr)
      tree->add ("interface_decl", interface_decl);
   if (implementation_decl != nullptr)
      tree->add ("implementation_decl", implementation_decl);
   if (init != nullptr)
      tree->add ("init", init);
   if (finish != nullptr)
      tree->add ("finish", finish);
}

string MiniPasModule::type_name ()
{
   return "MiniPasModule";
}

/* PropertyIfc */

PropertyIfc::PropertyIfc ()
{ }

/* TreeIfc */

TreeIfc::TreeIfc ()
{ }

CLOSE_NAMESPACE
