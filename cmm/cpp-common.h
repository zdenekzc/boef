/* cpp-common.h - tridy C++ (Qt5) v C--: analyza nezavisla na generatoru (c2c-cpp.cc,
   instr-asm.cc): atributy z pluginu gcc, typy, vyber pretizene funkce a operatoru,
   konverze, kandidati, vindex, tabulky trid C++ odvozenych v C-- */

#ifndef CPP_COMMON_H
#define CPP_COMMON_H

#include "comp.h"
#include "cmm-classes.h"

OPEN_NAMESPACE

enum CppKind { T_VOID, T_INT, T_REAL, T_BOOL, T_CHAR, T_CLASS, T_OTHER };

class CppType
{
public:
   CppKind kind;
   CmmClass * cls;      // T_CLASS
   string base;         // jmeno zakladniho typu v C (int, unsigned long, char, ...)
   int ptr;             // pocet *
   bool ref;            // &
   bool is_const;       // const zakladniho typu
   bool is_enum;        // library header: enum (passed as int; an int value does not convert to it)
   CmmEnum * en = nullptr;   // is_enum: the enum (nullptr = not known)
   bool is_flags;       // library header: QFlags <E> (passed as int; made of enum values)
   CppType () : kind (T_OTHER), cls (nullptr), base (""), ptr (0), ref (false), is_const (false),
                is_enum (false), is_flags (false) { }
};

enum CppArgKind { A_INT, A_REAL, A_BOOL, A_STR, A_NULL, A_PTR, A_OBJ, A_OTHER };

class CppArg
{
public:
   CppArgKind kind;
   CmmClass * cls;      // A_PTR, A_OBJ
   string base;         // A_INT: jmeno typu
   bool zero;           // celociselna konstanta 0
   bool lvalue;
   bool is_enum;        // value of an enum (item, a | b of items, variable of an enum or QFlags type)
   CmmEnum * en = nullptr;   // is_enum: the enum of the value (nullptr = not known, or flags)
   CppArg () : kind (A_OTHER), cls (nullptr), base (""), zero (false), lvalue (false), is_enum (false) { }
};

/* kontext: generator nastavi pred analyzou (implicitni this v metode tridy C--) */
extern CmmClass * cpp_current_class;
bool cpp_const_method (CmmSimpleDecl * f);
/* library class: an object needs a call of its default constructor / of its destructor (declared,
   or implicit and not trivial: virtual table, bases and members that need it) */
bool cpp_needs_default_ctor (CmmClass * cls);
bool cpp_needs_dtor (CmmClass * cls);
string cpp_special_symbol (CmmClass * cls, string code);   // "C1Ev", "D2Ev": _ZN7QWidgetD2Ev
/* Qt 4: QFlags <E> declares a copy constructor, so the ABI passes and returns it by address
   (in Qt 5 it is trivial - an int in a register) */
bool cpp_flags_by_ref ();
bool cpp_flags_param (CmmSimpleDecl * p);     // parameter QFlags <E> or const QFlags <E> & of such a library
bool cpp_flags_result (CmmSimpleDecl * f);    // method of a library class that returns QFlags <E> by value
extern CmmClass * cmm_lib_qflags;             // the class template QFlags of the library headers (comp.cc)   // T f () const
extern bool cpp_current_const;   // the compiled method is const (implicit this: const overloads first)
extern Sequence <CmmClass *> cpp_classes;                 // tridy C++ (collect_cpp)
extern Dictionary <CmmBasic *, bool> cpp_enums;          // vycty trid C++
extern Sequence <CmmSimpleDecl *> cpp_operators;          // operatory mimo tridy

