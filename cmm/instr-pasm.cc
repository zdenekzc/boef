/* instr-pasm.cc - vystup generatoru (instr-asm.cc, AsmModule) jako program
   pro assembler pasm v podobe spojoveho seznamu instrukci (../asm/asmlist.h,
   podobne jako ../cmini/instr.cc)

   cmm.bin --pasm x.asm vstup.c   =>  x.asm (text, AsmPrint), x.o (objekt ELF64),
                                       x.lst (vypis se strojovym kodem)
   gcc -no-pie x.o ../cminirt/cminirt.c -lm -o x

   - instrukce = konstanty keyword z ../asm/key.h (iMov, iAdd, ...), registry =
     vycet Register z ../asm/reg.h (RAX, R8B, ...), operandy AsmOp (AsmReg,
     AsmImm, AsmMem, AsmMemLab, AsmLab, AsmOffset, ...),
   - jeden AsmProgram, kurzory: extrn / public (doplni
     se na konci), retezcove konstanty, data (datovy segment) a kod (kodovy
     segment); data se vkladaji pres AsmSetCursor a kurzor se vrati na konec kodu,
   - jmena pro pasm: navesti L<n>, funkce a promenne N<n>_jmeno (pasm nerozlisuje
     velka a mala pismena, klicova slova jako add nebo loop, nejvyse 31 znaku),
     externi funkce X<n>_jmeno;  jmeno pro linker:  public N3_main 'main',
     extrn X1_printf: near 'printf',
   - preklad knihovnou pasm (../asm/pasmlib.h, libpasm.a): AsmAssemble - pasm
     cte instrukce a navesti primo z uzlu (faze 2); CMM_PASM=text =>
     AsmAssembleText (tisk na text po radcich, faze 1 - stejny vystup),
   - volani libc: call X (R_X86_64_PLT32), adresa funkce lea r, [X] (PC32),
     dq offset X (R_X86_64_64) - proto gcc -no-pie,
   - prolog a epilog vkladaji uzly AN_CFI (jako .cfi_... GNU as), pasm z nich sestavi .eh_frame. */

#include "instr-asm.h"

#include "conv.h"

#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cctype>   // isxdigit
#include <cstring>

/* asmlist.h a pasmlib.h jsou hlavicky C (cmm je cte take - typedef struct, extern "C") */
#include "../asm/asmlist.h"
#include "../asm/pasmlib.h"

OPEN_NAMESPACE

/* ---------------------------------------------------------------------- */

/* "text" s C escape sekvencemi => bajty (bez koncove nuly) */
static string pasm_decode (string text)
{
   if (text.length () >= 2 && text [0] == '"') text = text.substr (1, text.length () - 2);
   string result = "";
   int n = text.length ();
   for (int i = 0; i < n; i++)
   {
      char c = text [i];
      if (c != '\\' || i + 1 >= n) { result += c; continue; }
      c = text [++ i];
      switch (c)
      {
         case 'n': result += '\n'; break;
         case 't': result += '\t'; break;
         case 'r': result += '\r'; break;
         case 'a': result += '\a'; break;
         case 'b': result += '\b'; break;
         case 'f': result += '\f'; break;
         case 'v': result += '\v'; break;
         case 'x':
         {
            int v = 0;
            while (i + 1 < n && isxdigit ((unsigned char) text [i + 1]))
               v = v * 16 + (isdigit ((unsigned char) text [i + 1]) ? text [i + 1] - '0' : (tolower (text [i + 1]) - 'a' + 10)), i ++;
            result += (char) v;
            break;
         }
         default:
            if (c >= '0' && c <= '7')
            {
               int v = c - '0';
               for (int k = 0; k < 2 && i + 1 < n && text [i + 1] >= '0' && text [i + 1] <= '7'; k++)
                  v = v * 8 + (text [++ i] - '0');
               result += (char) v;
            }
            else result += c; // \\ \" \'
      }
   }
   return result;
}

/* registry AsmModule (0 = rax .. 15 = r15) => vycet Register z pasm */
static Register reg64 (int r) { return (Register) (RAX + r); }

static Register reg32 (int r)
{
   return r < 8 ? (Register) (EAX + r) : (Register) (R8D + r - 8);
}

static Register reg16 (int r)
{
   return r < 8 ? (Register) (AX + r) : (Register) (R8W + r - 8);
}

