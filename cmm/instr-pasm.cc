/* instr-pasm.cc - vystup generatoru (instr-asm.cc, AsmModule) jako program
   pro assembler pasm v podobe spojoveho seznamu instrukci (../asm/asmlist.h)

   cmm.bin --pasm x.asm vstup.c   =>  x.asm (text, AsmPrint), x.o (objekt ELF64),
                                       x.lst (vypis se strojovym kodem)
   gcc -no-pie x.o ../cminirt/cminirt.c -lm -o x

   - instrukce = konstanty keyword z ../asm/key.h (iMov, iAdd, ...), registry =
     vycet Register z ../asm/reg.h (RAX, R8B, ...), operandy AsmOp (AsmReg,
     AsmImm, AsmMem, AsmMemLab, AsmLab, AsmOffset, ...),
   - jeden AsmProgram, kurzory (jako sekce v asmjit): extrn / public (doplni
     se na konci), retezcove konstanty, data (datovy segment) a kod (kodovy
     segment); data se vkladaji pres AsmSetCursor a kurzor se vrati na konec kodu,
   - jmena pro pasm: navesti L<n>, funkce a promenne N<n>_jmeno (pasm nerozlisuje
     velka a mala pismena, klicova slova jako add nebo loop, nejvyse 31 znaku),
     externi funkce X<n>_jmeno;  jmeno pro linker:  public N3_main 'main',
     extrn X1_printf: near 'printf',
   - preklad knihovnou pasm (../asm/pasmlib.h, libpasm.a): AsmAssemble - pasm
     cte instrukce a navesti primo z uzlu (faze 2); --pasm-text =>
     AsmAssembleText (tisk na text po radcich, faze 1 - stejny vystup),
   - volani libc: call X (R_X86_64_PLT32), adresa funkce lea r, [X] (PC32),
     dq offset X (R_X86_64_64) - proto gcc -no-pie,
   - seznam je spolecny vystup generatoru x86-64 (instr-list.h, list_compile pro dalsi
     vystupy; drivejsi instr-as.cc, instr-nasm.cc a instr-asmjit.cc v repozitari nejsou);
     prolog a epilog vkladaji uzly AN_CFI (.cfi_... GNU as), pasm z nich sestavi .eh_frame. */

#include "instr-list.h"

#include "conv.h"
#include "inf.h" // error

#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cctype>   // isxdigit
#include <cstring>

/* pasmlib.h je hlavicka C (cmm ji cte take - typedef struct, extern "C"); asmlist.h v instr-list.h */
#include "../asm/pasmlib.h"

OPEN_NAMESPACE

/* ---------------------------------------------------------------------- */

/* "text" s C escape sekvencemi => bajty (bez koncove nuly) */
string pasm_decode (string text)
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
   [first, first + count) (mimo tridu - prekladac c2c nezna struktury v tride) */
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

#include "pasm-module.h"   // class PasmModule

/* ---- methods of PasmModule ---- */

/* poradi inicializaci odpovida deklaracim (clenska pole jsou nyni prvni) */
PasmModule::PasmModule ()
: sym_count (0), pro (0), cfi_frame (0), cfi_open (false),
                ext_cur (nullptr), str_cur (nullptr), data_cur (nullptr)
{
   AsmInit (&prog);
}

PasmModule::~PasmModule ()
{ AsmFree (&prog); }

