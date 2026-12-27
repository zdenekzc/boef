
/* cmm.g */

options
{
   /* output file names */

   common_header = cmm_data; // common header (.hpp) (enumerations, class names)
   common_name = cmm_data; // common code (.cpp)

   lexer_name = cmm_lexer; // output file name prefix (.gpp, .hpp, .cpp)
   parser_name = cmm_parser; // output file name prefix (.gpp, .hpp, .cpp)

   product_name = cmm_product; // output file name prefix (.hpp, .cpp)

   /* classes and namespaces */

   automatic_namespace = true;
   virtual_parse = true; // CmmCompiler wraps parse_declaration / parse_member_item (library headers)

   lexer_class = CmmLexer;
   lexer_super_class = EnvInput;

   parser_class = CmmParser;

   product_class = CmmProduct;
   product_super_class = TextOutput;

   /* konvence jmen enumu a konvertoru (jako v cecku a v /abc/compare/cmm-grm);
      grm --gram-compat: typ enumu <Trida>_<pole> (CmmBasic_kind), konvertor
      conv_func_prefix + jmeno bez conv_func_remove (toBasic_kind) */

   conv_func_prefix = to;
   conv_func_remove = Cmm;
}

/* --------------------------------------------------------------------- */

/* extension of cmm_data.hpp */

extension common_include
{

#include "cmm_decl.h"

}

extension common_header
{

// class InputItem;
// typedef InputItem * CmmMark;
// typedef InputItem * CmmLocation;

}

/* --------------------------------------------------------------------- */

/* extension of cmm_lexer.h and CmmLexer class */

extension lexer_include
{
#include "envio.h"
}

extension lexer_header
{
}

class CmmLexer
{
public:
   virtual void translate ();
}

/* --------------------------------------------------------------------- */

/* extension of cmm_parser.h and CmmParser class */

extension parser_include
{
}

extension parser_header
{
}

class CmmParser
{
}

/* --------------------------------------------------------------------- */

/* extension of cmm_product.h and CmmProduct class */

extension product_include
{
   #include "envio.h"
}

extension product_header
{
}

class CmmProduct
{
};

/* --------------------------------------------------------------------- */

// enum CmmKind { };

struct CmmBasic <kind=basicKind>
{
    int src_file;
    int src_line;
    int src_col;
    // CmmKind kind;
};

/* items - expressions, statements, declarations and declarators (types) */

struct CmmItem : CmmBasic <kind=itemKind>
{
    CmmTemplate * template_decl; 
    CmmTemplateInstance * template_instance;

    string item_name;
    CmmType * item_type;
    CmmDecl * item_decl;

    bool constructor_flag;
    bool destructor_flag;
    bool type_flag;

    bool move_statement; // !?
    bool skip_code;
    bool move_variable;

    // The rarely used values of the generators of Qt and Python (alt_assign, alt_display,
    // alt_connect ..., extra_assign) are in a separate object (CmmAltInfo, cmm_decl.h) that
    // exists only for the items that have some: as 16 fields here they took 480 bytes of
    // every node of the tree (2026-12-14).
    CmmAltInfo * alt_info;
    CmmAltInfo * alt ();      // for writing (the object is created)
    CmmAltInfo * alt_get ();  // for reading (a shared empty object when the item has none)
};

struct CmmItemSect : CmmBasic <kind=itemSect>
{
    /*
    void send (string text);
    void put (string text);
    void putLn (string text);
    void putEol ();
    
    void indent ();
    void unindent ();
    
    void newLine ();
    void emptyLine ();
    */
};

struct CmmType : CmmItem <kind=typeKind>
{ 
};

/* declarations */

struct CmmDecl : CmmType <kind=declKind>
{ 
    string item_qual;
    CmmScope * item_context;
    CmmScope * item_place;

    int item_ink = 0;
    int item_icon = 0;
    int item_unit = 0; // cmm --dcl (cmm-app.cc): number of the top level declaration of a shared header that made this declaration

    clang::Decl * clang_decl;

    llvm::Value * clang_value;
    llvm::FunctionType * clang_func_type;
    bool clang_is_ref;
    int clang_inx;

    CmmScope * last_usage; // remember scope, only to remove duplications
    Sequence < CmmDecl * > usage_list;
    // bool used;
    bool exported;

    LldbInfo * lldb_info = nullptr;
    QtInfo * qt_info = nullptr;
    
    string mod_rename;
};

struct CmmScope : CmmDecl <kind=scopeKind>
{ 
    Dictionary <string, CmmDecl * > item_dict;
    Sequence < CmmDecl * > item_list;
    Sequence < CmmScope * > using_list;

    Dictionary <string, CmmScope * > registered_scopes;
    Sequence <CmmScope * > registered_list;
    int registered_count;

    bool hidden_scope;
    bool search_only;
    bool independent_scope;
    
    CmmSimpleDecl * owner_var;
    CmmExpr * owner_expr;
    bool owner_arrow;
    bool owner_parenthesis;
    CmmClass * owner_cls;

    void add (CmmDecl * item);
    CmmDecl * get (string name);
};

struct CmmClass : CmmScope 
{
    Sequence < CmmSimpleDecl * > implementation_list;
    Sequence < CmmItem * > init_list;
    Sequence < CmmSimpleDecl * > additional_methods;
    Sequence < CmmSimpleDecl * > virtual_methods;
    int constructor_count;
    int virtual_count;
    CmmClass * full_class; // cecko: dopredna deklarace class X; => definice tridy

    // cecko: vlastnosti tridy pro generatory (cmm-classes.cc), spocitane jednou:
    // 0 = jeste ne, 1 = ne, 2 = ano
    int needs_ctor_flag;
    int needs_dtor_flag;
    int needs_copy_flag;
    // implicitni konstruktor (bez argumentu): 0 = jeste ne, 2 = default_ctor_index
    int default_ctor_state;
    int default_ctor_index;
    // rozlozeni objektu jako v C (cmm-classes.cc - c_class_layout): 0 = jeste ne,
    // 1 = pocita se, 2 = hotovo; velikost, zarovnani, posun vptr (-1 = neni)
    int layout_state;
    long layout_size;
    long layout_align;
    long layout_vptr;

    llvm::StructType * clang_struct_type;
};

struct CmmSimpleDecl : CmmScope <kind=simpleDecl>
{
    // cecko: posun polozky v objektu (cmm-classes.cc - c_class_layout)
    long layout_offset;

    bool is_function;
    bool is_constructor;
    bool is_destructor;
    bool is_virtual;

    bool continue_item;

    CmmFunctionDeclarator * func_spec;
    CmmItem * func_result;
    CmmItemSect * func_params;
    string func_alias;

    Sequence <CmmExpr*> construction_list;

    CmmClass * item_origin; // class
    string item_label; // information tooltip
    
    bool method_implementation;
    CmmClass * outer_class; // !?
    
    bool virtual_method; // is_virtual (also in prev declarations)
    int virtual_index;
    // CmmSimpleDecl * original_method; 

    // interpreter
    void * addr;
    
    string alt_init;
    string alt_create;
    bool alt_create_place;
    bool alt_create_owner;
    
    string alt_setup;
    string alt_setup_param;
    
    CmmDecl * with_decl;
    
    // auxiliary variables for c2py
    bool no_init; // skip initialization in for statement
    bool cont_line; // do not end line

    // lower_cond_temps (lower-lifetime.cc): hidden variable for c ? A : B - only a zeroed
    // place, CmmTempInitStat initializes it; T a [] = { x, y } of a C-- class: elem_init
    // (CmmTempInitStat of the elements) runs where the variable is initialized
    bool temp_storage;
    CmmItemSect * elem_init;
    // return T (a); - the hidden variable of the temporary object is the result of the function:
    // it is moved into the result (no copy) and not destroyed (lower-lifetime.cc return_moved;
    // C++: the object is made in the result)
    bool moved_result;
    
    // Qt
    bool is_signal;
    bool is_slot;
    string prop_read;
    string prop_write;
    string prop_index;
    string prop_param;

    // code
    void send (string text);
    void put (string text);
    void putLn (string text);
    void putEol ();
    
    void indent ();
    void unindent ();
    
    void newLine ();
    void emptyLine ();
};

/* declarator */

struct CmmDeclarator : CmmType <kind=declaratorKind>
{ 
    CmmDeclarator * inner_declarator;
    CmmType * type_from;
};

struct CmmFunctionDeclarator : CmmDeclarator 
{
    bool all_values;
};

/* statements */

struct CmmStat : CmmItem <kind=statKind>
{
};

struct CmmWithStat : public CmmStat
{
    CmmDecl * with_decl;
    CmmSimpleDecl * remember_method;
};

