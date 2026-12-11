
/* grammar.cc */

#include "grammar.h"

#include "gram_scan.h"
#include "gram_decl.h"
#include "gram_lexer.h"
#include "parsing.h"
#include "product.h"
#include "properties.h"
#include "description.h"
/* cparser: treecode, visitor, tohtml, tolout vynechany (pro cmm.g, pas.g se nepouzivaji) */

#include "str.h"
#include "conv.h"
#include "inf.h"

using namespace std;

OPEN_NAMESPACE

/* ---------------------------------------------------------------------- */

// global variables
static GrmBasic * last_ref_point = NULL;
static string source_file_name;

/* ---------------------------------------------------------------------- */

void set_point (GrmBasic * item)
{
   if (item != NULL && item->location != NULL)
      last_ref_point = item;
}

void reset_point ()
{
   last_ref_point = NULL;
}

void basic_position (GrmBasic * item,
                     string & file_name, int & line, int & column)
{
   file_name = source_file_name;

   line = 0;
   column = 0;

   if (item == NULL || item->getFirstLocation () == NULL)
      item = last_ref_point;

   if (item != NULL)
   {
      GramLocation loc = item->getFirstLocation ();
      if (loc != NULL)
      {
         line = loc->line_num;

         // special handling for nonterminals !?
         if (line == 0)
         {
            #ifdef ALL
            GrmNonterminal * nonterm = dynamic_cast <GrmNonterminal *> (item);
            if (nonterm != NULL)
               line = nonterm->location [nonterm->name_loc_inx]->line_num;
            #endif
         }
      }
   }
}

void gram_debug (string msg, GrmBasic * item)
{
   string file_name;
   int line;
   int column;
   basic_position (item, file_name, line, column);
   debug (msg, file_name, line, column);
}

void gram_info (string msg, GrmBasic * item)
{
   string file_name;
   int line;
   int column;
   basic_position (item, file_name, line, column);
   info (msg, file_name, line, column);
}

void gram_warning (string msg, GrmBasic * item)
{
   string file_name;
   int line;
   int column;
   basic_position (item, file_name, line, column);
   warning (msg, file_name, line, column);
}

void basic_error (string msg, GrmBasic * item)
{
   string file_name;
   int line;
   int column;
   basic_position (item, file_name, line, column);
   error (msg, file_name, line, column);
}

void gram_error (string msg)
{
   basic_error (msg, NULL);
}

void gram_error_item (string msg, GrmBasic * item)
{
   basic_error (msg, item);
}

void gram_error_terminal (string msg, GrmTerminal * item)
{
   string v = (item == NULL) ? "" : item->value;
   basic_error (msg + " [terminal " + v + "]", item);
}

void gram_error_nonterminal (string msg, GrmNonterminal * item)
{
   string n = (item == NULL) ? "" : item->name;
   basic_error (msg+ " [nonterminal " + n + "]", item);
}

/* ---------------------------------------------------------------------- */

EnumType * GramEnv::create_enum_type (string name)
{
   // look for existing type
   EnumType * type = common_module->searchEnum (conf->type_prefix + name);

   if (type == NULL)
   {
      type = new EnumType;
      type->name = conf->type_prefix + name;
      type->group = enum_group;
      common_module->add (type);
   }

   return type;
}

void GramEnv::create_enum_item (EnumType * type, string name)
{
   assert (type != NULL);
   BasicItem * item = type->searchElement (name);

   if (item == NULL)
   {
      EnumItem * enum_item = new EnumItem;
      enum_item->name = name;
      type->add (enum_item);
   }
}

/* ---------------------------------------------------------------------- */

/*
List * Class::find_list (string id)
{
   List * result = seekList (id);
   if (result == NULL)
      gram_error ("Unknown list " + id + " in class " + name);
   return result;
}
*/

/* ---------------------------------------------------------------------- */

bool Class::is_derived_from (Class * type)
{
   Class * cls = this;
   while (cls != type && cls != NULL)
      cls = cls->from;
   return (cls == type);
}

/* ---------------------------------------------------------------------- */

void GramEnv::add_class (Class * cls)
{
   class_dict.store (cls->name, cls);
   insertLastClass (cls);
}

Class * GramEnv::search_class (string id)
{
   return class_dict.get (id);
}

Class * GramEnv::find_class (string id)
{
   Class * cls = class_dict.get (id);
   if (cls == NULL)
      gram_error ("Unknown class " + id);

   return cls;
}

/* ---------------------------------------------------------------------- */

void GramEnv::set_parent_class (Class * cls, string parent_name)
{
    // Class * parent = find_class (parent_name);
    // parent->insertSubClass (cls);
    cls->interface = parent_name; // !?
}

Class * GramEnv::create_class (string name, string parent)
{
   // cout << "CREATE CLASS " << name << " : " << parent << endl;

   // check super class
   if (name == parent)
      gram_error ("Invalid super type: " + name);

   Class * parent_cls = NULL;

   // create parent class before this class
   if (parent != "")
      parent_cls = create_class (parent, "");

   // look for existing class
   Class * cls = search_class (name);

   if (cls == NULL)
   {
      // create new class
      cls = new Class;
      cls->name = name;
      add_class (cls);
      common_module->add (cls);

      /*
      cout << "CREATE CLASS " << name
           << " ... " << common_module->searchElement (name)
           << " ... " << common_module->searchClass (name)
           << " ... " << common_module->getLastElem()->name
           << endl;
      */
   }

   // set super class
   if (parent_cls != NULL)
   {
      if (cls->from != parent_cls)
      {
         if (cls->from != NULL)
         {
            gram_error ("Class " + name + " already has super type " + cls->from->name);
         }
         else
         {
            cls->from = parent_cls;
            cls->from->insertSubClass (cls);
         }
      }
   }

   return cls;
}

/* ---------------------------------------------------------------------- */

inline bool equal_types (string a, string b)
{
   return removeSpaces (a) == removeSpaces (b);
}

/* ---------------------------------------------------------------------- */

Attr * GramEnv::create_attribute (Class * cls, string name, string type, bool browser_tree)
{
   // look for existing attribute
   assert (cls != NULL);
   Attr * attr = cls->seekAttr (conf->field_prefix + name);

   if (attr != NULL)
   {
      // check type
      if (! equal_types (attr->type, type))
         gram_error ("Class " + cls->name + " attribute " + conf->field_prefix + name + ":" +
                     " original type " + attr->type +
                     " redefined with type " + type);
   }

   if (attr == NULL)
   {
      // create new attribute
      attr = new Attr;

      attr->name = conf->field_prefix + name;
      attr->type = type;

      attr->group = attr_group;

      attr->only_variable = true;

      attr->browser_tree = browser_tree;

      #ifdef ALL
      attr->attr_code->no_comment = true;
      attr->attr_code->only_variable = true;
      #endif

      cls->add (attr);

      #ifdef ALL
      if (conf->with_free)
         if (attr->type->to_class () != NULL)
         {
            assert (cls != NULL);
            // INTO
            string obj = attr->Name;
            TStencil io;
            io.putLn ("if (" + obj + " != NULL)");
               io.indent ();
               io.putLn ("delete " + obj + ";");
               io.unindent ();
            AddCode (cls->getCleanup (), io);
            // END
         }
      #endif
   }
   else
   {
      attr->browser_tree |= browser_tree;
   }

   return attr;
}

/* ---------------------------------------------------------------------- */

List * GramEnv::create_list (Class * cls, string name, Class * type)
{
   assert (cls != NULL);
   assert (type != NULL);

   // look for existing list
   List * list = cls->seekList (name);

   if (list != NULL)
   {
      // check type
      if (list->element != type->name)
         gram_error ("Class " + cls->name + " list " + name + ":" +
                     " original type " + list->element +
                     " redefined with type " + type->name);
   }

   if (list == NULL)
   {
      // create new list
      list = new List;

      list->name = name;
      list->element = type->name;

      list->group = list_group;

      // choose suffix
      string suffix1 = "";
      string suffix2 = "";
      if (name != "" && name != "item")
      {
         suffix1 = firstUpperCase (name);

         suffix2 = suffix1; // !? plural

         suffix2 = removeSuffixChar (suffix2, 's');
         suffix2 = suffix2 + 's'; // !?
      }

      list->prefix = conf->list_prefix;
      list->suffix1 = suffix1;
      list->suffix2 = suffix2;

      list->link = "link_item"; // !?
      list->insertLast = "add" + suffix1;

      list->SetNames ();

      list->public_variables = true;

      cls->add (list);

      Module * m = currentModuleOrNull (list);
      // Class * c = m->seekClass (list->element);
      Class * c = m->searchClass (list->element);

      // cout << "LIST " << list->name << " CLASS " << cls->name << " ELEMENT " << list->element
      //      << " MODULE " << m->name  << " ELEMENT CLS " << list->elementCls ()
      //     << " TYPE " << type->name << " TYPE MODULE " << currentModuleOrNull (list)->name << endl;

      // cout << "LIST " << list->name << " ELEMENT " << list->element
      //      << " MODULE " << m->name  << " CLS " << c
      //      << endl;

      assert (list->element != "");
      assert (list->elementCls () != NULL);
   }

   return list;
}

/* ---------------------------------------------------------------------- */

