
/* gram_data.h */

#ifndef __PROG_GRAM_DATA_H__
#define __PROG_GRAM_DATA_H__

#include <cassert>
#include <string>
#include "std.h"
using std::string;

OPEN_NAMESPACE

class Class;
class GramGroup;
class GramSet;
class GramEnv;

class GrmBasic;

class GrmGrammar;
class GrmBlock;
class GrmAlternative;
class GrmAltItem;
class GrmNonterminal;
class GrmTerminal;
class GrmCustom;
class GrmCustomItem;
class GrmRule;
class GrmEbnf;
class GrmSyntacticPredicate;
class GrmSemanticPredicate;

class GrmSilentOption;
class GrmAdditionalOption;
class GrmNewOption;
class GrmStoreOption;
class GrmSetOption;
class GrmIncOption;
class GrmInvokeOption;
class GrmExecuteOption;
class GrmRedudantOption;
class GrmLocationOption;
class GrmStyleOption;

enum GrmRule_Mode
{
   new_mode,
   modify_mode,
   return_mode,
   select_mode,
   choose_mode,
   primitive_mode
};

enum GrmNonterminal_Kind
{
   anonymous_field,
   labeled_field,
   insert_field,
   add_field,
   assign_field,
   call_field,
   return_field,
   select_field,
   choose_field,
   continue_field
};

enum GrmEbnf_Mark
{
   none_mark,
   question_mark,
   asterisk_mark,
   plus_mark,
   implies_mark
};

enum GrmStyleOption_Style
{
   space_style,
   no_space_style,
   new_line_style,
   empty_line_style,
   no_empty_line_style,
   indent_style,
   unindent_style
};

class InputItem;
typedef InputItem * GramMark;
typedef InputItem * GramLocation;

/* ---------------------------------------------------------------------- */

class GrmBasic
{
   public:
      virtual GramLocation getFirstLocation ();

   // attribute location
   public:
      GramLocation location;

   public:
      GrmBasic ();
      virtual ~ GrmBasic ();
};

/* ---------------------------------------------------------------------- */

class GrmRule : public GrmBasic
{
   // attributes
   public:
      string name;

      GrmRule_Mode mode;

      bool primitive_identifier; // only for primitive_mode
      string primitive_symbol;
      string primitive_function;

      string class_name;
      string super_name;

      string tag_name;
      string tag_value;

      GrmCustom * custom;

      GrmStoreOption * store;
      GrmBlock * block;

      // product

      GramGroup * hide_group;
      GramGroup * reuse_group;
      GramGroup * rewrite_group;
      GramGroup * subst_group;

      GrmRule * store_from;

   public:
      int nonterm_index;
      GramSet * symbol_set;
      bool evaluating;

      Class * rule_class;

      // value from 'store option'
      string store_name;
      Class * store_class;

      // value from 'choose' block
      bool choose_compatible_type; // <choose> rule with ()? or ()*

      GrmStoreOption * choose_store;

   public:
      bool custom_send; // user defined send_... function
      bool custom_no_send; // without send_... function
      bool custom_internal_send; // rename send_ ... to internal_send_...
      bool custom_open_close_send; // user defined open, close_... function

   public:
      string type_name ();
      string type_decl ();

   // list
   public:
      GrmRule * prev;
      GrmRule * next;
      GramEnv * env;
      GrmRule * getPrevRule () { return prev; }
      GrmRule * getNextRule () { return next; }
      void insertPrev (GrmRule * item);
      void insertNext (GrmRule * item);
      void remove ();

   public:
      GrmRule ();
      virtual ~ GrmRule ();

      friend class GrmGrammar;
};

/* ---------------------------------------------------------------------- */

class GrmCustom : public GrmBasic
{
   // list
   public:
      GrmCustomItem * first;
      GrmCustomItem * last;
   protected:
      void link_item (GrmCustomItem * item, GrmCustomItem * bef, GrmCustomItem * aft);
   public:
      void insertFirst (GrmCustomItem * item);
      void add (GrmCustomItem * item);
      void removeAll ();

   public:
      GrmCustom ();
      virtual ~ GrmCustom ();

      friend class GrmCustomItem;
};

class GrmCustomItem : public GrmBasic
{
   // attribute name
   public:
      string name;

   // list
   public:
      GrmCustomItem * prev;
      GrmCustomItem * next;
      GrmCustom * up;
      void insertBefore (GrmCustomItem * item);
      void insertAfter (GrmCustomItem * item);
      void remove ();

