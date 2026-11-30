; void longjmp(jmp_buf env, int val): returns from the setjmp call that filled env a second time,
; answering val, or 1 when val is 0 (C99 §7.13.2.1, docs/libc.md § Non-local jumps). SP goes back to
; env[0], the stack word it points at is given back the return address from env[2], and Y is
; env[1], so the frame setjmp's caller sees is the one it called from, with Y as it was then.

        .global longjmp

longjmp: LD   D, [SP+4]         ; val; Z when it is 0
         JNZ  .val
         INC  B                 ; 0 answers 1
.val:    LD   Y, [SP+2]         ; Y = env
         LD   X, [Y+0]
         MOV  SP, X             ; SP as it was on entry to setjmp
         LD   X, [Y+4]
         ST   [SP+0], X         ; setjmp's return address
         LD   Y, [Y+2]          ; Y as it was then
         RET
