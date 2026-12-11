
/* properties.cc */

#include "properties.h"
#include "str.h"

OPEN_NAMESPACE

/* GramProperties */

GramBrowser::GramBrowser () :
   env (NULL),
   conf (NULL)
{ }

string GramBrowser::conv_func_name (string type)
{
    return env->common_module->conv_func_name (type);
}

/* ---------------------------------------------------------------------- */

void GramBrowser::code_enum_type (EnumType * type)
{
   string conv_func = conv_func_name (type->name);
   string type_name = type->name;
   string value = conf->param_prefix + "value";
   StatList * point = NULL;

   // string conv_func (type_name value)
   Function * f = new Function;
   f->type = "string";
   f->name = conv_func;
   f->group = gram_conv_group;
   f->addParam (type_name, value);
      f->putLn ("switch (" + value + ")");
      f->putLn ("{");
         f->indent ();
         f->location (point);
         f->putLn ("default :");
         // f->putLn ("{");
            f->indent ();
            // f->putLn ("assert (false);");
            f->putLn ("return " + quoteStr ("?") + ";");
            f->unindent ();
         // f->putLn ("}");
         f->unindent ();
      f->putLn ("}");
   env->common_module->add (f);

   ProgItem * item = type->getFirstElem ();
   while (item != NULL)
   {
      string item_name = item->name;
      string item_text = quoteStr (item->name);
      ProgItem * io = point;

      io->putLn ("case " + item_name + " :");
      io->indent ();
         io->putLn ("return " + item_text + ";");
      io->unindent ();

      item = item->getNextElem ();
   }
}

void GramBrowser::code_enum_types ()
{
   // enumeration types
   ProgItem * item = env->common_module->getFirstElem ();
   while (item != NULL)
   {
      EnumType * type = item->toEnumType ();

      if (type != NULL)
         code_enum_type (type);

      item = item->getNextElem ();
   }
}

/* ---------------------------------------------------------------------- */

void GramBrowser::code_properties (Class * cls)
{
   string func_name = conf->util_func_prefix + "properties";
   string item = conf->param_prefix + "prop";
   string type = conf->interface_prefix + "PropertyIfc *";

   // virtual void func_name (type item);
   Function * f = new Function;
   f->a_virtual = true;
   f->name = func_name;
   f->addParam (type, item);
   f->group = misc_group + 1;
   insertMethod (cls, PublicAccess, f);

   if (cls->getParentClass () != NULL)
   {
      string from_name = cls->getParentClass ()->name;
      f->putLn (from_name + "::" + func_name + " (" + item + ");");
   }

   ProgItem * p = cls->getFirstElem ();
   while (p != NULL)
   {
      Attr * attr = p->toAttr ();
      if (attr != NULL)
      {
          string attr_type = trim (attr->type);
          string param = "this->" + attr->name;

          EnumType * enum_type = env->common_module->searchEnum (attr_type);
          if (enum_type != NULL)
          {
             string conv_name = conv_func_name (enum_type->name);
             param = conv_name + " (" + param + ")";
             attr_type = "string";
          }

          string browse_type = "";
          if (hasSuffix (attr_type, "*"))
          {
             string cls_type = trim (removeSuffix (attr_type, "*"));
             Class * cls = env->common_module->searchClass (cls_type);
             if (cls != NULL)
                browse_type = "pointer";
          }
          else if (containsChar (attr_type, '<'))
          {
             // browse_type = "container";
          }
          else
          {
             browse_type = attr_type;
             browse_type = replaceChars (browse_type, ' ', '_');
             browse_type = firstLowerCase (browse_type);
          }

          if (browse_type == "")
          {
             string browse_subitem = item + "->" + conf->util_func_prefix + "add_unknown";
             string parameters = " (" + quoteStr (attr->name) + ");";
             f->putLn (browse_subitem + parameters);
          }
          else
          {
             string browse_subitem = item + "->" + conf->util_func_prefix + "add_" + browse_type;
             string parameters = " (" + quoteStr (attr->name) + ", " + param + ");";
             f->putLn (browse_subitem + parameters);
          }
      }
      p = p->getNextElem ();
   }
}

/* ---------------------------------------------------------------------- */