/* expressions */

struct CmmExpr : CmmType <kind=exprKind>
{
    CmmScope * item_owner;
    Variant  * item_value;
    
    // list of function parameters
    CmmExpr * prev_param;
    CmmExpr * next_param;
    int       param_inx;
   
    llvm::Value * clang_value;
    bool clang_is_ref;
    
    long imm_value;
    
    Memory mem;
        
    ushort used_regs;
    uchar reg_count;
    uchar reg;
    
    uchar xmm_reg;
    
    bool on_stack; // push / pop

    bool is_reg;
    bool is_xmm;
    bool is_imm;
    bool is_mem;
    
    bool is_lvalue;
    bool reorder; // calculate right and then left
    bool not_propagated; // value is not used in above level of expression
    bool allocated_text; // calculated string, delete required
    
    // ushort type_number;

    /*
    bool gpu_global;
    */

    // auxiliary variables
    
    bool in_postfix; // inside field, call, index, increment, decrement

    bool extra_assign; // assign inside condition (Python := )

    // cecko: vyber funkce tridy C++ (Qt) pro volani a operator - cpp-common.cc,
    // spocitano jednou v prvni fazi (comp.cc - resolve_cpp): 0 = jeste ne,
    // 1 = neni C++, 2 = cpp_func (cpp_member: operator jako metoda)
    int cpp_state;
    CmmSimpleDecl * cpp_func;
    bool cpp_member;

    // cecko: konstruktor tridy C-- vybrany pro misto konstrukce, jehoz prvni argument
    // je tento vyraz (select_ctor; prvni faze - comp.cc resolve_ctors): trida, pocet
    // argumentu a index konstruktoru
    CmmClass * ctor_class;
    int ctor_count;
    int ctor_index;

    /*
    bool call_func; // function call
    CmmClass * class_member; // compound name with base class
    bool var_field; // .var. formal field
    bool str_field; // .str. formal field

    bool stream_flag; // cin, cout, ...

    bool leading_flag;
    
    Sequence <CmmDecl *> following_items;
    */
};

struct CmmName : CmmExpr <kind=nameExpr> 
{
};

struct CmmTemplateInstance : CmmScope <kind=templateInstance>
{
    string key; // vector<string>
    string template_alias; // vector_string_
    CmmTemplateName * orig_name;
}

struct CmmPostfixExpr : CmmExpr <kind=postfixExpr>
{
    CmmExpr * left;
};

struct CmmCallExpr : CmmPostfixExpr <kind=callExpr>
{
    CmmExpr * first_param;
    CmmExpr * last_param;
};

// common class for CmmFieldExpr and CmmPtrFieldExpr
struct CmmAccessExpr : CmmPostfixExpr <kind=accessExpr>
{
    CmmExpr * left;
    CmmName * field_name;
};

struct CmmUnaryExpr : CmmExpr <kind=unaryExpr> 
{  
    CmmExpr * param;
};

struct CmmBinaryExpr : CmmExpr <kind=binaryExpr>
{
    CmmExpr * left;
    CmmExpr * right;
};

/* --------------------------------------------------------------------- */

group expr {
             rewrite ( CmmExpr )
             call    ( allocation_expr, deallocation_expr,
                       decl_specifier, type_specifiers,
                       modern_cast_expr, special_function, simple_type )
             priority ( call_expr, field_expr, ptr_field_expr)
           }

/*
group stat {
             reuse   ( CmmItem )
             include ( stat, flexible_stat, declaration, member_item )
             exclude ( nested_stat, tail_stat,
                       constructor_declaration, constructor_item,
                       condition, condition_declaration, condition_value, condition_item,
                       parameter_item, // <-- important
                       parameter_declaration, plain_parameter, value_parameter )
             priority ( simple_stat, simple_declaration, simple_item )
           }
*/

/* --------------------------------------------------------------------- */

struct CmmArtificialStat : CmmStat { }
group artificial { reuse ( CmmArtificialStat ) }
artificial { artificial, word_stat,         CmmWordStat:CmmArtificialStat, kind = wordStat }
artificial { artificial, text_stat,         CmmTextStat:CmmArtificialStat, kind = textStat }
artificial { artificial, eol_stat,          CmmEolStat:CmmArtificialStat, kind = eolStat }
artificial { artificial, indent_stat,       CmmIndentStat:CmmArtificialStat, kind = indentStat }
artificial { artificial, unindent_stat,     CmmUnindentStat:CmmArtificialStat, kind = unindentStat }
artificial { artificial, new_line_stat,     CmmNewLineStat:CmmArtificialStat, kind = newLineStat }
artificial { artificial, empty_line_stat,   CmmEmplyLineStat:CmmArtificialStat, kind = emptyLineStat }
artificial { artificial, destroy_stat,      CmmDestroyStat:CmmArtificialStat, kind = destroyStat }   // lifetime lowering (cmm-classes.cc)
artificial { artificial, return_clean_stat, CmmReturnCleanStat:CmmArtificialStat, kind = returnCleanStat }   // lifetime lowering: return value, then cleanup
artificial { artificial, temp_init_stat,    CmmTempInitStat:CmmArtificialStat, kind = tempInitStat }   // lower_cond_temps: c ? A : B of a C-- class
struct CmmWordStat
{ 
   string text;
}

struct CmmTextStat
{ 
   string text;
}

/* explicit destruction of a local object at a block exit or before a jump
   (inserted by lower_lifetime, not produced by the parser) */
struct CmmDestroyStat
{
   CmmSimpleDecl * var;
}

/* return e; in a function that has managed local variables and a non-scalar result
   (lower-lifetime.cc): the value is computed first, then the cleanup list (CmmDestroyStat
   items) runs, then the function returns. Not produced by the parser. */
struct CmmReturnCleanStat
{
   CmmExpr * return_expr;
   CmmItemSect * cleanup;
}

/* c ? A : B of a C-- class (lower_cond_temps, lower-lifetime.cc): the hidden variable var
   (temp_storage - zeroed place, no constructor) is initialized here as T var = A; would be;
   from is a declaration outside the tree with the initializer (init or construction_list)
   and the type of var. Not produced by the parser. */
struct CmmTempInitStat
{
   CmmSimpleDecl * var;
   CmmSimpleDecl * from;
   int elem;   // 0: cela promenna, k > 0: prvek k - 1 pole (T a [] = { x, y })
}

/* --------------------------------------------------------------------- */

< execute_on_choose
     on_binary_expr :
        // postfix_expr,
        pm_expr,
        multiplicative_expr,
        additive_expr,
        shift_expr,
        relational_expr,
        equality_expr,
        and_expr,
        exclusive_or_expr,
        inclusive_or_expr,
        logical_and_expr,
        logical_or_expr,
        assignment_expr,
        comma_expr >

// cecko: novy uzel vyrazu jednou (typ, pozdeji nahrada uzlu - bod 7 planu); reference na promennou
< execute_on_new
     on_new_expr :
        unary_expr,   // inc_expr, minus_expr ... (ne postfix_expr - ten ma vlastni)
        postfix_expr,
        cast_expr,
        pm_expr,
        multiplicative_expr,
        additive_expr,
        shift_expr,
        relational_expr,
        equality_expr,
        and_expr,
        exclusive_or_expr,
        inclusive_or_expr,
        logical_and_expr,
        logical_or_expr,
        assignment_expr,
        comma_expr >

// lambda expression: the node is replaced by the construction of an object of its class
< execute_on_new
     on_lambda_value :
        lambda_value >

< predicate_on_choose
     is_binary_expression :
        // postfix_expr,
        pm_expr,
        multiplicative_expr,
        additive_expr,
        shift_expr,
        relational_expr,
        equality_expr,
        and_expr,
        exclusive_or_expr,
        inclusive_or_expr,
        logical_and_expr,
        logical_or_expr,
        assignment_expr,
        comma_expr >

< predicate_on_choose
     is_postfix_expression :
        postfix_expr >

< predicate_on_choose
     is_cast_expression :
        cast_expr >

< execute_on_end on_ident_expr : ident_expr >
< execute_on_end on_int_value : int_value >
< execute_on_end on_real_value : real_value >
< execute_on_end on_char_value : char_value >
< execute_on_end on_string_value : string_value >
< execute_on_end on_this_expr : this_expr >
< execute_on_end on_subexpr_expr : subexpr_expr >

< execute_on_end on_modern_cast_expr : modern_cast_expr >
< execute_on_end on_typeid_expr : typeid_expr >
< execute_on_end on_type_name : type_name >
< execute_on_end on_simple_type : simple_type >
< execute_on_end on_const_specifier : const_specifier >
< execute_on_end on_volatile_specifier : volatile_specifier >
< execute_on_end on_decl_specifier : decl_specifier >

