
/* grammar.h */

#ifndef __PROG_GRAMMAR_H__
#define __PROG_GRAMMAR_H__

#include "gram_code.h"
#include "gram_data.h"
#include "gram_parser.h"

#include "std.h"
#include "dictionary.h"
#include "collection.h"
#include "sequence.h"

OPEN_NAMESPACE

class GramDelimiter;
class GramKeyword;
class GramSymbol;
class GramSet;
class GramGroup;
class GramConfig;
class GramEnv;

/* konkretni tridy misto sablon Dictionary, Sequence */

class GramArtificialItem;
class GramTypeAlias;



/******************************** KEYWORDS ********************************/

class GramDelimiter
{
   // list
   private:
      GramDelimiter * prevDelimiter;
      GramDelimiter * nextDelimiter;
      GramEnv * env;
   public:
      GramDelimiter * getPrevDelimiter () { return prevDelimiter; }
      GramDelimiter * getNextDelimiter () { return nextDelimiter; }
      GramEnv * getEnv () { return env; }
      void insertPrevDelimiter (GramDelimiter * item);
      void insertNextDelimiter (GramDelimiter * item);
      void removeDelimiter ();

   public:
      string text; // eg. "=="
      string identifier; // eg. "EQUAL"

   public:
      GramDelimiter ();
      virtual ~ GramDelimiter ();

      friend class GramEnv;
};

/* ---------------------------------------------------------------------- */

class GramKeyword
{
   // list
   private:
      GramKeyword * prevKeyword;
      GramKeyword * nextKeyword;
      GramEnv * env;
   public:
      GramKeyword * getPrevKeyword () { return prevKeyword; }
      GramKeyword * getNextKeyword () { return nextKeyword; }
      GramEnv * getEnv () { return env; }
      void insertPrevKeyword (GramKeyword * item);
      void insertNextKeyword (GramKeyword * item);
      void removeKeyword ();

   public:
      string text;

   public:
      GramKeyword ();
      virtual ~ GramKeyword ();

      friend class GramEnv;
};

/**************************** SYMBOLS AND SETS ****************************/

class GramSymbol
{
   // list
   private:
      GramSymbol * prevSymbol;
      GramSymbol * nextSymbol;
      GramEnv * env;
   public:
      GramSymbol * getPrevSymbol () { return prevSymbol; }
      GramSymbol * getNextSymbol () { return nextSymbol; }
      void insertPrevSymbol (GramSymbol * item);
      void insertNextSymbol (GramSymbol * item);
      void removeSymbol ();

   public:
      string name;  // identifier (from symbol_type)
      string prim;  // name of primitive item
      string text;  // text from grammar (keyword or delimiter)
      string note;  // human readable text
      int    index; // assigned index
   public:
      virtual ~GramSymbol ();
      GramSymbol ();

   public:
      friend class GramEnv;
};

/* ---------------------------------------------------------------------- */

class GramSet
{
   // user declarations
   public:
      bool  epsilon; // true => empty sequence is member of this set
      int   count;
      int * table;

   public:
      void concatenate_symbol (int inx);

      void unite (GramSet & other);
      void concatenate (GramSet & other);

      void compatible (GramSet & other,
                       GramEnv * env,
                       bool & result,
                       string & note);

      int item_count ();

      void allocate (int p_count);

   public:
      GramSet ();
      virtual ~ GramSet ();
};


/********************************* GROUPS *********************************/

class GramArtificialItem
{
   public:
      string item_name;
      string type_name;
      string super_name;
      string tag_name;
      string tag_value;
      string output_func;
};

class GramGroup
{
   public:
      string group_name;
      string from_type;
      bool   rewrite_items;

      StringSequence include_list;
      StringSequence exclude_list;
      StringSequence priority_list;
      StringSequence call_list;

      Sequence <GramArtificialItem *> artificial_list;

      GramGroup () : rewrite_items (false) { }
};

class GramTypeAlias
{
   public:
      string alias_name;
      string type_name;
};

/***************************** CONFIGURATION ******************************/

class GramConfig
{
    public:

      /* file names */

