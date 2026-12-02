; The conversions between float and double. Each preserves Y and SP and clobbers A, B, X, F and its
; operand's slot.
;
;   __extendsfdf2    float -> double (exact): the float in the low four bytes of an eight-byte slot on
;                    the stack, [SP+2..9] on entry, which the double replaces
;   __truncdfsf2     double -> float (rounded to nearest, ties to even): the double at [SP+2..9],
;                    the float answered in X:D; the caller drops the operand
;
; The float side is the narrow core's (sfcore.s), the double side the wide core's (dfcore.s), over
; one frame: the two slots put S, C and E at the same places, and the narrow significand (32 bits at
; +4) is the wide one's (64 bits at +4) top half. A NaN becomes the canonical one.

        .global __extendsfdf2, __truncdfsf2

M       .equ 4
FRAME   .equ 16
ARGS    .equ 20          ; the operand, from Y: the frame, the saved Y, the return

__extendsfdf2:
          PUSH Y
          ADD  SP, #-FRAME
          MOV  X, SP
          MOV  D, X
          MOV  Y, D
          ADD  X, #ARGS
          CALL __sf_unpack
          LD   D, [Y+M+0]    ; widened: the significand << 32
          ST   [Y+M+4], D
          LD   D, [Y+M+2]
          ST   [Y+M+6], D
          LD   D, #0
          ST   [Y+M+0], D
          ST   [Y+M+2], D
          CALL __fp_pack_d
          LD   D, [Y+M+0]
          ST   [Y+ARGS+0], D
          LD   D, [Y+M+2]
          ST   [Y+ARGS+2], D
          LD   D, [Y+M+4]
          ST   [Y+ARGS+4], D
          LD   D, [Y+M+6]
          ST   [Y+ARGS+6], D
          ADD  SP, #FRAME
          POP  Y
          RET

__truncdfsf2:
          PUSH Y
          ADD  SP, #-FRAME
          MOV  X, SP
          MOV  D, X
          MOV  Y, D
          ADD  X, #ARGS
          CALL __fp_unpack_d
          LD   A, [Y+M+0]    ; narrowed: the significand's top half, its low half jammed
          OR   A, [Y+M+1]
          OR   A, [Y+M+2]
          OR   A, [Y+M+3]
          LD   X, [Y+M+4]
          ST   [Y+M+0], X
          LD   X, [Y+M+6]
          ST   [Y+M+2], X
          CMP  A, #0
          JZ   .exact
          LD   A, [Y+M+0]
          OR   A, #1
          ST   [Y+M+0], A
.exact:   CALL __sf_pack
          LD   D, [Y+M+0]
          LD   X, [Y+M+2]
          ADD  SP, #FRAME
          POP  Y
          RET
