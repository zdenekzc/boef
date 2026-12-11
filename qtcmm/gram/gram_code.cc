
/* gream_code.cc */

#include "gram_code.h"

#include "inf.h"
#include "str.h"
#include "conv.h"

using namespace std;

OPEN_NAMESPACE

/****************************** READ SOURCE *******************************/

string ReadInit (EnvInput & io)
{
   string result = ""; // code without braces

   io.checkSeparator ('=');

   int level = 0;
   while (level != 0 || ( ! io.isSeparator (')') && ! io.isSeparator (',') && ! io.isSeparator (';') ))
   {
      if (io.isSeparator ('(')) level ++;
      if (io.isSeparator (')')) level --;
      result = result + " " + io.tokenTxt;
      io.nextToken ();
   }

   return result;
}

string ReadType (EnvInput & io)
{
   string result = "";

   if (io.isIdent ("const"))
      result = result + io.readIdent () + " ";

   string name = io.readIdent ();
   if (name == "long") name = "long long";
   else if (name == "schar") name = "signed char";
   else if (name == "uchar") name = "unsigned char";
   else if (name == "ushort") name = "unsigned short";
   else if (name == "uint") name = "unsigned int";
   else if (name == "ulong") name = "unsigned long long";
   result = result + name;

   while (io.isSeparator (':'))
   {
      io.nextToken ();
      io.checkSeparator (':');
      result = result + "::" + io.readIdent ();
   }

   if (io.isSeparator ('<'))
   {
      int level = 0;
      do
      {
         if (io.isSeparator ('<')) level ++;
         if (io.isSeparator ('>')) level --;
         result = result + " " + io.tokenTxt;
         io.nextToken ();
      }
      while (level > 0);
   }

   while (io.isSeparator ('*') || io.isSeparator ('&'))
   {
      result = result + " " + io.tokenTxt;
      io.nextToken ();
   }

   return result;
}


/* ---------------------------------------------------------------------- */

BasicItem * ReadDeclaration (EnvInput & io, BasicItem * above)
{
   BasicItem * result = NULL;

      bool a_extern = false;
      bool a_static = false;
      bool a_virtual = false;
      bool a_inline = false;

      while (io.isIdent ("extern") ||
             io.isIdent ("static") ||
             io.isIdent ("virtual") ||
             io.isIdent ("inline"))
      {
         if (io.isIdent ("extern"))
         {
            io.nextToken ();
            a_extern = true;
         }

         if (io.isIdent ("static"))
         {
            io.nextToken ();
            a_static = true;
         }

         if (io.isIdent ("virtual"))
         {
            io.nextToken ();
            a_virtual = true;
         }

         if (io.isIdent ("inline"))
         {
            io.nextToken ();
            a_inline = true;
         }
      }

      string type = "";

      if (io.isIdent ("const"))
      {
         io.nextToken ();
         type = "const ";
      }

      bool a_destructor = false;
      if (io.isSeparator ('~'))
      {
         io.nextToken ();
         a_destructor = true;
      }
      else
      {
         type = type + ReadType (io);
      }

      string name = io.readValue ();

      if (io.isSeparator ('('))
      {
         Function * decl = new Function;
         decl->type = type;
         decl->name = name;
         decl->a_extern = a_extern;
         decl->a_static = a_static;
         decl->a_virtual = a_virtual;
         decl->a_inline = a_inline;
         decl->a_destructor = a_destructor;

         io.checkSeparator ('(');
         while (! io.isSeparator (')'))
         {
            ParamDecl * param = new ParamDecl;
            param->type = ReadType (io);
            param->name = io.readIdent ();

            if (io.isSeparator ('='))
               param->init = ReadInit (io);

            decl->params->insertLastElem (param);

            if (! io.isSeparator (')'))
               io.checkSeparator (',');
         }
         io.checkSeparator (')');

         if (io.isIdent ("const"))
         {
            io.nextToken ();
            decl->follow = " const";
         }

         if (io.isSeparator ('='))
         {
            io.nextToken ();
            if (! io.isNumber () || io.tokenTxt != "0")
               io.error ("Zero expected");
            io.nextToken ();
         }
         decl->no_impl = true;
         io.checkSeparator (';');

         result = decl;
      }
      else
      {
         if (a_destructor)
            io.error ("a_destructor without parameters");

         if (a_virtual)
            io.error ("a_virtual function without parameters");

         if (a_inline)
            io.error ("a_inline function without parameters");

         Var * decl = new Var;
         decl->type = type;
         decl->name = name;
         decl->a_extern = a_extern;
         decl->a_static = a_static;

         if (io.isSeparator ('='))
             decl->init = ReadInit (io);

         io.checkSeparator (';');
         result = decl;
      }

   return result;
}

/***************************** READ ENUM TYPE  ******************************/

/******************************* READ CLASS  *******************************/

void Class::readMember (EnvInput & io, TAccess & acs, int grp)
{
   if (io.isIdent ("private"))
   {
      io.nextToken ();
      io.checkSeparator (':');
      acs = PrivateAccess;
   }
   else if (io.isIdent ("protected"))
   {
      io.nextToken ();
      io.checkSeparator (':');
      acs = ProtectedAccess;
   }
   else if (io.isIdent ("public"))
   {
      io.nextToken ();
      io.checkSeparator (':');
      acs = PublicAccess;
   }
   else
   {
      BasicItem * item = ReadDeclaration (io, this);
      if (item != NULL)
      {
         item->access = acs;
         item->group = grp;
         insertLastElem (item);
      }
   }
}

/********************************* PROJECT *********************************/

Module * Project::getFirstModule ()
{
   BasicItem * item = this->getFirstElem ();
   Module * result = NULL;
   if (item != NULL)
      result = item->toModule ();

   while (result == NULL && item != NULL)
   {
      item = item->getNextElem ();
      if (item != NULL)
         result = item->toModule ();
   }

   return result;
}

Module * Project::searchModule (string id)
{
   BasicItem * item = searchElement (id);

   if (item == NULL)
      return NULL;
   else
      return item->toModule ();
}

/* ---------------------------------------------------------------------- */

void Project::getTypeSpec (string type, TypeKind & kind, TType * & spec )
{
   kind = unknown_type;
   spec = NULL;

   type = trim (type);

   if (type_table.contains (type))
      kind = type_table.get (type);

   else if (type == "bool")
      kind = bool_type;

   else if (type == "int")
      kind = int_type;

   else if (type == "long")
      kind = int_type;

   else if (type == "unsigned int")
      kind = int_type;

   else if (type == "unsigned long")
      kind = int_type;

   else if (type == "float")
      kind = float_type;

   else if (type == "double")
      kind = float_type;

   else if (type == "string")
      kind = string_type;

   else if (hasSuffixChar (type, '*'))
   {
      kind = pointer_type;

      string id = removeAsterisk (type);
      Module * m = getFirstModule ();
      while (m != NULL && spec == NULL)
      {
         spec = m->searchClass (id);
         m = m->getNextModule ();
      }
   }

   else
   {
      EnumType * e = NULL;
      Module * m = getFirstModule ();
      while (m != NULL && e == NULL)
      {
         e = m->searchEnum (type);
         m = m->getNextModule ();
      }

      if (e != NULL)
      {
         if (e->isBitSetType ())
            kind = bitset_type;
         else
            kind = enum_type;
         spec = e;
      }
      else
      {
         Class * c = NULL;
         Module * m = getFirstModule ();
         while (m != NULL && c == NULL)
         {
              c = m->searchClass (type);
              m = m->getNextModule ();
         }

         if (c != NULL)
         {
            kind = class_type;
            spec = c;
         }
      }
   }
}

#if 0
TypeKind Project::GetTypeKind (string type)
{
   TypeKind kind;
   TType * spec;
   getTypeSpec (type, kind, spec);
   return kind;
}
#endif

string Project::initValue (string type, bool construct)
{
   string result = "?"; // !?

   TypeKind kind;
   TType * spec;
   getTypeSpec (type, kind, spec);

   switch (kind)
   {
      case bool_type:
         result = "false";
         break;

      case int_type:
         result = "0";
         break;

      case float_type:
         result = "0.0";
         break;

      case string_type:
         if (construct)
            result = ""; // in constructor
         else
            result = two_quotes; // in assigment
         break;

      case pointer_type:
         result = "NULL";
         break;

      case enum_type:
         {
            assert (spec != NULL);
            EnumType * e = spec->toEnumType ();
            assert (e != NULL);
            EnumItem * i = e->getFirstItem ();
            if (i == NULL)
            {
                warning ("Empty enumeration type: " + type);
                result = "0";
            }
            else
            {
               // if (i->qualified_name != "")
               //    result = i->qualified_name;
               // else
                  result = i->name;
            }
         }
         break;

      case bitset_type:
         result = type + " (0)";
         break;

      case class_type:
         if (construct)
            result = ""; // constructor without parameter
         break;

      default:
         result = "";
         if (construct && init_table.contains (type))
            result = init_table.get (type);
         else
         {
            if (! warning_table.contains (type))
            {
               warning_table.store (type, true);
               warning ("cannot find initialization value for " + type);
            }
         }
         break;
   }

   // info (type + " <- " + result);
   return result;
}

string Project::getInitValue (string type)
{
   return initValue (type, false);
}

string Project::getConstructorInitValue (string type)
{
   return initValue (type, true);
}

#if 0
string Project::GetProgramValue (string type, string value)
{
   string result = value;

   TypeKind kind;
   TType * spec;
   getTypeSpec (type, kind, spec);

   switch (kind)
   {
      case string_type:
         result = quoteStr (value);
         break;

      default:
         break;
   }

   return result;
}
#endif

void Project::storeTypeKind (string type, TypeKind kind)
{
   // debug ("storeTypeKind " + type + " -> " + IntToStr (kind));
   assert (! type_table.contains (type));
   type_table.store (type, kind);
}

void Project::storeInitValue (string type, string value)
{
   // debug ("storeInitValue " + type + " -> " + value);
   assert (! init_table.contains (type));
   init_table.store (type, value);
}

/********************************** MODULE *********************************/

Function * Module::getModuleInit ()
{
   if (init_func == NULL)
   {
      Function * f = new Function;
      f->name = name + "_init";
      f->group = init_module_group;
      add (f);
      init_func = f;
   }

   return init_func;
}

/* ---------------------------------------------------------------------- */

EnumType * Module::searchEnum (string id)
{
   BasicItem * item = searchElement (id);

   if (item == NULL)
      return NULL;
   else
      return item -> toEnumType ();
}

/* ---------------------------------------------------------------------- */

Class * Module::searchClass (string id)
{
   Class * result = NULL;
   if (id != "")
   {
      BasicItem * item = getFirstElem ();
      while (item != NULL && result == NULL)
      {
         Class * cls = item->toClass ();
         if (cls != NULL && (cls->name == id /* || cls->Alias == id */))
            result = cls;
         item = item->getNextElem ();
      }
   }
   return result;
}

Class * Module::findClass (string id)
{
   Class * result = searchClass (id);
   check (result != NULL, "Unknown class: " + id);
   return result;
}

Class * Module::seekClass (string id)
// search class by name or alias in current module or in other modules
{
   Class * cls = NULL;
   if (id != "")
   {
      cls = this->getFirstClass ();
      while (cls != NULL && cls->name != id /* && cls->Alias != id */)
         cls = cls->getNextClass ();

      if (cls == NULL)
      {
         Project * project = currentProjectOrNull (this);
         if (project != NULL)
         {
            Module * m = project->getFirstModule ();
            while (m != NULL && cls == NULL)
            {
                if (m != this)
                {
                   cls = m->getFirstClass ();
                   while (cls != NULL && cls->name != id /* && cls->Alias != id */)
                      cls = cls->getNextClass ();
                }
                m = m->getNextModule ();
            }
         }
      }
   }
   return cls;
}

Class * Module::lookupClass (string id)
{
   Class * cls = seekClass (id);
   check (cls != NULL, "Unknown class: " + id);
   return cls;
}

Class * Module::getFirstClass ()
{
   BasicItem * item = this->getFirstElem ();
   Class * result = NULL;
   if (item != NULL)
      result = item->toClass ();

   while (result == NULL && item != NULL)
   {
      item = item->getNextElem ();
      if (item != NULL)
         result = item->toClass ();
   }

   return result;
}

/* ---------------------------------------------------------------------- */

Module * Module::getNextModule ()
{
   BasicItem * item = this->getNextElem ();
   Module * result = NULL;
   if (item != NULL)
      result = item->toModule ();

   while (result == NULL && item != NULL)
   {
      item = item->getNextElem ();
      if (item != NULL)
         result = item->toModule ();
   }

   return result;
}

/* ---------------------------------------------------------------------- */

