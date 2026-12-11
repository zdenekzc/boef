
/* gram_code.h */

#ifndef __PROG_GRAM_CODE_H__
#define __PROG_GRAM_CODE_H__

#include "std.h"
#include "envio.h"
#include "collection.h"
#include "dictionary.h"

OPEN_NAMESPACE

/* ---------------------------------------------------------------------- */

class Project;
class Module;
class EnumType;
class EnumItem;
class Class;
class ClassTag;
class Attr;
class List;
class Expr;
class ExprList;
class Stat;
class StatList;
class ParamDecl;
class ParamList;
class SimpleDecl;
class Var;
class Function;

class GramEnv;

/* ---------------------------------------------------------------------- */

enum TAccess
{
   NoAccess,
   PrivateAccess,
   ProtectedAccess,
   PublicAccess,
   OnlyComment
};

/* ---------------------------------------------------------------------- */

/* groups */

const int title_group = 1;
const int open_condition_group = 2;
const int include_group = 3;
const int using_group = 4;
const int symbol_group = 5;
const int open_namespace_group = 6;

const int class_forward_group = 7;
const int enum_group = 8;
const int type_alias_group = 9;
const int extension_group = 10;

const int attr_group = 12;
const int field_group = 14;
const int list_group = 15;
// const int component_group = 16;
// const int component_insert_group = 17;
// const int super_group = 18;

#if 0
const int view_group = 20;
const int view_type_group = 21;
const int view_changed_flags_group = 22;
const int view_updated_flags_group = 23;
const int view_connected_flags_group = 24;
const int view_modified_group = 25;
const int view_ready_group = 26;
const int signal_group = 27;
const int slot_group = 28;
const int alias_group = 29;
#endif

const int gram_public_group = 30;
const int gram_private_group = 31;
   // gram_public_group <= gram_private_group
   // important when public_header == ""

const int gram_set_group = 32;
const int gram_location_group = 33;
const int gram_conv_group = 34;
const int gram_code_group = 35;
const int gram_tree_group = 36;
const int gram_tree2_group = 37;
const int gram_send_group = 38;
const int gram_parse_group = 39;

const int gram_syntactic_predicate_group = 40;
const int gram_semantic_predicate_group = 41;
const int gram_execute_group = 42;
const int gram_keyword_group = 43;
const int gram_primitive_group = 44;
const int gram_lexer_group = 45;
const int gram_interface_group = 46;
const int gram_enum_conv_group = 47;
const int gram_tag_group = 48;

// const int gram_binary_group = 46;
// const int gram_extension_group = 47;

const int follow_group = 48;

// const int callback_group = 49;

const int misc_group = 50; // 10 groups

const int norm_group = 61; // other generated declarations
const int user_group = 62; // user declarations

// const int rpc_decl_group = 63;
// const int export_conv_group = 64;
// const int export_decl_group = 65;
// const int export_group = 66; // export_group should be greater than user_group

const int dtor_group = 67;
const int ctor_group = 68;
const int friend_group = 69;
// const int factory_group = 70;

// const int check_group = 71;

const int init_module_group = 72;

const int close_namespace_group = 73;
const int close_condition_group = 74;

const int min_group = 0;
const int max_group = 74;

/* ---------------------------------------------------------------------- */

class BasicItem
{
   public:
      string name;
      string comment;
      TAccess access;
      signed char group;

   // list of elements
   private:
      BasicItem * firstElem;
      BasicItem * lastElem;
      BasicItem * prevElem;
      BasicItem * nextElem;
      BasicItem * upperElem;

   protected:
      virtual void linkElem (BasicItem * item, BasicItem * bef, BasicItem * aft);

   public:
      BasicItem * getFirstElem () { return firstElem; }
      BasicItem * getLastElem () { return lastElem; }
      BasicItem * getPrevElem () { return prevElem; }
      BasicItem * getNextElem () { return nextElem; }
      BasicItem * getUpperElem () { return upperElem; }

