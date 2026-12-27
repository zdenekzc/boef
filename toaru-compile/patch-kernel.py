#!/usr/bin/env python3
"""patch-kernel.py - the inline assembly of the ToaruOS kernel (x86-64) replaced by calls of
the functions of toaru-compile/kernel-rt.asm, and the other words that neither tcc nor
cmini reads.  The experiment "tcc + cmini, first the kernel" (toaru-compile/README.md).

    python3 patch-kernel.py [SRC]      default: _build/toaru-kernel/src (a copy of
                                       _import/toaruos-src - the pristine clone is not touched)

Every replacement is an exact text match - the script fails loudly when the source
does not have the expected text (a newer ToaruOS would have to be re-ported).
"""
import os, sys

SRC = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else "_build/toaru-kernel/src")

if "__arch_rdmsr" in open(os.path.join(SRC, "kernel/arch/x86_64/main.c"),
                          encoding="utf-8", errors="replace").read():
    sys.exit("patch-kernel.py: %s already patched (a fresh copy of _import/toaruos-src)" % SRC)

RT = """/* toaru-compile: the inline assembly replaced by the functions of kernel-rt.asm */"""
DECL = ("extern unsigned long __arch_rdmsr (unsigned);\n"
        "extern void __arch_wrmsr (unsigned, unsigned long);\n"
        "extern unsigned long __arch_rdtsc (void);\n"
        "extern void __arch_cpuid (unsigned, unsigned *);\n"
        "extern void __arch_lidt (void *);\n"
        "extern void __arch_invlpg (void *);\n"
        "extern unsigned long __arch_read_cr0 (void);\n"
        "extern void __arch_write_cr0 (unsigned long);\n"
        "extern void __arch_write_cr3 (unsigned long);\n"
        "extern unsigned long __arch_read_cr2 (void);\n"
        "extern void __arch_fxsave (void *);\n"
        "extern void __arch_fxrstor (void *);\n"
        "extern void __arch_iret_to_user (void *, unsigned long, unsigned long, unsigned long);\n"
        "extern void __arch_sti_hlt_cli (void);\n"
        "extern void __arch_halt_forever (void);\n"
        "extern void __arch_pat_setup (void);\n"
        "extern void __arch_pause (void);\n"
        "extern void __arch_lgdt (void *);\n"
        "extern void __arch_set_gs (unsigned long);\n"
        "extern void __arch_set_fs (unsigned long);\n"
        "extern void __arch_clts (void);\n"
        "extern void __arch_swapgs (void);\n")


def patch(rel, old, new, count=1):
    p = os.path.join(SRC, rel)
    s = open(p, encoding="utf-8", errors="replace").read()
    n = s.count(old)
    if n < count:
        sys.exit("patch-kernel.py: %s: pattern not found (%d of %d):\n%s"
                 % (rel, n, count, old[:200]))
    open(p, "w").write(s.replace(old, new, count))
    print("  %-38s %d x" % (rel, count))


def add_decl(rel, decl=DECL):
    p = os.path.join(SRC, rel)
    s = open(p, encoding="utf-8", errors="replace").read()
    if decl.split("\n")[0] in s:
        return
    # after the last #include line of the file head
    lines = s.split("\n")
    last = max(i for i, l in enumerate(lines[:200]) if l.startswith("#include"))
    lines.insert(last + 1, decl.rstrip("\n"))
    open(p, "w").write("\n".join(lines))
    print("  %-38s +decl" % rel)


print("patch-kernel.py: %s" % SRC)

# ---------------------------------------------------------------- process.h: this_core
# __seg_gs (the per-CPU data through the GS base) reads neither tcc nor cmini; the base
# of GS is read by __arch_get_gs of kernel-rt.asm (rdmsr MSR_GSBASE, set by arch_set_core_base)
patch("base/usr/include/kernel/process.h", """#ifdef __x86_64__
static struct ProcessorLocal __seg_gs * const this_core = 0;
#else
register struct ProcessorLocal * this_core asm("x18");
#endif""",
"""#ifdef __x86_64__
/* toaru-compile: __seg_gs of gcc reads neither tcc nor cmini - the base of GS is
   read by the function of kernel-rt.asm (rdmsr MSR_GSBASE, set by arch_set_core_base) */
extern unsigned long __arch_get_gs (void);
#define this_core ((struct ProcessorLocal *)(uintptr_t)__arch_get_gs ())
#else
register struct ProcessorLocal * this_core asm("x18");
#endif""")

# ---------------------------------------------------------------- process.h: fp_regs alignment
# cmini ignores __attribute__((aligned(16))) in the flat headers, tcc honors it - the two
# layouts of process_t would differ (fp_regs at 0x158 vs 0x160) and cmini's
# __arch_fxsave(&proc->thread.fp_regs) would #GP on an unaligned FXSAVE area.
# Explicit padding keeps both compilers at the same offset (16 aligned from the
# page-aligned calloc of process_t).
patch("base/usr/include/kernel/process.h",
      "uint8_t fp_regs[512] __attribute__((aligned(16)));",
      "uint8_t __toaru_fp_pad[8]; /* toaru-compile: aligned(16) of fp_regs, explicit for cmini */\n\tuint8_t fp_regs[512];")