      string common_header;  // output file name prefix for common header (.hpp)
      string common_name;    // output file name prefix for common code (.cpp)

      string public_header;  // output file name prefix for public header (.hpp)
      string private_header; // output file name prefix for private header (.hpp)

      string symbol_header;  // output file name prefix for header with symbol type (.hpp)

      string lexer_name;     // output file name prefix for lexer (.gpp, .hpp, .cpp)
      string parser_name;    // output file name prefix for parser (.gpp, .hpp, .cpp)

      string product_name;   // output file name prefix for source writer (.hpp, .cpp)
      // string browser_name;   // output file name prefix for property browser (.hpp, .cpp)
      string visitor_name;   // output file name prefix for visitor (.hpp, .cpp)

      string hpp_suffix;     // .hpp output file extension
      string cpp_suffix;     // .cpp output file extension

      string html_output;
      string lout_output;
      string description_output; // generated class description

      /* namespace and class names */

      string product_namespace; // namespace identifier for generated code
      bool automatic_namespace; // use OPEN_NAMESPACE / CLOSE_NAMESPACE
      bool virtual_parse; // parse_... methods are virtual (the parser subclass can wrap a rule)

      string lexer_class; // identifier for generated lexer class
      string lexer_super_class; // lexer base class

      string parser_class; // identifier for generated parser class
      string parser_super_class; // parser base class

      string product_class; // identifier for generated class
      string product_super_class; // product base class

      // string browser_class; // identifier for browser class

      string visitor_class; // identifier for visitor class

      /* options */

      bool browser_code; // enable / disable 'properties' and 'subitems' methods
      bool tree_code; // enable / disable 'produce_...' methods

      bool notes; // store spaces and comments
      bool only_start_notes; // do not store comments after tokens
      bool fixed_notes; // true => variables, not array

      bool locations; // store line numbers
      string store_first_location; // function, store line number

      bool ignore_notes; // true => do not store notes, only declare data structures
      bool ignore_locations; // true => do not store locations, only declare data structures

      string note_type; // type identifier for notes
      string location_type; // type identifier for locations
      string mark_type; // type identifier for mark / rewind

      string note_init; // initialization value for notes
      string location_init; // initialization value for locations

      bool anonymous_fields; // not used - enable fields without names
      bool ignore_send_options;
      bool ignore_output_options;
      bool ignore_execute_options;
      bool ignore_tag_marks; // true => ignore '<' separators ( only for grammar.g )

      string subst_type; // class identifier for substitution items

      bool without_try; // true => parser without try / catch
      bool with_free; // true => delete data

      bool with_stack; // true => stack of created objects

      /* identifier prefixes */

      string rule_prefix; // rule names (in parser class)
      string interface_prefix; // interface type names
      string type_prefix; // enum type names

      string field_prefix;    // user defined fields (in structures)
      string list_prefix;     // fields and routines for sequences (in structures)
      string internal_prefix; // internal fields and routines (in structures)

      string send_func_prefix;     // send text output functions
      string send_internal_prefix; // original send text output functions
      string open_func_prefix;     // open functions (<custom open_close_send> )
      string close_func_prefix;    // open functions (<custom open_close_send> )

      string conv_func_prefix; // conversion functions
      string conv_func_remove; // remove part of type name
      string util_func_prefix; // support functions

      string tag_prefix; // prefix for generated tag names
      string tag_remove; // remove part of type name
      string tag_suffix;

      string param_prefix;    // parameters
      string counter_prefix;  // counter variables
      string subitem_prefix;  // list subitems
      string variable_prefix; // variables: table, len, result, result0, answer, ...

      string default_sequence; // sequence name for <add>
      string default_subitem;  // subitem identifier for <add>

      /* symbol type */

      string symbol_type; // !?
      string conv_type;
      string no_symbol;

      string primitive_prefix;
      string delimiter_prefix;
      string anonymous_delimiter_prefix;
      string keyword_prefix;

      /* common type */

      string basic_type;

