; __mica_big_mul10(n, d): n = 10·n + d, d below 10, an inner loop of __mica_strtod's big-integer arithmetic
; (docs/libc.md § strtod), in assembly so it costs the same at either width of int. n is a struct
; __mica_big (libc/src/internal/__fp.h) — +0 the bytes, the least significant first, +2 how many — and d an
; unsigned whose low byte is at [SP+4] on entry at either width. Each byte becomes 8b + 2b + the carry,
; at most 2559, whose high byte is the next carry; a carry out of the top is a new byte. Preserves Y.
;
; Frame: [SP+0..1] 2b, [SP+2] the carry, [SP+4..5] the end, [SP+6..7] Y, [SP+8..9] the return
; address, [SP+10..11] n, [SP+12] d.

        .global __mica_big_mul10

__mica_big_mul10:
        PUSH Y
        ADD  SP, #-6
        LD   A, [SP+12]
        ST   [SP+2], A
        LD   X, [SP+10]
        LD   D, [X+2]
        LD   Y, [X+0]
        LD   X, [X+0]
        ADD  X, D
        ST   [SP+4], X
.top:   MOV  D, Y
        CMP  B, [SP+4]
        SBC  A, [SP+5]
        JZ   .done
        LD   B, [Y+0]
        LD   A, #0
        SHL  B
        ROL  A
        ST   [SP+0], D
        SHL  B
        ROL  A
        SHL  B
        ROL  A
        ADD  B, [SP+0]
        ADC  A, [SP+1]
        ADD  B, [SP+2]
        ADC  A, #0
        ST   [Y+0], B
        ST   [SP+2], A
        INC  Y
        JR   .top
.done:  LD   A, [SP+2]
        JZ   .end
        ST   [Y+0], A
        LD   X, [SP+10]
        LD   D, [X+2]
        ADD  B, #1
        ADC  A, #0
        ST   [X+2], D
.end:   ADD  SP, #6
        POP  Y
        RET