SimpleDecl * Module::addSimpleDecl (TDeclKind kind, string code, int group)
{
   SimpleDecl * item = new SimpleDecl;
   item->kind = kind;
   item->group = group;
   if (code == "")
      item->emptyLine ();
   else
      item->putLn (code);
   add (item);
   return item;
}

void Module::defineSymbol (TDeclKind kind, string id, int group)
{
   addSimpleDecl (kind, "#define " + id, group);
}

void Module::includeFile (TDeclKind kind, string file_name)
{
   addSimpleDecl (kind, "#include " + quoteStr (file_name), include_group);
}

void Module::includeSysFile (TDeclKind kind, string file_name)
{
   addSimpleDecl (kind, "#include <" + file_name + ">", include_group);
}

void Module::Using (TDeclKind kind, string object_name)
{
   addSimpleDecl (kind, "using " + object_name + ";", using_group);
}

void Module::UsingNamespace (TDeclKind kind, string namespace_name)
{
   addSimpleDecl (kind, "using namespace " + namespace_name + ";", using_group);
}

string Module::conv_func_name (string type)
{
    return conv_func_prefix + removePrefix (type, conv_func_remove);
}

/****************************** ADD CONSTANT ******************************/

void Module::add_constant (string name, EnumType * type, string value)
{
   Var * v = new Var;
   v->type = "const " + type->name;
   v->name = name;
   v->group = gram_tag_group;
   v->init = value;
   v->simpleInit = true;
   add (v);
   // cout << "CONST " << name << " = " << value << endl;
}

void Module::reorder_tag_value (string name, EnumType * type, BasicItem & container)
{
   // cout << "reorder_tag_value " << name << endl;
   BasicItem * item = container.searchElement (name);
   assert (item != NULL);

   item->removeElem ();
   type->insertLastElem (item);
}

void Module::reorder_tag_values (Class * base_cls, Class * cls, EnumType * type, BasicItem & container)
{
    // cout << "CLASS " << cls->name << endl;
    define_conversion (base_cls, cls);

    BasicItem * start = type->getLastElem ();

    if (cls->cls_tag_value != "")
       reorder_tag_value (cls->cls_tag_value, type, container);

    ClassTag * t = cls->firstTag;
    while (t != NULL)
    {
       reorder_tag_value (t->name, type, container);
       t = t->nextTag;
    }

    Class * p = cls->firstSubClass;
    while (p != NULL)
    {
        reorder_tag_values (base_cls, p, type, container);
        p = p->nextSubClass;
    }

    BasicItem * first = NULL;
    if (start != NULL)
       first = start->getNextElem ();
    if (first == NULL)
       first = type->getFirstElem ();

    BasicItem * last = type->getLastElem ();

    assert (first != NULL);
    assert (last != NULL);

    if (cls->cls_tag_value == "" && first == last && first != NULL)
       cls->cls_tag_value = first->name;

    cls->one_tag_value = (cls->cls_tag_value != "" && first == last);

    if (cls->cls_tag_value != "" && first != last)
    {
       add_constant (cls->name + "_min_tag", type, first->name);
       add_constant (cls->name + "_max_tag", type, last->name);
    }

    // tag initialization
    Function * f = cls->getInit (); // constructor
    string tag = cls->findTagName ();
    if (tag != "")
       f->putLn (tag + " = " + first->name + ";");
}

void Module::reorder_tag (Class * base_cls, EnumType * type)
{
   // cout << "REORDER " << type->name << endl;

   BasicItem container;
   while (type->getFirstElem () != NULL)
   {
      BasicItem * elem = type->getFirstElem ();
      elem->removeElem ();
      container.insertLastElem (elem);
   }

   reorder_tag_values (base_cls, base_cls, type, container);

   while (container.getFirstElem () != NULL)
   {
      BasicItem * elem = container.getFirstElem ();
      elem->removeElem ();
      type->insertLastElem (elem);
      // cout << "REMAINING " << elem->name << endl;
   }
}

void Module::reorder_tags ()
{
   Class * cls = getFirstClass ();

   cls = getFirstClass ();

   while (cls != NULL)
   {
      if (cls->cls_tag_name != "")
      {
         Attr * attr = cls->findAttr (cls->cls_tag_name);
         assert (attr != NULL);
         EnumType * type = searchEnum (attr->type);
         assert (type != NULL);
         reorder_tag (cls, type);
      }
      if (cls->cls_tag_value == "")
      {
         // warning ("Class without tag " + cls->name);
      }
      cls = cls->getNextClass ();
   }
}

/* ---------------------------------------------------------------------- */

void Module::reorder_classes ()
// move parent classes before children
{
   // insert parent classes before children
   Class * cls = getFirstClass ();
   while (cls != NULL)
   {
      cls->allocated = true; // mark as allocated

      Class * target = cls;
      while (target != NULL)
      {
         Class * parent = target->getParentClass ();

         if (parent != NULL && ! parent->allocated)
         {
            // move unallocated parent
            parent->removeElem ();
            target->insertPrevElem (parent);
            parent->allocated = true; // mark as allocated
         }

         target = parent; // repeat for parent class
      }

      cls = cls->getNextClass (); // next class
   }

   // !?
   /*
   cls = getFirstGramClass ();
   while (cls != NULL)
   {
      BasicItem * above = cls->cls_code->getUpperElem ();
      cls->cls_code->removeElem ();
      above->add (cls->cls_code);
      cls = cls->getNextGramClass ();
   }
   */
}

/* ---------------------------------------------------------------------- */

void Module::prog ()
{

}

void Module::completeProg ()
{
   addInfo (intf); // add information about source and target file names
   addInfo (impl);
   addCondition (); // add conditional symbol into header
   addNamespaces (intf); // add automatic or module namespace
   addNamespaces (impl);

   // also used in viewprog, necessary completeProg

   // conditional symbols
   #if 0
   if (export_symbols || export_symbols_to_impl)
   {
      Project * prj = currentProject (this);
      CondSymbol * item = prj->input.symbols.first_symbol;
      StringCollection symbols;
      while (item != NULL)
      {
         if (! symbols.contains (item->name))
         {
            symbols.store (item->name, true);

            if (export_symbols)
               defineSymbol (intf, item->name, symbol_group); // add into header file

            if (export_symbols_to_impl)
               defineSymbol (impl, item->name, symbol_group); // add into implementation file
         }
         item = item->next;
      }
   }
   #endif

   // if (! no_class_modif)
   {
      addClasses (); // add forward class declarations
      addConstructors ();
   }

   sortItems (); // after generation, before comments

   addComments ();
}

/* --------------------------- modifications ----------------------------- */

void Module::addInfo (TDeclKind kind)
{
   string TargetFileName =
      (kind == intf) ? header_name : code_name;

   if (source_file_name != "" && TargetFileName != "")
   {
      string txt = "/* " +
                   get_prog_name () + ": " +
                   removePath (source_file_name) + " -> " +
                   removePath (TargetFileName) +
                   " */";

      addSimpleDecl (kind, "",  title_group); // empty line
      addSimpleDecl (kind, txt, title_group);
      addSimpleDecl (kind, "",  title_group); // empty line
   }
}

/* ---------------------------------------------------------------------- */

void Module::addCondition ()
{
   string id = name;

   if (header_name != "")
      id = header_name;

   id = removePath (id);
   id = headerIdentifier ("PROG" , id); // !?

   addSimpleDecl (intf, "#ifndef " + id, open_condition_group);
   addSimpleDecl (intf, "#define " + id, open_condition_group);
   addSimpleDecl (intf, "", open_condition_group);

   addSimpleDecl (intf, "", close_condition_group);
   addSimpleDecl (intf, "#endif /* " + id + " */", close_condition_group);
   addSimpleDecl (intf, "", close_condition_group);
}

/* ---------------------------------------------------------------------- */

void Module::addNamespaces (TDeclKind kind)
{
   addSimpleDecl (kind, "", open_namespace_group); // empty line

   if (automatic_namespace)
   {
      addSimpleDecl (kind, "OPEN_NAMESPACE", open_namespace_group);
      addSimpleDecl (kind, "", open_namespace_group);
   }

   if (module_namespace != "")
   {
      addSimpleDecl (kind, "namespace " + module_namespace + " {", open_namespace_group);
      addSimpleDecl (kind, "} // end of namespace " + module_namespace, close_namespace_group);
   }

   if (automatic_namespace)
   {
      addSimpleDecl (kind, "", close_namespace_group);
      addSimpleDecl (kind, "CLOSE_NAMESPACE", close_namespace_group);
   }

   if (comment != "" && kind == intf)
   {
      addSimpleDecl (kind, "", open_namespace_group); // empty line
      addSimpleDecl (kind, "/* " + comment + " */", open_namespace_group);
   }

   addSimpleDecl (kind, "", open_namespace_group); // empty line
}

/* ---------------------------------------------------------------------- */

void Module::addClasses ()
{
   bool any = false;
   BasicItem * item = this->getFirstElem ();
   while (item != NULL)
   {
      Class * cls = item->toClass ();
      if (cls != NULL /* && ! cls->no_forward */)
      {
         SimpleDecl * decl =
            this->addSimpleDecl (intf, "class " + cls->name + ";", class_forward_group);
         decl->variety_symbol = cls->variety_symbol;
         // decl->Comment = cls->add_comment_before_forward_decl;

         // if (cls->add_space_after_forward_decl)
         //   this->addSimpleDecl (intf, "", class_forward_group); // empty line

         #if 0
         if (cls->add_comment_before_forward_decl != "")
         {
            // also add comment before class definition
            SimpleDecl * decl = new SimpleDecl;
            decl->kind = intf;
            decl->Group = cls->Group;
            decl->variety_symbol = cls->variety_symbol;
            decl->putLn ("/* " + cls->add_comment_before_forward_decl + " */");
            decl->emptyLine ();
            cls->insertPrevElem (decl);
         }
         #endif

         any = true;
      }
      item = item->getNextElem ();
   }

   if (any)
      addSimpleDecl (intf, "", class_forward_group); // empty line
}

/* ---------------------------------------------------------------------- */

void Module::addConstructors ()
{
   BasicItem * item = this->getFirstElem ();
   while (item != NULL)
   {
      Class * cls = item->toClass ();
      if (cls != NULL /* && ! cls->no_automatic_constructor */)
      {
         cls->getInit (); // create constructor
      }
      item = item->getNextElem ();
   }
}

/* ---------------------------------------------------------------------- */

void Module::addComments ()
{
   int grp = min_group;

   BasicItem * item = this->getFirstElem ();
   while (item != NULL)
   {
      if (item->group > grp) // comment only for first item
      {
         grp = item->group;

         string txt = "";

         if (grp == type_alias_group)
            txt = "type aliases";

         if (txt != "")
         {
            SimpleDecl * p = new SimpleDecl;
            p->kind = intf;
            p->group = grp;
            p->access = OnlyComment;
            p->putLn ("// " + txt);
            item->insertPrevElem (p);
         }
         else
         {
            EmptyLineItem * p = new EmptyLineItem;
            item->insertPrevElem (p);
         }
      }
      item = item->getNextElem ();
   }
}

/******************************* ENUM TYPE ********************************/

EnumItem * EnumType::getFirstItem ()
{
   BasicItem * item = this->getFirstElem ();
   EnumItem * result = NULL;
   if (item != NULL)
      result = item->toEnumItem ();

   while (result == NULL && item != NULL)
   {
      item = item->getNextElem ();
      if (item != NULL)
         result = item->toEnumItem ();
   }

   return result;
}

/* ---------------------------------------------------------------------- */

void EnumType::prog ()
{
   /*
   Module * module = currentModule (this);

   bool no_component = false;
   if (module == NULL || ! module->generate_components)
      no_component = true; // set no_component before attribute and list generation
   */

   BasicItem::prog ();
}

/******************************* ENUM ITEM ********************************/

EnumItem * EnumItem::getNextItem ()
{
   BasicItem * item = this->getNextElem ();
   EnumItem * result = NULL;
   if (item != NULL)
      result = item->toEnumItem ();

   while (result == NULL && item != NULL)
   {
      item = item->getNextElem ();
      if (item != NULL)
         result = item->toEnumItem ();
   }

   return result;
}

/********************************** CLASS *********************************/

Function * Class::getInit ()
{
   if (init_func == NULL)
   {
      init_func = new Function;
      init_func->a_constructor = true;
      init_func->name = this->name;
      init_func->group = ctor_group;
      // init_func->basic_method = true; // generate when only_basic_methods
      add (init_func);
   }

   BasicItem * e = init_func->getFirstElem ();
   TextItem * t = dynamic_cast <TextItem *> (e);
   if (t != NULL)
      assert (t->code != " ");

   return init_func;
}