< execute_on_end on_index_expr : index_expr >
< execute_on_end on_call_expr : call_expr >
< execute_on_end on_field_expr : field_expr >
< execute_on_end on_ptr_field_expr : ptr_field_expr >
< execute_on_end on_post_inc_expr : post_inc_expr >
< execute_on_end on_post_dec_expr : post_dec_expr >

< execute_on_end on_bit_not_expr : bit_not_expr >
< execute_on_end on_inc_expr : inc_expr >
< execute_on_end on_dec_expr : dec_expr >
< execute_on_end on_deref_expr : deref_expr >
< execute_on_end on_addr_expr : addr_expr >
< execute_on_end on_plus_expr : plus_expr >
< execute_on_end on_minus_expr : minus_expr >
< execute_on_end on_log_not_expr : log_not_expr >
< execute_on_end on_sizeof_expr : sizeof_expr >
< execute_on_end on_allocation_expr : allocation_expr >
< execute_on_end on_deallocation_expr : deallocation_expr >
< execute_on_end on_throw_expr : throw_expr >
< execute_on_end on_return_stat : return_stat >
< execute_on_end on_do_stat : do_stat >
< execute_on_end on_close_extern : extern_declaration >   // cecko: podminka (konverzni operator, bod 7.7)
< execute_on_end on_member_initializer_end : member_initializer >   // cecko: : x (a) po argumentech (bod 7.5)   // cecko: prevod hodnoty na typ vysledku (bod 7.5)

/* --------------------------------------------------------------------- */

literals // identifiers for literals
{
   LPAREN     : '(' ;
   RPAREN     : ')' ;
   LBRACKET   : '[' ;
   RBRACKET   : ']' ;
   LBRACE     : '{' ;
   RBRACE     : '}' ;

   DOT        : '.'  ;
   ARROW      : "->" ;
   SCOPE      : "::" ;
   SCOPE_STAR : "::*" ; // cecko: int (T::*mf) (int) - ukazatel na metodu

   LOG_NOT    : '!' ;
   BIT_NOT    : '~' ;

   INC        : "++"  ;
   DEC        : "--"  ;

   DOT_STAR   : ".*"  ;
   ARROW_STAR : "->*" ;

   STAR       : '*' ;
   SLASH      : '/' ;
   MOD        : '%' ;

   PLUS       : '+' ;
   MINUS      : '-' ;

   SHL        : "<<" ;
   SHR        : ">>" ;

   LESS             : '<'  ;
   GREATER          : '>'  ;
   LESS_OR_EQUAL    : "<=" ;
   GREATER_OR_EQUAL : ">=" ;

   EQUAL            : "==" ;
   UNEQUAL          : "!=" ;

   BIT_AND    : '&' ;
   BIT_XOR    : '^' ;
   BIT_OR     : '|' ;

   LOG_AND    : "&&" ;
   LOG_OR     : "||" ;

   ASSIGN         : '='   ;
   MUL_ASSIGN     : "*="  ;
   DIV_ASSIGN     : "/="  ;
   MOD_ASSIGN     : "%="  ;
   PLUS_ASSIGN    : "+="  ;
   MINUS_ASSIGN   : "-="  ;
   SHL_ASSIGN     : "<<=" ;
   SHR_ASSIGN     : ">>=" ;
   BIT_AND_ASSIGN : "&="  ;
   BIT_XOR_ASSIGN : "^="  ;
   BIT_OR_ASSIGN  : "|="  ;

   QUESTION   : '?' ;
   COMMA      : ',' ;

   COLON      : ':' ;
   SEMICOLON  : ';' ;
   DOTS       : "..." ;
   ATTR_OPEN  : "[[" ;
}

/* --------------------------------------------------------------------- */

identifier <primitive> <identifier> :
  <symbol IDENT> <function readIdent> ;

number <primitive>:
  <symbol NUMBER> <function readNumber> ;

real_number <primitive>:
  <symbol REAL_NUMBER> <function readReal> ;

character_literal <primitive>:
  <symbol CHAR_LITERAL> <function readQuotedCharAsString> ;

string_literal <primitive>:
  <symbol STRING_LITERAL> <function readQuotedString> ;

/* --------------------------------------------------------------------- */

/* simple name */

simple_name <CmmSimpleName:CmmName, kind=simpleName>:
   id:identifier 
   <execute on_simple_name>;

/* base name */

global_variant <select CmmName>: /* auxiliary */
   simple_name |
   special_function ;

global_name <CmmGlobalName:CmmName, kind=globalName>:
   "::"
   inner_name:global_variant ;

base_variant <select CmmName>: /* auxiliary */
   global_name |
   simple_name |
   special_function ;

base_name <return CmmName>: /* auxiliary */
   base_variant
   <execute on_base_name> ;

/* compound name */

destructor_name <CmmDestructorName:CmmName, kind=destructorName>:
   "~"
   inner_name:simple_name ;

cont_variant <select CmmName>: /* auxiliary */
   simple_name |
   special_function |
   destructor_name ;

cont_name <CmmCompoundName:CmmName, kind=compoundName>: 
   <store left:CmmName>
   <no_space> "::" <no_space>
   right:cont_variant
   <execute on_cont_name> ;

/* template name */

template_name <CmmTemplateName:CmmName, kind=templateName>:
   <store left:CmmName>
   template_args:template_arg_list
   <execute on_template_name> ;

field_name <choose CmmName>: 
   field_scoped_name
   (
      { is_template_name (CmmName) }?
      template_name
      <execute on_base_name> // !?
   )*;

/* cecko: p->Base::f () - metoda baze bez virtualniho volani */
field_scoped_name <choose CmmName>:
   field_start
   (
      cont_name
      <execute on_base_name>
   )* ;

/* cecko: a.operator== (b), this->operator= (x) - explicitni volani operatoru (Qt 2);
   p->~T () - explicit call of a destructor (lower_placement in comp.cc: p->__cm_destroy ()) */
field_start <select CmmName>: /* auxiliary */
   simple_name |
   special_function |
   destructor_name ;

/* qualified name */

qualified_name <choose CmmName>:
   base_name
   (
      cont_name
      <execute on_base_name>
   |
      { is_template_name (CmmName) }?
      template_name
      <execute on_base_name>
   )* ;

/*
new_qualified_name <choose CmmName>:
   base_variant
   (
      <execute on_base_name> // !?
      cont_name
   |
      { is_template_name (CmmName) }?
      <execute on_base_name>
      template_name
   )* ;
*/

/* --------------------------------------------------------------------- */

/* primary expression */

primary_expr <select CmmExpr>:
   ident_expr |
   int_value |
   real_value |
   char_value |
   string_value |
   this_expr |
   lambda_value |
   subexpr_expr ;

ident_expr <return CmmName>:
   qualified_name ;

int_value <CmmIntValue:CmmExpr, kind=intValue>:
   value:number ;

real_value <CmmRealValue:CmmExpr, kind=realValue>:
   value:real_number ;

char_value <CmmCharValue:CmmExpr, kind=charValue>:
   value:character_literal ;

string_value <CmmStringValue:CmmExpr, kind=stringValue>:
   value:string_literal
   ( cont:string_cont );

string_cont <CmmStringCont, kind=stringCont>:
   ( <new_line> <add> string_item )* ;

string_item <CmmStringItem, kind=stringItem>:
   value:string_literal ;

this_expr <CmmThisExpr:CmmExpr, kind=thisExpr>:
   "this" ;

/* lambda expression (2026-12-16; before: only [] { } and [&] { }, read and not compiled)

      [ captures ] ( parameters ) mutable -> type { body }

   captures: =  &  this  name  & name, separated by commas; the parameters, mutable and the
   type of the result may be left out. The parser makes a class of the expression (the
   captured variables are its members, the body is its operator ()) and the expression
   becomes the construction of an object of that class: on_lambda_value, cmm-lambda.cc,
   docs/lambda.md. So no other part of the compiler meets the node CmmLambdaExpr. */

lambda_value <select CmmExpr>:
   lambda_expr ;

lambda_expr <CmmLambdaExpr:CmmExpr, kind=lambdaExpr>:
   '['
   captures:lambda_capture_list
   ']'
   <execute on_open_lambda>
   (
      '(' <set has_parameters = true>
      parameters:parameter_declaration_list
      ')'
   )?
   <execute on_lambda_parameters>
   ( "mutable" <set a_mutable = true> )?
   ( "->" result_type:type_id )?
   body:compound_stat
   <execute on_close_lambda> ;

lambda_capture_list <CmmLambdaCaptures, kind=lambdaCaptures>:
   (
      <add> lambda_capture
      ( ',' <add> lambda_capture )*
   )? ;

