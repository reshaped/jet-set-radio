/* the C runtime's nonlocal jumps */
#ifndef SETJMP_H
#define SETJMP_H

/* the context setjmp saves, one register to a word. R15, R14 and PR come
 * first, then R13 down to R0. MACH, MACL and GBR follow, then FR0 to FR15,
 * FPUL and FPSCR */
typedef int jmp_buf[38];

/* setjmp saves the context in env, and returns 0. longjmp restores every
 * register env holds but R0. setjmp then returns a second time, with val,
 * or with 1 for a val of 0.
 *
 * the function that called setjmp must not have returned when longjmp
 * runs. both calls need FPSCR's SZ bit clear, and the same FR bank in each.
 * after longjmp, a local of that function changed since setjmp is
 * indeterminate, unless it is volatile */
#ifdef NONMATCHING
int setjmp(jmp_buf env) __attribute__((returns_twice));
void longjmp(jmp_buf env, int val) __attribute__((noreturn));
#else
int setjmp(jmp_buf env);
void longjmp(jmp_buf env, int val);
#endif

#endif