      void insertFirstElem (BasicItem * item);
      void insertLastElem (BasicItem * item);
      void insertPrevElem (BasicItem * item);
      void insertNextElem (BasicItem * item);

      virtual void removeElem (); // virtual is neccessary
      void removeAllElements ();

   public:
      // type info
      virtual string getTypeName () { return "BasicItem"; }

   public:
      void add (BasicItem * item) { insertLastElem (item); }
      BasicItem * searchElement (string id);

   public:
      void sortItems ();

   public:
      void put (string txt);
      void putLn (string txt);

      void emptyLine ();
      void noEmptyLine ();

      void indent ();
      void unindent ();

      void incIndent () { indent (); }
      void decIndent () { unindent (); }

   public:
      void location (StatList * & place);
      void addStatList (StatList * list);

   public:
      virtual bool isEmpty () { return false; }
      virtual bool isIfStat () { return false; }

      virtual void writePrefix (TextOutput & io) { }

      virtual bool hasInit () { return false; }
      virtual void writeInit (TextOutput & io) { }
      virtual void writeInitMembers (TextOutput & io) { }

      virtual void writeCode (TextOutput & io);
      virtual void writeIntf (TextOutput & io);
      virtual void writeImpl (TextOutput & io);

   public:
      virtual Project * toProject () { return NULL; }
      virtual Module * toModule () { return NULL; }
      virtual Class * toClass () { return NULL; }
      virtual EnumType * toEnumType () { return NULL; }
      virtual EnumItem * toEnumItem () { return NULL; }
      virtual Attr * toAttr () { return NULL; }
      virtual List * toList () { return NULL; }
      virtual ParamDecl * toParamDecl () { return NULL; }
      virtual SimpleDecl * toSimpleDecl () { return NULL; }
      virtual Var * toVar () { return NULL; }
      virtual Function * toFunc () { return NULL; }

   public:

      // elements

      void addElem (BasicItem * item);

      string origFileName; // !?
      int origLine;
      int origColumn;

      int startLine;
      int startColumn;

      int stopLine;
      int stopColumn;

      // bool imported;
      // bool ignore_subelements; // used in TMacro

      // %%
      // string add_comment_before_forward_decl;
      // bool add_space_after_forward_decl;

      // %%
      string variety_symbol; // conditional symbol for this declaration

      void setOrigin (EnvInput & io);
      void setStart (EnvInput & io);
      void setStop (EnvInput & io);

      virtual void initialize () { }

      // write program

      // virtual void prepare ();  // convert some fields
      // virtual void basicProg () { }
      virtual void prog () { }
      // virtual void updateProg () { }
      virtual void completeProg () { }
      // virtual void writeSource () { }

      // void recursivePrepare ();
      // void recursiveBasicProg ();
      void recursiveProg ();
      // void recursiveUpdateProg ();
      void recursiveCompleteProg ();
      // void recursiveWriteSource ();

      void compile ();

   public:
      BasicItem ();
      virtual ~ BasicItem ();
};

/* ---------------------------------------------------------------------- */

typedef BasicItem ProgItem; // !?

/* ---------------------------------------------------------------------- */

enum TDeclKind
{
   intf,
   impl
};

enum TypeKind { bool_type,
                enum_type,
                int_type,
                float_type,
                string_type,
                class_type,
                pointer_type,
                bitset_type, // bit set stored as integer
                unknown_type };

/* konkretni tridy misto sablon Dictionary, Collection */


/* ---------------------------------------------------------------------- */

class Project : public BasicItem
{
   public:
      string inp_name;    // input file name
      string header_name; // output header file name
      string code_name;   // output code file name

      // string desc_header_name; // output description header file name
      // string desc_code_name;   // output description code file name

      string output_directory;

      // bool only_makefile; // generate only Makefile or Makefile.am, configure.in, autoinit, autoclean and .kdevprj

      // bool compile_one_module;
      // bool compile_project;

      // bool count_alternatives;
      // bool list_alternatives;

      // bool select_alternative;
      // int  selected_alternative;