Function * Class::getCleanup ()
{
   if (cleanup_func == NULL)
   {
      cleanup_func = new Function;
      cleanup_func->a_virtual = true;
      cleanup_func->a_destructor = true;
      cleanup_func->name = this->name;
      cleanup_func->group = dtor_group;
      add (cleanup_func);
   }

   return cleanup_func;
}

/* ---------------------------------------------------------------------- */

Attr * Class::searchAttr (string id)
{
   BasicItem * item = searchElement (id);

   if (item == NULL)
      return NULL;
   else
      return item->toAttr ();
}

Attr * Class::findAttr (string id)
{
   Attr * result = searchAttr (id);
   check (result != NULL, "Unknown attribute: " + id + " (in class " + name + ")");
   return result;
}

Attr * Class::seekAttr (string id)
// search attribute in this class or base classes
{
   Class * cls = this;
   Attr * attr = NULL;

   while (attr == NULL && cls != NULL)
   {
      attr = cls->searchAttr (id);
      if (attr == NULL)
         cls = cls->getParentClass ();
   }

   return attr;
}

Attr * Class::lookupAttr (string id)
{
   Attr * result = seekAttr (id);
   check (result != NULL, "Unknown attribute: " + id + " (in class " + name + ")");
   return result;
}

/* ---------------------------------------------------------------------- */

List * Class::searchList (string id)
{
   BasicItem * item = searchElement (id);

   if (item == NULL)
      return NULL;
   else
      return item->toList ();
}

List * Class::findList (string id)
{
   List * result = searchList (id);
   check (result != NULL, "Unknown list: " + id + "(in class " + name + ")");
   return result;
}

List * Class::seekList (string id)
// search list in this class or base classes
{
   Class * cls = this;
   List * list = NULL;

   while (list == NULL && cls != NULL)
   {
      list = cls->searchList (id);
      if (list == NULL)
         cls = cls->getParentClass ();
   }

   return list;
}

List * Class::lookupList (string id)
{
   List * result = seekList (id);
   check (result != NULL, "Unknown list: " + id + "(in class " + name + ")");
   return result;
}

/* ---------------------------------------------------------------------- */

Function * Class::searchFunc (string id)
{
   BasicItem * item = searchElement (id);

   if (item == NULL)
      return NULL;
   else
      return item->toFunc ();
}

/* ---------------------------------------------------------------------- */

#if 0
Class * Class::getNextClass ()
{
   BasicItem * item = this->getNextElem ();
   Class * result = NULL;
   if (item != NULL)
      result = item->toClass ();

   while (result == NULL && item != NULL)
   {
      item = item->getNextElem ();
      if (item != NULL)
         result = item->toClass ();
   }

   return result;
}
#endif

Attr * Class::getFirstAttr ()
{
   BasicItem * item = this->getFirstElem ();
   Attr * result = NULL;
   if (item != NULL)
      result = item->toAttr ();

   while (result == NULL && item != NULL)
   {
      item = item->getNextElem ();
      if (item != NULL)
         result = item->toAttr ();
   }

   return result;
}

List * Class::getFirstList ()
{
   BasicItem * item = this->getFirstElem ();
   List * result = NULL;
   if (item != NULL)
      result = item->toList ();

   while (result == NULL && item != NULL)
   {
      item = item->getNextElem ();
      if (item != NULL)
         result = item->toList ();
   }

   return result;
}

#if 0
Function * Class::getFirstSignal ()
{
   BasicItem * item = this->getFirstElem ();

   Function * func = NULL;
   if (item != NULL)
      func = item->toFunc ();

   Function * result = NULL;
   if (func != NULL && func->a_signal)
      result = func;

   while (result == NULL && item != NULL)
   {
      item = item->getNextElem ();

      if (item != NULL)
         func = item->toFunc ();

      if (func != NULL && func->a_signal)
         result = func;
   }

   return result;
}

Function * Class::getFirstSlot ()
{
   BasicItem * item = this->getFirstElem ();

   Function * func = NULL;
   if (item != NULL)
      func = item->toFunc ();

   Function * result = NULL;
   if (func != NULL && func->a_slot)
      result = func;

   while (result == NULL && item != NULL)
   {
      item = item->getNextElem ();

      if (item != NULL)
         func = item->toFunc ();

      if (func != NULL && func->a_slot)
         result = func;
   }

   return result;
}
#endif

/* ---------------------------------------------------------------------- */

void Module::define_conversion (Class * target, Class * source)
{
   assert (target != NULL);
   assert (source != NULL);

   if (source != target)
   {
      // DEFINE
      string conv_type = source->name;
      string conv_func = conv_func_name (source->name);
      // END OF DEFINE


      if (! target->conv_dict.contains (source))
      {
         target->conv_dict.store (source, true);

         // inline virtual conv_type * conv_func ()
         Function * f = new Function;
         f->a_inline = true;
         f->a_virtual = true;
         f->type = conv_type + ptr_mark;
         f->name = conv_func;
         f->access = PublicAccess;
         f->group = gram_conv_group;
         f->put ("return NULL;");

         target->add (f);
      }

      if (! source->local_conv)
      {
         source->local_conv = true;

         // inline virtual conv_type * conv_func ()
         Function * f = new Function;
         f->a_inline = true;
         f->a_virtual = true;
         f->type = conv_type + ptr_mark;
         f->name = conv_func;
         f->access = PublicAccess;
         f->group = gram_conv_group;
         f->put ("return this;");

         source->add (f);
      }
   }
}

/* ---------------------------------------------------------------------- */

string Class::findTagName ()
{
    Class * b = this;
    while (b != NULL && b->cls_tag_name == "")
       b = b->getParentClass ();
    return (b == NULL) ? "" : b->cls_tag_name;
}

void Class::insertTag (ClassTag * item)
{
   assert (this != NULL);
   assert (item != NULL);

   // assert (item->from == NULL);
   // item->from = this;

   assert (item->prevTag == NULL);
   assert (item->nextTag == NULL);

   item->prevTag = lastTag;
   item->nextTag = NULL;

   if (firstTag == NULL)
      firstTag = item;
   else
      lastTag->nextTag = item;

   lastTag = item;
}

/* ---------------------------------------------------------------------- */

void Class::insertSubClass (Class * item)
{
   // cout << "INSERT SUB CLASS " << Name << " : " << item->Name << " : ";

   assert (this != NULL);
   assert (item != NULL);

   assert (item->parentClass == NULL);
   item->parentClass = this;

   assert (item->prevSubClass == NULL);
   assert (item->nextSubClass == NULL);

   item->prevSubClass = lastSubClass;
   item->nextSubClass = NULL;

   if (firstSubClass == NULL)
      firstSubClass = item;
   else
      lastSubClass->nextSubClass = item;

   lastSubClass = item;

   /*
   Class * p = firstSubClass;
   while (p != NULL)
   {
       cout << p->Name << " ";
       p = p->nextSubClass;
   }
   cout << endl;
   */
}

/* ---------------------------------------------------------------------- */

void Class::prog ()
{
   Module * module = currentModule (this);
   if (module == NULL /* || ! module->generate_components */)
      no_component = true; // set no_component before attribute and list generation

   BasicItem::prog ();
}

/* ---------------------------------------------------------------------- */

static void SetDefaultVarietySymbol (BasicItem * container)
{
  BasicItem * item = container->getFirstElem ();
   while (item != NULL)
   {
      if (item->variety_symbol == "")
          item->variety_symbol = container->variety_symbol; // use class variety_symbol

      SetDefaultVarietySymbol (item); // recursion with variety_symbol from current item

      item = item->getNextElem ();
   }
}

void Class::completeProg ()
{
   sortItems (); // after generation, before comments

   addComments ();

   if (variety_symbol != "")
      SetDefaultVarietySymbol (this);
}

/* --------------------------- modifications ----------------------------- */

void Class::addComments ()
{
   int grp = min_group;

   BasicItem * item = this->getFirstElem ();
   while (item != NULL)
   {
      if (item->group > grp) // comment only for first item
      {
         grp = item->group;

         string txt = "";
         #if 0
         if (grp == view_group)
            txt = "view";

         else if (grp == view_type_group)
            txt = "view types";

         else if (grp == view_changed_flags_group)
            txt = "view 'changed' flags";

         else if (grp == view_updated_flags_group)
            txt = "view 'updated' flags";

         else if (grp == view_connected_flags_group)
            txt = "view 'connected' flags";

         // else if (grp == signal_group)
         //     txt = "view signals";

         else if (grp == slot_group)
            txt = "view slots";

         else if (grp == alias_group)
            txt = "view aliases";
         else
        #endif

         if (grp == gram_location_group)
            txt = "location and notes";

         else if (grp == gram_conv_group)
            txt = "conversion functions";

         else if (grp == gram_code_group)
            txt = "code";

         else if (grp == gram_tree_group)
            txt = "tree";

         else if (grp == gram_send_group)
            txt = "send";

         else if (grp == gram_parse_group)
            txt = "parse";

         else if (grp == gram_syntactic_predicate_group)
            txt = "syntactic predicates";

         else if (grp == gram_semantic_predicate_group)
            txt = "semantic predicates";

         else if (grp == gram_execute_group)
            txt = "execute directives";

         // else if (grp == norm_group)
         //    txt = "user declarations";

         // else if (grp == user_group)
         //    txt = "user declarations";

         else if (grp == init_module_group)
            txt = "module initialization";

         if (txt != "")
         {
            SimpleDecl * p = new SimpleDecl;
            p->kind = intf;
            p->group = grp;
            p->access = OnlyComment;
            p->putLn ("// " + txt);
            item->insertPrevElem (p);
         }
      }
      item = item->getNextElem ();
   }
}

SimpleDecl * Class::addSimpleDecl (TDeclKind kind, string code, int group)
{
   SimpleDecl * item = new SimpleDecl;
   item->kind = kind;
   item->group = group;
   if (code == "")
      item->emptyLine ();
   else
      item->putLn (code);
   add (item);
   return item;
}

/********************************** ATTR **********************************/

Attr * Attr::getNextAttr ()
{
   BasicItem * item = this->getNextElem ();
   Attr * result = NULL;
   if (item != NULL)
      result = item->toAttr ();

   while (result == NULL && item != NULL)
   {
      item = item->getNextElem ();
      if (item != NULL)
         result = item->toAttr ();
   }

   return result;
}

Class * Attr::sourceCls ()
{
   if (source_cls == NULL)
      source_cls = currentClassOrNull (this);
   return source_cls;
}

#if 0
TypeKind Attr::AttrKind ()
{
   return currentProject (this)->GetTypeKind (type);
}
#endif

/* ---------------------------------------------------------------------- */

void Attr::add_following (BasicItem * item)
{
   if (following_item == NULL)
      following_item = this;
   following_item->insertNextElem (item);
   following_item = item;

   item->variety_symbol = variety_symbol;
}

void Attr::prog ()
{
   // if (comment == "" && name != "" /* && ! no_comment */)
   //    comment = "attribute " + name;

   // NO Access = OnlyComment;

   // if (Group == 0)
      group = attr_group;

   if (comment != "" /* && ! no_comment */)
   {
      SimpleDecl * decl = new SimpleDecl;
      decl->access = OnlyComment;
      decl->group = group;
      decl->emptyLine ();
      decl->putLn ("// " + comment);
      add_following (decl);
   }

   /* variable */

   // if (! no_variable)
   {
      Var * v = new Var;
      v->type = type;
      v->name = name;
      v->init = init;
      if (/* public_variable || */ only_variable)
         v->access = PublicAccess;
      // else if (protected_variable)
      //   v->Access = ProtectedAccess;
      else
         v->access = PrivateAccess;
      v->group = group;
      field_id = v->name;
      add_following (v);
   }

   if (! only_variable)
   {
      /* get */

      // if ( ! no_get_method)
      {
          Function * f = new Function ();
          f->name = joinIdentifiers ("get", name);
          f->type = type;
          f->access = PublicAccess;
          f->group = group;
          // f->a_virtual = virtual_get;
          // f->a_abstract = abstract_get;
          add_following (f);
          get_id = f->name;
          get_func = f;

          /* if (no_get_impl)
          {
             f->no_impl = true;
          }
          else */ // if (! abstract_get)
          {
             // f->a_inline = ! no_inline_get;

             f->location (get_point);
             f->modif_point = get_point;

             // if (! empty_get_impl)
             {
                f->put ("return " + name + ";");
             }
          }
      }

      /* set */

      // if (! no_set_method)
      {
         Function * f = new Function ();
         f->name = joinIdentifiers ("set", name);
         f->addParam (type, "p_value");
         f->access = PublicAccess;
         f->group = group;
         // f->a_virtual = virtual_set;
         // f->a_abstract = abstract_set;
         add_following (f);
         set_id = f->name;
         set_func = f;

         /*if (no_set_impl)
         {
            f->no_impl = true;
            f->skip_impl = true;
         }
         else */ // if (! abstract_set)
         {
            // f->a_inline = inline_set;
            // if (! empty_set_impl)
            {
                bool braces = false;

               /*
               if (no_compare || no_variable)
               {
               }
               else if (compare_flag_name != "" && compare_flag_value != "")
               {
                  f->putLn ("if (! (" + compare_flag_name + " & " + compare_flag_value + ") || p_value != " + Name + ")");
                  braces = true;
               }
               else
               */
               {
                  f->putLn ("if (p_value != " + name + ")");
                  braces = true;
               }

               if (braces)
               {
                  f->putLn ("{");
                  f->indent ();
               }

               // if (! no_variable)
                  f->putLn (name + " = p_value;");

               f->location (set_point);
               f->modif_point = set_point;

               if (braces)
               {
                  f->unindent ();
                  f->putLn ("}");
               }

            }
         }
      }
   }
}