void GramEnv::define_value (Class * target_class, string name, string value)
{
   if (value == "true" || value == "false")
      create_attribute (target_class, name, bool_type);

   // else if (isValidNumber (value)) // !? minus sign
   //    create_attribute (target_class, name, env->int_type);

   else
   {
      EnumType * type = NULL;

      assert (target_class != NULL);
      Attr * attr = target_class->seekAttr (conf->field_prefix + name);

      if (attr == NULL)
      {
         string type_name = target_class->name + "_" + name;
         // type_name = removeSuffix (type_name, ptr_mark); // !? strange
         type = create_enum_type (type_name);
         create_attribute (target_class, name, type->name);
      }
      else
      {
         type = common_module->searchEnum (attr->type);
         if (type == NULL)
         {
            gram_error ("Enumeration variable expected: " + name);
            // string type_name = attr->type;
            // type_name = removeSuffix (type_name, ptr_mark); // !? strange
            // type = create_enum_type (type_name);
         }
      }

      if (value != "")
         create_enum_item (type, value);
   }
}

void GramEnv::define_tag (Class * target_class, string name, string value)
{
    define_value (target_class, name, value);

    // change name
    name = conf->field_prefix + name;
    // cout << "TAG " << target_class->name << " " << name << " = " << value << endl;

    // search another cls_tag_name
    Class * base_class = target_class;
    while (base_class != NULL && base_class->cls_tag_name == "")
       base_class = base_class->from;
    if (base_class != NULL && base_class->cls_tag_name != name)
       gram_error ("Cannot define class tag " + target_class->name + "." + name +
                   ", already defined " + base_class->name + "." + base_class->cls_tag_name);

    // define cls_tag_name
    if (base_class == NULL)
    {
       Attr * attr = NULL;
       Class * attr_cls = NULL;
       Class * cls = target_class;
       while (cls != NULL && attr == NULL)
       {
           attr = cls->searchAttr (name);
           if (attr != NULL)
              attr_cls = cls;
           cls = cls->from;
       }

       // assert (attr_cls != NULL);
       if (attr_cls != NULL) // !?
          attr_cls->cls_tag_name = name;
    }

    if (target_class->cls_tag_value == "")
       target_class->cls_tag_value = value;
    else if (target_class->cls_tag_value != value)
       gram_error ("Class " + target_class->name + " already has tag " + value);
}

void GramEnv::define_set_option (Class * target_class, string name, string value)
{
    define_value (target_class, name, value);

    // change name
    name = conf->field_prefix + name;

    // search another cls_tag_name
    Class * base_class = target_class;
    while (base_class != NULL && base_class->cls_tag_name == "")
       base_class = base_class->from;

    if (base_class != NULL && base_class->cls_tag_name == name)
    {
       // cout << "SET " << target_class->Name << " " << name << " = " << value << endl;
       ClassTag * t = new ClassTag;
       t->name = value; // value, not name
       target_class->insertTag (t);
    }
}

void GramEnv::define_const (Class * target_class, string name, int value)
{
   // INTO
   string value_as_text = IntToStr (value);
   Var * v = new Var;
   v->a_static = true;
   v->type = "const int";
   v->name = name;
   v->init = value_as_text;
   v->access = PublicAccess;
   // io.putLn ("static const int " + name + " = " + value_as_text + ";");
   target_class->add (v);
   // END
}

/* ---------------------------------------------------------------------- */

void GramEnv::define_method (Class * target_class, string name, string param_type)
{
   assert (target_class != NULL);
   if (! target_class->method_dict.contains (name))
   {
      target_class->method_dict.store (name, true);

      // INTO
      Function * f = new Function;
      f->name = name;
      f->addParam (param_type, "");
      f->group = gram_tree2_group;
      f->no_impl = true;
      // io.putLn ("void " + name + " (" + param_type + ");");
      insertMethod (target_class, PublicAccess, f);
      // END
   }

}

/* ---------------------------------------------------------------------- */

void GramEnv::define_parser_method (string result_type,
                                    string name,
                                    string param_type,
                                    string param_name,
                                    int group,
                                    bool to_lexer,
                                    bool simple_impl)
{
   Function * m = parser_method_dict.get (name);
   if (m == NULL)
   {
      m = new Function;
      m->type = result_type;
      m->name = name;
      if (param_type != "")
         m->addParam (param_type, param_name);
      m->group = group;
      if (! simple_impl)
         m->no_impl = true; // user written implementation
      else
      {
         m->a_inline = true; // implementation in header
         m->a_virtual = true;
         if (result_type == "bool")
            m->putLn ("return false;");
         else if (result_type == "string")
            m->putLn ("return " + quoteStr ("") + ";");
      }

      if (to_lexer)
         lexer_class->add (m);
      else
         parser_class->add (m);

      parser_method_dict.store (name, m);
   }
   else
   {
      // %%
      #ifdef ALL
      string old_param_type = "";
      if (m->Params != NULL)
      {
         BasicItem * p = m->Params->getFirstElem ();
         if (p == NULL || p->getNextElem () != NULL)
            old_param_type = "-"; // no pramater or more than one parameter
         else
         {
            ParamDecl * q = p->toParamDecl ();
            assert (q != NULL);
            old_param_type = q->type;
         }
      }

      if (old_param_type != param_type)
          gram_error ("Method " + name + " already defined with another parameter type");
      #endif
   }
}

/* ---------------------------------------------------------------------- */

GrmRule * GramEnv::find_rule (string id)
{
   GrmRule * rule = rule_dict.get (id);
   if (rule == NULL)
      gram_error ("Unknown rule " + id);

   return rule;
}

void GramEnv::create_rule (GrmRule * rule)
{
   if (rule_dict.contains (rule->name))
      gram_error ("Rule already defined: " + rule->name);

   if (rule->mode != primitive_mode)
   {
      GrmAltItem * item = rule->block->first->first;
      if (item != NULL)
         rule->store = item->conv_GrmStoreOption ();
   }

   if (rule->store != NULL)
   {
      rule->store_name = rule->store->name;
      rule->store_class = find_class (rule->store->type);
   }

   rule->nonterm_index = nonterm_count;
   nonterm_count ++;
   nonterm_num_dict.store (rule->nonterm_index, rule);

   rule_dict.store (rule->name, rule);
}

GrmRule * GramEnv::get_nonterm (int inx)
{
   GrmRule * rule = nonterm_num_dict.get (inx);
   assert (rule != NULL);
   return rule;
}

/* ---------------------------------------------------------------------- */

string GramEnv::strip_quotes (string s)
{
   int len = s.length ();
   if (len > 2)
   {
      if (s[0] == quote1 && s[len-1] == quote1)
         s = removeQuotes (s, quote1);
      else if (s[0] == quote2 && s[len-1] == quote2)
         s = removeQuotes (s, quote2);
   }
   return s;
}

/* ---------------------------------------------------------------------- */

void GramEnv::create_delimiter (string text, string id)
{
   GramDelimiter * lit = delimiter_dict.get (text);

   if (lit != NULL && id != "" && id != lit->identifier)
      gram_error ("Delimiter already defined: " + id);

   if (lit == NULL)
   {
      if (id == "")
      {
         delimiter_count ++;
         id = conf->anonymous_delimiter_prefix + IntToStr (delimiter_count);
      }

      lit = new GramDelimiter;
      lit->text = text;
      lit->identifier = id;

      delimiter_dict.store (text, lit);
      insertLastDelimiter (lit);
   }
}

string GramEnv::find_delimiter (string text)
{
   GramDelimiter * lit = delimiter_dict.get (text);

   if (lit == NULL)
      gram_error ("Unknown delimiter: " + text);

   return lit->identifier;
}

/* ---------------------------------------------------------------------- */

void GramEnv::create_keyword (string text)
{
   GramKeyword * token = keyword_dict.get (text);

   if (token == NULL)
   {
      token = new GramKeyword;
      token->text = text;

      keyword_dict.store (text, token);
      insertLastKeyword (token);
   }
}

string GramEnv::find_keyword (string text)
{
   GramKeyword * token = keyword_dict.get (text);

   if (token == NULL)
      gram_error ("Unknown token: " + text);

   return token->text;
}

/* ---------------------------------------------------------------------- */

GramSymbol * GramEnv::create_symbol (string name, string prim, string text, string note)
{
   GramSymbol * symbol = symbol_name_dict.get (name);

   if (symbol == NULL)
   {
      symbol = new GramSymbol;

      symbol->name = name;
      symbol->prim = prim;
      symbol->text = text;
      symbol->note = note;

      symbol->index = symbol_count;
      symbol_count ++;

      symbol_name_dict.store (symbol->name, symbol);
      symbol_prim_dict.store (symbol->prim, symbol);
      symbol_text_dict.store (symbol->text, symbol);
      symbol_num_dict.store  (symbol->index, symbol);

      insertLastSymbol (symbol);
   }

   return symbol;
}

GramSymbol * GramEnv::find_primitive_symbol (string text)
{
   GramSymbol * symbol = symbol_prim_dict.get (text);
   if (symbol == NULL)
   {
      gram_error ("Unknown primitive symbol " + text);
   }

   return symbol;
}

GramSymbol * GramEnv::find_symbol (string text)
{
   GramSymbol * symbol = symbol_text_dict.get (text);
   if (symbol == NULL)
   {
      gram_error ("Unknown symbol " + text);
   }

   return symbol;
}