# ---------------------------------------------------------------- main.c
F = "kernel/arch/x86_64/main.c"
add_decl(F)
patch(F, """	asm volatile ("wrmsr" : : "c"(0xc0000101), "d"((uint32_t)(base >> 32)), "a"((uint32_t)(base & 0xFFFFFFFF)));
	asm volatile ("wrmsr" : : "c"(0xc0000102), "d"((uint32_t)(base >> 32)), "a"((uint32_t)(base & 0xFFFFFFFF)));
	asm volatile ("swapgs");""",
"""	__arch_set_gs(base);""")
patch(F, """	asm volatile (
		"mov $0x277, %%ecx\\n" /* IA32_MSR_PAT */
		"rdmsr\\n"
		"or $0x1000000, %%edx\\n" /* set bit 56 */
		"and $0xf9ffffff, %%edx\\n" /* unset bits 57, 58 */
		"wrmsr\\n"
		: : : "ecx", "edx", "eax"
	);""",
"""	__arch_pat_setup();""")

# ---------------------------------------------------------------- gdt.c
F = "kernel/arch/x86_64/gdt.c"
add_decl(F)
patch(F, """	asm volatile (
		"lgdt %0\\n"
		"mov $0x10, %%ax\\n"
		"mov %%ax, %%ds\\n"
		"mov %%ax, %%es\\n"
		"mov %%ax, %%ss\\n"
		"mov $0x33, %%ax\\n" /* TSS offset */
		"ltr %%ax\\n"
		: : "m"(gdt[0].pointer) : "rax", "memory"
	);""",
"""	__arch_lgdt(&gdt[0].pointer);""")
patch(F, """	asm volatile ("wrmsr" : : "c"(0xc0000100), "d"((uint32_t)(tlsbase >> 32)), "a"((uint32_t)(tlsbase & 0xFFFFFFFF)));""",
"""	__arch_set_fs(tlsbase);""")

# ---------------------------------------------------------------- idt.c
F = "kernel/arch/x86_64/idt.c"
add_decl(F)
patch(F, """	asm volatile (
		"lidt %0"
		: : "m"(idtp)
	);""",
"""	__arch_lidt(&idtp);""", 2)
patch(F, """	asm volatile ( "rdmsr" : "=a" (gs_base_low), "=d" (gs_base_high): "c" (0xc0000101) );""",
"""	gs_base_low = (uint32_t)__arch_rdmsr(0xc0000101); gs_base_high = 0;""")
patch(F, """	asm volatile ( "rdmsr" : "=a" (kgs_base_low), "=d" (kgs_base_high): "c" (0xc0000102) );""",
"""	kgs_base_low = (uint32_t)(__arch_rdmsr(0xc0000102) >> 32); kgs_base_high = 0;""")
patch(F, """	asm volatile("mov %%cr2, %0" : "=r"(faulting_address));""",
"""	faulting_address = __arch_read_cr2();""")

# ---------------------------------------------------------------- mmu.c
F = "kernel/arch/x86_64/mmu.c"
add_decl(F)
patch(F, """	asm volatile (
		"movq %0, %%cr3"
		: : "r"((uintptr_t)new_pml & PHYS_MASK));""",
"""	__arch_write_cr3((uintptr_t)new_pml & PHYS_MASK);""")
patch(F, """	asm volatile (
		"invlpg (%0)"
		: : "r"(addr));""",
"""	__arch_invlpg((void*)addr);""")
patch(F, """	asm volatile (
		"movq %%cr0, %%rax\\n"
		"orq  $0x10000, %%rax\\n"
		"movq %%rax, %%cr0\\n"
		: : : "rax");""",
"""	__arch_write_cr0(__arch_read_cr0() | 0x10000);""")
patch(F, """	asm volatile ("" : : : "memory");""",
"""	/* barrier of gcc - not needed by tcc / cmini */""", 2)

patch(F, """		asm ("" ::: "memory");""",
"""		/* barrier of gcc - not needed by tcc / cmm */""", 5)
patch(F, """	asm ("" ::: "memory");""",
"""	/* barrier of gcc - not needed by tcc / cmm */""", 2)
patch("kernel/arch/x86_64/smp.c", """	do { asm volatile ("pause" : : : "memory"); } while (lapic_read(0x300) & (1 << 12));""",
"""	do { __arch_pause(); } while (lapic_read(0x300) & (1 << 12));""")
patch("kernel/arch/x86_64/smp.c", """	asm volatile ("":::"memory");""",
"""	/* barrier of gcc - not needed by tcc / cmm */""")

# ---------------------------------------------------------------- ports.c
# the whole source is inline assembly (inb / outb / rep insw ...): its functions are in
# kernel-rt.asm, the source keeps only its head (an empty unit for the compiler)
_p = os.path.join(SRC, "kernel/arch/x86_64/ports.c")
_s = open(_p, encoding="utf-8", errors="replace").read()
_i = _s.find("unsigned short inports(")
if _i < 0 or "rep insw" not in _s:
    sys.exit("patch-kernel.py: ports.c: the port functions not found")