/********************************** LIST **********************************/

List * List::getNextList ()
{
   BasicItem * item = this->getNextElem ();
   List * result = NULL;
   if (item != NULL)
      result = item->toList ();

   while (result == NULL && item != NULL)
   {
      item = item->getNextElem ();
      if (item != NULL)
         result = item->toList ();
   }

   return result;
}

Class * List::sourceCls ()
{
   if (source_cls == NULL)
      source_cls = currentClassOrNull (this);
   return source_cls;
}

Class * List::elementCls ()
{
   if (element_cls == NULL && element != "")
   {
      Module * module = currentModuleOrNull (this);
      if (module != NULL)
         element_cls = module->seekClass (element);
   }
   return element_cls;
}

/* ---------------------------------------------------------------------- */

const string private_mark = "private_";

void List::SetNames ()
{
   if (get == "")
      get = "get";

   if (first == "")
      first = "first" + suffix1;

   if (last == "")
      last = "last" + suffix1;

   if (prev == "")
      prev = "prev" + suffix1;

   if (next == "")
      next = "next" + suffix1;

   if (up == "")
      up = "up" /* + suffix1 */;

   if (insertFirst == "")
      insertFirst = "insertFirst" + suffix1;

   if (insertLast == "")
      insertLast = "insertLast" + suffix1;

   if (insertBefore == "")
   {
      if (suffix1 == "")
         insertBefore = "insertBefore";
      else
         insertBefore = "insertPrev" + suffix1;
   }

   if (insertAfter == "")
   {
      if (suffix1 == "")
         insertAfter = "insertAfter";
      else
         insertAfter = "insertNext" + suffix1;
   }

   if (link == "")
      link = "link" + suffix1;

   if (remove == "")
      remove = "remove" + suffix1;

   if (removeAll == "")
      removeAll = "removeAll" + suffix2;

   // source_cls and element_cls are not set
   Class * cls = currentClassOrNull (this);
   Module * module = currentModuleOrNull (cls);
   /*
   if (module != NULL && module->generate_components && cls != NULL && ! cls->no_component && cls->Name != "BasicItem") // !?
   {
      component_list = true;
   }
   */

   // necessary for redefine_list
   first_id = prefix + first;
   last_id = prefix + last;
   prev_id = prefix + prev;
   next_id = prefix + next;
   up_id = prefix + up;

   get_first_id = prefix + get + firstUpperCase (first);
   get_last_id = prefix + get + firstUpperCase (last);
   get_prev_id = prefix + get + firstUpperCase (prev);
   get_next_id = prefix + get + firstUpperCase (next);
   get_up_id = prefix + get + firstUpperCase (up);

   ins_first_id = prefix + insertFirst;
   ins_last_id = prefix + insertLast;
   ins_before_id = prefix + insertBefore;
   ins_after_id = prefix + insertAfter;
   link_id = prefix + link;
   remove_id = prefix + remove;
   remove_all_id = prefix + removeAll;
}

/* ---------------------------------------------------------------------- */

void List::add_following (BasicItem * item)
{
   if (following_item == NULL)
      following_item = this;
   following_item->insertNextElem (item);
   following_item = item;
}

void List::add_element (BasicItem * item)
{
   if (element_cls == source_cls)
      add_following (item);
   else
      element_cls->add (item);
}

void List::field (Class * cls, string result_type, string field_name, Var * & prod)
{
   Var * v = new Var;
   v->type = result_type + ptr_mark;
   v->name = field_name;
   v->init = "NULL";
   v->access = public_variables ? PublicAccess : PrivateAccess;
   v->group = group;

   prod = v;

   if (cls == source_cls)
      add_following (v);
   else
      add_element (v);
}

void List::getFunc (Class * cls, string result_type, string func_name, string field_name, Function * & prod)
{
   Function * f = new Function;
   f->type = result_type + ptr_mark;
   f->name = func_name;
   f->access = PublicAccess;
   f->group = group;
   if (cls == source_cls)
      add_following (f);
   else
      add_element (f);

   prod = f;

   f->a_inline = true;
   f->put ("return " + field_name + ";");
}

/* ---------------------------------------------------------------------- */

void List::linkMethod ()
{
   Function * f = new Function ();
   f->name = link_id;
   f->addParam (element + ptr_mark, "item");
   f->addParam (element + ptr_mark, "bef");
   f->addParam (element + ptr_mark, "aft");
   // f->a_virtual = virtual_link;
   f->access = ProtectedAccess;
   f->group = group;
   add_following (f);

   link_func = f;

   f->putLn ("assert (this != NULL);");
   f->putLn ("assert (item != NULL);");
   f->putLn ("");
   f->putLn ("assert (item->" + prev_id + " == NULL);");
   f->putLn ("assert (item->" + next_id + " == NULL);");
   f->putLn ("assert (item->" + up_id + " == NULL);");
   f->putLn ("");

   f->location (check_point);
   f->emptyLine ();

   if (source_cls == element_cls)
   {
      f->putLn (element + " * tmp = this;");
      f->putLn ("while (tmp != NULL)");
      f->putLn ("{");
      f->incIndent ();
         f->putLn ("assert (tmp != item);");
         f->putLn ("tmp = tmp->" + up_id + ";");
      f->decIndent ();
      f->putLn ("}");
      f->putLn ("");
   }

   f->putLn ("item->" + prev_id + " = bef;");
   f->putLn ("item->" + next_id + " = aft;");
   f->putLn ("item->" + up_id + " = this;");
   f->putLn ("");
   f->putLn ("if (bef == NULL)");
      f->incIndent ();
      f->putLn ("this->" + first_id + " = item;");
      f->decIndent ();
   f->putLn ("else");
      f->incIndent ();
      f->putLn ("bef->" + next_id + " = item;");
      f->decIndent ();
   f->putLn ("");
   f->putLn ("if (aft == NULL)");
      f->incIndent ();
      f->putLn ("this->" + last_id + " = item;");
      f->decIndent ();
   f->putLn ("else");
      f->incIndent ();
      f->putLn ("aft->" + prev_id + " = item;");
      f->decIndent ();

   f->emptyLine ();
   f->location (ins_point);
   f->modif_point = ins_point;

   #if 0
   if (insert_notification != "")
   {
      f->emptyLine ();
      f->putLn ("item->" + insert_notification + " ();");
   }

   if (attach_notification != "")
   {
      f->emptyLine ();
      f->putLn (attach_notification + " (item);");
   }
   #endif
}

void List::insertMethods ()
{
   TAccess access = /* component_list ? PrivateAccess : */ PublicAccess;
   string prefix = /* component_list ? private_mark : */ "";
   int grp = group;

   /* insertFirst */

   Function * f = new Function ();
   f->name = prefix + ins_first_id;
   f->addParam (element + ptr_mark, "item");
   f->access = access;
   f->group = grp;
   add_following (f);

   ins_first_func = f;

   f->putLn ("assert (this != NULL);");
   f->putLn (link_id + " (item, NULL, " + first_id + ");");

   /* insertLast */

   f = new Function ();
   f->name = prefix + ins_last_id;
   f->addParam (element + ptr_mark, "item");
   f->access = access;
   f->group = grp;
   add_following (f);

   ins_last_func = f;

   f->putLn ("assert (this != NULL);");
   f->putLn (link_id + " (item, " + last_id + ", NULL);");

   // if (! combined)
   {
      /* insertBefore */

      f = new Function ();
      f->name = prefix + ins_before_id;
      f->addParam (element + ptr_mark, "item");
      f->access = access;
      f->group = grp;
      add_element (f);

      ins_before_func = f;

      f->putLn ("assert (this != NULL);");
      f->putLn ("assert (" + up_id + " != NULL);");
      f->putLn (up_id + "->" + link_id + " (item, " + prev_id + ", this);");

      /* insertAfter */

      f = new Function ();
      f->name = prefix + ins_after_id;
      f->addParam (element + ptr_mark, "item");
      f->access = access;
      f->group = grp;
      add_element (f);

      ins_after_func = f;

      f->putLn ("assert (this != NULL);");
      f->putLn ("assert (" + up_id + " != NULL);");
      f->putLn (up_id + "->" + link_id + " (item, this, " + next_id + ");");
   }
}

void List::removeMethods ()
{
   // TAccess access = component_list ? PrivateAccess : PublicAccess;
   // string prefix = component_list ? private_mark : "";
   int grp = group;

   /*
   if (combined)
   {
      rem_point = new StatList;
      final_rem_point = new StatList;
   }
   */

   // if (! combined)
   {
      /* remove */

      Function * f = new Function ();
      f->name = remove_id;
      // f->a_virtual = virtual_remove;
      f->access = PublicAccess;
      f->group = grp;
      if (element_cls == source_cls)
         add_following (f);
      else
         element_cls->add (f);

      remove_func = f;

      f->putLn ("assert (this != NULL);");
      f->putLn ("assert (" + up_id + " != NULL);");

      f->emptyLine ();
      f->location (rem_point);
      f->modif_point = rem_point;

      #if 0
      if (detach_notification != "")
      {
         f->emptyLine ();
         f->putLn (up_id + "->" + detach_notification + " (this);");
      }

      if (remove_notification != "")
      {
         f->emptyLine ();
         f->putLn (remove_notification + " ();");
      }
      #endif

      f->emptyLine ();
      f->putLn ("if (" + prev_id + " == NULL)");
         f->incIndent ();
         f->putLn (up_id + "->" + first_id + " = " + next_id + ";");
         f->decIndent ();
      f->putLn ("else");
         f->incIndent ();
         f->putLn (prev_id + "->" + next_id + " = " + next_id + ";");
         f->decIndent ();
      f->putLn ("");
      f->putLn ("if (" + next_id + " == NULL)");
         f->incIndent ();
         f->putLn (up_id + "->" + last_id + " = " + prev_id + ";");
         f->decIndent ();
      f->putLn ("else");
         f->incIndent ();
         f->putLn (next_id + "->" + prev_id + " = " + prev_id + ";");
         f->decIndent ();
      f->putLn ("");
      f->putLn (prev_id + " = NULL;");
      f->putLn (next_id + " = NULL;");
      f->putLn (up_id + " = NULL;");

      f->emptyLine ();
      f->location (final_rem_point);

      #if 0
      if (component_list)
      {
         f->emptyLine ();
         f->putLn ("if (getUpperElem () != NULL)");
         f->incIndent ();
         f->putLn ("removeElem ();");
         f->decIndent ();
      }
      #endif
   }

   /* removeAll */

   Function * f = new Function ();
   f->name = remove_all_id;
   f->access = PublicAccess;
   f->group = grp;
   add_following (f);

   remove_all_func = f;

   f->putLn (element + " * p = " + first_id + ";");
   f->putLn ("while (p != NULL)");
   f->putLn ("{");
      f->incIndent ();
      f->putLn (element + " * t = p;");
      f->putLn ("p = p->" + next_id + ";");
      f->putLn ("t->" + remove_id + " ();");
      // if (! no_release)
         f->putLn ("delete t;");
      f->decIndent ();
   f->putLn ("}");
   f->putLn (first_id + " = NULL;");
   f->putLn (last_id + " = NULL;");
}

/* ---------------------------------------------------------------------- */