GramSymbol * GramEnv::get_symbol (int inx)
{
   GramSymbol * symbol = symbol_num_dict.get (inx);
   assert (symbol != NULL);
   return symbol;
}

/* ---------------------------------------------------------------------- */

GramSet * GramEnv::allocate_set ()
{
   GramSet * result = new GramSet;
   result->allocate (symbol_count);
   return result;
}

/* ---------------------------------------------------------------------- */

string GramEnv::locationName (int inx)
{
   string txt = conf->internal_prefix + "location";
   if (conf->fixed_notes)
      return txt + '_' + IntToStr (inx);
   else
      return txt + " [" + IntToStr (inx-1) + "]";
}

string GramEnv::startNoteName (int inx)
{
   string txt = conf->internal_prefix + "start_note";

   if (conf->fixed_notes)
      return txt + '_' + IntToStr (inx);
   else
      return txt + " [" + IntToStr (inx-1) + "]";
}

string GramEnv::stopNoteName (int inx)
{
   string txt = conf->internal_prefix + "stop_note";

   if (conf->fixed_notes)
      return txt + '_' + IntToStr (inx);
   else
      return txt + " [" + IntToStr (inx-1) + "]";
}

/* ---------------------------------------------------------------------- */

/* optimized binary expressions */

#if 0
void GramEnv::calculate_level (GrmRule * rule)
{
   GrmBinaryBlock * block = rule->real_rule->cont->conv_GrmBinaryBlock ();
   assert (block != NULL);
   GrmRule * r = this->find_rule (block->sub_rule);

   if (r->mode == binary_mode)
   {
      if (r->binary_level == 0)
         calculate_level (r);
      rule->binary_level = r->binary_level + 1;
   }
   else
   {
      rule->binary_level = 1;

      if (this->basic_binary_rule != NULL)
         error ("BasicItem binary expression already defined");

      this->basic_binary_rule = r;
   }
}

void GramEnv::calculate_binary_levels ()
{
   GrmRule * r = this->getFirstRule ();
   while (r != NULL)
   {
       if (r->mode == binary_mode)
          calculate_level (r);

       r = r->getNextRule ();
   }

   if (this->basic_binary_rule == NULL)
      error ("Cannot find basic binary expression");
}
#endif

/****************************** READ OPTIONS ******************************/

void checkIdent (string & result, string value)
{
   if (! isValidIdent (value))
      gram_error ("Identifier expected: " + value);
   else
      result = value;
}

void checkIdentOrEmpty (string & result, string value)
{
   if (isValidIdent (value))
      result = value;
   else if (value == two_quotes)
      result = "";
   else
      gram_error ("Identifier or emmpty string expected: " + value);
}

void checkBoolean (bool & result, string value)
{
   if (value != "true" && value != "false")
      gram_error ("Boolean constatnt expected: " + value);
   else
      result = (value == "true");
}

void checkString (string & result, string value)
{
   if (value != "" && value [0] != '"')
      gram_error ("String expected: " + value);
   else
      result = removeQuotes (value);
}

/* ---------------------------------------------------------------------- */

void GramEnv::read_option_values (EnvInput & io)
{
   io.checkIdent ("options");
   io.checkSeparator ('{');

   while (! io.isSeparator ('}'))
   {
      string name = io.readIdent ();

      io.checkSeparator ('=');

      if (! io.isIdentToken () && ! io.isNumber () && ! io.isString ())
         io.error ("Option value expected");
      string value = io.tokenTxt;
      io.nextToken ();

      /* file names */

      if (name == "common_header")
         checkIdent (conf->common_header, value);

      else if (name == "common_name")
         checkIdent (conf->common_name, value);

      else if (name == "public_header")
         checkIdent (conf->public_header, value);

      else if (name == "private_header")
         checkIdent (conf->private_header, value);

      else if (name == "symbol_header")
         checkIdent (conf->symbol_header, value);

      else if (name == "lexer_name")
         checkIdent (conf->lexer_name, value);

      else if (name == "parser_name")
         checkIdent (conf->parser_name, value);

      else if (name == "product_name")
         checkIdent (conf->product_name, value);

      // else if (name == "browser_name")
      //   checkIdent (conf->browser_name, value);

      else if (name == "visitor_name")
         checkIdent (conf->visitor_name, value);

      else if (name == "hpp_suffix")
         checkString (conf->hpp_suffix, value);

      else if (name == "cpp_suffix")
         checkString (conf->cpp_suffix, value);

      else if (name == "html_output")
         checkString (conf->html_output, value);

      else if (name == "lout_output")
         checkString (conf->lout_output, value);

      else if (name == "description_output")
         checkString (conf->description_output, value);

      /* namespace and class names */

      else if (name == "product_namespace")
         checkIdent (conf->product_namespace, value);

      else if (name == "automatic_namespace")
         checkBoolean (conf->automatic_namespace, value);

      else if (name == "virtual_parse")
         checkBoolean (conf->virtual_parse, value);

      else if (name == "lexer_class")
         checkIdent (conf->lexer_class, value);

      else if (name == "lexer_super_class")
         checkIdent (conf->lexer_super_class, value);

      else if (name == "parser_class")
         checkIdent (conf->parser_class, value);

      else if (name == "parser_super_class")
         checkIdent (conf->parser_super_class, value);

      else if (name == "product_class")
         checkIdent (conf->product_class, value);

      else if (name == "product_super_class")
         checkIdent (conf->product_super_class, value);

      // else if (name == "browser_class")
      //   checkIdent (conf->browser_class, value);

      else if (name == "visitor_class")
         checkIdent (conf->visitor_class, value);

      /* options */

      else if (name == "browser_code")
         checkBoolean (conf->browser_code, value);

      else if (name == "tree_code")
         checkBoolean (conf->tree_code, value);

      else if (name == "notes")
         checkBoolean (conf->notes, value);

      else if (name == "only_start_notes")
         checkBoolean (conf->only_start_notes, value);

      else if (name == "fixed_notes")
         checkBoolean (conf->fixed_notes, value);

      else if (name == "locations")
         checkBoolean (conf->locations, value);

      else if (name == "store_first_location")
         checkIdentOrEmpty (conf->store_first_location, value);

      else if (name == "ignore_notes")
         checkBoolean (conf->ignore_notes, value);

      else if (name == "ignore_locations")
         checkBoolean (conf->ignore_locations, value);

      else if (name == "note_type")
         checkIdent (conf->note_type, value);

      else if (name == "location_type")
         checkIdent (conf->location_type, value);

      else if (name == "mark_type")
         checkIdent (conf->mark_type, value);

      else if (name == "note_init")
         checkString (conf->note_init, value);

      else if (name == "location_init")
         checkString (conf->location_init, value);

      else if (name == "anonymous_fields")
         checkBoolean (conf->anonymous_fields, value);

      else if (name == "ignore_send_options")
         checkBoolean (conf->ignore_send_options, value);

      else if (name == "ignore_output_options")
         checkBoolean (conf->ignore_output_options, value);

      else if (name == "ignore_execute_options")
         checkBoolean (conf->ignore_execute_options, value);

      else if (name == "ignore_tag_marks")
         checkBoolean (conf->ignore_tag_marks, value);

       else if (name == "subst_type")
          checkIdent (conf->subst_type, value);

      else if (name == "without_try") // !? not in inp
         checkBoolean (conf->without_try, value);

      else if (name == "with_free") // !? not in inp
         checkBoolean (conf->with_free, value);

      else if (name == "with_stack") // !? not in inp
         checkBoolean (conf->with_stack, value);

      /* identifier prefixes */

      else if (name == "rule_prefix")
         checkIdentOrEmpty (conf->rule_prefix, value);

      else if (name == "interface_prefix")
         checkIdentOrEmpty (conf->interface_prefix, value);

      else if (name == "type_prefix")
         checkIdentOrEmpty (conf->type_prefix, value);

      else if (name == "field_prefix")
         checkIdentOrEmpty (conf->field_prefix, value);

      else if (name == "list_prefix")
         checkIdentOrEmpty (conf->list_prefix, value);

      else if (name == "internal_prefix")
         checkIdentOrEmpty (conf->internal_prefix, value);

      else if (name == "send_func_prefix")
         checkIdentOrEmpty (conf->send_func_prefix, value);

      else if (name == "send_internal_prefix")
         checkIdentOrEmpty (conf->send_internal_prefix, value);

      else if (name == "open_func_prefix")
         checkIdentOrEmpty (conf->open_func_prefix, value);

      else if (name == "close_func_prefix")
         checkIdentOrEmpty (conf->close_func_prefix, value);

      else if (name == "conv_func_prefix")
         checkIdentOrEmpty (conf->conv_func_prefix, value);

      else if (name == "conv_func_remove")
         checkIdentOrEmpty (conf->conv_func_remove, value);

      else if (name == "util_func_prefix")
         checkIdentOrEmpty (conf->util_func_prefix, value);

      else if (name == "tag_prefix")
         checkIdentOrEmpty (conf->tag_prefix, value);

      else if (name == "tag_remove")
         checkIdentOrEmpty (conf->tag_remove, value);

      else if (name == "tag_suffix")
         checkIdentOrEmpty (conf->tag_suffix, value);

      else if (name == "param_prefix")
         checkIdentOrEmpty (conf->param_prefix, value);

      else if (name == "counter_prefix")
         checkIdentOrEmpty (conf->counter_prefix, value);

      else if (name == "subitem_prefix")
         checkIdentOrEmpty (conf->subitem_prefix, value);

      else if (name == "variable_prefix")
         checkIdentOrEmpty (conf->variable_prefix, value);

      else if (name == "default_sequence")
         checkIdent (conf->default_sequence, value);

      else if (name == "default_subitem")
         checkIdent (conf->default_subitem, value);

      /* symbol type */

      else if (name == "symbol_type")
         checkIdent (conf->symbol_type, value);

      else if (name == "conv_type")
         checkIdent (conf->conv_type, value);

      else if (name == "no_symbol")
         checkIdent (conf->no_symbol, value);

      else if (name == "primitive_prefix")
         checkIdentOrEmpty (conf->primitive_prefix, value);

      else if (name == "delimiter_prefix")
         checkIdentOrEmpty (conf->delimiter_prefix, value);

      else if (name == "anonymous_delimiter_prefix")
         checkIdentOrEmpty (conf->anonymous_delimiter_prefix, value);

      else if (name == "keyword_prefix")
         checkIdentOrEmpty (conf->keyword_prefix, value);

      /* binary and unary expressions */

      else if (name == "basic_type")
         checkIdent (conf->basic_type, value);

      else io.error ("Unknown option " + name);

      io.checkSeparator (';');
   }
   io.checkSeparator ('}');
}

