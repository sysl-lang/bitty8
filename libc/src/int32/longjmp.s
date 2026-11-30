; void longjmp(jmp_buf env, int val) for a 32-bit int (b8cc -mint32): libc/src/longjmp.s with val
; four bytes, at [SP+4..7], answered in X:D, and 1 answered when all four are 0 (C99 §7.13.2.1,
; docs/libc.md § Non-local jumps). Its high word is kept in env's fourth word while X moves SP, which
; is free in a jmp_buf of three 32-bit ints and read back after.

        .global longjmp

longjmp: LD   Y, [SP+2]         ; Y = env
         LD   D, [SP+6]         ; val's high word
         ST   [Y+6], D          ; kept across the change of SP
         OR   B, A
         OR   B, [SP+4]
         OR   B, [SP+5]         ; Z when val is 0
         JNZ  .val
         LD   D, #1             ; 0 answers 1; its high word, kept, is 0
         JR   .go
.val:    LD   D, [SP+4]         ; val's low word
.go:     LD   X, [Y+0]
         MOV  SP, X             ; SP as it was on entry to setjmp
         LD   X, [Y+4]
         ST   [SP+0], X         ; setjmp's return address
         LD   X, [Y+6]          ; val's high word
         LD   Y, [Y+2]          ; Y as it was then
         RET
