
#ifndef INSTR_ASM_H
#define INSTR_ASM_H

#include "std.h"
#include <cstdint>
#include "cmm_decl.h" // Memory
#include "cmm_data.hpp"
#include "sequence.h"   // cecko: Sequence a Dictionary misto std::vector a std::map (samopreklad)
#include "dictionary.h"
#include "cpp-common.h" // tridy C++ (Qt): plan volani
#include "cpp-lib.h"    // classes of library headers: symbols, layout

extern "C" void * cm_host_symbol (const char * name);   // cminirt-host.cc
void * asm_extern_symbol (string name);   // instr-asm.cc: cminirt, libc, knihovny --load

OPEN_NAMESPACE

typedef CmmBasic_kind CmmKind;

/* ---------------------------------------------------------------------- */

/* cecko: misto vlastnich typedef (byte, int32_t, int64_t, ...) standardni typy z <cstdint>,
   byte => uint8_t (kolize se std::byte) */

const long long MIN_32_INT = -0x7fffffffLL - 1; // cecko: -0x80000000 je unsigned (= +2147483648)
const long long MAX_32_INT =  0x7fffffff;

/* ---------------------------------------------------------------------- */

const int rax  = 0;
const int rcx  = 1;
const int rdx  = 2;
const int rbx  = 3;
const int rsp  = 4;
const int rbp  = 5;
const int rsi  = 6;
const int rdi  = 7;
const int r8  = 8;
const int r9  = 9;
const int r10 = 10;
const int r11 = 11;
const int r12 = 12;
const int r13 = 13;
const int r14 = 14;
const int r15 = 15;
const int NO_REG = 16;

/* ------------------------------------------------------------------------ */

/* Generator kodu x86-64 (System V ABI); instrukce vypisuji odvozene tridy (a_...):
   instr-pasm.cc (seznam instrukci pasm, ../asm/asmlist.h - i uzly AN_CFI pro .eh_frame)
   a instr-asm64.cc (vlastni kodovani).  Ze seznamu (instr-list.h) se tvori dalsi
   vystupy: instr-as.cc (GNU as, .cfi_...), instr-nasm.cc (NASM), instr-asmjit.cc
   (asmjit) - README kap. 101.

   Prirazovani registru (Sethi-Ullman):
     count_expr - reg_count: pocet registru potrebnych pro podstrom,
                  used_regs: registry, ktere podstrom znici nezavisle na pridelenych
                  (volani: volatilni registry, deleni: rax, rdx, posun o promennou: rcx),
                  is_imm / imm_value: konstanty (i const int, enum)
     gen (e, t, avail) - vypocet e do registru t; smi pouzit registry avail;
                  registry mimo avail drzi zive hodnoty a nejsou v used_regs (e)
     binarni operace: nejdriv podstrom s vetsim reg_count; jeho vysledek v registru
                  mimo used_regs druheho podstromu (pres volani rbx, r12 .. r15),
                  jinak push / pop
   Promenne: lokalni a parametry [rbp - n] (misto po 8 bajtech), globalni s navestim;
   v pameti jako v C (cmm-classes.cc): char a bool 1 bajt, short 2, int a vycet 4,
   long a ukazatel 8 - nacteni movsx / movzx / movsxd, zapis podle velikosti;
   v registru hodnota rozsirena podle typu (int znamenkem, unsigned nulami), vysledek
   operace vracen do rozsahu typu (normalize - preteceni jako v C, posun int & 31);
   volba --wide-int: mezivysledky 64bitove, zkrati se az pri ulozeni.

   float a double: hodnota double je v obecnem registru jako 64bitovy obraz
   (pridelovani registru se nemeni), operace pres xmm0, xmm1 (movq); float je
   double zaokrouhleny na presnost float po kazde operaci (8 bajtu v pameti);
   volani podle System V: double v xmm0 .. xmm7, vysledek v xmm0, al = pocet
   argumentu v xmm.

   Tridy (jako v C, cmm-classes.cc - c_class_layout): objekt = [baze] [vptr, ma-li
   trida virtualni metody a baze ne] [polozky s prirozenym zarovnanim], velikost
   zaokrouhlena na zarovnani tridy;
   metoda Trida_jmeno (this v rdi, dalsi parametry v rsi ...), konstruktor
   Trida_ctorN, destruktor Trida_dtor; tabulka virtualnich metod Trida_vtable
   [info, sloty]; lokalni objekty s destruktorem: destruktory na konci bloku,
   pred return, break, continue; globalni objekty: konstrukce na zacatku main,
   destruktory (i statickych lokalnich objektu) na konci main - tabulka fini. */

enum AsmBinOp { OP_ADD, OP_SUB, OP_IMUL, OP_AND, OP_OR, OP_XOR, OP_CMP };
enum AsmCond { C_L, C_LE, C_G, C_GE, C_E, C_NE,
               C_B, C_BE, C_A, C_AE, C_P, C_NP };   // bez znamenka, parita (ucomisd, NaN)
enum AsmFOp { FOP_ADD, FOP_SUB, FOP_MUL, FOP_DIV };

class AsmVar;

/* umisteni objektu: promenna (mem) nebo polozka objektu this ([this + off]) */
struct ObjLoc
{
    bool in_this;
    bool in_ptr;      // the address of the object is in the frame at off (a variable made in the place of the result)
    long off;
    Memory mem;
    ObjLoc () : in_this (false), in_ptr (false), off (0) { }
};

/* prvni (skryty) argument volani: this, adresa objektu */
enum SelfMode { SELF_NONE, SELF_VALUE, SELF_ADDR, SELF_REG, SELF_THIS, SELF_LOC };
struct SelfArg
{
    SelfMode mode;
    CmmExpr * expr;   // SELF_VALUE (ukazatel), SELF_ADDR (objekt)
    int reg;          // SELF_REG
    ObjLoc loc;       // SELF_LOC
    SelfArg () : mode (SELF_NONE), expr (nullptr), reg (-1) { }
};

/* cil volani */
enum CallKind { CALL_LABEL, CALL_EXTERN, CALL_POINTER, CALL_VIRTUAL };
struct CallTarget
{
    CallKind kind;
    int label;          // CALL_LABEL
    string name;        // CALL_EXTERN
    CmmExpr * pointer;  // CALL_POINTER (ukazatel na funkci)
    long vptr_off;      // CALL_VIRTUAL: vptr v objektu (rdi), slot v tabulce
    int slot;
    CallTarget () : kind (CALL_LABEL), label (0), pointer (nullptr), vptr_off (0), slot (0) { }
};

