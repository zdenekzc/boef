
/* basic.h - interpret C-- (cmm.bin --basic): prochazi strom programu primo

   Hodnoty: cela cisla, znaky, bool a ukazatele jako long long; v pameti jako v C
   (cmm-classes.cc: char a bool 1 bajt, short 2, int 4, long a ukazatel 8), vysledek
   celociselne operace v rozsahu typu (c_int_op - preteceni int, unsigned; volba
   --wide-int: mezivysledky 64bitove); promenne maji skutecnou pamet (globalni
   calloc, lokalni v ramci volani), takze adresy, ukazatele, pole a predavani
   adres do libc funguji primo.
   Funkce programu se interpretuji (rekurze: novy ramec), funkce z libc se volaji
   pres libffi (dlsym, printf ... - ffi_prep_cif_var); assert je vestavena.

   Tridy (rozlozeni jako v C, cmm-classes.cc): objekt = [baze] [vptr, ma-li trida
   virtualni metody a baze ne] [polozky s prirozenym zarovnanim]; ve vptr je ukazatel
   na tridu (CmmClass *)
   dynamickeho typu - virtualni volani podle cls->virtual_methods [virtual_index];
   hodnota objektu ve vyrazu je jeho adresa (kopie po bajtech, vptr podle ciloveho
   typu); konstruktor: baze, vptr, polozky (inicializacni seznam, inicializace ve
   tride), telo; destruktor: vptr, telo, polozky obracene, baze; lokalni objekty se
   ruseji na konci bloku (i return, break, continue), parametry hodnotou na konci
   funkce, globalni a staticke lokalni objekty na konci main.

   Tridy C++ (Qt5, basic-cpp.inc): plan volani z cpp-common.cc (CppNode) se vykona
   pres libffi - symboly z knihoven --load (asm_extern_symbol), docasne objekty
   na halde do konce celeho vyrazu; trida C-- odvozena od tridy Qt ma vlastni kopii
   vtable baze, prepsane metody a destruktory D1 / D0 jsou uzavery libffi. */

#ifndef __PROG_BASIC_H__
#define __PROG_BASIC_H__

#include "comp.h"
#include "cmm-classes.h"   // ConstSizes
#include "sequence.h"   // cecko: Sequence a Dictionary misto std::vector a std::map (samopreklad)
#include "dictionary.h"
#include "qt/basicqt.h" // C API Qt metaobjectoveho mostu (cminirt/qt/basicqt.cc)

OPEN_NAMESPACE

typedef long long value_t;

/* umisteni promenne (CmmSimpleDecl::addr) */
struct BasicVar
{
    bool global;       // addr, jinak ramec + offset
    char * addr;
    long offset;
    bool is_ref;       // reference: v promenne je adresa
    bool is_array;     // jmeno pole = adresa
    bool initialized;  // staticka lokalni promenna
    BasicVar () : global (false), addr (nullptr), offset (0), is_ref (false), is_array (false), initialized (false) { }
};

/* lokalni promenne a parametry funkce: velikost ramce */
struct BasicFunc
{
    CmmSimpleDecl * decl;
    long frame_size;
    Sequence <CmmSimpleDecl *> params;
};

/* FLOW_THROW: exception propagating (cminirt cm_unwind_hook, no longjmp in the interpreter) */
enum BasicFlow { FLOW_NORMAL, FLOW_BREAK, FLOW_CONTINUE, FLOW_RETURN, FLOW_GOTO, FLOW_THROW };

/* objekt s destruktorem (lokalni - konec bloku, globalni - konec main) */
/* globalni nebo staticky lokalni objekt: destruktor na konci main (fini); lokalni promenne
   rusi CmmDestroyStat (lower-lifetime.cc) */
struct BasicDtor
{
    char * addr;
    CmmType * type;
    BasicDtor () : addr (nullptr), type (nullptr) { }
};

/* docasny objekt tridy C++ (konec celeho vyrazu: destruktor a free) */
struct BasicTemp
{
    char * addr;
    CmmClass * cls;     // trida C++ (destruktor C++)
    CmmType * type;     // objekt C-- (destruktor), nullptr - jen pamet (hodnota pro referenci)
    bool moved;         // objekt C-- presunuty do promenne / parametru - bez destruktoru
};

/* ---------------------------------------------------------------------- */

struct BasicClosure;
class CppNode;