open(_p, "w").write(_s[:_i] + "/* toaru-compile: inports, outports, inportl, outportl, inportb, outportb, outportsm,\n"
                                "   inportsm are functions of kernel-rt.asm */\n"
                                "int __toaru_ports_in_kernel_rt = 1;\n")
print("  %-38s ports" % "kernel/arch/x86_64/ports.c")

# ---------------------------------------------------------------- pic.c
F = "kernel/arch/x86_64/pic.c"
patch(F, """		asm volatile("jmp 1f\\n\\t" \\
		             "1:\\n\\t" \\
		             "    jmp 2f\\n\\t" \\
		             "2:"); \\
	} while (0)""",
"""		/* toaru-compile: the two jumps of gcc were a small delay */ \\
	} while (0)""")

# ---------------------------------------------------------------- user.c
F = "kernel/arch/x86_64/user.c"
add_decl(F)
patch(F, """	asm volatile (
		"pushq %0\\n"
		"pushq %1\\n"
		"pushq %2\\n"
		"pushq %3\\n"
		"pushq %4\\n"
		"swapgs\\n"
		"iretq"
	: : "m"(ret.ss), "m"(ret.rsp), "m"(ret.rflags), "m"(ret.cs), "m"(ret.rip),
	    "D"(argc), "S"(argv), "d"(envp));""",
"""	__arch_iret_to_user(&ret, (uintptr_t)argc, (uintptr_t)argv, (uintptr_t)envp);""")
patch(F, """	asm volatile(
		"pushq %0\\n"
		"pushq %1\\n"
		"pushq %2\\n"
		"pushq %3\\n"
		"pushq %4\\n"
		"swapgs\\n"
		"iretq"
	: : "m"(ret.ss), "m"(ret.rsp), "m"(ret.rflags), "m"(ret.cs), "m"(ret.rip),
	    "D"(cause->si_signo),
	    "S"(sainfo_addr),
	    "d"(ucontext_addr));""",
"""	__arch_iret_to_user(&ret, (uintptr_t)cause->si_signo, (uintptr_t)sainfo_addr, (uintptr_t)ucontext_addr);""")
import re as _re
_p = os.path.join(SRC, "kernel/arch/x86_64/user.c")
_s = open(_p, encoding="utf-8", errors="replace").read()
_new = _re.sub(r"__attribute__\(\(naked\)\)\nvoid arch_resume_user\(void\) \{.*?\n\}",
              "/* toaru-compile: arch_resume_user is __arch_resume_user of kernel-rt.asm */\n"
              "extern void __arch_resume_user(void);\n"
              "#define arch_resume_user __arch_resume_user", _s, count=1, flags=_re.S)
if _new == _s:
    sys.exit("patch-kernel.py: user.c: arch_resume_user not found")
open(_p, "w").write(_new)
print("  %-38s resume_user" % "kernel/arch/x86_64/user.c")

# ---------------------------------------------------------------- user.c (the rest)
F = "kernel/arch/x86_64/user.c"
patch(F, """void arch_pause(void) {
	asm volatile (
		"sti\\n"
		"hlt\\n"
		"cli\\n"
	);
}""",
"""void arch_pause(void) {
	__arch_sti_hlt_cli();
}""")
patch(F, """	while (1) {
		asm volatile (
			"cli\\n"
			"hlt\\n"
		);
	}""",
"""	__arch_halt_forever();""")
patch(F, """	asm volatile (
		"lidt (%0)"
		: : "r"(idt)
	);""",
"""	__arch_lidt(idt);""")
patch(F, """	asm volatile ("fxrstor (%0)" :: "r"(&proc->thread.fp_regs));""",
"""	__arch_fxrstor(&proc->thread.fp_regs);""")
patch(F, """	asm volatile ("fxsave (%0)" :: "r"(&proc->thread.fp_regs));""",
"""	__arch_fxsave(&proc->thread.fp_regs);""")

# ---------------------------------------------------------------- main.c: fpu_initialize
F = "kernel/arch/x86_64/main.c"
patch(F, """	asm volatile (
		"clts\\n"
		"mov %%cr0, %%rax\\n"
		"and $0xFFFD, %%ax\\n"
		"or $0x10, %%ax\\n"
		"mov %%rax, %%cr0\\n"
		"fninit\\n"
		"mov %%cr0, %%rax\\n"
		"and $0xfffb, %%ax\\n"
		"or  $0x0002, %%ax\\n"
		"mov %%rax, %%cr0\\n"
		"mov %%cr4, %%rax\\n"
		"or $0x600, %%rax\\n"
		"mov %%rax, %%cr4\\n"
		"push $0x1F80\\n"
		"ldmxcsr (%%rsp)\\n"
		"addq $8, %%rsp\\n"
	: : : "rax");""",
"""	__arch_fpu_init();""")

