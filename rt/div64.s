; __div64: a / b, signed, over a. __mod64: a % b, signed, over a.
; 64-bit convention: on entry b is at [SP+2..9] and a at [SP+10..17]; the result replaces a and the
; caller drops b. Clobbers A, B, X, F and b's slot; preserves Y and SP.
; C division: the quotient rounds toward zero and the remainder takes the dividend's sign. A zero
; divisor gives quotient -1 and remainder = dividend; LLONG_MIN / -1 gives LLONG_MIN, remainder 0.
;
; __div64 also leaves the remainder over b, which __mod64 reads back.
;
; The magnitudes are divided by __udiv64 (LLONG_MIN's is 2^63, unsigned), then the signs fixed: the
; quotient negated when the operands' signs differ, the remainder when the dividend is negative. Y
; holds the two sign bytes meanwhile.

        .global __div64, __mod64

__div64:  LD   D, [SP+2]     ; b == 0?
          OR   A, B
          OR   A, [SP+4]
          OR   A, [SP+5]
          OR   A, [SP+6]
          OR   A, [SP+7]
          OR   A, [SP+8]
          OR   A, [SP+9]
          JNZ  .nonzero
          LD   D, [SP+10]    ; remainder = a, quotient = -1
          ST   [SP+2], D
          LD   D, [SP+12]
          ST   [SP+4], D
          LD   D, [SP+14]
          ST   [SP+6], D
          LD   D, [SP+16]
          ST   [SP+8], D
          LD   D, #-1
          ST   [SP+10], D
          ST   [SP+12], D
          ST   [SP+14], D
          ST   [SP+16], D
          RET

.nonzero: PUSH Y             ; Y at +0, ret at +2, b at +4..11, a at +12..19
          LD   A, [SP+19]    ; a's top byte
          LD   B, [SP+11]    ; b's top byte
          MOV  Y, D          ; N = a's sign
          JNN  .apos
          MOV  X, SP
          ADD  X, #12
          CALL .neg          ; a = |a|
.apos:    MOV  D, Y
          OR   B, #0         ; N = b's sign
          JNN  .bpos
          MOV  X, SP
          ADD  X, #4
          CALL .neg          ; b = |b|
.bpos:    LD   D, [SP+18]    ; |a|, then |b|, each from its high word: each push brings the next to +18
          PUSH D
          LD   D, [SP+18]
          PUSH D
          LD   D, [SP+18]
          PUSH D
          LD   D, [SP+18]
          PUSH D
          LD   D, [SP+18]
          PUSH D
          LD   D, [SP+18]
          PUSH D
          LD   D, [SP+18]
          PUSH D
          LD   D, [SP+18]
          PUSH D             ; the copy at [SP+0..15]; Y at +16, ret at +18, b at +20..27, a at +28..35
          CALL __udiv64      ; the copy's a slot the quotient, its b slot the remainder
          LD   D, [SP+8]
          ST   [SP+28], D
          LD   D, [SP+10]
          ST   [SP+30], D
          LD   D, [SP+12]
          ST   [SP+32], D
          LD   D, [SP+14]
          ST   [SP+34], D
          LD   D, [SP+0]
          ST   [SP+20], D
          LD   D, [SP+2]
          ST   [SP+22], D
          LD   D, [SP+4]
          ST   [SP+24], D
          LD   D, [SP+6]
          ST   [SP+26], D
          ADD  SP, #16       ; Y at +0, ret at +2, b at +4..11, a at +12..19
          MOV  D, Y
          XOR  B, A          ; N = the signs differ
          JNN  .qpos
          MOV  X, SP
          ADD  X, #12
          CALL .neg          ; the quotient negated
.qpos:    MOV  D, Y          ; N = a's sign
          JNN  .rpos
          MOV  X, SP
          ADD  X, #4
          CALL .neg          ; the remainder negated
.rpos:    POP  Y
          RET

; The eight bytes at X negated: zero minus them, a byte at a time. Clobbers A and F.
.neg:     LD   A, #0
          SUB  A, [X+0]
          ST   [X+0], A
          LD   A, #0
          SBC  A, [X+1]
          ST   [X+1], A
          LD   A, #0
          SBC  A, [X+2]
          ST   [X+2], A
          LD   A, #0
          SBC  A, [X+3]
          ST   [X+3], A
          LD   A, #0
          SBC  A, [X+4]
          ST   [X+4], A
          LD   A, #0
          SBC  A, [X+5]
          ST   [X+5], A
          LD   A, #0
          SBC  A, [X+6]
          ST   [X+6], A
          LD   A, #0
          SBC  A, [X+7]
          ST   [X+7], A
          RET

; A copy of the arguments for __div64, whose remainder is read back from the copy's b slot.
__mod64:  LD   D, [SP+16]    ; a, then b, each from its high word: each push brings the next to +16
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
          CALL __div64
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
