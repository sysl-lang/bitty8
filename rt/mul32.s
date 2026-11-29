; __mul32: long __mul32(long a, long b) = a * b, the low 32 bits (signed and unsigned alike).
; C convention: result low word in D, high word in X. Clobbers A, B, X, F; preserves Y and SP.
;
; Shift-and-add, most significant bit of b first, over a 4-byte product on the stack: for each
; bit, product = 2 * product, plus a when the bit is set. b's words are walked out of X, its high
; word skipped when zero (the product is still zero there).

        .global __mul32

__mul32:  PUSH Y
          LD   D, #0
          PUSH D
          PUSH D             ; product P = 0 at [SP+0..3]; ret at +6, a at +8..11, b at +12..15
          LD   X, [SP+14]    ; b high word
          JZ   .low
          CALL .half
.low:     LD   X, [SP+12]    ; b low word
          CALL .half
          LD   D, [SP+0]
          LD   X, [SP+2]
          ADD  SP, #4
          POP  Y
          RET

; The 16 bits of X into P, most significant first. Inside: P at [SP+2..5], a at [SP+10..13].
.half:    LD   Y, #16
.bit:     LD   D, [SP+2]     ; P = 2P
          SHL  B
          ROL  A
          ST   [SP+2], D
          LD   D, [SP+4]
          ROL  B
          ROL  A
          ST   [SP+4], D
          MOV  D, X          ; N = next bit of b
          ADD  X, X
          JNN  .skip
          LD   D, [SP+2]     ; P += a
          ADD  B, [SP+10]
          ADC  A, [SP+11]
          ST   [SP+2], D
          LD   D, [SP+4]
          ADC  B, [SP+12]
          ADC  A, [SP+13]
          ST   [SP+4], D
.skip:    DEC  Y
          JNZ  .bit
          RET
