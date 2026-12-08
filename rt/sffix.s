; The conversions from float to the 32- and 64-bit integers, over the narrow core (sfcore.s). Each
; preserves Y and SP and clobbers A, B, X, F and its operand's slot.
;
;   __fixsfsi, __fixunssfsi              float -> long, unsigned long: the float at [SP+2..5], the
;                                        result in X:D; the caller drops the operand
;   __fixsfdi, __fixunssfdi              float -> long long, unsigned long long: the float in the low
;                                        four bytes of an eight-byte slot, [SP+2..9], which the
;                                        result replaces
;
; Truncation toward zero: a value under 1 in magnitude (E < 0) is 0, otherwise R = M << 32 is shifted
; right by 63 - E (a 32-bit result's high half is never read). A value out of the type's range
; saturates: past the largest the largest, under the smallest the smallest (0 for an unsigned type,
; which every negative value but one above -1 is out of); a NaN is 0.

        .global __fixsfsi, __fixunssfsi, __fixsfdi, __fixunssfdi

S       .equ 0
C       .equ 1
E       .equ 2
M       .equ 4
R       .equ 12          ; the result, eight bytes
WIDTH   .equ 20          ; the result's width less one: 31 or 63
FLAG    .equ 21          ; 1 for a signed integer, 0 for an unsigned one
FRAME   .equ 22
ARGS    .equ 26          ; the operand, from Y: the frame, the saved Y, the return

__fixsfsi:
          LD   A, #1
          JMP  sf_si
__fixunssfsi:
          LD   A, #0
sf_si:    PUSH Y
          ADD  SP, #-FRAME
          ST   [SP+FLAG], A
          MOV  X, SP
          MOV  D, X
          MOV  Y, D
          ADD  X, #ARGS
          CALL __sf_unpack
          LD   A, #31
          CALL fix
          LD   D, [Y+R+0]
          LD   X, [Y+R+2]
          ADD  SP, #FRAME
          POP  Y
          RET

__fixsfdi:
          LD   A, #1
          JMP  sf_di
__fixunssfdi:
          LD   A, #0
sf_di:    PUSH Y
          ADD  SP, #-FRAME
          ST   [SP+FLAG], A
          MOV  X, SP
          MOV  D, X
          MOV  Y, D
          ADD  X, #ARGS
          CALL __sf_unpack
          LD   A, #63
          CALL fix
          LD   D, [Y+R+0]
          ST   [Y+ARGS+0], D
          LD   D, [Y+R+2]
          ST   [Y+ARGS+2], D
          LD   D, [Y+R+4]
          ST   [Y+ARGS+4], D
          LD   D, [Y+R+6]
          ST   [Y+ARGS+6], D
          ADD  SP, #FRAME
          POP  Y
          RET

; The slot truncated toward zero to an integer of A + 1 bits in R, signed when FLAG is nonzero.
fix:      ST   [Y+WIDTH], A
          LD   A, [Y+C]
          CMP  A, #1
          JZ   .finite
          CMP  A, #2
          JZ   .sat
.zero:    LD   X, #0         ; a zero, a NaN, or under 1 in magnitude
.fill:    ST   [Y+R+0], X
          ST   [Y+R+2], X
          ST   [Y+R+4], X
          ST   [Y+R+6], X
          RET
.sat:     LD   A, [Y+FLAG]
          JNZ  .ssat
          LD   A, [Y+S]      ; unsigned: 0 under, all ones over
          JNZ  .zero
          LD   X, #-1
          JMP  .fill
.ssat:    LD   X, #-1        ; signed: the largest is 0x7F FF.., the smallest 0x80 00..
          LD   B, #0x7F
          LD   A, [Y+S]
          JZ   .top
          LD   X, #0
          LD   B, #0x80
.top:     ST   [Y+R+0], X
          ST   [Y+R+2], X
          ST   [Y+R+4], X
          ST   [Y+R+6], X
          LD   A, [Y+WIDTH]
          CMP  A, #31
          JZ   .r3
          ST   [Y+R+7], B
          RET
.r3:      ST   [Y+R+3], B    ; 32 bits: the top byte is byte 3
          RET
.finite:  LD   D, [Y+E]
          JN   .zero
          CMP  A, #0
          JNZ  .sat
          LD   A, [Y+S]      ; a negative value of 1 or more in magnitude has no unsigned type
          JZ   .pos
          LD   A, [Y+FLAG]
          JZ   .sat
.pos:     CMP  B, [Y+WIDTH]
          JC   .fits         ; E < width - 1
          JNZ  .sat          ; E > width - 1
          LD   A, [Y+FLAG]   ; E = width - 1: an unsigned value fits; a signed one is at least
          JNZ  .sat          ; 2^width in magnitude, so it saturates, and the most negative value
                             ; is exactly what it saturates to
.fits:    LD   A, #63        ; R = M << 32, shifted right by 63 - E
          SUB  A, B
          LD   B, A
          CMP  B, #32
          JC   .high
          ADD  B, #-32       ; 32 or more: M in R's low half, shifted by the rest
          LD   X, [Y+M+0]
          ST   [Y+R+0], X
          LD   X, [Y+M+2]
          ST   [Y+R+2], X
          LD   X, #0
          ST   [Y+R+4], X
          ST   [Y+R+6], X
          JMP  .bytes
.high:    LD   X, #0
          ST   [Y+R+0], X
          ST   [Y+R+2], X
          LD   X, [Y+M+0]
          ST   [Y+R+4], X
          LD   X, [Y+M+2]
          ST   [Y+R+6], X
.bytes:   CMP  B, #8         ; a byte at a time while 8 or more remain
          JC   .bits
          LD   X, [Y+R+1]
          ST   [Y+R+0], X
          LD   X, [Y+R+3]
          ST   [Y+R+2], X
          LD   X, [Y+R+5]
          ST   [Y+R+4], X
          LD   A, [Y+R+7]
          ST   [Y+R+6], A
          LD   A, #0
          ST   [Y+R+7], A
          ADD  B, #-8
          JMP  .bytes
.bits:    LD   A, #0         ; then a bit at a time, X counting
          MOV  X, D
          JZ   .sign
.bit:     LD   D, [Y+R+6]
          SHR  A
          ROR  B
          ST   [Y+R+6], D
          LD   D, [Y+R+4]
          ROR  A
          ROR  B
          ST   [Y+R+4], D
          LD   D, [Y+R+2]
          ROR  A
          ROR  B
          ST   [Y+R+2], D
          LD   D, [Y+R+0]
          ROR  A
          ROR  B
          ST   [Y+R+0], D
          DEC  X
          JNZ  .bit
.sign:    LD   A, [Y+S]
          JZ   .done
          LD   D, #0         ; negative: R negated
          SUB  B, [Y+R+0]
          SBC  A, [Y+R+1]
          ST   [Y+R+0], D
          LD   D, #0
          SBC  B, [Y+R+2]
          SBC  A, [Y+R+3]
          ST   [Y+R+2], D
          LD   D, #0
          SBC  B, [Y+R+4]
          SBC  A, [Y+R+5]
          ST   [Y+R+4], D
          LD   D, #0
          SBC  B, [Y+R+6]
          SBC  A, [Y+R+7]
          ST   [Y+R+6], D
.done:    RET