   public:
      EnvInput input;
      // TCondSymbols & symbols;
      EnvVariables variables;

   public:
      bool isDefinedSymbol (string name) { return input.symbols.isDefinedSymbol (name); }
      void defineSymbolWithParams (string name, string params, string value) { input.symbols.defineSymbolWithParams (name, params, value); }
      void defineSymbol (string name, string value) { input.symbols.defineSymbol (name, value); }
      void undefineSymbol (string name) { input.symbols.undefineSymbol (name); }

      void addVariable (string name, string value) { variables.addVariable (name, value); }
      string recallVariable (string name) { return variables.recallVariable (name); }

   public:
      Module * searchModule (string id);
      Module * findModule (string id);
      Module * getFirstModule ();

   // types and init values
   private:
      Dictionary <string, TypeKind> type_table;
      StringDictionary init_table;
      StringCollection warning_table;

      typedef BasicItem TType;
      void getTypeSpec (string type, TypeKind & kind, TType * & spec);
      string initValue (string type, bool construct);

   public:
      // TypeKind GetTypeKind  (string type); // type classification
      string    getInitValue (string type); // C++ initialization value
      string    getConstructorInitValue (string type); // C++ initialization used in constructor
      // string    GetProgramValue (string type, string value); // convert value to C++ constant

      void      storeTypeKind (string type, TypeKind kind);
      void      storeInitValue (string type, string value);

   public:
      Project ();
      virtual ~ Project () { }
      virtual Project * toProject () { return this; }
      virtual string getTypeName () { return "Project"; }
};

/* ---------------------------------------------------------------------- */

class Module : public BasicItem
{
   public:
      bool   automatic_namespace; // use OPEN_NAMESPACE / CLOSE_NAMESPACE
      string module_namespace;

      // bool export_symbols; // duplicate symbol definitions in header file
      // bool export_symbols_to_impl; // duplicate symbol definitions in implementation file

      // bool only_header; // create only header file (used in comp1/compile.cc)
      // bool generate_cpp; // create minimal .cpp file // !? not implemented

      string source_file_name; // source file name is used only for comment
      string header_name; // output file name for generated header
      string code_name; // output file name for generated implementation

      // string desc_header_name; // output description header file name
      // string desc_code_name;   // output description code file name

      // bool no_class_modif; // do not add constructors and forward class declarattions, only for splitted headers (used in gram/process.cc)
      // bool only_variables; // set only_variable for all attributes

      // bool keep_methods; // keep method implementations in class declarations
      // bool experimental; // experimental components

      // bool generate_components; // set generate_component for all classes
      // bool factory_list; // create function <module name>_factories

      string conv_func_prefix;
      string conv_func_remove;
      string conv_func_name (string type);

      // string tag_prefix;
      // string tag_remove;
      // string tag_suffix;

   private:
      Function * init_func;
      // StatList * fact_point;

   public:
      Function * getModuleInit ();
      void addFactoryToInitList (string id, string cond_symbol);

   public:
      EnumType * searchEnum (string id);
      EnumType * findEnum (string id);
      EnumType * getFirstEnum ();

      Class * searchClass (string id);
      Class * findClass (string id);
      Class * seekClass (string id);
      Class * lookupClass (string name);
      Class * getFirstClass ();

      Module * getNextModule ();

   public:
      SimpleDecl * addSimpleDecl (TDeclKind kind, string code, int group);
      void defineSymbol (TDeclKind kind, string id, int group);

   public:
      void includeFile (TDeclKind kind, string file_name);
      void includeSysFile (TDeclKind kind, string file_name);
      void Using (TDeclKind kind, string object_name);
      void UsingNamespace (TDeclKind kind, string namespace_name);

   public:
      ProgItem * declSect (TDeclKind kind) { return this; }

   public:
      void define_conversion (Class * target, Class * source);

