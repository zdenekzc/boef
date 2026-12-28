# ToaruOS sources given to cmm

The C sources of ToaruOS 2.3.2 (https://github.com/klange/toaruos) given to cmm. Two parts:
the kernel built by cmm --pasm, which boots (2026-12-19, below), and the first experiment
of 2026-12-16 with all the sources (the second half of this file).

The aarch64 port (the kernel by `cmm --arm64`, booted in `qemu-system-aarch64`):
`/abc/compiler/toaru-compile/arm64/README.md` (not in boef).

## The kernel built by cmm + pasm

```sh
sh tests/build-toaru-cmm.sh                                       # QEMU window with the desktop
START=headless TOARU_GUI=0 sh tests/build-toaru-cmm.sh            # serial shell, no window
START=headless TOARU_GUI=0 CHECK=1 sh tests/build-toaru-cmm.sh    # boot, uname, ps and lspci in the guest, stop
sh toaru-compile/check.sh                                         # a step of the work: the tests below
```

The script (the counterpart of `tests/build-toaru-cmini.sh` of `/abc/cmini`) needs
`_import/toaruos-src` and `_import/toaruos-2.3.2.iso` downloaded from GitHub (`tests/toaru-import.sh`),
builds pasm and cmm, runs `toaru-compile/build-kernel.sh` and starts QEMU with
`_build/toaru-kernel/kernel.mb`, builds what cmm compiles of the userland (below) and starts
QEMU with the ramdisk of the release ISO where those files replace the stock ones.

| file | |
|---|---|
| `build-kernel.sh` | every kernel `.c` by `cmm.bin --lib-headers --pasm` (`_build/toaru-kernel/assignment.txt` lists the compiler of every source); `irq.S` by `gas2pasm.py` + pasm; link by GNU ld with the `link.ld` of ToaruOS. A source cmm would not compile goes to the cross TinyCC of `/abc/tiny` (`TCC=`) when there is one - none does now. `TCC_ONLY="a.c b.c"`, `CMM_ONLY=`, `TCC_ALL=1` choose the compiler of a source (to isolate an error of cmm) |
| `patch-kernel.py` | the inline assembly of the kernel sources replaced by calls of `kernel-rt.asm`, `this_core` read from the base of GS (taken from `/abc/cmini/toaru-compile`; the port functions of `ports.c` and two barriers added) |
| `kernel-rt.asm`, `bootstrap.pasm`, `ap-bootstrap.pasm` | the assembly of the kernel in the syntax of pasm: the functions for the inline assembly, the entry from the bootloader, the start of the other processors (from `/abc/cmini`) |
| `predef.h` | `-imacros` of cmm: the predefined macros of gcc for x86_64 (cmm predefines nothing), the words of C cmm does not read, `__attribute__ (x)` given to cmm as `__cm_attribute__ x` |
| `include/stdarg.h` | `va_list`, `va_arg` over the builtins of cmm |
| `build-modules.sh` | the modules of the kernel (`modules/*.c`) by `cmm --far-externs`: `_build/toaru-userland/root/mod/*.ko` |
| `build-libc.sh` | the C library by `cmm --pic`, `libc-rt.asm` and the crt files by pasm: `_build/toaru-userland/lib/{libc.a,libc.so,crt*.o}`, `root/lib/libc.so` |
| `build-libs.sh` | the libraries `lib/*.c` by `cmm --pic`, linked as the ones of the ISO: `root/lib/libtoaru_*.so` (`libs.txt`) |
| `build-apps.sh` | the applications `apps/*.c` by cmm, linked dynamically as the ones of the ISO: `root/bin/*` (`apps.txt`) |
| `build-ld.sh` | the dynamic linker `linker/linker.c` by cmm, static with `libc.a`: `root/lib/ld.so` |
| `build-kuroko.sh` | Kuroko, bim and calculator by cmm (without the threads of Kuroko): `root/lib/libkuroko.so`, `root/bin/kuroko`, `root/lib/kuroko/*.so`, `root/bin/bim`, `root/bin/calculator` (`kuroko.txt`) |
| `build-extras.sh` | mini-commander and tiny-ide by cmm: `root/bin/mc`, `root/bin/tiny-ide`, `root/extras`; `root/etc/panel.menu`: the menu Applications of the panel with Extras - Mini Commander, Tiny IDE (in a terminal), qedit, qview (`/extras/qedit/qedit.sh`, `/extras/qview/qview.sh` of `../qt4-toaru/install-qedit.sh`) |
| `curses/` | `ncurses.h`, `curses8.c` (a curses of one byte per cell over the escape sequences of the terminal), `glue.c` - from `/abc/cmini/toaruos-tools/cmini-curses` |
| `build-cmm.sh`, `cmm-toaru/` | cmm for ToaruOS: `glibc-shim.c` (what the code of the host asks from glibc: the locale "C", the tables of ctype, wide characters of one byte, threads as calls, the thread pointer for the variables of libstdc++, `_dl_find_object` for exceptions), `glibc-rt.asm`, `glibc-rename.txt` (names given to the layer), `gen-ctype.c` |
| `libc-rt.asm` | the assembly of the libc for pasm |
| `include/_cheader.h` | `__redirect` of ToaruOS for cmm |
| `repack-ramdisk.py` | the ramdisk (a tar) with the files of a directory tree replaced or added |
| `check.sh` | a step of the work: `make -C cmm quick`, the kernel built again, booted with `CHECK=1`, `check-gfx.sh` |
| `check-gfx.sh` | the kernel booted with the graphical session without a window; the screen is saved by the monitor of QEMU and its colours counted (the desktop: hundreds; a session that did not start: a few) |
| `toaru-vm.sh` | ToaruOS in QEMU controlled over the serial line (from `/abc/cmini/toaruos-tools`) |

State (2026-12-19): **all the 57 kernel sources are compiled by cmm** (and the modules, the C
library, the libraries and 142 of the 143 applications - see the userland below), no other C compiler
takes part (the assembly: pasm; the link: GNU ld). The kernel boots in QEMU with two
processors to the serial shell (`uname -a`, `ps`, `lspci`, `ls /dev`, pipes, `ping` of the
host; the modules are loaded - `CHECK=1`) and to the graphical desktop
(`start=live-session`: compositor, wallpaper, panel, the "Welcome to ToaruOS!" window at
1440x900 - `check-gfx.sh`).

## The userland compiled by cmm, step by step

`_build/toaru-userland/root` holds what cmm compiled of the userland; `repack-ramdisk.py`
puts it into a copy of the ramdisk of the ISO (`_build/toaru-userland/ramdisk.tgz`, the one
`tests/build-toaru-cmm.sh`, `check.sh` and `check-gfx.sh` boot).

| step | state |
|---|---|
| the modules of the kernel (`build-modules.sh`) | **16 of 16 by cmm** (2026-12-19): `mod/*.ko` - ata, e1000, ac97, vmware, piix4 are loaded at the start (`/proc/modules`), the network card of e1000 answers `ping`, the mouse of vmware and the sound devices are in `/dev` |
| libc (`build-libc.sh`) | **164 of 164 sources by cmm** (2026-12-19; 3 more - setjmp, memcpy, memset - are whole functions of `libc-rt.asm`): `lib/libc.a` and `lib/libc.so`. The system of the ISO runs on this `/lib/libc.so` - init, login, the shell, `ps`, `ping`, `date`, the graphical desktop (`check.sh`); a program compiled by cmm and linked statically with `libc.a` (`printf` with `%x` and `%f`, `malloc`, `fopen`) runs too |
| lib (`build-libs.sh`) | **33 of 33 by cmm** (2026-12-19): `lib/libtoaru_*.so` (yutani, graphics, text, menu, decorations, the widgets of the panel, ...), each with the symbols and the needed libraries of the one of the ISO. The programs of the ISO run on them: the desktop is complete (wallpaper, icons, panel with its widgets, the titles of the windows, buttons, the tutorial) |
| apps (`build-apps.sh`) | **142 of 143 by cmm** (2026-12-19): `bin/*` - init, login, esh, the compositor, glogin, session, panel, file-browser, terminal, the tutorial, ls, ps, ... linked dynamically as the programs of the ISO. `calculator` is made by `build-kuroko.sh` (it uses libkuroko.so). The system boots to the shell and to the complete desktop with them, the log of the kernel shows no fault of a program |
| ld.so (`build-ld.sh`) | **by cmm** (2026-12-19): `linker/linker.c` linked statically with the `libc.a` of cmm (`linker/link.ld`) - every program of the system is loaded by it, also the libraries the programs open themselves (the image decoders, the widgets of the panel). `patch-kernel.py` (2026-12-20): the definitions of the program are known before the libraries are relocated (`operator new` of a program for `libQtGui.so.4`), except the variables of copy relocations (`stdout` of the static qedit: its copy is made from the one of `libc.so`); `R_X86_64_NONE` does nothing |
| mini-commander, tiny-ide (`build-extras.sh`) | **by cmm** (2026-12-19): `/bin/mc` and `/bin/tiny-ide` - the two programs of `/abc/cmini` (sources in `mini-commander/`, `tiny-ide/`), with the small curses of `toaru-compile/curses` and the headers of ToaruOS; their sources are in `/extras` of the system |
| cmm in the system (`build-cmm.sh`) | `/extras/cmm/cmm.bin` (2026-12-19): the compiler itself as a program of ToaruOS - its sources compiled by g++ of the host (no LLVM), linked statically with `libstdc++.a` and the `libc.a` of ToaruOS, over a layer for what the code asks from glibc (`cmm-toaru/`). tiny-ide compiles with it: F5 compiles the source of C (`cmm --toaru-exe`), links it with the static linker of pasm (in cmm) and runs it |
| Qt 4.4.3 and qedit (`../qt4-toaru`, `../tests/build-toaru-qt4.sh`) | **by cmm** (2026-12-19): Qt for Embedded Linux (all the 588 sources by cmm) and the editor qedit in a window of the desktop |
| Kuroko, bim, calculator (`build-kuroko.sh`) | **48 of 48 sources by cmm** (2026-12-20): the submodules `kuroko` and `bim` of toaruos (`git -C _import/toaruos-src submodule update --init kuroko bim`; the script copies them into the sources of `build-kernel.sh`) - `/lib/libkuroko.so`, `/bin/kuroko` (the interpreter with `--export-dynamic`), the 16 modules `/lib/kuroko/*.so` (math, os, fileio, socket, `_yutani2`, ...), `/bin/bim`, `/bin/calculator`. All of them with `KRK_DISABLE_THREADS` (`krk_currentThread` of the ISO is a thread-local variable, cmm has none) and `KRK_NO_DOCUMENTATION` (the strings of `help ()` go through `_Generic` of C11); together they replace the ones of the ISO. The test suite of Kuroko (`kuroko/test/*.krk` without the 3 of the threads) passes 149 of 156 in ToaruOS - the other 7 fail with gcc and the same options too (no `__doc__`); bim loads its syntax files written in Kuroko, calculator computes `7*6` = 42 in the desktop |
| the fonts and other data, the scripts of Kuroko (`/lib/kuroko/*.krk`, `/usr/share/bim`) | from the ISO |

A module is loaded far from the kernel (0xffffffff80000000): `cmm --far-externs` takes the
address of an extern variable or function from the global offset table
(`R_X86_64_GOTPCREL`, which the loader of the patched kernel knows) instead of a relocation
relative to the instruction; `build-modules.sh` refuses a module with such a relocation
against a symbol of the kernel. The backdoor of `vmware.c` (inline assembly with six
registers) is `__arch_vmware` of `kernel-rt.asm`, `__sync_synchronize` of `e1000.c` too.
cmm: `__VA_OPT__ (,) __VA_ARGS__` (ext2), a variable named `this` in a source of C.

The C library - what it needed:

* `cmm --pic` (an object for a shared library): a global variable, also one the unit
  defines itself, is read and written through the global offset table - a program of the
  ISO has its own copy of `optind`, `environ`, `stdout` (`R_X86_64_COPY`) and the library
  has to use that one; a weak function of the unit is called by its symbol (`__get_argv` is
  defined by `ld.so` too - `patch-kernel.py` makes it weak). Checked on the host against
  `gcc -fPIC` with a program that is not PIC;
* `__redirect (symbol, truename)` of `_cheader.h` (gcc: `T symbol __asm__ ("truename")`):
  `include/_cheader.h` gives it to cmm, the function has the other name for the linker
  (`readdir` is `readdir64`, `stat` is `__statns`, `__stat_compat` is `stat`) - the symbols
  of the `libc.so` of cmm are those of the one of the ISO (compared with `nm -D`);
* `__attribute__ ((weak))` and `((constructor))` before the definition of a function
  (`dlopen` of dlfcn.c; `_libc_init` goes to `.init_array`); `.a.b = value` in an
  initializer (`sa_handler` is `_signal_handlers._handler`);
* a struct of a typedef of a header returned by value (`div_t div (int, int)`: cmm
  crashed - the class was not among the classes of the unit); a static function with a body
  in a header was coded twice (`spin_lock` of toaru/spinlock.h); a parameter with the name
  of a struct (`struct tm * tm`) before `struct tm * f ()`;
* `libc-rt.asm` (pasm): the system calls of `syscall.h` (`include/syscall.h`), the x87
  functions of `math.c` (checked against libm on the host), `setjmp` / `longjmp`, `memcpy`,
  `memset`, the thread pointer; `crt0.S`, `crti.S`, `crtn.S` by `gas2pasm.py`;
* patched sources (`patch-kernel.py`): `a ?: b` (execvp), a compound literal with a name of
  a member (abort), a cast to a type of a pointer to a function (dir), the aliases `putc`,
  `getc` (functions now) - cmm does not read these yet;
* the link: the loader of the kernel and `ld.so` map a segment from its first address in
  steps of a page, so a segment has to start at a page - `libc.so` by GNU ld with its
  script changed so (and `--hash-style=sysv`, two segments, as the library of the ISO), a
  static program with `linker/link.ld` of ToaruOS (base 0x3F000000). The tables `.eh_frame`
  are removed from the objects.

The libraries - what they needed:

* **float in the ABI**: a parameter and a result of the type float are passed in single
  precision. cmm kept a double in the register; the functions of a source of C now convert at
  their entry, at `return` and at every call (`c_float_abi`), and a call of a function of a
  library converts a float argument too (`cpp_load_args` - the texts drawn by the libraries
  were missing: `tt_set_size (font, 13)` got 0). Found by `lib/graphics.c` compiled by cmm
  and by gcc and compared on the host (now the same, as `text.c`, `menu.c`, `list.c`);
* `struct A { struct B; ... }` of the extensions of Plan 9 (`toaru/menu.h`): B is the base
  class of A - checked against `gcc -fplan9-extensions`; an enum value and a struct of the
  same name (`MenuEntry_Normal`); `enum E x;` as a member; a struct named only in a
  prototype or by a pointer in a member is declared (`struct TT_Font *`, `struct menu_bar *`);
* `& a` of an array of a variable size is the address of its elements (the macros of
  `toaru/yutani-internal.h` - the same error TinyCC had, `/abc/tiny` e7c31dd);
* a cast to the type of a pointer to a function; lists inside a compound literal; a wide
  string as the value of an array; `__builtin_alloca`; `packed` of a struct declared with
  its variable in a function; an `inline` function defined in the source is a symbol of
  the linker (`rgb` of graphics.c);
* `-D NO_SSE` (graphics, jpeg: their code without the intrinsics); the libraries name
  `libgcc_s.so` as the ones of the ISO do - a program of the ISO gets the helpers of gcc
  only through them;
* the kernel writes the address of a fault of a user process to its log (argument `debug`).

The applications - what they needed:

* `cmm --far-externs` for them too: a variable of a library (`stdout`, `optind`, `environ`)
  through the global offset table - no copy of it in the program (`R_X86_64_COPY`), which
  the linker could not size (the symbols of pasm have no size);
* `a ?: b` and `case low ... high:` of GNU, `L'x'`, a function defined in the body of a
  function when it uses nothing of that one (the comparators given to `qsort`);
  `#define WSTOPSIG WEXITSTATUS` - a name of a macro with parameters; a variable defined in
  a header with a value in braces (`yutani_options`); an array of a header named in the
  value of a global variable (nyancat); `.name = value` for a member of a union without a
  name (grep);
* the link: as `libc.so` (segments at pages, `--hash-style=sysv`), base 0x40000000,
  `/lib/ld.so` as the interpreter, the libraries of the program of the ISO;
  `--export-dynamic` where the source asks for it (the widgets opened by the panel call its
  functions);
* `apps/cmp.c`: `__builtin_mul_overflow` replaced (`patch-kernel.py`).

cmm in ToaruOS - notes:

* `cmm --toaru-exe OUT source.c` (`--toaru-lib DIR`, default `/lib`): compiles a source of C
  for ToaruOS and links it by `PasmLink` of libpasm (static, base 0x3F000000) with `crt0.o`,
  `crti.o`, `libc.a`, `crtn.o`. It works on the host too (`--toaru-lib _build/toaru-userland/lib`).
* the linker of pasm: members of an archive with long names (`/123` in the header -
  `pthread_pthread.o`) were skipped; the pieces of `.init` / `.fini` (crti.o, crtn.o of pasm,
  aligned to 16) are now put together without a gap of zeros.
* the stack of a program of ToaruOS has 512 KiB: the compiler runs on a stack of 48 MiB from
  the heap (`gl_pthread_create` of the layer, `cm_host_big_stack` of cmm).
* the constructors: the start of the libc, then of the layer, then the ones of C++
  (`.init_array.00001`, `.00002` - before the streams of libstdc++, which have a priority).
* a source that is not `.c` is C--: compiled with the headers of cmm and linked with the runtime
  `cminirt.o` compiled for ToaruOS (`/extras/cmm/toaru/cminirt.o`, `--toaru-rt FILE`). The programs
  avl, btree, dama, jezdec, veze, heapsort, quicksort of `tests/examples` are in `/extras/examples`;
  compiled in the system they print what `tests/examples/expected` has.

What cmm and pasm needed for the kernel:

* the preprocessor (`utils/envio.cc`): `#pragma once` (the kernel headers include each
  other), `#if` computed in 64 bits (`#if __LONG_MAX__ > 0x7fffffff` of `stdint.h` was
  false: no `uint64_t`), an `#elif` inside a skipped section is not evaluated;
* `__attribute__ ((packed))` and `((aligned (N)))` after `}` of a struct change its layout
  (`comp.cc` gcc_attribute, `cpp-lib.cc`, `cmm-classes.cc`; before, all attributes were left
  out and a packed struct had the padding of an ordinary one). The attributes cmm cannot keep (`naked`, `section`, ...) are errors, so such a source
  is not compiled;
* bit fields in a unit of 64 bits (`uint64_t present : 1;` of the page tables) are written
  too (`instr-asm.cc` store_bits); `__builtin_unreachable ()`;
* `__func__` is the name of the function being read; `foreach (item, list)` with one name
  is the macro of the source (`kernel/list.h`), not the `foreach` of Qt; `__DATE__`,
  `__TIME__`; `__builtin_offsetof`, `__builtin_clz[l|ll]`, `__builtin_frame_address (0)`,
  `__builtin_return_address (0)`;
* in a source of C a function has one declaration, so a call whose arguments C++ would not
  convert (a `void *` for a `uint8_t *`) is a call of it, not "No overload";
* `include/stdarg.h`: `va_list` and `va_arg` over the builtins of cmm (ToaruOS has no
  `stdarg.h`, gcc brings its own) - the `va_list` of a function of cmm is the pointer a
  function of TinyCC expects (`procfs_printf` calls `xvasprintf` of the other compiler);
* `T (* p) (A, B *) = v;` with a typedef `T` at the start of a declaration is a pointer to
  a function (`size_t (* printf_output) (size_t, uint8_t *)`), not an expression - also as
  a parameter;
  `, ## __VA_ARGS__` of a macro leaves the comma out when there are no arguments
  (`debug_print`); the address of an `extern` variable in the value of a global one
  (`(uintptr_t) & end`); `struct T data [32] = {0};` outside of a function;
* `(c ? "0123456789ABCDEF" : "0123456789abcdef") [n]` is a character: the expression had
  no type and an element of 8 bytes was read (`print_hex` printed nothing - `/proc/pci`
  was wrong, `lspci` failed and the modules were not loaded; found by compiling
  `kprintf.c` by cmm and by gcc and comparing 24 formats on the host);
* a local variable with the name of a struct of an outer scope keeps `struct name` usable
  (`packet_t * packet; ... sizeof (struct packet *)` of packetfs);
* initializers with names of C99, `{ .name = value }` and `{ [index] = value }` (`cmm.g`
  designated_initializer; the values of an array are put at their indexes by the parser, the
  ones of a struct in the order of its members by the generator - checked against gcc);
* compound literals of C99 with values that are expressions: `(uint8_t []) {a, b}`,
  `(fs_node_t * []) {p, NULL}` - an array in the frame of the function, filled where the
  value is asked (also in a condition, after `||`); `(struct P) {a, b}` - a hidden variable
  before the statement. The tokens are given to the parser as a call (`comp.cc`
  compound_literal), checked against gcc;
* a local array of a variable size (`char * args [argc + 1];`): its place is taken from the
  stack when the declaration is reached (a multiple of 16 bytes) and given back at the end
  of the function; the variable holds its address (`instr-asm-stat.cc` vla_decl);
* `__attribute__ ((aligned (N)))` up to 4096 of a global or static variable and of the
  struct of its type (the page tables of `mmu.c`, the GDT): `align N` in its data, the data
  segment aligned to a page (`instr-pasm.cc` a_data_begin); a local variable so aligned is
  an error;
* `T data [];` at the end of a struct defined in the source takes no place (it was a
  pointer of 8 bytes: `sizeof (struct packet)` of `packetfs.c` was 24 instead of 16 - the
  packets of the compositor were read wrong and the graphical session did not start; the
  serial shell worked, so `check-gfx.sh` was added);
* pasm `-c`: `use16` / `use32` segments in the ELF64 object (the startup code); `align N`
  with a number.

`kernel-rt.asm` (from `/abc/cmini`) was corrected: a `lock` alone on a line gave no prefix
(pasm reads it only before its instruction), and `__sync_or_and_fetch` /
`__sync_and_and_fetch` / `__sync_fetch_and_add` worked with 64 bits on the 32 bit
`flags` of `process_t` (the member after it was changed too) - they are 32 bit and locked now.

`ports.c` is inline assembly only (`inb`, `outb`, `rep insw`): its eight functions are in
`kernel-rt.asm`, cmm compiles the empty rest. cmm has no inline assembly.

Limits known now: a bit field of a struct defined in the compiled `.c` itself (not in a
header) is laid out as a whole member, not as gcc does; gcc gives a bit field wider than
`int` its own width in an expression (`b.f * 13` is computed in 52 bits), cmm computes in
64 bits. A source of the kernel compiled by cmm can be tried on the host: its object is an ordinary
ELF object of x86-64 (`objcopy --prefix-symbols`, a small `main` of gcc and the same source
compiled by gcc beside it) - the way the error of `kprintf.c` was found.

## The first experiment (2026-12-16): all the sources through cmm

Nothing was linked or run in this part (the userland: libc, lib, apps, modules).

| file | |
|---|---|
| `try-toaru.sh` | every `.c` of the given directories through `cmm.bin --lib-headers ... --pasm`; table of the first errors; results in `_build/toaru` |
| `include/syscall.h` | `syscall.h` of ToaruOS with the inline assembly of the system calls replaced by calls |
| `syscall.h.patch` | the same change as a patch of `base/usr/include/syscall.h` of ToaruOS 2.3.2 (`patch -p1` in the sources) |
| `toaru-rt.asm` | those system calls in the syntax of pasm (`__cm_syscall0` ... `__cm_syscall5`) |
| `gas2pasm.py` | a `.S` file of the GNU assembler (AT&T syntax) rewritten to the syntax of pasm |

The sources: `git clone --depth 1 --branch v2.3.2 https://github.com/klange/toaruos.git`
(here `/abc/tiny/_import/download/toaruos-src`, the place where `build-toaru.sh` keeps them;
`TOARU_SRC` for another one).

## C sources (`sh toaru-compile/try-toaru.sh`)

| directory | 2026-12-16 | 2026-12-19 (after the work on the kernel) |
|---|---|---|
| libc | 129 of 167 | 148 of 167 |
| lib | 6 of 35 | 18 of 35 |
| apps | 58 of 143 | 116 of 143 |
| linker | 0 of 1 | 0 of 1 |
| kernel (x86_64) | 5 of 57 | 57 of 57 with `patch-kernel.py` (above: linked, boots) |
| modules | 0 of 16 | 6 of 16 |

The numbers of 2026-12-19 are of the sources as they are (`try-toaru.sh`, no patches). The
first errors now: a member or a variable that is not found (17 + 13 sources; `toaru/menu.h`
embeds a struct without a name - `-fplan9-extensions`), `__attribute__ ((constructor))` and
`((weak))` (6), GNU `__VA_OPT__`, local functions, `a ?: b`, `case A ... B:`.

"Compiled" means only that cmm wrote an object. The objects were not linked and the code was
not run, so nothing is known about its correctness.

What stops the others (first error of a source):

* **Inline assembly of gcc** `asm volatile ("..." : outputs : inputs : clobbers)`. cmm has no
  inline assembly. The system calls (one header, 64 sources of libc) were rewritten by hand:
  the moves of the operands that gcc makes from the constraints (`"a"`, `"D"`, `"S"`, `"d"`,
  `r10`, `r8`) and the instruction `syscall` are functions of `toaru-rt.asm`. Left: `math.c`
  (x87: `frndint`, `fsqrt` - pasm has them in the 64 bit mode now, see below), `memcpy.c`,
  `memset.c` (`rep movsb`), `setjmp.c`, the thread pointer (`mov %fs:0, reg`), the kernel.
* **Functions with `...`**: cmm has no `va_arg` (`__builtin_va_list` is `void *`), so `printf`
  and the like are read but cannot work.
* **The mode**: `--lib-headers` reads the sources as C++ - `this`, `new`, `template` as names
  of parameters and variables fail; the macro `foreach` of `toaru/list.h` meets the `foreach`
  of Qt that cmm knows in this mode.
* **Preprocessor**: `#elif __STDINT_EXP(LONG_MAX) == 0x7fffffff` ("Unknown token", most of the
  kernel, through `stdint.h`).
* **C99**: initializers with names (`.field = value`), arrays whose size is not a constant,
  structures that end with an array without a size (`yutani_message`: "layout is not known"),
  `__func__`, `ULONG_MAX` / `UCHAR_MAX` (the `limits.h` found is not the one of ToaruOS).
* Calls where C converts the arguments and cmm looks for an overload (`tt_set_size`).
* One crash of cmm (segmentation fault) in libc, not examined; `mbstowcs.c`: two static
  variables of the same name in two functions get the same label.

## Assembly (`python3 toaru-compile/gas2pasm.py IN.S OUT.asm`)

pasm was extended for these sources (2026-12-16, `asm/inst.c`, checked by `sh asm/test-system.sh`:
88 instructions give the bytes of GNU as):

* `mov crN, reg` / `mov reg, crN` (and `drN`) in the 64 bit mode, with `cr4` and `cr8`; the
  prefix REX for `r8` - `r15` (REX.B) and for `cr8` (REX.R): `mov cr3, r12` = `41 0F 22 DC`;
* the coprocessor in the 64 bit mode (`.x64` selects the 80387 too; no `FWAIT` before an
  instruction from the 80287 on, only `finit`, `fclex`, `fstsw`, `fstcw`, ... keep it);
  `faddp`, `fmulp`, ... without operands;
* `wrmsr`, `rdmsr`, `rdtsc`, `rdtscp`, `cpuid`, `pause`, `ud2`, `wbinvd`, `swapgs`, `iretq`,
  `sysret`, `sysretq`, `pushfq`, `popfq`, `invlpg`, `fxsave`, `fxrstor`, `ldmxcsr`, `stmxcsr`,
  `rdfsbase`, `rdgsbase`, `wrfsbase`, `wrgsbase` (before, an unknown mnemonic alone on a line
  was taken for a label: no error, no code);
* a segment named as a section (`.init segment`) is the section of that name, `.init` and
  `.fini` are code.

| file | pasm against GNU as |
|---|---|
| `libc/arch/x86_64/crt0.S` | the same bytes (16) |
| `libc/arch/x86_64/crti.S`, `crtn.S` | the same sections `.init` / `.fini`, the same instructions (`mov rbp, rsp` is `48 8B EC` in pasm and `48 89 E5` in as - two codes of one instruction) |
| `kernel/arch/x86_64/irq.S` (322 lines, macros, local labels) | the same 288 instructions (the disassemblies are equal up to the addresses of the jumps; 881 bytes in pasm, 899 in as) |
| `kernel/arch/x86_64/bootstrap.S`, `boot/boot.S` | not rewritten: 16 and 32 bit code (`.code32`), expressions of labels (`gdt_end - gdt_base - 1`) |

Not the same code but the same meaning: pasm writes `and dword ptr [m], 0FFFFFFF7h` with a
constant of 4 bytes, as with one sign extended byte.

What the script does is in its head comment (operands in the other order, `%reg`, `$imm`,
`disp(base,index,scale)`, size letters of the mnemonics, `.macro`, local labels `1:` / `1b` /
`1f`, `.global`, `.section`, data). In pasm a name in brackets is addressed relative to
`rip`, so `name(%rip)` is `[name]`; a jump through memory and `push` / `pop` of memory get
`qword ptr`.
