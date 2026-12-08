; __mica_big_mul125(n): n = 125·n, an inner loop of __mica_strtod's big-integer arithmetic (docs/libc.md
; § strtod). n is a struct __mica_big (libc/src/internal/__fp.h): +0 the bytes, the least significant first, +2 how
; many. Each byte becomes 128b - 4b + b + the carry, at most 32 000, whose high byte is the next carry
; (128b is b's halves swapped about, so no long shift is needed). Preserves Y.
;
; Frame: [SP+0] b, [SP+2..3] 4b, [SP+4] the carry, [SP+6..7] the end, [SP+8..9] Y, [SP+10..11] the
; return address, [SP+12..13] n.

        .global __mica_big_mul125

__mica_big_mul125:
        PUSH Y
        ADD  SP, #-8
        LD   A, #0
        ST   [SP+4], A
        LD   X, [SP+12]
        LD   D, [X+2]
        LD   Y, [X+0]
        LD   X, [X+0]
        ADD  X, D
        ST   [SP+6], X
.top:   MOV  D, Y
        CMP  B, [SP+6]
        SBC  A, [SP+7]
        JZ   .done
        LD   B, [Y+0]
        ST   [SP+0], B
        LD   A, #0
        SHL  B
        ROL  A
        SHL  B
        ROL  A
        ST   [SP+2], D         ; 4b
        LD   A, [SP+0]
        LD   B, #0
        SHR  A
        ROR  B                 ; D = 128b
        SUB  B, [SP+2]
        SBC  A, [SP+3]
        ADD  B, [SP+0]
        ADC  A, #0
        ADD  B, [SP+4]
        ADC  A, #0
        ST   [Y+0], B
        ST   [SP+4], A
        INC  Y
        JR   .top
.done:  LD   A, [SP+4]
        JZ   .end
        ST   [Y+0], A
        LD   X, [SP+12]
        LD   D, [X+2]
        ADD  B, #1
        ADC  A, #0
        ST   [X+2], D
.end:   ADD  SP, #8
        POP  Y
        RET