# ---------------------------------------------------------------- vfs/procfs.c (PAT debug print)
F = "kernel/vfs/procfs.c"
add_decl(F)
patch(F, """	asm volatile ( "rdmsr" : "=a" (pat_value_low), "=d" (pat_value_high): "c" (0x277) );""",
"""	{ uint64_t v = __arch_rdmsr(0x277); pat_value_low = (uint32_t)v; pat_value_high = (uint32_t)(v >> 32); }""")

# ---------------------------------------------------------------- user.c: __builtin_unreachable
patch("kernel/arch/x86_64/user.c",
      "\t__arch_iret_to_user(&ret, (uintptr_t)cause->si_signo, (uintptr_t)sainfo_addr, (uintptr_t)ucontext_addr);\n"
      "\t__builtin_unreachable();",
      "\t__arch_iret_to_user(&ret, (uintptr_t)cause->si_signo, (uintptr_t)sainfo_addr, (uintptr_t)ucontext_addr);\n"
      "\tfor (;;) { } /* toaru-compile: __builtin_unreachable of tcc calls a function */")

# ---------------------------------------------------------------- cmos.c
F = "kernel/arch/x86_64/cmos.c"
add_decl(F)
patch(F, """	asm volatile ( "rdtsc" : "=a"(lo), "=d"(hi) );""",
"""	{ uint64_t t = __arch_rdtsc(); lo = (uint32_t)t; hi = (uint32_t)(t >> 32); }""")
# arch_clock_initialize: the calibration of the TSC by the one-shot of the PIT, in C
import re as _re
_p = os.path.join(SRC, "kernel/arch/x86_64/cmos.c")
_s = open(_p, encoding="utf-8", errors="replace").read()
_new = _re.sub(
    r"\tuintptr_t end_lo, end_hi;\n\tuint32_t start_lo, start_hi;\n\tasm volatile \(.*?\n\t\);",
    "\tuint64_t _start, _end;\n"
    "\t{ /* toaru-compile: the one-shot of the PIT in C (inportb/outportb), the TSC by kernel-rt.asm */\n"
    "\t\tuint8_t _v = inportb(0x61);\n"
    "\t\toutportb(0x61, (_v & 0xDD) | 0x01);      /* gate channel 2 */\n"
    "\t\toutportb(0x43, 0xB2);                   /* one-shot, low/high next */\n"
    "\t\toutportb(0x42, 0x9B);\n"
    "\t\t(void)inportb(0x60);\n"
    "\t\toutportb(0x42, 0x2E);                   /* 0x2E9B = 10 ms */\n"
    "\t\t_v = inportb(0x61);\n"
    "\t\toutportb(0x61, _v & 0xDE);              /* re-enable */\n"
    "\t\toutportb(0x61, (_v & 0xDE) | 0x01);      /* pulse high */\n"
    "\t\t_start = __arch_rdtsc();\n"
    "\t\t_v = inportb(0x61) & 0x20;\n"
    "\t\tif (_v) { while (inportb(0x61) & 0x20) ; }\n"
    "\t\telse     { while (!(inportb(0x61) & 0x20)) ; }\n"
    "\t\t_end = __arch_rdtsc();\n"
    "\t}\n"
    "\tuintptr_t end = (uintptr_t)_end, start = (uintptr_t)_start;", _s, count=1, flags=_re.S)
_new = _new.replace(
    "\n\tuintptr_t end   = ((end_hi & 0xFFFFffff)   << 32) | (end_lo & 0xFFFFffff);\n"
    "\tuintptr_t start = ((uintptr_t)(start_hi & 0xFFFFffff) << 32) | (start_lo & 0xFFFFffff);", "", 1)
if _new == _s:
    sys.exit("patch-kernel.py: cmos.c: arch_clock_initialize not found")
open(_p, "w").write(_new)
print("  %-38s clock_init" % "kernel/arch/x86_64/cmos.c")

# ---------------------------------------------------------------- string.c (rep movsb -> C)
F = "kernel/misc/string.c"
patch(F, """	asm volatile("rep movsb"
	            : : "D"(dest), "S"(src), "c"(n)
	            : "flags", "memory");""",
"""	/* toaru-compile: rep movsb - neither tcc nor cmini reads the inline assembly */
	for (size_t i = 0; i < n; i++) ((char*)dest)[i] = ((const char*)src)[i];""")

# ---------------------------------------------------------------- process.c (empty barriers)
F = "kernel/sys/process.c"
patch(F, """	asm volatile ("" ::: "memory");""",
"""	/* barrier of gcc - not needed */""", 1)

# ---------------------------------------------------------------- smp.c: the AP trampoline (externs)
patch("kernel/arch/x86_64/smp.c", """extern char _ap_bootstrap_start[];
extern char _ap_bootstrap_end[];
extern char _ap_bootstrap_gdtp[];
extern char _ap_premain[];""",
"""extern char _ap_bootstrap_start[];
extern char _ap_bootstrap_end[];
extern char _ap_bootstrap_gdtp[];
extern char _ap_premain[];
extern char _ap_pml4_imm[];  /* toaru-compile: ap-bootstrap.pasm */
extern char _ap_jmp_imm[];   /* toaru-compile: ap-bootstrap.pasm */""")