/* kostra programu, preklad, extrn a public na zacatek */
void PasmModule::program (CmmItemSect * decl_list)
{
   
   AsmTextLine (&prog, "; pasm x86-64 - prelozeno z C-- (cmm.bin --pasm, instr-asm.cc + instr-pasm.cc)");
   AsmTextLine (&prog, "; pasm -c -l x.asm && gcc -no-pie x.o cminirt.c -lm");
   AsmTextLine (&prog, "");
   AsmDir (&prog, ipX64, nullptr, nullptr);
   ext_cur = AsmTextLine (&prog, "");
   AsmTextLine (&prog, "");
   data_seg = AsmDir (&prog, iSegment, label_named ("data"), "use64 para");
   str_cur = AsmTextLine (&prog, "; retezcove konstanty");
   data_cur = AsmTextLine (&prog, "; promenne");
   AsmDir (&prog, iEnds, label_named ("data"), nullptr);
   init_cur = AsmTextLine (&prog, "");
   AsmDir (&prog, iSegment, label_named ("code"), "use64 para");
   AsmNode * code_end = AsmDir (&prog, iEnds, label_named ("code"), nullptr);
   AsmDir (&prog, iEnd, nullptr, nullptr);
   AsmSetCursor (&prog, code_end->prev);

   code_program (decl_list);
   if (cfi_open) { cfi (ASM_CFI_ENDPROC, 0, 0); cfi_open = false; }   // funkce bez ret
   this->code_end = code_end;

   AsmNode * save = AsmSetCursor (&prog, ext_cur);
   for (size_t i = 0; i < extern_order.size (); i++)
   {
      string en = extern_order [i];
      bool got = en.length () > 9 && en.substr (en.length () - 9) == "@GOTPCREL";   // a_got_extern
      AsmDir (&prog, iExtrn, externs.get (en), ((got ? "qword '" : "near '") + en + "'").c_str ());
   }
   // oddeleny preklad: pojmenovana navesti bez definice v souboru (T::f, extern int x)
   for (int i = 0; i < named.size (); i++)
   {
      int n = named.get (i);
      if ((! defined.contains (n) || rolled_back.contains (n)) && labels.contains (n))
      {
         AsmDir (&prog, iExtrn, lab (n), ("near '" + names.get (n) + "'").c_str ());
         list_names.undefined.store (string (lab (n)->name), true);
      }
   }
   for (size_t i = 0; i < public_order.size (); i++)
   {
      int n = public_order [i];
      if (rolled_back.contains (n)) continue;
      AsmDir (&prog, iPublic, lab (n), ("'" + cmm_linker_name (names.get (n)) + "'" + (weak.contains (n) ? string (" 'weak'") : string (""))).c_str ());
   }
   AsmSetCursor (&prog, save);
}

/* text programu (stejny tvar cte pasm ve fazi 1) */
void PasmModule::store_text (string file_name)
{
   FILE * f = fopen (file_name.c_str (), "w");
   if (f == nullptr) fail ("Cannot write " + file_name);
   AsmPrint (&prog, f);
   fclose (f);
}

/* --lib-uses FILE: what the unit needs from the compiler of the library (g++), for the file
   of support code made by lib-support.py (one for the whole program):
      I path      header included by the main file of the unit
      C class X   class (struct X) defined in the main file itself - not in a header
      S symbol    function of C++ the unit calls and does not define */
void PasmModule::lib_uses_write (string file_name)
{
   FILE * f = fopen (file_name.c_str (), "w");
   if (f == nullptr) fail ("Cannot write " + file_name);
   // the headers included by the main file itself (they include the others)
   for (int i = 0; i < incl_from_files.size (); i++)
      if (incl_from_files.get (i) == cmm_lib_main)
         fprintf (f, "I %s\n", incl_to_files.get (i).c_str ());
   for (int i = 0; i < lib_main_classes.size (); i++)
      fprintf (f, "C %s\n", lib_main_classes.get (i).c_str ());
   for (int i = 0; i < extern_order.size (); i++)
   {
      string en = extern_order.get (i);
      if (en.length () > 9 && en.substr (en.length () - 9) == "@GOTPCREL") en = en.substr (0, en.length () - 9);
      fprintf (f, "S %s\n", en.c_str ());
   }
   // (functions of headers that could be compiled here and were not: labels without a definition)
   for (int i = 0; i < named.size (); i++)
   {
      int n = named.get (i);
      if ((! defined.contains (n) || rolled_back.contains (n)) && labels.contains (n) && ! externs.contains (names.get (n)))
         fprintf (f, "S %s\n", names.get (n).c_str ());
   }
   fclose (f);
}