lambda_capture <CmmLambdaCapture, kind=lambdaCapture>:
   '=' <set by_copy = true>                               // [=]: the variables the body names, copied
   |
   '&' <set by_reference = true> ( name:identifier )?     // [&]: referenced, [&x]: x referenced
   |
   "this" <set a_this = true>
   |
   name:identifier ;                                      // [x]: x copied

subexpr_expr <CmmSubexprExpr:CmmExpr, kind=subexprExpr>:
   '(' param:expr ptr:ptr_specifier_list ')' ; // cecko: ptr - pretypovani (int *) a, (const void *) p

/* postfix expression */

postfix_start <select CmmExpr>:
   primary_expr | 
   modern_cast_expr |
   typeid_expr |
   type_name |
   simple_type |
   const_specifier |
   volatile_specifier |
   decl_specifier ; // !? last - important

modern_cast_expr <CmmModernCastExpr:CmmExpr, kind=modernCastExpr>:
   ( "dynamic_cast"       <set cast_kind = dynamicCast> |
     "static_cast"        <set cast_kind = staticCast>  |
     "const_cast"         <set cast_kind = constCast>   |
     "reinterpret_cast"   <set cast_kind = reinterpreterCast> )
   '<' <no_space> type:type_id <no_space> '>'
   '(' param:expr ')' ;

typeid_expr <CmmTypeidExpr:CmmExpr, kind=typeidExpr>:
   "typeid"
   '('
   value:expr
   ')' ;

postfix_expr <choose CmmExpr>:
   postfix_start
   (
      index_expr |
      call_expr |
      // NO brace_call_expr: expr { ... } je with_stat na urovni prikazu (bloky s vlastnikem, obsluhy signalu)
      // group_expr |
      field_expr |
      ptr_field_expr |
      post_inc_expr |
      post_dec_expr
   )* ;

index_expr <CmmIndexExpr:CmmPostfixExpr, kind=indexExpr>:
   <store left:CmmExpr>
   '[' param_list:expr_list ']' ; // !?

call_expr <CmmCallExpr:CmmPostfixExpr, kind=callExpr>:
   <store left:CmmExpr>
   '(' param_list:expr_list ')' ;

group_expr <CmmGroupExpr:CmmPostfixExpr, kind=groupExpr>:
   <store left:CmmExpr>
   '{' param_list:statement_list '}' ; // !?

field_expr <CmmFieldExpr:CmmAccessExpr, kind=fieldExpr>:
   <store left:CmmExpr>
   <no_space> '.' <no_space>
   field_name:field_name ; // !?

ptr_field_expr <CmmPtrFieldExpr:CmmAccessExpr, kind=ptrFieldExpr>:
   <store left:CmmExpr>
   <no_space> "->" <no_space>
   field_name:field_name ; // !?

post_inc_expr <CmmPostIncExpr:CmmPostfixExpr, kind=postIncExpr>:
   <store left:CmmExpr>
   "++" ;

post_dec_expr <CmmPostDecExpr:CmmPostfixExpr, kind=postDecExpr>:
   <store left:CmmExpr>
   "--" ;

// expr_list <CmmExprList, kind=exprList>:
expr_list <CmmItemSect>:
   (
       <add> versatile_expr
       ( ',' <add> versatile_expr )*
   )? ;

/* unary expression */

unary_expr <select CmmExpr>:
   inc_expr |
   dec_expr |
   deref_expr |
   addr_expr |
   plus_expr |
   minus_expr |
   bit_not_expr |
   log_not_expr |
   sizeof_expr |
   noexcept_expr |
   allocation_expr |
   deallocation_expr |
   throw_expr |
   postfix_expr ;  // !? last - important

inc_expr <CmmIncExpr:CmmUnaryExpr, kind=incExpr>:
   "++" param:cast_expr ;

dec_expr <CmmDecExpr:CmmUnaryExpr, kind=decExpr>:
   "--" param:cast_expr ;

deref_expr <CmmDerefExpr:CmmUnaryExpr, kind=derefExpr>:
   '*' param:cast_expr ;

addr_expr <CmmAddrExpr:CmmUnaryExpr, kind=addrExpr>:
   '&' param:cast_expr ;

plus_expr <CmmPlusExpr:CmmUnaryExpr, kind=plusExpr>:
   '+' param:cast_expr ;

minus_expr <CmmMinusExpr:CmmUnaryExpr, kind=minusExpr>:
   '-' param:cast_expr ;

bit_not_expr <CmmBitNotExpr:CmmUnaryExpr, kind=bitNotExpr>:
   '~' <execute on_middle_bit_not_expr> param:cast_expr ;

log_not_expr <CmmLogNotExpr:CmmUnaryExpr, kind=logNotExpr>:
   '!' param:cast_expr ;

sizeof_expr <CmmSizeofExpr:CmmUnaryExpr, kind=sizeofExpr>:
   "sizeof"
   ( "..." <set a_pack = true> )? // sizeof ... (Args)
    value:unary_expr ;

/* cecko: noexcept (vyraz) - jen v hlavickach (import), generatory ho neznaji */
noexcept_expr <CmmNoexceptExpr:CmmUnaryExpr, kind=noexceptExpr>:
   "noexcept"
   '(' param:expr ')' ;

/* new */

/* new T (args), new T [n]; new (p) T (args) - placement: the object is constructed at the
   address p (the parser hook on_new_expr makes it the call p->__cm_construct (args), see
   lower_placement in comp.cc); new (T) alone is read as place without a type (not supported) */
allocation_expr <CmmNewExpr:CmmUnaryExpr, kind=newExpr>:
   "new"
   (
      place:subexpr_expr          // (first: the printer of the product tests place first)
      ( type1:new_type_id )?
   |
      type1:new_type_id
   )
   (
      '(' init_list:expr_list ')'
   )? ;

new_type_id <CmmNewTypeId, kind=newTypeId>:
   type_spec:type_specifiers
   ptr:ptr_specifier_list
   ( <add> allocation_array_limit )* ;

allocation_array_limit <CmmNewArrayLimit, kind=newArrayLimit>:
   '[' value:expr ']'  ;

/* delete */

deallocation_expr <CmmDeleteExpr:CmmUnaryExpr, kind=deleteExpr>:
   // ( "::" <set a_global = true> )?
   "delete"
   ( '[' ']' <set a_array = true> )?
   param:cast_expr ;

/* cast expression */

cast_expr <choose CmmExpr>:
   unary_expr
   (
      <new CmmCastExpr:CmmExpr>
      <store left:CmmExpr>
      <set kind=castExpr>
      right:cast_expr
   )? ;

/* pm expression */

pm_expr <choose CmmExpr>:
   cast_expr
   (
      <new CmmBinaryExpr>
      <store left:CmmExpr>
      ( ".*"  <set kind=dotMemberExpr> |
        "->*" <set kind=arrowMemberExpr> )
      right:cast_expr
   )* ;

/* arithmetic and logical expressions */

multiplicative_expr <choose CmmExpr>:
   pm_expr
   (
      <new CmmBinaryExpr>
      <store left:CmmExpr>
      ( '*' <set kind=mulExpr> |
        '/' <set kind=divExpr> |
        '%' <set kind=modExpr> )
      right:pm_expr
   )* ;

additive_expr <choose CmmExpr>:
   multiplicative_expr
   (
      <new CmmBinaryExpr>
      <store left:CmmExpr>
      ( '+' <set kind=addExpr> |
        '-' <set kind=subExpr> )
      right:multiplicative_expr
   )* ;

shift_expr <choose CmmExpr>:
   additive_expr
   (
      <new CmmBinaryExpr>
      <store left:CmmExpr>
      ( "<<" <set kind=shlExpr> |
        ">>" <set kind=shrExpr> )
      right:additive_expr
   )* ;

relational_expr <choose CmmExpr>:
   shift_expr
   (
      <new CmmBinaryExpr>
      <store left:CmmExpr>
      ( '<'  <set kind=ltExpr> |
        '>'  <set kind=gtExpr> |
        "<=" <set kind=leExpr> |
        ">=" <set kind=geExpr> )
      right:shift_expr
   )* ;

equality_expr <choose CmmExpr>:
   relational_expr
   (
      <new CmmBinaryExpr>
      <store left:CmmExpr>
      ( "==" <set kind=eqExpr> |
        "!=" <set kind=neExpr> )
      right:relational_expr
   )* ;

and_expr <choose CmmExpr>:
   equality_expr
   (
      <new CmmBinaryExpr>
      <store left:CmmExpr>
      ( '&' <set kind=bitAndExpr> ) // cecko: bez zavorek gram operator nevypisuje
      right:equality_expr
   )* ;