# ---------------------------------------------------------------- smp.c: the AP trampoline
# the naked functions with the .code16 asm become ap-bootstrap.pasm (pasm); the magic
# byte offsets 0xb and 0x37 of the original are the labels _ap_pml4_imm and _ap_jmp_imm
import re as _re
F = "kernel/arch/x86_64/smp.c"
_p = os.path.join(SRC, F)
_s = open(_p, encoding="utf-8", errors="replace").read()
_new = _re.sub(
    r"__attribute__\(\(used\)\)\n__attribute__\(\(naked\)\)\nstatic void __ap_bootstrap\(void\) \{.*?\n\}",
    "/* toaru-compile: the AP startup code is in ap-bootstrap.pasm (pasm) */", _s, count=1, flags=_re.S)
_new = _re.sub(
    r"__attribute__\(\(used\)\)\n__attribute__\(\(naked\)\)\nstatic void __ap_bootstrap_landing\(void\) \{.*?\n\}",
    "/* toaru-compile: _ap_premain is in ap-bootstrap.pasm (pasm) */", _new, count=1, flags=_re.S)
if _new == _s:
    sys.exit("patch-kernel.py: smp.c: the AP trampolines not found")
open(_p, "w").write(_new)
print("  %-38s ap_trampoline" % "kernel/arch/x86_64/smp.c")
patch(F, """	*(uint32_t*)(&_ap_bootstrap_start[0xb])  = (uintptr_t)&init_page_region;
	*(uint32_t*)(&_ap_bootstrap_start[0x37]) = (uintptr_t)&_ap_premain;""",
"""	*(uint32_t*)(&_ap_pml4_imm) = (uintptr_t)&init_page_region;
	*(uint32_t*)(&_ap_jmp_imm)  = (uintptr_t)&_ap_premain;""")

# ---------------------------------------------------------------- console.c: dprintf
# the timestamps of dprintf call relative_time - it divides by tsc_mhz, which is 0 before
# arch_clock_initialize; the gcc build has the same order, but gcc optimizes the division
# differently... the timestamps are off in this experiment (see README)
patch("kernel/vfs/console.c", """	if (*fmt == '\\a') {
		fmt++;
	} else {
		char timestamp[32];
		unsigned long timer_ticks, timer_subticks;
		relative_time(0,0,&timer_ticks,&timer_subticks);
		size_t ts_len = snprintf(timestamp, 31, "[%5lu.%06lu] ", timer_ticks, timer_subticks);
		_data.left_width = ts_len;
		write_console(ts_len, (uint8_t*)timestamp);
	}""",
"""	if (*fmt == '\\a') {
		fmt++;
	} else {
		/* toaru-compile: the timestamp off - relative_time divides by tsc_mhz,
		   which is calibrated only later in arch_clock_initialize */
		write_console(1, (uint8_t*)" ");
	}""")

# ---------------------------------------------------------------- smp.c (MSR, cpuid, pause, tsc)
F = "kernel/arch/x86_64/smp.c"
add_decl(F)
patch(F, """static inline uint64_t read_tsc(void) {
	uint32_t lo, hi;
	asm volatile ( "rdtsc" : "=a"(lo), "=d"(hi) );
	return ((uint64_t)hi << 32) | (uint64_t)lo;
}""",
"""static inline uint64_t read_tsc(void) {
	return __arch_rdtsc();
}""")
patch(F, """#define cpuid(in,a,b,c,d) do { asm volatile ("cpuid" : "=a"(a),"=b"(b),"=c"(c),"=d"(d) : "a"(in)); } while(0)""",
"""#define cpuid(in,a,b,c,d) do { unsigned _r[4]; __arch_cpuid((in),_r); (a)=_r[0]; (b)=_r[1]; (c)=_r[2]; (d)=_r[3]; } while(0)""")
patch(F, """		do { asm volatile ("pause" : : : "memory"); } while (!_ap_startup_flag);""",
"""		do { __arch_pause(); } while (!_ap_startup_flag);""")
patch(F, """	asm volatile ("rdmsr" : "=d"(efer_hi), "=a"(efer_lo) : "c"(0xc0000080));    /* Read current EFER */
	asm volatile ("wrmsr" : : "c"(0xc0000080), "d"(efer_hi), "a"(efer_lo | 1)); /* Enable SYSCALL/SYSRET in EFER */
	asm volatile ("wrmsr" : : "c"(0xC0000081), "d"(0x1b0008), "a"(0));          /* Set segment bases in STAR */
	asm volatile ("wrmsr" : : "c"(0xC0000082),                                  /* Set SYSCALL entry point in LSTAR */
	              "d"((uintptr_t)&syscall_entry >> 32),
	              "a"((uintptr_t)&syscall_entry & 0xFFFFffff));
	asm volatile ("wrmsr" : : "c"(0xC0000084), "d"(0), "a"(0x700));             /* SFMASK: Direction flag, interrupt flag, trap flag are all cleared */""",
"""	{ uint64_t v = __arch_rdmsr(0xc0000080); efer_lo = (uint32_t)v; efer_hi = (uint32_t)(v >> 32); }
	__arch_wrmsr(0xc0000080, ((uint64_t)efer_hi << 32) | (efer_lo | 1));        /* Enable SYSCALL/SYSRET in EFER */
	__arch_wrmsr(0xC0000081, ((uint64_t)0x1b0008 << 32));                       /* Set segment bases in STAR */
	__arch_wrmsr(0xC0000082, (uint64_t)(uintptr_t)&syscall_entry);               /* Set SYSCALL entry point in LSTAR */
	__arch_wrmsr(0xC0000084, 0x700);                                            /* SFMASK: Direction flag, interrupt flag, trap flag are all cleared */""")

