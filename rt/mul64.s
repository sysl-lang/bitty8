; __mul64: the low 64 bits of a × b, over a (serves signed and unsigned).
; 64-bit convention: a pushed first, then b, so on entry b is at [SP+2..9] and a at [SP+10..17];
; the result replaces a and the caller drops b. Clobbers A, B, X, F and b's slot; preserves Y and SP.
;
; Shift-and-add from b's low bit up: b shifts right in its slot, each bit it lets go adding a (doubled
; in its slot once a step) to the product P on the stack. The loop ends as soon as b is zero, so a
; multiplier of k bits takes k steps.

        .global __mul64

__mul64:  LD   D, #0
          PUSH D
          PUSH D
          PUSH D
          PUSH D             ; P = 0 at [SP+0..7]; ret at +8, b at +10..17, a at +18..25
.step:    LD   D, [SP+16]    ; b >>= 1, C = the bit let go
          SHR  A
          ROR  B
          ST   [SP+16], D
          LD   D, [SP+14]
          ROR  A
          ROR  B
          ST   [SP+14], D
          LD   D, [SP+12]
          ROR  A
          ROR  B
          ST   [SP+12], D
          LD   D, [SP+10]
          ROR  A
          ROR  B
          ST   [SP+10], D
          JNC  .test
          LD   D, [SP+0]     ; P += a
          ADD  B, [SP+18]
          ADC  A, [SP+19]
          ST   [SP+0], D
          LD   D, [SP+2]
          ADC  B, [SP+20]
          ADC  A, [SP+21]
          ST   [SP+2], D
          LD   D, [SP+4]
          ADC  B, [SP+22]
          ADC  A, [SP+23]
          ST   [SP+4], D
          LD   D, [SP+6]
          ADC  B, [SP+24]
          ADC  A, [SP+25]
          ST   [SP+6], D
.test:    LD   D, [SP+10]    ; done once b is zero
          OR   A, B
          OR   A, [SP+12]
          OR   A, [SP+13]
          OR   A, [SP+14]
          OR   A, [SP+15]
          OR   A, [SP+16]
          OR   A, [SP+17]
          JZ   .done
          LD   D, [SP+18]    ; a <<= 1
          SHL  B
          ROL  A
          ST   [SP+18], D
          LD   D, [SP+20]
          ROL  B
          ROL  A
          ST   [SP+20], D
          LD   D, [SP+22]
          ROL  B
          ROL  A
          ST   [SP+22], D
          LD   D, [SP+24]
          ROL  B
          ROL  A
          ST   [SP+24], D
          JMP  .step
.done:    LD   D, [SP+0]     ; the product over a
          ST   [SP+18], D
          LD   D, [SP+2]
          ST   [SP+20], D
          LD   D, [SP+4]
          ST   [SP+22], D
          LD   D, [SP+6]
          ST   [SP+24], D
          ADD  SP, #8
          RET