/* lokalni objekt s destruktorem */
struct DtorVar
{
    ObjLoc loc;
    CmmType * type;
    DtorVar () : type (nullptr) { }
};

class AsmModule : public ConstSizes   // sizeof v konstantach (cmm-classes.cc)
{
public:
    AsmModule ();
    virtual ~AsmModule () { }

    Sequence <string> system_dirs;    // nahradni hlavicky C-- - deklarace se neprekladaji
    void code_program (CmmItemSect * decl_list);

protected:
    /* ---- vystup instrukci (NASM text, asmjit) ---- */

    virtual void a_symbol (int label, string name, bool function) = 0; // jmeno navesti
    virtual void a_func_begin (int label, string name) = 0;
    virtual void a_bind (int label) = 0;
    virtual void a_jmp (int label) = 0;
    virtual void a_jcc (AsmCond cc, int label) = 0;
    virtual void a_mov_rr (int d, int s) = 0;
    virtual void a_mov_ri (int r, long long v) = 0;
    virtual void a_load (int r, Memory & m) = 0;          // m.size 1: movsx byte; 2, 4: m.sign - movsx / movsxd, jinak movzx / mov r32; jinak qword
    virtual void a_store (Memory & m, int r) = 0;
    virtual void a_store_imm (Memory & m, long long v) = 0;
    virtual void a_lea (int r, Memory & m) = 0;
    virtual void a_op_rr (AsmBinOp op, int d, int s) = 0;
    virtual void a_op_rm (AsmBinOp op, int d, Memory & m) = 0;
    virtual void a_op_ri (AsmBinOp op, int d, long long v) = 0;
    virtual void a_op_mi (AsmBinOp op, Memory & m, long long v) = 0; // add / sub [m], v
    virtual void a_imul_rri (int d, int s, long long v) = 0;
    virtual void a_neg (int r) = 0;
    virtual void a_not (int r) = 0;
    virtual void a_test_rr (int a, int b) = 0;
    virtual void a_setcc (AsmCond cc, int r) = 0;         // setcc + movzx
    virtual void a_shift_ri (bool left, int r, int n) = 0;
    virtual void a_shift_rcl (bool left, int r) = 0;
    virtual void a_cqo () = 0;
    virtual void a_idiv (int r) = 0;
    virtual void a_div (int r) = 0;                       // bez znamenka: rdx:rax / r
    virtual void a_shr_ri (int r, int n) = 0;             // logicky posun vpravo (bez znamenka)
    virtual void a_shr_rcl (int r) = 0;
    virtual void a_movsx8 (int r) = 0;                    // movsx r, r8
    virtual void a_push (int r) = 0;
    virtual void a_pop (int r) = 0;
    virtual void a_leave () = 0;
    virtual void a_ret () = 0;
    virtual void a_call_label (int label) = 0;            // funkce programu
    virtual void a_call_extern (string name) = 0;         // funkce z libc
    virtual void a_call_r (int r) = 0;
    virtual bool a_variadic_real_gp () { return false; }  // double after ... in a general register (instr-riscv64.cc)
    virtual void a_call_args (int nstack) { }             // before a call: number of arguments on the stack (instr-arm64.cc)
    virtual void a_call_sret (bool sret) { }              // before a call: the first argument is the address of the result object
    virtual void a_func_sret (int nstack) { }             // after a_func_begin: the function gets the address of its result object (nstack: its arguments on the stack)
    virtual bool a_sret_in_x8 () { return false; }        // ARM64: the address of the result in x8, this stays the first argument
    virtual bool a_va_aapcs () { return false; }
    /* the address of a static member of a class (its data label): pasm --far-externs takes it
       from the GOT (a program over libQtCore.so: no copy of QString::shared_null) */
    virtual void a_lea_static (int r, int label) { Memory m; m.base = NO_REG; m.label = label; a_lea (r, m); }          // ARM64: va_list of AAPCS64 (__stack, __gr_top, __vr_top, __gr_offs, __vr_offs)
    virtual void a_lea_extern (int r, string name) = 0;   // adresa funkce z libc
    // address of a function of a shared library as that library sees it (pasm: from the global
    // offset table; QObject::connect compares the address of a signal - docs/lambda.md)
    virtual void a_got_extern (int r, string name) { a_lea_extern (r, name); }
    /* data */
    virtual void a_data_begin (int label, bool global) = 0;
    CmmClass * global_init_class = nullptr;   // the class whose static member is being written (global_init)
    virtual void a_data_q (long long v) = 0;
    virtual void a_data_q_label (int label) = 0;
    virtual void a_data_q_extern (string name) = 0;          // adresa funkce z knihovny (puts)
    virtual void a_data_q_label_off (int label, long offset) { fail ("Address of a label with an offset in data: not in this backend"); }
    virtual void a_data_q_extern_off (string name, long offset) { fail ("Address of a symbol with an offset in data: not in this backend"); }
    virtual void a_data_weak (int label) { }                 // the data label is a weak symbol
    virtual void a_jmp_extern (string name) { fail ("Jump to a function of a library: not in this backend"); }
    /* code of a function that cannot be made is taken back: the place in the code before it, and
       the return to it (the labels of the function are not defined in the unit any more) */
    /* the code of a function (this in the first register) with one atomic operation on an integer
       of the given size: 0 increment, 1 decrement (result: not zero), 2 load, 3 store (the value in
       the second register); false: not in this backend */
    virtual bool a_atomic (int op, int bytes) { return false; }
    virtual void * a_code_mark () { return nullptr; }
    virtual bool a_code_rollback (void * mark, Sequence <int> & labels) { return false; }
    virtual void a_data_b (long long v) = 0;
    virtual void a_data_string (string text) = 0;          // "..." vcetne nuly
    virtual void a_data_zero (long n) = 0;
    virtual void a_init_array (int label) = 0;            // the function is called when the program starts (.init_array)
    virtual void a_string_const (int label, string text) = 0; // retezcova konstanta
    /* plovouci carka: double jako 64bitovy obraz v obecnem registru */
    virtual void a_fop (AsmFOp op, int d, int s) = 0;        // d = d op s (xmm0, xmm1)
    virtual void a_cvt_i2d (int r) = 0;                       // cele cislo => double
    virtual void a_cvt_d2i (int r) = 0;                       // double => cele cislo (oriznuti)
    virtual void a_round_f (int r) = 0;                       // zaokrouhleni na float (cvtsd2ss, cvtss2sd)
    virtual void a_fcmp (int a, int b) = 0;                   // ucomisd a, b (priznaky)
    virtual void a_fcmp_zero (int a) = 0;                     // ucomisd a, 0.0
    virtual void a_fneg (int r) = 0;                          // zmena znamenka (btc r, 63)
    virtual void a_movq_xr (int x, int r) = 0;                // movq xmmX, r
    virtual void a_movq_rx (int r, int x) = 0;                // movq r, xmmX
    virtual void a_cvt_x (bool to_double, int x) = 0;         // cvtss2sd / cvtsd2ss xmmX
    virtual void a_comment (string txt) { }

