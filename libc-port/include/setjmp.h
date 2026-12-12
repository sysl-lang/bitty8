/* Non-local jumps (C99 §7.13, docs/libc.md § Non-local jumps). A jmp_buf holds SP, Y and the return
   address of the setjmp call that filled it; setjmp and longjmp are assembly members of libc.b8a,
   and setjmp is a function, not a macro. With a 32-bit int (-mint32) a jmp_buf is twelve bytes, and
   longjmp keeps val's high word in its fourth word. */
#ifndef _SETJMP_H
#define _SETJMP_H

typedef int jmp_buf[3];

int setjmp(jmp_buf env);
/* longjmp does not return (C11 §7.13.2.1), so a program read as C11 or later is told so. */
#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
_Noreturn
#endif
void longjmp(jmp_buf env, int val);

#endif
