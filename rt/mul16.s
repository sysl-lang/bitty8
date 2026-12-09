; __mul16: D = D * X, the low 16 bits (signed and unsigned alike). Clobbers A, B, X, F; preserves
; Y and SP. Shift-and-add, most significant multiplier bit first, with the product in X and the
; multiplicand in Y: the multiplier's high byte is shifted out of A with B counting, then its low
; byte. A multiplier whose high byte is zero takes its low byte's eight steps alone; when only the
; multiplicand fits a byte, the operands change places first.

        .global __mul16

__mul16:  PUSH Y
          MOV  Y, D          ; Y = multiplicand
          MOV  D, X
          PUSH D             ; [SP+0..1] = multiplier
          LD   X, #0         ; X = product
          CMP  A, #0
          JZ   .low          ; the multiplier fits a byte
          MOV  D, Y
          CMP  A, #0
          JNZ  .high
          LD   Y, [SP+0]     ; the multiplicand fits a byte: the operands change places
          ST   [SP+0], D
          JR   .low
.high:    LD   A, [SP+1]     ; high byte
          LD   B, #8
.hi:      ADD  X, X          ; product *= 2
          SHL  A             ; next multiplier bit -> C
          JNC  .hi_skip
          ADD  X, Y          ; product += multiplicand
.hi_skip: DEC  B
          JNZ  .hi
.low:     LD   A, [SP+0]     ; low byte
          LD   B, #8
.lo:      ADD  X, X
          SHL  A
          JNC  .lo_skip
          ADD  X, Y
.lo_skip: DEC  B
          JNZ  .lo
          MOV  D, X
          ADD  SP, #2
          POP  Y
          RET