# ---------------------------------------------------------------- elf64.c: TinyCC module relocations
# Modules live at 0xffffffff80000000 while this kernel is linked near 1 MiB.
# TinyCC's PLT32 calls therefore cannot simply be changed to PC32: their signed
# 32-bit displacement overflows. Give each undefined call a nearby absolute-jump
# trampoline (r11 is caller-saved, as in a regular x86-64 PLT). GOTPCREL entries
# similarly hold the full 64-bit address of external data. Both allocations are
# in the module arena and are covered by loadedData->loadedSize / unmapping.
patch("kernel/misc/elf64.c", """				case R_X86_64_PC32:
					T32 = S + A - P;
					break;""",
"""				case R_X86_64_PC32:
					T32 = S + A - P;
					break;
				case R_X86_64_PLT32:
					if (symbolTable[ELF64_R_SYM(table[rela].r_info)].st_shndx == SHN_UNDEF) {
						uint8_t * plt = mmu_map_module(13);
						plt[0] = 0x49; plt[1] = 0xbb;       /* movabs S,%r11 */
						*(uint64_t *)(plt + 2) = S;
						plt[10] = 0x41; plt[11] = 0xff; plt[12] = 0xe3; /* jmp *%r11 */
						T32 = (uintptr_t)plt + A - P;
					} else {
						T32 = S + A - P;
					}
					break;
				case R_X86_64_GOTPCREL: {
					uint64_t * got = mmu_map_module(sizeof(uint64_t));
					*got = S;
					T32 = (uintptr_t)got + A - P;
					break;
				}""")

# ---------------------------------------------------------------- version.c (the compiler name)
patch("kernel/sys/version.c", """#if (defined(__GNUC__) || defined(__GNUG__)) && !(defined(__clang__) || defined(__INTEL_COMPILER))
# define COMPILER_VERSION "gcc " __VERSION__
#elif (defined(__clang__))
# define COMPILER_VERSION "clang " __clang_version__
#else
# define COMPILER_VERSION "unknown-compiler how-did-you-do-that"
#endif""",
"""/* toaru-compile: neither tcc nor cmini has __VERSION__; COMPILER_VERSION comes from
   the build command (-D COMPILER_VERSION=...) */
#ifndef COMPILER_VERSION
# define COMPILER_VERSION "unknown-compiler how-did-you-do-that"
#endif""")

# ---------------------------------------------------------------- bootstrap.S: SSE before kmain
# TinyCC saves XMM registers in every variadic prologue (dprintf is called at the
# start of kmain). GCC used -mgeneral-regs-only and enabled SSE later; the original
# bootstrap therefore reaches dprintf with CR4.OSFXSR clear and gets #UD. The pasm
# bootstrap already has this setup; keep the GNU as bootstrap equivalent for the
# TinyCC-only build. Also clear DF before TinyCC's movsq va_list copies.
patch("kernel/arch/x86_64/bootstrap.S", """.continue:
    cli
    pop %rcx""",
""".continue:
    cli
    cld
    /* toaru-compile: TinyCC variadic functions use SSE before fpu_initialize. */
    mov %cr0, %rax
    and $0xfffd, %ax
    or $0x10, %ax
    mov %rax, %cr0
    mov %cr4, %rax
    or $0x600, %rax
    mov %rax, %cr4
    push $0x1f80
    ldmxcsr (%rsp)
    add $8, %rsp
    pop %rcx""")

# ---------------------------------------------------------------- limits.h (the dummy of ToaruOS)
# a real limits.h - gcc predefines __CHAR_BIT__ etc., tcc and cmini do not
open(os.path.join(SRC, "base/usr/include/limits.h"), "w").write("""#pragma once
/* toaru-compile: the limits.h of ToaruOS is a dummy (gcc predefines the values,
   tcc and cmini do not) - the values of Linux x86-64 */
#define CHAR_BIT 8
#define SCHAR_MIN (-128)
#define SCHAR_MAX 127
#define CHAR_MIN (-128)
#define CHAR_MAX 127
#define UCHAR_MAX 255
#define SHRT_MIN (-32768)
#define SHRT_MAX 32767
#define USHRT_MAX 65535
#define INT_MIN (-2147483647-1)
#define INT_MAX 2147483647
#define UINT_MAX 4294967295U
#define LONG_MAX 9223372036854775807L
#define LONG_MIN (-LONG_MAX-1)
#define ULONG_MAX 18446744073709551615UL
#define LLONG_MAX 9223372036854775807LL
#define LLONG_MIN (-LLONG_MAX-1)
#define ULLONG_MAX 18446744073709551615ULL
#define PATH_MAX 4096
#define NAME_MAX 255
""")
print("  %-38s written" % "base/usr/include/limits.h")