void List::componentLinkMethod ()
{
   if (source_cls->component_link == NULL)
   {
      Function * f = new Function ();
      f->name = "linkElem";
      f->addParam ("BasicItem" + ptr_mark, "item");
      f->addParam ("BasicItem" + ptr_mark, "bef");
      f->addParam ("BasicItem" + ptr_mark, "aft");
      f->a_virtual = true;
      f->access = ProtectedAccess;
      f->group = group;
      add_following (f);

      string above = "";
      Class * parent = element_cls->getParentClass ();
      if (parent != NULL)
         above = parent ->name;
      if (above == "")
         above = "BasicItem"; // !?
      f->putLn (above + "::" + f->name + " (item, bef, aft);");
      f->emptyLine ();

      source_cls->component_link = f;
   }

   Function * f =  source_cls->component_link;

   f->putLn ("{");
   f->indent ();

      f->putLn (element + " * tmp_item = dynamic_cast <" + element + " *> (item);");
      f->putLn ("if (tmp_item != NULL)");
      f->putLn ("{");
      f->indent ();
         f->putLn ("if (bef == NULL)");
         f->indent ();
            f->putLn (private_mark + ins_first_id + " (tmp_item);");
         f->unindent ();
         f->putLn ("else if (aft == NULL)");
         f->indent ();
            f->putLn (private_mark + ins_last_id + " (tmp_item);");
         f->unindent ();
         f->putLn ("else");
         f->putLn ("{");
         f->indent ();
            f->putLn (element + " * tmp_bef = dynamic_cast <" + element + " *> (bef);");
            f->putLn ("if (tmp_bef != NULL)");
            f->indent ();
               f->putLn ("tmp_bef->" + private_mark + ins_after_id + " (tmp_item);");
            f->unindent ();
            f->putLn ("else");
            f->putLn ("{");
            f->indent ();
               f->putLn ("BasicItem * tmp = aft;"); // !?
               f->putLn (element + " * tmp_aft = dynamic_cast <" + element + " *> (tmp);");
               f->putLn ("while (tmp_aft == NULL && tmp != NULL)");
               f->putLn ("{");
               f->indent ();
                  f->putLn ("tmp = tmp->getNextElem ();"); // !?
                  f->putLn ("tmp_aft = dynamic_cast <" + element + " *> (tmp);");
               f->unindent ();
               f->putLn ("}");
               f->putLn ("if (tmp_aft != NULL)");
               f->indent ();
                  f->putLn ("tmp_aft->" + private_mark + ins_before_id + " (tmp_item);");
               f->unindent ();
               f->putLn ("else");
               f->indent ();
                  f->putLn (private_mark + ins_last_id + " (tmp_item);");
               f->unindent ();
            f->unindent ();
            f->putLn ("}");
         f->unindent ();
         f->putLn ("}");
      f->unindent ();
      f->putLn ("}");

   f->unindent ();
   f->putLn ("}");

   f->emptyLine ();
}

void List::componentRemoveMethod ()
{
   if (element_cls->component_remove == NULL)
   {
      Function * f = new Function ();
      f->name = "removeElem";
      f->access = PublicAccess;
      f->group = group;
      add_element (f);

      string above = "" ;
      Class * parent = element_cls->getParentClass ();
      if (parent != NULL)
         above = parent ->name;
      if (above == "")
         above = "BasicItem";
      f->putLn (above + "::" + f->name + " ();");

      element_cls->component_remove = f;
   }

   Function * f = element_cls->component_remove;

   f->putLn ("if (" + up_id + " != NULL)");
   f->indent ();
      f->putLn (remove_id + " ();");
   f->unindent ();
}

void List::componentInsertMethods ()
{
   Function * f = new Function ();
   f->name = ins_first_id;
   f->addParam (element + ptr_mark, "item");
   f->access = PublicAccess;
   f->group = group;
   add_following (f);
   f->putLn ("insertFirstElem (item);");

   f = new Function ();
   f->name = ins_last_id;
   f->addParam (element + ptr_mark, "item");
   f->access = PublicAccess;
   f->group = group;
   add_following (f);
   f->putLn ("insertLastElem (item);");

   f = new Function ();
   f->name = ins_before_id;
   f->addParam (element + ptr_mark, "item");
   f->access = PublicAccess;
   f->group = group;
   add_element (f);
   f->putLn ("insertPrevElem (item);");

   f = new Function ();
   f->name = ins_after_id;
   f->addParam (element + ptr_mark, "item");
   f->access = PublicAccess;
   f->group = group;
   add_element (f);
   f->putLn ("insertNextElem (item);");
}

/* ---------------------------------------------------------------------- */

void List::prog ()
{
   if (comment == "")
   {
      comment = "list";
      if (name != "")
        comment = comment + " "  + name;
   }

   // if (Group == 0)
      group = list_group;

   // Module * module = currentModuleOrNull (sourceCls ());
   // if (module != NULL && module->keep_decl_sequence)
   //    Group = norm_group;

   access = OnlyComment;

   sourceCls (); // set source_cls varaiable
   elementCls (); // set element_cls varaiable

   assert (source_cls != NULL);
   assert (element_cls != NULL);

   if (source_cls != element_cls && comment != "")
   {
      SimpleDecl * decl = new SimpleDecl;
      decl->access = OnlyComment;
      decl->group = group;
      decl->putLn ("// " + comment);
      add_element (decl);
   }

   if (comment != "")
   {
      SimpleDecl * decl = new SimpleDecl;
      decl->access = OnlyComment;
      decl->group = group;
      decl->emptyLine ();
      decl->putLn ("// " + comment);
      add_following (decl);
   }

   string source = "";
   if (source_cls != NULL)
      source = source_cls->name;

   if (source_cls != NULL && element_cls != NULL)
   {
      field (source_cls, element, first_id, first_var);
      field (source_cls, element, last_id,  last_var);

      // if (! restricted)
      {
         field (element_cls, element, prev_id, prev_var);
         field (element_cls, element, next_id, next_var);
      }
      field (element_cls, source, up_id, up_var);

      linkMethod ();

      if (! public_variables)
      {
         getFunc (source_cls, element, get_first_id, first_id, get_first_func);
         getFunc (source_cls, element, get_last_id,  last_id, get_last_func);

         // if (! restricted)
         {
            getFunc (element_cls, element, get_prev_id, prev_id, get_prev_func);
            getFunc (element_cls, element, get_next_id, next_id, get_next_func);
         }
         getFunc (element_cls, source, get_up_id, up_id, get_up_func);
      }

      insertMethods ();

      removeMethods ();

      #if 0
      if (component_list)
      {
         ComponentLinkMethod ();
         ComponentRemoveMethod ();
         ComponentInsertMethods ();
      }
      #endif

      if (element_cls != source_cls)
      {
         SimpleDecl * d = new SimpleDecl;
         d->kind = intf;
         d->group = friend_group;
         d->putLn ("friend class " + element + ";");
         source_cls->add (d);

         d = new SimpleDecl;
         d->kind = intf;
         d->group = friend_group;
         d->putLn ("friend class " + source + ";");
         element_cls->add (d);
      }

      Function * f = source_cls->getCleanup ();
      f->putLn (remove_all_id + " ();");

      f = element_cls->getCleanup ();
      f->putLn ("if (" + up_id + " != NULL)");
      f->incIndent ();
      f->putLn (remove_id + " ();");
      f->decIndent ();
   }

   if (source_cls == NULL)
      putLn ("#error List without enclosing class");

   if (element_cls == NULL)
      putLn ("#error Missing " + element + "class");
}

/************************** VARIABLE DECLARATION **************************/

/************************** FUNCTION DECLARATION **************************/

Function::~Function ()
{
   delete params;
}

Class * Function::sourceCls ()
{
   if (source_cls == NULL)
      source_cls = currentClassOrNull (this);
   return source_cls;
}

void Function::addParam (string type, string name, string init)
{
   ParamDecl * param = new ParamDecl;
   param->type = type;
   param->name = name;
   param->init = init;
   params->add (param);
}

void Function::addParams (ParamList * list)
{
   BasicItem * item = list->getFirstElem ();
   while (item != NULL)
   {
      BasicItem * nxt = item->getNextElem ();
      item->removeElem ();

      if (item->toParamDecl () != NULL) // !?
         params->add (item);

      item = nxt;
   }
}

ExprList * Function::getParamExpr ()
{
   // create list of values
   ExprList * result = new ExprList;

   ParamDecl * param = getFirstParam ();
   bool any = false;
   while (param != NULL)
   {
      if (any) result->put (", ");
      any = true;

      result->put (param->name);
      param = param->getNextParam ();
   }

   return result;
}

/************************** PARAMETER DECLARATION *************************/

ParamDecl * Function::getFirstParam ()
{
   assert (this != NULL);
   ParamDecl * result = NULL;

   if (params != NULL)
   {
      BasicItem * item = params->getFirstElem ();
      if (item != NULL)
         result = item->toParamDecl ();

      while (result == NULL && item != NULL)
      {
         item = item->getNextElem ();
         if (item != NULL)
            result = item->toParamDecl ();
      }
   }

   // !?
   if (result == NULL)
   {
      BasicItem * item = getFirstElem ();
      if (item != NULL)
         result = item->toParamDecl ();

      while (result == NULL && item != NULL)
      {
         item = item->getNextElem ();
         if (item != NULL)
            result = item->toParamDecl ();
      }
   }

   return result;
}

ParamDecl * ParamDecl::getNextParam ()
{
   BasicItem * item = this->getNextElem ();
   ParamDecl * result = NULL;
   if (item != NULL)
      result = item->toParamDecl ();

   while (result == NULL && item != NULL)
   {
      item = item->getNextElem ();
      if (item != NULL)
         result = item->toParamDecl ();
   }

   return result;
}

/***************************** EXPORT SYMBOL ******************************/

#if 0
void ExportSymbol::updateProg ()
{
   Module * module = currentModule (this);
   Project * prj = currentProject (module);
   string id = Name;
   if (prj->isDefinedSymbol (id))
      module->defineSymbol (intf, id, symbol_group);
}
#endif

/******************************** TYPE INFO *******************************/

#if 0
void TypeInfo::basicProg ()
{
   currentProject (this) -> storeTypeKind (Name, kind);
}
#endif

/********************************** STYLE *********************************/

#if 0
Class * TStyler::sourceCls ()
{
   if (source_cls == NULL)
      source_cls = currentClassOrNull (this);
   return source_cls;
}

Class * TStyler::ElementCls ()
{
   if (element_cls == NULL && element != "")
   {
      Module * module = currentModuleOrNull (this);
      if (module != NULL)
         element_cls = module->seekClass (element);
   }
   return element_cls;
}

void TStyler::AttrMethod ()
{
   string attr_cache = "attr_cache";

   Var * v = new Var;
   v->Name = attr_cache;
   v->type = "Dictionary < Attr *, TStyle * >";
   v->Access = PrivateAccess;
   v->Group = follow_group;
   sourceCls ()->add (v);

   Function * f = new Function ();
   f->Name = "getAttrStyle";
   f->addParam ("Attr" + ptr_mark, "item");
   f->type = "TStyle" + ptr_mark;
   f->Access = PublicAccess;
   f->Group = follow_group;
   sourceCls ()->add (f);

   f->putLn ("assert (item != NULL);");
   f->putLn ("TStyle * result = " + attr_cache + ".get (item);");

   f->putLn ("if (result == NULL)");
   f->putLn ("{");
   f->indent ();

      f->putLn ("BasicItem * elem = item->getFirstElem ();");
      f->putLn ("while (result == NULL && elem != NULL)");
      f->putLn ("{");
      f->indent ();

         f->putLn ("if (elem.isStyle ())");
         f->indent ();
            f->putLn ("result = elem;");
         f->unindent ();

         f->putLn ("elem = elem->getNextElem ();");

      f->unindent ();
      f->putLn ("}");

      f->putLn ("if (result != NULL)");
      f->indent ();
         f->putLn (attr_cache + ".store (item, result);");
      f->unindent ();


   f->unindent ();
   f->putLn ("}");

   f->putLn ("return result;");
}

void TStyler::prog ()
{
    AttrMethod ();
}
#endif

/********************************** STORE *********************************/

Class * findClass (EnvInput & io, Module * module, string id)
{
   Class * cls = module->seekClass (id);

   if (cls == NULL)
      io.error ("Cannot find class " + id);

   return cls;
}

Attr * findAttr (EnvInput & io, Class * cls, string id)
{
   Attr * attr = cls->seekAttr (id);

   if (attr == NULL)
      io.error ("Cannot find attribute " + id);

   return attr;
}

string SeekNameAttr (EnvInput & io, Class * cls)
{
   string result = "";

   while (result == "" && cls != NULL)
   {
      result = cls->nameAttr;

      if (result == "")
         cls = cls->getParentClass ();
   }

   return result;
}

string FindNameAttr (EnvInput & io, Class * cls)
{
   string result = SeekNameAttr (io, cls);

   if (result == "")
      io.error ("Cannot find 'name' attribute");

   return result;
}

bool IsDerived (Module * module, Class * above, Class * below)
{
   bool result = false;
   bool cont = true;

   while (cont)
   {
      if (above == below)
      {
         result = true;
         cont = false;
      }
      else if (below->getParentClass() == NULL) // !? !!
      {
         result = false;
         cont = false;
      }
      else
      {
         below = below->getParentClass ();
      }
   }

   return result;
}

