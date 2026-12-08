; __divsf3: float a / b (float convention, as __addsf3). Clobbers A, B, X, F and its operands' slots,
; and preserves Y and SP.
;
; IEEE 754 division, rounded to nearest, ties to even, over the narrow core (sfcore.s): the signs
; XORed, the exponents subtracted, the 24-bit significands divided by restoring division into a
; 25-bit quotient — the 24 bits a float keeps and the round bit — a nonzero remainder jammed under
; it, then one rounding. x / 0 is an infinity, 0 / 0, inf / inf and a NaN operand the canonical NaN,
; x / inf a zero.
;
; When a's significand is under b's it is doubled and E made one less, so the quotient is in [1, 2)
; and its first bit is 1: the remainder R (Y+24..26, three bytes) starts as a's significand less b's.
; Each of 24 steps doubles R — a bit carried out of it means it is past b's significand — takes b's
; significand from R when it fits, and records the quotient bit, inverted, in QB, a byte whose
; starting 1 marks when eight bits have been shifted in.

        .global __divsf3

S       .equ 0
C       .equ 1
E       .equ 2
M       .equ 4
BS      .equ 12
BC      .equ 13
BE      .equ 14
BM      .equ 16
R       .equ 24
QB      .equ 27
FRAME   .equ 28
ARGS    .equ 32

__divsf3: PUSH Y
          ADD  SP, #-FRAME
          MOV  X, SP
          MOV  D, X
          MOV  Y, D
          ADD  X, #ARGS+4    ; a
          CALL __sf_unpack
          MOV  D, Y
          MOV  X, D
          ADD  X, #ARGS      ; b
          ADD  Y, #BS
          CALL __sf_unpack
          ADD  Y, #-BS
          CALL div
          CALL __sf_pack
          LD   D, [Y+M+0]
          LD   X, [Y+M+2]
          ADD  SP, #FRAME
          POP  Y
          RET

; The slot at Y+0 becomes a / b, b being the slot at Y+BS.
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
          LD   A, #0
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
          LD   D, [Y+M+1]    ; R = a's significand - b's
          SUB  B, [Y+BM+1]
          SBC  A, [Y+BM+2]
          ST   [Y+R+0], D
          LD   A, [Y+M+3]
          SBC  A, [Y+BM+3]
          ST   [Y+R+2], A
          JNC  .go
          LD   D, [Y+R+0]    ; a's under b's: R = 2a - b, the same modulo 2^24, and E one less
          ADD  B, [Y+M+1]
          ADC  A, [Y+M+2]
          ST   [Y+R+0], D
          LD   A, [Y+R+2]
          ADC  A, [Y+M+3]
          ST   [Y+R+2], A
          LD   D, [Y+E]
          ADD  B, #0xFF
          ADC  A, #0xFF
          ST   [Y+E], D
.go:      CALL .byte         ; the quotient's 24 bits after its leading 1, high byte first
          ST   [Y+M+3], A
          CALL .byte
          ST   [Y+M+2], A
          CALL .byte
          ST   [Y+M+1], A
          LD   A, #0
          ST   [Y+M+0], A
          SEC                ; M = (1, the 24 bits) << 7: the round bit is the last quotient bit
          LD   D, [Y+M+2]
          ROR  A
          ROR  B
          ST   [Y+M+2], D
          LD   D, [Y+M+0]
          ROR  A
          ROR  B
          ST   [Y+M+0], D
          LD   A, [Y+R+0]    ; a remainder left: jammed
          OR   A, [Y+R+1]
          OR   A, [Y+R+2]
          JZ   .exact
          LD   A, [Y+M+0]
          OR   A, #1
          ST   [Y+M+0], A
.exact:   RET

; Eight quotient bits, answered in A.
.byte:    LD   A, #1
          ST   [Y+QB], A
.step:    LD   D, [Y+R+0]    ; R doubled, the bit out of its top in C
          SHL  B
          ROL  A
          ST   [Y+R+0], D
          LD   A, [Y+R+2]
          ROL  A
          ST   [Y+R+2], A
          JC   .force
          LD   D, [Y+R+0]    ; R - b's significand
          SUB  B, [Y+BM+1]
          SBC  A, [Y+BM+2]
          MOV  X, D
          LD   A, [Y+R+2]
          SBC  A, [Y+BM+3]
          JC   .bit          ; it did not fit: C = 1, an inverted 0
.take:    ST   [Y+R+2], A
          MOV  D, X
          ST   [Y+R+0], D
          CLC                ; an inverted 1
.bit:     LD   A, [Y+QB]
          ROL  A
          ST   [Y+QB], A
          JNC  .step
          NOT  A
          RET
.force:   LD   D, [Y+R+0]    ; R past 2^24 is past b's significand: taken, the result under 2^24
          SUB  B, [Y+BM+1]
          SBC  A, [Y+BM+2]
          MOV  X, D
          LD   A, [Y+R+2]
          SBC  A, [Y+BM+3]
          JMP  .take
