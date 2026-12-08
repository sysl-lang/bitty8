; __mica_big_sub(a, b): a = a - b, a being at least b, an inner loop of __mica_strtod's long division
; (docs/libc.md § strtod). a and b are struct __mica_big (libc/src/internal/__fp.h): +0 the bytes, the least
; significant first, +2 how many; a's length is left for the caller to trim. The borrow is kept in a
; byte across each step's end test, then carried into a's higher bytes. Preserves Y.
;
; Frame: [SP+0] the borrow, [SP+2..3] b's end, [SP+4..5] Y, [SP+6..7] the return address,
; [SP+8..9] a, [SP+10..11] b.

        .global __mica_big_sub

__mica_big_sub:
        PUSH Y
        ADD  SP, #-4
        LD   A, #0
        ST   [SP+0], A
        LD   X, [SP+10]
        LD   D, [X+2]
        LD   Y, [X+0]
        LD   X, [X+0]
        ADD  X, D
        ST   [SP+2], X
        LD   X, [SP+8]
        LD   X, [X+0]
.top:   MOV  D, Y
        CMP  B, [SP+2]
        SBC  A, [SP+3]
        JZ   .carry
        LD   A, [SP+0]
        SHR  A                 ; C = the borrow
        LD   A, [X]
        SBC  A, [Y+0]
        ST   [X], A
        LD   A, #0
        ROL  A
        ST   [SP+0], A
        INC  X
        INC  Y
        JR   .top
.carry: LD   A, [SP+0]
        JZ   .end
.more:  LD   A, [X]
        DEC  A
        ST   [X], A
        INC  X
        CMP  A, #0xFF
        JZ   .more
.end:   ADD  SP, #4
        POP  Y
        RET
