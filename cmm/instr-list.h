/* instr-list.h - spolecny vystup generatoru x86-64 (instr-asm.cc, AsmModule): seznam
   instrukci pasm (../asm/asmlist.h), sestavuje ho instr-pasm.cc (PasmModule);
   prelozi ho pasm (knihovna, .eh_frame z uzlu AN_CFI).
   Puvodne ze seznamu tiskly text i instr-as.cc (GNU as) a instr-nasm.cc (NASM)
   a prekladal instr-asmjit.cc (asmjit); tyto soubory v repozitari nejsou
   (docs/backend-pipeline.md §2). */

#ifndef INSTR_LIST_H
#define INSTR_LIST_H

#include "instr-asm.h"

/* asmlist.h je hlavicka C (typedef struct, extern "C") */
#include "../asm/asmlist.h"

OPEN_NAMESPACE

/* jmena navesti seznamu (klic: jmeno navesti v seznamu - pasm: L5, N3_main, X1_printf) */
class AsmListNames
{
public:
   Dictionary <string, string> real;      // jmeno ve zdroji / pro linker (main, printf); anonymni chybi
   Dictionary <string, bool> ext_func;    // funkce z knihovny (call @PLT, adresa pres GOT)
   Dictionary <string, bool> undefined;   // pojmenovana navesti bez definice (jiny soubor)
   Dictionary <string, bool> data;        // navesti v datech
   string main;                           // navesti funkce main ("" = neni)

   bool named (AsmLabel * l) { return real.contains (string (l->name)); }
   string name (AsmLabel * l) { return real.get (string (l->name)); }
   bool is_ext (AsmLabel * l) { return ext_func.contains (string (l->name)); }
};

/* vystup ze seznamu (text, asmjit) */
class AsmListPrinter
{
public:
   virtual void print (AsmProgram * prog, AsmListNames * names) = 0;
   virtual ~AsmListPrinter () { }
};

/* "text" with the escape sequences of C => bytes, without the final zero (instr-pasm.cc) */
string pasm_decode (string text);

/* preklad do seznamu a predani printeru (instr-pasm.cc) */
void list_compile (CmmItemSect * decl_list, string system_dir, AsmListPrinter * printer);

/* text ze seznamu (instr-as.cc): nasm = false - GNU as (Intel syntaxe, .cfi), true - NASM */
void list_text (AsmProgram * prog, AsmListNames * names, bool nasm, string output_file_name);

CLOSE_NAMESPACE

#endif