   public:
      void define_tag (Class * target_class, string name, string value);
   private:
      void add_constant (string name, EnumType * type, string value);
      void reorder_tag_value (string name, EnumType * type, BasicItem & container);
      void reorder_tag_values (Class * base_cls, Class * cls, EnumType * type, BasicItem & container);
      void reorder_tag (Class * base_cls, EnumType * type);
   public:
      void reorder_tags ();

   public:
      void reorder_classes ();

   private:
      void addInfo (TDeclKind kind);
      void addCondition ();
      void addNamespaces (TDeclKind kind);
      void addClasses ();
      void addConstructors ();
      void addComments ();

   public:
      virtual void prog ();
      virtual void completeProg ();
      virtual void writeIntf (TextOutput & io);
      virtual void writeImpl (TextOutput & io);

   public:
      void writeInterface ();
      void writeImplementation ();

   public:
      Module ();
      virtual ~Module () { }
      virtual Module * toModule () { return this; }
      virtual string getTypeName () { return "Module"; }
};

/* ---------------------------------------------------------------------- */

class EnumType : public BasicItem
{
   public:
      bool no_impl;

   public:
      EnumItem * getFirstItem ();

   public:
      virtual bool isBitSetType () { return false; }

   public:
      virtual void prog ();
      virtual void writeIntf (TextOutput & io);

   public:
      EnumType ();
      virtual ~ EnumType () { }
      virtual EnumType * toEnumType () { return this; }
      virtual string getTypeName () { return "EnumType"; }
};

class EnumItem : public BasicItem
{
   public:
      string init;

   public:
      EnumItem * getNextItem ();

   public:
      virtual void writeIntf (TextOutput & io);

   public:
      EnumItem ();
      virtual ~ EnumItem () { }
      virtual EnumItem * toEnumItem () { return this; }
      virtual string getTypeName () { return "EnumItem"; }
};

/* ---------------------------------------------------------------------- */

class Class : public BasicItem
{
   private:
      Class * parentClass;
   public:
      string interface; // !?

   public:
      // bool no_automatic_constructor; // do not generate default constructor
      // bool auxiliary_constructor; // add protected constructor for base class initialization

      // bool virtual_base;
      // bool virtual_destructor;

   public:
      bool no_component; // prevent component generation for component desctriptions
      // bool no_forward; // forward class declaration is not necessary
      // bool foreign_decl; // class declared in another module

   public:
      // string Tooltip;
      // string ImageName;
      // string SelectedImageName;
      // string PageName;
      // bool   OnlyImage;

      // string Alias;
      // string AliasGroup;

      // string TypeAttr;
      string nameAttr;
      // string FromAttr;

   // class list
   private:
      Class * prevClass;
      Class * nextClass;
      GramEnv * env;
   public:
      Class * getPrevClass () { return prevClass; }
      Class * getNextClass () { return nextClass; }
      GramEnv * getEnv () { return env; }
      void insertPrevClass (Class * item);
      void insertNextClass (Class * item);
      void removeClass ();

   public:
      // NO string name;
      Class * from; // pointer to parent class

      bool is_derived_from (Class * type);
      string enum_field_type (string field) { return name + "_" + field; }

   public:
      // Attr * lookup_attr (string id);
      // List * find_list (string id);

   public:
      StringCollection identifier_dict; // fields with <identifier> mark

   public:
      StringCollection method_dict;

   public:
      int param_count;

   public:
      int note_count; // number of variables for comments

      bool custom_produce;      // true => user defined produce method
      bool custom_no_produce;   // true => without produce_attributes, produce_sequence
      bool custom_subst;        // true => user defined find_subst and produce_subst methods
      bool custom_list_subst;   // true => user defined produce_list_subst method
      bool custom_private;      // true => place class declaration into private header file

   private:
      Function * init_func;
      Function * cleanup_func;

   public:
      Function * component_link; // linkElem method
      Function * component_remove; // removeElem method

   public:
      // bool no_description; // prevent description generation for desctription classes

   private:
      // TAccess read_access; // access modifier for ReadSubitem

   public:
      Class * getParentClass () { return parentClass; }