   public:
      GrmCustomItem ();
      virtual ~ GrmCustomItem ();

      friend class GrmCustom;
};

/* ---------------------------------------------------------------------- */

class GrmBlock : public GrmBasic
{
   // attributes
   public:
      GrmAlternative * additional;

      // continue block
      bool select_block;

      // continue block
      bool continue_block;
      GrmAlternative * block_link; // selection alternative

   // list
   public:
      GrmAlternative * first;
      GrmAlternative * last;
   protected:
      void link_item (GrmAlternative * item, GrmAlternative * bef, GrmAlternative * aft);
   public:
      void insertFirst (GrmAlternative * item);
      void add (GrmAlternative * item);
      void removeAll ();

   public:
      GrmBlock ();
      virtual ~ GrmBlock ();

      friend class GrmAlternative;
};

class GrmAlternative : public GrmBasic
{
   // attributes
   public:
      bool directed;
      bool empty;
      GrmSilentOption * silent;

      // selection alternative
      bool select_alt; // top level alternative in <select> rule
      GrmNonterminal * select_nonterm;
      bool select_independent; // true => compatibility between select item and rule type is not required
      GrmEbnf * select_ebnf;

      // continue alternative
      bool continue_alt; // alternative in ( ... ) expression in <select> rule
      GrmNonterminal * continue_nonterm;
      GrmNewOption * continue_new;
      GrmStoreOption * continue_store;
      GrmEbnf * continue_ebnf;
      GrmSetOption * continue_assign;
      GrmAlternative * continue_link; // selection alternative

      // specific alternative
      bool specific_alt; // "set" alternative in continue alternative
      GrmSetOption * specific_assign;
      GrmAlternative * specific_link; // continue alternative

      // return alternative
      bool return_alt; // top level alternative in <return> rule

      // product variables
      int level;
      string local_cond;
      string loop_cond;
      string counter_cond;
      string assign_cond;

   // list
   public:
      GrmAltItem * first;
      GrmAltItem * last;
   protected:
      void link_item (GrmAltItem * item, GrmAltItem * bef, GrmAltItem * aft);
   public:
      void insertFirst (GrmAltItem * item);
      void add (GrmAltItem * item);
      void removeAll ();
   public:
      GrmAlternative * prev;
      GrmAlternative * next;
      GrmBlock * up;
      void insertBefore (GrmAlternative * item);
      void insertAfter (GrmAlternative * item);
      void remove ();

   public:
      GrmAlternative ();
      virtual ~ GrmAlternative ();

      friend class GrmBlock;
      friend class GrmAltItem;
};

class GrmAltItem : public GrmBasic
{
   // attributes
   public:
      int note_index;
      bool index_allocated;

   // list
   public:
      GrmAltItem * prev;
      GrmAltItem * next;
      GrmAlternative * up;
      void insertBefore (GrmAltItem * item);
      void insertAfter (GrmAltItem * item);
      void remove ();

   // conversion functions
   public:
      virtual GrmAdditionalOption * conv_GrmAdditionalOption () { return NULL; }
      virtual GrmNewOption * conv_GrmNewOption () { return NULL; }
      virtual GrmStoreOption * conv_GrmStoreOption () { return NULL; }
      virtual GrmSetOption * conv_GrmSetOption () { return NULL; }
      virtual GrmIncOption * conv_GrmIncOption () { return NULL; }
      virtual GrmInvokeOption * conv_GrmInvokeOption () { return NULL; }
      virtual GrmExecuteOption * conv_GrmExecuteOption () { return NULL; }
      virtual GrmRedudantOption * conv_GrmRedudantOption () { return NULL; }
      virtual GrmLocationOption * conv_GrmLocationOption () { return NULL; }
      virtual GrmStyleOption * conv_GrmStyleOption () { return NULL; }
      virtual GrmEbnf * conv_GrmEbnf () { return NULL; }
      virtual GrmSyntacticPredicate * conv_GrmSyntacticPredicate () { return NULL; }
      virtual GrmSemanticPredicate * conv_GrmSemanticPredicate () { return NULL; }
      virtual GrmTerminal * conv_GrmTerminal () { return NULL; }
      virtual GrmNonterminal * conv_GrmNonterminal () { return NULL; }

   public:
      GrmAltItem ();
      virtual ~ GrmAltItem ();

      friend class GrmAlternative;
};

class GrmNonterminal : public GrmAltItem
{
   // attributes
   public:
      GrmNonterminal_Kind kind;
      string sequence_name;
      string temporary_variable;
      string field_label;
      string insert_label;
      string assign_label;
      string name;