/* ---------------------------------------------------------------------- */

void GramEnv::read_options (EnvInput & io)
{
   assert (conf != NULL);
   read_option_values (io);

   // default description file is derived from the grammar name (cmm.g -> cmm_description.tpp)
   if (conf->description_output == "")
   {
      string stem = removeSuffix (removePath (inp_name), ".g");
      if (stem != "")
         conf->description_output = stem + "_description.tpp";
   }

   if (conf->common_header == "")
      gram_error ("Missing common_header option");

   if (conf->common_name == "")
      gram_error ("Missing common_name option");

   if (conf->parser_name == "")
      gram_error ("Missing parser_name option");

   if (conf->lexer_class == "")
      conf->lexer_class = conf->lexer_name;

   if (conf->parser_class == "")
      conf->parser_class = conf->parser_name;

   if (conf->product_class == "")
      conf->product_class = conf->product_name;

   // if (conf->browser_class == "")
   //    conf->browser_class = conf->browser_name;

   if (conf->visitor_class == "")
      conf->visitor_class = conf->visitor_name;

   if (conf->public_header == "" && conf->private_header != "")
      gram_error ("Missing public_header option (and private_header is not empty)");
}

/**************************** READ LITERALS *****************************/

void GramEnv::read_literals (EnvInput & io)
{
   io.checkIdent ("literals");
   io.checkSeparator ('{');

   while (! io.isSeparator ('}'))
   {
      string name = io.readIdent ();

      io.checkSeparator (':');

      if (! io.isString () && ! io.isChar ())
         io.error ("String or character value expected");
      string value = io.tokenVal;
      io.nextToken ();

      create_delimiter (value, name);

      io.checkSeparator (';');
   }
   io.checkSeparator ('}');
}

/**************************** READ EXTENSIONS *****************************/

void GramEnv::read_extension (EnvInput & io)
{
   io.checkIdent ("extension");
   string name = io.readIdent ();

   Module * module = NULL;
   bool into_include = hasSuffix (name, "_include");

   if (name == "lexer_include" || name == "lexer_header")
      module = lexer_module;
   else if (name == "parser_include" || name == "parser_header")
      module = parser_module;
   else if (name == "common_include" || name == "common_header")
      module = common_module;
   else if (name == "product_include" || name == "product_header" )
      module = product_module;
   // else if (name == "browser_include" || name == "browser_header" )
   //    module = browser_module;
   else io.error ("Unknown extension key: " + name);

   EnvOptions save_options;
   io.saveOptions (save_options);

   io.opt.hashDirectives = false;
   io.opt.atDirectives = false;
   io.opt.dollarDirectives = false;

   io.opt.reportSpaces = true;
   io.opt.reportComments = true;
   io.opt.reportLineCont = true;
   io.opt.reportEol = true;

   io.checkSeparator ('{');

   string code = "";
   int level = 1;
   while (level  > 0)
   {
      if (io.isSeparator ('{')) level ++;
      if (io.isSeparator ('}')) level --;
      if (level > 0)
      {
         code = code + io.tokenTxt;
         io.getSimpleToken ();
      }
   }

   io.restoreOptions (save_options);
   io.checkSeparator ('}');

   code = trimLines (code); // remove leading and trailing white spaces and empty lines
   code = normalizeLines (code); // change end of lines to lf

   if (code != "")
   {
      SimpleDecl * decl = new SimpleDecl;
      decl->kind = intf;
      decl->group = into_include ? include_group : extension_group;
      decl->putLn (code);
      module->add (decl);
   }
}

/******************************* READ TYPES *******************************/

void GramEnv::read_enum (EnvInput & io)
{
   io.checkIdent ("enum");

   EnumType * enum_type = new EnumType;
   enum_type->name = io.readIdent ();

   if (io.isSeparator ('<'))
   {
      io.nextToken ();
      io.checkIdent ("external");
      io.checkSeparator ('>');
      enum_type->no_impl = true;
   }

   io.checkSeparator ('{');

   bool cont = false;
   while (! io.isSeparator ('}'))
   {
      if (cont)
         io.checkSeparator (',');
      else
         cont = true;

      EnumItem * item = new EnumItem;
      item->name = io.readIdent ();
      enum_type->add (item);
   }

   io.checkSeparator ('}');

   if (io.isSeparator (';')) // !?
      io.checkSeparator (';');

   enum_type->group = enum_group;
   common_module->add (enum_type);
   create_enum_type (enum_type->name);
}

void GramEnv::read_class (EnvInput & io)
{
   TAccess acs = io.isIdent ("struct") ? PublicAccess : PrivateAccess;
   io.nextToken (); // skip struct or class keyword

   string Name = io.readIdent ();
   string parent = "";

   if (io.isSeparator (':'))
   {
       io.nextToken ();
       if (io.isIdent ("public"))
          io.nextToken ();
       parent = io.readIdent ();
   }

   Class * cls = NULL;
   Class * gram_cls = NULL;

   // is it class from another module
   if (Name == lexer_class->name)
      cls = lexer_class;
   else if (Name == parser_class->name)
      cls = parser_class;
   else if (Name == product_class->name)
      cls = product_class;

   if (cls != NULL && parent != "")
      io.error ("parent class for this class must be defined in options section");

   if (cls == NULL)
   {
      gram_cls = create_class (Name, parent);
      cls = gram_cls;
   }

   if (io.isSeparator ('<'))
   {
      io.nextToken ();
      string tag_name = io.readIdent ();
      io.checkSeparator ('=');
      string tag_value = io.readIdent ();
      io.checkSeparator ('>');

      define_tag (gram_cls, tag_name, tag_value);
   }

   // remember last item_type
   BasicItem * last = cls->getLastElem ();

   io.checkSeparator ('{');

   // add members into extension group
   while (! io.isSeparator ('}'))
   {
      if (io.isIdent ("list"))
      {
         io.checkIdent ("list");
         io.checkSeparator ('<');
         string list_element = io.readIdent ();
         io.checkSeparator ('>');
         string list_name = io.readIdent ();
         io.checkSeparator (';');
         Class * elem_cls = create_class (list_element, "");
         create_list (gram_cls, list_element, elem_cls);
         // create list using grammar function create_list, not by readMember
      }
      else if (io.isIdent ("map") || io.isIdent ("Dictionary"))
      {
         string type_name = io.readIdent ();
         io.checkSeparator ('<');
         string index_element = io.readIdent ();
         io.checkSeparator (',');
         string list_element = io.readIdent ();
         string asterisk = "";
         if (io.isSeparator ('*'))
         {
             io.getToken();
             asterisk = " *";
         }
         io.checkSeparator ('>');
         string list_name = io.readIdent ();
         io.checkSeparator (';');

         Var * decl = new Var;
         decl->type = type_name + " < " + index_element + ", " + list_element + asterisk + " >";
         decl->name = list_name;
         decl->access = acs;
         decl->group = extension_group;
         cls->insertLastElem (decl);
      }
      else if (io.isIdent ("vector") || io.isIdent ("Sequence") ||
               io.isIdent ("queue")  || io.isIdent ("Queue"))
      {
         string type_name = io.readIdent ();
         io.checkSeparator ('<');
         string list_element = io.readIdent ();
         string asterisk = "";
         if (io.isSeparator ('*'))
         {
             io.getToken();
             asterisk = " *";
         }
         io.checkSeparator ('>');
         string list_name = io.readIdent ();
         io.checkSeparator (';');

         Var * decl = new Var;
         decl->type = type_name + " < " + list_element + asterisk + " >";
         decl->name = list_name;
         decl->access = acs;
         decl->group = extension_group;
         cls->insertLastElem (decl);
      }
      else
      {
         cls->readMember (io, acs, extension_group);
      }
   }

   io.checkSeparator ('}');

   if (io.isSeparator (';')) // !?
      io.checkSeparator (';');

   if (gram_cls != NULL)
   {
      // !? convert variables to attributes
      BasicItem * item = cls->getFirstElem ();
      if (last != NULL)
         item = last->getNextElem (); // onlu new items
      while (item != NULL)
      {
         BasicItem * nxt = item->getNextElem ();
         Var * v = item->toVar ();
         if (v != NULL)
         {
            Attr * attr = create_attribute (gram_cls, v->name, v->type);
            attr->init = v->init;
            attr->group = attr_group;
            v->removeElem ();
            // info ("attr " + v->Name + " : " + v->type);
         }
         item = nxt;
      }
   }
}

