; __mulsf3: float a * b (float convention, as __addsf3). Clobbers A, B, X, F and its operands' slots,
; and preserves Y and SP.
;
; IEEE 754 multiplication, rounded to nearest, ties to even, over the narrow core (sfcore.s): the
; signs XORed, the exponents added, the 24-bit significands multiplied, the product's top 32 bits
; the result's significand with the 16 under them, if not zero, jammed into its bit 0; one
; normalizing step, then one rounding. A NaN operand or inf * 0 gives the canonical NaN.
;
; The product is shift-and-add over b's three significant bytes, low bit first, into a 32-bit
; accumulator Q (Y+24..27): each step adds a's significand to Q's top three bytes when b's bit is
; set and shifts Q right through the carry; the bits shifted out of Q's bottom are the product's low
; 16 (the first eight always zero) and are only remembered as nonzero (STK). 24 steps.

        .global __mulsf3

S       .equ 0
C       .equ 1
E       .equ 2
M       .equ 4
BS      .equ 12
BC      .equ 13
BE      .equ 14
BM      .equ 16
Q       .equ 24
STK     .equ 28          ; nonzero once a 1 has left Q's bottom
QB      .equ 29          ; the bits of b's current byte still to be used
FRAME   .equ 30
ARGS    .equ 34

__mulsf3: PUSH Y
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
          CALL mul
          CALL __sf_pack
          LD   D, [Y+M+0]
          LD   X, [Y+M+2]
          ADD  SP, #FRAME
          POP  Y
          RET

; The slot at Y+0 becomes a * b, b being the slot at Y+BS.
mul:      LD   A, [Y+S]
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
          CMP  B, #0         ; inf * 0 is NaN, inf * x inf
          JZ   .nan
          RET
.afin:    CMP  B, #2
          JNZ  .bfin
          CMP  A, #0
          JZ   .nan
          ST   [Y+C], B
          RET
.bfin:    CMP  A, #0         ; 0 * x is 0
          JZ   .done
          CMP  B, #0
          JNZ  .both
          ST   [Y+C], B
.done:    RET
.nan:     LD   A, #3
          ST   [Y+C], A
          RET
.both:    LD   D, [Y+E]      ; E = Ea + Eb + 1: Q's top bit stands for 2^(Ea+Eb+1)
          ADD  B, [Y+BE]
          ADC  A, [Y+BE+1]
          ADD  B, #1
          ADC  A, #0
          ST   [Y+E], D
          LD   D, #0
          ST   [Y+Q+0], D
          ST   [Y+Q+2], D
          ST   [Y+STK], A
          LD   A, [Y+BM+1]   ; b's bytes, low first
          CALL .byte
          LD   A, [Y+BM+2]
          CALL .byte
          LD   A, [Y+BM+3]
          CALL .byte
          LD   D, [Y+Q+0]    ; the significand: Q, the bits shifted out of it jammed
          LD   X, [Y+Q+2]
          ST   [Y+M+2], X
          LD   X, [Y+STK]
          ST   [Y+M+0], D
          MOV  D, X
          CMP  B, #0
          JZ   .exact
          LD   A, [Y+M+0]
          OR   A, #1
          ST   [Y+M+0], A
.exact:   JMP  __sf_norm

; Eight steps over the multiplier byte in A.
.byte:    ST   [Y+QB], A
          LD   X, #8
.step:    LD   A, [Y+QB]
          SHR  A             ; C = the multiplier's next bit
          ST   [Y+QB], A
          JC   .add
          LD   D, [Y+Q+2]    ; nothing added: a zero shifts in
.shift:   ROR  A             ; Q >>= 1, the carry in at the top
          ROR  B
          ST   [Y+Q+2], D
          LD   D, [Y+Q+0]
          ROR  A
          ROR  B
          ST   [Y+Q+0], D
          JNC  .kept
          LD   A, #1
          ST   [Y+STK], A
.kept:    DEC  X
          JNZ  .step
          RET
.add:     LD   A, [Y+Q+1]    ; Q's top three bytes += a's significand
          ADD  A, [Y+M+1]
          ST   [Y+Q+1], A
          LD   D, [Y+Q+2]
          ADC  B, [Y+M+2]
          ADC  A, [Y+M+3]
          JMP  .shift