print("patch-kernel.py: done")

# ---------------------------------------------------------------- idt.c: the fault of a user process
# With the kernel argument "debug" (the log on COM1) a page fault or a protection fault of a
# user process is written there before SIGSEGV is sent: the address, rip and the name of the
# process - the only trace of a crash of a program in the graphical session.
patch("kernel/arch/x86_64/idt.c", """	send_signal(this_core->current_process->id, SIGSEGV, 1);""",
"""	dprintf("toaru-compile: SIGSEGV in %s (pid %d): rip=%#zx cr2=%#zx err=%#zx rsp=%#zx\\n", this_core->current_process->name, (int)this_core->current_process->id, (size_t)r->rip, (size_t)__arch_read_cr2(), (size_t)r->err_code, (size_t)r->rsp);
	send_signal(this_core->current_process->id, SIGSEGV, 1);""", 2)

# ================================================================ the modules (modules/*.c)
# ---------------------------------------------------------------- vbox.c
patch("modules/vbox.c", """			asm volatile ("" ::: "memory");""",
"""			/* barrier of gcc - not needed */""", 2)

# ---------------------------------------------------------------- vmware.c
# the backdoor: six registers in and out around one instruction - __arch_vmware of
# kernel-rt.asm (a symbol of the kernel, as every function a module calls)
F = "modules/vmware.c"
patch(F, """/** Low bandwidth backdoor */""",
"""extern void __arch_vmware(void * cmd, int op); /* toaru-compile: kernel-rt.asm */

/** Low bandwidth backdoor */""")
patch(F, """	asm volatile("in %%dx, %0" : "+a"(cmd->ax), "+b"(cmd->bx), "+c"(cmd->cx), "+d"(cmd->dx), "+S"(cmd->si), "+D"(cmd->di));""",
"""	__arch_vmware(cmd, 0);""")
patch(F, """	asm volatile("cld; rep; outsb" : "+a"(cmd->ax), "+b"(cmd->bx), "+c"(cmd->cx), "+d"(cmd->dx), "+S"(cmd->si), "+D"(cmd->di));""",
"""	__arch_vmware(cmd, 1);""")
patch(F, """	asm volatile("cld; rep; insb" : "+a"(cmd->ax), "+b"(cmd->bx), "+c"(cmd->cx), "+d"(cmd->dx), "+S"(cmd->si), "+D"(cmd->di));""",
"""	__arch_vmware(cmd, 2);""")

# ================================================================ the userland (libc, lib, apps)
# ---------------------------------------------------------------- libc/arch/x86_64/math.c
# the x87 instructions with the register constraints of gcc ("t", "u") are functions of
# libc-rt.asm; the wrappers keep the C of the original (floor rounds down)
open(os.path.join(SRC, "libc/arch/x86_64/math.c"), "w").write("""#include <math.h>

/* toaru-compile: the x87 instructions are in libc-rt.asm */
extern double __cm_x87_round(double);
extern double __cm_x87_pow(double, double);
extern double __cm_x87_fmod(double, double);
extern double __cm_x87_tan(double);
extern double __cm_x87_atan2(double, double);
extern double __cm_sse_sqrt(double);

double floor(double x) {
	if (x == 0.0) return x;
	double out = __cm_x87_round(x);
	if (out > x) return out - 1.0;
	return out;
}

double pow(double x, double y) { return __cm_x87_pow(x, y); }
double fmod(double x, double y) { return __cm_x87_fmod(x, y); }
double tan(double x) { return __cm_x87_tan(x); }
double atan2(double y, double x) { return __cm_x87_atan2(y, x); }
double sqrt(double x) { return __cm_sse_sqrt(x); }
""")
print("  %-38s wrappers" % "libc/arch/x86_64/math.c")

# ---------------------------------------------------------------- libc: whole functions in libc-rt.asm
# setjmp / longjmp are naked functions of assembly, memcpy and memset one rep instruction:
# the sources keep a line that build-libc.sh recognizes (not compiled, not counted for cmm)
for _rel, _what in (("libc/arch/x86_64/setjmp.c", "setjmp, longjmp"),
                    ("libc/arch/x86_64/memcpy.c", "memcpy"),
                    ("libc/arch/x86_64/memset.c", "memset")):
    open(os.path.join(SRC, _rel), "w").write("/* toaru-compile: in libc-rt.asm - %s */\n" % _what)
    print("  %-38s libc-rt.asm" % _rel)

# ---------------------------------------------------------------- libc/pthread/pthread.c
patch("libc/pthread/pthread.c", """	asm ("mov %%fs:0, %0" :"=r"(threadbase));""",
"""	extern uintptr_t __cm_thread_pointer(void); /* toaru-compile: libc-rt.asm */
	threadbase = __cm_thread_pointer();""")