void GramEnv::read_method (EnvInput & io, StringDictionary & func_dict)
{
   io.nextToken ();
   string method_name = io.readIdent ();
   io.checkSeparator (':');
   bool cont = true;
   while (cont)
   {
      string rule_name = io.readIdent ();

      if (func_dict.contains (rule_name))
      {
         error ("Cannot register " + method_name + ", rule " + rule_name + "has already registered method " + func_dict.get (rule_name));
      }
      func_dict.store (rule_name, method_name);

      if (io.isSeparator (','))
         io.nextToken ();
      else
         cont = false;
   }
}

/****************************** READ GROUPS *******************************/

void GramEnv::read_list (EnvInput & io, StringSequence & list)
{
   io.nextToken (); // skip name

   if (io.isSeparator ('='))
      io.nextToken ();

   bool par = false;
   if (io.isSeparator ('('))
   {
      io.nextToken ();
      par = true;
   }

   if (io.isIdentToken ())
      list.add (io.readIdent ());

   while (io.isSeparator (','))
   {
      io.nextToken ();
      list.add (io.readIdent ());
   }

   if (par)
      io.checkSeparator (')');
}

void GramEnv::read_group (EnvInput & io)
{
   io.nextToken (); // skip group keyword
   string name = io.readIdent ();
   if (group_dict.contains (name))
      gram_error ("Group already defined: " + name);

   GramGroup * grp = new GramGroup;
   grp->group_name = name;
   group_list.add (grp);
   group_dict.store (name, grp);

   io.checkSeparator ('{');

   if (io.isIdent ("reuse"))
       grp->rewrite_items = false;
   else if (io.isIdent ("rewrite"))
       grp->rewrite_items = true;
   else
      io.error ("reuse or rewrite expected");
   io.nextToken (); // skip keyword

   bool par = false;
   if (io.isSeparator ('('))
   {
      io.nextToken ();
      par = true;
   }

   grp->from_type = io.readIdent ();

   if (par)
      io.checkSeparator (')');

   while (! io.isSeparator ('}'))
   {
           if (io.isIdent ("include"))  read_list (io, grp->include_list);
      else if (io.isIdent ("exclude"))  read_list (io, grp->exclude_list);
      else if (io.isIdent ("priority")) read_list (io, grp->priority_list);
      else if (io.isIdent ("call"))    read_list (io, grp->call_list);
      else io.error ("include, exclude, priority or call expected");
   }

   io.checkSeparator ('}');
}

void GramEnv::read_artificial_item (EnvInput & io)
{
   io.nextToken (); // skip artificial keyword
   io.checkSeparator ('{');

   string group_name = io.readIdent();

   if (! group_dict.contains (group_name))
      gram_error ("Unknown group: " + group_name);
   GramGroup * grp = group_dict.get (group_name);

   GramArtificialItem * item = new GramArtificialItem;
   grp->artificial_list.add (item);

   io.checkSeparator (',');

   item->item_name = io.readIdent ();
   io.checkSeparator (',');

   item->type_name = io.readIdent ();
   item->super_name = "";
   if (io.isSeparator (':')) // optional base class: CmmEolStat:CmmArtificialStat (read for grm compatibility; gram takes the base from group reuse)
   {
      io.nextToken ();
      item->super_name = io.readIdent ();
   }
   io.checkSeparator (',');

   item->tag_name = io.readIdent ();
   io.checkSeparator ('=');
   item->tag_value = io.readIdent ();

   if (io.isSeparator (','))
   {
      io.checkSeparator (',');
      item->output_func = io.readIdent ();
   }
   io.checkSeparator ('}');
}

void GramEnv::read_type_alias (EnvInput & io)
{
   io.nextToken (); // skip type keyword
   GramTypeAlias * alias = new GramTypeAlias;

   alias->alias_name = io.readIdent ();
   io.checkSeparator ('=');
   alias->type_name = io.readIdent ();

   alias_list.add (alias);

}

/****************************** SUPPLEMENTS *******************************/

void GramEnv::open_options (EnvInput & io)
{
   brackets = false;
   start_options (io);
}

void GramEnv::start_options (EnvInput & io)
{
   if (io.isSeparator ('<'))
   {
      io.nextToken ();
      brackets = true;
   }
}

void GramEnv::stop_options (EnvInput & io)
{
   if (brackets && io.isSeparator ('>'))
   {
      io.nextToken ();
      brackets = false;
   }
}

void GramEnv::close_options (EnvInput & io)
{
   if (brackets)
   {
      io.checkSeparator ('>');
      brackets = false;
   }
}

void GramEnv::read_supplements (EnvInput & io)
{
   // read declarations, literals and extensions

   bool done = false;
   while (! done)
   {
      start_options (io); // optional <

      if (io.isIdent ("enum"))
      {
         read_enum (io);
      }
      else if (io.isIdent ("struct") || io.isIdent ("class"))
      {
         read_class (io);
      }
      else if (io.isIdent ("literals"))
      {
         read_literals (io);
      }
      else if (io.isIdent ("extension"))
      {
         read_extension (io);
      }
      else if (io.isIdent ("group"))
      {
         read_group (io);
      }
      else if (io.isIdent ("artificial"))
      {
         read_artificial_item (io);
      }
      else if (io.isIdent ("type"))
      {
         read_type_alias (io);
      }
      else if (io.isIdent ("execute_on_begin"))
      {
         read_method (io, conf->execute_on_begin);
      }
      else if (io.isIdent ("execute_on_begin_no_param"))
      {
         read_method (io, conf->execute_on_begin_no_param);
      }
      else if (io.isIdent ("execute_on_end"))
      {
         read_method (io, conf->execute_on_end);
      }
      else if (io.isIdent ("execute_on_choose"))
      {
         read_method (io, conf->execute_on_choose);
      }
      else if (io.isIdent ("execute_on_new"))
      {
         read_method (io, conf->execute_on_new);
      }
      else if (io.isIdent ("predicate_on_choose"))
      {
         read_method (io, conf->predicate_on_choose);
      }
      else
      {
         done = true;
      }

      stop_options (io); // optional >
   }

   if (brackets)
      io.checkSeparator ('>');
}

/**************************** COMPLETE CLASSES ****************************/

void GramEnv::redefine_classes ()
// set default basic type
{
   Class * c = getFirstClass ();
   while (c != NULL)
   {
      // set parent type (if not already defined)
      // must be done after scanning all declarations
      if (c->from == NULL && c->name != conf->basic_type)
      {
         // c->from = basic_type;
         // c->parent = conf->basic_type;
         basic_type->insertSubClass (c);
      }

      c = c->getNextClass ();
   }
}

void GramEnv::complete_classes ()
{
   Class * c = getFirstClass ();
   while (c != NULL)
   {
      if (c->custom_private && conf->private_header != "")
         c->group = gram_private_group;
      else
         c->group = gram_public_group;

      c = c->getNextClass ();
   }
}

void GramEnv::add_tags ()
{
   Class * cls = getFirstClass ();
   while (cls != NULL)
   {
      string var_name = cls->findTagName();
      if (var_name != "") // important when USE_PAS
      {
         if (cls->cls_tag_value == "" && cls->firstTag == NULL)
         {
            // warning ("Class without tag " + cls->name);
            string name = conf->tag_prefix + removePrefix (cls->name, conf->tag_remove) + conf->tag_suffix;
            name = firstLowerCase (name);
            define_tag (cls, var_name, name);
            info ("Added tag " + name);
         }
      }
      cls = cls->getNextClass ();
   }
}

/**************************** DATA STRUCTURES *****************************/

