; __shl32: long __shl32(long a, int n) = a << n.
; __shr32: unsigned long __shr32(unsigned long a, int n) = a >> n (logical).
; __sar32: long __sar32(long a, int n) = a >> n (arithmetic).
; C convention: result low word in D, high word in X. Clobbers A, B, X, F; preserves Y and SP.
; The count is unsigned: 32 or more gives 0, or for __sar32 every bit a copy of the sign.
;
; The value is shifted in its argument slot: by a word while the count is 16 or more, by a byte
; while it is 8 or more, then one bit at a time with X counting down.

        .global __shl32, __shr32, __sar32

; Entry: a at [SP+2..5], n at [SP+6..7].
__shl32:  LD   D, [SP+6]
          CMP  A, #0
          JNZ  .zero
          CMP  B, #32
          JHS  .zero
          LD   X, [SP+6]     ; X = count
          CMP  B, #16
          JLO  .bytes
          LD   D, [SP+2]     ; a <<= 16
          ST   [SP+4], D
          LD   D, #0
          ST   [SP+2], D
          ADD  X, #-16
.bytes:   MOV  D, X
          CMP  B, #8
          JLO  .count
          LD   A, [SP+4]     ; a <<= 8
          ST   [SP+5], A
          LD   A, [SP+3]
          ST   [SP+4], A
          LD   A, [SP+2]
          ST   [SP+3], A
          LD   A, #0
          ST   [SP+2], A
          ADD  X, #-8
.count:   INC  X
.loop:    DEC  X
          JZ   .done
          LD   D, [SP+2]
          SHL  B
          ROL  A
          ST   [SP+2], D
          LD   D, [SP+4]
          ROL  B
          ROL  A
          ST   [SP+4], D
          JR   .loop
.done:    LD   D, [SP+2]
          LD   X, [SP+4]
          RET
.zero:    LD   D, #0
          MOV  X, D
          RET

__shr32:  LD   D, [SP+6]
          CMP  A, #0
          JNZ  .zero
          CMP  B, #32
          JHS  .zero
          LD   X, [SP+6]
          CMP  B, #16
          JLO  .bytes
          LD   D, [SP+4]     ; a >>= 16
          ST   [SP+2], D
          LD   D, #0
          ST   [SP+4], D
          ADD  X, #-16
.bytes:   MOV  D, X
          CMP  B, #8
          JLO  .count
          LD   A, [SP+3]     ; a >>= 8
          ST   [SP+2], A
          LD   A, [SP+4]
          ST   [SP+3], A
          LD   A, [SP+5]
          ST   [SP+4], A
          LD   A, #0
          ST   [SP+5], A
          ADD  X, #-8
.count:   INC  X
.loop:    DEC  X
          JZ   .done
          LD   D, [SP+4]
          SHR  A
          ROR  B
          ST   [SP+4], D
          LD   D, [SP+2]
          ROR  A
          ROR  B
          ST   [SP+2], D
          JR   .loop
.done:    LD   D, [SP+2]
          LD   X, [SP+4]
          RET
.zero:    LD   D, #0
          MOV  X, D
          RET

__sar32:  LD   D, [SP+6]
          CMP  A, #0
          JNZ  .fill
          CMP  B, #32
          JHS  .fill
          LD   X, [SP+6]
          CMP  B, #16
          JLO  .bytes
          LD   D, [SP+4]     ; a >>= 16, the high word becoming the sign; N = sign
          ST   [SP+2], D
          JN   .w_neg
          LD   D, #0
          JR   .w_set
.w_neg:   LD   D, #0xFFFF
.w_set:   ST   [SP+4], D
          ADD  X, #-16
.bytes:   MOV  D, X
          CMP  B, #8
          JLO  .count
          LD   A, [SP+3]     ; a >>= 8, the top byte becoming the sign
          ST   [SP+2], A
          LD   A, [SP+4]
          ST   [SP+3], A
          LD   A, [SP+5]
          ST   [SP+4], A
          JN   .b_neg
          LD   A, #0
          JR   .b_set
.b_neg:   LD   A, #0xFF
.b_set:   ST   [SP+5], A
          ADD  X, #-8
.count:   INC  X
.loop:    DEC  X
          JZ   .done
          LD   D, [SP+4]
          SAR  A
          ROR  B
          ST   [SP+4], D
          LD   D, [SP+2]
          ROR  A
          ROR  B
          ST   [SP+2], D
          JR   .loop
.done:    LD   D, [SP+2]
          LD   X, [SP+4]
          RET
.fill:    LD   A, [SP+5]     ; 0 or all ones from the sign
          JN   .ones
          LD   D, #0
          MOV  X, D
          RET
.ones:    LD   D, #0xFFFF
          MOV  X, D
          RET
