
/* minipas.g - zjednoduseny Pascal pro KDevelop plugin kpascal.
   Vychazi z /abc/grm/lang/pas.g a /abc/gibbon/src/pas/pas.g. */

options
{
   common_header = minipas_data;
   common_name = minipas_data;
   lexer_name = minipas_lexer;
   lexer_class = MiniPasLexer;
   parser_name = minipas_parser;
   parser_class = MiniPasParser;
   product_name = minipas_product;
   product_class = MiniPasProduct;
   basic_type = MiniPasBasic;
   mark_type = CmmMark;
   automatic_namespace = true;
   lexer_super_class = EnvInput;
   product_super_class = TextOutput;
   conv_func_prefix = to;
   conv_func_remove = MiniPas;
}

extension lexer_include
{
#include "minipas_parser_support.h"
}

extension common_include
{
#include "sequence.h"
#include "minipas_decl.h"
}

extension product_include
{
#include "textio.h"
}

< enum MiniPasAccess { PublicAccess, PrivateAccess, ProtectedAccess, PublishedAccess } >
< enum MiniPasModuleKind { ProgramModule, UnitModule, LibraryModule } >
< enum MiniPasParamMode { ValueParam, VarParam, ConstParam, OutParam } >
< enum MiniPasExprKind { EmptyExpr, IdentifierExpr, NumberExpr, StringExpr,
                         BooleanExpr, NilExpr, UnaryExpr, BinaryExpr, CallExpr,
                         FieldExpr, IndexExpr } >
< enum MiniPasOperator { NoOp, ParenthesesOp, NotOp, PlusOp, MinusOp,
                         MulOp, DivOp, IntDivOp, ModOp, AndOp,
                         AddOp, SubOp, OrOp, EqOp, NeOp, LtOp, GtOp, LeOp, GeOp,
                         TrueOp, FalseOp } >
< enum MiniPasStatementKind { EmptyStat, ExpressionStat, AssignStat,
                              CompoundStat, IfStat, WhileStat, ForStat } >

struct MiniPasBasic <kind=basicKind>
{
   int src_file;
   int src_line;
   int src_col;
};

struct MiniPasItem : MiniPasBasic <kind=itemKind>
{
};

struct MiniPasItemSect : MiniPasItem <kind=itemSect>
{
};

struct MiniPasName : MiniPasItem <kind=nameItem>
{
   string name;
};

struct MiniPasUseDecl : MiniPasItem <kind=useDecl>
{
   string name;
   string path;
};

struct MiniPasVisibility : MiniPasItem <kind=visibilityKind>
{
   MiniPasAccess access;
};

struct MiniPasExpr : MiniPasItem <kind=expressionItem>
{
   MiniPasExprKind expr_kind;
   MiniPasOperator op;
   string name;
   string value;
   MiniPasExpr * left;
   MiniPasExpr * right;
   MiniPasItemSect * arguments;
};

struct MiniPasStatement : MiniPasItem <kind=statementItem>
{
   MiniPasStatementKind stat_kind;
   MiniPasExpr * expression;
   MiniPasExpr * second;
   MiniPasExpr * third;
   MiniPasItemSect * body;
   MiniPasStatement * statement;
   MiniPasStatement * else_statement;
   bool downto;
};

struct MiniPasType : MiniPasItem <kind=typeKind>
{
};

struct MiniPasAliasType : MiniPasType <kind=aliasType>
{
   string name;
};

struct MiniPasEnumItem : MiniPasItem <kind=enumItem>
{
   string name;
};

struct MiniPasEnumType : MiniPasType <kind=enumType>
{
};

struct MiniPasClassType : MiniPasType <kind=classType>
{
   string parent;
   MiniPasItemSect * members;
   bool with_body;
};

struct MiniPasTypeDecl : MiniPasItem <kind=typeDecl>
{
   string name;
   MiniPasType * definition;
};

struct MiniPasConstDecl : MiniPasItem <kind=constDecl>
{
   string name;
   string type_id;
   MiniPasExpr * value;
};

