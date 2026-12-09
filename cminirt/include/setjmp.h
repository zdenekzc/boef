/* setjmp.h - C-- (v C <setjmp.h>, setjmp je makro) */
#ifndef CMM_SETJMP_H
#define CMM_SETJMP_H
typedef long jmp_buf [25];
int setjmp (jmp_buf env);
void longjmp (jmp_buf env, int value);
#endif