List * FindCompatibleList (EnvInput & io, Module * module, Class * cls, Class * item_cls) // !?
{
   // debug ("FIND " + item_cls->Name + " list in " + cls->Name);
   List * result = NULL;

   while (cls != NULL)
   {
      List * list = cls->getFirstList ();
      while (list != NULL && result == NULL)
      {
         // debug ("CHECK " + item_cls->Name + " is derived from " + list->element);
         if (IsDerived (module, findClass (io, module, list->element), item_cls))
            result = list;
         list = list->getNextList ();
      }

      cls = cls->getParentClass ();
   }

   return result;
}

void SetAttr (Function * func, string var, Class * cls, string attr_name, string value)
{
   Attr * attr = cls->seekAttr (attr_name);
   if (attr != NULL)
   {

      if (attr->type == "string") // !?
         value = quoteStr (value);

      if (attr->only_variable)
         func->putLn (var + "->" + attr->name + " = " + value + ";");
      else
         func->putLn (var + "->set" + attr->name + " (" + value + ");");
    }
    else
    {
       func->putLn (var + "->" + attr_name + " = " + quoteStr (value) + ";");
    }
}

string ReadItem (EnvInput & io, Module * module, Function * func, int & cnt, string cls_name, bool top_level, string obj_name)
{
   Class * source_cls = findClass (io, module, cls_name);

   string title = "";
   if (! io.isSeparator (';') && ! io.isSeparator ('{'))
   {
      title = io.readValue ();
   }

   string var = "";
   func->emptyLine ();
   if (top_level)
   {
      if (title != "")
      {
         var = title;
      }
      else
      {
         if (obj_name != "")
            var = obj_name;
         else
            io.error ("Missing identifier for top level 'store' item");
      }
      func->putLn (var + " = new " + source_cls->name + ";");

      Var * v = new Var;
      v->type = source_cls->name + ptr_mark;
      v->name = var;
      v->init = "NULL";
      v->a_extern = true;
      module->add (v);
   }
   else
   {
      cnt ++;
      var = "p" + IntToStr (cnt);
      func->putLn (source_cls->name + ptr_mark + " " + var + " = new " + source_cls->name + ";");
   }

   if (title != "")
   {
      if (top_level)
      {
         string attr_ident = SeekNameAttr (io, source_cls);
         if (attr_ident != "")
            SetAttr (func, var, source_cls, attr_ident, title);
      }
      else
      {
         string attr_ident = FindNameAttr (io, source_cls);
         SetAttr (func, var, source_cls, attr_ident, title);
      }
   }

   if (io.isSeparator ('{'))
   {
      io.checkSeparator ('{');

      while (! io.isSeparator ('}'))
      {
          string id = io.readIdent ();
          if (io.isSeparator ('='))
          {
             io.nextToken ();
             string val = io.readValue ();
             io.checkSeparator (';');

             SetAttr (func, var, source_cls, id, val);
          }
          else
          {
             // debug ("ReadItem searching compatible list for " + id);
             List * list = FindCompatibleList (io, module, source_cls, findClass (io, module, id));
             string list_var = ReadItem (io, module, func, cnt, id, false, "");
             // debug ("ReadItem list variable " + list_var);
             // debug ("ReadItem list " + NumToHex (list));
             // debug ("ReadItem list name " + list->Name);
             func->putLn (var + "->" + list->ins_last_id + " (" + list_var + ");");
          }
      }

      io.checkSeparator ('}');

      if (io.isSeparator (';'))
         io.nextToken ();
   }
   else io.checkSeparator (';');

   return var;
}

/******************************* UTILITIES ********************************/

Project * currentProjectOrNull (BasicItem * elem)
{
    while (elem != NULL && elem->toProject () == NULL)
       elem = elem->getUpperElem ();

    if (elem == NULL)
       return NULL;
    else
       return elem->toProject ();
}

Project * currentProject (BasicItem * elem)
{
   Project * result = currentProjectOrNull (elem);
   assert (result != NULL);
   return result;
}

Module * currentModuleOrNull (BasicItem * elem)
{
    while (elem != NULL && elem->toModule () == NULL)
       elem = elem->getUpperElem ();

    if (elem == NULL)
       return NULL;
    else
       return elem->toModule ();
}

Module * currentModule (BasicItem * elem)
{
   Module * result = currentModuleOrNull (elem);
   assert (result != NULL);
   return result;
}

Class * currentClassOrNull (BasicItem * elem)
{
    while (elem != NULL && elem->toClass () == NULL)
       elem = elem->getUpperElem ();

    if (elem == NULL)
       return NULL;
    else
       return elem->toClass ();
}

Class * currentClass (BasicItem * elem)
{
   Class * result = currentClassOrNull (elem);
   assert (result != NULL);
   return result;
}

/* ---------------------------------------------------------------------- */

string exprToStr (Expr * expr)
{
   TextOutput io;
   io.open ("");
   io.suspendEol ();
   if (expr == NULL)
      io.put ("???"); // !?
   else
      expr->writeCode (io);
   return io.toString ();
}

string exprListToStr (ExprList * expr)
{
   TextOutput io;
   io.open ("");
   expr->writeCode (io);
   return io.toString ();
}

Expr * joinExpr (Expr * a, string txt, Expr * b)
{
   Expr * result = new Expr;
   result->add (a);

   TextItem * item = new TextItem;
   item->code = " " + txt + " ";
   result->add (item);

   result->add (b);
   return result;
}

string paramListToStr (ParamList * list)
{
   TextOutput io;
   io.open ("");
   list->writeCode (io);
   return io.toString ();
}

void insertMethod (Class * cls, TAccess acs, Function * func, int group)
{
   if (group != 0)
      func->group = group;
   func->access = acs;
   cls->add (func);
}


/********************** CLASS, ATTR and LIST FIELDS ***********************/

void split_name (string name, string & a, string & b)
{
   size_t inx = name.rfind ('.');
   if (inx == string::npos)
   {
      a = "";
      b = name;
   }
   else
   {
      a = Head (name, inx);
      b = Tail (name, inx+1);
   }
}

/****************************** WRITE SOURCE ******************************/

void BasicItem::put (string txt)
{
    TextItem * item = new TextItem;
    item->code = txt;
    add (item);
}

void BasicItem::putLn (string txt)
{
    LineItem * item = new LineItem;
    item->code = txt;
    add (item);
}

void BasicItem::emptyLine ()
{
   BasicItem * item = new EmptyLineItem;
   add (item);
}

void BasicItem::noEmptyLine ()
{
   BasicItem * item = new NoEmptyLineItem;
   add (item);
}

void BasicItem::indent ()
{
   BasicItem * item = new IndentItem;
   add (item);
}

void BasicItem::unindent ()
{
   BasicItem * item = new UnindentItem;
   add (item);
}

void BasicItem::location (StatList * & place)
{
   place = new StatList;

   LocationItem * item = new LocationItem;
   item->innerItem = place;
   add (item);
}

void BasicItem::addStatList (StatList * list)
{
   add (list); // !?
}

/* ----------------------------- write code ----------------------------- */

void BasicItem::writeCode (TextOutput & io)
{
   BasicItem * item = getFirstElem ();
   while (item != NULL)
   {
      item->writeCode (io);
      item = item->getNextElem ();
   }
}

/* -------------------------- conditional symbols ----------------------- */

class TVarietyInfo
{
    public:
       string current_symbol;
       string class_symbol;
       bool back_indent;
       bool no_empty_line;

       TVarietyInfo ();
       void change_variety (TextOutput & io, string variety_symbol);
};

TVarietyInfo::TVarietyInfo () :
   current_symbol (),
   class_symbol (),
   back_indent (false),
   no_empty_line (false)
{ }

void TVarietyInfo::change_variety (TextOutput & io, string variety_symbol)
{
   if (variety_symbol == class_symbol)
      variety_symbol = "";

   if (variety_symbol != current_symbol && current_symbol != "")
   {
      io.noEmptyLine ();
      io.putCondEol ();
      if (back_indent) io.unindent ();
      io.putLn ("#endif // " + current_symbol);
      if (back_indent) io.indent ();
      if (! no_empty_line) io.emptyLine ();
   }

   if (variety_symbol != current_symbol && variety_symbol != "")
   {
      io.putCondEol ();
      if (back_indent) io.unindent ();
      io.putLn ("#ifdef " + variety_symbol);
      if (back_indent) io.indent ();
   }

   current_symbol = variety_symbol;
}

/* -------------------------- write interface --------------------------- */

void BasicItem::writeIntf (TextOutput & io)
{
   TVarietyInfo variety;

   BasicItem * item = getFirstElem ();
   while (item != NULL)
   {
      variety.change_variety (io, item->variety_symbol);

      item->writeIntf (io);
      item = item->getNextElem ();
   }

   variety.change_variety (io, "");
}

/* ------------------------ write implementation ------------------------- */

void BasicItem::writeImpl (TextOutput & io)
{
   TVarietyInfo variety;

   BasicItem * item = getFirstElem ();
   while (item != NULL)
   {
      variety.change_variety (io, item->variety_symbol);

      item->writeImpl (io);
      item = item->getNextElem ();
   }

   variety.change_variety (io, "");
}

/* ---------------------------- Expression ----------------------------- */

void Expr::writeCode (TextOutput & io)
{
   // if (Comment != "")
   //    io.putLn ("/* " + Comment + " */");

   io.put (code);

   BasicItem * item = getFirstElem ();
   while (item != NULL)
   {
      item->writeCode (io);
      item = item->getNextElem ();
   }
}

/* ----------------------------- Statements ----------------------------- */

#if 0
void TSimpleStat::writeCode (TextOutput & io)
{
   io.putLn (code);
}

void TCompoundStat::writeCode (TextOutput & io)
{
   io.putLn ("{");
   io.incIndent ();

   Stat::writeIntf (io);

   io.decIndent ();
   io.putLn ("}");
}

void TIfStat::writeCode (TextOutput & io)
{
   io.put ("if (");
   io.put (Condition);
   io.put (")");
   io.putEol ();

   if (Then.getFirstElem () == Then.getLastElem () &&
       Then.getFirstElem () != NULL)
   {
      // one statement
      io.incIndent ();
      Then.writeCode (io);
      io.decIndent ();
   }
   else
   {
      // empty or more statements
      io.putLn ("{");
      io.incIndent ();
      Then.writeCode (io);
      io.decIndent ();
      io.putLn ("}");
   }

   if (Else.getFirstElem() != NULL)
   {
      if (Else.getFirstElem () == Else.getLastElem () &&
          Else.getFirstElem ()->isIfStat ())
      {
         io.put ("else "); // continue with nested if on same line
         Else.writeCode (io);
      }
      else if (Else.getFirstElem () == Else.getLastElem ())
      {
         // one statement
         io.putLn ("else");
         io.incIndent ();
         Else.writeCode (io);
         io.decIndent ();
      }
      else
      {
         // more statements
         io.putLn ("else");
         io.putLn ("{");
         io.incIndent ();
         Else.writeCode (io);
         io.decIndent ();
         io.putLn ("}");
      }
   }
}

void TWhileStat::writeCode (TextOutput & io)
{
   io.put ("while (");
   io.put (Condition);
   io.put (")");
   io.putEol ();

   if (Body.getFirstElem () == Body.getLastElem () &&
       Body.getFirstElem () != NULL)
   {
      // one statement
      io.incIndent ();
      Body.writeCode (io);
      io.decIndent ();
   }
   else
   {
      // empty or more statements
      io.putLn ("{");
      io.incIndent ();
      Body.writeCode (io);
      io.decIndent ();
      io.putLn ("}");
   }
}
#endif

#if 0
void ClusterStat::writeCode (TextOutput & io)
{
   assert (innerItem != NULL);
   BasicItem * e = innerItem->getFirstElem ();

   if (e != NULL && e == innerItem->getLastElem ())
   {
      Stat::writeIntf (io);
   }
   else
   {
      io.putLn ("{");
      io.incIndent ();

      Stat::writeIntf (io);

      io.decIndent ();
      io.putLn ("}");
   }
}
#endif

/* ----------------------------- Text Items ----------------------------- */

void TextItem::writeCode (TextOutput & io)
{
   // io.put ("/* TTextItem */");
   io.put (code);
}

void LineItem::writeCode (TextOutput & io)
{
   // io.put ("/* TLineItem */");
   io.putLn (code);
}

void IndentItem::writeCode (TextOutput & io)
{
   // io.put ("/* TIndentItem */");
   io.incIndent ();
}

void UnindentItem::writeCode (TextOutput & io)
{
   // io.put ("/* TUnindentItem */");
   io.decIndent ();
}

void EmptyLineItem::writeCode (TextOutput & io)
{
   // io.put ("/* TEmptyLineItem */");
   io.emptyLine ();
   // io.put ("/* end of TEmptyLineItem */");
}

void NoEmptyLineItem::writeCode (TextOutput & io)
{
   // io.put ("/* TNoEmptyLineItem */");
   io.noEmptyLine ();
}

