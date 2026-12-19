; libc-rt.asm - the assembly of the C library of ToaruOS, for pasm (build-libc.sh):
;   the inline assembly of syscall.h (toaru-compile/include/syscall.h): the number of the call
;      in rax, the parameters in rdi, rsi, rdx, r10, r8, the instruction syscall;
;   libc/arch/x86_64/math.c: the x87 instructions (the wrappers of patch-kernel.py call them;
;      a double comes and goes in xmm0 / xmm1 and passes through the stack);
;   libc/arch/x86_64/setjmp.c, memcpy.c, memset.c: whole functions (naked, rep movsb);
;   the thread pointer of pthread.c (mov rax, fs:[0]); __sync_lock_test_and_set / release;
;   __builtin_fabs (math functions of libc call it as a function).
;   pasm -c libc-rt.asm

        .x64

        public  s0 '__cm_syscall0'
        public  s1 '__cm_syscall1'
        public  s2 '__cm_syscall2'
        public  s3 '__cm_syscall3'
        public  s4 '__cm_syscall4'
        public  s5 '__cm_syscall5'
        public  m0 '__cm_x87_round'
        public  m1 '__cm_x87_pow'
        public  m2 '__cm_x87_fmod'
        public  m3 '__cm_x87_tan'
        public  m4 '__cm_x87_atan2'
        public  m5 '__cm_sse_sqrt'
        public  m6 '__builtin_fabs'
        public  j0 'setjmp'
        public  j1 'longjmp'
        public  c0 'memcpy'
        public  c1 'memset'
        public  t0 '__cm_thread_pointer'
        public  a0 '__sync_lock_test_and_set'
        public  a1 '__sync_lock_release'

code    segment use64 para
s0:
        mov     rax, rdi
        syscall
        ret
s1:
        mov     rax, rdi
        mov     rdi, rsi
        syscall
        ret
s2:
        mov     rax, rdi
        mov     rdi, rsi
        mov     rsi, rdx
        syscall
        ret
s3:
        mov     rax, rdi
        mov     rdi, rsi
        mov     rsi, rdx
        mov     rdx, rcx
        syscall
        ret
s4:
        mov     rax, rdi
        mov     rdi, rsi
        mov     rsi, rdx
        mov     rdx, rcx
        mov     r10, r8
        syscall
        ret
s5:
        mov     rax, rdi
        mov     rdi, rsi
        mov     rsi, rdx
        mov     rdx, rcx
        mov     r10, r8
        mov     r8, r9
        syscall
        ret

; ---- math.c ----
m0:                                     ; double __cm_x87_round (double x) - frndint
        sub     rsp, 24
        movsd   qword ptr [rsp], xmm0
        fld     qword ptr [rsp]
        frndint
        fstp    qword ptr [rsp]
        movsd   xmm0, qword ptr [rsp]
        add     rsp, 24
        ret
m1:                                     ; double __cm_x87_pow (double x, double y)
        sub     rsp, 40
        movsd   qword ptr [rsp], xmm0
        movsd   qword ptr [rsp+8], xmm1
        fld     qword ptr [rsp+8]       ; st1 = y
        fld     qword ptr [rsp]         ; st0 = x
        fyl2x
        fld     st(0)
        frndint
        fsubr   st(1), st(0)            ; (the bytes DC E1 that GNU as makes of "fsub %st,%st(1)" of math.c: st1 = st0 - st1)
        fxch    st(1)
        fchs
        f2xm1
        fld1
        faddp   st(1), st(0)
        fxch    st(1)
        fld1
        fscale
        fstp    st(1)
        fmulp   st(1), st(0)
        fstp    qword ptr [rsp+16]
        movsd   xmm0, qword ptr [rsp+16]
        add     rsp, 40
        ret