   public:
      Attr * searchAttr (string id);
      Attr * findAttr (string id);
      Attr * seekAttr (string id);
      Attr * lookupAttr (string id);
      Attr * getFirstAttr ();

      List * searchList (string id);
      List * findList (string id);
      List * seekList (string id);
      List * lookupList (string id);
      List * getFirstList ();

      Function * searchFunc (string id);
      // Function * getFirstSignal ();
      // Function * getFirstSlot ();

      // Class * getNextClass ();

   public:
      Function * getInit (); // create default constructor
      Function * getCleanup (); // create destructor

   public:
      void addVirtualBaseClass (string interface) { }

   public:
      void addComments ();
      SimpleDecl * addSimpleDecl (TDeclKind kind, string code, int group);

   public:
      bool local_conv; // local conversion: conversion to this class
      Dictionary <Class *, bool> conv_dict;

      bool allocated; // temporary variable for reorder_clases ()

      // class tag
      string cls_tag_name;
      string cls_tag_value;
      bool one_tag_value;
      string findTagName ();

      // sub tags
      ClassTag * firstTag;
      ClassTag * lastTag;
      void insertTag (ClassTag * item);

      // sub classes
      Class * firstSubClass;
      Class * lastSubClass;
      Class * prevSubClass;
      Class * nextSubClass;
      void insertSubClass (Class * item);

   public:
      void readMember (EnvInput & io, TAccess & acs, int grp = 0);

      virtual void writePrefix (TextOutput & io);
      virtual void writeInitMembers (TextOutput & io);

      virtual void prog ();
      virtual void completeProg ();
      virtual void writeIntf (TextOutput & io);
      virtual void writeImpl (TextOutput & io);

   public:
      Class ();
      virtual ~ Class ();

      virtual Class * toClass () { return this; }
      virtual string getTypeName () { return "Class"; }

      friend class GramEnv;
};

/* ---------------------------------------------------------------------- */

class ClassTag
{
   public:
      string name;
      ClassTag * prevTag;
      ClassTag * nextTag;
      ClassTag ();
};

/* ---------------------------------------------------------------------- */

class Attr : public BasicItem
{
   public:
      string type;
      string init;

      bool only_variable; // do not declare get and set methods
      // bool no_comment; // no comment before variable declaration

      // bool no_variable; // do not declare data member
      // bool no_compare;  // do not compare new and old value

      // bool protected_variable; // protected, not private data member
      // bool public_variable; // public, not private data member

      // bool no_get_method; // do not generate get method
      // bool no_set_method; // do not generate set method

      // bool no_get_impl; // do not implement get method
      // bool no_set_impl; // do not implement set method

      // bool empty_get_impl; // empty get method implementation
      // bool empty_set_impl; // empty set method implementation

      // bool virtual_get; // virtual get method
      // bool virtual_set; // virtual set method

      // bool abstract_get; // abstract get method
      // bool abstract_set; // abstract set method

      // bool no_inline_get; // do not inline get method
      // bool inline_set; // inline set method

      // bool field_variable; // field variable is necessary

      // bool print_decl; // !?

   // identifiers
   public:
      string field_id;
      string get_id;
      string set_id;

   // functions
   public:
      // Function * field_func; // variable (NULL if no_variable == true)
      Function * get_func;
      Function * set_func;

      StatList * get_point; // location in get method
      StatList * set_point; // location in set or update method

   public:
      // flag used before comparing old and new value in 'set' method
      // string compare_flag_name;  // flag variable identifier
      // string compare_flag_value; // bit number identifier

      bool browser_tree; // show field in browser tree

   private:
      Class * source_cls; // cached value

   public:
      Class * sourceCls ();

   public:
      string attrType () { return type; }
      // TypeKind AttrKind ();
      string varietyKey () { return variety_symbol; } ; // variety_symbol (if different from class variety symbol)

   public:
      string getFunc () { return "get" + name; }
      string setFunc () { return "set" + name; }