      /* execute methods and predicates */
      StringDictionary execute_on_begin;
      StringDictionary execute_on_end;
      StringDictionary execute_on_choose;
      StringDictionary execute_on_new; // cecko: jednou pro novy uzel <new> v pravidle choose, parametr reference
      StringDictionary execute_on_begin_no_param;
      StringDictionary predicate_on_choose;

  private:
      void setup ()
      {
         /* namespace and class names */

         automatic_namespace = true; // use OPEN_NAMESPACE / CLOSE_NAMESPACE
         virtual_parse = false;

         /* options */

         browser_code = true; // enable / disable 'properties' and 'subitems' methods
         tree_code = false; // enable / disable 'produce_...' methods

         notes = false; // store spaces and comments
         only_start_notes = false; // do not store comments after tokens
         fixed_notes = false; // true => variables, not array

         locations = false; // store line numbers
         store_first_location = "storeLocation";

         ignore_notes = false; // true => do not store notes, only declare data structures
         ignore_locations = false; // true => do not store locations, only declare data structures

         note_type = "string"; // type identifier for notes
         location_type = "int"; // type identifier for locations
         mark_type = "int"; // type identifier for mark / rewind

         note_init = ""; // initialization value for notes
         location_init = ""; // initialization value for locations

         anonymous_fields = false; // not used - enable fields without names
         ignore_send_options = false;
         ignore_output_options = false;
         ignore_execute_options = false;
         ignore_tag_marks = false; // true => ignore '<' separators ( only for grammar.g )

         subst_type = ""; // class identifier for substitution items

         without_try = false; // true => parser without try / catch
         with_free = false; // true => delete data

         with_stack = true; // true => stack of created objects

         /* identifier prefixes */

         rule_prefix = "parse_"; // rule names (in parser class)
         interface_prefix = ""; // interface type names
         type_prefix = ""; // enum type names

         field_prefix     = ""; // user defined fields (in structures)
         list_prefix      = ""; // fields and routines for sequences (in structures)
         internal_prefix  = ""; // internal fields and routines (in structures)

         send_func_prefix     = "send_";  // send text output functions
         send_internal_prefix = "internal_send_";  // original send text output functions
         open_func_prefix     = "open_";  // open functions (<custom open_close_send> )
         close_func_prefix    = "close_"; // open functions (<custom open_close_send> )

         conv_func_prefix = "to"; // conversion functions
         conv_func_remove = "Cmm";  // remove part of type name
         util_func_prefix = "";      // support functions

         param_prefix     = "";         // parameters
         counter_prefix   = "counter_"; // counter variables
         subitem_prefix   = "subitem_"; // list subitems
         variable_prefix  = "";         // variables: table, len

         default_sequence = "item";    // sequence name for <add>
         default_subitem  = "subitem"; // subitem identifier for <add>

         /* symbol type */

         symbol_type       = "int"; // !?
         conv_type         = "int";
         no_symbol         = "NONE";

         primitive_prefix            = "";
         delimiter_prefix            = "";
         anonymous_delimiter_prefix  = "LITERAL_";
         keyword_prefix              = "KEYWORD_";

         tag_prefix = "";       // prefix for generated tag names
         tag_remove = "Cmm";    // remove part of type name
         tag_suffix = "_Kind";

         /* common class */

         basic_type = "CmmBasic";
      }

   public:
      GramConfig ();
      ~ GramConfig ();
};

/****************************** ENVIRONMENT *******************************/

class GramEnv
{
   /* class types */

   private:
      Class * firstClass;
      Class * lastClass;
   protected:
      void linkClass (Class * item, Class * bef, Class * aft);
   public:
      Class * getFirstClass () { return firstClass; }
      Class * getLastClass () { return lastClass; }
      void insertFirstClass (Class * item);
      void insertLastClass (Class * item);
      void removeAllClasses ();

   private:
      Dictionary <string, Class *> class_dict;
   private:
      void add_class (Class * cls);
   public:
      void set_parent_class (Class * cls, string parent_name);
      Class * create_class (string id, string parent);
      void complete_class (Class * cls);
      Class * search_class (string id);
      Class * find_class (string id);

   /* enumeration types */