struct MiniPasVarDecl : MiniPasItem <kind=varDecl>
{
   MiniPasItemSect * names;
   string type_id;
   MiniPasExpr * init;
};

struct MiniPasParamDecl : MiniPasItem <kind=paramDecl>
{
   MiniPasParamMode mode;
   MiniPasItemSect * names;
   string type_id;
   MiniPasExpr * init;
};

struct MiniPasQualifiedName : MiniPasItem <kind=qualifiedName>
{
   string first;
   string second;
};

struct MiniPasFuncDecl : MiniPasItem <kind=funcDecl>
{
   MiniPasQualifiedName * function_name;
   string result_type;
   bool is_function;
   bool forward;
   MiniPasItemSect * params;
   MiniPasItemSect * local;
   MiniPasItemSect * body;
};

struct MiniPasModule : MiniPasItem <kind=moduleDecl>
{
   MiniPasModuleKind module_kind;
   string name;
   MiniPasItemSect * interface_uses;
   MiniPasItemSect * implementation_uses;
   MiniPasItemSect * interface_decl;
   MiniPasItemSect * implementation_decl;
   MiniPasItemSect * init;
   MiniPasItemSect * finish;
};

literals
{
   DOT       : "." ;
   COMMA     : "," ;
   COLON     : ":" ;
   SEMICOLON : ";" ;
   RANGE     : ".." ;
   ASSIGN    : ":=" ;
   LPAREN    : "(" ;
   RPAREN    : ")" ;
   LBRACKET  : "[" ;
   RBRACKET  : "]" ;
   STAR      : "*" ;
   SLASH     : "/" ;
   PLUS      : "+" ;
   MINUS     : "-" ;
   EQUAL     : "=" ;
   UNEQUAL   : "<>" ;
   LESS      : "<" ;
   GREATER   : ">" ;
   LESS_OR_EQUAL    : "<=" ;
   GREATER_OR_EQUAL : ">=" ;
}

parser ;

identifier <primitive> <identifier> :
   <symbol IDENT> <function readIdent> ;

number <primitive> :
   <symbol NUMBER> <function readNumber> ;

real_number <primitive> :
   <symbol REAL_NUMBER> <function readReal> ;

string_literal <primitive> :
   <symbol STRING_LITERAL> <function readQuotedString> ;

/* --------------------------------------------------------------------- */
/* Vyrazy */

identifier_expr <MiniPasExpr> :
   name:identifier <set expr_kind=IdentifierExpr> ;

number_expr <MiniPasExpr> :
   value:number <set expr_kind=NumberExpr> ;

float_expr <MiniPasExpr> :
   value:real_number <set expr_kind=NumberExpr> ;

string_expr <MiniPasExpr> :
   value:string_literal <set expr_kind=StringExpr> ;

boolean_expr <MiniPasExpr> :
   ( "true" <set op=TrueOp> | "false" <set op=FalseOp> )
   <set expr_kind=BooleanExpr> ;

nil_expr <MiniPasExpr> :
   "nil" <set expr_kind=NilExpr> ;

sub_expr <MiniPasExpr> :
   '(' right:expr ')' <set expr_kind=UnaryExpr> <set op=ParenthesesOp> ;

primary_expr <select MiniPasExpr> :
   identifier_expr | number_expr | float_expr | string_expr |
   boolean_expr | nil_expr | sub_expr ;

argument_list <MiniPasItemSect> :
   ( <add> expression_entry ( ',' <add> expression_entry )* )? ;

postfix_expr <choose MiniPasExpr> :
   primary_expr
   (
      <new MiniPasExpr>
      <store left:MiniPasExpr>
      (
         '(' <set expr_kind=CallExpr> arguments:argument_list ')'
       |
         '.' <set expr_kind=FieldExpr> name:identifier
       |
         '[' <set expr_kind=IndexExpr> arguments:argument_list ']'
      )
   )* ;

not_expr <MiniPasExpr> :
   "not" right:factor <set expr_kind=UnaryExpr> <set op=NotOp> ;