void GramEnv::create_data_structures ()
{
   // create empty project
   Project * project = new Project;

   enable_lexer = (conf->lexer_name != "") &&
                  (conf->lexer_class != "");

   if (conf->hpp_suffix == "")
      conf->hpp_suffix = ".hpp";

   if (conf->cpp_suffix == "")
      conf->cpp_suffix = ".cpp";

   // common header
   string hdr = conf->common_header + conf->hpp_suffix;

   if (conf->public_header != "")
      hdr = conf->public_header + conf->hpp_suffix;

   if (conf->private_header != "")
      hdr = conf->private_header + conf->hpp_suffix;

   // commnon module
   common_module = new Module;
   common_module->name = conf->common_header;

   common_module->automatic_namespace = conf->automatic_namespace;
   common_module->module_namespace = conf->product_namespace;

   common_module->conv_func_prefix = conf->conv_func_prefix;
   common_module->conv_func_remove = conf->conv_func_remove;

   // common_module->tag_prefix = conf->tag_prefix;
   // common_module->tag_remove = conf->tag_remove;
   // common_module->tag_suffix = conf->tag_suffix;

   common_module->includeSysFile (intf, "cassert");
   common_module->includeSysFile (intf, "string");

   if (conf->automatic_namespace)
      common_module->includeFile (intf, "std.h");

   common_module->Using (intf, "std::string");

   common_module->includeFile (impl, common_module->name + conf->hpp_suffix);

   if (conf->tree_code)
   {
      // produce_atributes methods need product class
      common_module->includeFile (impl, conf->product_name + conf->hpp_suffix);
      // use onf->product_name, variable product_module not initialized yet
   }

   common_module->includeFile (impl, hdr);

   project->add (common_module);

   // product module
   product_module = new Module;
   product_module->name = conf->product_name;

   product_module->automatic_namespace = conf->automatic_namespace;
   product_module->module_namespace = conf->product_namespace;

   product_module->includeFile (intf, conf->common_name + conf->hpp_suffix);

   product_module->includeFile (impl, product_module->name + conf->hpp_suffix);
   product_module->includeFile (impl, hdr);

   project->add (product_module);

   // parser module
   parser_module = new Module;
   parser_module->name = conf->parser_name;

   parser_module->automatic_namespace = conf->automatic_namespace;
   parser_module->module_namespace = conf->product_namespace;

   parser_module->includeFile (intf, conf->common_name + conf->hpp_suffix);

   if (! enable_lexer)
      if (conf->symbol_header != "" && ! enable_lexer)
         parser_module->includeFile (intf, conf->symbol_header + conf->hpp_suffix);

   if (enable_lexer)
      parser_module->includeFile (intf, conf->lexer_name + conf->hpp_suffix);

   parser_module->includeFile (impl, parser_module->name + conf->hpp_suffix);
   parser_module->includeFile (impl, hdr);

   project->add (parser_module);

   // lexer_module
   if (! enable_lexer)
   {
      lexer_module = parser_module;
   }
   else
   {
      lexer_module = new Module;
      lexer_module->name = conf->lexer_name;

      lexer_module->automatic_namespace = conf->automatic_namespace;
      lexer_module->module_namespace = conf->product_namespace;

      lexer_module->includeFile (intf, conf->common_name + conf->hpp_suffix);

      if (conf->symbol_header != "")
         lexer_module->includeFile (intf, conf->symbol_header + conf->hpp_suffix);

      lexer_module->includeFile (impl, lexer_module->name + conf->hpp_suffix);

      project->add (lexer_module);
   }

   // parser class
   parser_class = new Class;
   parser_class->name = conf->parser_class;

   if (conf->parser_super_class != "")
      set_parent_class (parser_class, conf->parser_super_class);
   else if (enable_lexer)
      set_parent_class (parser_class, conf->lexer_class);

   parser_class->getInit ();

   parser_module->add (parser_class);

   // lexer class
   if (conf->lexer_name == "")
   {
       lexer_class = parser_class;
   }
   else
   {
      lexer_class = new Class;
      lexer_class->name = conf->lexer_class;
      set_parent_class (lexer_class, conf->lexer_super_class);
      lexer_class->group = norm_group;
      lexer_class->getInit ();

      lexer_module->add (lexer_class);
   }

   // product class
   product_class = new Class;
   product_class->name = conf->product_class;
   set_parent_class (product_class, conf->product_super_class);
   product_module->add (product_class);

   // add forward class declarations into another module
   // INTO
      string name = product_class->name;
      SimpleDecl * p = new SimpleDecl;
      p->kind = intf;
      p->group = class_forward_group;
      p->putLn ("class " + name + ";");
      common_module->add (p);
   // END

   // public and private headers
   assert (gram_public_group <= gram_private_group);
   // important when public_header == ""

   // basic type
   basic_type  = create_class (conf->basic_type, "");

   /*
   if (conf->browser_name != "")
   {
      // browser module
      browser_module = new Module;
      browser_module->name = conf->browser_name;

      browser_module->automatic_namespace = conf->automatic_namespace;
      browser_module->module_namespace = conf->product_namespace;

      browser_module->includeFile (intf, conf->common_name + conf->hpp_suffix);

      browser_module->includeFile (impl, browser_module->name + conf->hpp_suffix);
      browser_module->includeFile (impl, hdr);

      project->add (browser_module);

      // browser class
      browser_class = new Class;
      browser_class->name = conf->browser_class;
      browser_module->add (browser_class);
   }
   */

   if (conf->visitor_name != "")
   {
      // visitor module
      visitor_module = new Module;
      visitor_module->name = conf->visitor_name;

      visitor_module->automatic_namespace = conf->automatic_namespace;
      visitor_module->module_namespace = conf->product_namespace;

      visitor_module->includeFile (intf, conf->common_name + conf->hpp_suffix);

      visitor_module->includeFile (impl, visitor_module->name + conf->hpp_suffix);
      visitor_module->includeFile (impl, hdr);

      project->add (visitor_module);

      // visitor class
      visitor_class = new Class;
      visitor_class->name = conf->visitor_class;
      visitor_module->add (visitor_class);
   }
}
/********************************* OUTPUT *********************************/

void separate_header (Module * source_module,
                      string header_name,
                      int source_group,
                      string orig_header,
                      GramEnv * env)
{
   Module * module = new Module; // new module
   // module->no_class_modif = true;

   GramConfig * conf = env->conf;

   module->automatic_namespace = conf->automatic_namespace;
   module->module_namespace = conf->product_namespace;

   // include original module header
   if (orig_header != "")
      module->includeFile (intf, orig_header + conf->hpp_suffix);

   // select declarations
   ProgItem * item = source_module->getFirstElem ();

   while (item != NULL)
   {
      ProgItem * next_item = item->getNextElem ();

      if (item->group == source_group)
      {
         // move this declaration to new header

         // unlink this declaration
         item->removeElem ();

         // add into new module
         module->add (item);
      }

      // go to next declaration
      item = next_item;
   }

   module->source_file_name = env->inp_name;
   module->header_name = addSubdir (env->out_dir, header_name + conf->hpp_suffix);

   // %%
   module->prog (); // no recursiveProg ();
   module->completeProg ();
   module->sortItems (); // sort again

   module->writeInterface ();
   // no implementation
}

/* ---------------------------------------------------------------------- */

void write_source (GramEnv * env)
{
   GramConfig * conf = env->conf;

   Module * common_module = env->common_module;
   Module * lexer_module = env->lexer_module;
   Module * parser_module = env->parser_module;
   Module * product_module = env->product_module;
   // Module * browser_module = env->browser_module;
   Module * visitor_module = env->visitor_module;

   common_module->source_file_name = env->inp_name;
   common_module->header_name = addSubdir (env->out_dir, conf->common_name + conf->hpp_suffix);
   common_module->code_name = addSubdir (env->out_dir, conf->common_name + conf->cpp_suffix);

   lexer_module->source_file_name = env->inp_name;
   lexer_module->header_name = addSubdir (env->out_dir, conf->lexer_name + conf->hpp_suffix);
   lexer_module->code_name = addSubdir (env->out_dir, conf->lexer_name + conf->cpp_suffix);

   parser_module->source_file_name = env->inp_name;
   parser_module->header_name = addSubdir (env->out_dir, conf->parser_name + conf->hpp_suffix);
   parser_module->code_name = addSubdir (env->out_dir, conf->parser_name + conf->cpp_suffix);

   product_module->source_file_name = env->inp_name;
   product_module->header_name = addSubdir (env->out_dir, conf->product_name + conf->hpp_suffix);
   product_module->code_name = addSubdir (env->out_dir, conf->product_name + conf->cpp_suffix);

   /*
   if (conf->browser_name != "")
   {
      browser_module->source_file_name = env->inp_name;
      browser_module->header_name = addSubdir (env->out_dir, conf->browser_name + conf->hpp_suffix);
      browser_module->code_name = addSubdir (env->out_dir, conf->browser_name + conf->cpp_suffix);
   }
   */

   if (conf->visitor_name != "")
   {
      visitor_module->source_file_name = env->inp_name;
      visitor_module->header_name = addSubdir (env->out_dir, conf->visitor_name + conf->hpp_suffix);
      visitor_module->code_name = addSubdir (env->out_dir, conf->visitor_name + conf->cpp_suffix);
   }

   // common header and code

   common_module->compile ();
   common_module->writeImplementation ();

   // at first write complete module implemenatation with all functions
   // and then split headers

   string hdr = common_module->name;

   if (conf->public_header != "")
   {
      separate_header (common_module, conf->public_header, gram_public_group, hdr, env);
      hdr = conf->public_header;
   }

   if (conf->private_header != "")
   {
      separate_header (common_module, conf->private_header, gram_private_group, hdr, env);
      hdr = conf->private_header;
   }

   common_module->writeInterface ();

   // lexer header and code

   if (env->enable_lexer)
   {
      if (conf->symbol_header != "")
         separate_header (lexer_module, conf->symbol_header, enum_group, "", env);

      lexer_module->compile ();
      lexer_module->writeInterface ();
      lexer_module->writeImplementation ();
   }

   // parser header and code

   if (conf->symbol_header != "" && ! env->enable_lexer)
      separate_header (parser_module, conf->symbol_header, enum_group, "", env);

   parser_module->compile ();
   parser_module->writeInterface ();
   parser_module->writeImplementation ();

   // product header and code

   product_module->compile ();
   product_module->writeInterface ();
   product_module->writeImplementation ();

   // browser header and code

   /*
   if (conf->browser_name != "")
   {
      browser_module->compile ();
      browser_module->writeInterface ();
      browser_module->writeImplementation ();
   }
   */

   // visitor header and code

   if (conf->visitor_name != "")
   {
      visitor_module->compile ();
      visitor_module->writeInterface ();
      visitor_module->writeImplementation ();
   }
}