    /* pole pred metodami, ktere je pouzivaji uz ve svem tele uvnitr tridy:
       cmm nepozna clena deklarovaneho az za metodou (samopreklad, searchScope) */
    int lab_cnt;
    string cur_func_name;                     // function being compiled (func_prologue), for messages
    bool wide_int;                            // --wide-int: 64bitove mezivysledky
    Dictionary <string, int> func_labels;

    /* ---- generator ---- */

    int new_label () { return ++ lab_cnt; }
    void fail (string msg);
    bool from_system (CmmBasic * item);
    bool is_defined_function (string name) { return func_labels.contains (name); }
    int func_label (string name) { return func_labels.get (name); }

    bool const_value (CmmExpr * expr, long long & v);
    bool size_of (CmmSizeofExpr * e, long long & v) override;
    bool wide () override { return wide_int; }
    bool const_double (CmmExpr * e, double & v);
    bool global_dynamic_value (CmmSimpleDecl * d);   // static int v = f (); of a library unit
    void convert (int r, CmmType * from, CmmType * to);
    bool is_bool_value (CmmType * type);
    void to_double (int r, CmmType * from);
    void gen_bool_value (CmmExpr * e, int t, int avail);
    void gen_real_cond (CmmBinaryExpr * b, bool jump_if, int label, int avail);
    void gen_real_inc_dec (CmmExpr * e, int t, int avail);
    CmmType * cur_result;       // typ vysledku prave prekladane funkce (double: xmm0)
    bool cur_ref;               // funkce vraci referenci (return: adresa)
    /* tridy C++ (instr-asm-cpp.cc): docasne objekty v ramci, destruktory na konci vyrazu */
    long cpp_temp_base;         // posun oblasti docasnych objektu (rbp + ...)
    long cpp_temp_size;         // vyhrazeno v ramci
    CmmClass * cpp_stat_result = nullptr;   // cpp_stat_bytes: trida C++ vysledku funkce (return - cpp_return)
    long cpp_temp_used;         // pridelene v teto funkci
    Sequence <long> cpp_live_off;          // zive docasne objekty: posun, trida
    Sequence <CmmClass *> cpp_live_cls;
    Sequence <int> cpp_live_managed;          // 1: a managed object of the source (obj_drop at the end)
    Sequence <long> cpp_live_flag;         // podmineny objekt (&&, ||, ?:): posun priznaku "vytvoren", 0 = vzdy
    long cpp_flag_base = 0;                // oblast priznaku (nuluje se pri vstupu do funkce)
    long cpp_flag_size = 0;
    long cpp_flag_used = 0;
    int cpp_cond_depth = 0;                // > 0: podminena cast vyrazu (pravy operand &&, ||, vetev ?:)
    long cpp_cond_nodes (CmmBasic * b, bool cond);
    void cpp_live_add (long off, CmmClass * cls, int desc);
    void cpp_zero_flags ();
    long cpp_expr_bytes (CmmBasic * e);
    long cpp_stat_bytes (CmmItem * stat);
    long cpp_alloc_temp (CmmClass * cls);
    int cpp_full_begin ();
    void cpp_full_end (int mark, bool keep_result);
    void cpp_full_end_desc (int mark);
    bool cpp_gen (CmmExpr * e, int t, int avail, bool want_addr);
    void cpp_add_base_offset (int r, long offset);
    void cpp_exec (CppNode * n, int avail);
    void cpp_call_node (CppNode * n, long self_temp, int avail);
    void cpp_push_value (CppNode * n, int avail, Sequence <int> & kinds);
    /* trivial object by value (ABI): number of its eightbytes passed in registers (1, 2) and their
       kinds (0 integer register, 1 xmm); 0 = in memory (larger than 16 bytes) */
    int cpp_classify (CmmClass * cls, int kinds [2]);
    bool src_abi_value (CmmClass * cls);                       // a small object of C++ passed in one integer register
    bool src_abi_method (CmmClass * cls, CmmSimpleDecl * f);   // a method of the source with the parameters of the ABI of C++
    void cpp_arg_addr_v (CmmExpr * arg, CmmClass * copy_cls, CmmClass * ref_cls, int r, int avail, long value_bytes);
    void cpp_classify_fields (CmmClass * cls, long base, bool has_int [2], bool has_real [2], int depth);
    /* parameters of the compiled function that are trivial objects by value in registers:
       parameter, eightbyte, register (0..5, 100 + xmm) */
    Sequence <CmmSimpleDecl *> abi_obj_param;
    Sequence <int> abi_obj_part;
    Sequence <int> abi_obj_reg;
    void cpp_local (CmmSimpleDecl * decl);
    Dictionary <CmmClass *, int> cpp_vt_labels;     // kopie vtable baze C++ (trida C-- odvozena od Qt)
    Dictionary <CmmClass *, int> cpp_vt_done;
    Dictionary <string, int> cpp_thunk_labels;       // D1, D0 trid odvozenych od C++
    int cpp_thunk_label (string name);
    int cpp_load_args (Sequence <int> & kinds, int & nxmm);
    void cpp_derived_ctor (CmmClass * cls, Sequence <CmmExpr *> & args);
    void cpp_derived_vtable (CmmClass * cls);   // its own copy of the tables of the base of C++
    void cpp_field_ctor (CmmClass * cls, long off, Sequence <CmmExpr *> & args);
    void cpp_derived_dtor (CmmClass * cls);
    void cpp_derived_thunks (CmmClass * cls);
    long cpp_ctor_init_bytes (CmmSimpleDecl * pdecl, CmmClass * cls);
    bool cpp_return (CmmExpr * e, CmmItemSect * cleanup);   // cleanup: CmmReturnCleanStat
    void cpp_arg_addr (CmmExpr * arg, CmmClass * copy_cls, CmmClass * ref_cls, int r, int avail);
    long cpp_ref_param_bytes (CmmSimpleDecl * f, bool values = false);   // temporaries of converted arguments for const T &
    long cpp_ctor_param_bytes (CmmClass * cls);
    void cpp_global (CmmSimpleDecl * decl, ObjLoc loc);
    long cpp_sret_ptr = 0;             // cpp_call_node: the frame slot with the address of the place of the result
    long cpp_self_ptr = 0;             // cpp_call_node: the frame slot with the address of the object (placement new)
    ObjLoc * cpp_self_loc = nullptr;   // cpp_call_node: the object of a constructor called for a global object
    void cpp_dtor_at (CmmClass * cls, int addr_reg);
    bool cpp_new (CmmNewExpr * n, int t, int avail);
    bool cpp_delete (CmmDeleteExpr * d, int t, int avail);
    // objects of classes of C++ with constructors taken by value (--lib-headers): the callee works
    // with the temporary of the caller - its bytes are moved to the frame and back at the end
    Sequence <CmmSimpleDecl *> inplace_params;
    Sequence <long> inplace_slot;   // place in the frame with the address of the temporary
    Sequence <int> param_src; // zdroj parametru: 0..5 registr, 100+k xmm k, -1 zasobnik,
                              // -(16 + 8 k) objekt hodnotou na zasobniku (adresa v [rbp + 16 + 8 k])
    bool enum_value (CmmEnumItem * item, long long & v);
    long type_size (CmmType * type);
    long decl_size (CmmSimpleDecl * decl);