class Basic : public ConstSizes   // sizeof v konstantach (cmm-classes.cc)
{
public:
    void callback (BasicClosure * c, void * ret, void * * args);   // zpetne volani z libc, Qt (uzaver)
    Basic ();
    Sequence <string> system_dirs;    // nahradni hlavicky C-- - deklarace se neinterpretuji
    long long run (CmmItemSect * decl_list); // vraci vysledek main
    /* exceptions (2026-12-10): try / catch / throw are lowered to _setjmp and cminirt calls
       (cmm-classes.cc exc_lower). cm_throw calls the unwind hook instead of longjmp: throwing
       is set, the rest of the expression has no effect, statements return FLOW_THROW up to the
       if statement whose _setjmp pushed the target block; it is evaluated again with _setjmp
       returning 1 (the catch branches). */
    Dictionary <CmmSimpleDecl *, bool> method_values;   // &T::f values (pointer to member function)
    bool throwing;                    // exception propagating
    void * throw_target;              // jmp_buf of the target try block (cminirt)
    bool setjmp_replay;               // _setjmp returns 1 (second return)
    void * setjmp_last;               // jmp_buf of the last _setjmp evaluated in a condition

private:
    char * frame;                     // ramec prave interpretovane funkce
    char * this_obj;                  // this prave interpretovane metody
    CmmType * cur_result;             // typ vysledku prave interpretovane funkce
    value_t return_value;
    string goto_label;                // cil goto (FLOW_GOTO)
    Sequence <BasicDtor> fini;        // globalni a staticke lokalni objekty (konec main)
    Dictionary <CmmSimpleDecl *, CmmExpr *> static_inits;   // int T::x = 1;
    Dictionary <string, BasicFunc *> functions;
    Sequence <BasicFunc *> function_list;   // poradi funkci
    Dictionary <CmmSimpleDecl *, BasicFunc *> func_of_decl;
    Dictionary <CmmExpr *, char *> strings;   // retezcove konstanty
    Dictionary <BasicFunc *, BasicClosure *> closures; // nativni uzavery interpretovanych funkci
    void * native_pointer (BasicFunc * f);
    void * make_closure (BasicClosure * c, Sequence <int> & kinds, Sequence <CmmClass *> & classes, int rkind, CmmClass * rcls);
    void * cpp_method_closure (CmmClass * cls, CmmSimpleDecl * m, CmmSimpleDecl * f, int adjust);

    /* tridy C++ (basic-cpp.inc) */
    Sequence <BasicTemp> cpp_live;                     // docasne objekty C++ (zasobnik)
    Dictionary <CmmExpr *, CppNode *> cpp_plans;       // plan vyrazu (nullptr - neni C++)
    Dictionary <CmmClass *, char *> cpp_vtables;       // kopie vtable tridy C-- odvozene od Qt
    CppNode * cpp_plan_of (CmmExpr * e);
    int cpp_full_begin ();
    void cpp_full_end (int mark);
    char * cpp_temp (CmmClass * cls);
    void own_temp (char * p, CmmType * type);
    void move_or_copy (char * dst, char * src, CmmType * type);
    /* objekty v polozkach a prvcich (spravovane objekty, podle typu) */
    bool owns_value (CmmType * type);
    void fix_copy (char * p, CmmType * type);
    void drop_value (char * p, CmmType * type);
    void assign_value (char * dst, char * src, CmmType * type);
    void assign_object (char * dst, char * src, CmmClass * cls);   // a = b as C++
    bool take_temp (char * src);
    value_t cpp_exec (CppNode * n, char * target, bool raw_ref = false);
    value_t cpp_call (CppNode * n, char * self, char * target, bool raw_ref);
    void cpp_dtor_at (CmmClass * cls, char * obj);
    bool is_cpp_object (CmmType * type);
    void cpp_init_object (char * addr, CmmClass * cls, CmmExpr * value, Sequence <CmmExpr *> & cons);
    void cpp_copy_object (char * dst, char * src, CmmClass * cls);
    void cpp_delete_object (CmmClass * cls, char * obj);
    value_t cpp_own_result (CmmSimpleDecl * func, value_t r);
    void * qt_dispatch (BasicQtCall & call);   // cminirt/qt/basicqt.so, pres libffi
    char * cpp_qt_create (CppNode * n);        // QUiLoader / QMetaObject, jinak nullptr
    value_t cpp_qt_connect (CppNode * n, bool & handled);
    void cpp_derived_vtable (CmmClass * cls, char * obj);

    void fail (string msg);
    bool from_system (CmmBasic * item);

    /* typy, promenne */
    long type_size (CmmType * type);
    long decl_size (CmmSimpleDecl * decl);
    BasicVar * var_of (CmmDecl * decl);
    char * var_addr (BasicVar * v);
    void global_variable (CmmSimpleDecl * decl);
    void alloc_local (CmmSimpleDecl * decl, long & offset);
    void scan_locals (CmmItem * stat, long & offset, long & min_offset);
    void init_variable (CmmSimpleDecl * decl, char * addr);
    void init_items (char * addr, CmmType * type, CmmInitItem * init);
    value_t load (char * addr, CmmType * type);
    int scalar_size (CmmType * type);
    void store (char * addr, CmmType * type, value_t v);
    CmmSimpleDecl * bit_field_of (CmmExpr * e);   // a member kept as bits (c_bit_field)
    value_t load_bits (char * addr, CmmSimpleDecl * field);
    void store_bits (char * addr, CmmSimpleDecl * field, value_t v);
    value_t load_lv (char * addr, CmmType * type, CmmExpr * e);
    void store_lv (char * addr, CmmType * type, value_t v, CmmExpr * e);

