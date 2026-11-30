; int setjmp(jmp_buf env): saves in env's three words what longjmp needs to return here a second
; time (C99 §7.13.1.1, docs/libc.md § Non-local jumps) and answers 0. env[0] is SP on entry, which
; points at the return address, env[1] is Y, the one register a callee preserves besides SP
; (docs/abi.md § Registers), and env[2] is the return address itself, since the caller's later calls
; may write over the stack word that holds it.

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
        RET
