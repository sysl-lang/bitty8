; __divsf3: float a / b (float convention, as __addsf3). __divdf3: double a / b (64-bit convention,
; as __adddf3). Each clobbers A, B, X, F and its operands' slots, and preserves Y and SP.
;
; IEEE 754 division, rounded to nearest, ties to even: the signs XORed, the exponents subtracted, the
; significands divided by restoring division into a 64-bit quotient, a nonzero remainder jammed into
; its bit 0, then one rounding. x / 0 is an infinity, 0 / 0, inf / inf and a NaN operand the canonical
; NaN, x / inf a zero.
;
; The remainder R (Y+32..40, nine bytes: it doubles past 64 bits) starts as a's significand, doubled
; when it is smaller than b's so that the first quotient bit is 1; each of 64 steps doubles the
; quotient (in a's significand), takes b's significand from R when it fits, setting the quotient's
; low bit, and doubles R.

        .global __divsf3, __divdf3

S       .equ 0
C       .equ 1
E       .equ 2
M       .equ 4
BS      .equ 16
BC      .equ 17
BE      .equ 18
BM      .equ 20
R       .equ 32
FRAME   .equ 48
ARGS    .equ 52

__divsf3: PUSH Y
          ADD  SP, #-FRAME
          MOV  X, SP
          MOV  D, X
          MOV  Y, D
          ADD  X, #ARGS+4    ; a
          CALL __fp_unpack_s
          MOV  D, Y
          MOV  X, D
          ADD  X, #ARGS      ; b
          ADD  Y, #BS
          CALL __fp_unpack_s
          ADD  Y, #-BS
          CALL div
          CALL __fp_pack_s
          LD   D, [Y+M+0]
          LD   X, [Y+M+2]
          ADD  SP, #FRAME
          POP  Y
          RET

__divdf3: PUSH Y
          ADD  SP, #-FRAME
          MOV  X, SP
          MOV  D, X
          MOV  Y, D
          ADD  X, #ARGS+8
          CALL __fp_unpack_d
          MOV  D, Y
          MOV  X, D
          ADD  X, #ARGS
          ADD  Y, #BS
          CALL __fp_unpack_d
          ADD  Y, #-BS
          CALL div
          CALL __fp_pack_d
          LD   D, [Y+M+0]
          ST   [Y+ARGS+8], D
          LD   D, [Y+M+2]
          ST   [Y+ARGS+10], D
          LD   D, [Y+M+4]
          ST   [Y+ARGS+12], D
          LD   D, [Y+M+6]
          ST   [Y+ARGS+14], D
          ADD  SP, #FRAME
          POP  Y
          RET

; The slot at Y+0 becomes a / b, b being the slot at Y+16.
div:      LD   A, [Y+S]
          XOR  A, [Y+BS]
          ST   [Y+S], A
          LD   A, [Y+C]
          CMP  A, #3
          JZ   .nan
          LD   B, [Y+BC]
          CMP  B, #3
          JZ   .nan
          CMP  A, #2
          JNZ  .afin
          CMP  B, #2         ; inf / inf is NaN, inf / x inf
          JZ   .nan
          RET
.afin:    CMP  B, #2         ; x / inf is 0
          JNZ  .bfin
          CLR  A
          ST   [Y+C], A
          RET
.bfin:    CMP  B, #0
          JNZ  .bnz
          CMP  A, #0         ; 0 / 0 is NaN, x / 0 inf
          JZ   .nan
          LD   A, #2
          ST   [Y+C], A
          RET
.bnz:     CMP  A, #0         ; 0 / x is 0
          JNZ  .both
          RET
.nan:     LD   A, #3
          ST   [Y+C], A
          RET
.both:    LD   D, [Y+E]      ; E = Ea - Eb
          SUB  B, [Y+BE]
          SBC  A, [Y+BE+1]
          ST   [Y+E], D
          LD   D, [Y+M+0]    ; R = a's significand
          ST   [Y+R+0], D
          LD   D, [Y+M+2]
          ST   [Y+R+2], D
          LD   D, [Y+M+4]
          ST   [Y+R+4], D
          LD   D, [Y+M+6]
          ST   [Y+R+6], D
          CLR  A
          ST   [Y+R+8], A
          LD   A, [Y+M+0]    ; R < b's significand: R doubled, E one less
          CMP  A, [Y+BM+0]
          LD   A, [Y+M+1]
          SBC  A, [Y+BM+1]
          LD   A, [Y+M+2]
          SBC  A, [Y+BM+2]
          LD   A, [Y+M+3]
          SBC  A, [Y+BM+3]
          LD   A, [Y+M+4]
          SBC  A, [Y+BM+4]
          LD   A, [Y+M+5]
          SBC  A, [Y+BM+5]
          LD   A, [Y+M+6]
          SBC  A, [Y+BM+6]
          LD   A, [Y+M+7]
          SBC  A, [Y+BM+7]
          JNC  .go
          CALL dbl
          LD   D, [Y+E]
          ADD  B, #0xFF
          ADC  A, #0xFF
          ST   [Y+E], D
.go:      LD   X, #64
.step:    CALL __fp_shl1     ; the quotient doubled
          CLR  B
          LD   A, [Y+R+0]    ; R -= b's significand
          SUB  A, [Y+BM+0]
          ST   [Y+R+0], A
          LD   A, [Y+R+1]
          SBC  A, [Y+BM+1]
          ST   [Y+R+1], A
          LD   A, [Y+R+2]
          SBC  A, [Y+BM+2]
          ST   [Y+R+2], A
          LD   A, [Y+R+3]
          SBC  A, [Y+BM+3]
          ST   [Y+R+3], A
          LD   A, [Y+R+4]
          SBC  A, [Y+BM+4]
          ST   [Y+R+4], A
          LD   A, [Y+R+5]
          SBC  A, [Y+BM+5]
          ST   [Y+R+5], A
          LD   A, [Y+R+6]
          SBC  A, [Y+BM+6]
          ST   [Y+R+6], A
          LD   A, [Y+R+7]
          SBC  A, [Y+BM+7]
          ST   [Y+R+7], A
          LD   A, [Y+R+8]
          SBC  A, B
          ST   [Y+R+8], A
          JC   .back
          LD   A, [Y+M+0]    ; it fitted: a quotient bit
          OR   A, #1
          ST   [Y+M+0], A
          JMP  .next
.back:    LD   A, [Y+R+0]    ; it did not: added back
          ADD  A, [Y+BM+0]
          ST   [Y+R+0], A
          LD   A, [Y+R+1]
          ADC  A, [Y+BM+1]
          ST   [Y+R+1], A
          LD   A, [Y+R+2]
          ADC  A, [Y+BM+2]
          ST   [Y+R+2], A
          LD   A, [Y+R+3]
          ADC  A, [Y+BM+3]
          ST   [Y+R+3], A
          LD   A, [Y+R+4]
          ADC  A, [Y+BM+4]
          ST   [Y+R+4], A
          LD   A, [Y+R+5]
          ADC  A, [Y+BM+5]
          ST   [Y+R+5], A
          LD   A, [Y+R+6]
          ADC  A, [Y+BM+6]
          ST   [Y+R+6], A
          LD   A, [Y+R+7]
          ADC  A, [Y+BM+7]
          ST   [Y+R+7], A
          LD   A, [Y+R+8]
          ADC  A, B
          ST   [Y+R+8], A
.next:    CALL dbl
          DEC  X
          JNZ  .step
          LD   A, [Y+R+0]    ; a remainder left: jammed
          OR   A, [Y+R+1]
          OR   A, [Y+R+2]
          OR   A, [Y+R+3]
          OR   A, [Y+R+4]
          OR   A, [Y+R+5]
          OR   A, [Y+R+6]
          OR   A, [Y+R+7]
          OR   A, [Y+R+8]
          JZ   .exact
          LD   A, [Y+M+0]
          OR   A, #1
          ST   [Y+M+0], A
.exact:   RET

; R doubled, over its nine bytes.
dbl:      LD   A, [Y+R+0]
          SHL  A
          ST   [Y+R+0], A
          LD   A, [Y+R+1]
          ROL  A
          ST   [Y+R+1], A
          LD   A, [Y+R+2]
          ROL  A
          ST   [Y+R+2], A
          LD   A, [Y+R+3]
          ROL  A
          ST   [Y+R+3], A
          LD   A, [Y+R+4]
          ROL  A
          ST   [Y+R+4], A
          LD   A, [Y+R+5]
          ROL  A
          ST   [Y+R+5], A
          LD   A, [Y+R+6]
          ROL  A
          ST   [Y+R+6], A
          LD   A, [Y+R+7]
          ROL  A
          ST   [Y+R+7], A
          LD   A, [Y+R+8]
          ROL  A
          ST   [Y+R+8], A
          RET
