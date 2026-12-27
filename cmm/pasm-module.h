/* pasm-module.h - class PasmModule: declarations (docs/refactoring.md R7).
   The methods are defined in instr-pasm.cc, which includes this file at the place
   of the class (inside the namespace, after the types the class uses). */

#ifndef PASM_MODULE_H
#define PASM_MODULE_H

class PasmModule : public AsmModule
{
   /* soukroma pole na zacatku: cmm nepozna clena, na ktery odkazuje metoda
      (nebo inicializacni seznam) deklarowana pred nim - samopreklad (--pasm) */
private:
   Dictionary <int, AsmLabel *> labels;      // navesti AsmModule => pasm
   Dictionary <int, string> names;                  // jmena funkci a promennych (a_symbol)
   Sequence <int> named;                            //   v poradi a_symbol
   Dictionary <int, bool> defined;                  // navesti definovana v tomto souboru
   Dictionary <string, AsmLabel *> externs;   // funkce z knihovny
   Sequence <string> extern_order;
   Sequence <int> public_order;
   Dictionary <int, bool> is_public;
   Dictionary <int, bool> weak;                     // weak symbols (instances of templates)
   int sym_count;

   int pro;                                  // stav prologu: 0 zacatek, 1 push rbp, 2 mov rbp, rsp
                                             // (s ramcem), 3 telo, 4 .. 8 push rbx .. r15, 9 epilog
   long cfi_frame;
   bool cfi_open;
   int saved_pro;                            // stav pred epilogem (restore_state)
   AsmNode * code_end;

public:
   AsmProgram prog;
   AsmNode * ext_cur;     // extrn / public (doplni se na konci)
   AsmNode * str_cur;     // retezcove konstanty (zacatek datoveho segmentu)
   AsmNode * data_cur;    // ostatni data

   AsmListNames list_names;   // jmena pro vystupy ze seznamu (instr-list.h)

   PasmModule ();
   ~PasmModule ();
   void program (CmmItemSect * decl_list);
   void store_text (string file_name);
   void lib_uses_write (string file_name);
   Sequence <string> lib_main_classes;   // classes defined in the main file: "class Name" (--lib-uses)
   void assemble (string base, bool listing = true);

private:   void cfi (int kind, int reg, long long value);

public:
   static void uleb (Sequence <int> & out, unsigned long long v)
   {
      do
      {
         int b = (int) (v & 0x7F);
         v >>= 7;
         if (v != 0) b |= 0x80;
         out.add (b);
      }
      while (v != 0);
   }

   void eh_dd (long long v);
   void eh_dq_offset (int label);
   void eh_bytes (Sequence <int> & bytes);
   void eh_line (string line);

   /* bajty DW_CFA pro uzel AN_CFI */
   static void cfi_bytes (Sequence <int> & out, AsmNode * n)
   {
      int reg = dwarf_reg ((int) n->cfi_reg - (int) RAX);
      long long v = n->value;
      switch (n->cfi)
      {
         case ASM_CFI_DEF_CFA_OFFSET:   out.add (0x0E); uleb (out, v); break;
         case ASM_CFI_DEF_CFA_REGISTER: out.add (0x0D); uleb (out, reg); break;
         case ASM_CFI_DEF_CFA:          out.add (0x0C); uleb (out, reg); uleb (out, v); break;
         case ASM_CFI_OFFSET:           out.add (0x80 | reg); uleb (out, (- v) / 8); break;   // data alignment -8
         case ASM_CFI_RESTORE:          out.add (0xC0 | reg); break;
         case ASM_CFI_REMEMBER_STATE:   out.add (0x0A); break;
         case ASM_CFI_RESTORE_STATE:    out.add (0x0B); break;
         default: break;
      }
   }

   void emit_eh_frame ();

private:   AsmLabel * label_named (string name);

   /* jmeno pro pasm: prefix s cislem (jednoznacne i bez velkych pismen) + jmeno, nejvyse 31 znaku */
   static string pasm_name (string prefix, int n, string name)
   {
      string s = prefix + IntToStr (n) + "_" + name;
      if (s.length () > 31) s = s.substr (0, 31);
      return s;
   }