exclusive_or_expr <choose CmmExpr>:
   and_expr
   (
      <new CmmBinaryExpr>
      <store left:CmmExpr>
      ( '^' <set kind=bitXorExpr> ) // cecko: bez zavorek gram operator nevypisuje
      right:and_expr
   )* ;

inclusive_or_expr <choose CmmExpr>:
   exclusive_or_expr
   (
      <new CmmBinaryExpr>
      <store left:CmmExpr>
      ( '|' <set kind=bitOrExpr> )
      right:exclusive_or_expr
   )* ;

logical_and_expr <choose CmmExpr>:
   inclusive_or_expr
   (
      <new CmmBinaryExpr>
      <store left:CmmExpr>
      ( "&&" <set kind=logAndExpr> )
      right:inclusive_or_expr
   )* ;

logical_or_expr <choose CmmExpr>:
   logical_and_expr
   (
      <new CmmBinaryExpr>
      <store left:CmmExpr>
      ( "||" <set kind=logOrExpr> )
      right:logical_and_expr
   )* ;

/* conditional and assignment expression */

assignment_expr <choose CmmExpr>:
   logical_or_expr // !?
   (
      <new CmmAssignmentExpr:CmmBinaryExpr, kind=assignmentExpr>
      <store left:CmmExpr>
      ( '='   <set kind=assignExpr>    |
        "+="  <set kind=addAssignExpr> |
        "-="  <set kind=subAssignExpr> |
        "*="  <set kind=mulAssignExpr> |
        "/="  <set kind=divAssignExpr> |
        "%="  <set kind=modAssignExpr> |
        "<<=" <set kind=shlAssignExpr> |
        ">>=" <set kind=shrAssignExpr> |
        "&="  <set kind=andAssignExpr> |
        "^="  <set kind=xorAssignExpr> |
        "|="  <set kind=orAssignExpr>  |
        '?'   <set kind=condExpr> ( middle:assignment_expr )? <execute on_cond_middle> ':' )   // (a ?: b of GNU: comp.cc)
      right:assignment_expr // cecko: a ? b : c ? d : e,  a = b = c (pravostranna asociativita)
   )? ;

/* expression */

comma_expr <choose CmmExpr>:
   assignment_expr
   (
      <new CmmCommaExpr:CmmBinaryExpr>
      <store left:CmmExpr>
      ( ',' <set kind=commaExpr> ) // cecko: bez zavorek gram operator nevypisuje
      right:assignment_expr
   )* ;

expr <return CmmExpr>:
   comma_expr
   <execute on_expr> ;

/* constant expression */

const_expr <return CmmExpr>:
   assignment_expr ;

/* --------------------------------------------------------------------- */

/* statement */

stat <select CmmItem>:

   flexible_stat |
   empty_stat |
   compound_stat |
   if_stat |
   while_stat |
   do_stat |
   for_stat |
   switch_stat |
   case_stat |
   default_stat |
   break_stat |
   continue_stat |
   return_stat |
   goto_stat |
   try_stat |
   class_declaration | // local class or union: union U { double d; quint64 u; };
   enum_declaration | // cecko: lokalni vycet a typedef
   typedef_declaration |
   extern_declaration | // --lib-headers: extern T f (); in a block from a macro (comp.cc parse_stat)
   using_declaration ; // cecko: using std::swap; using namespace N; ve funkci

nested_stat <return CmmItem>: /* statement with different output indentation */
   <indent>
   stat
   <unindent> ;

tail_stat <return CmmItem>: /* statement with different output indentation (after else) */
   <indent>
   stat
   <unindent> ;

/* statements */

empty_stat <CmmEmptyStat:CmmStat, kind=emptyStat>:
   ';' ;

compound_stat <CmmCompoundStat:CmmStat, kind=compoundStat>:
   '{'
   <indent>
   <execute on_open_compound_statement>
   body: statement_list
   <execute on_close_compound_statement>
   <unindent>
   '}' ;

statement_list <CmmItemSect> :
   ( <new_line> <execute on_declaration> <add> stat )* ;

if_stat <CmmIfStat:CmmStat, kind=ifStat>:
   "if"
   '(' cond:condition ')'
   <execute on_open_if_statement>
   then_stat:nested_stat
   (
      <silent>
      <new_line>
      "else"
      <execute on_else_statement>   // (the statement after else is going to be read: lower-lifetime.cc, the hooks)
      else_stat:tail_stat
   )?
   <execute on_close_if_statement> ;

while_stat <CmmWhileStat:CmmStat, kind=whileStat>:
   "while"
   '(' cond:condition ')'
   <execute on_open_while_statement>
   body:nested_stat
   <execute on_close_while_statement> ;

do_stat <CmmDoStat:CmmStat, kind=doStat>:
   "do"
   <execute on_open_do_statement>   // (the loop is open before its body is read: lower-lifetime.cc, the hooks)
   body:nested_stat
   "while" '(' cond_expr:expr ')' ';' ;

for_stat <CmmForStat:CmmStat, kind=forStat>:
   "for"
   '('
   ( from_expr:condition )?
   (
      ':'
      iter_expr:expr
   |
      ';'
      (cond_expr:expr)?
      ';'
      (step_expr:expr)?
   )
   ')'
   <execute on_open_for_statement>
   body:nested_stat
   <execute on_close_for_statement> ;

switch_stat <CmmSwitchStat:CmmStat, kind=switchStat>:
   "switch"
   '(' cond:condition ')'
   <execute on_open_switch_statement>
   body:nested_stat
   <execute on_close_switch_statement> ;

case_stat <CmmCaseStat:CmmStat, kind=caseStat>:
   "case" case_expr:expr
   ( "..." case_high:expr )?   // case '0' ... '7': of GNU (a source of C)
   ':' ;

default_stat <CmmDefaultStat:CmmStat, kind=defaultStat>:
   "default" ':' ;

break_stat <CmmBreakStat:CmmStat, kind=breakStat>:
   "break" ';' ;

continue_stat <CmmContinueStat:CmmStat, kind=continueStat>:
   "continue" ';' ;

return_stat <CmmReturnStat:CmmStat, kind=returnStat>:
   "return"
   (
      return_expr:expr
   |
      return_list:initializer_list // cecko: return {a, b}; (jen v hlavickach - import)
   )?
   ';' ;

goto_stat <CmmGotoStat:CmmStat, kind=gotoStat>:
   "goto" goto_lab:identifier ';' ;

/* simple statement */

flexible_stat <choose CmmItem>:
   expr
   (
      { is_label_stat (CmmItem) }? // cecko: navesti  again:
      label_stat
   |
      { is_simple_stat (CmmItem) }?
      simple_stat
   |
      { is_with_stat (CmmItem) }?
      with_stat
   |
      { is_constructor (CmmItem) }?
      constructor_declaration
   |
      simple_declaration
   ) ;

simple_stat <CmmSimpleStat:CmmStat, kind=simpleStat>:
   <store inner_expr:CmmExpr>
   <execute on_open_simple_stat>
   ';'
   <execute on_simple_statement>;

label_stat <CmmLabelStat:CmmStat, kind=labelStat>:
   <store inner_expr:CmmExpr>
   <no_space> ':' ;

with_stat <CmmWithStat:CmmStat, kind=withStat>:
   <store inner_expr:CmmExpr>
   <execute on_open_with_stat>
   body:compound_stat
   <execute on_close_with_stat> ;

/* ---------------------------------------------------------------------- */

versatile_expr <select CmmItem>:
   assignment_expr |

   compound_stat |
   if_stat |
   while_stat |
   do_stat |
   for_stat |
   switch_stat |

   class_declaration |
   enum_declaration |

   case_stat |
   default_stat |
   break_stat |
   continue_stat |
   return_stat |
   goto_stat |
   try_stat | 
   
   typedef_declaration |
   friend_declaration |

   namespace_declaration |
   using_declaration |

   extern_declaration |
   template_declaration ;
  
/* ---------------------------------------------------------------------- */

/* declaration specifiers */

decl_specifier <CmmDeclSpec:CmmExpr, kind=declSpec>:
   (
      (
        "inline"   <set a_inline = true> |
        "virtual"  <set a_virtual = true> |
        "explicit" <set a_explicit = true> |
        "constexpr" <set a_constexpr = true> |   // cecko: promenna => const (on_decl_specifier), funkce beze zmeny
        "mutable"  <set a_mutable = true> |
        // "extern"   <set a_extern = true> |
        "static"   <set a_static = true> |
        // "auto"     <set a_auto = true> |
        "register" <set a_register = true>
      )
      (
        "inline"   <set a_inline = true> |
        "virtual"  <set a_virtual = true> |
        "explicit" <set a_explicit = true> |
        "constexpr" <set a_constexpr = true> |
        "friend"   <set a_friend = true> |       // constexpr friend ... (friend first: friend_declaration)
        "mutable"  <set a_mutable = true> |
        "static"   <set a_static = true> |
        "register" <set a_register = true>
      )*
   )?
   ( "~" <set a_destructor = true> <execute on_middle_decl_specifier> )?
   <execute on_decl_class>   // static union { ... } x; - the class is read here (comp.cc, decl_class)
   type_spec:type_specifiers ;