static Register reg8 (int r)
{
   if (r < 4) return (Register) (AL + r);          // al, cl, dl, bl
   if (r < 8) return (Register) (SPL + r - 4);     // spl, bpl, sil, dil
   return (Register) (R8B + r - 8);
}

static keyword op_key (AsmBinOp op)
{
   switch (op)
   {
      case OP_ADD:  return iAdd;
      case OP_SUB:  return iSub;
      case OP_IMUL: return iImul;
      case OP_AND:  return iAnd;
      case OP_OR:   return iOr;
      case OP_XOR:  return iXor;
      default:      return iCmp;
   }
}

static keyword jcc_key (AsmCond c)
{
   switch (c)
   {
      case C_L:  return iJl;
      case C_LE: return iJle;
      case C_G:  return iJg;
      case C_GE: return iJge;
      case C_E:  return iJe;
      case C_B:  return iJb;
      case C_BE: return iJbe;
      case C_A:  return iJa;
      case C_AE: return iJae;
      case C_P:  return iJp;
      case C_NP: return iJnp;
      default:   return iJne;
   }
}

static keyword setcc_key (AsmCond c)
{
   switch (c)
   {
      case C_L:  return iSetl;
      case C_LE: return iSetle;
      case C_G:  return iSetg;
      case C_GE: return iSetge;
      case C_E:  return iSete;
      case C_B:  return iSetb;
      case C_BE: return iSetbe;
      case C_A:  return iSeta;
      case C_AE: return iSetae;
      case C_P:  return iSetp;
      case C_NP: return iSetnp;
      default:   return iSetne;
   }
}

static keyword fop_key (AsmFOp op)
{
   return op == FOP_ADD ? iAddsd : op == FOP_SUB ? iSubsd : op == FOP_MUL ? iMulsd : iDivsd;
}

/* ====================================================================== */

/* .eh_frame (pasm): mista s pravidly CFI - navesti za instrukci, bajty DW_CFA v eh_bytes
   [first, first + count) (mimo tridu) */
struct PasmCfiGroup
{
   AsmLabel * label;
   int first;
   int count;
};

/* DWARF cislo registru x86-64 (AsmModule: 0 rax .. 15 r15) */
static int dwarf_reg (int r)
{
   if (r == rax) return 0;
   if (r == rdx) return 1;
   if (r == rcx) return 2;
   if (r == rbx) return 3;
   if (r == rsi) return 4;
   if (r == rdi) return 5;
   if (r == rbp) return 6;
   if (r == rsp) return 7;
   return r;   // r8 .. r15
}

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

   /* poradi inicializaci odpovida deklaracim (clenska pole jsou nyni prvni) */
   PasmModule () : sym_count (0), pro (0), cfi_frame (0), cfi_open (false),
                   ext_cur (nullptr), str_cur (nullptr), data_cur (nullptr)
   {
      AsmInit (&prog);
   }

   ~PasmModule () { AsmFree (&prog); }

   /* kostra programu, preklad, extrn a public na zacatek */
   void program (CmmItemSect * decl_list)
   {
      
      AsmTextLine (&prog, "; pasm x86-64 - prelozeno z C-- (cmm.bin --pasm, instr-asm.cc + instr-pasm.cc)");
      AsmTextLine (&prog, "; pasm -c -l x.asm && gcc -no-pie x.o cminirt.c -lm");
      AsmTextLine (&prog, "");
      AsmDir (&prog, ipX64, nullptr, nullptr);
      ext_cur = AsmTextLine (&prog, "");
      AsmTextLine (&prog, "");
      AsmDir (&prog, iSegment, label_named ("data"), "use64 para");
      str_cur = AsmTextLine (&prog, "; retezcove konstanty");
      data_cur = AsmTextLine (&prog, "; promenne");
      AsmDir (&prog, iEnds, label_named ("data"), nullptr);
      AsmTextLine (&prog, "");
      AsmDir (&prog, iSegment, label_named ("code"), "use64 para");
      AsmNode * code_end = AsmDir (&prog, iEnds, label_named ("code"), nullptr);
      AsmDir (&prog, iEnd, nullptr, nullptr);
      AsmSetCursor (&prog, code_end->prev);

      code_program (decl_list);
      if (cfi_open) { cfi (ASM_CFI_ENDPROC, 0, 0); cfi_open = false; }   // funkce bez ret
      this->code_end = code_end;

      AsmNode * save = AsmSetCursor (&prog, ext_cur);
      for (size_t i = 0; i < extern_order.size (); i++)
         AsmDir (&prog, iExtrn, externs.get (extern_order [i]), ("near '" + extern_order [i] + "'").c_str ());
      // oddeleny preklad: pojmenovana navesti bez definice v souboru (T::f, extern int x)
      for (int i = 0; i < named.size (); i++)
      {
         int n = named.get (i);
         if (! defined.contains (n) && labels.contains (n))
            AsmDir (&prog, iExtrn, lab (n), ("near '" + names.get (n) + "'").c_str ());
      }
      for (size_t i = 0; i < public_order.size (); i++)
      {
         int n = public_order [i];
         AsmDir (&prog, iPublic, lab (n), ("'" + names.get (n) + "'").c_str ());
      }
      AsmSetCursor (&prog, save);
   }

   /* text programu (stejny tvar cte pasm ve fazi 1) */
   void store_text (string file_name)
   {
      FILE * f = fopen (file_name.c_str (), "w");
      if (f == nullptr) fail ("Cannot write " + file_name);
      AsmPrint (&prog, f);
      fclose (f);
   }

   /* pasm -c -l:  base.o, base.lst */
   void assemble (string base)
   {
      char msg [512];
      int flags = PASM_ELFOBJ | PASM_LST;
      const char * how = getenv ("CMM_PASM");
      bool text = how != nullptr && string (how) == "text";
      int r = text ? AsmAssembleText (&prog, base.c_str (), flags, msg, sizeof (msg))
                   : AsmAssemble (&prog, base.c_str (), flags, msg, sizeof (msg));
      if (r != 0)
      {
         // "prog.asm(r,s) Error: ..." - radek r = r-ty uzel
         string m = string ("pasm: ") + msg;
         const char * p = strchr (msg, '(');
         if (p != nullptr)
            if (AsmNode * n = AsmNodeAtLine (&prog, atoi (p + 1)))
            {
               char line [256];
               AsmNodeLine (n, line, sizeof (line));
               m += string (" [") + line + "]";
            }
         fail (m);
      }
   }