   public:
      Attr * getNextAttr ();

   private:
      BasicItem * following_item;
   public:
      void add_following (BasicItem * item);

   public:
      virtual void prog ();
      virtual void writeIntf (TextOutput & io);

   public:
      Attr ();
      virtual ~ Attr () { }
      virtual Attr * toAttr () { return this; }
      virtual string getTypeName () { return "Attr"; }
};

/* ---------------------------------------------------------------------- */

class List : public BasicItem
{
   public:
      string element;

   public:
      string prefix;
      string suffix1;
      string suffix2;

   public:
      string get;

   public:
      string first;
      string last;
      string prev;
      string next;
      string up;

   public:
      string insertFirst;
      string insertLast;
      string insertBefore;
      string insertAfter;

      string link;

      string remove;
      string removeAll;

   public:
      // bool virtual_link;     // true => virtual link method
      // bool virtual_remove;   // true => virtual remove method

      bool public_variables; // public, not private data member
      // bool no_release;       // true => removeAll does not delete subitems (only unlink subitems)

      // string attach_notification; // notify container
      // string detach_notification;

      // string insert_notification; // notify item
      // string remove_notification;

      // bool restricted; // true => no first, last field
      // bool combined;   // true => no insertBefore, insertAfter, remove method
      // bool component_list; // combined with list of BasicItem(s)

      // bool print_decl;

   // identifiers
   public:
      string first_id;
      string last_id;
      string prev_id;
      string next_id;
      string up_id;

      string get_first_id;
      string get_last_id;
      string get_prev_id;
      string get_next_id;
      string get_up_id;

      string ins_first_id;
      string ins_last_id;
      string ins_before_id;
      string ins_after_id;
      string link_id;
      string remove_id;
      string remove_all_id;

   // variables and functions
   public:
      Var * first_var;
      Var * last_var;
      Var * prev_var;
      Var * next_var;
      Var * up_var;

      Function * get_first_func;
      Function * get_last_func;
      Function * get_prev_func;
      Function * get_next_func;
      Function * get_up_func;

      Function * ins_first_func;
      Function * ins_last_func;
      Function * ins_before_func;
      Function * ins_after_func;
      Function * link_func;
      Function * remove_func;
      Function * remove_all_func;

   public:
      StatList * check_point;

      StatList * ins_point;
      StatList * rem_point;
      StatList * final_rem_point;

   // private:
   public:
      Class * source_cls; // cached value
      Class * element_cls; // cached value

   public:
      Class * sourceCls ();
      Class * elementCls ();

   private:
      BasicItem * following_item;

   public:
      void add_following (BasicItem * item);
      void add_element (BasicItem * item);

   public:
      List * getNextList ();

   public:
     string getTypeAsString () { return element; } // !?

   public:
      virtual void SetNames ();

   private:
      void field (Class * cls, string result_type, string field_name, Var * & prod);
      void getFunc (Class * cls, string result_type, string func_name, string field_name, Function * & prod);
      void linkMethod ();
      void insertMethods ();
      void removeMethods ();

      void componentLinkMethod ();
      void componentRemoveMethod ();
      void componentInsertMethods ();

   public:
      virtual void prog ();
      virtual void writeIntf (TextOutput & io);

   public:
      List ();
      virtual ~ List () { }
      virtual List * toList () { return this; }
      virtual string getTypeName () { return "List"; }
};

/* ---------------------------------------------------------------------- */

class Expr : public BasicItem
{
   public:
      string code;

   public:
      virtual void writeCode (TextOutput & io);

   public:
      Expr () { }
      virtual ~ Expr () { }
      virtual string getTypeName () { return "Expr"; }
};

class ExprList : public BasicItem
{
   public:
      ExprList () { }
      virtual ~ ExprList () { }
      virtual string getTypeName () { return "ExprList"; }
};

/* ---------------------------------------------------------------------- */

class Stat : public BasicItem
{
   public:
      Stat () { }
      virtual ~ Stat () { }
      virtual string getTypeName () { return "Stat"; }
};