   AsmLabel * lab (int n);
   AsmLabel * ext (string name);
   void make_public (int n);
   AsmOp R (int r);

   /* prima hodnota: mimo 32 bitu sestnactkove (tisk bez znamenka) */
   static AsmOp imm (long long v)
   {
      if (v < MIN_32_INT || v > MAX_32_INT) return AsmImmHex (v);
      return AsmImm (v);
   }

   AsmOp mem (Memory & m, int size);
   AsmOp sized (Memory & m);
   AsmOp sized_reg (Memory & m, int r);
   void ins0 (keyword k);   void ins1 (keyword k, AsmOp a);   void ins2 (keyword k, AsmOp a, AsmOp b);   void ins3 (keyword k, AsmOp a, AsmOp b, AsmOp c);
   AsmNode * data_begin (AsmNode * cur);   AsmNode * data_end (AsmNode * code);
   void emit_bytes (string value, bool zero);
   void data_item (keyword dir, AsmOp item);

protected:   void a_symbol (int label, string name, bool function) override;

   void a_func_begin (int label, string name) override;
   void a_bind (int label) override;   void a_jmp (int label) override;   void a_jcc (AsmCond cc, int label) override;
   void a_fop (AsmFOp op, int d, int s) override;   void a_cvt_i2d (int r) override;   void a_cvt_d2i (int r) override;   void a_round_f (int r) override;   void a_fcmp (int x, int y) override;   void a_fcmp_zero (int x) override;   void a_fneg (int r) override;   void a_movq_xr (int x, int r) override;   void a_movq_rx (int r, int x) override;   void a_cvt_x (bool to_double, int x) override;
   void a_mov_rr (int d, int s) override;
   AsmNode * data_seg = nullptr;   // the directive of the data segment (use64 para / page)
   bool data_seg_page = false;
   void a_mov_ri (int r, long long v) override;
   void a_load (int r, Memory & m) override;
   void a_store (Memory & m, int r) override;
   void a_store_imm (Memory & m, long long v) override;   void a_lea (int r, Memory & m) override;   void a_op_rr (AsmBinOp op, int d, int s) override;   void a_op_rm (AsmBinOp op, int d, Memory & m) override;
   void a_op_ri (AsmBinOp op, int d, long long v) override;
   void a_op_mi (AsmBinOp op, Memory & m, long long v) override;
   void a_imul_rri (int d, int s, long long v) override;   void a_neg (int r) override;   void a_not (int r) override;   void a_test_rr (int x, int y) override;
   void a_setcc (AsmCond cc, int r) override;
   void a_shift_ri (bool left, int r, int n) override;   void a_shift_rcl (bool left, int r) override;   void a_cqo () override;   void a_idiv (int r) override;   void a_div (int r) override;   void a_shr_ri (int r, int n) override;   void a_shr_rcl (int r) override;   void a_movsx8 (int r) override;   void a_push (int r) override;   void a_pop (int r) override;   void a_leave () override;   void a_ret () override;   void a_call_label (int label) override;   void a_call_extern (string name) override;   void a_call_r (int r) override;   void a_lea_extern (int r, string name) override;   void a_got_extern (int r, string name) override;   void a_lea_static (int r, int label) override;
   void a_data_begin (int label, bool global) override;
   void a_data_q (long long v) override;   void a_data_q_label (int label) override;   void a_data_q_label_off (int label, long offset) override;   void a_data_q_extern (string name) override;   void a_data_b (long long v) override;
   void a_data_string (string text) override;
   void a_data_q_extern_off (string name, long offset) override;
   void a_data_weak (int label) override;
   void a_jmp_extern (string name) override;
   bool a_atomic (int op, int bytes) override;
   void * a_code_mark () override;
   bool a_code_rollback (void * mark, Sequence <int> & labels) override;
   Dictionary <int, bool> rolled_back;              // labels of functions whose code was taken back
   void a_data_zero (long n) override;
   void a_init_array (int label) override;
   AsmNode * init_cur = nullptr;   // after the data segment: the segment INIT_ARRAY
   void a_string_const (int label, string text) override;
};

#endif
