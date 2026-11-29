; __div16: D = D / X, X = D % X (signed: the quotient rounds toward zero, the remainder takes the
; dividend's sign). Clobbers A, B, F; preserves Y and SP.
; __mod16: D = D % X (signed). Clobbers A, B, X, F; preserves Y and SP.
; A zero divisor gives quotient -1 (0xFFFF) and remainder = dividend; -32768 / -1 gives quotient
; -32768 and remainder 0.
;
; The magnitudes are divided by __udiv16, then the signs fixed: the quotient is negative when the
; operands' signs differ, the remainder when the dividend is negative.

        .global __div16, __mod16

__div16:  PUSH D             ; a
          PUSH X             ; b: [SP+0..1] = b, [SP+2..3] = a
          LD   D, [SP+0]     ; D = b; Z = b is zero, N = sign of b
          JZ   .by_zero
          JNN  .b_pos
          NOT  A
          NOT  B
          ADD  B, #1
          ADC  A, #0
.b_pos:   MOV  X, D          ; X = |b|
          LD   D, [SP+2]     ; D = a; N = sign of a
          JNN  .a_pos
          NOT  A
          NOT  B
          ADD  B, #1
          ADC  A, #0
.a_pos:   CALL __udiv16      ; D = |a| / |b|, X = |a| % |b|
          PUSH D             ; stash quotient: b at [SP+2..3], a at [SP+4..5]
          LD   A, [SP+5]     ; sign of a
          JNN  .r_pos
          MOV  D, X          ; negate remainder
          NOT  A
          NOT  B
          ADD  B, #1
          ADC  A, #0
          MOV  X, D
.r_pos:   LD   A, [SP+5]
          XOR  A, [SP+3]     ; N = sign(a) XOR sign(b)
          POP  D             ; quotient; flags unchanged
          JNN  .q_pos
          NOT  A
          NOT  B
          ADD  B, #1
          ADC  A, #0
.q_pos:   ADD  SP, #4
          RET
.by_zero: LD   X, [SP+2]     ; remainder = a
          LD   D, #0xFFFF    ; quotient = -1
          ADD  SP, #4
          RET

__mod16:  CALL __div16
          MOV  D, X
          RET
