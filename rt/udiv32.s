; __udiv32: unsigned long __udiv32(unsigned long a, unsigned long b) = a / b.
; __umod32: unsigned long __umod32(unsigned long a, unsigned long b) = a % b.
; C convention: result low word in D, high word in X. Clobbers A, B, X, F; preserves Y and SP.
; A zero divisor gives quotient 0xFFFFFFFF and remainder = dividend.
;
; __udiv32 also leaves the quotient in a's argument slot and the remainder in b's, which
; __umod32 and __div32 read back.
;
; When both operands fit 16 bits (and b is not zero) the work is __udiv16's. Otherwise it is
; restoring division over 32 steps: the remainder R and the dividend N shift left together as one
; 64-bit value, N's freed low bit taking each quotient bit, so the quotient is built in N's slot.

        .global __udiv32, __umod32

__udiv32: LD   D, [SP+4]     ; a high word
          OR   A, B
          JNZ  .long
          LD   D, [SP+8]     ; b high word
          OR   A, B
          JNZ  .long
          LD   D, [SP+6]     ; b low word
          OR   A, B
          JZ   .long
          LD   X, [SP+6]
          LD   D, [SP+2]
          CALL __udiv16      ; D = quotient, X = remainder; both high words are already 0
          ST   [SP+2], D
          ST   [SP+6], X
          LD   X, #0
          RET

.long:    PUSH Y
          LD   D, #0
          PUSH D
          PUSH D             ; R = 0 at [SP+0..3]; ret at +6, N at +8..11, M at +12..15
          LD   Y, #32
.step:    LD   D, [SP+8]     ; (R:N) <<= 1
          SHL  B
          ROL  A
          ST   [SP+8], D
          LD   D, [SP+10]
          ROL  B
          ROL  A
          ST   [SP+10], D
          LD   D, [SP+0]
          ROL  B
          ROL  A
          ST   [SP+0], D
          LD   D, [SP+2]
          ROL  B
          ROL  A
          ST   [SP+2], D     ; C = bit 32 of R
          JC   .big
          LD   D, [SP+0]     ; trial R - M
          SUB  B, [SP+12]
          SBC  A, [SP+13]
          MOV  X, D
          LD   D, [SP+2]
          SBC  B, [SP+14]
          SBC  A, [SP+15]
          JC   .next         ; R < M
          JR   .fits
.big:     LD   D, [SP+0]     ; R >= 2^32 > M: always fits; the borrow cancels bit 32
          SUB  B, [SP+12]
          SBC  A, [SP+13]
          MOV  X, D
          LD   D, [SP+2]
          SBC  B, [SP+14]
          SBC  A, [SP+15]
.fits:    ST   [SP+2], D     ; R -= M
          ST   [SP+0], X
          LD   A, [SP+8]     ; N |= 1
          INC  A
          ST   [SP+8], A
.next:    DEC  Y
          JNZ  .step
          LD   D, [SP+0]     ; remainder into b's slot
          ST   [SP+12], D
          LD   D, [SP+2]
          ST   [SP+14], D
          LD   D, [SP+8]     ; quotient
          LD   X, [SP+10]
          ADD  SP, #4
          POP  Y
          RET

; A copy of the arguments for __udiv32, whose remainder is read back from the copy's b slot.
__umod32: LD   D, [SP+8]     ; b high word
          PUSH D
          LD   D, [SP+8]     ; b low word
          PUSH D
          LD   D, [SP+8]     ; a high word
          PUSH D
          LD   D, [SP+8]     ; a low word
          PUSH D
          CALL __udiv32
          LD   D, [SP+4]
          LD   X, [SP+6]
          ADD  SP, #8
          RET
