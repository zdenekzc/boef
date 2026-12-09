/* cpp-common.h - tridy C++ (Qt5) v C--: analyza nezavisla na generatoru
   (instr-asm.cc): atributy z pluginu gcc, typy, vyber pretizene funkce a operatoru,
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
   CppType () : kind (T_OTHER), cls (nullptr), base (""), ptr (0), ref (false), is_const (false) { }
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
   CppArg () : kind (A_OTHER), cls (nullptr), base (""), zero (false), lvalue (false) { }
};

/* kontext: generator nastavi pred analyzou (implicitni this v metode tridy C--) */
extern CmmClass * cpp_current_class;
extern Sequence <CmmClass *> cpp_classes;                 // tridy C++ (collect_cpp)
extern Dictionary <CmmBasic *, bool> cpp_enums;          // vycty trid C++
extern Sequence <CmmSimpleDecl *> cpp_operators;          // operatory mimo tridy

bool attr_match (CmmAttr * a, string name);
CmmAttr * find_attr (CmmAttrSect * sect, string name);
string attr_text (CmmExpr * e);
string attr_value (CmmAttrSect * sect, string name);
bool is_cpp_class (CmmClass * cls);
long cpp_vindex (CmmSimpleDecl * f);
string cpp_symbol (CmmDecl * decl);
bool cpp_nontrivial (CmmClass * cls);
long cpp_base_offset (CmmClass * from, CmmClass * to);
void cpp_base_type (CmmItem * spec, CppType & t);
void cpp_declarators (CmmDeclarator * d, CppType & t);
CppType cpp_param_type (CmmSimpleDecl * p);
CppType cpp_result_type (CmmSimpleDecl * f);
void cpp_from_type (CmmType * type, CppType & t);
bool cpp_is_object (CppType & t);       // objekt tridy C++ (ne ukazatel)
bool cpp_varargs (CmmSimpleDecl * f);
void cpp_params (CmmSimpleDecl * f, Sequence <CmmSimpleDecl *> & result);
CmmExpr * strip_parens (CmmExpr * e);
CmmEnumItem * cpp_enum_item (CmmExpr * e);
CmmClass * cpp_ctor_class (CmmExpr * left);
string cpp_decl_op (CmmSimpleDecl * f);
string cpp_kind_op (CmmKind k);
CppArg cpp_arg (CmmExpr * e);
CppArg cpp_arg_compute (CmmExpr * e);
int cpp_score (CppType & p, CppArg & a, bool convert);
CmmSimpleDecl * cpp_conversion (CmmClass * to, CppArg & a);
void cpp_candidates (CmmClass * cls, string name, bool ctors, Sequence <CmmSimpleDecl *> & out);
void cpp_args (CmmItemSect * list, Sequence <CmmExpr *> & result);
void cpp_op_candidates (CmmClass * cls, string op, Sequence <CmmSimpleDecl *> & out);
CmmSimpleDecl * cpp_select (Sequence <CmmSimpleDecl *> & cands, Sequence <CmmExpr *> & args);
CmmSimpleDecl * cpp_resolve_common (CmmCallExpr * call);
CmmSimpleDecl * cpp_resolve_op_common (CmmBinaryExpr * b, bool & member);
CmmClass * cpp_object_class_common (CmmExpr * obj, bool ptr);
CmmSimpleDecl * cpp_dtor (CmmClass * cls);
CmmClass * cpp_base_class_common (CmmClass * cls);
CmmClass * cpp_lookup_class (CmmClass * cls);
string cpp_class_attr (CmmClass * cls, string name);
CmmSimpleDecl * cpp_overridden (CmmClass * base, CmmSimpleDecl * m);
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

enum CppResKind { CR_VOID, CR_INT, CR_REAL, CR_TRIVIAL, CR_SRET, CR_REF };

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
   bool varargs;            // za pevnymi parametry argumenty ... (printf)

   CppNode () : kind (CN_VALUE), expr (nullptr), offset (0), func (nullptr), symbol (""), self (nullptr),
                res (CR_VOID), cls (nullptr), vindex (-1), by_value (false), varargs (false) { }
};

void cpp_collect_common (CmmItemSect * list);          // extern "C++" => cpp_classes ... (odebere blok)
void cpp_collect_items_common (CmmItemSect * list);
void cpp_scan_common (CmmItemSect * list);           // prvni faze: totez bez odebrani bloku
bool cpp_is_cpp_expr (CmmExpr * e);                     // vyraz resi plan (volani, operator, new ...)
CppNode * cpp_plan_expr (CmmExpr * e, bool addr);       // nullptr = neni C++
CppNode * cpp_plan_call (CmmCallExpr * call, bool addr);
CppNode * cpp_plan_op (CmmBinaryExpr * b, bool addr);
CppNode * cpp_plan_assign (CmmBinaryExpr * b);
CppNode * cpp_plan_addr (CmmExpr * e);
CppNode * cpp_plan_arg (CppType & p, CmmExpr * e);
CppNode * cpp_plan_ctor (CmmClass * cls, Sequence <CmmExpr *> & args);
CppNode * cpp_plan_init (CmmClass * cls, CmmExpr * value, Sequence <CmmExpr *> & construction);
long cpp_plan_temp_bytes (CppNode * n);                // misto pro docasne objekty planu
long cpp_class_bytes (CmmClass * cls);                  // velikost objektu (atribut size, na 8 bajtu)

CLOSE_NAMESPACE

#endif