void LocationItem::writeCode (TextOutput & io)
{
   if (innerItem != NULL)
      innerItem->writeCode (io);
}

/* ------------------------- Simple Declaration ------------------------- */

void SimpleDecl::writeIntf (TextOutput & io)
{
   if (kind == intf)
   {
      if (comment != "")
         io.putLn ("// " + comment);

      writeCode (io);
   }
}

void SimpleDecl::writeImpl (TextOutput & io)
{
   if (kind == impl)
   {
      if (comment != "")
         io.putLn ("// " + comment);

      writeCode (io);
   }
}

/************************** VARIABLE DECLARATION **************************/

void Var::writeIntf (TextOutput & io)
{
   if (comment != "")
      io.putLn ("// " + comment);

   if (a_extern)
      io.put ("extern ");

   if (a_static)
      io.put ("static ");

   io.put (type);
   if (! hasSuffixChar (type, ' '))
      io.put (" ");

   if (precede != "")
   {
      io.put (precede);
      io.put (" ");
   }

   io.put (name);

   if (follow != "")
   {
      io.put (" ");
      io.put (follow);
   }

   if (init != "" && simpleInit)
   {
      io.put (" = ");
      io.put (init);
   }

   io.put (";");
   io.putEol ();
}

bool Var::hasInit ()
{
   return (! a_static);
}

void Var::writeInit (TextOutput & io)
{
   if (! a_static)
   {
      if (init == "")
         init = currentProject (this) -> getConstructorInitValue (type);

      io.put (name + " (" + init + ")");
   }
}

void Var::writeImpl (TextOutput & io)
{
   if (! simpleInit)
      if (a_extern || a_static /* || init != "" */) // !?
      {
         io.put (type);
         if (! hasSuffixChar (type, ' '))
            io.put (" ");

         if (getUpperElem () != NULL)
            getUpperElem () -> writePrefix (io);

         io.put (name);

         if (follow != "")
         {
            io.put (" ");
            io.put (follow);
         }

         if (init != "" && ! simpleInit)
         {
            io.put (" = ");
            io.put (init);
         }

         io.put (";");
         io.putEol ();

         io.emptyLine (); // empty line
      }
}

/************************** PARAMETER DECLARATION *************************/

void ParamDecl::writeIntf (TextOutput & io)
{
   io.put (type);
   if (! hasSuffixChar (type, ' '))
      io.put (" ");
   io.put (name);

   if (init != "")
   {
      io.put (" = ");
      io.put (init);
   }
}

void ParamDecl::writeImpl (TextOutput & io)
{
   io.put (type);
   if (! hasSuffixChar (type, ' '))
      io.put (" ");
   io.put (name);
}

/************************** FUNCTION DECLARATION **************************/

void Function::writeBody (TextOutput & io)
{
   if (a_constructor)
   {
       BasicItem * cls = getUpperElem ();
       assert (cls != NULL);
       cls->writeInitMembers (io);
   }
   else
   {
      if (! a_inline)
         io.putEol (); // finish line
   }

   bool empty = true;
   {
      BasicItem * item = getFirstElem ();
      while (item != NULL && empty)
      {
         empty = item->isEmpty ();
         item = item->getNextElem ();
      }
   }

   if (a_inline)
   {
      io.put (" { ");
   }
   else
   {
      if (empty)
      {
         io.put ("{");
      }
      else
      {
         io.putLn ("{");
         io.noEmptyLine();
         io.incIndent ();
      }
   }

   if (a_inline)
      io.suspendEol ();

   if (! empty)
   {
       BasicItem * item = getFirstElem ();
       while (item != NULL)
       {
          // io.put ("/* writeCode */");
          item->writeCode (io);
          item = item->getNextElem ();
       }
   }

   if (a_inline)
      io.resumeEol ();

   if (a_inline)
   {
      io.putLn (" }"); // space, brace, end of line
   }
   else
   {
      if (empty)
         io.putLn (" }");
      else
      {
         io.putCondEol ();
         io.decIndent ();
         io.noEmptyLine();
         io.putLn ("}");
      }
   }
}

void Function::writeIntf (TextOutput & io)
{
   if (comment != "")
      io.putLn ("// " + comment);

   if (! no_decl)
   {
      if (skip_decl)
         io.putLn ("#if 0");

      if (a_inline && sourceCls () == NULL)
         io.put ("inline ");

      if (a_extern)
         io.put ("extern ");

      if (a_static)
         io.put ("static ");

      if (a_virtual)
         io.put ("virtual ");

      if (a_explicit)
         io.put ("explicit ");

      if (! a_constructor && ! a_destructor)
      {
         if (type == "")
            type = "void";

         io.put (type);
         if (! hasSuffixChar (type, ' '))
            io.put (" ");
      }

      if (precede != "")
      {
         io.put (precede);
         io.put (" ");
      }

      if (a_destructor)
         io.put ("~");

      io.put (name);

      io.put (" (");
      ParamDecl * item = getFirstParam ();
      while (item != NULL)
      {
         item->writeIntf (io);
         item = item->getNextParam ();
         if (item != NULL) io.put (", ");
      }
      io.put (")");

      if (follow != "")
      {
         io.put (" ");
         io.put (follow);
      }

      if (a_abstract)
         io.put (" = 0");

      if (a_inline)
      {
         writeBody (io);
         // NO io.putLn (""); // empty line
      }
      else
      {
         io.put (";");
         io.putEol ();
      }

      if (skip_decl)
         io.putLn ("#endif");
   }
}

void Function::writeImpl (TextOutput & io)
{
   if (! a_inline && ! no_impl)
   {
      if (skip_impl || skip_decl)
         io.putLn ("#if 0");

      if (a_static && sourceCls () == NULL)
         io.put ("static ");

      if (! a_constructor && ! a_destructor)
      {
         if (type == "")
            type = "void";

         io.put (type);
         if (! hasSuffixChar (type, ' '))
            io.put (" ");
      }

      if (precede != "")
      {
         io.put (precede);
         io.put (" ");
      }

      if (getUpperElem () != NULL)
         getUpperElem () -> writePrefix (io);

      if (a_destructor)
         io.put ("~");

      io.put (name);

      io.put (" (");
      BasicItem * item = params->getFirstElem ();
      while (item != NULL)
      {
         item->writeImpl (io);
         item = item->getNextElem ();
         if (item != NULL) io.put (", ");
      }
      io.put (")");

      if (follow != "")
      {
         io.put (" ");
         io.put (follow);
      }

      writeBody (io);

      if (skip_impl || skip_decl)
         io.putLn ("#endif");

      io.emptyLine (); // empty line
   }
}

/******************************* ENUM TYPE ********************************/

void EnumType::writeIntf (TextOutput & io)
{
   if (comment != "")
      io.putLn ("// " + comment);

   if (! no_impl)
   {
      io.put ("enum ");
      io.put (name);
      io.putEol ();

      io.putLn ("{");
      io.incIndent ();

      BasicItem * item = getFirstElem ();
      while (item != NULL)
      {
         item->writeIntf (io);
         item = item->getNextElem ();
         if (item != NULL) io.put (",");
         io.putEol ();
      }

      io.decIndent ();
      io.putLn ("};");
      io.emptyLine (); // empty line
   }
}

/* ---------------------------------------------------------------------- */

void EnumItem::writeIntf (TextOutput & io)
{
   if (comment != "")
      io.putLn ("// " + comment);

   io.put (name);
   if (init != "")
   {
      io.put (" = ");
      io.put (init);
   }
}

/********************************** CLASS *********************************/

void Class::writeIntf (TextOutput & io)
{
   // if (foreign_decl) return; // !?

   io.emptyLine ();

   if (comment != "")
      io.putLn ("// " + comment);

   io.put ("class ");
   io.put (name);
   if (parentClass != NULL || interface != "")
   {
      io.put (" : ");
   }
   if (parentClass != NULL)
   {
      io.put ("public ");
      io.put (parentClass->name);
   }
   if (interface != "")
   {
      if (parentClass != NULL)
      {
         io.put (" , ");
      }
      io.put ("public ");
      io.put (interface);
   }
   io.putEol ();

   io.putLn ("{");
   io.noEmptyLine ();
   io.incIndent ();
   io.incIndent ();

   TAccess acs = NoAccess;
   int grp = min_group;

   TVarietyInfo variety;
   variety.class_symbol = this->variety_symbol;
   variety.back_indent = true;

   BasicItem * item = getFirstElem ();
   while (item != NULL)
   {
      if (item->group == ctor_group && grp == dtor_group)
         grp = ctor_group; // join dectructor and constructor groups

      if (grp != item->group)
      {
         io.emptyLine ();
      }

      variety.change_variety (io, item->variety_symbol);

      if (item->access == NoAccess || item->access == OnlyComment)
      {
         io.decIndent ();
         item->writeIntf (io);
         io.incIndent ();
         acs = NoAccess; // print next access mark
      }
      else
      {
         if (acs != item->access || grp != item->group)
         {
            acs = item->access;

            io.decIndent ();
            if (acs == PrivateAccess)
               io.putLn ("private:");
            else if (acs == ProtectedAccess)
               io.putLn ("protected:");
            if (acs == PublicAccess)
               io.putLn ("public:");
            io.incIndent ();
         }

         item->writeIntf (io);
      }

      grp = item->group;
      item = item->getNextElem ();
   }

   variety.change_variety (io, "");

   io.decIndent ();
   io.decIndent ();

   io.noEmptyLine ();
   io.putLn ("};");
   io.emptyLine (); // empty line
}

/* ---------------------------------------------------------------------- */

void Class::writePrefix (TextOutput & io)
{
   io.put (name);
   io.put ("::");
}

void Class::writeInitMembers (TextOutput & io)
{
   bool any = false;
   io.incIndent ();

   {
       bool any_variety = false;
       BasicItem * item = getFirstElem ();
       while (item != NULL)
       {
          if (item->variety_symbol != "" && item->variety_symbol != this->variety_symbol)
             if (item->hasInit ())
                any_variety = true;
          item = item->getNextElem ();
       }
       if (any_variety && parentClass != NULL)
       {
          io.putLn (" :");
          any = true;
          io.put (parentClass->name + " ()"); // !? without parameters
       }
   }

   TVarietyInfo variety;
   variety.class_symbol = this->variety_symbol;
   variety.no_empty_line = true;

   BasicItem * item = getFirstElem ();
   while (item != NULL)
   {
      if (item->hasInit ())
      {
         variety.change_variety (io, item->variety_symbol);

         if (! any)
            io.putLn (" :");
         else
            io.putLn (",");

         any = true;

         item->writeInit (io);
      }
      item = item->getNextElem ();
   }

   variety.change_variety (io, "");

   io.decIndent ();
   io.putEol (); // finish previous line
}

void Class::writeImpl (TextOutput & io)
{
   // if (foreign_decl) return; // !?

   io.emptyLine ();
   io.putLn ("/* " + name + " */");
   io.emptyLine ();

   BasicItem::writeImpl (io);
}

/********************************** ATTR **********************************/

void Attr::writeIntf (TextOutput & io)
{
   #if 0
   if (print_decl)
   {
      io.put ("attr <");
      io.put (type);
      io.put ("> ");
      io.put (Name);
      io.putLn (";");
   }
   #endif
}

/********************************** LIST **********************************/

void List::writeIntf (TextOutput & io)
{
   #if 0
   if (print_decl)
   {
      io.put ("list <");
      io.put (element);
      io.put ("> ");
      io.put (Name);
      io.putLn (";");
   }
   #endif
}

/********************************** MODULE *********************************/

void Module::writeInterface ()
{
   if (header_name != "")
   {
      TextOutput io;
      io.open (header_name);
      writeIntf (io);
      io.store ();
   }
}

void Module::writeImplementation ()
{
   if (code_name != "")
   {
      TextOutput io;
      io.open (code_name);
      writeImpl (io);
      io.store ();
   }
}

/* ---------------------------------------------------------------------- */

void Module::writeIntf (TextOutput & io)
{
   // if (! imported)
      BasicItem::writeIntf (io);
}

void Module::writeImpl (TextOutput & io)
{
   // if (! imported)
      BasicItem::writeImpl (io);
}

/******************************** ELEMENT *********************************/

// TFactory * element_factory = NULL;

// TFactory * BasicItem::getFactory () { return element_factory; }

BasicItem::~BasicItem ()
{
   if (upperElem != NULL)
      removeElem ();

   removeAllElements ();

}


