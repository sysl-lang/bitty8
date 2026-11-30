/* Non-local jumps (C99 §7.13, docs/libc.md § Non-local jumps). A jmp_buf holds SP, Y and the return
   address of the setjmp call that filled it; setjmp and longjmp are assembly members of libc.b8a,
   and setjmp is a function, not a macro. */
#ifndef _SETJMP_H
#define _SETJMP_H

typedef int jmp_buf[3];

int setjmp(jmp_buf env);
void longjmp(jmp_buf env, int val);

#endif