/* pasm -c -l:  base.o, base.lst (listing: also the listing) */
void PasmModule::assemble (string base, bool listing)
{
   char msg [512];
   int flags = listing ? PASM_ELFOBJ | PASM_LST : PASM_ELFOBJ;
   bool text = cmm_sw.pasm_text;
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

/* pravidlo CFI za posledni instrukci (GNU as .cfi_..., pasm .eh_frame) */
void PasmModule::cfi (int kind, int reg, long long value)
{
   AsmCfi (&prog, kind, reg64 (reg), value);
}

void PasmModule::eh_dd (long long v)
{
   AsmOp op = AsmImm (v);
   AsmData (&prog, nullptr, iDd, 1, &op);
}

void PasmModule::eh_dq_offset (int label)
{
   AsmOp op = AsmOffset (lab (label));
   AsmData (&prog, nullptr, iDq, 1, &op);
}

void PasmModule::eh_bytes (Sequence <int> & bytes)
{
   for (int i = 0; i < bytes.size (); i += 8)
   {
      int n = bytes.size () - i < 8 ? bytes.size () - i : 8;
      AsmOp op [8];
      for (int k = 0; k < n; k++) op [k] = AsmImm (bytes [i + k]);
      AsmData (&prog, nullptr, iDb, n, op);
   }
}

void PasmModule::eh_line (string line)
{ AsmTextLine (&prog, line.c_str ()); }

/* .eh_frame pro pasm z uzlu AN_CFI (GNU as je cte jako .cfi_...): CIE (CFA = rsp + 8,
   navratova adresa na CFA - 8) a FDE pro kazdou funkci (.cfi_startproc .. endproc);
   pravidla plati PO instrukci pred uzlem - navesti na miste uzlu a
   DW_CFA_advance_loc4 o rozdil navesti (spocita pasm).  Presne i pro asynchronni
   rozvijeni (gdb, perf, signaly), ne jen v mistech volani (vyjimky). */
void PasmModule::emit_eh_frame ()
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

AsmLabel * PasmModule::label_named (string name)
{ return AsmNamedLabel (&prog, name.c_str ()); }

AsmLabel * PasmModule::lab (int n)
{
   if (labels.contains (n)) return labels.get (n);
   AsmLabel * l = names.contains (n) ? label_named (pasm_name ("N", n, names.get (n)))
                                     : label_named ("L" + IntToStr (n));
   labels.store (n, l);
   if (names.contains (n))
   {
      list_names.real.store (string (l->name), names.get (n));
      if (names.get (n) == "main") list_names.main = string (l->name);
   }
   return l;
}

AsmLabel * PasmModule::ext (string name)
{
   name = cmm_linker_name (name);   // __redirect (readdir, readdir64) of a header of ToaruOS
   if (externs.contains (name)) return externs.get (name);
   AsmLabel * l = label_named (pasm_name ("X", ++ sym_count, name));
   externs.store (name, l);
   list_names.real.store (string (l->name), name);
   list_names.ext_func.store (string (l->name), true);
   extern_order.add (name);
   return l;
}

void PasmModule::make_public (int n)
{
   if (is_public.contains (n)) return;
   is_public.store (n, true);
   public_order.add (n);
}

AsmOp PasmModule::R (int r)
{ return AsmReg (reg64 (r)); }

/* adresa:  size 1 byte ptr, 8 qword ptr, 0 bez PTR (lea) */
AsmOp PasmModule::mem (Memory & m, int size)
{
   if (m.base == NO_REG && m.label != 0) return AsmMemLab (size, lab (m.label), m.offset);
   if (m.scale != 0) return AsmMemIdx (size, reg64 (m.base), reg64 (m.index), m.scale, m.offset);
   return AsmMem (size, reg64 (m.base), m.offset);
}

AsmOp PasmModule::sized (Memory & m)
{ return mem (m, m.size == 1 || m.size == 2 || m.size == 4 ? m.size : 8); }

/* registr podle velikosti operandu v pameti (mov [m], r) */
AsmOp PasmModule::sized_reg (Memory & m, int r)
{
   if (m.size == 1) return AsmReg (reg8 (r));
   if (m.size == 2) return AsmReg (reg16 (r));
   if (m.size == 4) return AsmReg (reg32 (r));
   return R (r);
}

void PasmModule::ins0 (keyword k)
{ AsmIns0 (&prog, k); }

void PasmModule::ins1 (keyword k, AsmOp a)
{ AsmIns1 (&prog, k, a); }

void PasmModule::ins2 (keyword k, AsmOp a, AsmOp b)
{ AsmIns2 (&prog, k, a, b); }

void PasmModule::ins3 (keyword k, AsmOp a, AsmOp b, AsmOp c)
{ AsmIns3 (&prog, k, a, b, c); }

/* data: uzly za kurzorem cur (data_cur, str_cur), potom zpet do kodu */
AsmNode * PasmModule::data_begin (AsmNode * cur)
{ return AsmSetCursor (&prog, cur); }

AsmNode * PasmModule::data_end (AsmNode * code)
{
   AsmNode * here = AsmCursor (&prog);
   AsmSetCursor (&prog, code);
   return here;
}

/* bajty retezce:  db 'text', 10, 'dalsi', 0  (nejvyse 8 polozek na radek) */
void PasmModule::emit_bytes (string value, bool zero)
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

void PasmModule::data_item (keyword dir, AsmOp item)
{
   AsmNode * code = data_begin (data_cur);
   AsmData (&prog, nullptr, dir, 1, &item);
   data_cur = data_end (code);
}

void PasmModule::a_symbol (int label, string name, bool function)
{
   if (! names.contains (label)) named.add (label);
   names.store (label, name);
   if (labels.contains (label))   // navesti vznikl drive (dopredny odkaz)
   {
      list_names.real.store (string (labels.get (label)->name), name);
      if (name == "main") list_names.main = string (labels.get (label)->name);
   }
}

void PasmModule::a_func_begin (int label, string name)
{
   if (cfi_open) { cfi (ASM_CFI_ENDPROC, 0, 0); cfi_open = false; }   // predchozi funkce bez ret
   AsmTextLine (&prog, "");
   defined.store (label, true);
   if (! func_local || func_weak) make_public (label);   // telo ve tride, static, inline - jen v souboru
   if (func_weak) weak.store (label, true);   // public N 'jmeno' 'weak' (STB_WEAK)
   AsmComment (AsmBind (&prog, lab (label)), name.c_str ());
   cfi (ASM_CFI_STARTPROC, 0, 0);
   cfi_open = true;
   pro = 0;
   cfi_frame = frame_size;
}

void PasmModule::a_bind (int label)
{ AsmBind (&prog, lab (label)); }

void PasmModule::a_jmp (int label)
{ ins1 (iJmp, AsmLab (lab (label))); }

void PasmModule::a_jcc (AsmCond cc, int label)
{ ins1 (jcc_key (cc), AsmLab (lab (label))); }

/* plovouci carka: double jako 64bitovy obraz v obecnem registru */
void PasmModule::a_fop (AsmFOp op, int d, int s)
{
   ins2 (iMovq, AsmXmm (0), R (d));
   ins2 (iMovq, AsmXmm (1), R (s));
   ins2 (fop_key (op), AsmXmm (0), AsmXmm (1));
   ins2 (iMovq, R (d), AsmXmm (0));
}

void PasmModule::a_cvt_i2d (int r)
{
   ins2 (iCvtsi2sd, AsmXmm (0), R (r));
   ins2 (iMovq, R (r), AsmXmm (0));
}

void PasmModule::a_cvt_d2i (int r)
{
   ins2 (iMovq, AsmXmm (0), R (r));
   ins2 (iCvttsd2si, R (r), AsmXmm (0));
}

void PasmModule::a_round_f (int r)
{
   ins2 (iMovq, AsmXmm (0), R (r));
   ins2 (iCvtsd2ss, AsmXmm (0), AsmXmm (0));
   ins2 (iCvtss2sd, AsmXmm (0), AsmXmm (0));
   ins2 (iMovq, R (r), AsmXmm (0));
}

void PasmModule::a_fcmp (int x, int y)
{
   ins2 (iMovq, AsmXmm (0), R (x));
   ins2 (iMovq, AsmXmm (1), R (y));
   ins2 (iUcomisd, AsmXmm (0), AsmXmm (1));
}

void PasmModule::a_fcmp_zero (int x)
{
   ins2 (iMovq, AsmXmm (0), R (x));
   ins2 (iXorpd, AsmXmm (1), AsmXmm (1));
   ins2 (iUcomisd, AsmXmm (0), AsmXmm (1));
}

void PasmModule::a_fneg (int r)
{ ins2 (iBtc, R (r), AsmImm (63)); }

void PasmModule::a_movq_xr (int x, int r)
{ ins2 (iMovq, AsmXmm (x), R (r)); }

void PasmModule::a_movq_rx (int r, int x)
{ ins2 (iMovq, R (r), AsmXmm (x)); }

void PasmModule::a_cvt_x (bool to_double, int x)
{
   ins2 (to_double ? iCvtss2sd : iCvtsd2ss, AsmXmm (x), AsmXmm (x));
}

void PasmModule::a_mov_rr (int d, int s)
{
   if (d != s) ins2 (iMov, R (d), R (s));
   if (cfi_open && pro == 1 && d == rbp && s == rsp)
   {
      cfi (ASM_CFI_DEF_CFA_REGISTER, rbp, 0);   // CFA = rbp + 16
      pro = cfi_frame > 0 ? 2 : 3;
   }
}

void PasmModule::a_mov_ri (int r, long long v)
{
   if (v == 0) ins2 (iXor, AsmReg (reg32 (r)), AsmReg (reg32 (r)));
   else ins2 (iMov, R (r), imm (v));
}

void PasmModule::a_load (int r, Memory & m)
{
   if (m.size == 1) ins2 (iMovsx, R (r), sized (m));
   else if (m.size == 2) { if (m.sign) ins2 (iMovsx, R (r), sized (m)); else ins2 (iMovzx, AsmReg (reg32 (r)), sized (m)); }
   else if (m.size == 4) { if (m.sign) ins2 (iMovsxd, R (r), sized (m)); else ins2 (iMov, AsmReg (reg32 (r)), sized (m)); }
   else ins2 (iMov, R (r), sized (m));
}

void PasmModule::a_store (Memory & m, int r)
{
   ins2 (iMov, sized (m), sized_reg (m, r));
}

void PasmModule::a_store_imm (Memory & m, long long v)
{ ins2 (iMov, sized (m), imm (v)); }

void PasmModule::a_lea (int r, Memory & m)
{ ins2 (iLea, R (r), mem (m, 0)); }

void PasmModule::a_op_rr (AsmBinOp op, int d, int s)
{ ins2 (op_key (op), R (d), R (s)); }

void PasmModule::a_op_rm (AsmBinOp op, int d, Memory & m)
{ ins2 (op_key (op), R (d), sized (m)); }

void PasmModule::a_op_ri (AsmBinOp op, int d, long long v)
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

void PasmModule::a_op_mi (AsmBinOp op, Memory & m, long long v)
{
   if (v == 1 && op == OP_ADD) ins1 (iInc, sized (m));
   else if (v == 1 && op == OP_SUB) ins1 (iDec, sized (m));
   else ins2 (op_key (op), sized (m), imm (v));
}

void PasmModule::a_imul_rri (int d, int s, long long v)
{ ins3 (iImul, R (d), R (s), imm (v)); }

void PasmModule::a_neg (int r)
{ ins1 (iNeg, R (r)); }

void PasmModule::a_not (int r)
{ ins1 (iNot, R (r)); }

void PasmModule::a_test_rr (int x, int y)
{ ins2 (iTest, R (x), R (y)); }

void PasmModule::a_setcc (AsmCond cc, int r)
{
   ins1 (setcc_key (cc), AsmReg (reg8 (r)));
   ins2 (iMovzx, R (r), AsmReg (reg8 (r)));
}

void PasmModule::a_shift_ri (bool left, int r, int n)
{ ins2 (left ? iSal : iSar, R (r), AsmImm (n)); }

void PasmModule::a_shift_rcl (bool left, int r)
{ ins2 (left ? iSal : iSar, R (r), AsmReg (CL)); }

void PasmModule::a_cqo ()
{ ins0 (iCqo); }

void PasmModule::a_idiv (int r)
{ ins1 (iIdiv, R (r)); }

void PasmModule::a_div (int r)
{ ins1 (iDiv, R (r)); }

void PasmModule::a_shr_ri (int r, int n)
{ ins2 (iShr, R (r), AsmImm (n)); }

void PasmModule::a_shr_rcl (int r)
{ ins2 (iShr, R (r), AsmReg (CL)); }

void PasmModule::a_movsx8 (int r)
{ ins2 (iMovsx, R (r), AsmReg (reg8 (r))); }

void PasmModule::a_push (int r)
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

void PasmModule::a_pop (int r)
{ ins1 (iPop, R (r)); }

void PasmModule::a_leave ()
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

void PasmModule::a_ret ()
{
   ins0 (iRet);
   if (cfi_open && pro == 9) { cfi (ASM_CFI_RESTORE_STATE, 0, 0); pro = saved_pro; }   // dalsi kod: telo
}

void PasmModule::a_call_label (int label)
{
   // --pic: a weak function of this unit (__get_argv of the libc of ToaruOS, which its dynamic
   // linker defines too) is called by its symbol - the one the linker chooses
   if (cmm_pic && names.contains (label) && cmm_weak_names.contains (names.get (label))) { a_call_extern (names.get (label)); return; }
   ins1 (iCall, AsmLab (lab (label)));
}

void PasmModule::a_call_extern (string name)
{ ins1 (iCall, AsmLab (ext (name))); }

// PLT32
void PasmModule::a_call_r (int r)
{ ins1 (iCall, R (r)); }

void PasmModule::a_lea_extern (int r, string name)
{
   // --far-externs: the symbol can be farther than 2 GB (a module of a kernel) - its address
   // from the global offset table
   if (cmm_far_externs || cmm_pic) { a_got_extern (r, name); return; }
   ins2 (iLea, R (r), AsmMemLab (0, ext (name), 0));
}

void PasmModule::a_lea_static (int r, int label)
{
   // (--pic: a static member defined in another library - QString::shared_null of libQtCore.so for
   //  libQtGui.so; the libraries are linked with -Bsymbolic, the own ones are bound in them)
   if ((cmm_far_externs || cmm_pic) && names.contains (label)) { a_got_extern (r, names.get (label)); return; }
   Memory m; m.base = NO_REG; m.label = label;
   a_lea (r, m);
}

/* mov r, qword ptr [X]  with  extrn X: qword 'name@GOTPCREL'  (asm/code.c ElfGotName) */
void PasmModule::a_got_extern (int r, string name)
{
   AsmLabel * l = ext (name + "@GOTPCREL");
   ins2 (iMov, R (r), AsmMemLab (8, l, 0));
}

/* data */
void PasmModule::a_data_begin (int label, bool global)
{
   defined.store (label, true);
   if (global) make_public (label);
   AsmNode * code = data_begin (data_cur);
   if (data_align > 8)
   {
      // __attribute__ ((aligned (N))): align N, the segment aligned to a page when 16 bytes
      // (para) are not enough
      AsmDir (&prog, iAlign, nullptr, IntToStr ((int) data_align).c_str ());
      if (data_align > 16 && data_seg != nullptr && ! data_seg_page)
      {
         data_seg->text = strdup ("use64 page");
         data_seg_page = true;
      }
   }
   else
      AsmDir (&prog, iAlign, nullptr, "qword");   // pasm: align qword (ne align 8)
   AsmNode * n = AsmBind (&prog, lab (label));
   list_names.data.store (string (lab (label)->name), true);
   if (names.contains (label)) AsmComment (n, names.get (label).c_str ());
   data_cur = data_end (code);
}

void PasmModule::a_data_q (long long v)
{ data_item (iDq, imm (v)); }

void PasmModule::a_data_q_label (int label)
{ data_item (iDq, AsmOffset (lab (label))); }

void PasmModule::a_data_q_label_off (int label, long offset)
{
   AsmOp o = AsmOffset (lab (label));
   o.val = offset;
   data_item (iDq, o);
}

void PasmModule::a_data_q_extern (string name)
{ data_item (iDq, AsmOffset (ext (name))); }

void PasmModule::a_data_q_extern_off (string name, long offset)
{
   AsmOp o = AsmOffset (ext (name));
   o.val = offset;
   data_item (iDq, o);
}

void PasmModule::a_data_weak (int label)
{ weak.store (label, true); }

void PasmModule::a_jmp_extern (string name)
{ ins1 (iJmp, AsmLab (ext (name))); }

bool PasmModule::a_atomic (int op, int bytes)
{
   if (bytes != 4 && bytes != 8) return false;
   AsmOp m = AsmMem (bytes, RDI, 0);
   if (op == 0 || op == 1)
   {
      AsmNode * n = AsmIns1 (&prog, op == 0 ? iInc : iDec, m);   // lock inc dword ptr [rdi]
      n->prefix = iLock;
      ins1 (iSetne, AsmReg (AL));
      ins2 (iMovzx, AsmReg (EAX), AsmReg (AL));
   }
   else if (op == 2) ins2 (iMov, AsmReg (bytes == 4 ? EAX : RAX), m);
   else if (op == 3) ins2 (iMov, m, AsmReg (bytes == 4 ? ESI : RSI));
   else if (op == 5)
   {
      // testAndSetOrdered (expected, value) of Qt 4: lock cmpxchg [rdi], rdx (edx) with the
      // expected value in rax; the result is the flag Z. (The instruction as bytes: F0 [48] 0F B1 17.)
      ins2 (iMov, AsmReg (bytes == 4 ? EAX : RAX), AsmReg (bytes == 4 ? ESI : RSI));
      AsmOp b [5];
      int n = 0;
      b [n ++] = AsmImm (0xF0);
      if (bytes == 8) b [n ++] = AsmImm (0x48);
      b [n ++] = AsmImm (0x0F); b [n ++] = AsmImm (0xB1); b [n ++] = AsmImm (0x17);
      AsmData (&prog, nullptr, iDb, n, b);
      ins1 (iSete, AsmReg (AL));
      ins2 (iMovzx, AsmReg (EAX), AsmReg (AL));
   }
   else if (op == 6)
   {
      // fetchAndAddOrdered (value) of Qt 4: lock xadd [rdi], rsi (esi); the result is the old
      // value. (F0 [48] 0F C1 37.)
      AsmOp b [5];
      int n = 0;
      b [n ++] = AsmImm (0xF0);
      if (bytes == 8) b [n ++] = AsmImm (0x48);
      b [n ++] = AsmImm (0x0F); b [n ++] = AsmImm (0xC1); b [n ++] = AsmImm (0x37);
      AsmData (&prog, nullptr, iDb, n, b);
      ins2 (iMov, AsmReg (bytes == 4 ? EAX : RAX), AsmReg (bytes == 4 ? ESI : RSI));
   }
   else if (op == 7)
   {
      // fetchAndStoreOrdered (value) of Qt 4: xchg [rdi], rsi (the lock is implied)
      ins2 (iXchg, m, AsmReg (bytes == 4 ? ESI : RSI));
      ins2 (iMov, AsmReg (bytes == 4 ? EAX : RAX), AsmReg (bytes == 4 ? ESI : RSI));
   }
   else return false;
   return true;
}

void * PasmModule::a_code_mark ()
{
   if (cfi_open) { cfi (ASM_CFI_ENDPROC, 0, 0); cfi_open = false; }   // (the previous function ends before the mark)
   return AsmCursor (&prog);
}

bool PasmModule::a_code_rollback (void * mark, Sequence <int> & labels)
{
   AsmNode * stop = (AsmNode *) mark;
   AsmNode * cur = AsmCursor (&prog);
   while (cur != nullptr && cur != stop)
   {
      AsmNode * prev = cur->prev;
      AsmRemove (&prog, cur);
      cur = prev;
   }
   AsmSetCursor (&prog, stop);
   cfi_open = false;
   for (int i = 0; i < labels.size (); i ++) rolled_back.store (labels.get (i), true);
   return true;
}

void PasmModule::a_data_b (long long v)
{ data_item (iDb, AsmImm (v)); }

void PasmModule::a_data_string (string text)
{
   AsmNode * code = data_begin (data_cur);
   emit_bytes (pasm_decode (text), true);
   data_cur = data_end (code);
}

/* INIT_ARRAY segment (pasm: section .init_array, SHT_INIT_ARRAY): the address of a function
   that the startup code of the program calls before main */
void PasmModule::a_init_array (int label)
{
   AsmNode * code = data_begin (init_cur);
   AsmDir (&prog, iSegment, label_named ("INIT_ARRAY"), "use64 para");
   AsmOp item = AsmOffset (lab (label));
   AsmData (&prog, nullptr, iDq, 1, &item);
   AsmDir (&prog, iEnds, label_named ("INIT_ARRAY"), nullptr);
   init_cur = data_end (code);
}

void PasmModule::a_data_zero (long n)
{
   // pocet opakovani v DUP je v pasm 16bitovy (OMF) - po castech
   while (n > 0)
   {
      long k = n > 30000 ? 30000 : n;
      data_item (iDb, AsmDup (k, 0));
      n -= k;
   }
}

void PasmModule::a_string_const (int label, string text)
{
   AsmNode * code = data_begin (str_cur);
   AsmBind (&prog, lab (label));
   list_names.data.store (string (lab (label)->name), true);
   emit_bytes (pasm_decode (text), true);
   str_cur = data_end (code);
}


/* ---------------------------------------------------------------------- */

/* cmm.bin --pasm x.asm vstup.c:  x.asm, x.o, x.lst */
void pasm_compile (CmmItemSect * decl_list, string output_file_name, string system_dir)
{
   string base = output_file_name;
   if (base.length () > 4 && base.substr (base.length () - 4) == ".asm")
      base = base.substr (0, base.length () - 4);
   pasm_compile_files (decl_list, system_dir, base + ".asm", base + ".o", base + ".lst");
}

/* the outputs by their names, "" - not written (cmm.bin -c, -S, -o, --listing): the text of the
   assembler, the object, the listing (only with the object). pasm writes BASE.o and
   BASE.lst: an object of another name is written beside it and renamed */
void pasm_compile_files (CmmItemSect * decl_list, string system_dir, string asm_name, string obj_name, string lst_name)
{
   PasmModule inst;
   if (system_dir != "") inst.system_dirs.add (system_dir);
   // (before the program: the generator takes declarations out of the list)
   if (cmm_lib_uses != "")
      for (CmmItem * item = decl_list != nullptr ? decl_list->first : nullptr; item != nullptr; item = item->next)
         if (CmmClass * cls = item->toClass ())
            if (cls->item_name != "" && cls->template_decl == nullptr && cls->members != nullptr && ! cmm_lib_file (cls->src_file))
               inst.lib_main_classes.add (string (cls->style == structStyle ? "struct " : "class ") + cls->item_name);
   inst.program (decl_list);
   if (cmm_lib_uses != "") inst.lib_uses_write (cmm_lib_uses);
   cmm_time ("g-program");
   inst.emit_eh_frame ();
   cmm_time ("g-eh-frame");
   if (asm_name != "")
   {
      inst.store_text (asm_name);
      cmm_time ("g-asm-text");
   }
   if (obj_name != "")
   {
      bool plain = obj_name.length () > 2 && obj_name.substr (obj_name.length () - 2) == ".o";
      string base = plain ? obj_name.substr (0, obj_name.length () - 2) : obj_name + ".cmm-tmp";
      inst.assemble (base, lst_name != "");
      if (! plain && rename ((base + ".o").c_str (), obj_name.c_str ()) != 0) error ("Cannot write " + obj_name);
      if (lst_name != "" && lst_name != base + ".lst" && rename ((base + ".lst").c_str (), lst_name.c_str ()) != 0)
         error ("Cannot write " + lst_name);
      cmm_time ("g-assemble");
   }
}

/* seznam instrukci pro dalsi vystupy (AsmListPrinter, instr-list.h) */
void list_compile (CmmItemSect * decl_list, string system_dir, AsmListPrinter * printer)
{
   PasmModule inst;
   if (system_dir != "") inst.system_dirs.add (system_dir);
   inst.program (decl_list);
   printer->print (&inst.prog, &inst.list_names);
}

/* ---------------------------------------------------------------------- */

CLOSE_NAMESPACE

// kate: indent-width 1; show-tabs true; replace-tabs true; remove-trailing-spaces all
