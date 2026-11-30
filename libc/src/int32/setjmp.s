; int setjmp(jmp_buf env) for a 32-bit int (b8cc -mint32): libc/src/setjmp.s, answering its 0 in X:D
; as such an int is answered (docs/abi.md § The 32-bit int). env[0] is SP on entry, which points at
; the return address, env[1] is Y and env[2] the return address itself, as with a 16-bit int; a
; jmp_buf of three 32-bit ints has a fourth word, which longjmp uses.

        .global setjmp

setjmp: MOV  X, SP
        MOV  D, X               ; D = SP on entry
        LD   X, [SP+2]          ; X = env
        ST   [X+0], D
        ST   [X+2], Y
        LD   D, [SP+0]          ; the return address
        ST   [X+4], D
        CLR  B
        CLR  A
        LD   X, #0              ; the high word of the 0 answered
        RET
