; __udiv64: a / b, unsigned, over a. __umod64: a % b, unsigned, over a.
; 64-bit convention: on entry b is at [SP+2..9] and a at [SP+10..17]; the result replaces a and the
; caller drops b. Clobbers A, B, X, F and b's slot; preserves Y and SP.
; A zero divisor gives quotient 0xFFFFFFFFFFFFFFFF and remainder = dividend.
;
; __udiv64 also leaves the remainder over b, which __umod64 and __div64 read back.
;
; When a and b both fit 32 bits and b is not zero, the work is __udiv32's. Otherwise it is restoring
; division over 64 steps: the remainder R (on the stack) and the dividend N (in a's slot) shift left
; together as one 128-bit value, N's freed low bit taking each quotient bit, so the quotient is built
; in N's slot. A remainder that overflows 64 bits always fits the divisor.

        .global __udiv64, __umod64

__udiv64: LD   D, [SP+14]    ; a's high half
          OR   A, B
          OR   A, [SP+16]
          OR   A, [SP+17]
          JNZ  .long
          LD   D, [SP+6]     ; b's high half
          OR   A, B
          OR   A, [SP+8]
          OR   A, [SP+9]
          JNZ  .long
          LD   D, [SP+2]     ; b's low half
          OR   A, B
          OR   A, [SP+4]
          OR   A, [SP+5]
          JZ   .long
          LD   D, [SP+4]     ; __udiv32(a's low half, b's low half), b pushed first
          PUSH D
          LD   D, [SP+4]
          PUSH D
          LD   D, [SP+16]
          PUSH D
          LD   D, [SP+16]
          PUSH D             ; the copy at [SP+0..7]; ret at +8, b at +10..17, a at +18..25
          CALL __udiv32      ; X:D = quotient, the copy's b slot the remainder
          ST   [SP+18], D
          ST   [SP+20], X
          LD   D, [SP+4]
          ST   [SP+10], D
          LD   D, [SP+6]
          ST   [SP+12], D
          LD   D, #0         ; both high halves are 0
          ST   [SP+22], D
          ST   [SP+24], D
          ST   [SP+14], D
          ST   [SP+16], D
          ADD  SP, #8
          RET

.long:    PUSH Y
          LD   D, #0
          PUSH D
          PUSH D
          PUSH D
          PUSH D             ; R = 0 at [SP+0..7]; Y at +8, ret at +10, M = b at +12..19, N = a at +20..27
          LD   Y, #64
.step:    LD   D, [SP+20]    ; (R:N) <<= 1
          SHL  B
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
          LD   D, [SP+26]
          ROL  B
          ROL  A
          ST   [SP+26], D
          LD   D, [SP+0]
          ROL  B
          ROL  A
          ST   [SP+0], D
          LD   D, [SP+2]
          ROL  B
          ROL  A
          ST   [SP+2], D
          LD   D, [SP+4]
          ROL  B
          ROL  A
          ST   [SP+4], D
          LD   D, [SP+6]
          ROL  B
          ROL  A
          ST   [SP+6], D     ; C = bit 64 of R
          JC   .fits         ; R >= 2^64 > M: it fits, and the borrow cancels bit 64
          LD   D, [SP+0]     ; trial R - M, kept only in the flags
          SUB  B, [SP+12]
          SBC  A, [SP+13]
          LD   D, [SP+2]
          SBC  B, [SP+14]
          SBC  A, [SP+15]
          LD   D, [SP+4]
          SBC  B, [SP+16]
          SBC  A, [SP+17]
          LD   D, [SP+6]
          SBC  B, [SP+18]
          SBC  A, [SP+19]
          JC   .next         ; R < M
.fits:    LD   D, [SP+0]     ; R -= M
          SUB  B, [SP+12]
          SBC  A, [SP+13]
          ST   [SP+0], D
          LD   D, [SP+2]
          SBC  B, [SP+14]
          SBC  A, [SP+15]
          ST   [SP+2], D
          LD   D, [SP+4]
          SBC  B, [SP+16]
          SBC  A, [SP+17]
          ST   [SP+4], D
          LD   D, [SP+6]
          SBC  B, [SP+18]
          SBC  A, [SP+19]
          ST   [SP+6], D
          LD   A, [SP+20]    ; N |= 1
          INC  A
          ST   [SP+20], A
.next:    DEC  Y
          JZ   .out
          JMP  .step
.out:     LD   D, [SP+0]     ; the remainder over b
          ST   [SP+12], D
          LD   D, [SP+2]
          ST   [SP+14], D
          LD   D, [SP+4]
          ST   [SP+16], D
          LD   D, [SP+6]
          ST   [SP+18], D
          ADD  SP, #8
          POP  Y
          RET

; A copy of the arguments for __udiv64, whose remainder is read back from the copy's b slot.
__umod64: LD   D, [SP+16]    ; a, then b, each from its high word: each push brings the next to +16
          PUSH D
          LD   D, [SP+16]
          PUSH D
          LD   D, [SP+16]
          PUSH D
          LD   D, [SP+16]
          PUSH D
          LD   D, [SP+16]
          PUSH D
          LD   D, [SP+16]
          PUSH D
          LD   D, [SP+16]
          PUSH D
          LD   D, [SP+16]
          PUSH D             ; the copy at [SP+0..15]; ret at +16, b at +18..25, a at +26..33
          CALL __udiv64
          LD   D, [SP+0]
          ST   [SP+26], D
          LD   D, [SP+2]
          ST   [SP+28], D
          LD   D, [SP+4]
          ST   [SP+30], D
          LD   D, [SP+6]
          ST   [SP+32], D
          ADD  SP, #16
          RET