      GrmRule * rule_ref;

      // selection item
      GrmAlternative * item_link; // selection alternative (for select item or choose item)

   // conversion functions
   public:
      virtual GrmNonterminal * conv_GrmNonterminal () { return this; }

   // user declarations
   public:
      static const int name_loc_inx;

   public:
      GrmNonterminal ();
};

class GrmTerminal : public GrmAltItem
{
   // attributes
   public:
      int symbol_index;
      string value;

   // conversion functions
   public:
      virtual GrmTerminal * conv_GrmTerminal () { return this; }

   public:
      GrmTerminal ();
};

class GrmEbnf : public GrmAltItem
{
   // attributes
   public:
      GrmBlock * block;
      GrmEbnf_Mark mark;

   // conversion functions
   public:
      virtual GrmEbnf * conv_GrmEbnf () { return this; }

   public:
      GrmEbnf ();
};

class GrmSyntacticPredicate : public GrmAltItem
{
   // attributes
   public:
       GrmBlock * block;

   // conversion functions
   public:
      virtual GrmSyntacticPredicate * conv_GrmSyntacticPredicate () { return this; }

   public:
      GrmSyntacticPredicate ();
      ~ GrmSyntacticPredicate ();
};

class GrmSemanticPredicate : public GrmAltItem
{
   // attributes
   public:
      string name;
      string param_type;
      bool no_params;

   // conversion functions
   public:
      virtual GrmSemanticPredicate * conv_GrmSemanticPredicate () { return this; }

   public:
      GrmSemanticPredicate ();
};

/* ---------------------------------------------------------------------- */

class GrmSilentOption : public GrmAltItem
{
   public:
      GrmSilentOption ();
};

class GrmAdditionalOption : public GrmAltItem
{
   public:
      string name;

   // conversion functions
   public:
      virtual GrmAdditionalOption * conv_GrmAdditionalOption () { return this; }

   public:
      GrmAdditionalOption ();
};

class GrmNewOption : public GrmAltItem
{
   public:
      string type_name;
      string super_name;

      Class * new_class;

      string tag_name;
      string tag_value;

   // conversion functions
   public:
      virtual GrmNewOption * conv_GrmNewOption () { return this; }

   public:
      GrmNewOption ();
};

class GrmStoreOption : public GrmAltItem
{
   public:
      string name;
      string type;

      string from;

      Class * store_class;

   // conversion functions
   public:
      virtual GrmStoreOption * conv_GrmStoreOption () { return this; }

   public:
      GrmStoreOption ();
};

class GrmSetOption : public GrmAltItem
{
   // attributes
   public:
      string name;
      string value;

   // conversion functions
   public:
      virtual GrmSetOption * conv_GrmSetOption () { return this; }

   public:
      GrmSetOption ();
};

class GrmIncOption : public GrmAltItem
{
   // attribute
   public:
      string name;

   // conversion functions
   public:
      virtual GrmIncOption * conv_GrmIncOption () { return this; }

   public:
      GrmIncOption ();
};

class GrmInvokeOption : public GrmAltItem
{
   // attribute
   public:
      string name;

   // conversion functions
   public:
      virtual GrmInvokeOption * conv_GrmInvokeOption () { return this; }

   public:
      GrmInvokeOption ();
};

class GrmExecuteOption : public GrmAltItem
{
   // attributes
   public:
      string name;
      bool no_params;

   // conversion functions
   public:
      virtual GrmExecuteOption * conv_GrmExecuteOption () { return this; }

   public:
      GrmExecuteOption ();
};

class GrmRedudantOption : public GrmAltItem
{
   // conversion functions
   public:
      virtual GrmRedudantOption * conv_GrmRedudantOption () { return this; }

   public:
      GrmRedudantOption ();
};

class GrmLocationOption : public GrmAltItem
{
   // attribute
   public:
      string name;

   // conversion functions
   public:
      virtual GrmLocationOption * conv_GrmLocationOption () { return this; }

   public:
      GrmLocationOption ();
};

class GrmStyleOption : public GrmAltItem
{
   // attributes
   public:
      GrmStyleOption_Style style;

   // conversion functions
   public:
      virtual GrmStyleOption * conv_GrmStyleOption () { return this; }

   public:
      GrmStyleOption ();
};

/* ---------------------------------------------------------------------- */

CLOSE_NAMESPACE

#endif /* __PROG_GRAM_DATA_H__ */
