; __mul32: long __mul32(long a, long b) = a * b, the low 32 bits (signed and unsigned alike).
; C convention: result low word in D, high word in X. Clobbers A, B, X, F; preserves Y and SP.
;
; Shift-and-add, most significant bit of b first, over a 4-byte product on the stack: for each
; bit, product = 2 * product, plus a when the bit is set, each a 16-bit shift or add of D over the
; product's two words. b's words are walked out of X; while the product is still zero, b's leading
; zero bits are skipped, a zero high word at once.

        .global __mul32

__mul32:  PUSH Y
          CLR  D
          PUSH D
          PUSH D             ; product P = 0 at [SP+0..3]; ret at +6, a at +8..11, b at +12..15
          LD   X, [SP+14]    ; b high word
          JZ   .low
          CALL .lead
          LD   X, [SP+12]    ; b low word
          CALL .half
          JR   .out
.low:     LD   X, [SP+12]
          JZ   .out          ; b is zero
          CALL .lead
.out:     LD   D, [SP+0]
          LD   X, [SP+2]
          ADD  SP, #4
          POP  Y
          RET

; The 16 bits of X into P, most significant first. Inside: P at [SP+2..5], a at [SP+10..13].
.half:    LD   Y, #16
.bit:     LD   D, [SP+2]     ; P = 2P
          SHL  D
          ST   [SP+2], D
          LD   D, [SP+4]
          ROL  D
          ST   [SP+4], D
.test:    MOV  D, X          ; N = next bit of b
          ADD  X, X
          JNN  .skip
          LD   D, [SP+2]     ; P += a
          ADD  D, [SP+10]
          ST   [SP+2], D
          LD   D, [SP+4]
          ADC  D, [SP+12]
          ST   [SP+4], D
.skip:    DEC  Y
          JNZ  .bit
          RET

; As .half, P being zero and X not: X's leading zero bits pass without doubling P.
.lead:    LD   Y, #16
.zeros:   MOV  D, X
          JN   .test
          ADD  X, X
          DEC  Y
          JR   .zeros
