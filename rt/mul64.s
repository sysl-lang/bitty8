; __mul64: the low 64 bits of a × b, over a (serves signed and unsigned).
; 64-bit convention: a pushed first, then b, so on entry b is at [SP+2..9] and a at [SP+10..17];
; the result replaces a and the caller drops b. Clobbers A, B, X, F and b's slot; preserves Y and SP.
;
; Shift-and-add from b's low bit up: b shifts right in its slot, each bit it lets go adding a (doubled
; in its slot once a step) to the product P on the stack, every shift and add a chain of 16-bit
; operations on D over four words. The loop ends as soon as b is zero, so a multiplier of k bits
; takes k steps.

        .global __mul64

__mul64:  CLR  D
          PUSH D
          PUSH D
          PUSH D
          PUSH D             ; P = 0 at [SP+0..7]; ret at +8, b at +10..17, a at +18..25
.step:    LD   D, [SP+16]    ; b >>= 1, C = the bit let go
          SHR  D
          ST   [SP+16], D
          LD   D, [SP+14]
          ROR  D
          ST   [SP+14], D
          LD   D, [SP+12]
          ROR  D
          ST   [SP+12], D
          LD   D, [SP+10]
          ROR  D
          ST   [SP+10], D
          JNC  .test
          LD   D, [SP+0]     ; P += a
          ADD  D, [SP+18]
          ST   [SP+0], D
          LD   D, [SP+2]
          ADC  D, [SP+20]
          ST   [SP+2], D
          LD   D, [SP+4]
          ADC  D, [SP+22]
          ST   [SP+4], D
          LD   D, [SP+6]
          ADC  D, [SP+24]
          ST   [SP+6], D
.test:    LD   D, [SP+10]    ; done once b is zero (a 16-bit load sets Z for the word)
          JNZ  .more
          LD   D, [SP+12]
          JNZ  .more
          LD   D, [SP+14]
          JNZ  .more
          LD   D, [SP+16]
          JZ   .done
.more:    LD   D, [SP+18]    ; a <<= 1
          SHL  D
          ST   [SP+18], D
          LD   D, [SP+20]
          ROL  D
          ST   [SP+20], D
          LD   D, [SP+22]
          ROL  D
          ST   [SP+22], D
          LD   D, [SP+24]
          ROL  D
          ST   [SP+24], D
          JR   .step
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