void GramBrowser::code_subitems (Class * cls)
{
   string func_name = conf->util_func_prefix + "subitems";
   string tree = conf->param_prefix + "tree";
   // string target = conf->param_prefix + "target";

   // virtual void func_name (type item);
   Function * f = new Function;
   f->a_virtual = true;
   f->name = func_name;
   f->addParam (conf->interface_prefix + "TreeIfc *", tree);
   // f->addParam ("TreeTarget *", target);
   f->group = misc_group + 1;
   insertMethod (cls, PublicAccess, f);

   if (cls->getParentClass ()  != NULL)
   {
      string from_name = cls->getParentClass () ->name;
      f->putLn (from_name + "::" + func_name + " (" + tree /* + ", " + target */ + ");");
   }

   string browse_subitem = "add";

   ProgItem * p = cls->getFirstElem ();
   while (p != NULL)
   {
      Attr * attr = p->toAttr ();
      if (attr != NULL && attr->browser_tree)
      {
          string attr_type = trim (attr->type);
          if (hasSuffix (attr_type, "*"))
          {
             attr_type = trimRight (removeSuffix (attr_type, "*"));
             Class * attr_cls = env->search_class (attr_type);
             if (attr_cls != nullptr /* && attr_cls->is_derived_from (env->basic_type) */)
             {

                 f->putLn ("if (" + attr->name + " != NULL)");
                 // f->putLn ("{");
                 f->indent ();
                 string name = quoteStr (attr->name);
                 f->putLn (tree + "->" + browse_subitem + " (" + /* target + ", " + */ name + ", "  + attr->name + ");");
                 f->unindent ();
                 // f->putLn ("}");
             }
          }
      }

      List * list = p->toList ();
      if (list != NULL)
      {
         string subitem = conf->param_prefix + "subitem";
         string subitem_type = list->element + " *";
         // string browse_subitem = conf->util_func_prefix + "browse";
         string first = "this->" + list->first_id;
         string next = list->next_id;

         f->putLn ("for (" + subitem_type + " " + subitem + " = " + first + "; " +
                     subitem + " != NULL; " +
                     subitem + " = " + subitem + "->" + next + ")");
         // f->putLn ("{");
         f->indent ();
         string name = quoteStr ("item");
         f->putLn (tree + "->" + browse_subitem + " (" + /* target + ", " + */ name + ", " + subitem + ");");
         f->unindent ();
         // f->putLn ("}");
      }

      p = p->getNextElem ();
   }
}

/* ---------------------------------------------------------------------- */

void GramBrowser::code_type_name (Class * cls)
{
   string func_name = conf->util_func_prefix + "type_name";

   Function * f = new Function;
   f->a_virtual = true;
   f->name = func_name;
   f->type = "string";
   f->group = misc_group + 1;
   insertMethod (cls, PublicAccess, f);

   f->putLn ("return " + quoteStr (cls->name) +  ";");
}

/* ---------------------------------------------------------------------- */

void GramBrowser::code_ifc_method (Class * cls, string func_name, string type_name)
{
   Function * f = new Function;
   f->a_virtual = true;
   f->a_inline = true;
   f->name = conf->util_func_prefix + func_name;
   f->addParam ("string", "name");
   if (type_name != "")
      f->addParam (type_name, "value");
   insertMethod (cls, PublicAccess, f);
}

void GramBrowser::code_ifc_types ()
{
   Class * cls = new Class;
   cls->name = conf->interface_prefix + "PropertyIfc";
   cls->group = gram_interface_group;
   env->common_module->add (cls);

   code_ifc_method (cls, "add_bool", "bool");

   code_ifc_method (cls, "add_schar", "signed char");
   code_ifc_method (cls, "add_short", "short");
   code_ifc_method (cls, "add_int", "int");
   code_ifc_method (cls, "add_long_long", "long long");

   code_ifc_method (cls, "add_unsigned_char", "unsigned char");
   code_ifc_method (cls, "add_unsigned_short", "unsigned short");
   code_ifc_method (cls, "add_unsigned_int", "unsigned int");
   code_ifc_method (cls, "add_unsigned_long_long", "unsigned long long");

   code_ifc_method (cls, "add_string", "string");
   code_ifc_method (cls, "add_memory", "Memory"); // !?
   code_ifc_method (cls, "add_pointer", conf->basic_type + " *");
   code_ifc_method (cls, "add_unknown", "");

   cls = new Class;
   cls->name = conf->interface_prefix + "TreeIfc";
   cls->group = gram_interface_group;
   env->common_module->add (cls);

   code_ifc_method (cls, "add", conf->basic_type + " *");
}
/* ---------------------------------------------------------------------- */

void GramBrowser::code_output ()
{
   code_enum_types ();
   code_ifc_types ();

   // process classes
   Class * cls = env->getFirstClass ();
   while (cls != NULL)
   {
      code_properties (cls);
      code_subitems (cls);
      code_type_name (cls);
      cls = cls->getNextClass ();
   }
}

/* ---------------------------------------------------------------------- */

CLOSE_NAMESPACE
