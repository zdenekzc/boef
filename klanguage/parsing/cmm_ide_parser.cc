#include "cmm_ide_parser.h"

namespace Easy {

/* --------------------------------------------------------------------- */

/* Pomocne funkce pro jmena z AST. */

static string cmm_name_id (CmmName * name)
{
   if (name == nullptr) return "";
   switch (name->kind)
   {
      case simpleName:
         return name->toSimpleName ()->id;
      case globalName:
         return cmm_name_id (name->toGlobalName ()->inner_name);
      case destructorName:
         return cmm_name_id (name->toDestructorName ()->inner_name);
      case compoundName:
      {
         CmmCompoundName * cn = name->toCompoundName ();
         return cmm_name_id (cn->right);
      }
      case templateName:
         return cmm_name_id (name->toTemplateName ()->left);
      default:
         return "";
   }
}

static string cmm_name_first_id (CmmName * name)
{
   if (name == nullptr) return "";
   switch (name->kind)
   {
      case simpleName:
         return name->toSimpleName ()->id;
      case globalName:
         return cmm_name_first_id (name->toGlobalName ()->inner_name);
      case destructorName:
         return cmm_name_first_id (name->toDestructorName ()->inner_name);
      case compoundName:
         return cmm_name_first_id (name->toCompoundName ()->left);
      case templateName:
         return cmm_name_first_id (name->toTemplateName ()->left);
      default:
         return "";
   }
}

static CmmName * cmm_declarator_name (CmmDeclarator * declarator)
{
   CmmDeclarator * d = declarator;
   while (d != nullptr)
   {
      if (CmmBasicDeclarator * basic = d->toBasicDeclarator ())
         return basic->qual_name;
      d = d->inner_declarator;
   }
   return nullptr;
}

static bool cmm_declarator_is_function (CmmDeclarator * declarator)
{
   CmmDeclarator * d = declarator;
   while (d != nullptr)
   {
      if (d->toFunctionDeclarator () != nullptr) return true;
      if (d->toConstructorDeclarator () != nullptr) return true;
      d = d->inner_declarator;
   }
   return false;
}

static string cmm_item_id (CmmItem * item)
{
   if (item == nullptr) return "";

   switch (item->kind)
   {
      case namespaceDecl:
         return item->toNamespace ()->name;
      case classDecl:
         return item->toClass ()->name;
      case enumDecl:
         return item->toEnum ()->name;
      case enumItem:
         return item->toEnumItem ()->name;
      case simpleName:
         return item->toSimpleName ()->id;
      case compoundName:
         return cmm_name_id (item->toCompoundName ()->right);
      case templateName:
         return cmm_name_id (item->toTemplateName ()->left);
      case globalName:
         return cmm_name_id (item->toGlobalName ()->inner_name);
      case typedefDecl:
         return cmm_name_id (cmm_declarator_name (item->toTypedef ()->declarator));
      case simpleDecl:
      case constructorDecl:
         return cmm_name_id (cmm_declarator_name (item->toSimpleDecl ()->declarator));
      default:
         return item->item_name;
   }
}

/* --------------------------------------------------------------------- */

EasyCmmParser::EasyCmmParser () :
   m_global_scope (nullptr),
   m_class_being_named (nullptr),
   m_class_qualifier (nullptr),
   m_pending_template (nullptr),
   m_angle_split (false),
   m_in_member_decl (false)
{
   /* IDE parser necte includovane soubory (KDevelop nema seznam -I) */
   opt.ignoreIncludes = true;
   opt.tolerateIncludes = true;
   opt.ignoreErrorDirectives = true;

   /* typy z bezove knihovny C-- (cmm/lib/cmm-containers.h, cmm-string.h);
      IDE parser includovane hlavicky necte, takze je zna predem */
   m_builtin_types.store ("string", true);
   m_builtin_types.store ("auto", true);
   m_builtin_types.store ("Sequence", true);
   m_builtin_types.store ("Dictionary", true);

   m_global_scope = new CmmScope;
   m_global_scope->kind = scopeKind;
   m_global_scope->item_name = "<global>";
   m_display.add (m_global_scope);
}

EasyCmmParser::~EasyCmmParser ()
{
}

/* --------------------------------------------------------------------- */

CmmScope * EasyCmmParser::current_scope ()
{
   if (m_display.size () == 0) return m_global_scope;
   return m_display.last ();
}

void EasyCmmParser::open_scope (CmmScope * scope)
{
   if (scope != nullptr) m_display.add (scope);
}

void EasyCmmParser::close_scope ()
{
   if (m_display.size () > 1) m_display.pop ();
}

/* --------------------------------------------------------------------- */

CmmDecl * EasyCmmParser::search_scope (CmmScope * scope, const string & name, int depth)
{
   if (scope == nullptr || name == "") return nullptr;

   CmmDecl * result = scope->item_dict.get (name);
   if (result != nullptr) return result;

   /* clen tridy zdedeny ze zakladni tridy */
   if (scope->kind == classDecl && depth < 50)
   {
      CmmClass * cls = scope->toClass ();
      if (cls != nullptr && cls->base_list != nullptr)
      {
         for (CmmBaseItem * base = cls->base_list->first; base != nullptr; base = base->next)
         {
            CmmDecl * base_decl = base->from_cls != nullptr ? base->from_cls->item_decl : nullptr;
            CmmScope * base_scope = scope_of (base_decl);
            if (base_scope != nullptr && base_scope != scope)
            {
               CmmDecl * found = search_scope (base_scope, name, depth + 1);
               if (found != nullptr) return found;
            }
         }
      }
   }
   return nullptr;
}

CmmDecl * EasyCmmParser::lookup_name (const string & name)
{
   for (int i = m_display.size () - 1; i >= 0; i --)
   {
      CmmScope * scope = m_display.get (i);
      CmmDecl * result = search_scope (scope, name);
      if (result != nullptr) return result;

      /* using namespace N; */
      for (int k = 0; k < scope->using_list.size (); k ++)
      {
         CmmDecl * used = search_scope (scope->using_list.get (k), name);
         if (used != nullptr) return used;
      }
   }
   return nullptr;
}

CmmScope * EasyCmmParser::scope_of (CmmDecl * decl)
{
   if (decl == nullptr) return nullptr;

   CmmBasic_kind kind = decl->kind;
   if (kind == classDecl || kind == namespaceDecl || kind == enumDecl ||
       kind == templateInstance || kind == scopeKind)
      return decl->toScope ();

   return nullptr;
}

CmmScope * EasyCmmParser::scope_of_type (CmmExpr * expr)
{
   if (expr == nullptr) return nullptr;

   CmmName * name = expr->toName ();
   if (name != nullptr)
      return scope_of (resolve_name (name));

   if (expr->kind == subexprExpr)
      return scope_of_type (expr->toSubexprExpr ()->param);

   return nullptr;
}

CmmScope * EasyCmmParser::scope_of_expr (CmmExpr * expr)
{
   if (expr == nullptr) return nullptr;

   /* pole: bereme typ leve strany (a.b, p->b) */
   if (CmmAccessExpr * access = expr->toAccessExpr ())
      return scope_of_expr (access->left);

   CmmDecl * decl = expr->item_decl;
   if (decl != nullptr)
   {
      CmmScope * scope = scope_of (decl);
      if (scope != nullptr) return scope;

      /* promenna: typ z deklarace */
      if (CmmSimpleDecl * simple = decl->toSimpleDecl ())
         return scope_of_type (simple->type_spec);
   }
   return nullptr;
}

bool EasyCmmParser::is_type_object (CmmDecl * decl)
{
   if (decl == nullptr) return false;

   if (decl->kind == usingDecl)
   {
      CmmUsing * using_decl = decl->toUsing ();
      return using_decl != nullptr && using_decl->alias_type != nullptr;
   }

   return decl->kind == classDecl ||
          decl->kind == enumDecl ||
          decl->kind == typedefDecl ||
          decl->kind == templateDecl;
}

void EasyCmmParser::register_decl (CmmScope * scope, CmmDecl * decl, const string & name)
{
   if (scope == nullptr || decl == nullptr || name == "") return;

   scope->item_dict.store (name, decl);
   scope->item_list.add (decl);
   decl->item_name = name;
   if (decl->item_context == nullptr)
      decl->item_context = scope;
}

CmmDecl * EasyCmmParser::resolve_name (CmmName * name)
{
   if (name == nullptr) return nullptr;

   switch (name->kind)
   {
      case simpleName:
         return lookup_name (name->toSimpleName ()->id);

      case globalName:
      {
         CmmName * inner = name->toGlobalName ()->inner_name;
         if (inner != nullptr && inner->kind == simpleName)
            return search_scope (m_global_scope, inner->toSimpleName ()->id);
         return nullptr;
      }

      case destructorName:
         return resolve_name (name->toDestructorName ()->inner_name);

      case compoundName:
      {
         CmmCompoundName * cn = name->toCompoundName ();
         CmmDecl * left = resolve_name (cn->left);
         CmmScope * scope = scope_of (left);
         if (scope == nullptr) return nullptr;
         return search_scope (scope, cmm_name_id (cn->right));
      }

      case templateName:
         return resolve_name (name->toTemplateName ()->left);

      default:
         return nullptr;
   }
}

bool EasyCmmParser::builtin_type (const string & name)
{
   return m_builtin_types.contains (name);
}

bool EasyCmmParser::template_param (const string & name, bool & is_type)
{
   for (int i = m_template_params.size () - 1; i >= 0; i --)
   {
      Dictionary < string, bool > & dict = m_template_params[i];
      if (dict.contains (name))
      {
         is_type = dict.get (name);
         return true;
      }
   }
   return false;
}

/* --------------------------------------------------------------------- */

string EasyCmmParser::item_name (CmmItem * item)
{
   return cmm_item_id (item);
}

bool EasyCmmParser::name_matches_current_class (CmmItem * item)
{
   if (item == nullptr) return false;
   if (item->kind == destructorName) return true;

   string id = item_name (item);
   if (id == "") return false;

   if (m_in_member_decl && m_class_stack.size () > 0 && m_class_stack.last ()->name == id)
      return true;

   /* Foo::Foo - definice konstruktoru mimo tridu */
   if (item->kind == compoundName)
   {
      CmmCompoundName * cn = item->toCompoundName ();
      string left = cmm_name_first_id (cn->left);
      string right = cmm_name_id (cn->right);
      if (left != "" && left == right) return true;
   }
   return false;
}

/* --------------------------------------------------------------------- */

/* syntakticke predikaty */

bool EasyCmmParser::is_expression (CmmItem * item)
{
   return item != nullptr && ! item->type_flag;
}

bool EasyCmmParser::is_binary_expression (CmmExpr * item)
{
   if (item == nullptr) return false;

   /* X < a, N > - argument skonci pred > nebo , */
   if (m_angle_stack.size () > 0 && m_angle_stack.last () == 0 &&
       (isSymbol (GREATER) || isSymbol (COMMA)))
      return false;

   return ! item->type_flag;
}

bool EasyCmmParser::is_postfix_expression (CmmExpr * item)
{
   if (item == nullptr) return false;

   if (! item->type_flag) return true;

   /* typ v zavorce neni postfix vyraz */
   if (item->kind == subexprExpr) return false;

   if (isSymbol (LPAREN))
   {
      /* T (args) v deklaraci clena tridy je konstruktor, ne volani */
      if (name_matches_current_class (item)) return false;

      /* docasny objekt T (args) - jen pro jmeno tridy/sablony */
      if (item->kind == simpleName || item->kind == compoundName || item->kind == templateName)
         return true;

      return false;
   }

   if (isSymbol (DOT)) return true;

   return false;
}

bool EasyCmmParser::is_cast_expression (CmmExpr * item)
{
   return item != nullptr && item->kind == subexprExpr && item->type_flag;
}

bool EasyCmmParser::is_constructor (CmmItem * item)
{
   if (item == nullptr) return false;
   if (item->kind == destructorName) return true;

   if (item->kind == simpleName)
   {
      if (! m_in_member_decl) return false;
      string id = item->toSimpleName ()->id;
      return m_class_stack.size () > 0 && m_class_stack.last ()->name == id;
   }

   if (item->kind == compoundName)
   {
      CmmCompoundName * cn = item->toCompoundName ();
      string left = cmm_name_first_id (cn->left);
      string right = cmm_name_id (cn->right);
      if (left != "" && left == right) return true;
      if (m_in_member_decl && m_class_stack.size () > 0 && m_class_stack.last ()->name == right)
         return true;
   }
   return false;
}

bool EasyCmmParser::is_template_name (CmmName * item)
{
   /* vola se jen kdyz je aktualni token < (kvalifikovane jmeno) */
   if (item == nullptr || ! isSymbol (LESS)) return false;

   /* a.conv <double> (1), p->as <int> (): sablona metody tridy leve strany */
   if (item->kind == simpleName && stack.size () >= 2 && stack.get (stack.size () - 1) == item)
   {
      CmmBasic * under = stack.get (stack.size () - 2);
      CmmAccessExpr * access = under != nullptr ? under->toAccessExpr () : nullptr;
      if (access != nullptr && access->field_name == nullptr && access->left != nullptr)
      {
         CmmScope * scope = scope_of_expr (access->left);
         if (scope != nullptr)
         {
            CmmDecl * field = search_scope (scope, item->toSimpleName ()->id);
            if (field != nullptr && field->template_decl != nullptr) return true;
         }
      }
   }

   CmmDecl * decl = resolve_name (item);
   if (decl != nullptr)
   {
      if (decl->template_decl != nullptr) return true;
      if (is_type_object (decl)) return true;
   }

   /* kvalifikovane jmeno (std::vector <int>) je temer jiste typ */
   if (item->kind == compoundName || item->kind == globalName) return true;

   /* sablonovy parametr typu vs. hodnoty */
   if (item->kind == simpleName)
   {
      bool is_type = false;
      if (template_param (item->toSimpleName ()->id, is_type)) return is_type;

      /* neznamy typ se pozna jen podle konvence (CamelCase); promenne
         v "i < 10" jsou male a musi zustat porovnanim */
      string id = item->toSimpleName ()->id;
      if (id != "" && id[0] >= 'A' && id[0] <= 'Z') return true;
   }

   return false;
}

bool EasyCmmParser::is_simple_stat (CmmItem * item)
{
   return item != nullptr && ! item->type_flag && ! isSymbol (LBRACE);
}

bool EasyCmmParser::is_label_stat (CmmItem * item)
{
   return item != nullptr && item->kind == simpleName && isSymbol (COLON);
}

bool EasyCmmParser::is_with_stat (CmmItem * item)
{
   return item != nullptr && ! item->type_flag;
}

/* --------------------------------------------------------------------- */

/* typy */

void EasyCmmParser::on_type_name (CmmTypename * item)
{
   if (item != nullptr) item->type_flag = true;
}

void EasyCmmParser::on_const_specifier (CmmConstSpecifier * item)
{
   if (item != nullptr) item->type_flag = true;
}

void EasyCmmParser::on_volatile_specifier (CmmVolatileSpecifier * item)
{
   if (item != nullptr) item->type_flag = true;
}

void EasyCmmParser::on_decl_specifier (CmmDeclSpec * item)
{
   if (item == nullptr) return;

   item->type_flag = true;
   if (item->type_spec != nullptr)
   {
      item->constructor_flag = item->type_spec->constructor_flag;
      item->destructor_flag = item->type_spec->destructor_flag;
   }
}

void EasyCmmParser::on_simple_type (CmmSimpleType * item)
{
   if (item == nullptr) return;

   item->type_flag = true;
   if ((item->a_signed || item->a_unsigned) && ! item->a_short && ! item->a_long && ! item->a_char)
      item->a_int = true;
}

void EasyCmmParser::on_subexpr_expr (CmmSubexprExpr * item)
{
   if (item == nullptr || item->param == nullptr) return;

   item->item_type = item->param->item_type;
   item->type_flag = item->param->type_flag;
}

/* --------------------------------------------------------------------- */

/* jmena */

void EasyCmmParser::on_base_name (CmmName * item)
{
   if (item == nullptr) return;

   if (item->kind == simpleName)
   {
      string id = item->toSimpleName ()->id;

      bool is_type = false;
      if (template_param (id, is_type))
      {
         item->type_flag = is_type;
         return;
      }

      if (builtin_type (id))
      {
         item->type_flag = true;
         return;
      }
   }

   if (item->kind == templateName)
   {
      CmmName * left = item->toTemplateName ()->left;
      if (left != nullptr && left->type_flag) item->type_flag = true;
   }

   CmmDecl * decl = resolve_name (item);
   item->item_decl = decl;
   if (is_type_object (decl)) item->type_flag = true;

   /* Foo::Foo - definice konstruktoru mimo tridu */
   if (item->kind == compoundName)
   {
      CmmCompoundName * cn = item->toCompoundName ();
      string left = cmm_name_first_id (cn->left);
      string right = cmm_name_id (cn->right);
      if (left != "" && left == right) item->type_flag = true;
   }
}

void EasyCmmParser::on_ident_expr (CmmName * item)
{
   if (item == nullptr) return;

   if (item->kind == simpleName)
   {
      string id = item->toSimpleName ()->id;

      bool is_type = false;
      if (template_param (id, is_type))
      {
         item->type_flag = is_type;
         return;
      }

      if (builtin_type (id))
      {
         item->type_flag = true;
         return;
      }
   }

   CmmDecl * decl = resolve_name (item);
   if (decl != nullptr) item->item_decl = decl;
   if (is_type_object (decl)) item->type_flag = true;
}

/* --------------------------------------------------------------------- */

/* rozsahy a deklarace */

void EasyCmmParser::on_namespace (CmmNamespace * item)
{
   if (item == nullptr) return;

   item->item_name = item->name;
   if (item->item_name == "") return;

   CmmDecl * old = search_scope (current_scope (), item->item_name);
   if (old != nullptr && old != item && old->toNamespace () != nullptr)
   {
      /* znovu otevreny namespace: deklarace jdou do puvodniho rozsahu */
      item->item_place = old->toScope ();
   }
   else
   {
      register_decl (current_scope (), item, item->item_name);
   }
}

void EasyCmmParser::on_open_namespace (CmmNamespace * item)
{
   if (item == nullptr) return;
   open_scope (item->item_place != nullptr ? item->item_place : item);
}

void EasyCmmParser::on_close_namespace (CmmNamespace * item)
{
   close_scope ();
}

/* --------------------------------------------------------------------- */

void EasyCmmParser::on_class_name (CmmClass * item)
{
   m_class_being_named = item;
}

void EasyCmmParser::on_class_qualifier (CmmClass * item)
{
   if (item == nullptr) return;

   CmmDecl * decl = m_class_qualifier != nullptr
      ? search_scope (m_class_qualifier, item->name)
      : lookup_name (item->name);

   CmmScope * scope = scope_of (decl);
   if (scope != nullptr)
   {
      m_class_qualifier = scope;
      m_class_outer.store (item, scope);
   }
}

void EasyCmmParser::on_class (CmmClass * item)
{
   if (item == nullptr) return;

   if (m_pending_template != nullptr)
   {
      item->template_decl = m_pending_template;
      m_pending_template = nullptr;
   }

   item->item_name = item->name;
   m_class_being_named = nullptr;
   m_class_qualifier = nullptr;

   if (item->item_name == "") return;   /* anonymni struct/union */

   CmmScope * outer = m_class_outer.contains (item)
      ? m_class_outer.get (item)
      : current_scope ();

   register_decl (outer, item, item->item_name);
   m_known_classes.store (item->item_name, true);
}

void EasyCmmParser::on_open_class (CmmClass * item)
{
   if (item == nullptr) return;

   if (m_class_outer.contains (item))
   {
      open_scope (m_class_outer.get (item));
      m_class_outer_pushed.store (item, true);
   }
   open_scope (item);
   m_class_stack.add (item);
}

void EasyCmmParser::on_close_class (CmmClass * item)
{
   if (m_class_stack.size () > 0) m_class_stack.pop ();
   close_scope ();

   if (item != nullptr && m_class_outer_pushed.contains (item) && m_class_outer_pushed.get (item))
      close_scope ();
}

/* --------------------------------------------------------------------- */

void EasyCmmParser::on_enum (CmmEnum * item)
{
   if (item == nullptr) return;

   item->item_name = item->name;
   if (item->item_name != "") register_decl (current_scope (), item, item->item_name);
}

void EasyCmmParser::on_open_enum (CmmEnum * item)
{
   open_scope (item);
}

void EasyCmmParser::on_close_enum (CmmEnum * item)
{
   close_scope ();
}

void EasyCmmParser::on_enum_item (CmmEnumItem * item)
{
   if (item == nullptr) return;

   item->item_name = item->name;
   if (item->item_name == "") return;

   CmmScope * scope = current_scope ();
   register_decl (scope, item, item->item_name);

   /* neskopovany enum: hodnoty jsou videt i ve vnejsim rozsahu */
   if (scope->kind == enumDecl && m_display.size () > 1)
      register_decl (m_display.get (m_display.size () - 2), item, item->item_name);
}

/* --------------------------------------------------------------------- */

void EasyCmmParser::on_typedef (CmmTypedef * item)
{
   if (item == nullptr) return;

   string name = cmm_name_id (cmm_declarator_name (item->declarator));
   item->item_name = name;
   if (name != "") register_decl (current_scope (), item, name);
}

void EasyCmmParser::on_using (CmmUsing * item)
{
   if (item == nullptr) return;

   if (item->a_namespace)
   {
      CmmScope * scope = scope_of (resolve_name (item->qual_name));
      if (scope != nullptr) current_scope ()->using_list.add (scope);
      return;
   }

   string name = cmm_name_id (item->qual_name);
   if (name == "") return;

   if (item->alias_type != nullptr)
   {
      item->item_name = name;
      register_decl (current_scope (), item, name);
      return;
   }

   CmmDecl * decl = resolve_name (item->qual_name);
   if (decl != nullptr) register_decl (current_scope (), decl, name);
}

/* --------------------------------------------------------------------- */

void EasyCmmParser::on_simple_item (CmmSimpleDecl * item)
{
   if (item == nullptr) return;

   if (m_pending_template != nullptr)
   {
      item->template_decl = m_pending_template;
      m_pending_template = nullptr;
   }

   /* deklarace je videt uz pri cteni jejiho tela/prikazu (for (int i ...)) */
   if (item->kind == constructorDecl) return;

   string name = cmm_name_id (cmm_declarator_name (item->declarator));
   if (name == "") return;

   item->item_name = name;
   register_decl (current_scope (), item, name);
}

void EasyCmmParser::on_simple_declaration (CmmSimpleDecl * item)
{
   if (item == nullptr) return;

   /* konstruktor/destruktor neni hodnota; jmeno tridy zustava typem */
   if (item->kind == constructorDecl) return;

   CmmName * qual_name = cmm_declarator_name (item->declarator);
   string name = cmm_name_id (qual_name);
   if (name == "") name = item->item_name;
   if (name == "") return;

   item->item_name = name;

   CmmScope * scope = current_scope ();

   /* int Foo::f (...) - deklarace patri do rozsahu Foo */
   if (qual_name != nullptr && qual_name->kind == compoundName)
   {
      CmmScope * owner = scope_of (resolve_name (qual_name->toCompoundName ()->left));
      if (owner != nullptr) scope = owner;
   }

   register_decl (scope, item, name);
}

void EasyCmmParser::on_parameter_item (CmmSimpleDecl * item)
{
   if (item != nullptr) m_pending_params.add (item);
}

void EasyCmmParser::on_open_function_params (CmmFunctionDeclarator * item)
{
   m_pending_params.clear ();
}

void EasyCmmParser::on_open_ctor_params (CmmConstructorDeclarator * item)
{
   m_pending_params.clear ();
}

void EasyCmmParser::on_open_function (CmmSimpleDecl * item)
{
   CmmScope * scope = new CmmScope;
   scope->kind = scopeKind;
   scope->item_name = "<function>";
   open_scope (scope);

   for (int i = 0; i < m_pending_params.size (); i ++)
   {
      CmmSimpleDecl * param = m_pending_params.get (i);
      string name = cmm_name_id (cmm_declarator_name (param->declarator));
      if (name != "") register_decl (scope, param, name);
   }
   m_pending_params.clear ();
}

void EasyCmmParser::on_close_function (CmmSimpleDecl * item)
{
   close_scope ();
}

/* --------------------------------------------------------------------- */

/* sablony */

CmmTemplateParam * EasyCmmParser::parse_template_param ()
{
   CmmTemplateParam * param = CmmParser::parse_template_param ();
   if (param == nullptr || m_template_params.size () == 0) return param;

   Dictionary < string, bool > & dict = m_template_params[m_template_params.size () - 1];

   if (CmmTemplateTypeParam * type_param = param->toTemplateTypeParam ())
   {
      if (type_param->simp_name != nullptr && type_param->simp_name->id != "")
         dict.store (type_param->simp_name->id, true);
   }
   else if (CmmTemplateNormalParam * normal_param = param->toTemplateNormalParam ())
   {
      string name = cmm_name_id (cmm_declarator_name (normal_param->declarator));
      if (name != "") dict.store (name, false);
   }
   return param;
}

void EasyCmmParser::on_open_template_list (CmmTemplate * item)
{
   m_template_params.add (Dictionary < string, bool > ());
   on_open_template_args (nullptr);
}

void EasyCmmParser::on_close_template_list (CmmTemplate * item)
{
   on_close_template_args (nullptr);
}

void EasyCmmParser::on_template_params (CmmTemplate * item)
{
   m_pending_template = item;
}

void EasyCmmParser::on_template_declaration (CmmTemplate * item)
{
   m_pending_template = nullptr;
   if (m_template_params.size () > 0) m_template_params.pop ();
}

void EasyCmmParser::on_open_template_args (CmmTemplateArgSect * item)
{
   int inside = 0;
   if (isSymbol (LPAREN) || isSymbol (LBRACKET) || isSymbol (LBRACE)) inside = 1;
   m_angle_stack.add (inside);

   /* X < Y < int >> - token >> byl nacten pred vnitrnim seznamem */
   if (isSymbol (SHR) && m_angle_stack.size () >= 2)
   {
      symbol = GREATER;
      tokenTxt = ">";
      m_angle_split = true;
   }
}

void EasyCmmParser::on_close_template_args (CmmTemplateArgSect * item)
{
   if (m_angle_stack.size () > 0) m_angle_stack.pop ();
}

void EasyCmmParser::track_angle ()
{
   if (m_angle_stack.size () == 0) return;

   int inx = m_angle_stack.size () - 1;
   int inside = m_angle_stack.get (inx);

   if (isSymbol (LPAREN) || isSymbol (LBRACKET) || isSymbol (LBRACE))
      m_angle_stack.change (inx, inside + 1);
   else if ((isSymbol (RPAREN) || isSymbol (RBRACKET) || isSymbol (RBRACE)) && inside > 0)
      m_angle_stack.change (inx, inside - 1);
}

void EasyCmmParser::getToken ()
{
   if (m_angle_split)
   {
      /* druhe > z >>, ktere uzaviralo dva seznamy argumentu sablony */
      m_angle_split = false;
      symbol = GREATER;
      tokenTxt = ">";
      track_angle ();
      return;
   }

   CmmParser::getToken ();

   if (symbol == SHR && m_angle_stack.size () >= 2 && m_angle_stack.last () == 0)
   {
      symbol = GREATER;
      tokenTxt = ">";
      m_angle_split = true;
   }

   track_angle ();
}

/* --------------------------------------------------------------------- */

/* Rozliseni deklarace vs. prikaz v tele tridy: prikazy v tele funkce
   nesmi videt "m_in_member_decl" (Foo (1); je volani, ne konstruktor). */

CmmItem * EasyCmmParser::parse_member_item ()
{
   bool saved = m_in_member_decl;
   m_in_member_decl = true;
   CmmItem * result = CmmParser::parse_member_item ();
   m_in_member_decl = saved;
   return result;
}

CmmItem * EasyCmmParser::parse_stat ()
{
   bool saved = m_in_member_decl;
   m_in_member_decl = false;
   CmmItem * result = CmmParser::parse_stat ();
   m_in_member_decl = saved;
   return result;
}

CmmExpr * EasyCmmParser::parse_postfix_expr ()
{
   CmmExpr * result = CmmParser::parse_postfix_expr ();

   /* T { a, b } - brace init (C++11); na urovni prikazu zustava expr { } with_stat */
   while (result != nullptr && result->type_flag && isSymbol (LBRACE))
   {
      CmmGroupExpr * group = new CmmGroupExpr;
      group->kind = groupExpr;
      storeLocation (group);
      group->left = result;
      stack_pop ();
      stack_push (group);

      checkSymbol (LBRACE);
      group->param_list = parse_expr_list ();
      stack_pop ();
      checkSymbol (RBRACE);

      result = group;
      on_new_expr (result);
   }
   return result;
}

/* --------------------------------------------------------------------- */

} // end of namespace
