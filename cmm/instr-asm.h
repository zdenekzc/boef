
#ifndef INSTR_ASM_H
#define INSTR_ASM_H

#include "std.h"
#include <cstdint>
#include "cmm_decl.h" // Memory
#ifdef PYTHON_GRM
#include "cmm_parser.hpp"
#else
#include "cmm_data.hpp"
#endif
#include "sequence.h"   // cecko: Sequence a Dictionary misto std::vector a std::map (samopreklad)
#include "dictionary.h"
#include "cpp-common.h" // tridy C++ (Qt): plan volani

OPEN_NAMESPACE

#ifdef PYTHON_GRM
typedef CmmBasicKind CmmKind;
#else
typedef CmmBasic_kind CmmKind;
#endif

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

/* Generator kodu x86-64 (System V ABI); instrukce vypisuje odvozena trida (a_...)
   v instr-pasm.cc: seznam instrukci pasm (../asm/asmlist.h - i uzly AN_CFI pro
   .eh_frame), ktery prelozi knihovna pasm (libpasm.a) primo na objekt ELF64.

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
    long off;
    Memory mem;
    ObjLoc () : in_this (false), off (0) { }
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
    bool str;          // vlastni lokalni retezec (cminirt): cm_release
    int desc;          // kontejner: popis typu (cminirt cm_Type) - cm_drop
    DtorVar () : type (nullptr), str (false), desc (0) { }
};

class AsmModule : public ConstSizes   // sizeof v konstantach (cmm-classes.cc)
{
public:
    AsmModule ();
    virtual ~AsmModule () { }

    Sequence <string> system_dirs;    // nahradni hlavicky C-- - deklarace se neprekladaji
    void code_program (CmmItemSect * decl_list);

protected:
    /* ---- vystup instrukci (instr-pasm.cc: seznam instrukci pasm) ---- */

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
    virtual void a_lea_extern (int r, string name) = 0;   // adresa funkce z libc
    /* data */
    virtual void a_data_begin (int label, bool global) = 0;
    virtual void a_data_q (long long v) = 0;
    virtual void a_data_q_label (int label) = 0;
    virtual void a_data_q_extern (string name) = 0;          // adresa funkce z knihovny (puts)
    virtual void a_data_b (long long v) = 0;
    virtual void a_data_string (string text) = 0;          // "..." vcetne nuly
    virtual void a_data_zero (long n) = 0;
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
    long cpp_temp_used;         // pridelene v teto funkci
    Sequence <long> cpp_live_off;          // zive docasne objekty: posun, trida
    Sequence <CmmClass *> cpp_live_cls;
    Sequence <int> cpp_live_desc;          // objekt C-- / kontejner s popisem cm_Type: cm_drop
    long cpp_expr_bytes (CmmBasic * e);
    long cpp_stat_bytes (CmmItem * stat);
    long cpp_alloc_temp (CmmClass * cls);
    int cpp_full_begin ();
    void cpp_full_end (int mark, bool keep_result);
    void cpp_full_end_desc (int mark);
    bool cpp_gen (CmmExpr * e, int t, int avail, bool want_addr);
    void cpp_exec (CppNode * n, int avail);
    void cpp_call_node (CppNode * n, long self_temp, int avail);
    void cpp_push_value (CppNode * n, int avail, Sequence <int> & kinds);
    int cpp_eightbytes (CmmClass * cls, bool & real);
    void cpp_local (CmmSimpleDecl * decl);
    Dictionary <CmmClass *, int> cpp_vt_labels;     // kopie vtable baze C++ (trida C-- odvozena od Qt)
    Dictionary <CmmClass *, int> cpp_vt_done;
    Dictionary <string, int> cpp_thunk_labels;       // D1, D0 trid odvozenych od C++
    int cpp_thunk_label (string name);
    int cpp_load_args (Sequence <int> & kinds, int & nxmm);
    void cpp_derived_ctor (CmmClass * cls, Sequence <CmmExpr *> & args);
    void cpp_derived_dtor (CmmClass * cls);
    void cpp_derived_thunks (CmmClass * cls);
    long cpp_ctor_init_bytes (CmmSimpleDecl * pdecl, CmmClass * cls);
    bool cpp_return (CmmExpr * e);
    void cpp_arg_addr (CmmExpr * arg, CmmClass * copy_cls, int r, int avail);
    void cpp_global (CmmSimpleDecl * decl, ObjLoc loc);
    void cpp_dtor_at (CmmClass * cls, int addr_reg);
    bool cpp_new (CmmNewExpr * n, int t, int avail);
    bool cpp_delete (CmmDeleteExpr * d, int t, int avail);
    Sequence <int> param_src; // zdroj parametru: 0..5 registr, 100+k xmm k, -1 zasobnik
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
    void gen_addr (CmmExpr * e, int t, int avail);
    void gen_base_index (CmmExpr * left, bool base_is_array, CmmExpr * right, int t, int avail, int & rb, int & ri);
    void load (int t, Memory m, CmmType * type);
    int scalar_size (CmmType * type);   // 1, 2, 4, 8 bajtu v pameti
    void store (Memory m, int r, CmmType * type);
    void gen (CmmExpr * e, int t, int avail);
    void emit_op (CmmKind kind, int ra, int rb, CmmExpr * right_operand, bool uns);
    void emit_special (CmmKind kind, int ra, int rb, CmmExpr * right, bool uns, CmmType * ltype = nullptr);
    void normalize (int r, CmmType * type);   // int: vysledek v rozsahu typu (ne --wide-int)
    long ptr_size (CmmExpr * e);
    void scale (int r, long size);
    void gen_binary (CmmBinaryExpr * b, int t, int avail);
    Memory lvalue (CmmExpr * e, int & areg, int avail, int prefer);
    void gen_assign (CmmBinaryExpr * b, int t, int avail);
    void gen_inc_dec (CmmExpr * e, int t, int avail);
    void gen_call (CmmCallExpr * call, int t, int avail);
    void gen_cond (CmmExpr * e, bool jump_if, int label, int avail);
    CmmExpr * cond_expr (CmmItem * item);
    void emit_call (SelfArg & self, Sequence <CmmExpr *> & args, CmmSimpleDecl * fdecl,
                    CallTarget & target, int avail, SelfArg * ret = nullptr);
    bool returns_object (CmmSimpleDecl * d);
    /* Sequence, Dictionary */
    string cont_kind (CmmType * t);
    bool is_value_type (CmmType * type);
    long value_size (CmmType * type);
    bool needs_rt_copy (CmmType * type);
    void copy_value (int dst, int src, CmmType * type, int tmp, int cdesc = 0);
    void move_value (int dst, int src, CmmType * type, int tmp);   // bitova kopie docasne hodnoty
    /* popisy typu cm_Type (cminirt): uvolneni a kopie retezcu, kontejneru, objektu */
    int desc_new (string key, long kind, long size);
    int desc_str ();
    int desc_cont (CmmTemplateName * tn);
    int desc_targ (CmmTemplateName * tn, int inx);
    int desc_class (CmmClass * cls);
    int desc_decl (CmmSimpleDecl * decl);
    int desc_value (CmmType * type, CmmExpr * e);   // hodnota typu (objekt, kontejner - z vyrazu e)
    void desc_arg (int desc);                       // adresa popisu jako argument cminirt (rt_arg)
    void emit_descs ();
    bool moves_from (CmmExpr * e);                  // docasna hodnota (vysledek volani) - presun
    void unlive_slot (CmmExpr * e);                 // presunuty vysledek volani: bez uvolneni na konci vyrazu
    Dictionary <string, int> desc_keys;
    Sequence <int> desc_label;
    Sequence <long> desc_kind;
    Sequence <long> desc_size;
    Sequence <int> desc_elem;
    Sequence <int> desc_dtor;
    Sequence <int> desc_first;     // polozky: desc_foff / desc_flab [desc_first .. desc_first + desc_nf)
    Sequence <int> desc_nf;
    Sequence <long> desc_foff;
    Sequence <int> desc_flab;
    void copy_fields (int dst, int src, long base, CmmClass * cls);
    CmmType * pointer_to (CmmType * t);
    CmmType * targ_type (CmmTemplateName * tn, int inx);
    void load32 (int r, Memory m);
    long elem_size (CmmType * et);
    void check_dict_key (CmmTemplateName * tn);
    void elem_value (CmmTemplateName * tn, int inx, CmmExpr * x, int r, int all);
    void dict_key (CmmTemplateName * tn, CmmExpr * x, int r, int all);
    bool container_index (CmmIndexExpr * ix, int t, int avail);
    bool container_method (CmmCallExpr * call, int t, int avail);
    void range_for (CmmForStat * s);
    Dictionary <CmmForStat *, long> range_slots;   // for (T x : s): index, adresa kontejneru
    int class_info_label (CmmClass * cls);
    void gen_modern_cast (CmmModernCastExpr * m, int t, int avail, bool want_addr);
    Dictionary <CmmClass *, int> info_labels;      // Trida_cm_info { jmeno, baze }
    Sequence <CmmClass *> info_order;
    /* std::string */
    void rt_arg ();                         // argument volani behove knihovny je v rax => zasobnik
    void rt_finish (string name, int count); // argumenty do registru, volani
    void str_obj_value (CmmExpr * obj, bool is_ptr, int r, int all);
    void cont_addr (CmmExpr * obj, bool is_ptr, int r, int all);
    void dict_ref (CmmTemplateName * tn, CmmExpr * obj, bool is_ptr, int kind, CmmExpr * key, long vs, bool get, int all);
    void store_elem (CmmTemplateName * tn, int inx, CmmExpr * x, CmmType * et, int all);
    void elem_result (int t, CmmType * et);
    void fit_int (int r, CmmType * type, bool with_bool);
    void bool_result (int t);
    void str_value (CmmExpr * x, int t, int avail);
    void str_operand (CmmExpr * x, int t, int avail);
    void str_cstr (int t);
    bool string_expr (CmmExpr * e, int t, int avail);
    bool is_string_ctor_call (CmmCallExpr * call);
    bool str_expr (CmmExpr * x);
    void string_ctor (Sequence <CmmExpr *> & args, int t, int avail);
    bool string_method (CmmCallExpr * call, int t, int avail);
    bool to_string_call (CmmCallExpr * call, Sequence <CmmExpr *> & args, int t, int avail);
    int empty_label = 0;        // retezec "" (c_str prazdneho retezce)
    void copy_object (int dst, int src, long size, int tmp);
    void zero_mem (Memory m, long size);
    bool aggregate_init (CmmType * type, int arg_count);
    CmmInitList * aggregate_list (Sequence <CmmExpr *> & args);
    void set_vptr (int obj, CmmClass * cls, int tmp);
    void obj_calls_expr (CmmExpr * e, Sequence <CmmCallExpr *> & out);
    void obj_calls_stat (CmmItem * stat, Sequence <CmmCallExpr *> & out);
    AsmVar * ret_var;                           // adresa mista pro vysledek objekt
    Dictionary <CmmCallExpr *, long> ret_slots;   // volani vracejici objekt: misto v ramci
    void self_into (SelfArg & self, int r, int avail);
    CmmExpr * default_value (CmmSimpleDecl * func, int inx);

    /* tridy */
    void class_layout (CmmClass * cls);
    long class_size (CmmClass * cls);
    long field_offset (CmmSimpleDecl * field);
    long vptr_offset (CmmClass * cls);
    CmmSimpleDecl * access_field (CmmAccessExpr * access, bool must = true);
    bool is_object_type (CmmType * type);       // trida hodnotou (ne ukazatel)
    bool is_aggregate (CmmType * type);         // pole nebo objekt: hodnota = adresa
    int method_label (CmmClass * cls, CmmSimpleDecl * decl);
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
    void emit_dtors (size_t mark);
    /* retezce s pocitanim referenci (cminirt) */
    Dictionary <CmmSimpleDecl *, bool> owned_strings;   // vlastni lokalni retezce
    bool owned_string (CmmExpr * e);
    void rt_call0 (string name);                        // volani bez argumentu (rdi ... uz nastavene)
    void str_mark_begin ();                             // cm_tmp_mark - znacka na zasobnik
    void str_retain_inline (int r);                     // cm_retain bez volani
    void str_mark_end (bool keep_rax);                  // cm_tmp_end (znacka ze zasobniku)
    void register_fini (int label);
    void gen_new (CmmNewExpr * n, int t, int avail);
    void gen_delete (CmmDeleteExpr * d, int t, int avail);
    void func_prologue (int label, string name);
    void func_epilogue ();
    long frame_of (CmmSimpleDecl * pdecl, CmmItem * body, bool with_this, Sequence <CmmSimpleDecl *> & params);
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
    void cond_decl_value (CmmSimpleDecl * decl, int t);
    void code_local (CmmSimpleDecl * decl);
    void init_local (Memory m, CmmType * type, CmmInitItem * init);
    void init_local_string (Memory m, CmmType * type, CmmStringValue * sv, long size);
    void code_stat (CmmItem * stat);
    void loop_body (CmmItem * body, int brk, int cont, long mark = -1);
    void code_switch (CmmSwitchStat * s);
    void alloc_local (CmmSimpleDecl * decl, long & offset);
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
    Dictionary <string, int> goto_labels;           // navesti goto ve funkci (again:)
    Dictionary <CmmSimpleDecl *, bool> extern_vars; // extern int x; (definice v jinem souboru)
    Sequence <CmmSimpleDecl *> extern_decls;         // totez jako seznam (propojeni s definici ve stejnem souboru)
    Dictionary <CmmSimpleDecl *, bool> static_field_defined; // int T::x; v tomto souboru
    int goto_label (string name);
    bool is_extern_var (CmmDecl * decl);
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
    Dictionary <CmmSimpleDecl *, int> static_field_labels;
    Sequence <CmmSimpleDecl *> static_field_order;   // poradi statickych polozek (data)
    Sequence <CmmClass *> all_classes;
    Sequence <CmmSimpleDecl *> global_objects;
    Sequence <DtorVar> dtor_vars;
    Sequence <long> break_marks;
    Sequence <long> continue_marks;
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

/* ------------------------------------------------------------------------ */

CLOSE_NAMESPACE

#endif // INSTR_ASM_H