   public:
      EnumType * create_enum_type (string id);

   /* groups */

   public:
      Sequence <GramGroup *> group_list;
      Dictionary <string, GramGroup *> group_dict;

      Sequence <GramTypeAlias *> alias_list;

   /* rules */

   private:
      GrmRule * firstRule;
      GrmRule * lastRule;
   protected:
      void linkRule (GrmRule * item, GrmRule * bef, GrmRule * aft);
   public:
      GrmRule * getFirstRule () { return firstRule; }
      GrmRule * getLastRule () { return lastRule; }
      void insertFirstRule (GrmRule * item);
      void insertLastRule (GrmRule * item);
      void removeAllRules ();

   private:
      Dictionary <string, GrmRule *> rule_dict;
   public:
      void create_rule (GrmRule * real_rule);
      GrmRule * find_rule (string id);

   private:
      Dictionary <int, GrmRule *> nonterm_num_dict;
      int nonterm_count;
   public:
      GrmRule * get_nonterm (int inx);

   /* delimiters ( separators, , ... , not keywords ) */

   private:
      GramDelimiter * firstDelimiter;
      GramDelimiter * lastDelimiter;
   protected:
      void linkDelimiter (GramDelimiter * item, GramDelimiter * bef, GramDelimiter * aft);
   public:
      GramDelimiter * getFirstDelimiter () { return firstDelimiter; }
      GramDelimiter * getLastDelimiter () { return lastDelimiter; }
      void insertFirstDelimiter (GramDelimiter * item);
      void insertLastDelimiter (GramDelimiter * item);
      void removeAllDelimiters ();

   private:
      Dictionary <string, GramDelimiter *> delimiter_dict;
      int delimiter_count;
   public:
      string strip_quotes (string s);
      void create_delimiter (string text, string id = "");
      string find_delimiter (string text);

   /* keywords */

   private:
      GramKeyword * firstKeyword;
      GramKeyword * lastKeyword;
   protected:
      void linkKeyword (GramKeyword * item, GramKeyword * bef, GramKeyword * aft);
   public:
      GramKeyword * getFirstKeyword () { return firstKeyword; }
      GramKeyword * getLastKeyword () { return lastKeyword; }
      void insertFirstKeyword (GramKeyword * item);
      void insertLastKeyword (GramKeyword * item);
      void removeAllKeywords ();

   private:
      Dictionary <string, GramKeyword *> keyword_dict;
   public:
      void create_keyword (string text);
      string find_keyword (string text);

   /* locations and notes */

   public:
      int note_decl_cnt;

      #if 0
      GrmAltItem * unary_node = new GrmAltItem ();
      GrmAltItem * binary_node = new GrmAltItem ();
      #endif

      string locationName (int inx);
      string startNoteName (int inx);
      string stopNoteName (int inx);

   /* types */

   public:
      string bool_type;
      string int_type;
      string string_type;
      string ident_type;

      Class * basic_type;
      #if 0
      Class * expr_type;
      Class * unary_type;
      Class * binary_type;
      #endif

 private:
      void setup ()
      {
         bool_type = "bool";
         int_type = "int";
         string_type = "string";
         ident_type = "string";
      }

   /* parser methods */

   private:
      Dictionary <string, Function *> parser_method_dict;

   public:
      void define_parser_method (string result_type,
                                 string name,
                                 string param_type,
                                 string param_name,
                                 int group,
                                 bool to_lexer = false,
                                 bool simple_impl = false);

   /* symbols */

   private:
      GramSymbol * firstSymbol;
      GramSymbol * lastSymbol;
   protected:
      void linkSymbol (GramSymbol * item, GramSymbol * bef, GramSymbol * aft);
   public:
      GramSymbol * getFirstSymbol () { return firstSymbol; }
      GramSymbol * getLastSymbol () { return lastSymbol; }
      void insertFirstSymbol (GramSymbol * item);
      void insertLastSymbol (GramSymbol * item);
      void removeAllSymbols ();