    bool is_lvalue_var (CmmExpr * e);
    bool simple_operand (CmmExpr * e);
    CmmExpr * index_of (CmmIndexExpr * ix);

public:
    void count_expr (CmmExpr * e);

protected:
    void gen_pair (CmmExpr * a, CmmExpr * b, int t, int avail, int & ra, int & rb, int exclude = 0);
    Memory var_mem (AsmVar * v, int size = 8);
    string extern_var_name (CmmExpr * e);
    void gen_addr (CmmExpr * e, int t, int avail);
    void gen_base_index (CmmExpr * left, bool base_is_array, CmmExpr * right, int t, int avail, int & rb, int & ri);
    void load (int t, Memory m, CmmType * type);
    int scalar_size (CmmType * type);   // 1, 2, 4, 8 bajtu v pameti
    void store (Memory m, int r, CmmType * type);
    void gen (CmmExpr * e, int t, int avail);
    void gen_va (bool start, CmmCallExpr * call, int t, int avail);   // __cm_va_start, __cm_va_arg_addr
    AsmVar * own_var (CmmSimpleDecl * d);   // var_of, also a variable of the unit with --pic
    long second_base_adj (CmmType * to, CmmType * from);   // D * => I * of class D : A, I (--lib-headers)
    long second_base_adj_expr (CmmType * to, CmmExpr * e);
    void add_base_adj (int r, long adj);
    void gen_va_aapcs (bool start, CmmCallExpr * call, int t, int avail);   // the same with the va_list of ARM64
    void emit_op (CmmKind kind, int ra, int rb, CmmExpr * right_operand, bool uns);
    void emit_special (CmmKind kind, int ra, int rb, CmmExpr * right, bool uns, CmmType * ltype = nullptr);
    void normalize (int r, CmmType * type);   // int: vysledek v rozsahu typu (ne --wide-int)
    long ptr_size (CmmExpr * e);
    void scale (int r, long size);
    void gen_binary (CmmBinaryExpr * b, int t, int avail);
    Memory lvalue (CmmExpr * e, int & areg, int avail, int prefer);
    void gen_assign (CmmBinaryExpr * b, int t, int avail);
    Dictionary <CmmExpr *, CmmExpr *> lib_operator_calls;   // operator == (a, b) => a == b
    CmmExpr * lib_operator_call (CmmExpr * e);
    long lib_scalar_array (CmmType * type);
    bool lib_plain_struct (CmmClass * sc, Sequence <CmmSimpleDecl *> & parts);
    bool lib_scalar_swap (CmmCallExpr * call, int t, int avail, bool emit);   // swap (a, b) of two pointers or integers
    void gen_inc_dec (CmmExpr * e, int t, int avail);
    void gen_call (CmmCallExpr * call, int t, int avail);
    void gen_cond (CmmExpr * e, bool jump_if, int label, int avail);
    CmmExpr * cond_expr (CmmItem * item);
    void emit_call (SelfArg & self, Sequence <CmmExpr *> & args, CmmSimpleDecl * fdecl,
                    CallTarget & target, int avail, SelfArg * ret = nullptr);
    bool returns_object (CmmSimpleDecl * d);
    bool returns_trivial_object (CmmSimpleDecl * d);   // QSize f (): the object in registers (ABI)
    long cpp_alloc_bytes (long size);
    bool cpp_abi_params;        // parameters of the compiled function follow the ABI of the library (method of a library class)
    bool flags_result;          // the compiled method returns QFlags <E> of Qt 4: int stored to [ret_var]
    /* objekty hodnotou */
    bool is_value_type (CmmType * type);
    long value_size (CmmType * type);
    bool copy_is_call (CmmType * type);
    void copy_value (int dst, int src, CmmType * type, int tmp);
    void move_value (int dst, int src, CmmType * type, int tmp);   // bitova kopie docasne hodnoty
    /* managed objects (instr-asm-class.cc): their copy, assignment and end */
    void obj_parts (CmmClass * cls, Sequence <long> & offs, Sequence <CmmClass *> & classes);
    void obj_dtor_parts (CmmClass * cls, bool old, Sequence <long> & offs, Sequence <CmmClass *> & classes);
    long obj_part_offset (ObjPart * p);
    void obj_drop (Memory m, CmmClass * cls);
    int obj_helper (CmmClass * cls, int kind);
    int obj_copy_label (CmmClass * cls);            // copy (dst, src)
    Sequence <CmmSimpleDecl *> src_assign_methods;   // operators = of classes of the source named by src_assign_parts ("@N")
    int obj_assign_label (CmmClass * cls);          // assign (dst, src): a = b as C++
    void copy_range (int dst, int src, long from, long to, int tmp);
    void assign_range (int dst, int src, long from, long to, CmmClass * cls, int tmp);
    void code_obj_helpers ();
    void rt_label (int label, int count);           // as rt_finish, a function of the unit
    Dictionary <CmmClass *, int> obj_copy_labels;
    Dictionary <CmmClass *, int> obj_assign_labels;
    Sequence <CmmClass *> obj_pending;
    Sequence <int> obj_pending_kind;
    int obj_done = 0;
    bool moves_bytes (CmmType * type);              // a moved result may be copied as bytes
    bool moves_from (CmmExpr * e);                  // docasna hodnota (vysledek volani) - presun
    void unlive_slot (CmmExpr * e);                 // presunuty vysledek volani: bez uvolneni na konci vyrazu
    void copy_fields (int dst, int src, long base, CmmClass * cls);
    int class_info_label (CmmClass * cls);
    void gen_modern_cast (CmmModernCastExpr * m, int t, int avail, bool want_addr);
    Dictionary <CmmClass *, int> info_labels;      // Trida_cm_info { jmeno, baze }
    Sequence <CmmClass *> info_order;
    /* volani behove knihovny cminirt */
    void rt_arg ();                         // argument volani behove knihovny je v rax => zasobnik
    void rt_finish (string name, int count); // argumenty do registru, volani
    void fit_int (int r, CmmType * type, bool with_bool);
    void copy_object (int dst, int src, long size, int tmp);
    void zero_mem (Memory m, long size);
    void set_vptr (int obj, CmmClass * cls, int tmp);
    void obj_calls_expr (CmmExpr * e, Sequence <CmmCallExpr *> & out);
    void obj_calls_stat (CmmItem * stat, Sequence <CmmCallExpr *> & out);
    AsmVar * ret_var;                           // adresa mista pro vysledek objekt
    Dictionary <CmmCallExpr *, long> ret_slots;   // volani vracejici objekt: misto v ramci
    CmmSimpleDecl * nrvo_decl = nullptr;          // the local object that every return of the function gives: made in the place of the result (nrvo_scan; a class of C++, a class of the source that is not moved as bytes)
    bool src_result_var (CmmSimpleDecl * decl);   // nrvo_decl of a class of the source
    bool nrvo_made = false;
    void nrvo_scan (CmmItem * stat, CmmSimpleDecl * & var, bool & ok);
    void cpp_local_result (CmmSimpleDecl * decl);
    CmmCallExpr * ret_direct_call = nullptr;      // T x = f (); - this call makes its result in the variable (direct_result)
    long ret_direct_off = 0;                      // the place of that variable in the frame
    CmmCallExpr * direct_result (CmmExpr * e, CmmClass * cls);
    void self_into (SelfArg & self, int r, int avail);
    CmmExpr * default_value (CmmSimpleDecl * func, int inx);