/* const / volatile */

const_specifier <CmmConstSpecifier:CmmExpr, kind=constSpec>:
   "const"
   <execute on_const_class>   // const union { ... } x;
   type_spec:type_specifiers ;

volatile_specifier <CmmVolatileSpecifier:CmmExpr, kind=volatileSpec>:
   "volatile"
   type_spec:type_specifiers ;

/* simple type */
   
simple_type <CmmSimpleType:CmmExpr, kind=simpleType>:
   (
      // cecko: samotne signed / unsigned = signed int / unsigned int (a_int v on_simple_type)
      "signed" <set a_signed = true>
      (
         "short" <set a_short=true> ( "int" <set a_int = true> )? |   // unsigned short int
         "long"  <set a_long=true> ( "long" <set a_long_long=true> ( "int" <set a_int = true> )? | "int" <set a_int = true> )? |
         "char"  <set a_char = true> |
         "int"   <set a_int = true>
      )? |

      "unsigned" <set a_unsigned = true>
      (
         "short" <set a_short=true> ( "int" <set a_int = true> )? |   // unsigned short int
         "long"  <set a_long=true> ( "long" <set a_long_long=true> ( "int" <set a_int = true> )? | "int" <set a_int = true> )? |
         "char"  <set a_char = true> |
         "int"   <set a_int = true>
      )? |

      "short"    <set a_short=true>
         (
            "int"      <set a_int = true> |
            "unsigned" <set a_unsigned = true> |
            "signed"   <set a_signed = true>
         )? |

      "long"     <set a_long=true>
         (
            "long"   <set a_long_long=true> ( "int" <set a_int = true> )? |
            "double" <set a_long_double=true> |
            "int"      <set a_int = true> |
            "unsigned" <set a_unsigned = true> ( "int" <set a_int = true> )? |   // long unsigned int
            "signed"   <set a_signed = true> ( "int" <set a_int = true> )?
         )? |

      "bool"     <set a_bool = true>   |
      "char"     <set a_char = true>   |
      "wchar_t"  <set a_wchar = true>  |
      "int"      <set a_int = true>    |
      "float"    <set a_float = true>  |
      "double"   <set a_double = true> |
      "void"     <set a_void = true>
   ) ;

/* typename */

type_name <CmmTypename:CmmExpr, kind=typeName>:
   "typename"
   qual_name:qualified_name ;

/* type specifiers */

type_specifiers <select CmmType>:
   simple_type |
   ident_expr | 
   type_name |
   const_specifier |
   volatile_specifier ;

/* ---------------------------------------------------------------------- */

/* pointer declarator */

pointer_declarator <CmmPointerDeclarator:CmmDeclarator, kind=pointerDeclarator>:
   '*'
   cv_spec:cv_specifier_list
   ( "..." <set a_pack = true> )? // Args * ... args
   inner_declarator:declarator ;

/* reference declarator */

reference_declarator <CmmReferenceDeclarator:CmmDeclarator, kind=referenceDeclarator>:
   ( '&' <set a_rvalue = true> | "&&" <set a_rrvalue = true> ) // T && x - jako reference (boef)
   cv_spec:cv_specifier_list
   ( "..." <set a_pack = true> )? // Args && ... args
   inner_declarator:declarator ;

cv_specifier_list <CmmCvSpecifier, kind=cvSpecifier>:
   (
      "const" <set cv_const = true>
   |
      "volatile" <set cv_volatile = true>
   )* ;

/* basic, empty and nested declarator */

basic_declarator <CmmBasicDeclarator:CmmDeclarator, kind=basicDeclarator>:
   qual_name:qualified_name
   ( // cecko: int (T::*mf) (int) - qual_name je trida, comp.cc member_pointer => int (*mf) (T *, int)
      "::*" <set member_pointer = true>
      cv_spec:cv_specifier_list
      inner_declarator:declarator
   )? ;

empty_declarator <CmmEmptyDeclarator:CmmDeclarator, kind=emptyDeclarator>:
   ;

nested_declarator <CmmNestedDeclarator:CmmDeclarator, kind=nestedDeclarator>:
   '('
   inner_declarator:declarator
   ')' ;

/* array declarator */

array_declarator <CmmArrayDeclarator:CmmDeclarator, kind=arrayDeclarator>:
   <store inner_declarator:CmmDeclarator>
   '['
   ( lim:expr )?
   ']' ;

/* function declarator */

function_declarator <CmmFunctionDeclarator:CmmDeclarator, kind=functionDeclarator>:
   <store inner_declarator:CmmDeclarator>
   '('
   <execute on_open_function_params> // cecko: T::f (TT * p) - typy ze tridy T
   parameters:parameter_declaration_list
   <execute on_close_function_params>
   ')'
   ( "const" <set a_const = true> )?
   ( "volatile" <set a_volatile = true> )?
   ( '&' <set a_lvalue_this = true> | "&&" <set a_rvalue_this = true> )? // cecko: f () const &
   ( "override" <set a_override = true> )?
   (
      "noexcept" <set a_noexcept = true>
      ( '(' noexcept_expr:expr ')' )?
   )?
   ( "override" <set a_override2 = true> )?
   ( exception_spec:exception_specification )? ;

/* entry declarator - start of declarator */

entry_declarator <select CmmDeclarator>: /* auxiliary */
   basic_declarator |
   nested_declarator |
   empty_declarator ;

/* continue declarator - array or function continuation of declarator */

continue_declarator <choose CmmDeclarator>: /* auxiliary */
   entry_declarator
   (
      array_declarator |
      function_declarator
   )* ;

/* declarator */

declarator <select CmmDeclarator>:
   pointer_declarator |
   reference_declarator |
   continue_declarator ;

/* simple declarator */

simple_declarator <return CmmDeclarator>:
   declarator
   <execute on_simple_declarator> ;

/* common declarator */

common_declarator <return CmmDeclarator>:
   declarator ;

/* constructor declarator */

constructor_declarator <return CmmDeclarator>: 
   constructor_declarator_detail;
   
constructor_declarator_detail <CmmConstructorDeclarator:CmmDeclarator, kind=constructorDeclarator>: 
   '('
   <execute on_open_ctor_params>   // implicitni hodnoty parametru se neodkladaji (comp.cc)
   parameters:parameter_declaration_list
   <execute on_close_ctor_params>
   ')'
   ( "const" <set a_const = true> )? // cecko: operator T () const
   (
      "noexcept" <set a_noexcept = true>
      ( '(' noexcept_expr:expr ')' )?
   )?
   ( "override" <set a_override = true> )? // ~T () override;
   ( exception_spec:exception_specification )? ;

/* pointer specifiers */

ptr_specifier <CmmPtrSpecifier, kind=ptrSpecifier>:
   ( '&' <set ref_sprc = true> | '*' )
   cv_spec:cv_specifier_list
   ;

ptr_specifier_list <CmmPtrSpecifierSect, kind=ptrSpecifierSect>:
   ( <add> ptr_specifier )* ;

/* ---------------------------------------------------------------------- */

/* parameter declarations */

parameter_declaration_list <CmmItemSect>:
   (
      <add> parameter_declaration
      ( ',' <add> parameter_declaration )*
   )? ;

parameter_declaration <select CmmItem>:
    plain_parameter | 
    dots_parameter ;
      
plain_parameter <CmmSimpleDecl>: 
   type_spec:expr
   ( "..." <set a_pack = true> )? // cecko: Args ... args
   declarator:common_declarator
   <execute on_initializer>
   ( init:initializer )?
   attr:attr_list
   <execute on_parameter_item> ; // cecko: jako on_simple_item, ale bez zapisu do vnejsiho rozsahu

dots_parameter <CmmDotsParam:CmmItem, kind=dotsParam>:
   "..." ;

/* ---------------------------------------------------------------------- */

/* type id */

type_id <CmmTypeid>:
   type_spec:type_specifiers
   declarator:common_declarator ;

/* ---------------------------------------------------------------------- */

/* initializer */

initializer <CmmInitializer, kind=initializerKind>:
   '='
   (
      "default" <set a_default = true> | // cecko: metoda = default / = delete
      "delete" <set a_delete = true> |
      value:initializer_item
   ) ;