bool attr_match (CmmAttr * a, string name);
CmmAttr * find_attr (CmmAttrSect * sect, string name);
void cpp_foreign_class (CmmClass * cls);   // a class made from the linked symbols (comp-foreign.cc) is a class of C++
string attr_text (CmmExpr * e);
string attr_value (CmmAttrSect * sect, string name);
bool is_cpp_class (CmmClass * cls);        // a class of C++: one of the two kinds below
bool is_imported_class (CmmClass * cls);   // the attribute size (the gcc plugin, comp-foreign.cc) - stays
bool is_lib_class (CmmClass * cls);        // a class of a library header with a computed layout
bool cpp_header_kind (CmmClass * cls);     // declared in a library header, or (-fone-class) any class with --lib-headers
long cpp_vindex (CmmSimpleDecl * f);
string cpp_symbol (CmmDecl * decl);
bool cpp_is_function (CmmDecl * decl);   // function of C++ (plugin: has a symbol; library header: any)
bool cpp_nontrivial (CmmClass * cls);
string cpp_size (CmmClass * cls);
string cpp_align (CmmClass * cls);
string cpp_copy_symbol (CmmClass * cls, bool assign);
CmmBinaryExpr * cpp_lib_operator_expr (CmmCallExpr * call);   // operator == (a, b) of a header: a == b
CmmExpr * cpp_lib_move_arg (CmmExpr * e);   // std::move (x) of a header: x
void cpp_lib_require_layout (CmmClass * cls);   // error: object of a library class without a computed layout   // copy constructor / copy assignment operator
long cpp_base_offset (CmmClass * from, CmmClass * to);
void cpp_base_type (CmmItem * spec, CppType & t);
void cpp_declarators (CmmDeclarator * d, CppType & t);
CppType cpp_param_type (CmmSimpleDecl * p);
CppType cpp_result_type (CmmSimpleDecl * f);
void cpp_from_type (CmmType * type, CppType & t);
string cpp_c_type (CppType & t);
bool cpp_is_object (CppType & t);       // objekt tridy C++ (ne ukazatel)
bool cpp_sret (CppType & t);
bool cpp_func_sret (CmmSimpleDecl * f);   // i wrapper cw_ s objektem
bool cpp_varargs (CmmSimpleDecl * f);
void cpp_params (CmmSimpleDecl * f, Sequence <CmmSimpleDecl *> & result);
CmmExpr * strip_parens (CmmExpr * e);
CmmEnumItem * cpp_enum_item (CmmExpr * e);
CmmClass * cpp_ctor_class (CmmExpr * left);
string cpp_decl_op (CmmSimpleDecl * f);
bool cpp_has_arrow_op (CmmExpr * obj);   // obj->member with an object (QPointer <T>): its operator ->
string cpp_special_op (CmmSpecialFuction * sf);   // operator of the name: "+", "="
string cpp_kind_op (CmmKind k);
CmmClass * cpp_new_class (CmmName * name);           // class of new T (also by a typedef)
CppArg cpp_arg (CmmExpr * e);
CppArg cpp_arg_compute (CmmExpr * e);
int cpp_score (CppType & p, CppArg & a, bool convert);
CmmSimpleDecl * cpp_conversion (CmmClass * to, CppArg & a);
void cpp_candidates (CmmClass * cls, string name, bool ctors, Sequence <CmmSimpleDecl *> & out);
void cpp_args (CmmItemSect * list, Sequence <CmmExpr *> & result);
void cpp_op_candidates (CmmClass * cls, string op, Sequence <CmmSimpleDecl *> & out);
CmmSimpleDecl * cpp_select (Sequence <CmmSimpleDecl *> & cands, Sequence <CmmExpr *> & args);
CmmSimpleDecl * cpp_resolve_common (CmmCallExpr * call);
CmmClass * cpp_called_object (CmmCallExpr * call);       // obj (args): class of the function object
CmmSimpleDecl * cpp_conv_operator (CmmClass * from, CppType & p);   // operator T () of the class for the type p
CmmSimpleDecl * cpp_truth_operator (CmmClass * from);              // operator bool / T * / int () for a condition
bool cpp_trivial_assign (CmmClass * cls, int depth);   // implicit operator = that copies the bytes
bool cpp_user_assign (CmmClass * cls, int depth);   // operator = declared in the class, a base or a member object
bool cpp_bytes_assign (CmmClass * cls);             // its assignment is a copy of bytes
CmmExpr * cpp_make_call (CmmExpr * obj, CmmSimpleDecl * f, CmmExpr * arg);   // obj.f (arg) with the chosen method
CmmExpr * cpp_unary_call (CmmExpr * e);        // *obj, ++ obj, obj ++ with an object: the call of the operator, or nullptr
void cpp_fix_arrow (CmmAccessExpr * access);   // obj->member with an object: (obj.operator-> ())->member
CmmSimpleDecl * cpp_resolve_index (CmmIndexExpr * ix);   // a [i]: operator [] of a C++ class, nullptr = none
CmmSimpleDecl * cpp_resolve_op_common (CmmBinaryExpr * b, bool & member);
CmmSimpleDecl * cpp_resolve_source_op (CmmExpr * e, Sequence <CmmSimpleDecl *> & ops);   // an operator outside of classes in the compiled source
CmmClass * cpp_object_class_common (CmmExpr * obj, bool ptr);
CmmSimpleDecl * cpp_user_result_func (CmmCallExpr * call);
CmmSimpleDecl * cpp_dtor (CmmClass * cls);
CmmClass * cpp_base_class_common (CmmClass * cls);
CmmClass * cpp_root_class_common (CmmClass * cls);   // over classes of the source too (--lib-headers)
CmmClass * cpp_lookup_class (CmmClass * cls);
string cpp_class_attr (CmmClass * cls, string name);
CmmSimpleDecl * cpp_overridden (CmmClass * base, CmmSimpleDecl * m);
bool cpp_result_hidden (CmmSimpleDecl * f);   // the result through a hidden first argument (this is in rsi)
void cpp_secondary_vptrs (CmmClass * base, Sequence <CmmClass *> & classes, Sequence <int> & offsets,
                          Sequence <int> & points);   // QPaintDevice v QWidget (atribut vptr)