    /* tridy */
    void class_layout (CmmClass * cls);
    Dictionary <CmmCallExpr *, long> literal_slots;   // __cm_literal_array (...): the place of the array in the frame (rbp + ...)
    long literal_elem (CmmCallExpr * call);            // ... the size of its element
    Sequence <CmmInitItem *> anon_items;      // order_fields: values of members of a union without a name ...
    Sequence <CmmSimpleDecl *> anon_fields;   // ... and those members
    void order_fields (CmmClass * cls, CmmInitList * list);   // { .name = value }: the values in the order of the members
    long class_size (CmmClass * cls);
    long field_offset (CmmSimpleDecl * field);
    long vptr_offset (CmmClass * cls);
    CmmSimpleDecl * access_field (CmmAccessExpr * access, bool must = true);
    bool is_object_type (CmmType * type);       // trida hodnotou (ne ukazatel)
    bool is_aggregate (CmmType * type);         // pole nebo objekt: hodnota = adresa
    int method_label (CmmClass * cls, CmmSimpleDecl * decl);
    /* bit fields of library classes: e is a bit field (o.f, p->f, f in a method); the address of
       such an expression (gen_addr) is the address of its unit */
    CmmSimpleDecl * bit_field_of (CmmExpr * e);
    void narrow_bits (int r, CmmSimpleDecl * field);
    void load_bits (int t, Memory m, CmmSimpleDecl * field);     // value of the bit field at m (its unit)
    void store_bits (Memory m, int r, CmmSimpleDecl * field);    // changes r10, r11
    void load_lv (int t, Memory m, CmmType * type, CmmExpr * e);    // load, or load_bits when e is a bit field
    void store_lv (Memory m, int r, CmmType * type, CmmExpr * e);
    /* an object of a library class where a number, a pointer or a condition is expected: the
       call of its conversion operator (target nullptr: condition) / of its operator ! -
       a new expression, nullptr = e is not such an object */
    CmmExpr * cpp_object_value (CmmExpr * e, CmmType * target);
    CmmExpr * cpp_object_not (CmmExpr * e);
    CmmExpr * cpp_method_call (CmmExpr * obj, CmmSimpleDecl * f);
    void count_truth (CmmExpr * c);              // an object as a condition: a call
    CmmExpr * cpp_delete_object (CmmExpr * e);   // delete obj: the conversion of the object to a pointer
    void gen_arg (CmmExpr * e, int r, int avail, long adj);   // argument: a pointer moved to a base
    void cpp_static_local (CmmSimpleDecl * decl);   // static T x; in a function (--lib-headers)
    CmmExpr * cpp_pointer_object (CmmExpr * e, string what);
    CmmExpr * index_base (CmmIndexExpr * ix);    // obj [i]: the pointer of the object
    Dictionary <CmmExpr *, CmmExpr *> cpp_index_bases;
    Dictionary <CmmExpr *, CmmExpr *> cpp_object_calls;      // made once for an expression
    Dictionary <CmmExpr *, CmmExpr *> cpp_object_nots;
    void code_lib_ctor (CmmClass * cls, CmmSimpleDecl * defn, string sym, bool weak = false);   // constructor of a library class (C1, C2)
    void code_lib_dtor (CmmClass * cls, CmmSimpleDecl * defn, string sym, bool weak = false);   // destructor (D2, D1, D0)
    void lib_store_vptrs (CmmClass * cls);                                   // this->vptr of a library class
    void lib_init_args (CmmCtorInitializer * init, string name, Sequence <CmmExpr *> & args, bool & found, string tpl_name = "");
    void lib_field_args (CmmCtorInitializer * init, CmmSimpleDecl * field, Sequence <CmmExpr *> & args, bool & found);
    string lib_tpl_name (CmmClass * cls);
    bool lib_placement_new (CmmCallExpr * call, int t, int avail);
    void code_lib_methods (bool labels_only);   // methods of library classes defined in the main file
    Dictionary <string, int> lib_symbol_labels;  // symbol of C++ => label of the code compiled in this unit
    CmmSimpleDecl * unit_init_decl = nullptr;           // --lib-headers, a unit without main: the function that constructs its global objects
    Sequence <CmmSimpleDecl *> global_arrays;           // global arrays of objects of C++ classes with a list of values
    Dictionary <CmmSimpleDecl *, bool> dynamic_data;    // their data are zeros, the values are made at the start
    void init_global_arrays ();
    long global_arrays_bytes ();
    CmmClass * static_object_array (CmmSimpleDecl * d);   // static T a [n] = { ... }; in a function
    void cpp_static_local_array (CmmSimpleDecl * decl);
    void init_object_array (CmmSimpleDecl * d);
    long object_array_bytes (CmmSimpleDecl * d);
    void code_unit_init ();
    Sequence <CmmClass *> implicit_copy_pending;        // implicit copy constructors to make (code_implicit_copies)
    Dictionary <string, bool> implicit_copy_refused;    // symbols of those that cannot be made here
    bool implicit_copy_parts (CmmClass * cls, Sequence <long> & offsets, Sequence <string> & symbols);
    int implicit_copy_done = 0;
    Sequence <CmmClass *> src_copy_pending;             // implicit copy constructors of classes of the source (code_src_copies)
    int src_copy_done = 0;
    Dictionary <string, int> src_copy_labels;           // symbol => label, 0 = not made here
    bool src_copy_parts (CmmClass * cls, Sequence <long> & offsets, Sequence <string> & symbols, int depth);
    string src_copy_symbol (CmmClass * cls);
    int src_copy_label (CmmClass * cls, string csym);
    void code_src_copies ();
    Sequence <CmmClass *> src_assign_pending;           // implicit assignment of classes of the source (code_src_assigns)
    int src_assign_done = 0;
    Dictionary <CmmClass *, int> src_assign_labels;     // class => label, 0 = not made here
    bool src_assign_parts (CmmClass * cls, long base, Sequence <long> & offsets, Sequence <long> & sizes, Sequence <string> & symbols, int depth);
    int src_assign_label (CmmClass * cls);
    void code_src_assigns ();
    void code_implicit_copies ();
    Sequence <CmmClass *> implicit_assign_pending;      // implicit copy assignment operators to make (code_implicit_assigns)
    int implicit_assign_done = 0;
    Dictionary <string, bool> implicit_assign_refused;
    bool implicit_assign_parts (CmmClass * cls, Sequence <long> & offsets, Sequence <long> & sizes, Sequence <string> & symbols);
    void code_implicit_assigns ();
    void cpp_call_symbol (string symbol);        // call of a C++ function: here (label) or extern
    /* virtual tables, type information, thunks and implicit destructors of classes of the headers
       written by this unit (instr-asm-cpp.inc) */
    Dictionary <CmmClass *, int> lib_tables_state;      // 0 another object, 1 here (key function), 2 here weak, 3 only type information (weak)
    Dictionary <CmmClass *, int> lib_vt_labels;
    Dictionary <CmmClass *, int> lib_ti_labels;
    Sequence <CmmClass *> lib_tables_pending;
    Sequence <CmmClass *> lib_here_classes;   // code_lib_tables: classes of headers with methods of this unit
    bool lib_here_scanned = false;
    int lib_tables_of (CmmClass * cls);
    void lib_lea_vtable (int r, CmmClass * cls);
    void lib_lea_typeinfo (int r, CmmClass * cls);
    void lib_data_typeinfo (CmmClass * cls);
    void code_lib_thunks (Sequence <LibThunk *> & thunks);
    void code_lib_tables ();
    Sequence <CmmClass *> implicit_dtor_pending;
    Dictionary <CmmClass *, bool> implicit_dtor_refused;
    bool implicit_dtor_parts (CmmClass * cls, Sequence <long> & offsets, Sequence <string> & symbols, Sequence <CmmClass *> & classes);
    void lib_implicit_dtor (CmmClass * cls);     // the class has no declared destructor: this unit makes it (weak)
    void code_implicit_dtors ();
    Sequence <CmmClass *> implicit_ctor_pending;
    Dictionary <CmmClass *, bool> implicit_ctor_refused;
    Dictionary <CmmClass *, bool> implicit_ctor_body;      // made as T () { } (a member object with a value in the class)
    bool implicit_ctor_valued (CmmClass * cls);
    bool implicit_ctor_parts (CmmClass * cls, Sequence <long> & base_offsets, Sequence <string> & base_symbols,
                              Sequence <long> & offsets, Sequence <string> & symbols);
    bool implicit_ctor_args (CppNode * plan, string & text);
    void implicit_ctor_load (string text);
    void lib_implicit_ctor (CmmClass * cls);     // the class declares no constructor: this unit makes the default one (weak)
    void code_implicit_ctors ();
    /* methods, constructors and destructors of classes of the headers of the program whose bodies
       were read on demand (comp.cc lib_lazy_run): compiled when the unit uses their symbols */
    Dictionary <string, CmmSimpleDecl *> lib_lazy_decls;   // symbol (also C2, D2, D0) => declaration with the body
    Dictionary <CmmSimpleDecl *, CmmClass *> lib_lazy_class;      // the class of the definition (none: a function)
    Dictionary <CmmSimpleDecl *, CmmSimpleDecl *> lib_lazy_decl_of;   // definition => the declaration in the class
    void lib_lazy_register (CmmClass * cls, CmmSimpleDecl * decl, CmmSimpleDecl * defn);
    bool one_class_done = false;   // -fone-class: the labels of the classes of the source are made
    void one_class_label (CmmClass * cls, string symbol, int label);
    void one_class_labels ();
    bool lib_local_class_symbol (string symbol);
    Dictionary <CmmSimpleDecl *, string> lib_lazy_by_decl;        // declaration of a method in its class => its symbol
    Dictionary <CmmClass *, bool> symbol_indexed;                 // classes whose methods are in member_symbols
    Dictionary <string, CmmSimpleDecl *> member_symbols;           //   the symbol of a method => its declaration in the class
    CmmSimpleDecl * member_by_symbol (CmmClass * cls, string sym, CmmSimpleDecl * defn);
    Dictionary <CmmSimpleDecl *, bool> lib_lazy_used;
    Sequence <CmmSimpleDecl *> lib_lazy_pending;
    int lib_lazy_done = 0;
    int late_coded = 0;                                    // cpp_late_functions with code
    int late_scanned = 0;                                  // cpp_late_functions looked at by code_late_functions
    bool late_retry = false;                               // a late function was taken back (code_lib_lazy)
    Dictionary <CmmSimpleDecl *, bool> late_coded_set;
    Sequence <CmmSimpleDecl *> late_coded_now;             // those made since the last mark of code_lib_lazy (taken back with it)
    CmmSimpleDecl * late_current = nullptr;                // the one whose code is made now
    Dictionary <string, bool> lib_failed_symbols;          // functions of headers without a symbol in the library that cannot be compiled
    bool lib_lazy_coding = false;                          // code_lib_lazy makes the code of a function of a header
    int lib_lazy_failed = 0;                               // functions whose code could not be made (taken back)
    Sequence <string> lib_not_compiled;                    // the same and the methods skipped: the summary at the end
    void not_compiled (string what);                       // one of them (-v: printed at once)
    void report_not_compiled ();
    /* the atomic integer of Qt (QBasicAtomicInteger <T>, QBasicAtomicPointer <T>: std::atomic in
       templates cmm does not read): its methods are made by the generator itself */
    Sequence <string> lib_atomic_pending;
    int lib_atomic_done = 0;
    bool lib_atomic_op (string symbol, int & op, int & bytes);
    void code_lib_atomics ();
    void lib_lazy_use (string symbol);
    void code_lib_lazy ();
    void code_late_functions ();
    int implicit_ctor_done = 0, implicit_dtor_done = 0, lib_tables_done = 0;   // items of the lists already written
    void lib_store_vptrs_at (CmmClass * cls, int r);
    CmmSimpleDecl * lib_anon_field (CmmClass * cls, string name);
    long lib_member_shift (CmmClass * obj, CmmSimpleDecl * field);   // offset of the base with the member in an object of obj
    int late_done = 0;                           // cpp_late_functions with a label
    Dictionary <CmmSimpleDecl *, bool> late_own; // ... whose code is made at the end (not a function of the program already)
    void late_labels ();
    int ctor_label (CmmClass * cls, int inx);
    int dtor_label (CmmClass * cls);
    int vtable_label (CmmClass * cls);
    int static_field_label (CmmSimpleDecl * field);
    void load_this (int r);
    void lea_loc (int r, ObjLoc & loc);
    void call_aligned (CallTarget & target);
    void call_ctor (CmmClass * cls, SelfArg & self, Sequence <CmmExpr *> & args,
                    CmmBasic * where, CmmClass * derived, int avail);
    void construct_object (ObjLoc loc, CmmType * type, Sequence <CmmExpr *> & args);
    void destruct_object (ObjLoc loc, CmmType * type);
    bool object_needs (CmmType * type, bool ctor);
    CmmExpr * copy_init_field (CmmSimpleDecl * field, CmmCtorInitializer * init);   // a (x) - kopie objektu
    void run_cleanup (CmmItemSect * cleanup);   // CmmReturnCleanStat: CmmDestroyStat items
    void emit_dtor (DtorVar & d);
    void destroy_local (CmmSimpleDecl * decl);   // CmmDestroyStat (lower-lifetime.cc)
    void register_fini (int label);
    void gen_new (CmmNewExpr * n, int t, int avail);
    void gen_delete (CmmDeleteExpr * d, int t, int avail);
    void func_prologue (int label, string name);
    void func_epilogue ();
    long frame_of (CmmSimpleDecl * pdecl, CmmItem * body, bool with_this, Sequence <CmmSimpleDecl *> & params,
                   CmmClass * ctor_cls = nullptr, CmmCtorInitializer * ctor_init = nullptr);
    void store_params (Sequence <CmmSimpleDecl *> & params, bool with_this);
    void code_method (CmmClass * cls, CmmSimpleDecl * decl, CmmSimpleDecl * defn);
    void code_constructor (CmmClass * cls, CmmSimpleDecl * ctor, int inx);
    void code_destructor (CmmClass * cls);
    void code_class (CmmClass * cls);
    void code_fini (int label, string name, Sequence <DtorVar> & objects);
    void add_pending_fini (int label, Sequence <DtorVar> & objects);
    void static_object (CmmSimpleDecl * decl);