class StatList : public BasicItem
{
   public:
      StatList () { }
      virtual ~ StatList () { }
      virtual string getTypeName () { return "StatList"; }
};

/* ---------------------------------------------------------------------- */

#if 0
class ClusterStat : public Stat
{
   public:
      BasicItem * innerItem;

   public:
      virtual void writeCode (TextOutput & io);

   public:
      ClusterStat (StatList * list) { assert (list != NULL); innerItem = list; }
      virtual ~ ClusterStat () { }
      virtual string getTypeName () { return "ClusterStat"; }
};
#endif

/* ---------------------------------------------------------------------- */

class TextItem : public BasicItem
{
   public:
      string code;

   public:
      virtual void writeCode (TextOutput & io);
      virtual void writeElement (EnvOutput & io) { io.put (code); }

   public:
      TextItem () { }
      virtual ~ TextItem () { }
      virtual string getTypeName () { return "TextItem"; }
};

class LineItem : public BasicItem
{
   public:
      string code;

   public:
      virtual void writeCode (TextOutput & io);
      virtual void writeElement (EnvOutput & io) { io.putLn (code); }

   public:
      LineItem () { }
      virtual ~ LineItem () { }
      virtual string getTypeName () { return "LineItem"; }
};

class IndentItem : public BasicItem
{
   public:
      virtual void writeCode (TextOutput & io);
      virtual bool isEmpty () { return true; }

   public:
      IndentItem () { }
      virtual ~ IndentItem () { }
      virtual string getTypeName () { return "IndentItem"; }
};

class UnindentItem : public BasicItem
{
   public:
      virtual void writeCode (TextOutput & io);
      virtual bool isEmpty () { return true; }

   public:
      UnindentItem () { }
      virtual ~ UnindentItem () { }
      virtual string getTypeName () { return "UnindentItem"; }
};

class EmptyLineItem : public BasicItem
{
   public:
      virtual void writeCode (TextOutput & io);
      virtual bool isEmpty () { return true; }

   public:
      EmptyLineItem () { }
      virtual ~ EmptyLineItem () { }
      virtual string getTypeName () { return "EmptyLineItem"; }
};

class NoEmptyLineItem : public BasicItem
{
   public:
      virtual void writeCode (TextOutput & io);
      virtual bool isEmpty () { return true; }

   public:
      NoEmptyLineItem () { }
      virtual ~ NoEmptyLineItem () { }
      virtual string getTypeName () { return "NoEmptyLineItem"; }
};

class LocationItem : public BasicItem
{
   public:
      BasicItem * innerItem;

   public:
      virtual bool isIfStat () { return innerItem != NULL && innerItem->isIfStat (); }
      virtual void writeCode (TextOutput & io);

   public:
      LocationItem () : innerItem (NULL) { }
      virtual ~ LocationItem () { }
      virtual string getTypeName () { return "LocationItem"; }
};

/* ---------------------------------------------------------------------- */

class InitItem : public BasicItem
{
   public:
      string value;

   public:
      virtual void writeCode (TextOutput & io) { }

   public:
      InitItem () { }
      virtual ~ InitItem () { }
      virtual string getTypeName () { return "InitItem"; }
};

class InitList : public BasicItem
{
   public:
      InitList () { }
      virtual ~ InitList () { }
      virtual string getTypeName () { return "InitList"; }
};

/* ---------------------------------------------------------------------- */

class ParamDecl : public BasicItem
{
   public:
      string type;
      string init;
      // string user_name; // (rename to) user identifier (used by viewprog)

   public:
      ParamDecl * getNextParam ();

   public:
      string paramType () { return type; }

   public:
      virtual void writeIntf (TextOutput & io);
      virtual void writeImpl (TextOutput & io);

   public:
      ParamDecl ();
      virtual ~ ParamDecl () { }
      virtual ParamDecl * toParamDecl () { return this; }
      virtual string getTypeName () { return "ParamDecl"; }
};