   private:
      Dictionary <string, GramSymbol *> symbol_name_dict;
      Dictionary <string, GramSymbol *> symbol_prim_dict;
      Dictionary <string, GramSymbol *> symbol_text_dict;
      Dictionary <int, GramSymbol *> symbol_num_dict;
      int symbol_count;

   public:
      GramSymbol * create_symbol (string id, string prim, string text, string note);
      GramSymbol * find_primitive_symbol (string text);
      GramSymbol * find_symbol (string text);
      GramSymbol * get_symbol (int inx);

   /* sets */

   public:
      GramSet * allocate_set ();

   /* configuration */

   public:
      GramConfig * conf;

   /* code */

   public:
      GrmGrammar * source_grammar;
      Module * common_module;
      Module * lexer_module; // may be equal to parser_module
      Module * parser_module;
      Module * product_module;
      // Module * browser_module;
      Module * visitor_module;

   public:
      Class * lexer_class; // may be equal to parser_class
      Class * parser_class;
      Class * product_class;
      // Class * browser_class;
      Class * visitor_class;

      EnumType * symbol_enum;// enumeration type for tokens

      bool enable_lexer;

   public:
      string inp_name; // command line parameter, only for information
      string inp_dir;  // input directory, command line parameter
      string out_dir;  // output directory, command line parameter
      bool   no_output; // true => do not write output file

   public:
      #if 0
      GrmRule * basic_binary_rule;
      #endif

   public:
      int predicate_count;
      virtual bool inside_predicate () { return predicate_count > 0; }

   private:
      #if 0
      void calculate_level (GrmRule * rule);
      void calculate_binary_levels ();
      #endif

      void read_option_values (EnvInput & io);

   public:
      Attr * create_attribute (Class * cls, string name, string type, bool browser_tree = false);
      List * create_list (Class * cls, string name, Class * type);
      void create_enum_item (EnumType * type, string name);

      void define_value (Class * target_class, string name, string value);
      void define_const (Class * target_class, string name, int value);
      void define_method (Class * target_class, string name, string param_type);

      void define_tag (Class * target_class, string name, string value);
      void define_set_option (Class * target_class, string name, string value);

   private:
      bool brackets;
      void open_options (EnvInput & io);
      void start_options (EnvInput & io);
      void stop_options (EnvInput & io);
      void close_options (EnvInput & io);

   private:
      void read_options (EnvInput & io);
      void read_extension (EnvInput & io);
      void read_literals (EnvInput & io);

      void read_enum (EnvInput & io);
      void read_class (EnvInput & io);
      void read_method (EnvInput & io, StringDictionary & func_dict);

      void read_list (EnvInput & io, StringSequence & list);
      void read_group (EnvInput & io);
      void read_artificial_item (EnvInput & io);
      void read_type_alias (EnvInput & io);

      void read_supplements (EnvInput & io);

      void redefine_classes ();
      void reorder_classes ();
      void complete_classes ();
      void add_tags ();

      void add_constant (string name, EnumType * type, string value);
      void reorder_tag_value (string name, EnumType * type, BasicItem & container);
      void reorder_tag_values (Class * base_cls, Class * cls, EnumType * type, BasicItem & container);
      void reorder_tag (Class * base_cls, EnumType * type);
      void reorder_tags ();

      void create_data_structures ();

   public:
      void process_grammar ();

   public:
      GramEnv ();
      ~ GramEnv ();

      friend class GrmRule;
      friend class Class;
      friend class GramDelimiter;
      friend class GramKeyword;
      friend class GramSymbol;
};

/* ---------------------------------------------------------------------- */

void set_point (GrmBasic * item); // set location used in gram_error routine
void reset_point ();

void gram_debug (string msg, GrmBasic * item = NULL);
void gram_info (string msg, GrmBasic * item = NULL);
void gram_warning (string msg, GrmBasic * item = NULL);

void gram_error (string msg);
void gram_error_item (string msg, GrmBasic * item);
void gram_error_terminal (string msg, GrmTerminal * item);
void gram_error_nonterminal (string msg, GrmNonterminal * item);

CLOSE_NAMESPACE

#endif /* __PROG_GRAMMAR_H__ */