    void code_expr (CmmExpr * e);
    void code_cond (CmmItem * item, bool jump_if, int label);
    void test_value (int t, CmmType * type, bool jump_if, int label);
    void code_local (CmmSimpleDecl * decl);
    void code_local_inner (CmmSimpleDecl * decl);
    void local_value (CmmSimpleDecl * decl, AsmVar * v);
    void local_end (CmmSimpleDecl * decl, int mark);   // the temporaries of the value of a local declaration   // inicializace na miste promenne
    void init_local (Memory m, CmmType * type, CmmInitItem * init);
    void init_local_string (Memory m, CmmType * type, CmmStringValue * sv, long size);
    void code_return (CmmExpr * expr, CmmItemSect * cleanup);
    void code_stat (CmmItem * stat);
    void loop_body (CmmItem * body, int brk, int cont);
    void code_switch (CmmSwitchStat * s);
    void switch_labels (CmmItem * stat, Dictionary <CmmItem *, int> & labels, int & default_label);
    Dictionary <CmmItem *, int> nested_case_labels;   // case in a loop of a switch (Duff's device)
    void alloc_local (CmmSimpleDecl * decl, long & offset);
    long data_align;      // alignment of the data of the next a_data_begin (8: the usual one)
    bool frame_sret = false;   // frame_of: the function has the address of its result object (func_prologue: a_func_sret)
    int frame_stack_args = 0;  // frame_of: the number of its arguments on the stack
    long global_align (CmmSimpleDecl * decl);   // alignment of a global variable: its attribute, its type
    void case_compare (CmmCaseStat * c, long long v, int label);   // case v: / case v ... high:
    Dictionary <CmmSimpleDecl *, bool> nested_funcs;   // functions defined in bodies of functions (a source of C)
    void collect_nested (CmmItem * stat, Sequence <CmmSimpleDecl *> & funcs);
    CmmSimpleDecl * cur_local = nullptr;   // the local variable whose value is compiled (size_of)
    Dictionary <CmmExpr *, bool> flags_value_args;   // arguments QFlags <E> of calls through pointers to functions (emit_call)
    bool c_float_abi ();   // a source of C: float parameters and results in single precision
    bool vla_decl (CmmSimpleDecl * decl);   // local array of a variable size
    void scan_locals (CmmItem * stat, long & offset, long & min_offset);
    void code_function (CmmSimpleDecl * decl);
    void global_variable (CmmSimpleDecl * decl, bool local_static = false);
    void global_init (CmmExpr * e, long size, CmmType * type = nullptr);
    long global_data (CmmType * type, CmmInitItem * init, long size);
    void collect (CmmItemSect * list, Sequence <CmmSimpleDecl *> & funcs, Sequence <CmmSimpleDecl *> & vars);

