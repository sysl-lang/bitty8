; The conversions from the 32- and 64-bit integers to float, rounded to nearest, ties to even, over
; the narrow core (sfcore.s). Each preserves Y and SP, clobbers A, B, X, F and its operand, answers
; in X:D, and leaves the caller to drop the operand (four bytes, or eight for a 64-bit integer).
;
;   __floatsisf, __floatunsisf           long, unsigned long -> float
;   __floatdisf, __floatundisf           long long, unsigned long long -> float
;
; A 32-bit magnitude is the significand whole, E = 31, normalized. A 64-bit one is normalized a byte
; at a time first; its top four bytes are then the significand, normalized by at most 7 bits (which
; shift only zeros in under the round bit), and anything in its low four is jammed into bit 0.

        .global __floatsisf, __floatunsisf, __floatdisf, __floatundisf

S       .equ 0
C       .equ 1
E       .equ 2
M       .equ 4
W       .equ 12          ; a 64-bit operand's magnitude, eight bytes
FLAG    .equ 20          ; 1 for a signed integer, 0 for an unsigned one
FRAME   .equ 21
ARGS    .equ 25          ; the operand, from Y: the frame, the saved Y, the return

__floatsisf:
          LD   A, #1
          JMP  si_sf
__floatunsisf:
          LD   A, #0
si_sf:    PUSH Y
          ADD  SP, #-FRAME
          ST   [SP+FLAG], A
          MOV  X, SP
          MOV  D, X
          MOV  Y, D
          LD   D, [Y+ARGS+0]
          ST   [Y+M+0], D
          LD   D, [Y+ARGS+2]
          ST   [Y+M+2], D
          LD   B, #0
          ST   [Y+S], B
          LD   A, [Y+FLAG]
          JZ   .mag
          LD   A, [Y+M+3]
          JNN  .mag
          LD   A, #0x80      ; negative: the sign, and M negated to the magnitude
          ST   [Y+S], A
          LD   D, #0
          SUB  B, [Y+M+0]
          SBC  A, [Y+M+1]
          ST   [Y+M+0], D
          LD   D, #0
          SBC  B, [Y+M+2]
          SBC  A, [Y+M+3]
          ST   [Y+M+2], D
.mag:     LD   A, [Y+M+0]
          OR   A, [Y+M+1]
          OR   A, [Y+M+2]
          OR   A, [Y+M+3]
          JNZ  .some
          JMP  zero
.some:    LD   A, #1
          ST   [Y+C], A
          LD   D, #31
          ST   [Y+E], D
          CALL __sf_norm
          JMP  out

__floatdisf:
          LD   A, #1
          JMP  di_sf
__floatundisf:
          LD   A, #0
di_sf:    PUSH Y
          ADD  SP, #-FRAME
          ST   [SP+FLAG], A
          MOV  X, SP
          MOV  D, X
          MOV  Y, D
          LD   D, [Y+ARGS+0]
          ST   [Y+W+0], D
          LD   D, [Y+ARGS+2]
          ST   [Y+W+2], D
          LD   D, [Y+ARGS+4]
          ST   [Y+W+4], D
          LD   D, [Y+ARGS+6]
          ST   [Y+W+6], D
          LD   B, #0
          ST   [Y+S], B
          LD   A, [Y+FLAG]
          JZ   .mag
          LD   A, [Y+W+7]
          JNN  .mag
          LD   A, #0x80      ; negative: the sign, and W negated to the magnitude
          ST   [Y+S], A
          LD   D, #0
          SUB  B, [Y+W+0]
          SBC  A, [Y+W+1]
          ST   [Y+W+0], D
          LD   D, #0
          SBC  B, [Y+W+2]
          SBC  A, [Y+W+3]
          ST   [Y+W+2], D
          LD   D, #0
          SBC  B, [Y+W+4]
          SBC  A, [Y+W+5]
          ST   [Y+W+4], D
          LD   D, #0
          SBC  B, [Y+W+6]
          SBC  A, [Y+W+7]
          ST   [Y+W+6], D
.mag:     LD   A, [Y+W+0]
          OR   A, [Y+W+1]
          OR   A, [Y+W+2]
          OR   A, [Y+W+3]
          OR   A, [Y+W+4]
          OR   A, [Y+W+5]
          OR   A, [Y+W+6]
          OR   A, [Y+W+7]
          JZ   zero
          LD   X, #63        ; X = the exponent of W's top bit
.bytes:   LD   A, [Y+W+7]
          JNZ  .top
          LD   D, [Y+W+5]    ; W <<= 8
          ST   [Y+W+6], D
          LD   D, [Y+W+3]
          ST   [Y+W+4], D
          LD   D, [Y+W+1]
          ST   [Y+W+2], D
          LD   A, [Y+W+0]
          ST   [Y+W+1], A
          LD   A, #0
          ST   [Y+W+0], A
          ADD  X, #-8
          JMP  .bytes
.top:     MOV  D, X
          ST   [Y+E], D
          LD   D, [Y+W+4]    ; the significand: W's top four bytes
          ST   [Y+M+0], D
          LD   D, [Y+W+6]
          ST   [Y+M+2], D
          LD   A, #1
          ST   [Y+C], A
          CALL __sf_norm
          LD   A, [Y+W+0]    ; W's low four bytes jammed
          OR   A, [Y+W+1]
          OR   A, [Y+W+2]
          OR   A, [Y+W+3]
          JZ   out
          LD   A, [Y+M+0]
          OR   A, #1
          ST   [Y+M+0], A
          JMP  out

zero:     ST   [Y+C], A      ; A = 0: the class zero
out:      CALL __sf_pack
          LD   D, [Y+M+0]
          LD   X, [Y+M+2]
          ADD  SP, #FRAME
          POP  Y
          RET
