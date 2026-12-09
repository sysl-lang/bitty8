; __div32: long __div32(long a, long b) = a / b (signed, rounding toward zero).
; __mod32: long __mod32(long a, long b) = a % b (signed; takes the dividend's sign).
; C convention: result low word in D, high word in X. Clobbers A, B, X, F; preserves Y and SP.
; A zero divisor gives quotient -1 and remainder = dividend; -2^31 / -1 gives quotient -2^31 and
; remainder 0.
;
; __div32 leaves the quotient in a's argument slot and the remainder in b's, which __mod32 reads
; back. The magnitudes are divided by __udiv32, then the signs fixed as in __div16. A 32-bit value
; is negated as 0 - value: NEG D on the low word, then the high word taken from 0 with the borrow
; (CLR D, which leaves C alone, then SBC D).

        .global __div32, __mod32

__div32:  LD   D, [SP+6]     ; b == 0? (a 16-bit load sets Z for the word)
          JNZ  .nonzero
          LD   D, [SP+8]
          JNZ  .nonzero
          LD   D, [SP+2]     ; remainder = a
          ST   [SP+6], D
          LD   D, [SP+4]
          ST   [SP+8], D
          LD   D, #0xFFFF    ; quotient = -1
          ST   [SP+2], D
          ST   [SP+4], D
          MOV  X, D
          RET

.nonzero: LD   A, [SP+9]     ; push |b|, high word first
          JN   .b_neg
          PUSH [SP+8]
          PUSH [SP+8]
          JR   .a
.b_neg:   LD   D, [SP+6]
          NEG  D
          MOV  X, D
          CLR  D
          SBC  D, [SP+8]
          PUSH D
          PUSH X
.a:       LD   A, [SP+9]     ; push |a|: a is now at [SP+6..9]
          JN   .a_neg
          PUSH [SP+8]
          PUSH [SP+8]
          JR   .divide
.a_neg:   LD   D, [SP+6]
          NEG  D
          MOV  X, D
          CLR  D
          SBC  D, [SP+8]
          PUSH D
          PUSH X
.divide:  CALL __udiv32      ; |q| at [SP+0..3], |r| at [SP+4..7]; ret +8, a +10..13, b +14..17
          LD   A, [SP+13]
          XOR  A, [SP+17]
          PUSH F             ; N = the quotient is negative; everything above moves up 1
          LD   A, [SP+14]    ; the remainder takes a's sign
          JN   .r_neg
          LD   D, [SP+5]
          ST   [SP+15], D
          LD   D, [SP+7]
          ST   [SP+17], D
          JR   .q
.r_neg:   LD   D, [SP+5]
          NEG  D
          ST   [SP+15], D
          CLR  D
          SBC  D, [SP+7]
          ST   [SP+17], D
.q:       POP  F
          JN   .q_neg
          LD   D, [SP+0]
          ST   [SP+10], D
          LD   D, [SP+2]
          ST   [SP+12], D
          JR   .done
.q_neg:   LD   D, [SP+0]
          NEG  D
          ST   [SP+10], D
          CLR  D
          SBC  D, [SP+2]
          ST   [SP+12], D
.done:    LD   D, [SP+10]
          LD   X, [SP+12]
          ADD  SP, #8
          RET

; A copy of the arguments for __div32, whose remainder is read back from the copy's b slot.
__mod32:  PUSH [SP+8]
          PUSH [SP+8]
          PUSH [SP+8]
          PUSH [SP+8]
          CALL __div32
          LD   D, [SP+4]
          LD   X, [SP+6]
          ADD  SP, #8
          RET