m2:                                     ; double __cm_x87_fmod (double x, double y)
        sub     rsp, 24
        movsd   qword ptr [rsp], xmm0
        movsd   qword ptr [rsp+8], xmm1
        fld     qword ptr [rsp+8]
        fld     qword ptr [rsp]         ; st0 = x, st1 = y
m2_rem:
        fprem
        fnstsw  ax
        sahf
        jp      m2_rem
        fstp    qword ptr [rsp+16]
        fstp    st(0)                   ; y
        movsd   xmm0, qword ptr [rsp+16]
        add     rsp, 24
        ret
m3:                                     ; double __cm_x87_tan (double x)
        sub     rsp, 40
        movsd   qword ptr [rsp], xmm0
        fld     qword ptr [rsp]
        fptan
        fstp    qword ptr [rsp+8]       ; the 1.0 of fptan
        fstp    qword ptr [rsp+16]
        movsd   xmm0, qword ptr [rsp+16]
        add     rsp, 40
        ret
m4:                                     ; double __cm_x87_atan2 (double y, double x)
        sub     rsp, 24
        movsd   qword ptr [rsp], xmm0
        movsd   qword ptr [rsp+8], xmm1
        fld     qword ptr [rsp]         ; y
        fld     qword ptr [rsp+8]       ; st0 = x, st1 = y
        fpatan
        fstp    qword ptr [rsp+16]
        movsd   xmm0, qword ptr [rsp+16]
        add     rsp, 24
        ret
m5:                                     ; double __cm_sse_sqrt (double x)
        sqrtsd  xmm0, xmm0
        ret

m6:                                     ; double __builtin_fabs (double x) - the sign bit cleared
        movsd   qword ptr [rsp-8], xmm0
        mov     rax, [rsp-8]
        shl     rax, 1
        shr     rax, 1
        mov     [rsp-8], rax
        movsd   xmm0, qword ptr [rsp-8]
        ret

; ---- setjmp.c: jmp_buf = rsp, rbp, return address, rbx, r12, r13, r14, r15 ----
j0:                                     ; int setjmp (jmp_buf env)
        lea     rax, [rsp+8]
        mov     [rdi], rax
        mov     [rdi+8], rbp
        mov     rax, [rsp]
        mov     [rdi+16], rax
        mov     [rdi+24], rbx
        mov     [rdi+32], r12
        mov     [rdi+40], r13
        mov     [rdi+48], r14
        mov     [rdi+56], r15
        xor     eax, eax
        ret
j1:                                     ; void longjmp (jmp_buf env, int val)
        mov     rsp, [rdi]
        mov     rbp, [rdi+8]
        mov     rbx, [rdi+24]
        mov     r12, [rdi+32]
        mov     r13, [rdi+40]
        mov     r14, [rdi+48]
        mov     r15, [rdi+56]
        mov     rax, rsi
        jmp     qword ptr [rdi+16]

; ---- memcpy.c, memset.c ----
c0:                                     ; void * memcpy (void * dest, const void * src, size_t n)
        mov     rax, rdi
        mov     rcx, rdx
        cld
        db      0F3h, 0A4h              ; rep movsb
        ret
c1:                                     ; void * memset (void * dest, int c, size_t n)
        mov     r8, rdi
        mov     eax, esi
        mov     rcx, rdx
        cld
        db      0F3h, 0AAh              ; rep stosb
        mov     rax, r8
        ret

; ---- pthread.c: __tls_get_addr reads the thread pointer ----
t0:                                     ; uintptr_t __cm_thread_pointer (void) - mov rax, fs:[0]
        db      64h, 48h, 8Bh, 04h, 25h, 0, 0, 0, 0
        ret

; ---- the spin locks (builtins of gcc) ----
a0:                                     ; int __sync_lock_test_and_set (int * p, int v)
        mov     eax, esi
        xchg    [rdi], eax
        ret
a1:                                     ; void __sync_lock_release (int * p)
        mov     dword ptr [rdi], 0
        ret
code    ends
        end