    int depth;            // polozky na zasobniku nad ramcem (zarovnani pri volani)
    int ret_label;
    /* oddeleny preklad (soubory cmm, gram ...): funkce s telem ve tride, implicitni
       konstruktor / destruktor, static funkce - lokalni symbol (v kazdem souboru);
       ostatni globalni; navesti bez definice v souboru vypisi vystupni tridy jako extern */
    bool func_local = false;
    // a function with ... (frame_of): the registers of the arguments saved by store_params (rdi .. r9,
    // xmm0 .. xmm7: 176 bytes) and the va_list of __cm_va_start (24 bytes) - System V x86-64
    long va_save_off = 0;      // 0 = not a function with ...
    long va_struct_off = 0;
    int va_gp = 0, va_fp = 0, va_stack = 0;   // registers and stack slots of the named parameters
    bool func_weak = false;    // a weak global symbol (an instance of a template)
    Dictionary <string, int> goto_labels;           // navesti goto ve funkci (again:)
    Dictionary <CmmSimpleDecl *, AsmVar *> pic_vars;   // --pic: global variables of this unit, used as extern ones (the data: code_program)
    Dictionary <CmmSimpleDecl *, bool> extern_vars; // extern int x; (definice v jinem souboru)
    Sequence <CmmSimpleDecl *> extern_decls;         // totez jako seznam (propojeni s definici ve stejnem souboru)
    Dictionary <CmmSimpleDecl *, bool> static_field_defined; // int T::x; v tomto souboru
    Dictionary <CmmSimpleDecl *, CmmSimpleDecl *> static_field_defns; // its definition: the size of int T::t [] = { ... };
    int goto_label (string name);
    bool is_extern_var (CmmDecl * decl);
   bool lib_data_here (CmmSimpleDecl * d);
   void collect_local_classes (CmmBasic * b, int depth, bool statement);   // classes with methods in function bodies (instr-asm-class.cc)
   void collect_body_classes (CmmItemSect * list);   // a variable of a header: its data are made here (instr-asm-stat.cc)
    long frame_size;
    Sequence <int> break_labels;
    Sequence <int> continue_labels;
    Sequence <CmmSimpleDecl *> data_vars;   // globalni promenne - data az po kodu
    Sequence <bool> data_static;

