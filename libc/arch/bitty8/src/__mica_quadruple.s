; __mica_quadruple(s): the other inner loop of __mica_format_float's exact decimal expansion (docs/libc.md
; § Floating conversions): s's integer in limbs times 4. s is a struct __mica_dec (libc/src/internal/__fp.h):
;
;     +6 limb    an integer in base-10000 limbs, the lowest first
;     +8 limbs   how many, at least one and at most 255
;
; Each limb becomes 4·limb + c, c the carry from the one below, at most 3; the new carry is how many
; times 10000 can be taken away, which keeps every value within 16 bits. A carry out of the top limb is
; a new limb. Preserves Y.
;
; Frame: [SP+0] the limbs left, [SP+1] the carry, [SP+2..3] Y, [SP+4..5] the return address,
; [SP+6..7] s.

        .global __mica_quadruple

__mica_quadruple:
        PUSH Y
        LD   X, [SP+4]
        LD   Y, [X+6]
        LD   D, [X+8]
        ADD  SP, #-2
        ST   [SP+0], B
        LD   A, #0
        ST   [SP+1], A
.limb:  LD   D, [Y+0]
        SHL  B
        ROL  A
        SHL  B
        ROL  A
        ADD  B, [SP+1]
        ADC  A, #0
        LD   X, #0
.take:  ADD  B, #lo(-10000)
        ADC  A, #hi(-10000)
        JNC  .back
        INC  X
        JR   .take
.back:  ADD  B, #lo(10000)
        ADC  A, #hi(10000)
        ST   [Y+0], D
        INC  Y
        INC  Y
        MOV  D, X
        ST   [SP+1], B
        LD   A, [SP+0]
        DEC  A
        ST   [SP+0], A
        JNZ  .limb
        LD   B, [SP+1]
        JZ   .end
        LD   A, #0
        ST   [Y+0], D
        LD   X, [SP+6]
        LD   D, [X+8]
        ADD  B, #1
        ADC  A, #0
        ST   [X+8], D
.end:   ADD  SP, #2
        POP  Y
        RET