private:
   /* pravidlo CFI za posledni instrukci (GNU as .cfi_..., pasm .eh_frame) */
   void cfi (int kind, int reg, long long value)
   {
      AsmCfi (&prog, kind, reg64 (reg), value);
   }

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

   void eh_dd (long long v)
   {
      AsmOp op = AsmImm (v);
      AsmData (&prog, nullptr, iDd, 1, &op);
   }

   void eh_dq_offset (int label)
   {
      AsmOp op = AsmOffset (lab (label));
      AsmData (&prog, nullptr, iDq, 1, &op);
   }

   void eh_bytes (Sequence <int> & bytes)
   {
      for (int i = 0; i < bytes.size (); i += 8)
      {
         int n = bytes.size () - i < 8 ? bytes.size () - i : 8;
         AsmOp op [8];
         for (int k = 0; k < n; k++) op [k] = AsmImm (bytes [i + k]);
         AsmData (&prog, nullptr, iDb, n, op);
      }
   }

   void eh_line (string line) { AsmTextLine (&prog, line.c_str ()); }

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

   /* .eh_frame pro pasm z uzlu AN_CFI (GNU as je cte jako .cfi_...): CIE (CFA = rsp + 8,
      navratova adresa na CFA - 8) a FDE pro kazdou funkci (.cfi_startproc .. endproc);
      pravidla plati PO instrukci pred uzlem - navesti na miste uzlu a
      DW_CFA_advance_loc4 o rozdil navesti (spocita pasm).  Presne i pro asynchronni
      rozvijeni (gdb, perf, signaly), ne jen v mistech volani (vyjimky). */
   void emit_eh_frame ()
   {
      Sequence <AsmLabel *> fde_start;
      Sequence <AsmLabel *> fde_end;
      Sequence <int> fde_first;          // skupiny [fde_first, fde_first + fde_count)
      Sequence <int> fde_count;
      Sequence <PasmCfiGroup> groups;
      Sequence <int> bytes;
      bool open = false;
      bool after_inst = true;            // od posledni skupiny byla instrukce
      AsmNode * n = prog.first;
      while (n != nullptr)
      {
         AsmNode * next = n->next;
         if (n->kind == AN_INST) after_inst = true;
         if (n->kind == AN_CFI)
         {
            AsmSetCursor (&prog, n);
            if (n->cfi == ASM_CFI_STARTPROC)
            {
               AsmLabel * l = AsmNewLabel (&prog, "EHS");
               AsmBind (&prog, l);
               fde_start.add (l);
               fde_end.add (nullptr);
               fde_first.add (groups.size ());
               fde_count.add (0);
               open = true;
               after_inst = false;
            }
            else if (n->cfi == ASM_CFI_ENDPROC)
            {
               if (open)
               {
                  AsmLabel * l = AsmNewLabel (&prog, "EHE");
                  AsmBind (&prog, l);
                  fde_end.change (fde_end.size () - 1, l);
               }
               open = false;
            }
            else if (open)
            {
               if (after_inst || groups.size () == fde_first.last ())
               {
                  PasmCfiGroup g;
                  g.label = AsmNewLabel (&prog, "EHL");
                  AsmBind (&prog, g.label);
                  g.first = bytes.size ();
                  g.count = 0;
                  groups.add (g);
                  fde_count.change (fde_count.size () - 1, fde_count.last () + 1);
                  after_inst = false;
               }
               Sequence <int> b;
               cfi_bytes (b, n);
               for (int k = 0; k < b.size (); k++) bytes.add (b.get (k));
               PasmCfiGroup g = groups.last ();
               g.count += b.size ();
               groups.change (groups.size () - 1, g);
            }
         }
         n = next;
      }

      AsmSetCursor (&prog, code_end);
      AsmDir (&prog, iSegment, label_named ("EH_FRAME"), "use64 para");
      AsmTextLine (&prog, "; .eh_frame - CFI pro unwind (z uzlu AN_CFI)");

      AsmLabel * cie = AsmNewLabel (&prog, "EHC");
      AsmBind (&prog, cie);

      /* CIE: 4 (delka) + 20 bajtu => FDE zacina na nasobku 8 */
      eh_dd (20);              // delka CIE (bez pole delky)
      eh_dd (0);               // CIE id (.eh_frame)
      Sequence <int> cie_data;
      cie_data.add (1);        // version
      cie_data.add ('z');      // augmentation "z"
      cie_data.add (0);
      cie_data.add (1);        // code alignment
      cie_data.add (0x78);     // data alignment -8 (SLEB128)
      cie_data.add (16);       // return address register (RIP)
      cie_data.add (0);        // augmentation data length
      cie_data.add (0x0C); uleb (cie_data, 7); uleb (cie_data, 8);  // DW_CFA_def_cfa rsp, 8
      cie_data.add (0x80 | 16); uleb (cie_data, 1);                 // return address = CFA - 8
      while (cie_data.size () < 16) cie_data.add (0);               // DW_CFA_nop
      eh_bytes (cie_data);

      for (int i = 0; i < fde_start.size (); i++)
      {
         if (fde_end.get (i) == nullptr) continue;
         /* delka FDE: CIE pointer 4, pc_begin 8, pc_range 8, augmentation 1,
            pro kazde misto advance_loc4 (1 + 4) a pravidla */
         int len = 4 + 8 + 8 + 1;
         for (int k = 0; k < fde_count.get (i); k++)
            len += 5 + groups.get (fde_first.get (i) + k).count;
         int pad = (8 - (4 + len) % 8) % 8;     // FDE zarovnany na 8 bajtu (DW_CFA_nop)
         len += pad;

         eh_dd (len);
         AsmLabel * ptr = AsmNewLabel (&prog, "EHP");
         AsmBind (&prog, ptr);
         eh_line (string ("dd ") + ptr->name + " - " + cie->name);
         AsmOp op = AsmOffset (fde_start.get (i));
         AsmData (&prog, nullptr, iDq, 1, &op);
         eh_line (string ("dq ") + fde_end.get (i)->name + " - " + fde_start.get (i)->name);
         Sequence <int> zero;
         zero.add (0);        // augmentation data length
         eh_bytes (zero);

         AsmLabel * prev = fde_start.get (i);
         for (int k = 0; k < fde_count.get (i); k++)
         {
            PasmCfiGroup g = groups.get (fde_first.get (i) + k);
            Sequence <int> adv;
            adv.add (0x04);                               // DW_CFA_advance_loc4
            eh_bytes (adv);
            eh_line (string ("dd ") + g.label->name + " - " + prev->name);
            Sequence <int> rules;
            for (int m = 0; m < g.count; m++) rules.add (bytes.get (g.first + m));
            eh_bytes (rules);
            prev = g.label;
         }
         Sequence <int> nops;
         for (int k = 0; k < pad; k++) nops.add (0);      // DW_CFA_nop
         if (nops.size () > 0) eh_bytes (nops);
      }

      eh_dd (0);               // konec .eh_frame
      AsmDir (&prog, iEnds, label_named ("EH_FRAME"), nullptr);
   }