plus_expr <MiniPasExpr> :
   '+' right:factor <set expr_kind=UnaryExpr> <set op=PlusOp> ;

minus_expr <MiniPasExpr> :
   '-' right:factor <set expr_kind=UnaryExpr> <set op=MinusOp> ;

factor <select MiniPasExpr> :
   not_expr | plus_expr | minus_expr | postfix_expr ;

term <choose MiniPasExpr> :
   factor
   (
      <new MiniPasExpr>
      <store left:MiniPasExpr>
      <set expr_kind=BinaryExpr>
      ( '*' <set op=MulOp> | '/' <set op=DivOp> |
        "div" <set op=IntDivOp> | "mod" <set op=ModOp> |
        "and" <set op=AndOp> )
      right:factor
   )* ;

simple_expr <choose MiniPasExpr> :
   term
   (
      <new MiniPasExpr>
      <store left:MiniPasExpr>
      <set expr_kind=BinaryExpr>
      ( '+' <set op=AddOp> | '-' <set op=SubOp> | "or" <set op=OrOp> )
      right:term
   )* ;

expr <choose MiniPasExpr> :
   simple_expr
   (
      <new MiniPasExpr>
      <store left:MiniPasExpr>
      <set expr_kind=BinaryExpr>
      ( '=' <set op=EqOp> | "<>" <set op=NeOp> |
        '<' <set op=LtOp> | '>' <set op=GtOp> |
        "<=" <set op=LeOp> | ">=" <set op=GeOp> )
      right:simple_expr
   )? ;

expression_entry <return MiniPasItem> :
   expr ;

/* --------------------------------------------------------------------- */
/* Prikazy */

simple_statement <choose MiniPasStatement> :
   expr
   (
      assignment_statement |
      expression_statement
   ) ;

assignment_statement <MiniPasStatement> :
   <store expression:MiniPasExpr> ':=' second:expr <set stat_kind=AssignStat> ;

expression_statement <MiniPasStatement> :
   <store expression:MiniPasExpr> <set stat_kind=ExpressionStat> ;

compound_statement <MiniPasStatement> :
   "begin" body:statement_list "end" <set stat_kind=CompoundStat> ;

if_statement <MiniPasStatement> :
   "if" expression:expr "then" statement:inner_statement
   ( "else" else_statement:inner_statement )?
   <set stat_kind=IfStat> ;

while_statement <MiniPasStatement> :
   "while" expression:expr "do" statement:inner_statement
   <set stat_kind=WhileStat> ;

for_statement <MiniPasStatement> :
   "for" expression:expr ":=" second:expr
   ( "to" <set downto=false> | "downto" <set downto=true> )
   third:expr "do" statement:inner_statement
   <set stat_kind=ForStat> ;

inner_statement <select MiniPasStatement> :
   compound_statement | if_statement | while_statement | for_statement |
   simple_statement ;

statement_entry <return MiniPasItem> :
   inner_statement ;

statement_list <MiniPasItemSect> :
   ( <add> statement_entry ( ';' ( <add> statement_entry )? )* )? ;

/* --------------------------------------------------------------------- */
/* Deklarace */

name_item <MiniPasName> :
   name:identifier ;

name_entry <return MiniPasItem> :
   name_item ;

name_list <MiniPasItemSect> :
   <add> name_entry ( ',' <add> name_entry )* ;

use_item <MiniPasUseDecl> :
   name:identifier ( "in" path:string_literal )? ;

use_entry <return MiniPasItem> :
   use_item ;

uses_section <MiniPasItemSect> :
   ( "uses" <add> use_entry ( ',' <add> use_entry )* ';' )? ;

const_decl <MiniPasConstDecl> :
   name:identifier ( ':' type_id:identifier )? '=' value:expr ';' ;

const_entry <return MiniPasItem> :
   const_decl ;

const_section <MiniPasItemSect> :
   "const" <add> const_entry ( <add> const_entry )* ;

alias_type <MiniPasAliasType> :
   name:identifier ;

