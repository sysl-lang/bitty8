; __mulsf3: float a * b (float convention, as __addsf3). Clobbers A, B, X, F and its operands' slots,
; and preserves Y and SP.
;
; IEEE 754 multiplication, rounded to nearest, ties to even, over the narrow core (sfcore.s): the
; signs XORed, the exponents added, the 24-bit significands multiplied, the product's top 32 bits
; the result's significand with the 16 under them, if not zero, jammed into its bit 0; one
; normalizing step, then one rounding. A NaN operand or inf * 0 gives the canonical NaN.
;
; The 48-bit product P is built on the stack, under the frame, by shift-and-add over the bits of
; b's three significant bytes taken a bit position k at a time, for all three bytes at once: A_k,
; a's 24-bit significand shifted left k, is added to P at byte j when bit k of b's byte j is set,
; then doubled for the next k. Each add is three 16-bit adds at a fixed offset from SP, so nothing
; shifts but A_k: eight doublings in place of the 24 shifts of a 32-bit accumulator.

        .global __mulsf3

S       .equ 0
C       .equ 1
E       .equ 2
M       .equ 4
BS      .equ 12
BC      .equ 13
BE      .equ 14
BM      .equ 16
FRAME   .equ 24
ARGS    .equ 28

; Under the frame, from SP, while the product is made: P (8 bytes, the top two always zero), then
; A_k (6 bytes, the top two always zero, so they carry into P).
P       .equ 0
AK      .equ 8
WORK    .equ 14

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

; The slot at Y+0 becomes a * b, b being the slot at Y+BS. Called with SP = Y - 2.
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
.both:    LD   D, [Y+E]      ; E = Ea + Eb + 1: P's bit 47 stands for 2^(Ea+Eb+1)
          ADD  D, [SP+2+BE]
          ADD  D, #1
          ST   [Y+E], D
          ADD  SP, #-WORK
          CLR  D
          ST   [SP+P+0], D
          ST   [SP+P+2], D
          ST   [SP+P+4], D
          ST   [SP+P+6], D
          ST   [SP+AK+4], D
          LD   B, [Y+M+3]    ; A_0 = a's three significant bytes
          ST   [SP+AK+2], D
          LD   D, [Y+M+1]
          ST   [SP+AK+0], D
          LD   X, #8         ; X counts the bit positions
.k:       LD   A, [Y+BM+1]   ; bit k of b's low byte: P += A_k
          SHR  A
          ST   [Y+BM+1], A
          JNC  .k1
          LD   D, [SP+P+0]
          ADD  D, [SP+AK+0]
          ST   [SP+P+0], D
          LD   D, [SP+P+2]
          ADC  D, [SP+AK+2]
          ST   [SP+P+2], D
          LD   D, [SP+P+4]
          ADC  D, [SP+AK+4]
          ST   [SP+P+4], D
.k1:      LD   A, [Y+BM+2]   ; of the middle byte: P += A_k << 8
          SHR  A
          ST   [Y+BM+2], A
          JNC  .k2
          LD   D, [SP+P+1]
          ADD  D, [SP+AK+0]
          ST   [SP+P+1], D
          LD   D, [SP+P+3]
          ADC  D, [SP+AK+2]
          ST   [SP+P+3], D
          LD   D, [SP+P+5]
          ADC  D, [SP+AK+4]
          ST   [SP+P+5], D
.k2:      LD   A, [Y+BM+3]   ; of the top byte: P += A_k << 16
          SHR  A
          ST   [Y+BM+3], A
          JNC  .k3
          LD   D, [SP+P+2]
          ADD  D, [SP+AK+0]
          ST   [SP+P+2], D
          LD   D, [SP+P+4]
          ADC  D, [SP+AK+2]
          ST   [SP+P+4], D
          LD   D, [SP+P+6]
          ADC  D, [SP+AK+4]
          ST   [SP+P+6], D
.k3:      LD   D, [SP+AK+0]  ; A_k+1 = 2 A_k
          SHL  D
          ST   [SP+AK+0], D
          LD   D, [SP+AK+2]
          ROL  D
          ST   [SP+AK+2], D
          DEC  X
          JNZ  .k
          LD   D, [SP+P+2]   ; the significand: P's top 32 bits, the 16 under them jammed
          ST   [Y+M+0], D
          LD   D, [SP+P+4]
          ST   [Y+M+2], D
          LD   D, [SP+P+0]
          ADD  SP, #WORK
          JZ   .exact
          LD   A, [Y+M+0]
          OR   A, #1
          ST   [Y+M+0], A
.exact:   JMP  __sf_norm