private:
   AsmLabel * label_named (string name) { return AsmNamedLabel (&prog, name.c_str ()); }

   /* jmeno pro pasm: prefix s cislem (jednoznacne i bez velkych pismen) + jmeno, nejvyse 31 znaku */
   static string pasm_name (string prefix, int n, string name)
   {
      string s = prefix + IntToStr (n) + "_" + name;
      if (s.length () > 31) s = s.substr (0, 31);
      return s;
   }

   AsmLabel * lab (int n)
   {
      if (labels.contains (n)) return labels.get (n);
      AsmLabel * l = names.contains (n) ? label_named (pasm_name ("N", n, names.get (n)))
                                        : label_named ("L" + IntToStr (n));
      labels.store (n, l);
      return l;
   }

   AsmLabel * ext (string name)
   {
      if (externs.contains (name)) return externs.get (name);
      AsmLabel * l = label_named (pasm_name ("X", ++ sym_count, name));
      externs.store (name, l);
      extern_order.add (name);
      return l;
   }

   void make_public (int n)
   {
      if (is_public.contains (n)) return;
      is_public.store (n, true);
      public_order.add (n);
   }

   AsmOp R (int r) { return AsmReg (reg64 (r)); }

   /* prima hodnota: mimo 32 bitu sestnactkove (tisk bez znamenka) */
   static AsmOp imm (long long v)
   {
      if (v < MIN_32_INT || v > MAX_32_INT) return AsmImmHex (v);
      return AsmImm (v);
   }

   /* adresa:  size 1 byte ptr, 8 qword ptr, 0 bez PTR (lea) */
   AsmOp mem (Memory & m, int size)
   {
      if (m.base == NO_REG && m.label != 0) return AsmMemLab (size, lab (m.label), m.offset);
      if (m.scale != 0) return AsmMemIdx (size, reg64 (m.base), reg64 (m.index), m.scale, m.offset);
      return AsmMem (size, reg64 (m.base), m.offset);
   }

   AsmOp sized (Memory & m) { return mem (m, m.size == 1 || m.size == 2 || m.size == 4 ? m.size : 8); }

   /* registr podle velikosti operandu v pameti (mov [m], r) */
   AsmOp sized_reg (Memory & m, int r)
   {
      if (m.size == 1) return AsmReg (reg8 (r));
      if (m.size == 2) return AsmReg (reg16 (r));
      if (m.size == 4) return AsmReg (reg32 (r));
      return R (r);
   }

   void ins0 (keyword k) { AsmIns0 (&prog, k); }
   void ins1 (keyword k, AsmOp a) { AsmIns1 (&prog, k, a); }
   void ins2 (keyword k, AsmOp a, AsmOp b) { AsmIns2 (&prog, k, a, b); }
   void ins3 (keyword k, AsmOp a, AsmOp b, AsmOp c) { AsmIns3 (&prog, k, a, b, c); }

   /* data: uzly za kurzorem cur (data_cur, str_cur), potom zpet do kodu */
   AsmNode * data_begin (AsmNode * cur) { return AsmSetCursor (&prog, cur); }
   AsmNode * data_end (AsmNode * code)
   {
      AsmNode * here = AsmCursor (&prog);
      AsmSetCursor (&prog, code);
      return here;
   }

   /* bajty retezce:  db 'text', 10, 'dalsi', 0  (nejvyse 8 polozek na radek) */
   void emit_bytes (string value, bool zero)
   {
      Sequence <AsmOp> items;
      string text;
      for (size_t i = 0; i < value.length (); i++)
      {
         unsigned char c = value [i];
         if (c >= ' ' && c < 127 && c != '\'')
         {
            text += (char) c;
            if (text.length () >= 40) { items.add (AsmStr (text.c_str ())); text = ""; }
         }
         else
         {
            if (text != "") { items.add (AsmStr (text.c_str ())); text = ""; }
            items.add (AsmImm (c));
         }
      }
      if (text != "") items.add (AsmStr (text.c_str ()));
      if (zero) items.add (AsmImm (0));
      /* radek nejvyse 8 polozek a asi 100 znaku (pasm cte radky do LineLen = 160) */
      int i = 0;
      while (i < items.size ())
      {
         AsmOp buf [8];   // Sequence nemusi byt souvisle pole (g++: std::deque)
         int n = 0;
         int width = 0;
         while (i + n < items.size () && n < 8)
         {
            AsmOp op = items [i + n];
            int w = op.kind == AO_STR ? (int) string (op.str).length () + 4 : 5;
            if (n > 0 && width + w > 100) break;
            buf [n] = op;
            width += w;
            n ++;
         }
         AsmData (&prog, nullptr, iDb, n, buf);
         i += n;
      }
   }

   void data_item (keyword dir, AsmOp item)
   {
      AsmNode * code = data_begin (data_cur);
      AsmData (&prog, nullptr, dir, 1, &item);
      data_cur = data_end (code);
   }