class ParamList : public BasicItem
{
   public:
      ParamList () { }
      virtual ~ ParamList () { }
      virtual string getTypeName () { return "ParamDecl"; }
};

/* ---------------------------------------------------------------------- */

class SimpleDecl : public BasicItem
{
   public:
      TDeclKind kind;

   public:
      virtual void writeIntf (TextOutput & io);
      virtual void writeImpl (TextOutput & io);

   public:
      SimpleDecl () : kind (intf) { }
      virtual ~ SimpleDecl () { }
      virtual SimpleDecl * toSimpleDecl () { return this; }
      virtual string getTypeName () { return "SimpleDecl"; }
};

/* ---------------------------------------------------------------------- */

class Var : public BasicItem
{
   public:
      string type;
      string precede;
      string follow;
      string init;

      bool a_static;
      bool a_extern;

   public:
      bool simpleInit; // add initialiation into class declarations

   public:
      virtual void writeIntf (TextOutput & io);
      virtual void writeImpl (TextOutput & io);

      virtual bool hasInit ();
      virtual void writeInit (TextOutput & io);

   public:
      Var ();
      virtual ~ Var () { }
      virtual Var * toVar () { return this; }
      virtual string getTypeName () { return "Var"; }
};

/* ---------------------------------------------------------------------- */

class Function : public BasicItem
{
   public:
      string type;
      string precede;
      ParamList * params;
      string follow;

      bool a_constructor;
      bool a_destructor;

      bool a_signal;
      bool a_slot;

      bool a_inline;
      bool a_static;
      bool a_extern;
      bool a_virtual;
      bool a_explicit;
      // bool a_override;
      // bool a_overload;
      bool a_abstract;

      bool no_decl;
      bool no_impl;

      bool skip_decl;
      bool skip_impl;

   public:
      ProgItem * modif_point; // location in get method, ...

   private:
      Class * source_cls; // cached value

   public:
      Class * sourceCls ();

   public:
      void addParam (string type, string name, string init = "");
      void addParams (ParamList * list);
      ParamDecl * getFirstParam ();

   public:
      bool isProcedure () { return type == "" || type == "void"; }
      string resultType () { return type == "" ? "void" : type; }
      ExprList * getParamExpr ();

      string varietyKey () { return variety_symbol; } // variety_symbol (if different from class variety symbol)

   private:
      void writeBody (TextOutput & io);

   public:
      virtual void writeIntf (TextOutput & io);
      virtual void writeImpl (TextOutput & io);

   public:
      Function ();
      virtual ~ Function ();
      virtual Function * toFunc () { return this; }
      virtual string getTypeName () { return "Function"; }
};

/* ---------------------------------------------------------------------- */

#if 0
class TypeInfo : public BasicItem
{
   public:
      TypeKind kind;

   public:
      void basicProg ();

   public:
      TypeInfo ();
      virtual ~ TypeInfo () { }
      virtual string getTypeName () { return "TypeInfo"; }
};
#endif

/* ---------------------------------------------------------------------- */

const string ptr_mark = " * ";
const string ref_mark = " & ";

/* ---------------------------------------------------------------------- */

void split_name (string name, string & a, string & b);

/* ---------------------------------------------------------------------- */

Project * currentProjectOrNull (BasicItem * elem);
Project * currentProject (BasicItem * elem);

Module * currentModuleOrNull (BasicItem * elem);
Module * currentModule (BasicItem * elem);

Class * currentClassOrNull (BasicItem * elem);
Class * currentClass (BasicItem * elem);

/* ---------------------------------------------------------------------- */

Expr * joinExpr (Expr * a, string txt, Expr * b);
string exprToStr (Expr * expr);
string exprListToStr (ExprList * expr);
string paramListToStr (ParamList * list);

void insertMethod (Class * cls, TAccess acs, Function * func, int group = 0);

/* ---------------------------------------------------------------------- */

CLOSE_NAMESPACE

#endif /* __PROG_GRAM_CODE_H__ */
