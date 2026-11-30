; __mulsf3: float a * b (float convention, as __addsf3). __muldf3: double a * b (64-bit convention,
; as __adddf3). Each clobbers A, B, X, F and its operands' slots, and preserves Y and SP.
;
; IEEE 754 multiplication, rounded to nearest, ties to even: the signs XORed, the exponents added,
; the significands multiplied into a 128-bit product whose high half is the result's significand
; and whose low half, if not zero, is jammed into its bit 0; one normalizing step, then one rounding.
; A NaN operand or inf * 0 gives the canonical NaN.
;
; The product P (Y+32..47, little-endian) starts as b's significand in its low half; each step adds
; a's significand to the high half when P's bit 0 is set and shifts all of P right through the carry.
; A significand's low zero bytes are skipped first, eight steps each, so a float takes 24 steps and
; a double 56.

        .global __mulsf3, __muldf3

S       .equ 0
C       .equ 1
E       .equ 2
M       .equ 4
BS      .equ 16
BC      .equ 17
BE      .equ 18
BM      .equ 20
P       .equ 32
FRAME   .equ 48
ARGS    .equ 52

__mulsf3: PUSH Y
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
          CALL mul
          CALL __fp_pack_s
          LD   D, [Y+M+0]
          LD   X, [Y+M+2]
          ADD  SP, #FRAME
          POP  Y
          RET

__muldf3: PUSH Y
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
          CALL mul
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

; The slot at Y+0 becomes a * b, b being the slot at Y+16.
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
.both:    LD   D, [Y+E]      ; E = Ea + Eb + 1: P's top bit stands for 2^(Ea+Eb+1)
          ADD  B, [Y+BE]
          ADC  A, [Y+BE+1]
          ADD  B, #1
          ADC  A, #0
          ST   [Y+E], D
          LD   D, [Y+BM+0]   ; P = b's significand
          ST   [Y+P+0], D
          LD   D, [Y+BM+2]
          ST   [Y+P+2], D
          LD   D, [Y+BM+4]
          ST   [Y+P+4], D
          LD   D, [Y+BM+6]
          ST   [Y+P+6], D
          LD   D, #0
          ST   [Y+P+8], D
          ST   [Y+P+10], D
          ST   [Y+P+12], D
          ST   [Y+P+14], D
          LD   X, #64        ; X counts the steps
.skip:    LD   A, [Y+P+0]
          JNZ  .step
          LD   D, [Y+P+1]    ; a zero low byte: P >>= 8 and eight steps fewer
          ST   [Y+P+0], D
          LD   D, [Y+P+3]
          ST   [Y+P+2], D
          LD   D, [Y+P+5]
          ST   [Y+P+4], D
          LD   A, [Y+P+7]
          ST   [Y+P+6], A
          CLR  A
          ST   [Y+P+7], A
          ADD  X, #-8
          JMP  .skip
.step:    LD   A, [Y+P+0]
          AND  A, #1
          CLC                ; nothing added: a zero shifts in
          JZ   .shift
          LD   A, [Y+P+8]
          ADD  A, [Y+M+0]
          ST   [Y+P+8], A
          LD   A, [Y+P+9]
          ADC  A, [Y+M+1]
          ST   [Y+P+9], A
          LD   A, [Y+P+10]
          ADC  A, [Y+M+2]
          ST   [Y+P+10], A
          LD   A, [Y+P+11]
          ADC  A, [Y+M+3]
          ST   [Y+P+11], A
          LD   A, [Y+P+12]
          ADC  A, [Y+M+4]
          ST   [Y+P+12], A
          LD   A, [Y+P+13]
          ADC  A, [Y+M+5]
          ST   [Y+P+13], A
          LD   A, [Y+P+14]
          ADC  A, [Y+M+6]
          ST   [Y+P+14], A
          LD   A, [Y+P+15]
          ADC  A, [Y+M+7]
          ST   [Y+P+15], A
.shift:   LD   A, [Y+P+15]   ; P >>= 1, the carry in at the top
          ROR  A
          ST   [Y+P+15], A
          LD   A, [Y+P+14]
          ROR  A
          ST   [Y+P+14], A
          LD   A, [Y+P+13]
          ROR  A
          ST   [Y+P+13], A
          LD   A, [Y+P+12]
          ROR  A
          ST   [Y+P+12], A
          LD   A, [Y+P+11]
          ROR  A
          ST   [Y+P+11], A
          LD   A, [Y+P+10]
          ROR  A
          ST   [Y+P+10], A
          LD   A, [Y+P+9]
          ROR  A
          ST   [Y+P+9], A
          LD   A, [Y+P+8]
          ROR  A
          ST   [Y+P+8], A
          LD   A, [Y+P+7]
          ROR  A
          ST   [Y+P+7], A
          LD   A, [Y+P+6]
          ROR  A
          ST   [Y+P+6], A
          LD   A, [Y+P+5]
          ROR  A
          ST   [Y+P+5], A
          LD   A, [Y+P+4]
          ROR  A
          ST   [Y+P+4], A
          LD   A, [Y+P+3]
          ROR  A
          ST   [Y+P+3], A
          LD   A, [Y+P+2]
          ROR  A
          ST   [Y+P+2], A
          LD   A, [Y+P+1]
          ROR  A
          ST   [Y+P+1], A
          LD   A, [Y+P+0]
          ROR  A
          ST   [Y+P+0], A
          DEC  X
          JZ   .fin
          JMP  .step
.fin:     LD   D, [Y+P+8]    ; the significand: P's high half, its low half jammed
          ST   [Y+M+0], D
          LD   D, [Y+P+10]
          ST   [Y+M+2], D
          LD   D, [Y+P+12]
          ST   [Y+M+4], D
          LD   D, [Y+P+14]
          ST   [Y+M+6], D
          LD   A, [Y+P+0]
          OR   A, [Y+P+1]
          OR   A, [Y+P+2]
          OR   A, [Y+P+3]
          OR   A, [Y+P+4]
          OR   A, [Y+P+5]
          OR   A, [Y+P+6]
          OR   A, [Y+P+7]
          JZ   .exact
          LD   A, [Y+M+0]
          OR   A, #1
          ST   [Y+M+0], A
.exact:   JMP  __fp_norm