protected:
   void a_symbol (int label, string name, bool function) override
   {
      if (! names.contains (label)) named.add (label);
      names.store (label, name);
   }

   void a_func_begin (int label, string name) override
   {
      if (cfi_open) { cfi (ASM_CFI_ENDPROC, 0, 0); cfi_open = false; }   // predchozi funkce bez ret
      AsmTextLine (&prog, "");
      defined.store (label, true);
      if (! func_local) make_public (label);   // telo ve tride, static, inline - jen v souboru
      AsmComment (AsmBind (&prog, lab (label)), name.c_str ());
      cfi (ASM_CFI_STARTPROC, 0, 0);
      cfi_open = true;
      pro = 0;
      cfi_frame = frame_size;
   }

   void a_bind (int label) override { AsmBind (&prog, lab (label)); }
   void a_jmp (int label) override { ins1 (iJmp, AsmLab (lab (label))); }
   void a_jcc (AsmCond cc, int label) override { ins1 (jcc_key (cc), AsmLab (lab (label))); }

   /* plovouci carka: double jako 64bitovy obraz v obecnem registru */
   void a_fop (AsmFOp op, int d, int s) override
   {
      ins2 (iMovq, AsmXmm (0), R (d));
      ins2 (iMovq, AsmXmm (1), R (s));
      ins2 (fop_key (op), AsmXmm (0), AsmXmm (1));
      ins2 (iMovq, R (d), AsmXmm (0));
   }
   void a_cvt_i2d (int r) override
   {
      ins2 (iCvtsi2sd, AsmXmm (0), R (r));
      ins2 (iMovq, R (r), AsmXmm (0));
   }
   void a_cvt_d2i (int r) override
   {
      ins2 (iMovq, AsmXmm (0), R (r));
      ins2 (iCvttsd2si, R (r), AsmXmm (0));
   }
   void a_round_f (int r) override
   {
      ins2 (iMovq, AsmXmm (0), R (r));
      ins2 (iCvtsd2ss, AsmXmm (0), AsmXmm (0));
      ins2 (iCvtss2sd, AsmXmm (0), AsmXmm (0));
      ins2 (iMovq, R (r), AsmXmm (0));
   }
   void a_fcmp (int x, int y) override
   {
      ins2 (iMovq, AsmXmm (0), R (x));
      ins2 (iMovq, AsmXmm (1), R (y));
      ins2 (iUcomisd, AsmXmm (0), AsmXmm (1));
   }
   void a_fcmp_zero (int x) override
   {
      ins2 (iMovq, AsmXmm (0), R (x));
      ins2 (iXorpd, AsmXmm (1), AsmXmm (1));
      ins2 (iUcomisd, AsmXmm (0), AsmXmm (1));
   }
   void a_fneg (int r) override { ins2 (iBtc, R (r), AsmImm (63)); }
   void a_movq_xr (int x, int r) override { ins2 (iMovq, AsmXmm (x), R (r)); }
   void a_movq_rx (int r, int x) override { ins2 (iMovq, R (r), AsmXmm (x)); }
   void a_cvt_x (bool to_double, int x) override
   {
      ins2 (to_double ? iCvtss2sd : iCvtsd2ss, AsmXmm (x), AsmXmm (x));
   }

   void a_mov_rr (int d, int s) override
   {
      if (d != s) ins2 (iMov, R (d), R (s));
      if (cfi_open && pro == 1 && d == rbp && s == rsp)
      {
         cfi (ASM_CFI_DEF_CFA_REGISTER, rbp, 0);   // CFA = rbp + 16
         pro = cfi_frame > 0 ? 2 : 3;
      }
   }

   void a_mov_ri (int r, long long v) override
   {
      if (v == 0) ins2 (iXor, AsmReg (reg32 (r)), AsmReg (reg32 (r)));
      else ins2 (iMov, R (r), imm (v));
   }

   void a_load (int r, Memory & m) override
   {
      if (m.size == 1) ins2 (iMovsx, R (r), sized (m));
      else if (m.size == 2) { if (m.sign) ins2 (iMovsx, R (r), sized (m)); else ins2 (iMovzx, AsmReg (reg32 (r)), sized (m)); }
      else if (m.size == 4) { if (m.sign) ins2 (iMovsxd, R (r), sized (m)); else ins2 (iMov, AsmReg (reg32 (r)), sized (m)); }
      else ins2 (iMov, R (r), sized (m));
   }

   void a_store (Memory & m, int r) override
   {
      ins2 (iMov, sized (m), sized_reg (m, r));
   }

   void a_store_imm (Memory & m, long long v) override { ins2 (iMov, sized (m), imm (v)); }
   void a_lea (int r, Memory & m) override { ins2 (iLea, R (r), mem (m, 0)); }
   void a_op_rr (AsmBinOp op, int d, int s) override { ins2 (op_key (op), R (d), R (s)); }
   void a_op_rm (AsmBinOp op, int d, Memory & m) override { ins2 (op_key (op), R (d), sized (m)); }

   void a_op_ri (AsmBinOp op, int d, long long v) override
   {
      if (v < MIN_32_INT || v > MAX_32_INT)
      {
         ins2 (iMov, AsmReg (R11), imm (v));
         ins2 (op_key (op), R (d), AsmReg (R11));
      }
      else if (op == OP_IMUL) ins3 (iImul, R (d), R (d), imm (v));
      else ins2 (op_key (op), R (d), imm (v));
      if (cfi_open && pro == 2 && d == rsp && op == OP_SUB) pro = 3;   // ramec (CFA = rbp + 16)
   }

   void a_op_mi (AsmBinOp op, Memory & m, long long v) override
   {
      if (v == 1 && op == OP_ADD) ins1 (iInc, sized (m));
      else if (v == 1 && op == OP_SUB) ins1 (iDec, sized (m));
      else ins2 (op_key (op), sized (m), imm (v));
   }

   void a_imul_rri (int d, int s, long long v) override { ins3 (iImul, R (d), R (s), imm (v)); }
   void a_neg (int r) override { ins1 (iNeg, R (r)); }
   void a_not (int r) override { ins1 (iNot, R (r)); }
   void a_test_rr (int x, int y) override { ins2 (iTest, R (x), R (y)); }

   void a_setcc (AsmCond cc, int r) override
   {
      ins1 (setcc_key (cc), AsmReg (reg8 (r)));
      ins2 (iMovzx, R (r), AsmReg (reg8 (r)));
   }

   void a_shift_ri (bool left, int r, int n) override { ins2 (left ? iSal : iSar, R (r), AsmImm (n)); }
   void a_shift_rcl (bool left, int r) override { ins2 (left ? iSal : iSar, R (r), AsmReg (CL)); }
   void a_cqo () override { ins0 (iCqo); }
   void a_idiv (int r) override { ins1 (iIdiv, R (r)); }
   void a_div (int r) override { ins1 (iDiv, R (r)); }
   void a_shr_ri (int r, int n) override { ins2 (iShr, R (r), AsmImm (n)); }
   void a_shr_rcl (int r) override { ins2 (iShr, R (r), AsmReg (CL)); }
   void a_movsx8 (int r) override { ins2 (iMovsx, R (r), AsmReg (reg8 (r))); }
   void a_push (int r) override
   {
      ins1 (iPush, R (r));
      /* prolog (func_prologue): push rbp, mov rbp, rsp, [sub rsp], push rbx, r12 .. r15 */
      if (! cfi_open) return;
      if (pro == 0 && r == rbp)
      {
         cfi (ASM_CFI_DEF_CFA_OFFSET, 0, 16);
         cfi (ASM_CFI_OFFSET, rbp, -16);
         pro = 1;
      }
      else if (pro == 3 && r == rbx) { cfi (ASM_CFI_OFFSET, rbx, - (cfi_frame + 24)); pro = 4; }
      else if (pro == 4 && r == r12) { cfi (ASM_CFI_OFFSET, r12, - (cfi_frame + 32)); pro = 5; }
      else if (pro == 5 && r == r13) { cfi (ASM_CFI_OFFSET, r13, - (cfi_frame + 40)); pro = 6; }
      else if (pro == 6 && r == r14) { cfi (ASM_CFI_OFFSET, r14, - (cfi_frame + 48)); pro = 7; }
      else if (pro == 7 && r == r15) { cfi (ASM_CFI_OFFSET, r15, - (cfi_frame + 56)); pro = 8; }
   }
   void a_pop (int r) override { ins1 (iPop, R (r)); }
   void a_leave () override
   {
      /* epilog: stav tela si unwinder zapamatuje (kod za ret patri zase telu) */
      bool rules = cfi_open && pro >= 3;
      if (rules) cfi (ASM_CFI_REMEMBER_STATE, 0, 0);
      ins0 (iLeave);
      if (rules)
      {
         cfi (ASM_CFI_DEF_CFA, rsp, 8);         // rsp = rbp, pop rbp => CFA = rsp + 8
         cfi (ASM_CFI_RESTORE, rbp, 0);
         if (pro >= 4) cfi (ASM_CFI_RESTORE, rbx, 0);
         if (pro >= 5) cfi (ASM_CFI_RESTORE, r12, 0);
         if (pro >= 6) cfi (ASM_CFI_RESTORE, r13, 0);
         if (pro >= 7) cfi (ASM_CFI_RESTORE, r14, 0);
         if (pro >= 8) cfi (ASM_CFI_RESTORE, r15, 0);
         saved_pro = pro;
         pro = 9;
      }
   }
   void a_ret () override
   {
      ins0 (iRet);
      if (cfi_open && pro == 9) { cfi (ASM_CFI_RESTORE_STATE, 0, 0); pro = saved_pro; }   // dalsi kod: telo
   }
   void a_call_label (int label) override { ins1 (iCall, AsmLab (lab (label))); }
   void a_call_extern (string name) override { ins1 (iCall, AsmLab (ext (name))); }   // PLT32
   void a_call_r (int r) override { ins1 (iCall, R (r)); }
   void a_lea_extern (int r, string name) override { ins2 (iLea, R (r), AsmMemLab (0, ext (name), 0)); }

   /* data */
   void a_data_begin (int label, bool global) override
   {
      defined.store (label, true);
      if (global) make_public (label);
      AsmNode * code = data_begin (data_cur);
      AsmDir (&prog, iAlign, nullptr, "qword");   // pasm: align qword (ne align 8)
      AsmNode * n = AsmBind (&prog, lab (label));
      if (names.contains (label)) AsmComment (n, names.get (label).c_str ());
      data_cur = data_end (code);
   }

   void a_data_q (long long v) override { data_item (iDq, imm (v)); }
   void a_data_q_label (int label) override { data_item (iDq, AsmOffset (lab (label))); }
   void a_data_q_extern (string name) override { data_item (iDq, AsmOffset (ext (name))); }
   void a_data_b (long long v) override { data_item (iDb, AsmImm (v)); }

   void a_data_string (string text) override
   {
      AsmNode * code = data_begin (data_cur);
      emit_bytes (pasm_decode (text), true);
      data_cur = data_end (code);
   }

   void a_data_zero (long n) override
   {
      // pocet opakovani v DUP je v pasm 16bitovy (OMF) - po castech
      while (n > 0)
      {
         long k = n > 30000 ? 30000 : n;
         data_item (iDb, AsmDup (k, 0));
         n -= k;
      }
   }

   void a_string_const (int label, string text) override
   {
      AsmNode * code = data_begin (str_cur);
      // vecna hlavicka retezce cminirt (magic, refs = -1) - cm_retain / cm_release ji poznaji
      string header = "CSTR";
      for (int i = 0; i < 4; i++) header += (char) 0xFF;
      emit_bytes (header, false);
      AsmBind (&prog, lab (label));
      emit_bytes (pasm_decode (text), true);
      str_cur = data_end (code);
   }
};

/* ---------------------------------------------------------------------- */

/* cmm.bin --pasm x.asm vstup.c:  x.asm, x.o, x.lst */
void pasm_compile (CmmItemSect * decl_list, string output_file_name, string system_dir)
{
   string base = output_file_name;
   if (base.length () > 4 && base.substr (base.length () - 4) == ".asm")
      base = base.substr (0, base.length () - 4);
   PasmModule inst;
   if (system_dir != "") inst.system_dirs.add (system_dir);
   inst.program (decl_list);
   inst.emit_eh_frame ();
   inst.store_text (base + ".asm");
   inst.assemble (base);
}

/* ---------------------------------------------------------------------- */

CLOSE_NAMESPACE

// kate: indent-width 1; show-tabs true; replace-tabs true; remove-trailing-spaces all