# ---------------------------------------------------------------- libc/stdio/stdio.c
# putc and getc are weak aliases of fputc and fgetc - cmm has no alias: functions that call them
patch("libc/stdio/stdio.c", """int putc(int c, FILE *stream) __attribute__((weak, alias("fputc")));""",
"""int __attribute__((weak)) putc(int c, FILE *stream) { return fputc(c, stream); } /* toaru-compile: was an alias */""")
patch("libc/stdio/stdio.c", """int getc(FILE * stream) __attribute__((weak, alias("fgetc")));""",
"""int __attribute__((weak)) getc(FILE * stream) { return fgetc(stream); } /* toaru-compile: was an alias */""")

# an error of the libc: fseek empties the buffer of the stream and leaves last_read_start, the
# position of the file where the buffer was read; ftell then answers that old position and not
# the one fseek set (fseek, ftell, fgets, ftell of QFile::readLine of Qt 4.4.3: wrong lengths
# of the lines, the menu Examples of qview read tools.ini with lines joined together)
patch("libc/stdio/stdio.c", """	stream->flags = 0;

	int resp = syscall_seek(stream->fd,offset,whence);""",
"""	stream->flags = 0;
	stream->last_read_start = 0; /* toaru-compile: ftell asks the kernel */

	int resp = syscall_seek(stream->fd,offset,whence);""")

# ---------------------------------------------------------------- libc: what cmm does not read yet
# a compound literal with a name of a member
patch("libc/stdlib/abort.c", """	sigaction(SIGABRT, &(struct sigaction){.sa_handler = SIG_DFL}, NULL);""",
"""	struct sigaction _dfl = {.sa_handler = SIG_DFL}; /* toaru-compile: was a compound literal */
	sigaction(SIGABRT, &_dfl, NULL);""")


# ---------------------------------------------------------------- libc/main.c
# __get_argv is defined by the dynamic linker too (ld_builtin_exports), and that one has to
# be called in a program linked dynamically. gcc -fPIC calls every global function by its
# symbol; cmm --pic does so for a weak one.
patch("libc/main.c", """extern char ** __get_argv(void) {""",
"""char ** __attribute__((weak)) __get_argv(void) { /* toaru-compile: weak - the one of ld.so is called */""")

# ---------------------------------------------------------------- linker/linker.c
# R_X86_64_NONE (0) does nothing: GNU ld leaves such entries in .rela.dyn of a library linked
# with -Bsymbolic (the relocations it resolved inside - libQtCore.so.4, libQtGui.so.4)
patch("linker/linker.c", """				switch (type) {
#if defined(__x86_64__)
					case R_X86_64_GLOB_DAT: /* 6 */
						if (symname && hashmap_has(glob_dat, symname)) {""",
"""				switch (type) {
#if defined(__x86_64__)
					case 0: /* R_X86_64_NONE - toaru-compile: nothing */
						break;
					case R_X86_64_GLOB_DAT: /* 6 */
						if (symname && hashmap_has(glob_dat, symname)) {""")

# the symbols of the main program before the libraries are relocated: a library can need a
# function that the program defines (operator new of the libstdc++.a of qedit for libQtGui.so.4 -
# it was 0: the libraries are relocated before the program and saw only each other); not the
# variables of copy relocations (stdout, stderr, errno of the static qedit): their copy is made
# from the definition of the library (R_X86_64_COPY looked the program itself up: stdout was 0)
patch("linker/linker.c", """	object_find_copy_relocations(main_obj);

	/* Load library dependencies */""",
"""	object_find_copy_relocations(main_obj);

	/* toaru-compile: the definitions of the program first (as in ELF: they take precedence) */
	if (main_obj->dyn_symbol_table) {
		Elf64_Sym * mt = main_obj->dyn_symbol_table;
		for (size_t mi = 0; mi < main_obj->dyn_symbol_table_size; ++mi, ++mt) {
			char * mname = (char *)((uintptr_t)main_obj->dyn_string_table + mt->st_name);
			if (mt->st_shndx && (mt->st_info & 0xF) != 6 && *mname && !hashmap_has(dumb_symbol_table, mname) &&
			    !hashmap_has(glob_dat, mname)) {
				hashmap_set(dumb_symbol_table, mname, (void*)(mt->st_value + main_obj->base));
			}
		}
	}

	/* Load library dependencies */""")

# ---------------------------------------------------------------- apps/cmp.c
# __builtin_mul_overflow of gcc: for a size_t a division tells the same (as /abc/cmini)
patch("apps/cmp.c", """		if (__builtin_mul_overflow(out, amount, &out)) {
			fprintf(stderr, "%s: '%s' is too big\\n", argv[0], c);
			return 1;
		}""",
"""		if (amount && out > SIZE_MAX / amount) { /* toaru-compile: was __builtin_mul_overflow */
			fprintf(stderr, "%s: '%s' is too big\\n", argv[0], c);
			return 1;
		}
		out *= amount;""")
