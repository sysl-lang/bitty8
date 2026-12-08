; __addsf3, __subsf3: float a + b, a - b. Float convention: a pushed first, then b, so on entry b is
; at [SP+2..5] and a at [SP+6..9]; the result in X:D; the caller drops both. Each clobbers A, B, X,
; F and its operands' slots, and preserves Y and SP.
;
; IEEE 754 addition, rounded to nearest, ties to even, over the narrow core (sfcore.s): each operand
; unpacked into a slot of a frame, the smaller magnitude's 32-bit significand shifted right to the
; larger's exponent with what it loses jammed into its bit 0, the significands added or subtracted,
; the result normalized and rounded once. A significand's low byte starts as zeros, so a shift of up
; to 8 loses nothing; a shift of 2 or more cancels at most one bit in a subtraction, so the jammed
; bit never reaches the round bit (bit 7). A NaN operand or inf - inf gives the canonical NaN; x - x
; is +0, and -0 + -0 is -0.

        .global __addsf3, __subsf3

S       .equ 0
C       .equ 1
E       .equ 2
M       .equ 4
BS      .equ 12
BC      .equ 13
BE      .equ 14
BM      .equ 16
FLIP    .equ 24          ; the sign flipped into b: 0x80 to subtract
FRAME   .equ 25
ARGS    .equ 29          ; the first argument byte, from Y: the frame, the saved Y, the return

__subsf3: LD   A, #0x80
          JMP  adds
__addsf3: LD   A, #0
adds:     PUSH Y
          ADD  SP, #-FRAME
          ST   [SP+FLIP], A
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
          LD   A, [Y+BS]     ; b's sign flipped by FLIP
          XOR  A, [Y+FLIP]
          ST   [Y+BS], A
          CALL add
          CALL __sf_pack
          LD   D, [Y+M+0]
          LD   X, [Y+M+2]
          ADD  SP, #FRAME
          POP  Y
          RET

; The slot at Y+0 (a) becomes a + b, b being the slot at Y+BS; b is clobbered.
add:      LD   A, [Y+C]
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
.b:       JMP  swap          ; the answer is b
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
          JNC  .align
.swap:    CALL swap
.align:   LD   D, [Y+E]      ; b's significand to a's exponent, jammed
          SUB  B, [Y+BE]
          SBC  A, [Y+BE+1]
          ADD  Y, #BS
          CALL __sf_shrj
          ADD  Y, #-BS
          LD   A, [Y+S]
          CMP  A, [Y+BS]
          JNZ  .sub
          LD   D, [Y+M+0]    ; the same sign: the magnitudes added
          ADD  B, [Y+BM+0]
          ADC  A, [Y+BM+1]
          ST   [Y+M+0], D
          LD   D, [Y+M+2]
          ADC  B, [Y+BM+2]
          ADC  A, [Y+BM+3]
          ST   [Y+M+2], D
          JNC  .done
          ROR  A             ; a carry out: shifted back in from the top, the bit lost jammed
          ROR  B
          ST   [Y+M+2], D
          LD   D, [Y+M+0]
          ROR  A
          ROR  B
          JNC  .up
          OR   B, #1
.up:      ST   [Y+M+0], D
          LD   D, [Y+E]
          ADD  B, #1
          ADC  A, #0
          ST   [Y+E], D
.done:    RET
.sub:     LD   D, [Y+M+0]    ; opposite signs: the smaller magnitude taken from the larger
          SUB  B, [Y+BM+0]
          SBC  A, [Y+BM+1]
          ST   [Y+M+0], D
          LD   D, [Y+M+2]
          SBC  B, [Y+BM+2]
          SBC  A, [Y+BM+3]
          ST   [Y+M+2], D
          OR   A, B
          OR   A, [Y+M+0]
          OR   A, [Y+M+1]
          JZ   .zero
          JMP  __sf_norm
.zero:    ST   [Y+S], A      ; x - x is +0
          ST   [Y+C], A
          RET

; The slots at Y+0 and Y+BS exchanged (their first 8 bytes, S to M).
swap:     LD   D, [Y+0]
          LD   X, [Y+BS+0]
          ST   [Y+BS+0], D
          ST   [Y+0], X
          LD   D, [Y+2]
          LD   X, [Y+BS+2]
          ST   [Y+BS+2], D
          ST   [Y+2], X
          LD   D, [Y+4]
          LD   X, [Y+BS+4]
          ST   [Y+BS+4], D
          ST   [Y+4], X
          LD   D, [Y+6]
          LD   X, [Y+BS+6]
          ST   [Y+BS+6], D
          ST   [Y+6], X
          RET
