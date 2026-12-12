; __yalibc_big_half(n): n halved, the bit shifted out dropped, an inner loop of __yalibc_strtod's long division
; (docs/libc.md § strtod). n is a struct __yalibc_big (libc/src/internal/__fp.h): +0 the bytes, the least
; significant first, +2 how many; its length is left for the caller to trim. A rotate through C from the
; top byte down, Y counting the bytes (DEC Y leaves C alone). Preserves Y.

        .global __yalibc_big_half

__yalibc_big_half:
        PUSH Y
        LD   X, [SP+4]
        LD   D, [X+2]
        LD   X, [X+0]
        ADD  X, D
        MOV  Y, D
        JZ   .end
        CLC
.byte:  DEC  X
        LD   A, [X]
        ROR  A
        ST   [X], A
        DEC  Y
        JNZ  .byte
.end:   POP  Y
        RET