enum_item <MiniPasEnumItem> :
   name:identifier ;

enum_entry <return MiniPasItem> :
   enum_item ;

enum_type <MiniPasEnumType> :
   '(' <add> enum_entry ( ',' <add> enum_entry )* ')' ;

visibility_item <MiniPasVisibility> :
   ( "private" <set access=PrivateAccess> |
     "protected" <set access=ProtectedAccess> |
     "public" <set access=PublicAccess> |
     "published" <set access=PublishedAccess> ) ;

class_member <select MiniPasItem> :
   visibility_item | var_decl | function_header ;

class_member_list <MiniPasItemSect> :
   ( <add> class_member )* ;

class_type <MiniPasClassType> :
   "class" ( '(' parent:identifier ')' )?
   ( members:class_member_list "end" <set with_body=true> )? ;

type_definition <select MiniPasType> :
   class_type | enum_type | alias_type ;

type_decl <MiniPasTypeDecl> :
   name:identifier '=' definition:type_definition ';' ;

type_entry <return MiniPasItem> :
   type_decl ;

type_section <MiniPasItemSect> :
   "type" <add> type_entry ( <add> type_entry )* ;

var_decl <MiniPasVarDecl> :
   names:name_list ':' type_id:identifier ( '=' init:expr )? ';' ;

var_entry <return MiniPasItem> :
   var_decl ;

var_section <MiniPasItemSect> :
   "var" <add> var_entry ( <add> var_entry )* ;

parameter_decl <MiniPasParamDecl> :
   ( "var" <set mode=VarParam> | "const" <set mode=ConstParam> |
     "out" <set mode=OutParam> | <set mode=ValueParam> )
   names:name_list ':' type_id:identifier ( '=' init:expr )? ;

parameter_entry <return MiniPasItem> :
   parameter_decl ;

formal_parameters <MiniPasItemSect> :
   ( '(' <add> parameter_entry ( ';' <add> parameter_entry )* ')' )? ;

qualified_name <MiniPasQualifiedName> :
   first:identifier ( '.' second:identifier )? ;

function_head <modify MiniPasFuncDecl> :
   ( "function" <set is_function=true> | "procedure" <set is_function=false> )
   function_name:qualified_name
   params:formal_parameters
   ( ':' result_type:identifier )?
   ';' ;

function_header <MiniPasFuncDecl> :
   <modify> function_head
   ( "forward" ';' <set forward=true> )? ;

function_implementation <MiniPasFuncDecl> :
   <modify> function_head
   (
      "forward" ';' <set forward=true>
    |
      local:declaration_list "begin" body:statement_list "end" ';'
   ) ;

declaration <select MiniPasItem> :
   const_section | type_section | var_section | function_implementation ;

declaration_list <MiniPasItemSect> :
   ( <add> declaration )* ;

interface_declaration <select MiniPasItem> :
   const_section | type_section | var_section | function_header ;

interface_declaration_list <MiniPasItemSect> :
   ( <add> interface_declaration )* ;

/* --------------------------------------------------------------------- */
/* Moduly */

unit_decl <MiniPasModule> :
   "unit" name:identifier <set module_kind=UnitModule> ';'
   "interface"
   interface_uses:uses_section
   interface_decl:interface_declaration_list
   "implementation"
   implementation_uses:uses_section
   implementation_decl:declaration_list
   ( "initialization" init:statement_list )?
   ( "finalization" finish:statement_list | "begin" init:statement_list )?
   "end" '.' ;

program_decl <MiniPasModule> :
   "program" name:identifier <set module_kind=ProgramModule> ';'
   implementation_uses:uses_section
   implementation_decl:declaration_list
   "begin" init:statement_list "end" '.' ;

library_decl <MiniPasModule> :
   "library" name:identifier <set module_kind=LibraryModule> ';'
   implementation_uses:uses_section
   implementation_decl:declaration_list
   "begin" init:statement_list "end" '.' ;

module_decl <select MiniPasModule> <start> :
   unit_decl | program_decl | library_decl ;
