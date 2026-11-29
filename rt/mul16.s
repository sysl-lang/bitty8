; __mul16: D = D * X, the low 16 bits (signed and unsigned alike). Clobbers A, B, X, F; preserves
; Y and SP. Shift-and-add, most significant multiplier bit first: the multiplier's high byte is
; shifted out of A with B counting, then its low byte, with the product in X and the multiplicand
; in Y.

        .global __mul16

__mul16:  PUSH Y
          MOV  Y, D          ; Y = multiplicand
          MOV  D, X          ; A = multiplier high byte, B = low byte
          PUSH D             ; [SP+0] = multiplier low byte
          LD   X, #0         ; X = product
          LD   B, #8
.hi:      ADD  X, X          ; product *= 2
          SHL  A             ; next multiplier bit -> C
          JNC  .hi_skip
          ADD  X, Y          ; product += multiplicand
.hi_skip: DEC  B
          JNZ  .hi
          LD   A, [SP+0]     ; low byte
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