void BasicItem::linkElem (BasicItem * item, BasicItem * bef, BasicItem * aft)
{
   assert (this != NULL);
   assert (item != NULL);

   assert (item->prevElem == NULL);
   assert (item->nextElem == NULL);
   assert (item->upperElem == NULL);

   BasicItem * tmp = this;
   while (tmp != NULL)
   {
      assert (tmp != item);
      tmp = tmp->upperElem;
   }

   item->prevElem = bef;
   item->nextElem = aft;
   item->upperElem = this;

   if (bef == NULL)
      this->firstElem = item;
   else
      bef->nextElem = item;

   if (aft == NULL)
      this->lastElem = item;
   else
      aft->prevElem = item;
}

void BasicItem::insertFirstElem (BasicItem * item)
{
   assert (this != NULL);
   linkElem (item, NULL, firstElem);
}

void BasicItem::insertLastElem (BasicItem * item)
{
   assert (this != NULL);
   linkElem (item, lastElem, NULL);
}

void BasicItem::insertPrevElem (BasicItem * item)
{
   assert (this != NULL);
   assert (upperElem != NULL);
   upperElem->linkElem (item, prevElem, this);
}

void BasicItem::insertNextElem (BasicItem * item)
{
   assert (this != NULL);
   assert (upperElem != NULL);
   upperElem->linkElem (item, this, nextElem);
}

void BasicItem::removeElem ()
{
   assert (this != NULL);
   assert (upperElem != NULL);

   if (prevElem == NULL)
      upperElem->firstElem = nextElem;
   else
      prevElem->nextElem = nextElem;

   if (nextElem == NULL)
      upperElem->lastElem = prevElem;
   else
      nextElem->prevElem = prevElem;

   prevElem = NULL;
   nextElem = NULL;
   upperElem = NULL;
}

void BasicItem::removeAllElements ()
{
   BasicItem * p = firstElem;
   while (p != NULL)
   {
      BasicItem * t = p;
      p = p->nextElem;
      t->removeElem ();
      delete t;
   }
   firstElem = NULL;
   lastElem = NULL;
}

/* ---------------------------------------------------------------------- */

void BasicItem::sortItems ()
{
   const int num_groups = max_group - min_group + 1;
   BasicItem * start [num_groups]; // table of empty lists
   BasicItem * stop [num_groups]; // table of empty lists
   for (int inx = 0; inx < num_groups; inx++)
   {
       start [inx] = NULL;
       stop [inx] = NULL;
   }

   // store items into table
   BasicItem * item = getFirstElem ();
   while (item != NULL)
   {
      // group number
      int grp = item->group;
      if (grp < min_group || grp > max_group)
         grp = min_group;

      if (grp == 0)
         grp = norm_group; // change zero to norm_group

      item->group = grp; // store modified group number

      int inx = grp - min_group;

      BasicItem * nxt = item->getNextElem ();

      // store section into table
      item->prevElem = stop [inx];
      item->nextElem = NULL;
      // do not change uppperElem

      if (start [inx] == NULL)
         start [inx] = item;

      if (stop [inx] != NULL)
         stop [inx]->nextElem = item;

      stop [inx] = item;

      item = nxt;
   }

   // clear original list
   firstElem = NULL;
   lastElem = NULL;

   // join lists from table
   for (int inx = 0; inx < num_groups; inx++)
   {
      BasicItem * item = start [inx];
      if (item != NULL)
      {
         if (lastElem != NULL)
            lastElem->nextElem = item;

         item->prevElem = lastElem;

         if (firstElem == NULL)
            firstElem = item;

         lastElem = stop [inx];
      }
   }
}

/* ---------------------------------------------------------------------- */

BasicItem * BasicItem::searchElement (string id)
{
   BasicItem * result = NULL;
   if (id != "")
   {
      result = firstElem;
      while (result != NULL && result->name != id)
      {
         result = result->nextElem;
      }
   }
   return result;
}

/****************************** ELEMENT TREE ******************************/

void BasicItem::addElem (BasicItem * item)
{
   insertLastElem (item);
}

/* ---------------------------------------------------------------------- */

#if 0
void BasicItem::prepare ()
{
}
#endif

/* ---------------------------------------------------------------------- */

#define RECURSIVE(recursiveName, name) \
   void BasicItem::recursiveName () \
   { \
      assert (this != NULL); \
      name (); \
      /* if (! ignore_subelements) */ \
      { \
         BasicItem * item = getFirstElem (); \
         while (item != NULL) \
         { \
            item->recursiveName (); \
            item = item->getNextElem (); \
         } \
      } \
   }

// RECURSIVE (recursivePrepare, prepare)

// RECURSIVE (recursiveBasicProg, basicProg)
RECURSIVE (recursiveProg, prog)
// RECURSIVE (recursiveUpdateProg, updateProg)
RECURSIVE (recursiveCompleteProg, completeProg)

// RECURSIVE (recursiveWriteSource, writeSource)

/*
   void BasicItem::recursiveProg ()
   {
      assert (this != NULL);
      // info ("recursiveProg " + getInfoName ());
      prog ();
      if (! ignore_subelements)
      {
         BasicItem * item = getFirstElem ();
         while (item != NULL)
         {
            // info ("before recursiveProg " + item->getInfoName ());
            item->recursiveProg ();
            // info ("after recursiveProg " + item->getInfoName ());
            item = item->getNextElem ();
         }
      }
   }
*/

/* ---------------------------------------------------------------------- */

void BasicItem::compile ()
{
   // recursivePrepare ();

   // recursiveBasicProg ();
   recursiveProg ();
   // recursiveUpdateProg ();

   recursiveCompleteProg (); // %%
}

/******************************** ELEMENT *********************************/

BasicItem::BasicItem () :
   name (),
   comment (),
   access (PublicAccess),
   group (0),

   firstElem (NULL),
   lastElem (NULL),
   prevElem (NULL),
   nextElem (NULL),
   upperElem (NULL),

   origFileName (),
   origLine (0),
   origColumn (0),

   startLine (0),
   startColumn (0),
   stopLine (0),
   stopColumn (0),

   // imported (false),
   // ignore_subelements (false),

   // add_comment_before_forward_decl (),
   // add_space_after_forward_decl (false),

   variety_symbol ()
{
}

/********************************* PROJECT *********************************/

Project::Project () :
   inp_name (),
   header_name (),
   code_name (),

   // desc_header_name (),
   // desc_code_name (),

   output_directory (),

   // only_makefile (false),
   // compile_one_module (false),
   // compile_project (false),

   // count_alternatives (false),
   // list_alternatives (false),

   // select_alternative (false),
   // selected_alternative (0),

   input (),
   // symbols (input.symbols),
   variables (),

   type_table (),
   init_table (),
   warning_table ()
{
}

/********************************** MODULE *********************************/

Module::Module () :
   automatic_namespace (false),
   module_namespace (),

   // export_symbols (false),
   // export_symbols_to_impl (false),

   // only_header (false),
   // generate_cpp (false),

   source_file_name (),
   header_name (),
   code_name (),

   // desc_header_name (),
   // desc_code_name (),

   // no_class_modif (false),
   // only_variables (false),

   // keep_methods (false),
   //experimental (false),

   // generate_components (false),
   // factory_list (false),

   init_func (NULL)
   // fact_point (NULL)
{
}

/******************************* ENUM TYPE ********************************/

EnumType::EnumType () :
   no_impl (false)
{ }

/******************************* ENUM ITEM ********************************/

EnumItem::EnumItem () :
   init ()
{ }

/********************************** CLASS *********************************/

Class::Class () :
   parentClass (NULL),
   interface (),
   // no_automatic_constructor (false),
   // auxiliary_constructor (false),
   // virtual_base (false),
   // virtual_destructor (false),
   no_component (false),
   // no_forward (false),
   // foreign_decl (false),

   // Tooltip (),
   // ImageName (),
   // SelectedImageName (),
   // PageName (),
   // OnlyImage (false),
   // Alias (),
   // AliasGroup (),
   // TypeAttr (),
   nameAttr (),
   // FromAttr (),

   #if 1
   prevClass (NULL),
   nextClass (NULL),
   env (NULL),
   from (NULL),
   identifier_dict (),
   method_dict (),
   param_count (0),
   note_count (0),
   custom_produce (false),
   custom_no_produce (false),
   custom_subst (false),
   custom_list_subst (false),
   custom_private (false),
   #endif

   init_func (NULL),
   cleanup_func (NULL),
   component_link (NULL),
   component_remove (NULL),
   // no_description (false),
   // read_access (PrivateAccess), // %%

   local_conv (false),
   conv_dict (),
   allocated (false),

   cls_tag_name (),
   cls_tag_value (),
   one_tag_value (false),
   firstTag (NULL),
   lastTag (NULL),

   firstSubClass (NULL),
   lastSubClass (NULL),
   prevSubClass (NULL),
   nextSubClass (NULL)

{
}

Class::~Class ()
{
   #if 1
   if (env != NULL)
      removeClass ();
   #endif

   ClassTag * item = firstTag;
   while (item != NULL)
   {
       ClassTag * next = item->nextTag;
       delete item;
       item = next;
   }
   firstTag = NULL;
   lastTag =  NULL;
}

/******************************* CLASS TAG ********************************/

ClassTag::ClassTag () :
   name (),
   prevTag (NULL),
   nextTag (NULL)
{ }

/********************************** ATTR **********************************/

Attr::Attr () :
   type (),
   init (),
   only_variable (false),
   // no_comment (false),
   // no_variable (false),
   // no_compare (false),
   // protected_variable (false),
   // public_variable (false),
   // no_get_method (false),
   // no_set_method (false),
   // no_get_impl (false),
   // no_set_impl (false),
   // empty_get_impl (false),
   // empty_set_impl (false),
   // virtual_get (false),
   // virtual_set (false),
   // abstract_get (false),
   // abstract_set (false),
   // no_inline_get (false),
   // inline_set (false),
   // field_variable (false),

   // print_decl (false),

   field_id (),
   get_id (),
   set_id (),

   get_func (NULL),
   set_func (NULL),

   get_point (NULL),
   set_point (NULL),

   // compare_flag_name (),
   // compare_flag_value (),

   browser_tree (false),

   source_cls (NULL),
   following_item (NULL)

{
}

/********************************** LIST **********************************/

List::List () :

   element (),
   prefix (),
   suffix1 (),
   suffix2 (),
   get (),
   first (),
   last (),
   prev (),
   next (),
   up (),
   insertFirst (),
   insertLast (),
   insertBefore (),
   insertAfter (),
   link (),
   remove (),
   removeAll (),

   // virtual_link (false),
   // virtual_remove (false),
   public_variables (false),
   // no_release (false),

   // attach_notification (),
   // detach_notification (),

   // insert_notification (),
   // remove_notification (),

   // restricted (false),
   // combined (false),
   // component_list (false),
   // print_decl (false),

   first_id (),
   last_id (),
   prev_id (),
   next_id (),
   up_id (),
   get_first_id (),
   get_last_id (),
   get_prev_id (),
   get_next_id (),
   get_up_id (),
   ins_first_id (),
   ins_last_id (),
   ins_before_id (),
   ins_after_id (),
   link_id (),
   remove_id (),
   remove_all_id (),

   first_var (NULL),
   last_var (NULL),
   prev_var (NULL),
   next_var (NULL),
   up_var (NULL),
   get_first_func (NULL),
   get_last_func (NULL),
   get_prev_func (NULL),
   get_next_func (NULL),
   get_up_func (NULL),
   ins_first_func (NULL),
   ins_last_func (NULL),
   ins_before_func (NULL),
   ins_after_func (NULL),
   link_func (NULL),
   remove_func (NULL),
   remove_all_func (NULL),

   check_point (NULL),
   ins_point (NULL),
   rem_point (NULL),
   final_rem_point (NULL),

   source_cls (NULL),
   element_cls (NULL),

   following_item (NULL)
{
}

/************************** VARIABLE DECLARATION **************************/

Var::Var () :
   type (),
   precede (),
   follow (),
   init (),

   a_static (false),
   a_extern (false),

   simpleInit (false)
{
}


/************************** FUNCTION DECLARATION **************************/

Function::Function () :
   type (),
   precede (),
   params (new ParamList),
   follow (),
   a_constructor (false),
   a_destructor (false),
   a_signal (false),
   a_slot (false),
   a_inline (false),
   a_static (false),
   a_extern (false),
   a_virtual (false),
   a_explicit (false),
   // a_override (false),
   // a_overload (false),
   a_abstract (false),
   no_decl (false),
   no_impl (false),
   skip_decl (false),
   skip_impl (false),
   // basic_method (false),
   modif_point (this), // %%
   source_cls (NULL)
{
}

/************************** PARAMETER DECLARATION *************************/

ParamDecl::ParamDecl () :
   type (),
   init ()
   // user_name ()
{
}

/****************************** TYPE INFO *********************************/

#if 0
TypeInfo::TypeInfo () :
   kind (bool_type)
{
}
#endif

/********************************** STYLE *********************************/

#if 0
TStyler::TStyler () :
   element ()
{
}
#endif

CLOSE_NAMESPACE