CmmSimpleDecl * cpp_select_score (Sequence <CmmSimpleDecl *> & cands, Sequence <CmmExpr *> & args, int & result_score);

/* ======================================================================

   Plan volani pro generatory instrukci (instr-asm.cc): strom uzlu, generator ho jen
   vykona - docasne objekty v ramci, destruktory na konci celeho vyrazu

   ====================================================================== */

enum CppNodeKind
{
   CN_VALUE,    // hodnota vyrazu C-- (prevod na ptype; ukazatel + offset k bazi)
   CN_ADDR,     // adresa lvalue C-- (objekt, int & argc) + offset
   CN_ZERO,     // nula (vychozi hodnota {}, trivialni objekt z nul - cls)
   CN_CALL,     // volani funkce C++ (symbol)
   CN_CTOR      // docasny objekt tridy cls konstruktorem func (hodnota = adresa)
};

enum CppResKind { CR_VOID, CR_INT, CR_REAL, CR_TRIVIAL, CR_SRET, CR_REF,
                  CR_FLAGS };   // QFlags <E> with a copy constructor (Qt 4): hidden address of an int

class CppNode
{
public:
   CppNodeKind kind;
   CmmExpr * expr;          // CN_VALUE, CN_ADDR
   CppType ptype;           // typ parametru (CN_VALUE: prevod, objekt trivialni hodnotou)
   long offset;             // posun k bazi (CN_VALUE ukazatel, CN_ADDR)
   CmmSimpleDecl * func;    // CN_CALL, CN_CTOR
   string symbol;           // jmeno symbolu (i bez func: copy, assign)
   CppNode * self;          // this (adresa) nebo nullptr
   Sequence <CppNode *> args;
   CppResKind res;
   CppType rtype;           // typ vysledku
   CmmClass * cls;          // objekt: CN_CTOR, CN_ZERO, CR_TRIVIAL, CR_SRET
   long vindex;             // >= 0: virtualni metoda pres vtable
   bool by_value;           // argument: trivialni objekt hodnotou (registry podle ABI)
   bool spill = false;      // argument QFlags <E> of Qt 4: the int is stored to a temporary, its address is passed
   bool keep_addr = false;  // result of type T & (scalar): the address is wanted, not the value
   bool varargs;            // za pevnymi parametry argumenty ... (printf)

   CppNode () : kind (CN_VALUE), expr (nullptr), offset (0), func (nullptr), symbol (""), self (nullptr),
                res (CR_VOID), cls (nullptr), vindex (-1), by_value (false), varargs (false) { }
};

void cpp_collect_reset ();                             // before the parsing of the program (cmm-front.cc)
void cpp_collect_common (CmmItemSect * list);          // extern "C++" => cpp_classes ... (odebere blok)
void cpp_collect_items_common (CmmItemSect * list);
void cpp_collect_lib_item (CmmItem * item);             // declaration of a library header (cmm.bin -isystem)
void cpp_scan_common (CmmItemSect * list);           // prvni faze: totez bez odebrani bloku
bool cpp_is_cpp_expr (CmmExpr * e);                     // vyraz resi plan (volani, operator, new ...)
CppNode * cpp_plan_expr (CmmExpr * e, bool addr);       // nullptr = neni C++
CppNode * cpp_plan_call (CmmCallExpr * call, bool addr);
CppNode * cpp_plan_op (CmmBinaryExpr * b, bool addr);
CppNode * cpp_plan_assign (CmmBinaryExpr * b);
CppNode * cpp_plan_addr (CmmExpr * e);
CppNode * cpp_plan_index (CmmIndexExpr * ix);        // a [i]: operator [] of a C++ class
CppNode * cpp_plan_arg (CppType & p, CmmExpr * e);
CppNode * cpp_plan_ctor (CmmClass * cls, Sequence <CmmExpr *> & args);
CppNode * cpp_plan_init (CmmClass * cls, CmmExpr * value, Sequence <CmmExpr *> & construction);
long cpp_plan_temp_bytes (CppNode * n);                // misto pro docasne objekty planu
long cpp_class_exact (CmmClass * cls);                  // size of an object (not rounded)
long cpp_class_bytes (CmmClass * cls);                  // velikost objektu (atribut size, na 8 bajtu)

CLOSE_NAMESPACE

#endif
