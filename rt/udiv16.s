; __udiv16: D = D / X, X = D % X (unsigned). Clobbers A, B, F; preserves Y and SP.
; __umod16: D = D % X (unsigned). Clobbers A, B, X, F; preserves Y and SP.
; A zero divisor gives quotient 0xFFFF and remainder = dividend.
;
; Restoring division, one step per bit of the dividend N, the steps that could only shift zeros
; left out:
;
; - A divisor M under 256 leaves a remainder R under 256, so R lives in A and N's bytes pass
;   through B, high byte first: SHL D moves N's next bit into R and frees B's low bit for the
;   quotient bit, so B ends each byte holding the quotient's byte. A zero high byte of N is skipped
;   whole, and the leading zero bits of the first byte that is not, so a dividend of k bits takes
;   k steps of about seven instructions.
; - A divisor of 256 or more leaves a quotient under 256: a dividend under M answers at once, and
;   otherwise R starts as N's high byte, which is under M, and the eight steps of N's low byte are
;   16-bit ones. N's byte sits in the high byte of a frame slot and shifts left a bit per step, its
;   freed low bit taking the quotient bit; R is in D, stashed in Y while N shifts, and X counts.

        .global __udiv16, __umod16

__udiv16: PUSH Y
          PUSH X             ; M at [SP+2]
          PUSH D             ; N at [SP+0]
          MOV  D, X
          JZ   .by_zero
          CMP  A, #0
          JNZ  .wide
          LD   D, [SP+0]     ; M < 256; Z = N is zero
          JZ   .zero
          CMP  A, #0
          JZ   .low          ; N < 256: its low byte alone
          LD   B, A          ; N's high byte, R = 0
          LD   A, #0
          CALL .first
          ST   [SP+1], B     ; the quotient's high byte
          LD   B, [SP+0]     ; N's low byte, R carried on
          LD   X, #8
          CALL .steps
          JR   .narrow
.low:     CALL .first        ; A = R = 0, B = N
.narrow:  ST   [SP+0], B     ; the quotient's low byte (its high byte is in place)
          LD   B, A          ; X = R
          LD   A, #0
          MOV  X, D
          POP  D             ; D = Q
          ADD  SP, #2
          POP  Y
          RET

; The byte B (not zero) into R = A = 0: its leading zero bits shift out, each a quotient bit of 0,
; then .steps. Inside both, M's low byte is at [SP+4].
.first:   LD   X, #8         ; X = steps
          CMP  B, #0
          JN   .steps
.fz:      DEC  X
          SHL  B             ; N flag = the next bit
          JNN  .fz
; X steps of R:B <<= 1, R -= M when it fits and the freed bit set.
.steps:   SHL  D             ; R = 2R + bit; C = R's bit 8
          JC   .fit
          CMP  A, [SP+4]
          JC   .nofit        ; R < M
.fit:     SUB  A, [SP+4]     ; past 8 bits, the borrow cancels bit 8
          INC  B
.nofit:   DEC  X
          JNZ  .steps
          RET

.wide:    LD   D, [SP+0]     ; M >= 256
          CMP  D, [SP+2]
          JC   .small        ; N < M: quotient 0, remainder N
          LD   B, A          ; R = N's high byte
          LD   A, #0
          MOV  Y, D
          LD   A, [SP+0]     ; the slot: N's low byte, high
          LD   B, #0
          ST   [SP+0], D
          MOV  D, Y
          LD   X, #8         ; X = steps
.loop:    MOV  Y, D          ; stash R
          LD   D, [SP+0]
          SHL  D             ; C = N's next bit
          ST   [SP+0], D
          MOV  D, Y          ; R back; C unchanged
          ROL  D             ; R = 2R + bit; C = bit 16 of R
          JC   .big
          CMP  D, [SP+2]
          JC   .next         ; R < M
.big:     SUB  D, [SP+2]     ; R >= M; past 16 bits, the borrow cancels bit 16
          INC  [SP+0]        ; the quotient bit
.next:    DEC  X
          JNZ  .loop
          MOV  X, D          ; X = R
          POP  D             ; D = Q
          ADD  SP, #2
          POP  Y
          RET
.small:                      ; N < M, or N = 0: quotient 0, remainder N
.zero:    MOV  X, D
          CLR  D
          ADD  SP, #4
          POP  Y
          RET
.by_zero: POP  X             ; remainder = N
          LD   D, #0xFFFF
          ADD  SP, #2
          POP  Y
          RET

__umod16: CALL __udiv16
          MOV  D, X
          RET
