; __addsf3, __subsf3: float a + b, a - b. Float convention: a pushed first, then b, so on entry b is
; at [SP+2..5] and a at [SP+6..9]; the result in X:D; the caller drops both.
; __adddf3, __subdf3: double a + b, a - b. 64-bit convention: a pushed first, then b, so on entry b is
; at [SP+2..9] and a at [SP+10..17]; the result replaces a and the caller drops b.
; Each clobbers A, B, X, F and its operands' slots, and preserves Y and SP.
;
; IEEE 754 addition, rounded to nearest, ties to even: each operand unpacked into a slot of a frame
; (fpcore.s), the smaller magnitude's significand shifted right to the larger's exponent with what
; it loses jammed into its bit 0, the significands added or subtracted, the result normalized and
; rounded once. A NaN operand or inf - inf gives the canonical NaN; x - x is +0, and -0 + -0 is -0.

        .global __addsf3, __subsf3, __adddf3, __subdf3, __fp_add

S       .equ 0
C       .equ 1
E       .equ 2
M       .equ 4
BS      .equ 16
BC      .equ 17
BE      .equ 18
BM      .equ 20
FLIP    .equ 31          ; the sign flipped into b: 0x80 to subtract
FRAME   .equ 48
ARGS    .equ 52          ; the first argument byte, from Y: the frame, the saved Y, the return

__subsf3: LD   A, #0x80
          JMP  adds
__addsf3: CLR  A
adds:     PUSH Y
          ADD  SP, #-FRAME
          ST   [SP+FLIP], A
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
          CALL flip
          CALL __fp_add
          CALL __fp_pack_s
          LD   D, [Y+M+0]
          LD   X, [Y+M+2]
          ADD  SP, #FRAME
          POP  Y
          RET

__subdf3: LD   A, #0x80
          JMP  addd
__adddf3: CLR  A
addd:     PUSH Y
          ADD  SP, #-FRAME
          ST   [SP+FLIP], A
          MOV  X, SP
          MOV  D, X
          MOV  Y, D
          ADD  X, #ARGS+8    ; a
          CALL __fp_unpack_d
          MOV  D, Y
          MOV  X, D
          ADD  X, #ARGS      ; b
          ADD  Y, #BS
          CALL __fp_unpack_d
          ADD  Y, #-BS
          CALL flip
          CALL __fp_add
          CALL __fp_pack_d
          LD   D, [Y+M+0]    ; the result over a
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

; b's sign flipped by FLIP.
flip:     LD   A, [Y+BS]
          XOR  A, [Y+FLIP]
          ST   [Y+BS], A
          RET

; The slot at Y+0 (a) becomes a + b, b being the slot at Y+16; b is clobbered.
__fp_add:
          LD   A, [Y+C]
          CMP  A, #3
          JZ   .nan
          LD   A, [Y+BC]
          CMP  A, #3
          JZ   .nan
          LD   A, [Y+C]
          CMP  A, #2
          JNZ  .afin
          LD   A, [Y+BC]     ; a infinite
          CMP  A, #2
          JNZ  .ret
          LD   A, [Y+S]      ; inf + inf: the same sign is itself, else NaN
          CMP  A, [Y+BS]
          JNZ  .nan
.ret:     RET
.nan:     LD   A, #3
          ST   [Y+C], A
          RET
.b:       JMP  __fp_swap     ; the answer is b
.afin:    LD   A, [Y+BC]
          CMP  A, #2
          JZ   .b
          LD   A, [Y+C]
          JNZ  .anz
          LD   A, [Y+BC]     ; a zero
          JNZ  .b
          LD   A, [Y+S]      ; 0 + 0: -0 only when both are
          AND  A, [Y+BS]
          ST   [Y+S], A
          RET
.anz:     LD   A, [Y+BC]
          JZ   .ret          ; b zero
          LD   D, [Y+E]      ; |a| < |b|: swap them
          CMP  B, [Y+BE]
          SBC  A, [Y+BE+1]
          JLT  .swap
          JNZ  .align
          LD   A, [Y+M+0]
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
          JNC  .align
