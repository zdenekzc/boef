; glibc-rt.asm - the parts of the glibc layer of cmm for ToaruOS (glibc-shim.c) that are not C:
;   long double strtold_l (const char * s, char * * end, void * locale)   - the result in st (0)
;   void * gl_call_on_stack (void * (* fn) (void *), void * arg, void * stack_top)
;                                           - calls fn (arg) with another stack (pthread_create)
        .x64
        extrn   strtod: near
        public  f0 'strtold_l'
        public  f1 'gl_call_on_stack'

code    segment use64 para
f0:
        sub     rsp, 8
        call    strtod
        movsd   qword ptr [rsp], xmm0
        fld     qword ptr [rsp]
        add     rsp, 8
        ret

f1:
        push    rbp
        mov     rbp, rsp
        mov     rax, rdi
        mov     rdi, rsi
        mov     rsp, rdx
        and     rsp, -16
        call    rax
        mov     rsp, rbp
        pop     rbp
        ret
code    ends
        end
