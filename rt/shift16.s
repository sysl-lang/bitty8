; __shl16: D = D << X.   __shr16: D = D >> X (logical).   __sar16: D = D >> X (arithmetic).
; The count is unsigned: 16 or more gives 0, or for __sar16 every bit a copy of the sign.
; Clobbers A, B, X, F; preserves Y and SP.
;
; A count of 8 or more moves a byte first; the rest goes one bit at a time, a 16-bit shift of D per
; bit, X counting down.

        .global __shl16, __shr16, __sar16

__shl16:  PUSH D             ; value
          MOV  D, X          ; D = count
          CMP  A, #0
          JNZ  .zero         ; count >= 256
          CMP  B, #16
          JHS  .zero
          CMP  B, #8
          JLO  .bits
          ADD  B, #-8
          MOV  X, D          ; X = count - 8
          POP  D
          LD   A, B          ; D <<= 8
          LD   B, #0
          JR   .count
.bits:    POP  D
.count:   INC  X
          DEC  X             ; Z = no bits left
          JZ   .done
.loop:    SHL  D
          DEC  X
          JNZ  .loop
.done:    RET
.zero:    POP  D
          CLR  D
          RET

__shr16:  PUSH D
          MOV  D, X
          CMP  A, #0
          JNZ  .zero
          CMP  B, #16
          JHS  .zero
          CMP  B, #8
          JLO  .bits
          ADD  B, #-8
          MOV  X, D
          POP  D
          LD   B, A          ; D >>= 8
          LD   A, #0
          JR   .count
.bits:    POP  D
.count:   INC  X
          DEC  X
          JZ   .done
.loop:    SHR  D
          DEC  X
          JNZ  .loop
.done:    RET
.zero:    POP  D
          CLR  D
          RET

__sar16:  PUSH D
          MOV  D, X
          CMP  A, #0
          JNZ  .fill
          CMP  B, #16
          JHS  .fill
          CMP  B, #8
          JLO  .bits
          ADD  B, #-8
          MOV  X, D
          POP  D
          LD   B, A          ; D >>= 8, A becomes the sign
          JN   .neg
          LD   A, #0
          JR   .count
.neg:     LD   A, #0xFF
          JR   .count
.bits:    POP  D
.count:   INC  X
          DEC  X
          JZ   .done
.loop:    SAR  D
          DEC  X
          JNZ  .loop
.done:    RET
.fill:    POP  D             ; 0 or 0xFFFF from the sign
          CMP  A, #0
          JN   .ones
          CLR  D
          RET
.ones:    LD   D, #0xFFFF
          RET