initializer_item <select CmmInitItem>:
   designated_initializer |
   simple_initializer |
   initializer_list ;

/* a source of C: .name = value and [index] = value in a list (getToken gives [index] as
   . __cm_index (index)); on_init_list takes the nodes out of the list again - the values stay,
   those of an array at their places, those of a structure with their names (cmm_init_field) */
designated_initializer <CmmInitDesignated:CmmInitItem, kind=initDesignated>:
   '.'
   name:identifier
   ( '(' index:const_expr ')' )?
   ( '.' sub_name:identifier )?   // .a.b = value (sa_handler of sigaction is ._signal_handlers._handler)
   '='
   value:initializer_item ;

simple_initializer <CmmInitSimple:CmmInitItem, kind=initSimple>:
   inner_expr:assignment_expr ;

initializer_list <CmmInitList:CmmInitItem, kind=initList>:
   '{'
   <indent>
   (
      <add> initializer_item
      (
         ','
         <new_line>
         ( <add> initializer_item )? // cecko: { a, b, } - carka za poslednim prvkem
      )*                             // (vypis seznamu: ToCpp::send_initializer_list)
   )?
   <unindent>
   <execute on_init_list>
   '}' ;

/* ---------------------------------------------------------------------- */

/* attributes */

attr_item <CmmAttr, kind=attrKind>:
   attr_expr:assignment_expr ;

attr_group <CmmAttrGroup, kind=attrGroup>:
   "[["
   <add> attr_item
   (
      ','
      <add> attr_item
   )*
   ']' <no_space> ']' ; // cecko: ne "]]" - lexer by tak cetl a [b [i]]

attr_list <CmmAttrSect, kind=attrSect>:
   ( <add> attr_group )* ;

/* ---------------------------------------------------------------------- */

/* simple declaration */

simple_declaration <CmmSimpleDecl, kind=simpleDecl>:
   <store type_spec:CmmExpr>

   <execute on_open_simple_declaration>
   declarator:simple_declarator
   ( ':' width:logical_or_expr )? // cecko: bitove pole (sirka se nepouziva)
   <execute on_initializer>   // ve tride = hodnota nestaticke polozky odlozi (comp.cc)
   (
      { is_deferred_init (CmmSimpleDecl) }?
      <set a_deferred_init = true>   // hodnota preskocena (parse_deferred ji doplni)
   |
      ( init:initializer )?
   )
   attr:attr_list 
   <execute on_simple_item>
   
   continue_block:continue_list

   (
      ';'
   |
      <execute on_open_function>   // ve tride telo odlozi (preskoci, parsuje se po } tridy - comp.cc)
      <new_line>
      (
         { is_deferred_body (CmmSimpleDecl) }?
         <set a_deferred = true>   // telo preskocene (parse_deferred ho doplni)
      |
         body:compound_stat
      )
      <execute on_close_function>
   )
   
   <execute on_simple_declaration> ;

continue_list <CmmItemSect>:
   ( ',' <add> continue_item )* ;

continue_item <return CmmItem>:
   continue_declaration ;

continue_declaration <CmmSimpleDecl>:
   declarator:simple_declarator
   ( ':' width:logical_or_expr )?
   ( init:initializer )?
   attr:attr_list
   <execute on_continue_declaration> ; // cecko: int a, b; - b do rozsahu (on_simple_item)

/* constructor declaration */

constructor_declaration <CmmConstructorDecl : CmmSimpleDecl, kind=constructorDecl>:
   <store type_spec:CmmExpr>
   
   <execute on_open_constructor_declaration>
   declarator:constructor_declarator
   attr:attr_list 
   
   <execute on_simple_item>
   (
      ( // cecko: T () = default; T (const T &) = delete; (clen se vynecha - on_stop_class); ~T () = 0;
         '=' <set a_assign = true>
         ( pure_value:number <set a_pure = true> | "delete" <set a_delete = true> | "default" <set a_default = true> )
      )?
      ';'
   |
      <execute on_open_function>   // ve tride seznam : x (a) i telo odlozi (comp.cc)
      (
         { is_deferred_body (CmmSimpleDecl) }?
         <set a_deferred = true>   // seznam i telo preskocene (parse_deferred)
      |
         (
           ':'
           <new_line>
           ctor_init:ctor_initializer
         )?
         <new_line>
         body:compound_stat
      )
      <execute on_close_function>
   )
   <execute on_simple_declaration> ;
   
/* condition  */

condition <choose CmmItem>:
   expr
   (
      { is_expression (CmmItem) }?
      condition_value
   |
      condition_declaration
   ) ;

condition_declaration <CmmSimpleDecl>:
   <store type_spec:CmmExpr>
   declarator:simple_declarator
   // NO ( ':' width:const_expr )?
   ( init:initializer )?
   attr:attr_list // !?
   <execute on_simple_item> ;

condition_value <CmmSimpleStat>:
   <store inner_expr:CmmExpr> ;

/* ---------------------------------------------------------------------- */

/* declaration */

declaration_list <CmmItemSect> <start>:
   <execute on_declaration_list> 
   ( 
      <execute on_declaration> 
      <add> declaration 
      <execute on_added_declaration> 
      <new_line>
   )* ;

declaration <select CmmItem>:

   flexible_stat |
   empty_stat |

   compound_stat |
   if_stat |
   while_stat |
   do_stat |
   for_stat |
   switch_stat |

   class_declaration |
   enum_declaration |

   typedef_declaration |
   friend_declaration |

   namespace_declaration |
   using_declaration |

   extern_declaration |
   template_declaration ;

/* ---------------------------------------------------------------------- */

/* namespace declaration */

namespace_declaration <CmmNamespace:CmmScope, kind=namespaceDecl>:
   <execute on_start_namespace>
   "namespace"
   name:identifier
   attr:attr_list
   <execute on_namespace>
   <new_line>
   '{'
      <execute on_open_namespace>
      <new_line>
      <indent>
      members:declaration_list
      <unindent>
      <execute on_close_namespace>
   '}'
   <execute on_stop_namespace> ;

/* using declaration */

using_declaration <CmmUsing:CmmDecl, kind=usingDecl>:
   "using"
   (
      "namespace" <set a_namespace = true>
   |
      "typename" <set a_typename = true> // using typename Base <T>::Node;
   )?
   qual_name:qualified_name
   ( '=' alias_type:type_id )? // cecko: using X = T; (jako typedef)
   <execute on_using>
   ';' ;

/* linkage declaration */

extern_declaration <CmmExtern:CmmDecl, kind=externDecl>:
   "extern"
   ( language:string_literal )?
   <execute on_open_extern>   // cecko: extern "C" / "C++" - pocitadla pro semantiku v parseru (bod 7)
   (
      '{' members:declaration_list '}'
   |
      inner_declaration:declaration
   ) ;

/* typedef declaration */

typedef_declaration <CmmTypedef:CmmDecl, kind=typedefDecl>:
   "typedef"
   <execute on_open_typedef>
   type_spec:typedef_type
   declarator:simple_declarator
   <execute on_typedef>
   ';' ;

/* cecko: typedef struct { ... } X;  typedef enum { ... } Y;  (hlavicky C, asm/asmlist.h) */

typedef_type <select CmmType>:
   type_specifiers |
   class_declaration | // jmeno a ';' jsou nepovinne
   enum_declaration ;


/* friend declaration */

friend_declaration <CmmFriend:CmmDecl, kind=friendDecl>:
   "friend"
   inner_declaration:declaration ;

/* ---------------------------------------------------------------------- */

/* enum */

enum_declaration <CmmEnum:CmmScope, kind=enumDecl>:
   <execute on_start_enum>
   "enum"
   // cecko: enum class / enum struct E : int { ... } - polozky jen v rozsahu E (E::x)
   (
      "class" <set a_scoped = true>
   |
      "struct" <set a_scoped = true>
   )?
   ( name:identifier )? // cecko: typedef enum { ... } X;
   ( ':' base_type:type_specifiers )?
   <execute on_enum>
   (
      <new_line>
      '{'
         <execute on_open_enum>
         <indent>
         enum_items:enum_list
         <unindent>
         <new_line>
         <execute on_close_enum>
      '}'
    )?
    ( ';' )? // cecko: v typedef nasleduje jmeno typu
    <execute on_stop_enum> ;

enum_list <CmmEnumSect, kind=enumSect>:
   (
      <add> enumerator
      ( ',' ( <add> enumerator )? )*   // cecko: carka za posledni polozkou
   )? ;

