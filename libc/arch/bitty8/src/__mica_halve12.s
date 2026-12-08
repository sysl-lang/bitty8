; __mica_halve12(s): the inner loop of __mica_format_float's exact decimal expansion (docs/libc.md
; § Floating conversions): s's value divided by 2^12, in place. In assembly so it costs the same at either
; width of int: s is a struct __mica_dec (libc/src/internal/__fp.h), whose fields are pointers and shorts at the same
; offsets for both:
;
;     +0 at      the decimal digits, one a byte, the most significant first
;     +2 n       how many
;     +4 point   the value is 0.at × 10^point
;
; Twelve zeros are put after the digits, so the remainder's twelve digits come out of the same loop:
; each step is t = 10·r + d, the quotient digit t >> 12 and the new remainder t & 0xFFF, which keeps t
; within 16 bits. A digit is below 4096 / 1000, so the quotient's first three digits are zeros and
; each one written lies at least three bytes behind the digit being read: the work is done in place.
; Leading zeros are dropped, moving the point down; the trailing ones are left for the caller.
; Preserves Y.
;
; Frame: [SP+0..1] 2r, [SP+2..3] r, [SP+4..5] the end of the input, [SP+6..7] the zeros dropped,
; [SP+8..9] Y, [SP+10..11] the return address, [SP+12..13] s.

        .global __mica_halve12

__mica_halve12:
        PUSH Y
        ADD  SP, #-8
        LD   X, [SP+12]
        LD   Y, [X+0]          ; Y: where the next quotient digit goes
        LD   D, [X+2]
        LD   X, [X+0]
        ADD  X, D              ; X: just past the digits
        LD   B, #12
        LD   A, #0
.pad:   ST   [X], A
        INC  X
        DEC  B
        JNZ  .pad
        ST   [SP+4], X
        LD   X, [SP+12]
        LD   X, [X+0]          ; X: the next digit to read
        LD   B, #0
        ST   [SP+2], D         ; r = 0 (A and B are both 0)
        ST   [SP+6], D         ; none dropped
.lead:  CALL .step
        JNZ  .first
        LD   D, [SP+6]
        ADD  B, #1
        ADC  A, #0
        ST   [SP+6], D
        MOV  D, X
        CMP  B, [SP+4]
        SBC  A, [SP+5]
        JNZ  .lead
        JMP  .done
.first: ST   [Y+0], A
        INC  Y
.main:  MOV  D, X
        CMP  B, [SP+4]
        SBC  A, [SP+5]
        JZ   .done
        CALL .step
        ST   [Y+0], A
        INC  Y
        JR   .main
.done:  LD   X, [SP+12]
        MOV  D, Y
        SUB  B, [X+0]
        SBC  A, [X+1]
        ST   [X+2], D          ; n = the digits written
        LD   D, [X+4]
        SUB  B, [SP+6]
        SBC  A, [SP+7]
        ST   [X+4], D          ; point -= the zeros dropped
        ADD  SP, #8
        POP  Y
        RET

; One step, the frame two bytes further up: t = 10·r + [X], X moved on, r = t & 0xFFF, and t >> 12 in
; A with Z set when it is 0.
.step:  LD   D, [SP+4]
        SHL  B
        ROL  A
        ST   [SP+2], D         ; 2r
        SHL  B
        ROL  A
        SHL  B
        ROL  A
        ADD  B, [SP+2]
        ADC  A, [SP+3]         ; 10r
        ADD  B, [X]
        ADC  A, #0             ; t
        INC  X
        ST   [SP+4], B
        LD   B, A
        AND  B, #15
        ST   [SP+5], B
        SHR  A
        SHR  A
        SHR  A
        SHR  A
        RET