    /* tridy */
    void class_layout (CmmClass * cls);
    long class_size (CmmClass * cls);
    long field_offset (CmmSimpleDecl * field);
    long vptr_offset (CmmClass * cls);
    bool is_object_type (CmmType * type);
    void set_vptr (char * obj, CmmClass * cls);
    CmmClass * dynamic_class (char * obj, CmmClass * cls);
    void user_copy (char * dst, char * src, CmmClass * cls, CmmSimpleDecl * uc);   // kopirovaci konstruktor T (const T &)
    void copy_value (char * dst, char * src, CmmType * type);
    CmmSimpleDecl * access_field (CmmAccessExpr * access);
    char * field_addr (CmmSimpleDecl * field, char * obj);
    BasicFunc * frame_func (CmmSimpleDecl * defn);
    CmmExpr * default_value (CmmSimpleDecl * func, int inx);
    char * ref_arg (CmmSimpleDecl * param, CmmExpr * x);
    void eval_args (CmmSimpleDecl * func, Sequence <CmmExpr *> & exprs, Sequence <value_t> & values);
    void member_args (CmmCtorInitializer * init, string name, Sequence <CmmExpr *> & args);
    void construct (char * addr, CmmType * type, Sequence <CmmExpr *> & args);
    void run_ctor (CmmClass * cls, CmmSimpleDecl * ctor, char * obj, Sequence <value_t> & values);
    void destruct (char * addr, CmmType * type);
    void run_dtor (CmmClass * cls, char * obj);
    void register_dtor (Sequence <BasicDtor> & list, char * addr, CmmType * type);
    value_t call_method (CmmSimpleDecl * func, char * obj, Sequence <value_t> & values, bool is_virtual);
    value_t eval_new (CmmNewExpr * n);
    value_t eval_delete (CmmDeleteExpr * d);
    char * temp_object (CmmType * type);

    /* vyrazy */
    bool enum_value (CmmEnumItem * item, value_t & v);
    bool size_of (CmmSizeofExpr * e, long long & v) override;
    bool wide_int;                    // --wide-int: 64bitove mezivysledky int
                                      // (pred wide (): cmm nepozna clena za svou deklaraci)
    bool wide () override { return wide_int; }
    char * addr_of (CmmExpr * e);
    long ptr_size (CmmExpr * e);
    value_t eval (CmmExpr * e);
    value_t eval_binary (CmmBinaryExpr * b);
    value_t arith (CmmKind kind, value_t a, value_t b, CmmType * ltype, CmmType * rtype, CmmType * result);
    value_t real_arith (CmmKind kind, double a, double b, CmmType * type);
    value_t convert (value_t v, CmmType * from, CmmType * to);
    CmmType * type_of (CmmExpr * e);
    value_t eval_assign (CmmBinaryExpr * b);
    value_t eval_inc_dec (CmmExpr * e);
    value_t eval_call (CmmCallExpr * call);
    value_t call_function (BasicFunc * f, Sequence <value_t> & args, char * obj = nullptr);
    value_t call_native (CmmSimpleDecl * decl, string name, void * addr, Sequence <value_t> & args,
                         Sequence <CmmExpr *> * exprs = nullptr);
    value_t eval_item (CmmItem * item);
    value_t eval_item_value (CmmItem * item);
    value_t eval_cond (CmmExpr * e);
    value_t eval_sizeof (CmmSizeofExpr * e);
    value_t eval_modern_cast (CmmModernCastExpr * m);

    /* prikazy */
    BasicFlow exec (CmmItem * stat);
    BasicFlow exec_return (CmmExpr * expr, CmmItemSect * cleanup);
    void destroy_local (CmmSimpleDecl * decl);   // CmmDestroyStat: zruseni lokalni promenne (lower-lifetime.cc)
    BasicFlow exec_switch (CmmSwitchStat * s);
    void exec_local (CmmSimpleDecl * decl);
    void collect (CmmItemSect * list, Sequence <CmmSimpleDecl *> & vars);
    void collect_item (CmmItem * item, Sequence <CmmSimpleDecl *> & vars);
};

/* ---------------------------------------------------------------------- */

long long basic_run (CmmItemSect * decl_list, string system_dir); // vraci vysledek main

CLOSE_NAMESPACE

#endif // __PROG_BASIC_H__