    /* tridy */
    Dictionary <CmmSimpleDecl *, int> method_labels;
    Dictionary <string, int> label_names;          // pouzita jmena (pretizene metody)
    Dictionary <string, int> ctor_labels;        // konstruktor: "Trida#index" => navesti
    Dictionary <CmmClass *, int> ctor_count;     //   pocet navesti konstruktoru tridy
    Dictionary <CmmClass *, int> dtor_labels;
    Dictionary <CmmClass *, int> vtable_labels;
    Dictionary <CmmSimpleDecl *, int> vthunk_labels;   // &T::f virtualni metody (method_value_label)
    Sequence <CmmSimpleDecl *> vthunk_order;
    int method_value_label (CmmSimpleDecl * f);
    Dictionary <CmmSimpleDecl *, int> static_field_labels;
    Sequence <CmmSimpleDecl *> static_field_order;   // poradi statickych polozek (data)
    Sequence <CmmClass *> all_classes;
    Sequence <CmmSimpleDecl *> global_objects;
    Dictionary <CmmSimpleDecl *, CmmSimpleDecl *> static_object_field;   // QString T::s; (a definition in global_objects) => the member
    AsmVar * this_var;          // this v metode, konstruktoru, destruktoru
    int pure_label;             // cm_pure_virtual (abort)
    int fini_tab;               // tabulka funkci fini (destruktory po main), pocet
    int fini_count;
    int fini_sites;
    bool use_fini;
    int global_fini;            // cm_global_fini (destruktory globalnich objektu)
    Dictionary <int, string> label_text;           // jmena navesti funkci (a_func_begin)
    Sequence <int> pending_fini;                 // funkce fini k vygenerovani: navesti,
    Sequence <long> pending_fini_end;            //   jeji objekty pending_objects [predchozi konec .. konec)
    Sequence <DtorVar> pending_objects;
    Sequence <int> guard_labels;              // staticke lokalni objekty: priznak konstrukce
    Dictionary <CmmSimpleDecl *, CmmExpr *> static_field_inits;  // int T::x = 1;
    Dictionary <CmmSimpleDecl *, CmmInitItem *> static_field_lists;   // const QMetaObject T::staticMetaObject = { { ... } };
    string unique_name (string name);
    int named_label (string name, bool function);
};

/* ------------------------------------------------------------------------ */

string reg_name (int reg);
string reg8_name (int reg);
string reg16_name (int reg);
string reg32_name (int reg);

string reg_set (int regs);

CmmExpr * simple_stat_to_expr (CmmItem * item);
CmmExpr * get_index (CmmIndexExpr * expr);

/* ------------------------------------------------------------------------ */

void pasm_compile (CmmItemSect * decl_list, string output_file_name, string system_dir); // x.asm, x.o, x.lst
void pasm_compile_files (CmmItemSect * decl_list, string system_dir, string asm_name, string obj_name, string lst_name);   // "" - not written

/* ------------------------------------------------------------------------ */

CLOSE_NAMESPACE

#endif // INSTR_ASM_H