/********************************** MAIN **********************************/

void GramEnv::process_grammar ()
{
   source_file_name = addSubdir (inp_dir, inp_name);

   // create configuration object
   conf = new GramConfig;

   // create parser
   GramParser * parser = new GramParser;

   string file_name = addSubdir (inp_dir, inp_name);
   parser->open (file_name);
   parser->opt.hashDirectives = true;
   // parser->opt.showTokens = true;
   parser->nextToken (); // read first token

   // read options

   open_options (*parser); // optional <

   if (parser->isIdent ("options"))
      read_options (*parser);

   // create project, modules, lexer, parser and product classes
   create_data_structures ();

   // read declarations, literals and extensions
   read_supplements (*parser);

   close_options (*parser); // optional >

   // read parser section (optional: the start rule may be marked <start> instead)
   if (parser->isIdent ("parser"))
   {
      parser->nextToken ();
      parser->checkSeparator (';');
   }
   // parser->translate (); // first symbol

   // read grammar rules
   while (! parser->isEof ())
   {
      GrmRule * rule = parser->rule ();
      insertLastRule (rule);
   }

   // close parser
   parser->checkEnd ();
   parser->close ();

   assert (predicate_count == 0);

   // first pass - type names and custom rule options
   {
      GramScan s;
      s.env = this;
      s.conf = conf;
      s.scan_grammar ();
   }

   redefine_classes (); // set default basic type
   common_module->reorder_classes ();  // move parent classes before children
   complete_classes ();

   // second pass - declarations
   {
      GramDecl d;
      d.env = this;
      d.conf = conf;
      d.process_grammar ();
   }

   // parser
   {
      GramParsing * c = new GramParsing;
      c->env = this;
      c->conf = conf;
      c->code_output ();
   }

   // product - code which writes original source
   {
      GramProduct * c = new GramProduct;
      c->env = this;
      c->conf = conf;
      c->code_output ();
   }

   add_tags ();
   common_module->reorder_tags ();

   // add_class_extension (this, basic_type, "common_class");

   // tree code
   if (conf->tree_code)
      gram_error ("tree_code is not supported (cparser)");

   assert (predicate_count == 0);

   // browser
   if (conf->browser_code)
   {
      GramBrowser * v = new GramBrowser;
      v->env = this;
      v->conf = conf;
      v->code_output ();
   }

   // visitor
   if (conf->visitor_name != "")
      gram_error ("visitor_name is not supported (cparser)");

   // description_output
   if (conf->description_output != "")
   {
      GramDescription * v = new GramDescription;
      v->env = this;
      v->conf = conf;
      v->code_output ();
   }

   #if 0 // !?
   // html output
   if (conf->html_output != "")
   {
      GramHtml * h = new GramHtml;
      h->env = this;
      h->conf = conf;

      h->html_output ();
   }

   // Lout output
   if (conf->lout_output != "")
   {
      GramLout * p = new GramLout;
      p->env = this;
      p->conf = conf;

      p->lout_output ();
   }
   #endif

   if (! no_output)
      write_source (this);
}

/* ---------------------------------------------------------------------- */

#if 1

/* Class */

void Class::insertPrevClass (Class * item)
{
   assert (this != NULL);
   assert (env != NULL);
   env->linkClass (item, prevClass, this);
}

void Class::insertNextClass (Class * item)
{
   assert (this != NULL);
   assert (env != NULL);
   env->linkClass (item, this, nextClass);
}

void Class::removeClass ()
{
   assert (this != NULL);
   assert (env != NULL);

   if (prevClass == NULL)
      env->firstClass = nextClass;
   else
      prevClass->nextClass = nextClass;

   if (nextClass == NULL)
      env->lastClass = prevClass;
   else
      nextClass->prevClass = prevClass;

   prevClass = NULL;
   nextClass = NULL;
   env = NULL;
}
#endif

/* GrmRule */

string GrmRule::type_name ()
{
   if (mode == primitive_mode)
   {
      assert (rule_class == NULL);
      if (primitive_identifier)
         return env->ident_type;
      else
         return env->string_type;
   }
   else
   {
      assert (rule_class != NULL);
      return rule_class->name; // without pointer
   }
}

string GrmRule::type_decl ()
{
   if (mode == primitive_mode)
   {
      assert (rule_class == NULL);
      if (primitive_identifier)
         return env->ident_type;
      else
         return env->string_type;
   }
   else
   {
      assert (rule_class != NULL);
      return rule_class->name + ptr_mark; // with pointer
   }
}

void GrmRule::insertPrev (GrmRule * item)
{
   assert (this != NULL);
   assert (env != NULL);
   env->linkRule (item, prev, this);
}

void GrmRule::insertNext (GrmRule * item)
{
   assert (this != NULL);
   assert (env != NULL);
   env->linkRule (item, this, next);
}

void GrmRule::remove ()
{
   assert (this != NULL);
   assert (env != NULL);

   if (prev == NULL)
      env->firstRule = next;
   else
      prev->next = next;

   if (next == NULL)
      env->lastRule = prev;
   else
      next->prev = prev;

   prev = NULL;
   next = NULL;
   env = NULL;
}

/* GramDelimiter */

void GramDelimiter::insertPrevDelimiter (GramDelimiter * item)
{
   assert (this != NULL);
   assert (env != NULL);
   env->linkDelimiter (item, prevDelimiter, this);
}

void GramDelimiter::insertNextDelimiter (GramDelimiter * item)
{
   assert (this != NULL);
   assert (env != NULL);
   env->linkDelimiter (item, this, nextDelimiter);
}

void GramDelimiter::removeDelimiter ()
{
   assert (this != NULL);
   assert (env != NULL);

   if (prevDelimiter == NULL)
      env->firstDelimiter = nextDelimiter;
   else
      prevDelimiter->nextDelimiter = nextDelimiter;

   if (nextDelimiter == NULL)
      env->lastDelimiter = prevDelimiter;
   else
      nextDelimiter->prevDelimiter = prevDelimiter;

   prevDelimiter = NULL;
   nextDelimiter = NULL;
   env = NULL;
}

GramDelimiter::~GramDelimiter ()
{
   if (env != NULL)
      removeDelimiter ();
}

GramDelimiter::GramDelimiter () :
   prevDelimiter (NULL),
   nextDelimiter (NULL),
   env (NULL),
   text (),
   identifier ()
{ }

/* GramKeyword */

void GramKeyword::insertPrevKeyword (GramKeyword * item)
{
   assert (this != NULL);
   assert (env != NULL);
   env->linkKeyword (item, prevKeyword, this);
}

void GramKeyword::insertNextKeyword (GramKeyword * item)
{
   assert (this != NULL);
   assert (env != NULL);
   env->linkKeyword (item, this, nextKeyword);
}

void GramKeyword::removeKeyword ()
{
   assert (this != NULL);
   assert (env != NULL);

   if (prevKeyword == NULL)
      env->firstKeyword = nextKeyword;
   else
      prevKeyword->nextKeyword = nextKeyword;

   if (nextKeyword == NULL)
      env->lastKeyword = prevKeyword;
   else
      nextKeyword->prevKeyword = prevKeyword;

   prevKeyword = NULL;
   nextKeyword = NULL;
   env = NULL;
}

GramKeyword::~GramKeyword ()
{
   if (env != NULL)
      removeKeyword ();
}

GramKeyword::GramKeyword () :
   prevKeyword (NULL),
   nextKeyword (NULL),
   env (NULL),
   text ()
{ }

/* GramSymbol */

void GramSymbol::insertPrevSymbol (GramSymbol * item)
{
   assert (this != NULL);
   assert (env != NULL);
   env->linkSymbol (item, prevSymbol, this);
}

void GramSymbol::insertNextSymbol (GramSymbol * item)
{
   assert (this != NULL);
   assert (env != NULL);
   env->linkSymbol (item, this, nextSymbol);
}

void GramSymbol::removeSymbol ()
{
   assert (this != NULL);
   assert (env != NULL);

   if (prevSymbol == NULL)
      env->firstSymbol = nextSymbol;
   else
      prevSymbol->nextSymbol = nextSymbol;

   if (nextSymbol == NULL)
      env->lastSymbol = prevSymbol;
   else
      nextSymbol->prevSymbol = prevSymbol;

   prevSymbol = NULL;
   nextSymbol = NULL;
   env = NULL;
}

GramSymbol::~GramSymbol ()
{
   if (env != NULL)
      removeSymbol ();
}

GramSymbol::GramSymbol () :
   prevSymbol (NULL),
   nextSymbol (NULL),
   env (NULL),
   name (),
   prim (),
   text (),
   note (),
   index (0)
{ }

/* GramSet */

GramSet::GramSet () :
   epsilon (false),
   count (0),
   table (NULL)
{ }

/* GramConfig */