enumerator <CmmEnumItem : CmmDecl, kind=enumItem>:
   <new_line>
   name:identifier
   <execute on_enum_item>
   ( '=' init_value:const_expr )? ;

/* ---------------------------------------------------------------------- */

/* class */

class_declaration <CmmClass:CmmScope, kind=classDecl>:
   <execute on_start_class>
   (
      "class"  <set style = classStyle> |
      "struct" <set style = structStyle> |
      "union"  <set style = unionStyle>
   )
   (
      name:identifier // cecko: typedef struct { ... } X;
      (
         "::" <execute on_class_qualifier>   // class Outer::Inner { ... } - nested class outside
         name:identifier
      )*
   )?
   <execute on_class_name>   // library header: < ... > of a specialization is skipped (comp.cc)
   (
      { is_skipped_spec (CmmClass) }?
      <set a_skipped_spec = true>
   |
      (
         '<'
            template_params:template_param_list
         '>'
      )?
   )
   attr:attr_list
   <execute on_class>
   (
      ( ':' base_list:base_specifier_list )?
      <new_line>
     '{'
        <execute on_open_class>
        <indent>
        members:member_list
        <unindent>
        <execute on_close_class>
     '}'
   )?
   ( ';' )? // cecko: v typedef nasleduje jmeno typu
   <execute on_stop_class> ;

/* members */

member_visibility <CmmMemberVisibility:CmmItem, kind=visibilityKind>:
   ( "private"   <set access = privateAccess> |
     "protected" <set access = protectedAccess> |
     "public"    <set access = publicAccess> )
   <execute on_member_visibility>
   <no_space> ':' ;

member_item <select CmmItem>:

   member_visibility |

   flexible_stat |
   empty_stat |

   compound_stat |
   if_stat |
   while_stat |
   for_stat |

   class_declaration |
   enum_declaration |

   typedef_declaration |
   friend_declaration |

   using_declaration |
   template_declaration ;

member_list <CmmItemSect>:
   ( 
      <execute on_declaration> 
      <execute on_start_member_item> 
      <add> member_item 
      <execute on_added_declaration> 
      <new_line> 
   )* ;

/* base specification */

base_specifier_list <CmmBaseSect, kind=baseSect>:
   <add> base_specifier
   ( ',' <add> base_specifier )* ;

base_specifier <CmmBaseItem, kind=baseItem>:
   ( "virtual" <set a_virtual = true> )?
   ( "private"   <set access = privateBase> |
     "protected" <set access = protectedBase> |
     "public"    <set access = publicBase> |
                 <set access = unknownBase> )
   from_cls:qualified_name ;

/* constructor initializer */

ctor_initializer <CmmCtorInitializer, kind=ctorInitializer>:
   <indent>
   <add> member_initializer
   (
      ','
      <new_line>
      <add> member_initializer
   )*
   <unindent> ;

member_initializer <CmmMemberInitializer, kind=memberInitializer>:
   simp_name:simple_name // !? qualified_name
   <execute on_member_initializer>
   ( targs:template_arg_list )? // cecko: baze sablony : QMap <Key, T> (other)
   (
      '{' <set a_brace = true> // cecko: : x {a, b}
      params:expr_list
      '}'
   |
      '('
      params:expr_list
      ')'
   ) ;

/* ---------------------------------------------------------------------- */

/* special member functions */

conversion_specifiers <CmmConvSpec, kind=convSpec>: // !?
   type_spec:type_specifiers
   ptr_spec:ptr_specifier_list ;

special_function <CmmSpecialFuction:CmmName, kind=specialName>:
   "operator"
   (
      conv:conversion_specifiers

   | "new"    <set spec_new=true>    ( '[' ']' <set spec_new_array=true> )?
   | "delete" <set spec_delete=true> ( '[' ']' <set spec_delete_array=true> )?

   | "+" <set spec_add=true>
   | "-" <set spec_sub=true>
   | "*" <set spec_mul=true>
   | "/" <set spec_div=true>
   | "%" <set spec_mod=true>
   | "^" <set spec_xor=true>
   | "&" <set spec_and=true>
   | "|" <set spec_or=true>
   | "~" <set spec_not=true>

   | "!"  <set spec_log_not=true>
   | "="  <set spec_assign=true>
   | "<"  <set spec_lt=true>
   | ">"  <set spec_gt=true>
   | "+=" <set spec_add_assign=true>
   | "-=" <set spec_sub_assign=true>
   | "*=" <set spec_mul_assign=true>
   | "/=" <set spec_div_assign=true>
   | "%=" <set spec_mod_assign=true>

   | "^="  <set spec_xor_assign=true>
   | "&="  <set spec_and_assign=true>
   | "|="  <set spec_or_assign=true>
   | "<<"  <set spec_shl=true>
   | ">>"  <set spec_shr=true>
   | ">>=" <set spec_shr_assign=true>
   | "<<=" <set spec_shl_assign=true>
   | "=="  <set spec_eq=true>
   | "!="  <set spec_ne=true>

   | "<="  <set spec_le=true>
   | ">="  <set spec_ge=true>
   | "&&"  <set spec_log_and=true>
   | "||"  <set spec_log_or=true>
   | "++"  <set spec_inc=true>
   | "--"  <set spec_dec=true>
   | ","   <set spec_comma=true>
   | "->*" <set spec_member_deref=true>
   | "->"  <set spec_deref=true>

   | "(" ")" <set spec_call=true>
   | "[" "]" <set spec_index=true>
   ) ;

/* ---------------------------------------------------------------------- */

/* template declaration */

template_declaration <CmmTemplate:CmmDecl, kind=templateDecl>:
   "template"
   (
      '<'
         <execute on_open_template_list>    // > ends a default value, >> are two brackets
         params:template_param_list
         <execute on_close_template_list>
      '>'
   )?
   <execute on_template_params> // cecko: Box <T> uz uvnitr deklarace tridy Box
   inner_declaration:declaration
   <execute on_template_declaration> ;

template_param_list <CmmTemplateParamSect, kind=templateParamSect>:
   (
      <add> template_param
      ( ',' <add> template_param )*
   )? ;

/* template parameter */

template_param <select CmmTemplateParam, kind=templateParam>:
   template_type_param |
   template_normal_param ;

template_type_param <CmmTemplateTypeParam:CmmTemplateParam, kind=templateTypeParam>:
   (
      "template" '<' params:template_param_list '>'
   )?
   (
      "class" <set a_class = true>
   |
      "typename" <set a_typename = true>
   )
   ( "..." <set a_variadic = true> )? // cecko: typename ... Args
   ( simp_name:simple_name )?
   ( '=' default_type:type_id )? ; // cecko: typename U = T

template_normal_param <CmmTemplateNormalParam:CmmTemplateParam, kind=templateNormalParam>:
   type_spec:type_specifiers
   ( "..." <set a_pack = true> )? // template <int ... I>
   declarator:common_declarator
   ( '=' init:shift_expr )? ; // !?

/* template arguments */

template_arg_list <CmmTemplateArgSect, kind=templateArgSect>:
   '<'
   <execute on_open_template_args>    // > and , end an argument (comp.cc is_binary_expression)
   (
      <add> template_arg
      ( ',' <add> template_arg )*
   )?
   <execute on_close_template_args>
   '>' ;

template_arg <CmmTemplateArg, kind=templateArg>:
   // value:shift_expr; // !?
   (
      const_value:int_value   // netypovy argument Arr <int, 4> (sablony v AST)
   |
      value:parameter_declaration // !?
   ) ;

/* ---------------------------------------------------------------------- */

/* try statement */

try_stat <CmmTryStat:CmmStat, kind=tryStat>:
   "try"
   <new_line>
   body:compound_stat
   handlers:handler_list ;

handler_list <CmmHandlerSect, kind=handlerSect>:
   <add> handler
   ( <add> handler )* ;

handler <CmmHandlerItem, kind=handlerItem>:
   <new_line>
   "catch"
   '('
   (
      type_spec:type_specifiers
      declarator:common_declarator
   |
      "..." <set dots=true>
   )
   ')'
   <new_line>
   body:compound_stat ;

/* throw expression */

throw_expr <CmmThrowExpr:CmmUnaryExpr, kind=throwExpr>:
   "throw" (inner_expr:assignment_expr)? ;

/* exception specification */

exception_specification <CmmExceptionSect, kind=exceptionSect>:
   "throw"
   '('
   (
      <add> exception_specification_item
      ( ',' <add> exception_specification_item )*
   )?
   ')' ;

exception_specification_item <CmmExceptionItem, kind=exceptionItem>:
   type:type_id ;

/* ---------------------------------------------------------------------- */

/* kate: indent-width 1; show-tabs true; replace-tabs true; remove-trailing-spaces all */