.swap:    CALL __fp_swap
.align:   LD   D, [Y+E]      ; b's significand to a's exponent, jammed
          SUB  B, [Y+BE]
          SBC  A, [Y+BE+1]
          ADD  Y, #BS
          CALL __fp_shrj
          ADD  Y, #-BS
          LD   A, [Y+S]
          CMP  A, [Y+BS]
          JNZ  .sub
          LD   A, [Y+M+0]    ; the same sign: the magnitudes added
          ADD  A, [Y+BM+0]
          ST   [Y+M+0], A
          LD   A, [Y+M+1]
          ADC  A, [Y+BM+1]
          ST   [Y+M+1], A
          LD   A, [Y+M+2]
          ADC  A, [Y+BM+2]
          ST   [Y+M+2], A
          LD   A, [Y+M+3]
          ADC  A, [Y+BM+3]
          ST   [Y+M+3], A
          LD   A, [Y+M+4]
          ADC  A, [Y+BM+4]
          ST   [Y+M+4], A
          LD   A, [Y+M+5]
          ADC  A, [Y+BM+5]
          ST   [Y+M+5], A
          LD   A, [Y+M+6]
          ADC  A, [Y+BM+6]
          ST   [Y+M+6], A
          LD   A, [Y+M+7]
          ADC  A, [Y+BM+7]
          ST   [Y+M+7], A
          JNC  .done
          ROR  A             ; a carry out: shifted back in from the top, the bit lost jammed
          ST   [Y+M+7], A
          LD   A, [Y+M+6]
          ROR  A
          ST   [Y+M+6], A
          LD   A, [Y+M+5]
          ROR  A
          ST   [Y+M+5], A
          LD   A, [Y+M+4]
          ROR  A
          ST   [Y+M+4], A
          LD   A, [Y+M+3]
          ROR  A
          ST   [Y+M+3], A
          LD   A, [Y+M+2]
          ROR  A
          ST   [Y+M+2], A
          LD   A, [Y+M+1]
          ROR  A
          ST   [Y+M+1], A
          LD   A, [Y+M+0]
          ROR  A
          ST   [Y+M+0], A
          JNC  .up
          OR   A, #1
          ST   [Y+M+0], A
.up:      LD   D, [Y+E]
          ADD  B, #1
          ADC  A, #0
          ST   [Y+E], D
.done:    RET
.sub:     LD   A, [Y+M+0]    ; opposite signs: the smaller magnitude taken from the larger
          SUB  A, [Y+BM+0]
          ST   [Y+M+0], A
          LD   A, [Y+M+1]
          SBC  A, [Y+BM+1]
          ST   [Y+M+1], A
          LD   A, [Y+M+2]
          SBC  A, [Y+BM+2]
          ST   [Y+M+2], A
          LD   A, [Y+M+3]
          SBC  A, [Y+BM+3]
          ST   [Y+M+3], A
          LD   A, [Y+M+4]
          SBC  A, [Y+BM+4]
          ST   [Y+M+4], A
          LD   A, [Y+M+5]
          SBC  A, [Y+BM+5]
          ST   [Y+M+5], A
          LD   A, [Y+M+6]
          SBC  A, [Y+BM+6]
          ST   [Y+M+6], A
          LD   A, [Y+M+7]
          SBC  A, [Y+BM+7]
          ST   [Y+M+7], A
          CALL __fp_mzero
          JZ   .zero
          JMP  __fp_norm
.zero:    ST   [Y+S], A      ; x - x is +0
          ST   [Y+C], A
          RET

; The slots at Y+0 and Y+16 exchanged (their first 13 bytes, S to T).
__fp_swap:
          MOV  D, Y
          MOV  X, D
          LD   B, #13
.byte:    LD   A, [X+0]
          PUSH D
          LD   A, [X+16]
          ST   [X+0], A
          POP  D
          ST   [X+16], A
          INC  X
          DEC  B
          JNZ  .byte
          RET