GramConfig::GramConfig ()
   #if 0
   :
   common_header (""),
   common_name (""),
   public_header (""),
   private_header (""),
   symbol_header (""),
   lexer_name (),
   parser_name (),
   product_name (""),
   browser_name (""),
   visitor_name (""),
   hpp_suffix (""),
   cpp_suffix (""),
   html_output (),
   lout_output (),
   product_namespace (""),
   automatic_namespace (false),
   lexer_class (""),
   lexer_super_class (""),
   parser_class (""),
   parser_super_class (""),
   product_class (""),
   product_super_class (""),
   visitor_class (""),
   tree_code (false),
   notes (false),
   only_start_notes (false),
   fixed_notes (false),
   locations (false),
   store_first_location (""),
   ignore_notes (false),
   ignore_locations (false),
   note_type ("string"),
   location_type ("int"),
   mark_type ("int"),
   note_init (""),
   location_init (""),
   anonymous_fields (false),
   ignore_send_options (false),
   ignore_output_options (false),
   ignore_execute_options (false),
   ignore_product_constructor (false),
   ignore_tag_marks (false),
   subst_type (""),
   without_try (false),
   with_free (false),
   with_stack (false),
   rule_prefix (""),
   type_prefix (""),
   field_prefix (""),
   list_prefix (""),
   internal_prefix (""),
   send_func_prefix ("send_"),
   send_internal_prefix ("internal_send_"),
   open_func_prefix ("open_"),
   close_func_prefix ("close_"),
   conv_func_prefix ("conv_"),
   conv_func_remove (""),
   util_func_prefix (""),
   tag_prefix (""),
   tag_remove (""),
   tag_suffux ("Kind"),
   param_prefix (""),
   counter_prefix ("counter_"),
   subitem_prefix ("subitem_"),
   variable_prefix (""),
   anonymous_list ("item"),
   symbol_type ("Symbol"),
   conv_type ("int"),
   no_symbol ("NONE"),
   primitive_prefix (""),
   delimiter_prefix (""),
   anonymous_delimiter_prefix ("LITERAL_"),
   keyword_prefix ("KEYWORD_"),
   basic_type ("TBasic")
   #endif
{
   setup ();
}

/* GramEnv */

void GramEnv::linkClass (Class * item, Class * bef, Class * aft)
{
   assert (this != NULL);
   assert (item != NULL);

   assert (item->prevClass == NULL);
   assert (item->nextClass == NULL);
   assert (item->env == NULL);


   item->prevClass = bef;
   item->nextClass = aft;
   item->env = this;

   if (bef == NULL)
      this->firstClass = item;
   else
      bef->nextClass = item;

   if (aft == NULL)
      this->lastClass = item;
   else
      aft->prevClass = item;
}

void GramEnv::insertFirstClass (Class * item)
{
   assert (this != NULL);
   linkClass (item, NULL, firstClass);
}

void GramEnv::insertLastClass (Class * item)
{
   assert (this != NULL);
   linkClass (item, lastClass, NULL);
}

void GramEnv::removeAllClasses ()
{
   Class * p = firstClass;
   while (p != NULL)
   {
      Class * t = p;
      p = p->nextClass;
      t->removeClass ();
      delete t;
   }
   firstClass = NULL;
   lastClass = NULL;
}

void GramEnv::linkRule (GrmRule * item, GrmRule * bef, GrmRule * aft)
{
   assert (this != NULL);
   assert (item != NULL);

   assert (item->prev == NULL);
   assert (item->next == NULL);
   assert (item->env == NULL);


   item->prev = bef;
   item->next = aft;
   item->env = this;

   if (bef == NULL)
      this->firstRule = item;
   else
      bef->next = item;

   if (aft == NULL)
      this->lastRule = item;
   else
      aft->prev = item;
}

void GramEnv::insertFirstRule (GrmRule * item)
{
   assert (this != NULL);
   linkRule (item, NULL, firstRule);
}

void GramEnv::insertLastRule (GrmRule * item)
{
   assert (this != NULL);
   linkRule (item, lastRule, NULL);
}

void GramEnv::removeAllRules ()
{
   GrmRule * p = firstRule;
   while (p != NULL)
   {
      GrmRule * t = p;
      p = p->next;
      t->remove ();
      delete t;
   }
   firstRule = NULL;
   lastRule = NULL;
}

void GramEnv::linkDelimiter (GramDelimiter * item, GramDelimiter * bef, GramDelimiter * aft)
{
   assert (this != NULL);
   assert (item != NULL);

   assert (item->prevDelimiter == NULL);
   assert (item->nextDelimiter == NULL);
   assert (item->env == NULL);


   item->prevDelimiter = bef;
   item->nextDelimiter = aft;
   item->env = this;

   if (bef == NULL)
      this->firstDelimiter = item;
   else
      bef->nextDelimiter = item;

   if (aft == NULL)
      this->lastDelimiter = item;
   else
      aft->prevDelimiter = item;
}

void GramEnv::insertFirstDelimiter (GramDelimiter * item)
{
   assert (this != NULL);
   linkDelimiter (item, NULL, firstDelimiter);
}

void GramEnv::insertLastDelimiter (GramDelimiter * item)
{
   assert (this != NULL);
   linkDelimiter (item, lastDelimiter, NULL);
}

void GramEnv::removeAllDelimiters ()
{
   GramDelimiter * p = firstDelimiter;
   while (p != NULL)
   {
      GramDelimiter * t = p;
      p = p->nextDelimiter;
      t->removeDelimiter ();
      delete t;
   }
   firstDelimiter = NULL;
   lastDelimiter = NULL;
}

void GramEnv::linkKeyword (GramKeyword * item, GramKeyword * bef, GramKeyword * aft)
{
   assert (this != NULL);
   assert (item != NULL);

   assert (item->prevKeyword == NULL);
   assert (item->nextKeyword == NULL);
   assert (item->env == NULL);


   item->prevKeyword = bef;
   item->nextKeyword = aft;
   item->env = this;

   if (bef == NULL)
      this->firstKeyword = item;
   else
      bef->nextKeyword = item;

   if (aft == NULL)
      this->lastKeyword = item;
   else
      aft->prevKeyword = item;
}

void GramEnv::insertFirstKeyword (GramKeyword * item)
{
   assert (this != NULL);
   linkKeyword (item, NULL, firstKeyword);
}

void GramEnv::insertLastKeyword (GramKeyword * item)
{
   assert (this != NULL);
   linkKeyword (item, lastKeyword, NULL);
}

void GramEnv::removeAllKeywords ()
{
   GramKeyword * p = firstKeyword;
   while (p != NULL)
   {
      GramKeyword * t = p;
      p = p->nextKeyword;
      t->removeKeyword ();
      delete t;
   }
   firstKeyword = NULL;
   lastKeyword = NULL;
}

void GramEnv::linkSymbol (GramSymbol * item, GramSymbol * bef, GramSymbol * aft)
{
   assert (this != NULL);
   assert (item != NULL);

   assert (item->prevSymbol == NULL);
   assert (item->nextSymbol == NULL);
   assert (item->env == NULL);


   item->prevSymbol = bef;
   item->nextSymbol = aft;
   item->env = this;

   if (bef == NULL)
      this->firstSymbol = item;
   else
      bef->nextSymbol = item;

   if (aft == NULL)
      this->lastSymbol = item;
   else
      aft->prevSymbol = item;
}

void GramEnv::insertFirstSymbol (GramSymbol * item)
{
   assert (this != NULL);
   linkSymbol (item, NULL, firstSymbol);
}

void GramEnv::insertLastSymbol (GramSymbol * item)
{
   assert (this != NULL);
   linkSymbol (item, lastSymbol, NULL);
}

void GramEnv::removeAllSymbols ()
{
   GramSymbol * p = firstSymbol;
   while (p != NULL)
   {
      GramSymbol * t = p;
      p = p->nextSymbol;
      t->removeSymbol ();
      delete t;
   }
   firstSymbol = NULL;
   lastSymbol = NULL;
}

GramEnv::~GramEnv ()
{
   removeAllClasses ();
   removeAllRules ();
   removeAllDelimiters ();
   removeAllKeywords ();
   removeAllSymbols ();
}

GramEnv::GramEnv () :
   firstClass (NULL),
   lastClass (NULL),
   class_dict (),

   firstRule (NULL),
   lastRule (NULL),
   rule_dict (),
   nonterm_num_dict (),
   nonterm_count (0),

   firstDelimiter (NULL),
   lastDelimiter (NULL),
   delimiter_dict (),
   delimiter_count (0),

   firstKeyword (NULL),
   lastKeyword (NULL),
   keyword_dict (),
   note_decl_cnt (0),

   basic_type (NULL),
   parser_method_dict (),

   firstSymbol (NULL),
   lastSymbol (NULL),

   #if 0
   bool_type ("bool"),
   int_type ("int"),
   string_type ("string"),
   ident_type ("string"),
   #endif
   symbol_name_dict (),
   symbol_prim_dict (),
   symbol_text_dict (),
   symbol_num_dict (),
   symbol_count (0),
   conf (NULL),
   source_grammar (NULL),
   common_module (NULL),
   lexer_module (NULL),
   parser_module (NULL),
   product_module (NULL),
   visitor_module (NULL),
   lexer_class (NULL),
   parser_class (NULL),
   product_class (NULL),
   visitor_class (NULL),
   symbol_enum (NULL),
   enable_lexer (false),
   inp_name (),
   inp_dir (),
   out_dir (),
   no_output (false),
   predicate_count (0),
   brackets (false)
{
   setup ();
}

/* ---------------------------------------------------------------------- */

CLOSE_NAMESPACE
